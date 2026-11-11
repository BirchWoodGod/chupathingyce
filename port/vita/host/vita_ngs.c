/*
VITA_NGS.C

(perf/vita-audio-hw) The Vita's NGS audio engine (SceNgs: voices of
players, busses, a master buss) measured against this build's own mixer
(port/linux/src/dsound_sdl.c) on the same load, at the start of a run:
HALO_VITA_NGS_BENCH=1 logs, for 8, 16, 32 and 48 voices, the wall time and
the calling thread's own run time (runClocks) of a second of mixing by
each, and whether the output is silent.

The question it answers: whether NGS takes the mixing off the ARM cores
(the owner's "use the Vita's hardware acceleration") or runs it on the
calling thread like our mixer. Its players read 16-bit PCM and Sony's
HE-ADPCM only (not Xbox ADPCM, which every sound of the game is by the
mixer: custom_edition_sounds.c), so a voice here plays 16-bit PCM - the
Xbox ADPCM decoding our mixer does would stay on the CPU in front of it.

vitasdk has no NGS header: the structures below are the layouts the
firmware's library takes (as the Vita3K emulator documents them,
vita3k/ngs/include/ngs/types.h and modules/player.h), checked on the
device by every call's result being logged.
*/

#include <psp2/kernel/cpu.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/sysmodule.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

void vita_host_log(const char *message);
unsigned long long vita_host_time_us(void);
void dsound_sdl_bench(int voices, int mixes, unsigned long frames, unsigned long long (*thread_us)(void),
	double *wall_ms, double *cpu_ms, double *magnitude);
double dsound_sdl_bench_decode(int passes);
void dsound_sdl_bench_pcm(int pcm);

/* ---------- the firmware's NGS (SceNgsUser, libngs.suprx) */

typedef uint32_t ngs_handle;

struct ngs_system_init_params
{
	int32_t max_racks;
	int32_t max_voices;
	int32_t granularity;
	int32_t sample_rate;
	int32_t max_modules;
};

struct ngs_buffer_info
{
	void *data;
	uint32_t size;
};

struct ngs_rack_description
{
	const void *definition;
	int32_t voice_count;
	int32_t channels_per_voice;
	int32_t max_patches_per_input;
	int32_t patches_per_output;
	void *reserved;
};

struct ngs_patch_setup_info
{
	ngs_handle source;
	int32_t source_output_index;
	int32_t source_output_subindex;
	ngs_handle dest;
	int32_t dest_input_index;
};

struct ngs_player_buffer_params
{
	const void *buffer;
	int32_t bytes;
	int16_t loop_count;
	int16_t next_buffer_index;
};

struct ngs_player_params
{
	uint32_t descriptor_id;
	uint32_t descriptor_size;
	struct ngs_player_buffer_params buffers[4];
	float playback_frequency;
	float playback_scalar;
	int32_t lead_in_samples;
	int32_t limit_number_of_samples_played;
	int32_t start_bytes;
	int8_t channels;
	int8_t channel_map[2];
	int8_t type;
	int8_t reserved;
	int8_t start_buffer;
	int8_t padding[2];
};

struct ngs_volume_matrix
{
	float matrix[2][2];
};

#define NGS_PLAYER_PARAMS_ID 0x01015CE6u
#define NGS_VOICE_INIT_BASE 0
#define NGS_MASTER_OUTPUT_MODULE 1

int sceNgsSystemGetRequiredMemorySize(const struct ngs_system_init_params *params, uint32_t *size);
int sceNgsSystemInit(void *memory, uint32_t size, const struct ngs_system_init_params *params, ngs_handle *system);
int sceNgsSystemUpdate(ngs_handle system);
int sceNgsSystemRelease(ngs_handle system);
int sceNgsRackGetRequiredMemorySize(ngs_handle system, const struct ngs_rack_description *description, uint32_t *size);
int sceNgsRackInit(ngs_handle system, struct ngs_buffer_info *memory, const struct ngs_rack_description *description,
	ngs_handle *rack);
int sceNgsRackGetVoiceHandle(ngs_handle rack, uint32_t index, ngs_handle *voice);
int sceNgsRackRelease(ngs_handle rack, void *callback);
int sceNgsVoiceInit(ngs_handle voice, const void *preset, uint32_t flags);
int sceNgsVoicePlay(ngs_handle voice);
int sceNgsVoiceKill(ngs_handle voice);
int sceNgsVoiceLockParams(ngs_handle voice, uint32_t module, uint32_t interface_id, struct ngs_buffer_info *buffer);
int sceNgsVoiceUnlockParams(ngs_handle voice, uint32_t module);
int sceNgsVoiceGetStateData(ngs_handle voice, uint32_t module, void *memory, uint32_t size);
int sceNgsPatchCreateRouting(const struct ngs_patch_setup_info *info, ngs_handle *patch);
int sceNgsVoicePatchSetVolumesMatrix(ngs_handle patch, const struct ngs_volume_matrix *matrix);
int sceNgsVoicePause(ngs_handle voice);
int sceNgsVoiceResume(ngs_handle voice);
int sceNgsVoiceGetInfo(ngs_handle voice, void *info);
int sceNgsVoiceBypassModule(ngs_handle voice, uint32_t module, uint32_t flag);
const void *sceNgsVoiceDefGetMasterBuss(void);
const void *sceNgsVoiceDefGetSimpleVoice(void);

/* ---------- helpers */

static unsigned long long thread_run_us(void)
{
	SceKernelThreadInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	return sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) >= 0 ? (unsigned long long)info.runClocks : 0;
}

static void logf_line(const char *format, ...) __attribute__((format(printf, 1, 2)));

#include <stdarg.h>
static void logf_line(const char *format, ...)
{
	char line[256];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(line, sizeof(line), format, arguments);
	va_end(arguments);
	vita_host_log(line);
}

/* ---------- what the cores 0-2 had to spare (never core 3: the system's)

A thread at the lowest priority on each of cores 0-2 counts loops; the
counts a window yields, against an idle window's, say how much of each core
everything else took meanwhile (the mixing's own thread and any other) */

#define SPARE_CORES 3
static volatile int spare_run = 1;
static volatile unsigned long long spare_counts[SPARE_CORES] __attribute__((aligned(64)));

static int spare_thread(SceSize size, void *argument)
{
	int core = *(int *)argument;

	(void)size;
	while (spare_run)
	{
		int spin;

		for (spin = 0; spin < 64; spin++)
			__asm__ volatile("" ::: "memory");
		spare_counts[core]++;
	}
	return 0;
}

static SceUID spare_threads[SPARE_CORES];

static void spare_start(void)
{
	int core;

	spare_run = 1;
	for (core = 0; core < SPARE_CORES; core++)
	{
		spare_threads[core] = sceKernelCreateThread("ngs bench spare", spare_thread, 191, 0x1000, 0,
			SCE_KERNEL_CPU_MASK_USER_0 << core, NULL);
		if (spare_threads[core] >= 0)
			sceKernelStartThread(spare_threads[core], sizeof(core), &core);
	}
}

static void spare_stop(void)
{
	int core;

	spare_run = 0;
	for (core = 0; core < SPARE_CORES; core++)
		if (spare_threads[core] >= 0)
		{
			sceKernelWaitThreadEnd(spare_threads[core], NULL, NULL);
			sceKernelDeleteThread(spare_threads[core]);
		}
}

static void spare_take(unsigned long long counts[SPARE_CORES])
{
	int core;

	for (core = 0; core < SPARE_CORES; core++)
		counts[core] = spare_counts[core];
}

/* counts a microsecond of an idle core (spare_calibrate) */
static double spare_rate[SPARE_CORES];

static void spare_calibrate(void)
{
	unsigned long long before[SPARE_CORES], after[SPARE_CORES], from = vita_host_time_us(), took;
	int core;

	spare_take(before);
	sceKernelDelayThread(300000);
	spare_take(after);
	took = vita_host_time_us() - from;
	for (core = 0; core < SPARE_CORES; core++)
		spare_rate[core] = took ? (double)(after[core] - before[core]) / (double)took : 0.0;
	logf_line("ngs bench: idle cores 0-2: %.1f %.1f %.1f counts/us", spare_rate[0], spare_rate[1], spare_rate[2]);
}

/* the milliseconds of each core others took between the two counts, over took us */
static void spare_report(const char *what, const unsigned long long before[SPARE_CORES], unsigned long long took)
{
	unsigned long long after[SPARE_CORES];
	double used[SPARE_CORES], total = 0.0;
	int core;

	spare_take(after);
	for (core = 0; core < SPARE_CORES; core++)
	{
		double spare_us = spare_rate[core] > 0.0 ? (double)(after[core] - before[core]) / spare_rate[core] : 0.0;

		used[core] = ((double)took - spare_us) / 1000.0;
		if (used[core] < 0.0)
			used[core] = 0.0;
		total += used[core];
	}
	logf_line("ngs bench:   %s: cores 0-2 busy %.1f / %.1f / %.1f ms (sum %.1f ms) in %.1f ms", what, used[0], used[1], used[2],
		total, (double)took / 1000.0);
}

/* ---------- the NGS run */

enum { BENCH_GRANULARITY = 512, BENCH_RATE = 48000, BENCH_MAXIMUM_VOICES = 64 };

/* a second of 22050 Hz mono 16-bit noise-ish PCM, looped by the players */
static int16_t bench_pcm[22050];

static int ngs_run(int voices, int updates, int update_volumes, double *wall_ms, double *cpu_ms, double *magnitude)
{
	struct ngs_system_init_params params = { 2, BENCH_MAXIMUM_VOICES + 1, BENCH_GRANULARITY, BENCH_RATE, 14 };
	struct ngs_rack_description master_description, voice_description;
	struct ngs_buffer_info master_memory = { 0 }, voice_memory = { 0 };
	ngs_handle system = 0, master_rack = 0, voice_rack = 0, master = 0;
	ngs_handle patches[BENCH_MAXIMUM_VOICES];
	static int16_t output[BENCH_GRANULARITY * 2];
	void *system_memory = NULL;
	uint32_t size = 0;
	int result, voice, update, ok = 0;
	unsigned long long wall, cpu, spare_before[SPARE_CORES];
	double sum = 0.0;

	result = sceNgsSystemGetRequiredMemorySize(&params, &size);
	if (result < 0 || !size)
	{
		logf_line("ngs bench: system size 0x%08x (%u)", (unsigned)result, (unsigned)size);
		return 0;
	}
	system_memory = memalign(256, size);
	result = system_memory ? sceNgsSystemInit(system_memory, size, &params, &system) : -1;
	if (result < 0)
	{
		logf_line("ngs bench: system init 0x%08x (%u bytes)", (unsigned)result, (unsigned)size);
		goto done;
	}
	memset(&master_description, 0, sizeof(master_description));
	master_description.definition = sceNgsVoiceDefGetMasterBuss();
	master_description.voice_count = 1;
	master_description.channels_per_voice = 2;
	master_description.max_patches_per_input = BENCH_MAXIMUM_VOICES;
	master_description.patches_per_output = 0;
	result = sceNgsRackGetRequiredMemorySize(system, &master_description, &master_memory.size);
	master_memory.data = result >= 0 ? memalign(256, master_memory.size) : NULL;
	result = master_memory.data ? sceNgsRackInit(system, &master_memory, &master_description, &master_rack) : result;
	if (result < 0 || sceNgsRackGetVoiceHandle(master_rack, 0, &master) < 0)
	{
		logf_line("ngs bench: master rack 0x%08x (%u bytes)", (unsigned)result, (unsigned)master_memory.size);
		goto done;
	}
	memset(&voice_description, 0, sizeof(voice_description));
	voice_description.definition = sceNgsVoiceDefGetSimpleVoice();
	voice_description.voice_count = voices;
	voice_description.channels_per_voice = 2;
	voice_description.max_patches_per_input = 0;
	voice_description.patches_per_output = 1;
	result = sceNgsRackGetRequiredMemorySize(system, &voice_description, &voice_memory.size);
	voice_memory.data = result >= 0 ? memalign(256, voice_memory.size) : NULL;
	result = voice_memory.data ? sceNgsRackInit(system, &voice_memory, &voice_description, &voice_rack) : result;
	if (result < 0)
	{
		logf_line("ngs bench: voice rack 0x%08x (%u bytes)", (unsigned)result, (unsigned)voice_memory.size);
		goto done;
	}
	for (voice = 0; voice < voices; voice++)
	{
		ngs_handle handle = 0;
		struct ngs_buffer_info buffer = { 0 };
		struct ngs_patch_setup_info patch = { 0 };
		struct ngs_volume_matrix matrix = { { { 0.5f, 0.0f }, { 0.0f, 0.5f } } };

		result = sceNgsRackGetVoiceHandle(voice_rack, (uint32_t)voice, &handle);
		if (result >= 0)
			result = sceNgsVoiceInit(handle, NULL, NGS_VOICE_INIT_BASE);
		if (result >= 0)
			result = sceNgsVoiceLockParams(handle, 0, NGS_PLAYER_PARAMS_ID, &buffer);
		if (result >= 0 && buffer.data && buffer.size >= sizeof(struct ngs_player_params))
		{
			struct ngs_player_params *player = (struct ngs_player_params *)buffer.data;

			memset(player, 0, sizeof(*player));
			player->descriptor_id = NGS_PLAYER_PARAMS_ID;
			player->descriptor_size = sizeof(*player);
			player->buffers[0].buffer = bench_pcm;
			player->buffers[0].bytes = sizeof(bench_pcm);
			player->buffers[0].loop_count = -1;
			player->buffers[0].next_buffer_index = -1;
			player->playback_frequency = 22050.0f;
			player->playback_scalar = 1.0f + (float)(voice * 397 % 4000 - 2000) / 22050.0f;
			player->channels = 1;
			player->channel_map[0] = 0;
			player->channel_map[1] = 0;
			player->type = 0;
			result = sceNgsVoiceUnlockParams(handle, 0);
		}
		else if (result >= 0)
		{
			logf_line("ngs bench: player params buffer %p, %u bytes (want %u)", buffer.data, (unsigned)buffer.size,
				(unsigned)sizeof(struct ngs_player_params));
			result = -1;
		}
		if (result >= 0)
		{
			patch.source = handle;
			patch.source_output_index = 0;
			patch.source_output_subindex = 0;
			patch.dest = master;
			patch.dest_input_index = 0;
			result = sceNgsPatchCreateRouting(&patch, &patches[voice]);
		}
		if (result >= 0)
			result = sceNgsVoicePatchSetVolumesMatrix(patches[voice], &matrix);
		if (result >= 0)
			result = sceNgsVoicePlay(handle);
		if (result < 0)
		{
			logf_line("ngs bench: voice %d setup 0x%08x", voice, (unsigned)result);
			goto done;
		}
	}
	result = sceNgsVoiceInit(master, NULL, NGS_VOICE_INIT_BASE);
	if (result >= 0)
		result = sceNgsVoicePlay(master);
	if (result < 0)
	{
		logf_line("ngs bench: master play 0x%08x", (unsigned)result);
		goto done;
	}
	spare_take(spare_before);
	wall = vita_host_time_us();
	cpu = thread_run_us();
	for (update = 0; update < updates; update++)
	{
		if (update_volumes)
		{
			/* (the game's per-frame 3D: every voice's gains anew) */
			for (voice = 0; voice < voices; voice++)
			{
				float pan = (float)((voice + update) % 16) / 16.0f;
				struct ngs_volume_matrix matrix = { { { 0.5f * (1.0f - pan), 0.0f }, { 0.0f, 0.5f * pan } } };

				sceNgsVoicePatchSetVolumesMatrix(patches[voice], &matrix);
			}
		}
		result = sceNgsSystemUpdate(system);
		sceNgsVoiceGetStateData(master, NGS_MASTER_OUTPUT_MODULE, output, sizeof(output));
		if (update == updates / 2)
		{
			int index;

			for (index = 0; index < BENCH_GRANULARITY * 2; index++)
				sum += abs(output[index]) / 32768.0;
		}
	}
	*wall_ms = (double)(vita_host_time_us() - wall) / 1000.0;
	*cpu_ms = (double)(thread_run_us() - cpu) / 1000.0;
	*magnitude = sum;
	spare_report(update_volumes ? "NGS + volumes" : "NGS", spare_before, vita_host_time_us() - wall);
	if (result < 0)
		logf_line("ngs bench: update 0x%08x", (unsigned)result);
	ok = 1;
done:
	if (voice_rack)
		sceNgsRackRelease(voice_rack, NULL);
	if (master_rack)
		sceNgsRackRelease(master_rack, NULL);
	if (system)
		sceNgsSystemRelease(system);
	free(voice_memory.data);
	free(master_memory.data);
	free(system_memory);
	return ok;
}

void vita_ngs_bench(void)
{
	static const int counts[] = { 8, 16, 32, 48 };
	int loaded, index, sample;
	/* a second of output: 94 updates of 512 frames at 48 kHz */
	const int updates = BENCH_RATE / BENCH_GRANULARITY;

	{
		uint32_t seed = 777;

		for (sample = 0; sample < (int)(sizeof(bench_pcm) / sizeof(bench_pcm[0])); sample++)
		{
			seed = seed * 1103515245u + 12345u;
			bench_pcm[sample] = (int16_t)((int)(seed >> 16) % 16000 - 8000);
		}
	}
	/* (the bench's thread on core 0, the counters on 0-2 below it) */
	sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_0);
	sceKernelDelayThread(1000);
	spare_start();
	spare_calibrate();
	logf_line("ngs bench: Xbox ADPCM decoding alone: %.2f us a 64-sample block (%.1f ns a sample)",
		dsound_sdl_bench_decode(200), dsound_sdl_bench_decode(200) * 1000.0 / 64.0);
	loaded = sceSysmoduleLoadModule(SCE_SYSMODULE_NGS);
	logf_line("ngs bench: load SCE_SYSMODULE_NGS 0x%08x; thread on cpu mask 0x%x", (unsigned)loaded,
		(unsigned)sceKernelGetThreadCpuAffinityMask(sceKernelGetThreadId()));
	for (index = 0; index < (int)(sizeof(counts) / sizeof(counts[0])); index++)
	{
		double wall = 0, cpu = 0, magnitude = 0;
		unsigned long long spare_before[SPARE_CORES], from;

		spare_take(spare_before);
		from = vita_host_time_us();
		dsound_sdl_bench(counts[index], updates, BENCH_GRANULARITY, thread_run_us, &wall, &cpu, &magnitude);
		spare_report("our mixer", spare_before, vita_host_time_us() - from);
		{
			/* (the same voices as 16-bit PCM: the mixing without the decoding) */
			double pcm_wall = 0, pcm_cpu = 0, pcm_magnitude = 0;

			dsound_sdl_bench_pcm(1);
			dsound_sdl_bench(counts[index], updates, BENCH_GRANULARITY, thread_run_us, &pcm_wall, &pcm_cpu, &pcm_magnitude);
			dsound_sdl_bench_pcm(0);
			logf_line("ngs bench: OUR MIXER %d voices as 16-bit PCM (no decoding): 1 s in %.2f ms wall", counts[index], pcm_wall);
		}
		logf_line("ngs bench: OUR MIXER %d voices (xbox adpcm 22 kHz, 3D, pitch): 1 s of audio in %.2f ms wall, %.2f ms "
			"thread run (%.1f%% of a core), output %.1f", counts[index], wall, cpu, cpu / 10.0, magnitude);
		if (loaded < 0)
			continue;
		if (ngs_run(counts[index], updates, 0, &wall, &cpu, &magnitude))
			logf_line("ngs bench: NGS %d voices (pcm 22 kHz, pitch, fixed volumes): 1 s of audio in %.2f ms wall, %.2f ms "
				"thread run (%.1f%% of a core), output %.1f", counts[index], wall, cpu, cpu / 10.0, magnitude);
		if (ngs_run(counts[index], updates, 1, &wall, &cpu, &magnitude))
			logf_line("ngs bench: NGS %d voices (+ volumes set every update): 1 s in %.2f ms wall, %.2f ms thread run "
				"(%.1f%% of a core), output %.1f", counts[index], wall, cpu, cpu / 10.0, magnitude);
	}
	{
		/* (an idle window again: nothing left running) */
		unsigned long long spare_before[SPARE_CORES], from;

		spare_take(spare_before);
		from = vita_host_time_us();
		sceKernelDelayThread(200000);
		spare_report("idle after", spare_before, vita_host_time_us() - from);
	}
	spare_stop();
	if (loaded >= 0)
		sceSysmoduleUnloadModule(SCE_SYSMODULE_NGS);
	sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_0 | SCE_KERNEL_CPU_MASK_USER_1 |
		SCE_KERNEL_CPU_MASK_USER_2);
}

/* ---------- the backend (port/linux/src/dsound_sdl.c, HALO_VITA_NGS=1)

The mixer's voices played by NGS: a rack of Simple voices (a PCM player
each) patched to the master buss, one update a granule of 512 frames from
the mixer's thread. A voice's buffers are its stream's packets as the mixer
decoded them (16-bit PCM, the stream's channels), at most four chained (the
player's four buffers: the game queues up to four packets a stream); its
gains a patch's volume matrix, its pitch the player's frequency.

Before it is used, vita_ngs_open checks on the device what the layouts
above only guess (vitasdk has no NGS header): where a mono and a stereo
player's channels reach the output for each entry of a patch's matrix and
at what level, whether writing a playing voice's parameters again keeps
its place (the backend writes them for each new packet and pitch), and
that a chain of two buffers is played through and the voice ends. Anything
not as it must be: vita_ngs_open fails, said in halo.log, and the mixer
mixes every voice itself as before. */

#define NGS_VOICE_STATE_ACTIVE 1u
#define NGS_MAXIMUM_BACKEND_VOICES 64

struct ngs_voice_info
{
	uint32_t voice_state;
	uint32_t num_modules;
	uint32_t num_inputs;
	uint32_t num_outputs;
	uint32_t num_patches_per_output;
	uint32_t update_passed;
	/* (room: the firmware's structure may be longer than the emulator's) */
	uint32_t reserved[26];
};

struct ngs_player_states
{
	int32_t byte_position;
	int32_t buffer;
	int32_t samples_since_key_on;
	int32_t bytes_since_key_on;
	int32_t samples_total;
	int32_t bytes_total;
	/* (exactly this size: the firmware gives nothing for another, dev Vita Nov 11) */
};

static struct
{
	int open;
	ngs_handle system, master_rack, voice_rack, master;
	void *system_memory, *master_memory, *voice_memory;
	int voices;
	ngs_handle voice[NGS_MAXIMUM_BACKEND_VOICES];
	ngs_handle patch[NGS_MAXIMUM_BACKEND_VOICES];
	/* (calibration) the matrix entry that takes source channel c to output o */
	int entry_row[2][2], entry_column[2][2];
	/* the output's level for a matrix of 1 (the master's 16-bit full scale) */
	float unity;
	/* the playing voice's player parameters last written */
	struct ngs_player_params params[NGS_MAXIMUM_BACKEND_VOICES];
	unsigned long long update_us, updates;
	/* the Simple voice's modules bypassed after each init (bit n: module n) */
	unsigned bypass_mask;
} ngs_backend;

/* a voice made ready to play again, its modules bypassed as calibration_modules found */
static int backend_voice_init(int voice)
{
	int result = sceNgsVoiceInit(ngs_backend.voice[voice], NULL, NGS_VOICE_INIT_BASE), module;

	for (module = 1; result >= 0 && module <= 5; module++)
		sceNgsVoiceBypassModule(ngs_backend.voice[voice], (uint32_t)module, (ngs_backend.bypass_mask >> module) & 1 ? 2 : 0);
	return result;
}

static int backend_write_params(int voice, const struct ngs_player_params *params)
{
	struct ngs_buffer_info buffer = { 0 };
	int result = sceNgsVoiceLockParams(ngs_backend.voice[voice], 0, NGS_PLAYER_PARAMS_ID, &buffer);

	if (result < 0)
		return result;
	if (!buffer.data || buffer.size < sizeof(*params))
	{
		sceNgsVoiceUnlockParams(ngs_backend.voice[voice], 0);
		return -1;
	}
	memcpy(buffer.data, params, sizeof(*params));
	return sceNgsVoiceUnlockParams(ngs_backend.voice[voice], 0);
}

static void backend_params_make(struct ngs_player_params *params, int channels, float frequency)
{
	int slot;

	memset(params, 0, sizeof(*params));
	params->descriptor_id = NGS_PLAYER_PARAMS_ID;
	params->descriptor_size = sizeof(*params);
	for (slot = 0; slot < 4; slot++)
		params->buffers[slot].next_buffer_index = -1;
	params->playback_frequency = frequency;
	params->playback_scalar = 1.0f;
	params->channels = (int8_t)channels;
	params->channel_map[0] = 0;
	params->channel_map[1] = channels == 2 ? 1 : 0;
	params->type = 0;
}

static int backend_matrix(int voice, int channels, float left, float right)
{
	struct ngs_volume_matrix matrix;

	memset(&matrix, 0, sizeof(matrix));
	if (channels == 1)
	{
		matrix.matrix[ngs_backend.entry_row[0][0]][ngs_backend.entry_column[0][0]] = left;
		matrix.matrix[ngs_backend.entry_row[0][1]][ngs_backend.entry_column[0][1]] = right;
	}
	else
	{
		matrix.matrix[ngs_backend.entry_row[0][0]][ngs_backend.entry_column[0][0]] = left;
		matrix.matrix[ngs_backend.entry_row[1][1]][ngs_backend.entry_column[1][1]] = right;
	}
	return sceNgsVoicePatchSetVolumesMatrix(ngs_backend.patch[voice], &matrix);
}

static int backend_update(int16_t *output)
{
	unsigned long long from = vita_host_time_us();
	int result = sceNgsSystemUpdate(ngs_backend.system);

	if (result >= 0)
		result = sceNgsVoiceGetStateData(ngs_backend.master, NGS_MASTER_OUTPUT_MODULE, output,
			BENCH_GRANULARITY * 2 * sizeof(int16_t));
	ngs_backend.update_us += vita_host_time_us() - from;
	ngs_backend.updates++;
	return result;
}

static void backend_close(void)
{
	if (ngs_backend.voice_rack)
		sceNgsRackRelease(ngs_backend.voice_rack, NULL);
	if (ngs_backend.master_rack)
		sceNgsRackRelease(ngs_backend.master_rack, NULL);
	if (ngs_backend.system)
		sceNgsSystemRelease(ngs_backend.system);
	free(ngs_backend.voice_memory);
	free(ngs_backend.master_memory);
	free(ngs_backend.system_memory);
	memset(&ngs_backend, 0, sizeof(ngs_backend));
}

/* (calibration) the output's mean left and right over the last of three updates
of voice 0 playing buffer with the matrix entry [row][column] at 1 (row < 0: as set) */
static int calibration_play(const int16_t *pcm, int channels, int frames, int row, int column, double *left, double *right)
{
	static int16_t output[BENCH_GRANULARITY * 2];
	struct ngs_volume_matrix matrix;
	int update, index;

	backend_params_make(&ngs_backend.params[0], channels, 48000.0f);
	ngs_backend.params[0].buffers[0].buffer = pcm;
	ngs_backend.params[0].buffers[0].bytes = frames * channels * 2;
	ngs_backend.params[0].buffers[0].loop_count = -1;
	sceNgsVoiceKill(ngs_backend.voice[0]);
	if (backend_voice_init(0) < 0 || backend_write_params(0, &ngs_backend.params[0]) < 0)
		return 0;
	if (row >= 0)
	{
		memset(&matrix, 0, sizeof(matrix));
		matrix.matrix[row][column] = 1.0f;
		if (sceNgsVoicePatchSetVolumesMatrix(ngs_backend.patch[0], &matrix) < 0)
			return 0;
	}
	if (sceNgsVoicePlay(ngs_backend.voice[0]) < 0)
		return 0;
	for (update = 0; update < 3; update++)
		if (backend_update(output) < 0)
			return 0;
	*left = *right = 0.0;
	for (index = 0; index < BENCH_GRANULARITY; index++)
	{
		*left += output[index * 2] / 32768.0;
		*right += output[index * 2 + 1] / 32768.0;
	}
	*left /= BENCH_GRANULARITY;
	*right /= BENCH_GRANULARITY;
	return 1;
}

static int16_t calibration_pcm[4096 * 2];

/* (calibration) a 48 kHz tone's level out against in, dB, on voice 0 with its modules as they are */
static double calibration_tone(double frequency, double rate)
{
	static int16_t output[BENCH_GRANULARITY * 2];
	double in = 0.0, out = 0.0;
	int sample, update;

	/* whole periods in the buffer (it loops): the frequency made a multiple of rate/4096 */
	frequency = (double)(int)(frequency * 4096.0 / rate + 0.5) * rate / 4096.0;
	for (sample = 0; sample < 4096; sample++)
	{
		double value = 0.5 * sin(2.0 * 3.14159265358979 * frequency * sample / rate);

		calibration_pcm[sample] = (int16_t)(value * 32767.0);
		in += value * value;
	}
	in /= 4096.0;
	backend_params_make(&ngs_backend.params[0], 1, (float)rate);
	ngs_backend.params[0].buffers[0].buffer = calibration_pcm;
	ngs_backend.params[0].buffers[0].bytes = 4096 * 2;
	ngs_backend.params[0].buffers[0].loop_count = -1;
	sceNgsVoiceKill(ngs_backend.voice[0]);
	backend_voice_init(0);
	backend_write_params(0, &ngs_backend.params[0]);
	backend_matrix(0, 1, 1.0f, 0.0f);
	sceNgsVoicePlay(ngs_backend.voice[0]);
	for (update = 0; update < 8; update++)
	{
		int index;

		backend_update(output);
		if (update < 4)
			continue;
		for (index = 0; index < BENCH_GRANULARITY; index++)
		{
			double value = output[index * 2] / 32768.0;

			out += value * value;
		}
	}
	out /= 4.0 * BENCH_GRANULARITY;
	return 10.0 * log10((out > 1e-20 ? out : 1e-20) / in);
}

/* (calibration) the response at a few frequencies: the Simple voice's modules
after its player (equalizer, envelope, pauser, two filters) as their
defaults leave them, then each bypassed in turn; the ones that bend it are
bypassed on every voice (the game's sound has no such filters) */
static void calibration_modules(void)
{
	static const double frequencies[] = { 60.0, 250.0, 1000.0, 4000.0, 8000.0, 12000.0, 16000.0 };
	char line[256];
	int module, index, n;
	double flat[7];

	for (module = 0; module <= 6; module++)
	{
		/* (module 6: all of 1, 2, 4, 5 bypassed - the pauser kept) */
		ngs_backend.bypass_mask = module == 6 ? 0x36u : module ? 1u << module : 0u;
		n = snprintf(line, sizeof(line), "ngs: calibration: response (dB, 48 kHz tones) %s:",
			module == 0 ? "as it is" : module == 6 ? "modules 1 2 4 5 bypassed" : "one module bypassed");
		if (module > 0 && module < 6)
			n += snprintf(line + n, sizeof(line) - n, " [%d]", module);
		for (index = 0; index < 7; index++)
		{
			double level = calibration_tone(frequencies[index], 48000.0);

			if (module == 6)
				flat[index] = level;
			n += snprintf(line + n, sizeof(line) - n, " %.0f %+.2f", frequencies[index], level);
		}
		logf_line("%s", line);
	}
	{
		/* (with them bypassed) a 22050 Hz voice's tones: the resampler's own */
		n = snprintf(line, sizeof(line), "ngs: calibration: response (dB) of a 22050 Hz voice, modules bypassed:");
		for (index = 0; index < 6; index++)
			n += snprintf(line + n, sizeof(line) - n, " %.0f %+.2f", frequencies[index] < 10000.0 ? frequencies[index] : 10000.0,
				calibration_tone(frequencies[index] < 10000.0 ? frequencies[index] : 10000.0, 22050.0));
		logf_line("%s", line);
	}
	(void)flat;
	/* (kept: 1 2 4 5 bypassed) */
	ngs_backend.bypass_mask = 0x36u;
}

static int backend_calibrate(void)
{
	double level[2][2][2][2]; /* [channels - 1][row][column][output] */
	int channels, row, column, sample, found;
	double expected[2] = { 0.5, -0.25 };

	/* constant samples: mono 0.5; stereo left 0.5, right -0.25 */
	for (channels = 1; channels <= 2; channels++)
	{
		for (sample = 0; sample < 4096; sample++)
		{
			if (channels == 1)
				calibration_pcm[sample] = 16384;
			else
			{
				calibration_pcm[sample * 2] = 16384;
				calibration_pcm[sample * 2 + 1] = -8192;
			}
		}
		for (row = 0; row < 2; row++)
			for (column = 0; column < 2; column++)
				if (!calibration_play(calibration_pcm, channels, channels == 1 ? 4096 : 2048, row, column,
					&level[channels - 1][row][column][0], &level[channels - 1][row][column][1]))
				{
					logf_line("ngs: calibration: a play failed (channels %d, entry %d %d)", channels, row, column);
					return 0;
				}
		logf_line("ngs: calibration %s: entry [0][0] -> L %.3f R %.3f, [0][1] -> %.3f %.3f, [1][0] -> %.3f %.3f, [1][1] -> %.3f %.3f",
			channels == 1 ? "mono 0.5" : "stereo 0.5/-0.25",
			level[channels - 1][0][0][0], level[channels - 1][0][0][1], level[channels - 1][0][1][0], level[channels - 1][0][1][1],
			level[channels - 1][1][0][0], level[channels - 1][1][0][1], level[channels - 1][1][1][0], level[channels - 1][1][1][1]);
	}
	/* mono: the entries that put the sample on the left alone and on the right alone */
	found = 0;
	for (row = 0; row < 2; row++)
		for (column = 0; column < 2; column++)
		{
			double l = level[0][row][column][0], r = level[0][row][column][1];

			if (l > 0.3 && fabs(r) < 0.01 && !(found & 1))
				ngs_backend.entry_row[0][0] = row, ngs_backend.entry_column[0][0] = column, found |= 1, ngs_backend.unity = (float)(l / 0.5);
			else if (r > 0.3 && fabs(l) < 0.01 && !(found & 2))
				ngs_backend.entry_row[0][1] = row, ngs_backend.entry_column[0][1] = column, found |= 2;
		}
	if (found != 3)
	{
		logf_line("ngs: calibration: no matrix entry takes a mono voice to one side alone");
		return 0;
	}
	/* stereo: source left to the left output, source right to the right output */
	found = 0;
	for (row = 0; row < 2; row++)
		for (column = 0; column < 2; column++)
		{
			double l = level[1][row][column][0], r = level[1][row][column][1];

			/* (the source's left goes where a mono voice's does) */
			if (fabs(l - expected[0] * ngs_backend.unity) < 0.02 && fabs(r) < 0.01 &&
				ngs_backend.entry_row[0][0] == row && ngs_backend.entry_column[0][0] == column)
				found |= 1;
			if (fabs(r - expected[1] * ngs_backend.unity) < 0.02 && fabs(l) < 0.01)
				ngs_backend.entry_row[1][1] = row, ngs_backend.entry_column[1][1] = column, found |= 2;
		}
	if (found != 3 || ngs_backend.unity < 0.9f || ngs_backend.unity > 1.1f)
	{
		logf_line("ngs: calibration: stereo channels not where expected (found %d) or unity level %.3f", found,
			(double)ngs_backend.unity);
		return 0;
	}
	{
		/* a playing voice's parameters written again: its place kept */
		struct ngs_player_states before, after;
		static int16_t output[BENCH_GRANULARITY * 2];
		int update;

		for (sample = 0; sample < 4096; sample++)
			calibration_pcm[sample] = (int16_t)(sample * 4);
		backend_params_make(&ngs_backend.params[0], 1, 48000.0f);
		ngs_backend.params[0].buffers[0].buffer = calibration_pcm;
		ngs_backend.params[0].buffers[0].bytes = 4096 * 2;
		ngs_backend.params[0].buffers[0].loop_count = 0;
		sceNgsVoiceKill(ngs_backend.voice[0]);
		backend_voice_init(0);
		backend_write_params(0, &ngs_backend.params[0]);
		backend_matrix(0, 1, 1.0f, 0.0f);
		sceNgsVoicePlay(ngs_backend.voice[0]);
		for (update = 0; update < 3; update++)
			backend_update(output);
		memset(&before, 0, sizeof(before));
		memset(&after, 0, sizeof(after));
		sceNgsVoiceGetStateData(ngs_backend.voice[0], 0, &before, sizeof(before));
		backend_write_params(0, &ngs_backend.params[0]);
		backend_update(output);
		sceNgsVoiceGetStateData(ngs_backend.voice[0], 0, &after, sizeof(after));
		logf_line("ngs: calibration: params written again while playing: byte position %d -> %d (buffer %d -> %d), "
			"first sample after %d (a ramp of 4 a frame: expect ~%d)", before.byte_position, after.byte_position,
			before.buffer, after.buffer, output[0], before.byte_position / 2 * 4);
		if (after.byte_position != before.byte_position + BENCH_GRANULARITY * 2 || after.buffer != before.buffer)
		{
			logf_line("ngs: calibration: a parameter write moved the voice: not used");
			return 0;
		}
	}
	{
		/* a chain of two buffers of 768 frames: through the second by the third update, then ended */
		struct ngs_player_states state;
		struct ngs_voice_info info;
		static int16_t output[BENCH_GRANULARITY * 2];
		int update, buffer_seen[6], active_seen[6];

		for (sample = 0; sample < 1536; sample++)
			calibration_pcm[sample] = (int16_t)(sample < 768 ? 8000 : -8000);
		backend_params_make(&ngs_backend.params[0], 1, 48000.0f);
		ngs_backend.params[0].buffers[2].buffer = calibration_pcm;
		ngs_backend.params[0].buffers[2].bytes = 768 * 2;
		ngs_backend.params[0].buffers[2].next_buffer_index = 1;
		ngs_backend.params[0].buffers[1].buffer = calibration_pcm + 768;
		ngs_backend.params[0].buffers[1].bytes = 768 * 2;
		ngs_backend.params[0].start_buffer = 2;
		sceNgsVoiceKill(ngs_backend.voice[0]);
		backend_voice_init(0);
		backend_write_params(0, &ngs_backend.params[0]);
		backend_matrix(0, 1, 1.0f, 0.0f);
		sceNgsVoicePlay(ngs_backend.voice[0]);
		for (update = 0; update < 5; update++)
		{
			backend_update(output);
			memset(&state, 0, sizeof(state));
			memset(&info, 0, sizeof(info));
			sceNgsVoiceGetStateData(ngs_backend.voice[0], 0, &state, sizeof(state));
			sceNgsVoiceGetInfo(ngs_backend.voice[0], &info);
			buffer_seen[update] = state.buffer;
			active_seen[update] = (int)info.voice_state;
		}
		logf_line("ngs: calibration: chain 2 -> 1 (768 frames each): buffers %d %d %d %d %d, voice states 0x%x 0x%x 0x%x 0x%x "
			"0x%x, last output %d", buffer_seen[0], buffer_seen[1], buffer_seen[2], buffer_seen[3], buffer_seen[4],
			active_seen[0], active_seen[1], active_seen[2], active_seen[3], active_seen[4], output[BENCH_GRANULARITY * 2 - 2]);
		if (buffer_seen[0] != 2 || buffer_seen[1] != 1 || (active_seen[4] & NGS_VOICE_STATE_ACTIVE))
		{
			logf_line("ngs: calibration: a chain did not play through and end: not used");
			return 0;
		}
	}
	calibration_modules();
	sceNgsVoiceKill(ngs_backend.voice[0]);
	logf_line("ngs: calibration OK: mono L [%d][%d] R [%d][%d], stereo L [%d][%d] R [%d][%d], unity %.3f",
		ngs_backend.entry_row[0][0], ngs_backend.entry_column[0][0], ngs_backend.entry_row[0][1], ngs_backend.entry_column[0][1],
		ngs_backend.entry_row[0][0], ngs_backend.entry_column[0][0], ngs_backend.entry_row[1][1], ngs_backend.entry_column[1][1],
		(double)ngs_backend.unity);
	return 1;
}

int vita_ngs_open(int voices)
{
	struct ngs_system_init_params params = { 2, NGS_MAXIMUM_BACKEND_VOICES + 1, BENCH_GRANULARITY, BENCH_RATE, 14 };
	struct ngs_rack_description description;
	struct ngs_buffer_info memory;
	uint32_t size = 0;
	int result, voice;
	static int loaded = -1;

	if (ngs_backend.open)
		return ngs_backend.voices;
	if (voices > NGS_MAXIMUM_BACKEND_VOICES)
		voices = NGS_MAXIMUM_BACKEND_VOICES;
	if (loaded < 0)
		loaded = sceSysmoduleLoadModule(SCE_SYSMODULE_NGS) >= 0;
	if (!loaded)
	{
		logf_line("ngs: the NGS module did not load");
		return 0;
	}
	result = sceNgsSystemGetRequiredMemorySize(&params, &size);
	ngs_backend.system_memory = result >= 0 ? memalign(256, size) : NULL;
	result = ngs_backend.system_memory ? sceNgsSystemInit(ngs_backend.system_memory, size, &params, &ngs_backend.system) : -1;
	if (result < 0)
		goto failed;
	memset(&description, 0, sizeof(description));
	description.definition = sceNgsVoiceDefGetMasterBuss();
	description.voice_count = 1;
	description.channels_per_voice = 2;
	description.max_patches_per_input = NGS_MAXIMUM_BACKEND_VOICES;
	memory.size = 0;
	result = sceNgsRackGetRequiredMemorySize(ngs_backend.system, &description, &memory.size);
	memory.data = ngs_backend.master_memory = result >= 0 ? memalign(256, memory.size) : NULL;
	result = memory.data ? sceNgsRackInit(ngs_backend.system, &memory, &description, &ngs_backend.master_rack) : -1;
	if (result < 0 || sceNgsRackGetVoiceHandle(ngs_backend.master_rack, 0, &ngs_backend.master) < 0)
		goto failed;
	memset(&description, 0, sizeof(description));
	description.definition = sceNgsVoiceDefGetSimpleVoice();
	description.voice_count = voices;
	description.channels_per_voice = 2;
	description.patches_per_output = 1;
	memory.size = 0;
	result = sceNgsRackGetRequiredMemorySize(ngs_backend.system, &description, &memory.size);
	memory.data = ngs_backend.voice_memory = result >= 0 ? memalign(256, memory.size) : NULL;
	result = memory.data ? sceNgsRackInit(ngs_backend.system, &memory, &description, &ngs_backend.voice_rack) : -1;
	if (result < 0)
		goto failed;
	for (voice = 0; voice < voices; voice++)
	{
		struct ngs_patch_setup_info patch = { 0 };

		result = sceNgsRackGetVoiceHandle(ngs_backend.voice_rack, (uint32_t)voice, &ngs_backend.voice[voice]);
		if (result >= 0)
			result = sceNgsVoiceInit(ngs_backend.voice[voice], NULL, NGS_VOICE_INIT_BASE);
		patch.source = ngs_backend.voice[voice];
		patch.dest = ngs_backend.master;
		if (result >= 0)
			result = sceNgsPatchCreateRouting(&patch, &ngs_backend.patch[voice]);
		if (result < 0)
			goto failed;
	}
	ngs_backend.voices = voices;
	result = sceNgsVoiceInit(ngs_backend.master, NULL, NGS_VOICE_INIT_BASE);
	if (result >= 0)
		result = sceNgsVoicePlay(ngs_backend.master);
	if (result < 0)
		goto failed;
	if (!backend_calibrate())
	{
		backend_close();
		return 0;
	}
	/* (calibration_modules: the Simple voice's equalizer, envelope and filters
	off on every voice from its next start - the pauser kept for sceNgsVoicePause) */
	ngs_backend.open = 1;
	logf_line("ngs: open, %d voices (system %u bytes, voice rack %u bytes)", voices, (unsigned)size, (unsigned)memory.size);
	return voices;
failed:
	logf_line("ngs: setup failed 0x%08x", (unsigned)result);
	backend_close();
	return 0;
}

/* a voice (re)started on its stream's chain: buffers[slot] = { data, bytes, next slot or -1 }, from first at start_bytes */
int vita_ngs_voice_start(int voice, int channels, float frequency, const void *const data[4], const int bytes[4],
	const int next[4], int first, int start_bytes)
{
	struct ngs_player_params *params = &ngs_backend.params[voice];
	int slot, result;

	backend_params_make(params, channels, frequency);
	for (slot = 0; slot < 4; slot++)
	{
		params->buffers[slot].buffer = data[slot];
		params->buffers[slot].bytes = data[slot] ? bytes[slot] : 0;
		params->buffers[slot].loop_count = 0;
		params->buffers[slot].next_buffer_index = (int16_t)next[slot];
	}
	params->start_buffer = (int8_t)first;
	params->start_bytes = start_bytes;
	sceNgsVoiceKill(ngs_backend.voice[voice]);
	result = backend_voice_init(voice);
	if (result >= 0)
		result = backend_write_params(voice, params);
	if (result >= 0)
		result = sceNgsVoicePlay(ngs_backend.voice[voice]);
	return result;
}

/* a playing voice's buffer slot set (a packet queued) and the slot before it pointed at it, or its frequency */
int vita_ngs_voice_chain(int voice, int slot, const void *data, int bytes, int previous, float frequency)
{
	struct ngs_player_params *params = &ngs_backend.params[voice];

	if (slot >= 0)
	{
		params->buffers[slot].buffer = data;
		params->buffers[slot].bytes = bytes;
		params->buffers[slot].loop_count = 0;
		params->buffers[slot].next_buffer_index = -1;
		if (previous >= 0)
			params->buffers[previous].next_buffer_index = (int16_t)slot;
	}
	params->playback_frequency = frequency;
	params->start_bytes = 0;
	return backend_write_params(voice, params);
}

float vita_ngs_voice_frequency(int voice)
{
	return ngs_backend.params[voice].playback_frequency;
}

int vita_ngs_voice_gains(int voice, int channels, float left, float right)
{
	return backend_matrix(voice, channels, left / ngs_backend.unity, right / ngs_backend.unity);
}

void vita_ngs_voice_stop(int voice)
{
	sceNgsVoiceKill(ngs_backend.voice[voice]);
}

void vita_ngs_voice_pause(int voice, int pause)
{
	if (pause)
		sceNgsVoicePause(ngs_backend.voice[voice]);
	else
		sceNgsVoiceResume(ngs_backend.voice[voice]);
}

/* where a voice is: 1 playing (its buffer slot and byte in it), 0 ended */
int vita_ngs_voice_where(int voice, int *slot, int *byte_position)
{
	struct ngs_player_states state;
	struct ngs_voice_info info;

	memset(&state, 0, sizeof(state));
	memset(&info, 0, sizeof(info));
	sceNgsVoiceGetInfo(ngs_backend.voice[voice], &info);
	sceNgsVoiceGetStateData(ngs_backend.voice[voice], 0, &state, sizeof(state));
	*slot = state.buffer;
	*byte_position = state.byte_position;
	return (info.voice_state & NGS_VOICE_STATE_ACTIVE) != 0;
}

/* one granule (512 frames) of the voices, 16-bit stereo */
int vita_ngs_update(int16_t *output)
{
	return backend_update(output);
}

/* the updates' wall time since the last call, and their count */
void vita_ngs_statistics(unsigned long long *update_us, unsigned long long *updates)
{
	*update_us = ngs_backend.update_us;
	*updates = ngs_backend.updates;
	ngs_backend.update_us = ngs_backend.updates = 0;
}

/* (dsound_sdl.c's per-mix cost) the calling thread's own run time so far, microseconds */
unsigned long long vita_ngs_thread_run_us(void)
{
	return thread_run_us();
}
