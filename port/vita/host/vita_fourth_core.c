/*
VITA_FOURTH_CORE.C

The Vita's fourth core (CPU 3: affinity 0x80000, SCE_KERNEL_CPU_MASK_SYSTEM)
for the port's background work, and the threads' run times in halo.log.

The system keeps the fourth core for its own processes. A thread of a game
asks for it with sceKernelChangeThreadCpuAffinityMask(thread, 0x80000); the
kernel's thread manager refuses that mask to a game application unless a
kernel plugin lifts the check (GrapheneCt's CapUnlocker, earlier
CoreUnlocker80000H, hooks SceKernelThreadMgr's affinity test for it), and
Vita3K refuses it too (SCE_KERNEL_ERROR_ILLEGAL_CPU_AFFINITY_MASK). So each
helper asks, reads its mask back, and stays where it was when refused or
given another mask.

"Fourth core helpers" (HALO_CPU3_AUX, Graphics > Performance; read at
start-up) has the levels of Bruno Santana's modified build, whose setting
this follows (he found the fourth core usable with CapUnlocker, and the
whole tick there too much for it: the fourth core above 90% and the game at
10-15 FPS). Off. Audio (1): the sound mixer (SDL's audio thread) there.
All async (2): the mixer and the work no frame waits for each time - GXM's
display queue thread, which does little but at priority 64 puts one of the
game's threads off each time it wakes (HALO_FOURTH_CORE_DISPLAY=0 leaves
it on cores 0-2, a test), the cache file thread (the map's texture and
sound reads), the map decompression's copy, the checkpoint writer, the
shader compiler's background compiles, the old shader cache's clean-up and
the log's writer. The system's processes share the fourth core (about
10-15% of it while a game plays, as reported when the plugin came out): a
helper there is late at worst - a sound read or a mix late, the reason the
sound mixer's line says how late the audio device's calls came and how
long the game waited for the mixer's lock. The game's thread, the render
worker and the tick stay on cores 0-2. HALO_AUDIO_CORE (0-3) places the
mixer whatever the level.

The run times: the threads named here (the helpers and the game's busy
threads: the game thread, the render worker, the tick, the mixer, the
display queue) have their kernel run time (runClocks, microseconds) logged
with each frame-timing line (Performance logging) as milliseconds a frame,
with the core each last ran on, and each core's busy share from the
kernel's idle clocks, the fourth core's included (vita_cpu.c's, once a
second, are the overlay's).
*/

#include <psp2/kernel/cpu.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vita_host.h"

#define FOURTH_CORE_MASK 0x80000 /* SCE_KERNEL_CPU_MASK_SYSTEM */
#define MAXIMUM_WATCHED 16

static struct
{
	char role[24];
	SceUID thread;
	/* runClocks at the last report */
	unsigned long long run;
	/* on the fourth core (it asked and was given it) */
	int fourth;
	/* (vita_host_tick_core_guard) kept off the tick's core: its mask before */
	int kept_off;
	int mask_before;
	/* filled in (a report skips an entry still being written) */
	volatile int ready;
} watched[MAXIMUM_WATCHED];
static volatile int watched_count;
static volatile int fourth_core_refused;

static SceKernelSystemInfo previous_system;
static unsigned long long previous_report;
static int have_previous_system;

/* Fourth core helpers' level: 0 off, 1 audio, 2 all async (HALO_CPU3_AUX,
read once) */
int vita_host_fourth_core_level(void)
{
	static int level = -1;

	if (level < 0)
	{
		const char *setting = getenv("HALO_CPU3_AUX");

		level = setting ? atoi(setting) : 0;
		if (level < 0 || level > 2)
			level = level < 0 ? 0 : 2;
	}
	return level;
}

int vita_host_fourth_core_refused(void)
{
	return __atomic_load_n(&fourth_core_refused, __ATOMIC_ACQUIRE);
}

static int watch(const char *role, int fourth)
{
	SceUID self = sceKernelGetThreadId();
	int index, count = __atomic_load_n(&watched_count, __ATOMIC_ACQUIRE);

	for (index = 0; index < count; index++)
		if (__atomic_load_n(&watched[index].ready, __ATOMIC_ACQUIRE) && watched[index].thread == self)
		{
			watched[index].fourth = fourth;
			return index;
		}
	index = __atomic_fetch_add(&watched_count, 1, __ATOMIC_ACQ_REL);
	if (index >= MAXIMUM_WATCHED)
	{
		__atomic_store_n(&watched_count, MAXIMUM_WATCHED, __ATOMIC_RELEASE);
		return -1;
	}
	snprintf(watched[index].role, sizeof(watched[index].role), "%s", role);
	watched[index].thread = self;
	watched[index].fourth = fourth;
	{
		SceKernelThreadInfo info;

		memset(&info, 0, sizeof(info));
		info.size = sizeof(info);
		watched[index].run = sceKernelGetThreadInfo(self, &info) >= 0 ? info.runClocks : 0;
	}
	__atomic_store_n(&watched[index].ready, 1, __ATOMIC_RELEASE);
	return index;
}

void vita_host_thread_watch(const char *role)
{
	watch(role, 0);
}

/* the calling thread onto the fourth core, whatever the setting: 3 when it
moved, -1 when it stays (it is watched either way) */
int vita_host_fourth_core_move(const char *role)
{
	SceUID self = sceKernelGetThreadId();
	int before = sceKernelGetThreadCpuAffinityMask(self);
	int result = sceKernelChangeThreadCpuAffinityMask(self, FOURTH_CORE_MASK);
	int after = sceKernelGetThreadCpuAffinityMask(self);
	char message[200];

	if (result >= 0 && after == FOURTH_CORE_MASK)
	{
		/* (the core it runs on now says the move happened: a thread is
		never left on a core its mask leaves out) */
		snprintf(message, sizeof(message), "fourth core: %s on core 3 (affinity 0x%x, was 0x%x; running on cpu %d)", role,
			(unsigned)after, (unsigned)before, sceKernelGetCpuId());
		vita_host_log(message);
		watch(role, 1);
		return 3;
	}
	if (result < 0)
		__atomic_store_n(&fourth_core_refused, 1, __ATOMIC_RELEASE);
	/* refused, or another mask given: the one it had */
	if (after != before && before >= 0)
		sceKernelChangeThreadCpuAffinityMask(self, before);
	if (result < 0)
		snprintf(message, sizeof(message), "fourth core: not allowed (0x%08x): %s stays on %s (affinity 0x%x)",
			(unsigned)result, role, before > 0 && before != 0x70000 ? "its core" : "cores 0-2", (unsigned)before);
	else
		snprintf(message, sizeof(message), "fourth core: asked 0x%x, given 0x%x: %s stays on %s (affinity 0x%x)",
			FOURTH_CORE_MASK, (unsigned)after, role, before > 0 && before != 0x70000 ? "its core" : "cores 0-2",
			(unsigned)before);
	vita_host_log(message);
	watch(role, 0);
	return -1;
}

/* the calling thread onto the fourth core if Fourth core helpers is at
`level` or above */
int vita_host_fourth_core_join(const char *role, int level)
{
	if (vita_host_fourth_core_level() < level)
	{
		char message[200];

		snprintf(message, sizeof(message), "fourth core: %s stays on cores 0-2 (Graphics > Performance > Fourth core "
			"helpers: %s)", role, vita_host_fourth_core_level() ? "Audio" : "Off");
		vita_host_log(message);
		watch(role, 0);
		return -1;
	}
	return vita_host_fourth_core_move(role);
}

/* the calling thread, on the fourth core, off it to cores 0-2 (aside) or
back (not): 1 when its mask changed. The sound mixer while the loading
screen's chant plays (dsound_sdl.c): a map's load keeps the fourth core
busy (the cache file thread at 77-86% of it in insider.20 and .21 testers'
logs at All async, cores 0-2 under 20%), and the chant's mixes came late
there - crackle; nothing played during loads before insider.21 */
int vita_host_fourth_core_step_aside(int aside)
{
	SceUID self = sceKernelGetThreadId();
	int mask = aside ? 0x70000 : FOURTH_CORE_MASK;

	if (sceKernelGetThreadCpuAffinityMask(self) == mask)
		return 0;
	return sceKernelChangeThreadCpuAffinityMask(self, mask) >= 0;
}

/* ---------- the tick's core kept for the tick (perf/ce-fights-30)

The tick runs pinned on the third core (CPU 2), the game's thread on the
first and the render worker on the second. Every other thread of the game
starts with the default mask, cores 0-2, so the scheduler puts it on any of
them - the tick's included, where a thread above the tick's priority puts
the tick off for as long as it runs: the sound mixer (the game's highest
priority, a mix every 10.7 ms: 2 ms a mix with 24+ voices playing, ~19% of
a core in Halo CE's a50 fights, its thread seen on cpu 2 every few seconds)
and the display queue (priority 64) the most. In Halo CE's fights the tick
is the limit (its core 94-98% busy, the other two 30-70%).

HALO_TICK_CORE_ALONE: 1 (default) the watched threads of a higher priority
than the tick's (a smaller number), other than the game's thread and the
render worker, kept on cores 0-1 (mask 0x30000); 2 every watched thread but
those three; 0 none (as before). A thread on the fourth core stays there.
Masks only: what each thread does is the same, so the game plays and sounds
the same. Read again when a setting changes (@set); a thread watched later
is placed when it is. Called by the game's thread once a frame
(frame_timing.c). */
extern volatile unsigned long halo_settings_generation;

static int tick_core_alone_level(void)
{
	static unsigned long generation = (unsigned long)-1;
	static int level = 1;

	if (generation != halo_settings_generation)
	{
		const char *setting = getenv("HALO_TICK_CORE_ALONE");

		generation = halo_settings_generation;
		level = setting ? atoi(setting) : 1;
	}
	return level;
}

void vita_host_tick_core_guard(void)
{
	static int applied_level = -1, applied_count = -1;
	int level = tick_core_alone_level(), count = __atomic_load_n(&watched_count, __ATOMIC_ACQUIRE);
	int index, tick_priority = -1, moved = 0, restored = 0;
	char line[400];
	int length;

	if (count > MAXIMUM_WATCHED)
		count = MAXIMUM_WATCHED;
	if (level == applied_level && count == applied_count)
		return;
	for (index = 0; index < count; index++)
	{
		SceKernelThreadInfo info;

		if (!__atomic_load_n(&watched[index].ready, __ATOMIC_ACQUIRE) || strcmp(watched[index].role, "tick") != 0)
			continue;
		memset(&info, 0, sizeof(info));
		info.size = sizeof(info);
		if (sceKernelGetThreadInfo(watched[index].thread, &info) >= 0)
			tick_priority = info.currentPriority;
	}
	/* (no tick thread watched yet: try again next frame) */
	if (tick_priority < 0 && level > 0)
		return;
	applied_level = level;
	applied_count = count;
	length = snprintf(line, sizeof(line), "tick core alone %d (tick priority %d):", level, tick_priority);
	for (index = 0; index < count; index++)
	{
		SceKernelThreadInfo info;
		int want;

		if (!__atomic_load_n(&watched[index].ready, __ATOMIC_ACQUIRE) || watched[index].fourth)
			continue;
		if (!strcmp(watched[index].role, "tick") || !strcmp(watched[index].role, "game") ||
			!strcmp(watched[index].role, "render worker"))
			continue;
		memset(&info, 0, sizeof(info));
		info.size = sizeof(info);
		if (sceKernelGetThreadInfo(watched[index].thread, &info) < 0)
			continue;
		want = level >= 2 || (level == 1 && info.currentPriority < tick_priority);
		if (want && !watched[index].kept_off)
		{
			int mask = sceKernelGetThreadCpuAffinityMask(watched[index].thread);

			/* (a thread pinned to one core of 0-1 already, or on no part of
			the tick's core, is left as it is) */
			if (mask > 0 && !(mask & 0x40000))
				continue;
			if (sceKernelChangeThreadCpuAffinityMask(watched[index].thread, 0x30000) >= 0)
			{
				watched[index].kept_off = 1;
				watched[index].mask_before = mask;
				moved++;
				if (length < (int)sizeof(line))
					length += snprintf(line + length, sizeof(line) - (size_t)length, " %s(%d) off", watched[index].role,
						info.currentPriority);
			}
		}
		else if (!want && watched[index].kept_off)
		{
			sceKernelChangeThreadCpuAffinityMask(watched[index].thread,
				watched[index].mask_before > 0 ? watched[index].mask_before : 0x70000);
			watched[index].kept_off = 0;
			restored++;
			if (length < (int)sizeof(line))
				length += snprintf(line + length, sizeof(line) - (size_t)length, " %s back", watched[index].role);
		}
	}
	if (moved || restored)
		vita_host_log(line);
}

/* with each frame-timing line: the watched threads' run time a frame, and
the cores' busy shares, since the last */
void vita_host_thread_times_report(unsigned long frames)
{
	char line[1000];
	int length, index, shown = 0, count = __atomic_load_n(&watched_count, __ATOMIC_ACQUIRE);
	unsigned long long now = sceKernelGetProcessTimeWide(), fourth_total = 0;
	SceKernelSystemInfo system;

	if (!frames)
		return;
	if (count > MAXIMUM_WATCHED)
		count = MAXIMUM_WATCHED;
	length = snprintf(line, sizeof(line), "thread-times (ms/frame, %lu frames)", frames);
	for (index = 0; index < count; index++)
	{
		SceKernelThreadInfo info;
		unsigned long long run;

		if (!__atomic_load_n(&watched[index].ready, __ATOMIC_ACQUIRE))
			continue;
		memset(&info, 0, sizeof(info));
		info.size = sizeof(info);
		if (sceKernelGetThreadInfo(watched[index].thread, &info) < 0)
			continue;
		run = info.runClocks >= watched[index].run ? info.runClocks - watched[index].run : 0;
		watched[index].run = info.runClocks;
		if (watched[index].fourth)
			fourth_total += run;
		if (length < (int)sizeof(line))
			length += snprintf(line + length, sizeof(line) - (size_t)length, "%s %s %.2f [cpu %d%s]",
				shown++ ? " |" : ":", watched[index].role, (double)run / 1000.0 / (double)frames,
				(int)info.lastExecutedCpuId, watched[index].fourth ? ", core 3" : "");
	}
	vita_host_log(line);

	memset(&system, 0, sizeof(system));
	system.size = sizeof(system);
	/* (Vita3K answers with nothing filled in: no core active) */
	if (sceKernelGetSystemInfo(&system) < 0 || !(system.activeCpuMask & 0xf000f))
	{
		have_previous_system = 0;
		snprintf(line, sizeof(line), "core-load: unknown (no idle clocks); fourth core helpers %.2f ms/frame",
			(double)fourth_total / 1000.0 / (double)frames);
		vita_host_log(line);
		return;
	}
	if (have_previous_system && now > previous_report)
	{
		unsigned long long elapsed = now - previous_report;
		unsigned int core;

		length = snprintf(line, sizeof(line), "core-load (busy %% over %.1f s):", (double)elapsed / 1e6);
		for (core = 0; core < 4; core++)
		{
			unsigned long long old_idle = previous_system.cpuInfo[core].idleClock, idle = system.cpuInfo[core].idleClock;

			if (idle < old_idle || (idle - old_idle > elapsed && idle - old_idle - elapsed > 2000u))
				length += snprintf(line + length, sizeof(line) - (size_t)length, " core%u ?", core);
			else
				length += snprintf(line + length, sizeof(line) - (size_t)length, " core%u %u%%", core,
					idle - old_idle >= elapsed ? 0u : (unsigned)(100 - (idle - old_idle) * 100 / elapsed));
		}
		snprintf(line + length, sizeof(line) - (size_t)length, "; active mask 0x%x; fourth core helpers %.2f ms/frame",
			(unsigned)system.activeCpuMask, (double)fourth_total / 1000.0 / (double)frames);
		vita_host_log(line);
	}
	previous_system = system;
	previous_report = now;
	have_previous_system = 1;
}

/* the frame-hitch line's cores (main.c, at each frame's end): each core's
busy share since the last frame's end, from the kernel's idle clocks (one
call a frame), and the watched threads' run times since their last sample
(taken every fourth frame, and after a hitch's report: the window, which
holds the hitch's frame, is named). A hitch whose game thread waited shows
which core was busy meanwhile and with what: the fourth core's helpers
behind a map copy's decompression, or the system there. `describe` 0: the
samples only. The line's length, 0 when the kernel gives no idle clocks
(Vita3K) */
int vita_host_frame_cores(char *line, int size, int describe)
{
	static SceKernelSystemInfo previous;
	static unsigned long long previous_time, threads_time, frames;
	static unsigned long long thread_run[MAXIMUM_WATCHED];
	static int have_previous;
	SceKernelSystemInfo system;
	unsigned long long now = sceKernelGetProcessTimeWide();
	int length = 0, count = __atomic_load_n(&watched_count, __ATOMIC_ACQUIRE), index, sample_threads;

	if (count > MAXIMUM_WATCHED)
		count = MAXIMUM_WATCHED;
	memset(&system, 0, sizeof(system));
	system.size = sizeof(system);
	if (sceKernelGetSystemInfo(&system) < 0 || !(system.activeCpuMask & 0xf000f))
	{
		have_previous = 0;
		return 0;
	}
	if (describe && line && size > 0 && have_previous && now > previous_time)
	{
		unsigned long long elapsed = now - previous_time;
		unsigned int core;
		int shown = 0;

		length = snprintf(line, (size_t)size, "busy over %.1f ms:", (double)elapsed / 1000.0);
		for (core = 0; core < 4 && length < size; core++)
		{
			unsigned long long old_idle = previous.cpuInfo[core].idleClock, idle = system.cpuInfo[core].idleClock;

			if (idle < old_idle || (idle - old_idle > elapsed && idle - old_idle - elapsed > 2000u))
				length += snprintf(line + length, (size_t)(size - length), " core%u ?", core);
			else
				length += snprintf(line + length, (size_t)(size - length), " core%u %u%%", core,
					idle - old_idle >= elapsed ? 0u : (unsigned)(100 - (idle - old_idle) * 100 / elapsed));
		}
		if (threads_time && length < size)
			length += snprintf(line + length, (size_t)(size - length), "; threads' run over the last %.1f ms",
				(double)(now - threads_time) / 1000.0);
		for (index = 0; index < count && threads_time && length < size; index++)
		{
			SceKernelThreadInfo info;
			unsigned long long run;

			if (!__atomic_load_n(&watched[index].ready, __ATOMIC_ACQUIRE))
				continue;
			memset(&info, 0, sizeof(info));
			info.size = sizeof(info);
			if (sceKernelGetThreadInfo(watched[index].thread, &info) < 0)
				continue;
			run = info.runClocks >= thread_run[index] ? info.runClocks - thread_run[index] : 0;
			/* (a thread that ran under a millisecond is left out) */
			if (run >= 1000u)
				length += snprintf(line + length, (size_t)(size - length), "%s %s %.1f ms%s", shown++ ? "," : ":",
					watched[index].role, (double)run / 1000.0, watched[index].fourth ? " [core 3]" : "");
		}
		if (length >= size)
			line[size - 1] = 0;
	}
	previous = system;
	previous_time = now;
	have_previous = 1;
	sample_threads = describe || !(frames++ & 3) || !threads_time;
	if (sample_threads)
	{
		for (index = 0; index < count; index++)
		{
			SceKernelThreadInfo info;

			if (!__atomic_load_n(&watched[index].ready, __ATOMIC_ACQUIRE))
				continue;
			memset(&info, 0, sizeof(info));
			info.size = sizeof(info);
			if (sceKernelGetThreadInfo(watched[index].thread, &info) >= 0)
				thread_run[index] = info.runClocks;
		}
		threads_time = now;
	}
	return length;
}
