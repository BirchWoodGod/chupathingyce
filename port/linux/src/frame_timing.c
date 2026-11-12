/* frame_timing.c

HALO_FRAME_TIMING=N: every N frames, print to stderr where main_loop's time
went (game ticks, render, throttle and present, the rest), with the game
ticks run in those frames. A measurement aid for the Vita port spike. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (platform.h's; stderr on Linux, the log on the Vita) */
void platform_log(const char *format, ...);
#include <time.h>

#include "frame_timing.h"

/* (the texture translator's: vita_textures.c, or xbox_textures.c, which
reports nothing) */
void halo_texture_stats_report(void);
void halo_objects_census_report(void) __attribute__((weak));
void halo_rasterizer_pools_report(void) __attribute__((weak));
/* (physics_jolt.cpp, the --jolt builds': Jolt's step since the last line) */
void halo_jolt_timing_report(void) __attribute__((weak));
/* (the Vita's device, d3d8_gxm.c - the Vita's and the gxm-null harness's
builds only: the render worker's share, appended) */
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
void halo_render_worker_report(char *out, unsigned long size);
#endif
#ifdef HALO_VITA_PGO_GENERATE
/* (port/vita/platform/vita_pgo.c, the PGO training build's: the profile written) */
void halo_vita_pgo_report(void);
#endif
#ifdef HALO_VITA
/* (port/vita/host/vita_fourth_core.c: the threads' run times and the
cores' load since the last line) */
void vita_host_thread_times_report(unsigned long frames);
#endif

/* (the Vita's watchdog, vita_main.c) work the game thread waits on that is
making progress - a scene pack read at a map's load, a map's copy into the
cache partition - counted here: a stretch with no present but this moving
is a long load, not a hang */
volatile unsigned long halo_progress_counter;

void halo_progress_heartbeat(void)
{
	__atomic_add_fetch(&halo_progress_counter, 1, __ATOMIC_RELAXED);
}

static int frame_timing_every = -1;
static unsigned long long frame_timing_mark[_frame_timing_event_count];
static unsigned long long frame_timing_sum[4], frame_timing_max_frame;
static unsigned long frame_timing_frames, frame_timing_ticks_start, frame_timing_ticks_last;
/* (train: the report's frames one by one - their length and when each ended,
for the "frame-pace" line: the 95th/99th percentile frame (the 5% / 1% low)
and the worst whole second of the report's span. Measurement only) */
#define FRAME_PACE_KEEP 4096
static unsigned int frame_pace_us[FRAME_PACE_KEEP];
static unsigned long long frame_pace_end[FRAME_PACE_KEEP];
static unsigned long frame_pace_count;

static int frame_pace_compare(const void *a, const void *b)
{
	unsigned int x = *(const unsigned int *)a, y = *(const unsigned int *)b;

	return x < y ? -1 : x > y;
}

static void frame_pace_report(unsigned long game_ticks)
{
	static unsigned int sorted[FRAME_PACE_KEEP];
	unsigned long n = frame_pace_count < FRAME_PACE_KEEP ? frame_pace_count : FRAME_PACE_KEEP, i, j, worst = 0;
	unsigned long long first_start, worst_end = 0;
	int whole = 0;

	if (!n)
		return;
	memcpy(sorted, frame_pace_us, n * sizeof(sorted[0]));
	qsort(sorted, n, sizeof(sorted[0]), frame_pace_compare);
	/* (the fewest frames ending within any whole second of the span) */
	first_start = frame_pace_end[0] - (unsigned long long)frame_pace_us[0] * 1000ull;
	for (i = 0, j = 0; j < n; j++)
	{
		while (frame_pace_end[j] - frame_pace_end[i] >= 1000000000ull)
			i++;
		if (frame_pace_end[j] - first_start < 1000000000ull)
			continue;
		if (!whole || j - i + 1 < worst)
		{
			worst = j - i + 1;
			worst_end = frame_pace_end[j];
		}
		whole = 1;
	}
	{
		unsigned int p95 = sorted[(n * 95) / 100 < n ? (n * 95) / 100 : n - 1];
		unsigned int p99 = sorted[(n * 99) / 100 < n ? (n * 99) / 100 : n - 1];

		platform_log("frame-pace: game tick %lu frames %lu | p95 frame %.2f ms (5%% low %.1f fps) p99 %.2f ms (1%% low %.1f fps) | "
			"worst 1 s %lu frames%s (ending %.1f s into the span)", game_ticks, n, p95 / 1000.0, 1e6 / (double)(p95 ? p95 : 1),
			p99 / 1000.0, 1e6 / (double)(p99 ? p99 : 1), whole ? worst : n, whole ? "" : " (span under 1 s)",
			whole ? (double)(worst_end - first_start) / 1e9 : 0.0);
	}
}

static unsigned long long frame_timing_now(void)
{
	struct timespec now;

	clock_gettime(CLOCK_MONOTONIC, &now);
	return (unsigned long long)now.tv_sec * 1000000000ull + (unsigned long long)now.tv_nsec;
}

/* rolling averages of the last frames, for an on-screen overlay */
#define RECENT_FRAMES 30
static unsigned long long recent_frame[RECENT_FRAMES], recent_tick[RECENT_FRAMES], recent_render[RECENT_FRAMES];
static unsigned long recent_index, recent_count;

void halo_frame_timing_recent(float *frame_ms, float *tick_ms, float *render_ms)
{
	unsigned long long frame = 0, tick = 0, render = 0;
	unsigned long index, count = recent_count < RECENT_FRAMES ? recent_count : RECENT_FRAMES;

	for (index = 0; index < count; index++)
	{
		frame += recent_frame[index];
		tick += recent_tick[index];
		render += recent_render[index];
	}
	*frame_ms = count ? (float)frame / 1e6f / (float)count : 0.0f;
	*tick_ms = count ? (float)tick / 1e6f / (float)count : 0.0f;
	*render_ms = count ? (float)render / 1e6f / (float)count : 0.0f;
}

/* the frames presented in the report's frames, those drawn between ticks
(frame interpolation: blended from the same two ticks as the frame before,
no new game state), and those made with frame interpolation on and with two
frames a tick: the game's ticks a second and the frames a second apart */
static unsigned long presented_frames, between_frames, paused_frames, interpolation_frames, two_a_tick_frames;

void halo_frame_timing_presented(int presented, int between_ticks, int paused, int interpolation, int two_a_tick)
{
	presented_frames += presented != 0;
	paused_frames += presented && paused;
	between_frames += presented && between_ticks;
	interpolation_frames += interpolation != 0;
	two_a_tick_frames += interpolation && two_a_tick;
}

/* the tick on its own thread (tick_thread.c): its duration this frame,
overlapping the render, so it is reported but not part of the frame's sum */
static unsigned long long threaded_tick, threaded_tick_sum;

void halo_frame_timing_tick_threaded(unsigned long long tick_us)
{
	threaded_tick = tick_us;
}

void halo_frame_timing(int event, unsigned long game_ticks)
{
	unsigned long long frame;

	if (frame_timing_every < 0)
	{
		const char *value = getenv("HALO_FRAME_TIMING");
		frame_timing_every = value ? atoi(value) : 0;
		frame_timing_ticks_start = game_ticks;
	}
	if (event == _frame_timing_frame_end && frame_timing_mark[_frame_timing_frame_start])
	{
		/* (the rolling averages run whether or not the report does) */
		unsigned long long now = frame_timing_now();

		recent_frame[recent_index] = now - frame_timing_mark[_frame_timing_frame_start];
		recent_tick[recent_index] = threaded_tick ? threaded_tick : frame_timing_mark[_frame_timing_tick_end] ?
			frame_timing_mark[_frame_timing_tick_end] - frame_timing_mark[_frame_timing_tick_start] : 0;
		recent_render[recent_index] = frame_timing_mark[_frame_timing_render_end] ?
			frame_timing_mark[_frame_timing_render_end] - frame_timing_mark[_frame_timing_render_start] : 0;
		recent_index = (recent_index + 1) % RECENT_FRAMES;
		recent_count++;
	}
	if (!frame_timing_every)
	{
		if (event == _frame_timing_frame_start)
		{
			int index;
			for (index = 0; index < _frame_timing_event_count; index++)
				frame_timing_mark[index] = 0;
		}
		if (event < _frame_timing_event_count)
			frame_timing_mark[event] = frame_timing_now();
		return;
	}
	if (event == _frame_timing_frame_start)
	{
		int index;
		for (index = 0; index < _frame_timing_event_count; index++)
			frame_timing_mark[index] = 0;
	}
	frame_timing_mark[event] = frame_timing_now();
	if (event != _frame_timing_frame_end || !frame_timing_mark[_frame_timing_frame_start])
		return;
	frame = frame_timing_mark[_frame_timing_frame_end] - frame_timing_mark[_frame_timing_frame_start];
	if (threaded_tick)
	{
		frame_timing_sum[0] += threaded_tick;
		threaded_tick_sum += threaded_tick;
		threaded_tick = 0;
	}
	else if (frame_timing_mark[_frame_timing_tick_end])
		frame_timing_sum[0] += frame_timing_mark[_frame_timing_tick_end] - frame_timing_mark[_frame_timing_tick_start];
	if (frame_timing_mark[_frame_timing_render_end])
		frame_timing_sum[1] += frame_timing_mark[_frame_timing_render_end] - frame_timing_mark[_frame_timing_render_start];
	if (frame_timing_mark[_frame_timing_present_end])
		frame_timing_sum[2] += frame_timing_mark[_frame_timing_present_end] - frame_timing_mark[_frame_timing_present_start];
	frame_timing_sum[3] += frame;
	if (frame_pace_count < FRAME_PACE_KEEP)
	{
		frame_pace_us[frame_pace_count] = (unsigned int)(frame / 1000ull);
		frame_pace_end[frame_pace_count] = frame_timing_mark[_frame_timing_frame_end];
	}
	frame_pace_count++;
	if (frame > frame_timing_max_frame)
		frame_timing_max_frame = frame;
	if (game_ticks < frame_timing_ticks_start)
		frame_timing_ticks_start = game_ticks; /* a new map */
	frame_timing_ticks_last = game_ticks;
	if (++frame_timing_frames >= (unsigned long)frame_timing_every)
	{
		double frames = (double)frame_timing_frames;
		unsigned long ticks = frame_timing_ticks_last - frame_timing_ticks_start;
		double total_ms = (double)frame_timing_sum[3] / 1e6;

		/* (presented: the frames shown; of them, new: a tick no frame drew
		before, between: drawn between ticks by frame interpolation, paused:
		the game paused, its pause menu up) */
		char worker_part[192];

		worker_part[0] = 0;
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		halo_render_worker_report(worker_part, sizeof(worker_part));
#endif
		platform_log("frame-timing: game tick %lu frames %lu ticks %lu | frame %.2f ms (max %.2f) | ticks %.2f ms/frame %.2f ms/tick | render %.2f | throttle+present %.2f | other %.2f | %.1f fps %.1f ticks/s | presented %.1f/s: new %.1f/s, between ticks %.1f/s (%lu of %lu), paused %.1f/s | interpolation %s%s%s",
			game_ticks, frame_timing_frames, ticks, total_ms / frames, (double)frame_timing_max_frame / 1e6,
			(double)frame_timing_sum[0] / 1e6 / frames, ticks ? (double)frame_timing_sum[0] / 1e6 / (double)ticks : 0.0,
			(double)frame_timing_sum[1] / 1e6 / frames, (double)frame_timing_sum[2] / 1e6 / frames,
			(double)(frame_timing_sum[3] + threaded_tick_sum - frame_timing_sum[0] - frame_timing_sum[1] - frame_timing_sum[2]) / 1e6 / frames,
			frames * 1000.0 / total_ms, (double)ticks * 1000.0 / total_ms,
			(double)presented_frames * 1000.0 / total_ms,
			(double)(presented_frames - between_frames - paused_frames) * 1000.0 / total_ms,
			(double)between_frames * 1000.0 / total_ms, between_frames, presented_frames,
			(double)paused_frames * 1000.0 / total_ms,
			interpolation_frames ? "on" : "off",
			interpolation_frames ? (two_a_tick_frames * 2 >= interpolation_frames ? ", two frames a tick" : ", one frame a tick") : "",
			worker_part);
		frame_pace_report(game_ticks);
		frame_pace_count = 0;
		presented_frames = between_frames = paused_frames = interpolation_frames = two_a_tick_frames = 0;
		/* (the texture caches' counts, the gxm builds' only, and the
		objects in the game, with the same rhythm) */
		halo_texture_stats_report();
		if (halo_objects_census_report)
			halo_objects_census_report();
		if (halo_rasterizer_pools_report)
			halo_rasterizer_pools_report();
		if (halo_jolt_timing_report)
			halo_jolt_timing_report();
#ifdef HALO_VITA
		vita_host_thread_times_report(frame_timing_frames);
#endif
#ifdef HALO_VITA_PGO_GENERATE
		halo_vita_pgo_report();
#endif
		frame_timing_frames = 0;
		frame_timing_ticks_start = frame_timing_ticks_last;
		frame_timing_max_frame = 0;
		frame_timing_sum[0] = frame_timing_sum[1] = frame_timing_sum[2] = frame_timing_sum[3] = 0;
		threaded_tick_sum = 0;
	}
}
