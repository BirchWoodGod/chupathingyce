/*
VITA_MAIN.C

The process: memory, clocks, the log, the settings passed as environment
variables, and the game's main (source/shell/shell_xbox.c, renamed
halo_main for the Vita build).

ux0:data/haloce-vita/env.txt holds NAME=value lines that are set in the
environment before the game starts (HALO_* settings, port_config.c), as the
desktop builds take them from the shell. The log is
ux0:data/haloce-vita/log.txt (stderr).
*/

#include <psp2/kernel/clib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/error.h>
#include <psp2/appmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/devctl.h>
#include <psp2/power.h>
#include <psp2/apputil.h>
#include <psp2/sysmodule.h>
#include <psp2/display.h>
#include <psp2/ctrl.h>

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/time.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "lang.h"
#include "vita_host.h"
#include "vita_update.h"
#include "vita_version.h"

#define VITA_DATA_DIRECTORY HALO_VITA_DATA_DIRECTORY
/* the game's own files (settings, log, init.txt); the maps go in
ux0:data/haloce-vita/maps, or are shared with the ones Xita's installer
put on the card */
#define VITA_DEFAULT_DATA_ROOT VITA_DATA_DIRECTORY "/data"
#define VITA_DEFAULT_MAPS_ROOT VITA_DATA_DIRECTORY "/maps"
#define VITA_XITA_MAPS_ROOT "ux0:data/xita/haloce/maps"
#define ARENA_SIZE 0x07000000UL /* PLATFORM_CONTIGUOUS_SIZE */

/* newlib's heap (malloc) */
unsigned int _newlib_heap_size_user = 48 * 1024 * 1024;

/* The game runs on a thread of its own: its frames are large (the AI's
firing position search overflowed the main thread's default stack on
hardware; Linux gives 8 MB) */
#define GAME_THREAD_STACK_SIZE (16 * 1024 * 1024)

int halo_main(int argc, char **argv);

static void *arena;
static SceUID arena_block = -1;

/* a thread pinned to one core; 0 on success */
struct thread_start
{
	void (*function)(void *);
	void *argument;
};

static int thread_trampoline(SceSize size, void *argument)
{
	struct thread_start start = *(struct thread_start *)argument;

	(void)size;
	start.function(start.argument);
	return 0;
}

int vita_host_thread_start_stack(const char *name, void (*function)(void *), void *argument, int core, int priority,
	int stack_size)
{
	struct thread_start start;
	SceUID thread;
	static const int masks[3] = { 0x10000, 0x20000, 0x40000 }; /* SCE_KERNEL_CPU_MASK_USER_0..2 */

	start.function = function;
	start.argument = argument;
	thread = sceKernelCreateThread(name, thread_trampoline, priority, stack_size, 0,
		core >= 0 && core < 3 ? masks[core] : 0, NULL);
	if (thread < 0)
		return -1;
	sceKernelStartThread(thread, sizeof(start), &start);
	return 0;
}

int vita_host_thread_start_priority(const char *name, void (*function)(void *), void *argument, int core, int priority)
{
	return vita_host_thread_start_stack(name, function, argument, core, priority, 1024 * 1024);
}

int vita_host_thread_start(const char *name, void (*function)(void *), void *argument, int core)
{
	return vita_host_thread_start_priority(name, function, argument, core, 0x10000100);
}

void vita_host_sleep_us(unsigned long microseconds)
{
	sceKernelDelayThread((SceUInt)microseconds);
}

/* (vita_host.h) a kernel semaphore: no pthread data needed, so any thread
may wait on it */
#define WAKE_MAXIMUM 8

int vita_host_wake_create(const char *name)
{
	return sceKernelCreateSema(name, 0, 0, WAKE_MAXIMUM, NULL);
}

int vita_host_wake_wait(int id, unsigned long timeout_us)
{
	SceUInt timeout = (SceUInt)timeout_us;
	int result = sceKernelWaitSema(id, 1, timeout_us ? &timeout : NULL);

	if (result == (int)SCE_KERNEL_ERROR_WAIT_TIMEOUT)
		return 1;
	return result < 0 ? result : 0;
}

int vita_host_wake_poll(int id)
{
	return sceKernelPollSema(id, 1) < 0;
}

void vita_host_wake_delete(int id)
{
	if (id >= 0)
		sceKernelDeleteSema(id);
}

void vita_host_wake_signal(int id)
{
	/* (past the most it refuses: the waiter has a signal already) */
	sceKernelSignalSema(id, 1);
}

/* the calling thread's priority (64-191, the lower the sooner): the Ogg
Vorbis decoder below every other thread (custom_edition_sounds.c) */
void vita_host_thread_priority_set(int priority)
{
	if (priority >= 64 && priority <= 191)
		sceKernelChangeThreadPriority(sceKernelGetThreadId(), priority);
}

/* (mt_spin.c) the calling thread's priority now (64..191), -1 unknown */
/* (mt_spin.c) the calling thread's id, and another thread's priority set by
it: the tick raises a helper it waits for to its own priority until the
helper's item ends (ptick.c) */
long vita_host_thread_self_id(void)
{
	return (long)sceKernelGetThreadId();
}

void vita_host_thread_priority_set_other(long id, int priority)
{
	if (priority >= 64 && priority <= 191)
		sceKernelChangeThreadPriority((SceUID)id, priority);
}

/* (tick_thread.c) the calling thread's kernel run time, microseconds: its
wall time less this is time another thread had its core */
unsigned long long vita_host_thread_run_us(void)
{
	SceKernelThreadInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0)
		return 0;
	return (unsigned long long)info.runClocks;
}

int vita_host_thread_priority_get(void)
{
	SceKernelThreadInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0)
		return -1;
	return info.currentPriority;
}

void vita_host_pin_current_thread(int core)
{
	static const int masks[3] = { 0x10000, 0x20000, 0x40000 }; /* SCE_KERNEL_CPU_MASK_USER_0..2 */

	if (core >= 0 && core < 3)
		sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), masks[core]);
	{
		/* HALO_THREAD_PRIORITY=<64..191>: the game's busy threads below the
		default, so GXM's display queue thread and the driver's are not
		starved when all three cores are busy (the worker's present
		blocked ~40 ms/frame with the tick on its own core) */
		const char *setting = getenv("HALO_THREAD_PRIORITY");
		int priority = setting ? atoi(setting) : 0;

		if (priority >= 64 && priority <= 191)
			sceKernelChangeThreadPriority(sceKernelGetThreadId(), priority);
	}
}

void vita_host_log_memory(const char *when)
{
	SceKernelFreeMemorySizeInfo info;
	char message[160];

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	sceKernelGetFreeMemorySize(&info);
	snprintf(message, sizeof(message), "vita: free memory %s: user %d KB, cdram %d KB, phycont %d KB", when,
		info.size_user / 1024, info.size_cdram / 1024, info.size_phycont / 1024);
	vita_host_log(message);
}

/* set once the memory window is allocated (vita_host_log) */
static int log_thread_allowed;
/* The game state lives in the window and campaign saves keep its absolute
pointers: nothing should be allocated in user memory before
vita_host_arena - no thread, no memory block, no growth of the C heap
(HALO_IO_BENCH's buffer moved the window by 1 MB). The window still moves
when the program's data segment crosses a megabyte; the contiguous
allocator lays its blocks out where v1.0 put them all the same
(port/linux/src/xbox_memory.c, VITA_LAYOUT_TOP). */
static void io_bench(void);

int vita_host_memory_window_made(void)
{
	return log_thread_allowed;
}

void *vita_host_arena(unsigned long *size)
{
	if (!arena)
	{
		vita_host_log_memory("before the memory window");
		arena_block = sceKernelAllocMemBlock("halo_contiguous", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, ARENA_SIZE, NULL);
		if (arena_block >= 0)
		{
			char message[96];

			sceKernelGetMemBlockBase(arena_block, &arena);
			/* (the game state lives in the window and a campaign save keeps
			its absolute pointers: a save resumes only where the window was
			when it was made - game_state_persistent_storage_made_here - so
			anything allocated before this line moves every save out of
			reach; v1.0 and v1.0.1 put it at the same place) */
			snprintf(message, sizeof(message), "vita: memory window at %p", arena);
			vita_host_log(message);
		}
		else
			fprintf(stderr, "vita: cannot allocate the %lu byte memory window: 0x%08x\n", ARENA_SIZE,
				(unsigned)arena_block);
		/* (the log's thread only now: see vita_host_log) */
		log_thread_allowed = 1;
		/* (the free figure's staleness found now, before any block is
		given back: vita_host_free_user_bytes) */
		(void)vita_host_free_user_bytes();
		/* (debug) HALO_IO_BENCH=1: the memory card's read speed by request
		size - only now the window exists: its buffer, allocated before the
		window, grew the C heap and moved the window by 1 MB */
		if (getenv("HALO_IO_BENCH") && atoi(getenv("HALO_IO_BENCH")))
			io_bench();
	}
	*size = arena ? ARENA_SIZE : 0;
	return arena;
}

void *vita_host_block_alloc(const char *name, unsigned long size, int *uid)
{
	SceUID block = sceKernelAllocMemBlock(name, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, size, NULL);
	void *base = NULL;

	vita_host_log_memory("before a memory block");
	if (block < 0)
		return NULL;
	sceKernelGetMemBlockBase(block, &base);
	*uid = block;
	return base;
}

void vita_host_block_free(int uid)
{
	if (uid >= 0)
		sceKernelFreeMemBlock(uid);
}


/* ---------- the memory blocks' census

Every memory block this program asks the system for (sceKernelAllocMemBlock
and sceKernelFreeMemBlock wrapped at the link: tools/vita_build.py), by
name, size and kind, for vita_host_user_ram_census: the log's "user RAM"
line every 10 s says who holds the user RAM the kernel counts. (Ben's
343 Guilty Spark, 1.2.0 insider.4: ~18 MB went between 81 s and 400 s with
no memory block logged.) Newlib's C heap and the kernel's own (modules,
thread stacks) are not blocks of ours: the line gives the kernel's free
figure beside the sum. */
#define CENSUS_BLOCKS 512

static struct census_block
{
	SceUID uid;
	unsigned int size;
	/* (not user RAM: 1 CDRAM, 2 physically contiguous main memory - pools
	of their own, apart from the 256 MB the kernel's user figure counts) */
	unsigned char cdram;
	char name[27];
	/* (perf/cairo-tick) the block's memory type as asked: the memory-types census */
	SceKernelMemBlockType type;
} census_blocks[CENSUS_BLOCKS];
static int census_lock;
static unsigned long census_untracked;

SceUID __real_sceKernelAllocMemBlock(const char *name, SceKernelMemBlockType type, SceSize size,
	SceKernelAllocMemBlockOpt *opt);
int __real_sceKernelFreeMemBlock(SceUID uid);

static void census_take(void)
{
	while (__atomic_exchange_n(&census_lock, 1, __ATOMIC_ACQUIRE))
		;
}

static void census_give(void)
{
	__atomic_store_n(&census_lock, 0, __ATOMIC_RELEASE);
}

SceUID __wrap_sceKernelAllocMemBlock(const char *name, SceKernelMemBlockType type, SceSize size,
	SceKernelAllocMemBlockOpt *opt)
{
	SceUID uid = __real_sceKernelAllocMemBlock(name, type, size, opt);
	int index;

	if (uid < 0)
		return uid;
	census_take();
	for (index = 0; index < CENSUS_BLOCKS && census_blocks[index].size; index++)
		;
	if (index < CENSUS_BLOCKS)
	{
		census_blocks[index].uid = uid;
		census_blocks[index].size = size;
		census_blocks[index].type = type;
		census_blocks[index].cdram = type == SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW ? 1 :
			type == SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW || type == SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW ? 2 : 0;
		/* (no snprintf: newlib's own heap block is asked for before the C
		library is up) */
		const char *from = name ? name : "-";
		unsigned int at;

		for (at = 0; at + 1 < sizeof(census_blocks[index].name) && from[at]; at++)
			census_blocks[index].name[at] = from[at];
		census_blocks[index].name[at] = 0;
	}
	else
		census_untracked++;
	census_give();
	return uid;
}

int __wrap_sceKernelFreeMemBlock(SceUID uid)
{
	int index;

	census_take();
	for (index = 0; index < CENSUS_BLOCKS; index++)
	{
		if (census_blocks[index].size && census_blocks[index].uid == uid)
		{
			census_blocks[index].size = 0;
			break;
		}
	}
	census_give();
	return __real_sceKernelFreeMemBlock(uid);
}

/* "user RAM: the kernel's free N KB; our blocks M KB in K: name A KB (count), ..."
largest first, CDRAM left out */
void vita_host_user_ram_census(char *line, unsigned long size)
{
	struct { const char *name; unsigned long bytes; int count; } names[48];
	int name_count = 0, index, blocks = 0, used = 0;
	unsigned long total = 0, phycont = 0;
	SceKernelFreeMemorySizeInfo info;

	census_take();
	for (index = 0; index < CENSUS_BLOCKS; index++)
	{
		struct census_block *block = &census_blocks[index];
		int name;

		if (!block->size || block->cdram)
			continue;
		blocks++;
		total += block->size;
		for (name = 0; name < name_count && strcmp(names[name].name, block->name); name++)
			;
		if (name == name_count && name_count < (int)(sizeof(names) / sizeof(names[0])))
		{
			names[name].name = block->name;
			names[name].bytes = 0;
			names[name].count = 0;
			name_count++;
		}
		if (name < name_count)
		{
			names[name].bytes += block->size;
			names[name].count++;
		}
	}
	for (index = 0; index < CENSUS_BLOCKS; index++)
		if (census_blocks[index].size && census_blocks[index].cdram == 2)
			phycont += census_blocks[index].size;
	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	sceKernelGetFreeMemorySize(&info);
	used = snprintf(line, size, "user RAM: the kernel's free %d KB (contiguous main memory: ours %lu KB, %d KB free); our blocks %lu KB "
		"in %d (%lu untracked):", info.size_user / 1024, phycont / 1024, info.size_phycont / 1024, total / 1024, blocks,
		census_untracked);
	while (used > 0 && (unsigned long)used < size)
	{
		int best = -1;

		for (index = 0; index < name_count; index++)
			if (names[index].count && (best < 0 || names[index].bytes > names[best].bytes))
				best = index;
		if (best < 0)
			break;
		used += snprintf(line + used, size - used, " %s %lu KB%s%.0d%s", names[best].name, names[best].bytes / 1024,
			names[best].count > 1 ? " (" : "", names[best].count > 1 ? names[best].count : 0,
			names[best].count > 1 ? ")" : "");
		names[best].count = 0;
	}
	census_give();
}

/* (perf/cairo-tick, HALO_TICK_PROFILE >= 3) "memory types: ..." - our blocks
by the memory type they were asked with and name, largest first: cached
user RAM (USER_RW), cached contiguous main memory (PHYCONT_RW), and the
kinds the CPU reads slowly - UNCACHED user RAM (USER_RW_UNCACHE), uncached
contiguous (PHYCONT_NC_RW) and video memory (CDRAM_RW): which of the game's
data the CPU reads where */
void vita_host_memory_type_census(char *line, unsigned long size)
{
	static const struct { SceKernelMemBlockType type; const char *label; } kinds[] = {
		{ SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, "cached" },
		{ SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW, "phycont cached" },
		{ SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, "UNCACHED" },
		{ SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW, "phycont UNCACHED" },
		{ SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, "CDRAM" },
	};
	int used = snprintf(line, size, "memory types (our blocks by kind, KB):"), kind, index;

	census_take();
	for (kind = 0; kind <= (int)(sizeof(kinds) / sizeof(kinds[0])) && used > 0 && (unsigned long)used < size; kind++)
	{
		/* (the last pass: any other type) */
		struct { const char *name; unsigned long bytes; int count; } names[48];
		int name_count = 0;
		unsigned long total = 0;

		for (index = 0; index < CENSUS_BLOCKS; index++)
		{
			struct census_block *block = &census_blocks[index];
			int name, known = 0, k;

			if (!block->size)
				continue;
			for (k = 0; k < (int)(sizeof(kinds) / sizeof(kinds[0])); k++)
				known |= block->type == kinds[k].type;
			if (kind < (int)(sizeof(kinds) / sizeof(kinds[0])) ? block->type != kinds[kind].type : known)
				continue;
			total += block->size;
			for (name = 0; name < name_count && strcmp(names[name].name, block->name); name++)
				;
			if (name == name_count && name_count < (int)(sizeof(names) / sizeof(names[0])))
			{
				names[name].name = block->name;
				names[name].bytes = 0;
				names[name].count = 0;
				name_count++;
			}
			if (name < name_count)
			{
				names[name].bytes += block->size;
				names[name].count++;
			}
		}
		if (!total)
			continue;
		used += snprintf(line + used, size - used, " | %s %lu:", kind < (int)(sizeof(kinds) / sizeof(kinds[0])) ?
			kinds[kind].label : "other", total / 1024);
		while (used > 0 && (unsigned long)used < size)
		{
			int best = -1;

			for (index = 0; index < name_count; index++)
				if (names[index].count && (best < 0 || names[index].bytes > names[best].bytes))
					best = index;
			if (best < 0)
				break;
			used += snprintf(line + used, size - used, " %s %lu%s%.0d%s", names[best].name, names[best].bytes / 1024,
				names[best].count > 1 ? " (" : "", names[best].count > 1 ? names[best].count : 0,
				names[best].count > 1 ? ")" : "");
			names[best].count = 0;
		}
	}
	census_give();
}

/* the system's free user RAM now (the Halo 2 level builder's heap sizes
itself by it: port/linux/game/h2_build_heap.c) */
static unsigned long free_user_figure(void)
{
	SceKernelFreeMemorySizeInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetFreeMemorySize(&info) < 0)
		return 0;
	return (unsigned long)info.size_user;
}

/* the video memory (CDRAM) free now, the system's figure (h2_build_heap.c:
a level's make takes blocks of it once user RAM is at its floor) */
unsigned long vita_host_free_cdram_bytes(void)
{
	SceKernelFreeMemorySizeInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetFreeMemorySize(&info) < 0)
		return 0;
	return (unsigned long)info.size_cdram;
}

/* (our user RAM blocks' bytes, as the census holds them) */
static unsigned long census_user_bytes(void)
{
	unsigned long total = 0;
	int index;

	census_take();
	for (index = 0; index < CENSUS_BLOCKS; index++)
		if (census_blocks[index].size && !census_blocks[index].cdram)
			total += census_blocks[index].size;
	census_give();
	return total;
}

/* (h2_build_heap.c: the derive arena's blocks) physically contiguous main
memory, cached: a pool of its own beside the 256 MB of user RAM - 26 MB
free on the hardware through a whole run (the testers' logs: "phycont
26624 KB"), taken only by the movie decoder while a movie plays - in whole
megabytes, as the kernel gives that type (its own alignment). NULL: none
(the caller's user RAM then). HALO_PHYCONT=0: none, ever */
void *vita_host_phycont_block_alloc(const char *name, unsigned long size, int *uid)
{
	static int allowed = -1;
	SceUID block;
	void *base = NULL;

	if (allowed < 0)
		allowed = !getenv("HALO_PHYCONT") || atoi(getenv("HALO_PHYCONT")) != 0;
	if (!allowed || !size)
		return NULL;
	size = (size + 0xFFFFFUL) & ~0xFFFFFUL;
	block = sceKernelAllocMemBlock(name, SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW, size, NULL);
	if (block < 0)
		return NULL;
	sceKernelGetMemBlockBase(block, &base);
	*uid = block;
	return base;
}

/* (h2_build_heap.c h2_any_block_alloc_named: the last resort of an
allocation nothing else could give) a block of video memory the CPU uses,
in the 256 KB steps the kernel gives that type; given back by
vita_host_block_free. NULL: none */
void *vita_host_cdram_block_alloc(const char *name, unsigned long size, int *uid)
{
	SceUID block;
	void *base = NULL;

	if (!size)
		return NULL;
	size = (size + 0x3FFFFUL) & ~0x3FFFFUL;
	block = sceKernelAllocMemBlock(name, SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, size, NULL);
	if (block < 0)
		return NULL;
	sceKernelGetMemBlockBase(block, &base);
	*uid = block;
	return base;
}

/* (our contiguous main memory blocks' bytes, as the census holds them) */
static unsigned long census_phycont_bytes(void)
{
	unsigned long total = 0;
	int index;

	census_take();
	for (index = 0; index < CENSUS_BLOCKS; index++)
		if (census_blocks[index].size && census_blocks[index].cdram == 2)
			total += census_blocks[index].size;
	census_give();
	return total;
}

static unsigned long free_phycont_figure(void)
{
	SceKernelFreeMemorySizeInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetFreeMemorySize(&info) < 0 || info.size_phycont < 0)
		return 0;
	return (unsigned long)info.size_phycont;
}

/* the contiguous main memory free now (0: none known). (Vita3K's figure,
as its user one, falls as blocks are made and never rises as they are
given back: found once with a 1 MB block made and given back, and then
what was free with our blocks then, less our blocks now) */
unsigned long vita_host_free_phycont_bytes(void)
{
	static int stale = -1;
	static unsigned long baseline;

	if (stale < 0)
	{
		unsigned long before = free_phycont_figure(), after;
		SceUID probe = sceKernelAllocMemBlock("halo_free_probe", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW, 1024 * 1024, NULL);

		if (probe >= 0)
			sceKernelFreeMemBlock(probe);
		after = free_phycont_figure();
		stale = probe >= 0 && after + 512 * 1024 < before;
		baseline = after + census_phycont_bytes();
	}
	if (stale)
	{
		unsigned long ours = census_phycont_bytes();

		return baseline > ours ? baseline - ours : 0;
	}
	return free_phycont_figure();
}

unsigned long vita_host_free_user_bytes(void)
{
	/* (Vita3K's free figure falls as blocks are made and never rises as
	they are given back - after a level's make it said 0 KB for the rest of
	the run. Found once: a 1 MB block made and given back; a figure that
	does not come back is stale, and what is free is then what was free
	with our blocks then, less our blocks now) */
	static int stale = -1;
	static unsigned long baseline;

	if (stale < 0)
	{
		unsigned long before = free_user_figure(), after;
		SceUID probe = sceKernelAllocMemBlock("halo_free_probe", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, 1024 * 1024, NULL);

		if (probe >= 0)
			sceKernelFreeMemBlock(probe);
		after = free_user_figure();
		stale = probe >= 0 && after + 512 * 1024 < before;
		baseline = after + census_user_bytes();
	}
	if (stale)
	{
		unsigned long ours = census_user_bytes();

		return baseline > ours ? baseline - ours : 0;
	}
	return free_user_figure();
}

unsigned long long vita_host_time_us(void)
{
	return sceKernelGetProcessTimeWide();
}

/* the calling thread's kernel id: 0.03 us against pthread_self's 0.28
(measured on the hardware), for the cache lock's owner test (lruv_cache.c) */
unsigned long vita_host_thread_id(void)
{
	return (unsigned long)sceKernelGetThreadId();
}

/* a thread's kernel name, state and priority, for the cache lock's report
of a long wait (lruv_cache.c): which thread holds it, and whether it runs */
int vita_host_thread_describe(unsigned long id, char *text, unsigned long size)
{
	SceKernelThreadInfo info;

	memset(&info, 0, sizeof(info));
	info.size = sizeof(info);
	if (sceKernelGetThreadInfo((SceUID)id, &info) < 0)
		return snprintf(text, size, "no such thread");
	return snprintf(text, size, "'%s', status 0x%x, priority %d", info.name, (unsigned)info.status,
		info.currentPriority);
}

/* The game looks for d:\bink\<movie>.bik before it opens a movie, and
the Vita plays the MP4 in movies/ in its place (bink_vita.c): an empty
.bik stands in for each MP4 there, so a movie copied in plays. A stand-in
whose MP4 went (the movies folder deleted or renamed: the movies are
optional) goes too, so the game skips that movie as one it does not have
rather than trying to open it */
#define MOVIE_STAND_IN "mp4 stand-in"

#ifdef HALO_VITA_INSIDER
/* the stable app's folder the insider reads Halo CE's game files from and
begins its first start from: ux0:data/project-ark (1.2.0's), else
ux0:data/haloce-vita (1.1.x's) when only that is there */
const char *vita_host_stable_folder(void)
{
	static const char *folder;

	if (!folder)
	{
		SceIoStat stat;

		folder = sceIoGetstat(HALO_VITA_STABLE_DATA_DIRECTORY, &stat) < 0 &&
			sceIoGetstat(HALO_VITA_OLD_DATA_DIRECTORY, &stat) >= 0 ? HALO_VITA_OLD_DATA_DIRECTORY : HALO_VITA_STABLE_DATA_DIRECTORY;
	}
	return folder;
}
#endif

/* a movie's MP4 (its name without .mp4): this app's movies/, else - the
insider app - the stable app's, only read (HALO_VITA_STABLE_DATA_DIRECTORY).
TRUE when there is one, into `path` */
int vita_host_movie_path(const char *name, int length, char *path, unsigned long path_size)
{
	SceIoStat stat;

	snprintf(path, path_size, VITA_DATA_DIRECTORY "/movies/%.*s.mp4", length, name);
	if (sceIoGetstat(path, &stat) >= 0)
		return 1;
#ifdef HALO_VITA_INSIDER
	snprintf(path, path_size, "%s/movies/%.*s.mp4", vita_host_stable_folder(), length, name);
	if (sceIoGetstat(path, &stat) >= 0)
		return 1;
	snprintf(path, path_size, VITA_DATA_DIRECTORY "/movies/%.*s.mp4", length, name);
#endif
	return 0;
}

static void movie_placeholders_remove_stale(void)
{
	SceUID directory = sceIoDopen(VITA_DEFAULT_DATA_ROOT "/bink");
	SceIoDirent entry;
	/* (the names first, then the removals: not while the folder is read) */
	char stale[16][64];
	int stale_count = 0, index;

	if (directory < 0)
		return;
	memset(&entry, 0, sizeof(entry));
	while (sceIoDread(directory, &entry) > 0)
	{
		size_t length = strlen(entry.d_name);

		if (length > 4 && length < sizeof(stale[0]) && strcasecmp(entry.d_name + length - 4, ".bik") == 0 &&
			entry.d_stat.st_size == sizeof(MOVIE_STAND_IN) - 1 && stale_count < 16)
		{
			char path[160];

			if (!vita_host_movie_path(entry.d_name, (int)(length - 4), path, sizeof(path)))
				snprintf(stale[stale_count++], sizeof(stale[0]), "%s", entry.d_name);
		}
		memset(&entry, 0, sizeof(entry));
	}
	sceIoDclose(directory);
	for (index = 0; index < stale_count; index++)
	{
		char path[160], message[192];

		snprintf(path, sizeof(path), VITA_DEFAULT_DATA_ROOT "/bink/%.63s", stale[index]);
		sceIoRemove(path);
		snprintf(message, sizeof(message), "movie: %.63s has no MP4 in movies/ now; its stand-in removed (the movie is skipped)",
			stale[index]);
		vita_host_log(message);
	}
}

static void movie_placeholders_of(const char *movies);

static void movie_placeholders(void)
{
	movie_placeholders_remove_stale();
	movie_placeholders_of(VITA_DATA_DIRECTORY "/movies");
#ifdef HALO_VITA_INSIDER
	/* (the stable app's movies too: read from there, bink_vita.c) */
	{
		char movies[128];

		snprintf(movies, sizeof(movies), "%s/movies", vita_host_stable_folder());
		movie_placeholders_of(movies);
	}
#endif
}

static void movie_placeholders_of(const char *movies)
{
	SceUID directory;
	SceIoDirent entry;

	directory = sceIoDopen(movies);
	if (directory < 0)
		return;
	sceIoMkdir(VITA_DEFAULT_DATA_ROOT "/bink", 0777);
	memset(&entry, 0, sizeof(entry));
	while (sceIoDread(directory, &entry) > 0)
	{
		size_t length = strlen(entry.d_name);
		char path[320];
		SceIoStat stat;

		if (length > 4 && strcasecmp(entry.d_name + length - 4, ".mp4") == 0 && length < 200)
		{
			snprintf(path, sizeof(path), VITA_DEFAULT_DATA_ROOT "/bink/%.*s.bik", (int)(length - 4), entry.d_name);
			if (sceIoGetstat(path, &stat) < 0)
			{
				SceUID file = sceIoOpen(path, SCE_O_WRONLY | SCE_O_CREAT, 0666);

				if (file >= 0)
				{
					sceIoWrite(file, MOVIE_STAND_IN, sizeof(MOVIE_STAND_IN) - 1);
					sceIoClose(file);
				}
			}
		}
		memset(&entry, 0, sizeof(entry));
	}
	sceIoDclose(directory);
}

#ifdef HALO_VITA_INSIDER
/* ---------- the insider app's first start

Its folder begun from the stable app's (copied, never moved: the stable app
keeps its own): the settings panel's choices and config.toml, the profiles
and saved games (saves/u), the friends folder (the friend identity, so the
friends and the tester flame carry over) and a dropped tester list. Not the
caches (saves/z, saves/t), the Halo 2 levels of an earlier Setup, env.txt
(the insider's own) or the logs. Once: a marker says it was done. */
#define INSIDER_COPIED VITA_DATA_DIRECTORY "/copied-from-stable.txt"
#define INSIDER_COPY_FILE_MAXIMUM (64 * 1024 * 1024)

static unsigned long insider_copied_files, insider_copied_bytes, insider_copy_failures;

static void insider_copy_file(const char *from, const char *to)
{
	SceUID source = sceIoOpen(from, SCE_O_RDONLY, 0), destination;
	static char buffer[64 * 1024];
	unsigned long total = 0;
	int read;

	if (source < 0)
		return;
	destination = sceIoOpen(to, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
	if (destination < 0)
	{
		sceIoClose(source);
		insider_copy_failures++;
		return;
	}
	while ((read = sceIoRead(source, buffer, sizeof(buffer))) > 0 && total < INSIDER_COPY_FILE_MAXIMUM)
	{
		if (sceIoWrite(destination, buffer, (SceSize)read) != read)
		{
			insider_copy_failures++;
			break;
		}
		total += (unsigned long)read;
	}
	sceIoClose(destination);
	sceIoClose(source);
	insider_copied_files++;
	insider_copied_bytes += total;
}

static void insider_copy_folder(const char *from, const char *to, int depth)
{
	SceUID directory = sceIoDopen(from);
	SceIoDirent entry;

	if (directory < 0 || depth > 6)
	{
		if (directory >= 0)
			sceIoDclose(directory);
		return;
	}
	sceIoMkdir(to, 0777);
	memset(&entry, 0, sizeof(entry));
	while (sceIoDread(directory, &entry) > 0)
	{
		char source[512], destination[512];

		if (!strcmp(entry.d_name, ".") || !strcmp(entry.d_name, ".."))
			continue;
		snprintf(source, sizeof(source), "%s/%s", from, entry.d_name);
		snprintf(destination, sizeof(destination), "%s/%s", to, entry.d_name);
		if (SCE_S_ISDIR(entry.d_stat.st_mode))
			insider_copy_folder(source, destination, depth + 1);
		else if (entry.d_stat.st_size <= INSIDER_COPY_FILE_MAXIMUM)
			insider_copy_file(source, destination);
		memset(&entry, 0, sizeof(entry));
	}
	sceIoDclose(directory);
}

static void insider_first_start(void)
{
	static const char *const files[] = { "settings.txt", "data/config.toml", "testers.txt" };
	static const char *const folders[] = { "saves/u", "friends" };
	SceIoStat stat;
	unsigned index;
	char message[256];

	if (sceIoGetstat(INSIDER_COPIED, &stat) >= 0)
		return;
	if (sceIoGetstat(vita_host_stable_folder(), &stat) < 0)
	{
		vita_host_log("vita: insider app's first start: no stable app's folder to begin from");
	}
	else
	{
		sceIoMkdir(VITA_DATA_DIRECTORY "/data", 0777);
		sceIoMkdir(VITA_DATA_DIRECTORY "/saves", 0777);
		for (index = 0; index < sizeof(files) / sizeof(files[0]); index++)
		{
			char from[256], to[256];

			snprintf(from, sizeof(from), "%s/%s", vita_host_stable_folder(), files[index]);
			snprintf(to, sizeof(to), VITA_DATA_DIRECTORY "/%s", files[index]);
			if (sceIoGetstat(from, &stat) >= 0 && sceIoGetstat(to, &stat) < 0)
				insider_copy_file(from, to);
		}
		for (index = 0; index < sizeof(folders) / sizeof(folders[0]); index++)
		{
			char from[256], to[256];

			snprintf(from, sizeof(from), "%s/%s", vita_host_stable_folder(), folders[index]);
			snprintf(to, sizeof(to), VITA_DATA_DIRECTORY "/%s", folders[index]);
			if (sceIoGetstat(to, &stat) < 0)
				insider_copy_folder(from, to, 0);
		}
		snprintf(message, sizeof(message), "vita: insider app's first start: %lu files (%lu KB) copied from %s "
			"(settings, profiles and saves, friends)%s", insider_copied_files, insider_copied_bytes / 1024,
			vita_host_stable_folder(), insider_copy_failures ? "; some could not be written" : "");
		vita_host_log(message);
	}
	{
		SceUID marker = sceIoOpen(INSIDER_COPIED, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);

		if (marker >= 0)
		{
			snprintf(message, sizeof(message), "%lu files from %s\n", insider_copied_files, vita_host_stable_folder());
			sceIoWrite(marker, message, strlen(message));
			sceIoClose(marker);
		}
	}
}
#endif

/* ---------- the missing data screen

Without the maps the game cannot start: a page of text on the display
(drawn by the CPU, before anything else uses the screen) says what to copy
where, and START leaves */

#include "overlay_font.h"

#define MESSAGE_WIDTH 960
#define MESSAGE_HEIGHT 544

static void message_text(uint32_t *pixels, int x, int y, int scale, uint32_t color, const char *text)
{
	/* (UTF-8: a translated line's accented letters, overlay_glyph) */
	for (; *text; x += 8 * scale)
	{
		unsigned char glyph[OVERLAY_ROWS];
		int row, column, dy, dx;

		if (!overlay_glyph(&text, glyph))
			continue;
		for (row = 0; row < OVERLAY_ROWS; row++)
			for (column = 0; column < 8; column++)
				if (glyph[row] & (0x80 >> column))
					for (dy = 0; dy < scale; dy++)
						for (dx = 0; dx < scale; dx++)
						{
							int px = x + column * scale + dx, py = y + (row - OVERLAY_ROWS_ABOVE) * scale + dy;

							if (px >= 0 && px < MESSAGE_WIDTH && py >= 0 && py < MESSAGE_HEIGHT)
								pixels[py * MESSAGE_WIDTH + px] = color;
						}
	}
}

static void show_missing_data(void)
{
	/* (35 characters a line fit at this size; each in the Vita's language,
	lang.c, a translation's lines as long) */
	static const char *const lines[] = {
		N_("The game files are missing."),
		"",
		N_("Copy the maps folder of your"),
		N_("Xbox Halo: Combat Evolved to"),
		"",
		"  " HALO_VITA_DATA_DIRECTORY "/maps/",
		"",
		N_("(ui.map, bloodgulch.map ...)"),
		"",
		N_("Press START to exit."),
	};
	SceUID block = sceKernelAllocMemBlock("message", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, 2 * 1024 * 1024, NULL);
	SceDisplayFrameBuf frame;
	SceCtrlData pad;
	uint32_t *pixels;
	unsigned int index;

	vita_host_log("vita: no ui.map in " VITA_DEFAULT_MAPS_ROOT " or " VITA_XITA_MAPS_ROOT);
	if (block < 0 || sceKernelGetMemBlockBase(block, (void **)&pixels) < 0)
		sceKernelExitProcess(0);
	for (index = 0; index < MESSAGE_WIDTH * MESSAGE_HEIGHT; index++)
		pixels[index] = 0xff1a1008u;
	message_text(pixels, 60, 50, 4, 0xff40ff40u, "HALO CE");
	for (index = 0; index < sizeof(lines) / sizeof(lines[0]); index++)
		message_text(pixels, 60, 130 + (int)index * 32, 3, 0xffe0e0e0u, T(lines[index]));
	memset(&frame, 0, sizeof(frame));
	frame.size = sizeof(frame);
	frame.base = pixels;
	frame.pitch = MESSAGE_WIDTH;
	frame.pixelformat = SCE_DISPLAY_PIXELFORMAT_A8B8G8R8;
	frame.width = MESSAGE_WIDTH;
	frame.height = MESSAGE_HEIGHT;
	sceDisplaySetFrameBuf(&frame, SCE_DISPLAY_SETBUF_NEXTFRAME);
	for (;;)
	{
		int port;

		memset(&pad, 0, sizeof(pad));
		sceCtrlPeekBufferPositive(0, &pad, 1);
		if (pad.buttons & SCE_CTRL_START)
			break;
		/* (or a paired controller's START: vita_ctrl_ports.c) */
		for (port = 1; port <= 4; port++)
		{
			memset(&pad, 0, sizeof(pad));
			if (sceCtrlPeekBufferPositive2(port, &pad, 1) >= 0 && (pad.buttons & SCE_CTRL_START))
				break;
		}
		if (port <= 4)
			break;
		sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
		sceDisplayWaitVblankStart();
	}
	sceKernelExitProcess(0);
}

static void read_environment_file(void)
{
	FILE *file = fopen(VITA_DATA_DIRECTORY "/env.txt", "r");
	/* (long enough for a test script's HALO_TEST_COMMANDS line; static, so
	it takes nothing from the stack. A longer line is cut: said in halo.log,
	the value kept to the cut and the rest of the line passed over - it was
	read as a line of its own before, and a cut HALO_TEST_COMMANDS ended a
	test run's list silently, Nov 9 2026) */
	static char line[16384];

	if (!file)
		return;
	while (fgets(line, sizeof(line), file))
	{
		char *equals = strchr(line, '=');
		char *end = line + strlen(line);

		if (end == line + sizeof(line) - 1 && end[-1] != '\n')
		{
			char message[160];
			int c;
			unsigned long dropped = 0;

			while ((c = fgetc(file)) != EOF && c != '\n')
				dropped++;
			snprintf(message, sizeof(message), "vita: env.txt: a line longer than %lu bytes was cut (%lu bytes dropped): %.40s...",
				(unsigned long)sizeof(line) - 1, dropped, line);
			vita_host_log(message);
		}

		while (end > line && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' '))
			*--end = 0;
		if (line[0] == '#' || !equals)
			continue;
		*equals = 0;
		setenv(line, equals + 1, 1);
		{
			char message[600];
			snprintf(message, sizeof(message), "vita: %s=%.500s", line, equals + 1);
			vita_host_log(message);
		}
	}
	fclose(file);
}

/* the clocks the platform layer's waits rely on (xbox_kernel.c), logged */
static void clock_check(void)
{
	struct timespec realtime, monotonic, deadline;
	struct timeval tv;
	pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
	pthread_cond_t condition = PTHREAD_COND_INITIALIZER;
	unsigned long long before, after;
	char message[256];
	int result;

	clock_gettime(CLOCK_REALTIME, &realtime);
	clock_gettime(CLOCK_MONOTONIC, &monotonic);
	gettimeofday(&tv, NULL);
	snprintf(message, sizeof(message), "vita: clocks: realtime %lld.%09ld monotonic %lld.%09ld gettimeofday %lld.%06ld time %lld",
		(long long)realtime.tv_sec, realtime.tv_nsec, (long long)monotonic.tv_sec, monotonic.tv_nsec,
		(long long)tv.tv_sec, (long)tv.tv_usec, (long long)time(NULL));
	vita_host_log(message);
	deadline = realtime;
	deadline.tv_nsec += 50000000L;
	if (deadline.tv_nsec >= 1000000000L)
	{
		deadline.tv_sec++;
		deadline.tv_nsec -= 1000000000L;
	}
	before = sceKernelGetProcessTimeWide();
	pthread_mutex_lock(&lock);
	result = pthread_cond_timedwait(&condition, &lock, &deadline);
	pthread_mutex_unlock(&lock);
	after = sceKernelGetProcessTimeWide();
	snprintf(message, sizeof(message), "vita: a 50 ms timed wait returned %d after %llu us", result, after - before);
	vita_host_log(message);
}

/* what the primitives the render path leans on cost here (the log names
them: a thread id or the process time per call, and copying into uncached
memory, as the frame rings are, by memcpy and by NEON stores) */
#include <arm_neon.h>

static void neon_copy(void *destination, const void *source, unsigned int bytes)
{
	uint8_t *d = destination;
	const uint8_t *s = source;

	for (; bytes >= 32; bytes -= 32, d += 32, s += 32)
	{
		uint8x16_t a = vld1q_u8(s), b = vld1q_u8(s + 16);

		vst1q_u8(d, a);
		vst1q_u8(d + 16, b);
	}
	for (; bytes >= 16; bytes -= 16, d += 16, s += 16)
		vst1q_u8(d, vld1q_u8(s));
	if (bytes)
		memcpy(d, s, bytes);
}

/* HALO_IO_BENCH=1: sequential reads of a map file (16 MB per request size,
each size from a part of the file not read before, so no cache answers)
at 64 KB, 256 KB, 1 MB and 4 MB a request, logged in MB/s, then the same
with sceIoPread at increasing offsets (what the cache file thread does).
It runs once the memory window exists (vita_host_arena): its buffer grows
the C heap, which moved the window when the bench ran before it. */
static void io_bench(void)
{
	static const unsigned long sizes[] = { 64 * 1024, 256 * 1024, 1024 * 1024, 4 * 1024 * 1024 };
	const char *root = getenv("HALO_MAPS_ROOT");
	char path[320], message[200];
	unsigned char *buffer = malloc(4 * 1024 * 1024);
	unsigned long index, region = 0;
	int pass;
	SceUID file;

	snprintf(path, sizeof(path), "%s/a10.map", root ? root : VITA_DEFAULT_MAPS_ROOT);
	file = sceIoOpen(path, SCE_O_RDONLY, 0);
	if (file < 0 || !buffer)
	{
		snprintf(message, sizeof(message), "io bench: cannot open %s (0x%08x)", path, (unsigned)file);
		vita_host_log(message);
		free(buffer);
		return;
	}
	for (pass = 0; pass < 2; pass++)
	{
		for (index = 0; index < sizeof(sizes) / sizeof(sizes[0]); index++, region++)
		{
			unsigned long long start_offset = (unsigned long long)region * 16 * 1024 * 1024;
			unsigned long long before = sceKernelGetProcessTimeWide(), after;
			unsigned long done = 0;

			if (!pass)
				sceIoLseek(file, start_offset, SCE_SEEK_SET);
			while (done < 16 * 1024 * 1024)
			{
				int result = pass ?
					sceIoPread(file, buffer, sizes[index], start_offset + done) :
					sceIoRead(file, buffer, sizes[index]);

				if (result <= 0)
					break;
				done += (unsigned long)result;
			}
			after = sceKernelGetProcessTimeWide();
			snprintf(message, sizeof(message), "io bench: %s %4lu KB requests: %lu KB in %.1f ms = %.1f MB/s",
				pass ? "pread" : "read ", sizes[index] / 1024, done / 1024, (after - before) / 1000.0,
				after > before ? (done / 1048576.0) / ((after - before) / 1000000.0) : 0.0);
			vita_host_log(message);
		}
	}
	sceIoClose(file);
	free(buffer);
}

static void primitive_benchmarks(void)
{
	enum { COUNT = 2000, BLOCK = 1536, WINDOW = 256 * 1024 };
	unsigned long long before, after;
	char message[256];
	unsigned int index, sink = 0;
	SceUID block;
	void *uncached = NULL, *cached = malloc(WINDOW);
	unsigned char *source = malloc(BLOCK);

	before = sceKernelGetProcessTimeWide();
	for (index = 0; index < COUNT; index++)
		sink += (unsigned int)(uintptr_t)pthread_self();
	after = sceKernelGetProcessTimeWide();
	snprintf(message, sizeof(message), "vita: primitives: pthread_self %.2f us", (after - before) / (double)COUNT);
	vita_host_log(message);
	before = sceKernelGetProcessTimeWide();
	for (index = 0; index < COUNT; index++)
		sink += (unsigned int)sceKernelGetThreadId();
	after = sceKernelGetProcessTimeWide();
	snprintf(message, sizeof(message), "vita: primitives: sceKernelGetThreadId %.2f us", (after - before) / (double)COUNT);
	vita_host_log(message);
	before = sceKernelGetProcessTimeWide();
	for (index = 0; index < COUNT; index++)
		sink += (unsigned int)sceKernelGetProcessTimeWide();
	after = sceKernelGetProcessTimeWide();
	snprintf(message, sizeof(message), "vita: primitives: sceKernelGetProcessTimeWide %.2f us", (after - before) / (double)COUNT);
	vita_host_log(message);

	block = sceKernelAllocMemBlock("benchmark", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, WINDOW, NULL);
	if (block >= 0)
		sceKernelGetMemBlockBase(block, &uncached);
	if (uncached && cached && source)
	{
		unsigned int offset = 0;
		unsigned char *target;
		int pass;

		memset(source, 0x5a, BLOCK);
		for (pass = 0; pass < 4; pass++)
		{
			target = pass < 2 ? uncached : cached;
			before = sceKernelGetProcessTimeWide();
			for (index = 0; index < COUNT; index++)
			{
				if (pass & 1)
					neon_copy(target + offset, source, BLOCK);
				else
					memcpy(target + offset, source, BLOCK);
				offset = (offset + BLOCK + 64) % (WINDOW - BLOCK - 64);
			}
			after = sceKernelGetProcessTimeWide();
			snprintf(message, sizeof(message), "vita: primitives: %s copy of %d bytes into %s memory: %.2f us each, %.0f MB/s",
				pass & 1 ? "NEON" : "memcpy", (int)BLOCK, pass < 2 ? "uncached" : "cached",
				(after - before) / (double)COUNT, (double)BLOCK * COUNT / ((after - before) ? (after - before) : 1));
			vita_host_log(message);
		}
	}
	if (block >= 0)
		sceKernelFreeMemBlock(block);
	free(cached);
	free(source);
	(void)sink;
}

/* the hang watchdog: once the game has drawn 60 frames, 8 s without another
one is a hang, and a deliberate crash gets every thread into the core dump */
extern volatile unsigned long halo_present_counter;

/* a heartbeat file, one line every 2 s from its own thread: tells a
process that is alive with a dead log from one that is frozen */
static void heartbeat_thread(void *unused)
{
	unsigned long beats = 0;
	/* (debug) HALO_HEARTBEAT=1: a line every 2 s in heartbeat.txt, to tell
	from afar whether the game still runs; the power tick is always sent */
	int write_beats = getenv("HALO_HEARTBEAT") && atoi(getenv("HALO_HEARTBEAT"));

	(void)unused;
	for (;;)
	{
		SceUID file;
		char line[64];
		int length;

		sceKernelDelayThread(2000000);
		/* the game is played with the sticks and buttons, which the system
		counts as activity, but a cinematic or a long load is not: without
		this the Vita dims and goes to sleep in the middle of one. Only for
		HALO_IDLE_MINUTES (default 5) after the last input, though: an
		untouched Vita then dims and sleeps as its settings say, instead of
		showing the HUD for hours (OLED burn-in). 0 keeps it awake always. */
		{
			extern volatile unsigned long long vita_host_last_input_us;
			static long idle_minutes = -1;
			unsigned long long now = sceKernelGetProcessTimeWide();

			if (idle_minutes < 0)
			{
				const char *setting = getenv("HALO_IDLE_MINUTES");

				idle_minutes = setting ? atol(setting) : 5;
			}
			if (!idle_minutes || now - vita_host_last_input_us < (unsigned long long)idle_minutes * 60000000ULL)
				sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
		}
		/* the battery's drain in halo.log (vita_clocks.c) */
		vita_host_battery_log();
		if (!write_beats)
			continue;
		file = sceIoOpen(VITA_DATA_DIRECTORY "/heartbeat.txt", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
		if (file < 0)
			continue;
		length = snprintf(line, sizeof(line), "%lu presents %lu at %llu us\n", ++beats, halo_present_counter,
			(unsigned long long)sceKernelGetProcessTimeWide());
		sceIoWrite(file, line, length);
		sceIoClose(file);
	}
}

/* HALO_CRASH_AT=<seconds>: a thread that touches no file and no lock, and
at that time deliberately crashes the process for a dump of every thread -
for a freeze that even the watchdog cannot report (if this thread cannot
run either, the process is suspended by the system) */
static void tripwire_thread(void *argument)
{
	unsigned long seconds = (unsigned long)argument;
	static volatile unsigned long tripwire_ticks;

	while (tripwire_ticks < seconds)
	{
		sceKernelDelayThread(1000000);
		tripwire_ticks++;
	}
	*(volatile int *)48 = 0;
}

/* (frame_timing.c) progress the game thread waits on: a pack's read at a
map's load, a map's copy into the cache partition */
extern volatile unsigned long halo_progress_counter;

static void watchdog_thread(void *unused)
{
	unsigned long last = 0, same = 0, last_progress = 0;

	(void)unused;
	for (;;)
	{
		unsigned long now, progress;

		sceKernelDelayThread(1000000);
		now = halo_present_counter;
		progress = halo_progress_counter;
		if (now < 10)
			continue;
		/* (no present, but reads moving: a long load, not a hang) */
		same = now == last && progress == last_progress ? same + 1 : 0;
		last = now;
		last_progress = progress;
		if (same >= 8)
		{
			/* 8 s without a present: logged, and HALO_HANG_CRASH=1 makes it
			a deliberate crash for a dump (the crash comes first then: a log
			write could block on whatever the hung thread holds) - a dump of
			this process stalled and wedged the shell on Sept 30 */
			static volatile unsigned long watchdog_frame;

			watchdog_frame = now;
			if (getenv("HALO_HANG_CRASH") && atoi(getenv("HALO_HANG_CRASH")))
				*(volatile int *)0 = 0;
			vita_host_log("watchdog: 8 s without a present (shaders compiling?); HALO_HANG_CRASH=1 would crash for a dump");
			same = 0;
		}
	}
}

/* ---------- thread-local storage

The game's __thread variables (the file layer's background copy and its
stop, GetLastError, the APC queues, the scene packs' worker flags) are
vitasdk GCC's emulated TLS: libgcc's __emutls_get_address keeps one value
per thread only when it takes the threads as running, __gthread_active_p,
which is a weak reference to pthread_cancel - and a weak reference pulls
nothing out of libpthread.a. Nothing called pthread_cancel, so through
insider.17 every __thread variable was ONE for the whole game: the map
copy's thread marked itself a background one with a stop
(platform_file_background_begin) for every thread, and once a copy was
asked to stop - a host choosing another map while the menus' copy ran -
every read and write of every thread ended at once with 0 bytes, until
the next copy began, which never did: Ben's Battle Creek "cut short (0
bytes)" (his 21 MB file), the game types that "could not be read", the
Forge packs' builds stopping at 0%, then Blood Gulch and the main menu's
ui.map "damaged" - the game stuck (Oct 2026). The strong reference here
links pthread_cancel, and the check below says in the log that each
thread has its own. */
volatile void *halo_tls_pthread_cancel;
static __thread int tls_probe;

/* (perf/cairo-tick) every __thread access is a call here (emulated TLS):
counted, all threads together (a plain count: close, not exact), and a
call's cost measured at the start - "tick-detail" and the log's
"threads: emulated TLS" line say how much of the tick they take */
void *__real___emutls_get_address(void *object);
volatile unsigned long halo_emutls_calls;
double halo_emutls_call_us;

void *__wrap___emutls_get_address(void *object)
{
	halo_emutls_calls++;
	return __real___emutls_get_address(object);
}

static void *tls_probe_thread(void *unused)
{
	(void)unused;
	tls_probe = 2;
	return NULL;
}

static void tls_check(void)
{
	pthread_t thread;

	halo_tls_pthread_cancel = (void *)pthread_cancel;
	tls_probe = 1;
	if (pthread_create(&thread, NULL, tls_probe_thread, NULL) != 0)
	{
		vita_host_log("threads: thread-local storage not checked (no thread)");
		return;
	}
	pthread_join(thread, NULL);
	vita_host_log(tls_probe == 1 ? "threads: thread-local storage: each thread its own" :
		"threads: thread-local storage SHARED by every thread: file calls, errors and copies will cross threads");
	{
		/* (perf/cairo-tick) a __thread read's cost: 20000 of them */
		unsigned long long before = vita_host_time_us(), after;
		volatile int sink = 0;
		int index;
		char line[128];

		for (index = 0; index < 20000; index++)
			sink += *(volatile int *)&tls_probe;
		after = vita_host_time_us();
		halo_emutls_call_us = (double)(after - before) / 20000.0;
		snprintf(line, sizeof(line), "threads: emulated TLS: %.3f us a __thread access (%lu so far)", halo_emutls_call_us,
			halo_emutls_calls);
		vita_host_log(line);
		(void)sink;
	}
}

static int game_thread(SceSize arguments_size, void *arguments_data)
{
	static char *arguments[] = { "halo", NULL };

	(void)arguments_size;
	(void)arguments_data;
	vita_host_thread_watch("game");
	tls_check();
	/* (above the game's threads, which spin at the default priority
	while they wait on each other: at their priority it never ran) */
	{
		int started = vita_host_thread_start_priority("watchdog", watchdog_thread, NULL, -1, 64);

		if (started < 0)
			started = vita_host_thread_start("watchdog", watchdog_thread, NULL, 2);
		vita_host_log(started < 0 ? "watchdog: could not start" : "watchdog: started");
	}
	vita_host_thread_start_priority("heartbeat", heartbeat_thread, NULL, -1, 96);

	sceKernelExitThread(halo_main(1, arguments));
	return 0;
}

#if !defined(HALO_VITA_INSIDER) && !defined(HALO_VITA_H2_PREVIEW)
/* ---------- the stable app's folder, renamed (1.2.0)

1.1.x kept everything in ux0:data/haloce-vita; 1.2.0's is ux0:data/
project-ark. At the first start the old folder is renamed (one rename on
ux0:, instant and atomic), only when project-ark is not there yet; with
both there project-ark is used and haloce-vita left alone. A rename the
card refuses leaves the game on the old folder's data, maps, saves and
Halo 2 (its settings and logs in a new project-ark). Said in halo.log once
it is open (data_folder_said). */
static char data_folder_said[256];

static void data_folder_rename(void)
{
	SceIoStat stat;
	int newer = sceIoGetstat(HALO_VITA_DATA_DIRECTORY, &stat) >= 0;
	int older = sceIoGetstat(HALO_VITA_OLD_DATA_DIRECTORY, &stat) >= 0;

	if (older && !newer)
	{
		int result = sceIoRename(HALO_VITA_OLD_DATA_DIRECTORY, HALO_VITA_DATA_DIRECTORY);

		if (result >= 0)
			snprintf(data_folder_said, sizeof(data_folder_said), "vita: the game's folder renamed: "
				HALO_VITA_OLD_DATA_DIRECTORY " is now " HALO_VITA_DATA_DIRECTORY);
		else
		{
			snprintf(data_folder_said, sizeof(data_folder_said), "vita: the game's folder could not be renamed ("
				HALO_VITA_OLD_DATA_DIRECTORY " to " HALO_VITA_DATA_DIRECTORY ", 0x%08x): its data, maps, saves and "
				"Halo 2 read where they are", (unsigned)result);
			setenv("HALO_DATA_ROOT", HALO_VITA_OLD_DATA_DIRECTORY "/data", 0);
			setenv("HALO_MAPS_ROOT", HALO_VITA_OLD_DATA_DIRECTORY "/maps", 0);
			setenv("HALO_SAVE_ROOT", HALO_VITA_OLD_DATA_DIRECTORY "/saves", 0);
			setenv("HALO_HALO2_ROOT", HALO_VITA_OLD_DATA_DIRECTORY "/halo2", 0);
		}
	}
	else if (older && newer)
		snprintf(data_folder_said, sizeof(data_folder_said), "vita: both " HALO_VITA_DATA_DIRECTORY " and "
			HALO_VITA_OLD_DATA_DIRECTORY " are there: " HALO_VITA_DATA_DIRECTORY " used, the other left alone");
}
#endif

/* ---------- the process ending

exit()'s last step (on_exit, registered first: after every other
handler) and the main thread's end both come here, vita_process_exit,
which never returns: the threads that play or write are stopped (each
bounded, a log line each), the log's ring written, every stream flushed,
and the process ended by the system with every file still open.

Nothing of newlib's own end may run while the game's threads do. A test's
@exit and debug.exit_after call exit() on the game thread while the cache
file thread, the sound decoder, the texture decoders and the others read
their files: newlib's end (__cleanup, then _exit's _free_vita_newlib)
closes every stream and descriptor and frees the heap under them, and the
next fseek of a reading thread faulted in _lseek_r on the freed descriptor
(__vita_fd_grab NULL; Nov 7 and 8 2026, dumps 20261107-214025,
20261108-004025) or the mixer in mix_voice on the freed heap. Ending the
process in exit()'s last handler was not enough (Nov 9-12, ~20 runs, 1.1.3
too): sceKernelExitProcess on the game thread ended that thread only - the
dumps show it dormant - and the main thread, back from
sceKernelWaitThreadEnd, returned from main into _start's
__libc_fini_array and exit(), and was found in _free_vita_io's sceIoClose
(20261112-135606, a reader faulting in _lseek_r) or _free_vita_heap
(20261112-005642, the mixer faulting) with the readers still running. So
the main thread never returns from main either: it comes here too, and
whichever thread arrives first stops the others' work once; a later one
waits for that (bounded), then ends the process itself. The system closes
what is open once every thread is gone. */
static void log_drain(void);
void vita_render_quiesce_for_exit(void);
int dsound_sdl_stop_mixer_for_exit(unsigned long timeout_us);
int vita_movie_stop_for_exit(void);
int vita_settings_save_wait_for_exit(unsigned long timeout_us);

static void exit_log(const char *format, ...) __attribute__((format(printf, 1, 2)));
static void exit_log(const char *format, ...)
{
	char message[192];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(message, sizeof(message), format, arguments);
	va_end(arguments);
	vita_host_log(message);
}

/* 0 not begun, 1 stopping, 2 stopped */
static volatile int process_exit_state;

static void process_exit_stop_threads(void)
{
	unsigned long long from = vita_host_time_us();
	int result;

	/* (the render worker parked between two records, the GPU idle:
	d3d8_gxm.c; its own lines) */
	vita_render_quiesce_for_exit();
	result = dsound_sdl_stop_mixer_for_exit(200000);
	exit_log("exit: sound mixer %s (%lu us)", result ? "stopped" : "NOT stopped (a mix still in after 200 ms)",
		(unsigned long)(vita_host_time_us() - from));
	result = vita_movie_stop_for_exit();
	if (result >= 0)
		exit_log("exit: movie sound thread %s (%lu us)", result ? "stopped" : "NOT stopped after 200 ms",
			(unsigned long)(vita_host_time_us() - from));
	result = vita_settings_save_wait_for_exit(1000000);
	exit_log("exit: settings writer %s (%lu us)", result ? "idle (settings.txt written)" : "STILL WRITING after 1 s",
		(unsigned long)(vita_host_time_us() - from));
	/* (the file readers - cache file thread, sound and texture decoders,
	Halo 2's readers, the custom map reader, the update scan, the shader
	compiler, the network's - are not joined: each may be inside a read of
	the memory card that takes a second; with no descriptor closed before
	the system ends them they read nothing freed) */
	exit_log("exit: threads stopped in %lu us; readers and the rest left to the system, no file closed before it",
		(unsigned long)(vita_host_time_us() - from));
}

static void vita_process_exit(int status) __attribute__((noreturn));
static void vita_process_exit(int status)
{
	int expected = 0;

	if (__atomic_compare_exchange_n(&process_exit_state, &expected, 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
	{
		exit_log("exit: process ending (status %d, thread 0x%x)", status, (unsigned)sceKernelGetThreadId());
		process_exit_stop_threads();
		__atomic_store_n(&process_exit_state, 2, __ATOMIC_RELEASE);
	}
	else
	{
		/* (another thread is stopping them: its stops done first) */
		unsigned long long from = vita_host_time_us();

		while (__atomic_load_n(&process_exit_state, __ATOMIC_ACQUIRE) != 2 && vita_host_time_us() - from < 3000000ull)
			sceKernelDelayThread(1000);
		exit_log("exit: process ending on thread 0x%x too", (unsigned)sceKernelGetThreadId());
	}
	log_drain();
	fflush(NULL);
	sceKernelExitProcess(status);
	/* (never back into newlib's end: the system ends this thread with
	the process) */
	for (;;)
		sceKernelDelayThread(1000000);
}

static void process_end(int status, void *argument)
{
	(void)argument;
	vita_process_exit(status);
}

int main(int argc, char **argv)
{
	static char *arguments[] = { "halo", NULL };
	SceAppUtilInitParam init;
	SceAppUtilBootParam boot;

	(void)argc;
	(void)argv;
	on_exit(process_end, NULL);
#if !defined(HALO_VITA_INSIDER) && !defined(HALO_VITA_H2_PREVIEW)
	data_folder_rename();
#endif
	sceIoMkdir(VITA_DATA_DIRECTORY, 0777);
	sceIoMkdir(VITA_DATA_DIRECTORY "/saves", 0777);
	/* An invite from a previous process cannot join this run's host. */
	sceIoRemove(VITA_DATA_DIRECTORY "/host_invite.txt");
	if (freopen(VITA_DATA_DIRECTORY "/log.txt", "w", stderr))
		setvbuf(stderr, NULL, _IONBF, 0);
	/* the last session's log is kept (a crash leaves no other trace) */
	sceIoRemove(VITA_DATA_DIRECTORY "/halo-prev.log");
	sceIoRename(VITA_DATA_DIRECTORY "/halo.log", VITA_DATA_DIRECTORY "/halo-prev.log");
	{
		/* (the realtime stamp tells one launch's log from the next; the
		version, which build a report came from) */
		char message[96];

		snprintf(message, sizeof(message), "vita: Halo CE " HALO_VITA_VERSION " starting, realtime %ld", (long)time(NULL));
		vita_host_log(message);
	}

	memset(&init, 0, sizeof(init));
	memset(&boot, 0, sizeof(boot));
	sceAppUtilInit(&init, &boot);
	/* the port's text in the Vita's language, from here on (lang.c; the
	settings' Language row's choice is applied when they are loaded) */
	vita_settings_language_init();
	/* the clocks the game needs as floors, raised to (vita_clocks.c: the
	ones found are noted, the floors of the lower clocks in the menus) */
	vita_host_clocks_start();

	sceIoMkdir(VITA_DEFAULT_DATA_ROOT, 0777);
	setenv("HALO_DATA_ROOT", VITA_DEFAULT_DATA_ROOT, 0);
	/* port: a downloaded update checked again, in the background: the panel
	and the main menu point to it until it is installed (vita_update.c) */
	vita_update_scan_at_start();
	/* port: the Steam download's device side, and a sign-in left behind (vita_steam.c) */
	{
		void vita_steam_init(void);

		vita_steam_init();
	}
	{
		/* (the maps where this game keeps them, else Xita's copy) */
		SceIoStat stat;

		/* (an install from Halo: MCC alone - Setup's automatic mode - has no
		Xbox maps folder: its ui.map is MCC's, in mcc/halo1/maps, which the
		game's Halo content reads (xbox_files.c); that counts as the game's
		files too, or the missing-files screen stopped every such install) */
		int own = sceIoGetstat(VITA_DEFAULT_MAPS_ROOT "/ui.map", &stat) >= 0 ||
			sceIoGetstat(VITA_DATA_DIRECTORY "/mcc/halo1/maps/ui.map", &stat) >= 0;

#if !defined(HALO_VITA_INSIDER) && !defined(HALO_VITA_H2_PREVIEW)
		/* (the old folder's maps, when it could not be renamed: data_folder_rename) */
		if (!own && getenv("HALO_MAPS_ROOT"))
		{
			char maps[160];

			snprintf(maps, sizeof(maps), "%s/ui.map", getenv("HALO_MAPS_ROOT"));
			own = sceIoGetstat(maps, &stat) >= 0;
		}
		if (data_folder_said[0])
			vita_host_log(data_folder_said);
#endif
#ifdef HALO_VITA_H2_PREVIEW
		/* (the preview: its own maps folder only) */
		int xita = 0;
#elif defined(HALO_VITA_INSIDER)
		/* (the insider app: its own maps folder, made if it is not there,
		with the stable app's game files read where it lacks them - the maps,
		default.xbe beside them, MCC's content - and never written there:
		xbox_files.c's HALO_READ_FALLBACK. Its movies likewise:
		vita_host_movie_path) */
		const char *stable_folder = vita_host_stable_folder();
		char stable_maps[128], fallback[1024], said[192];
		int stable, xita = 0;

		snprintf(stable_maps, sizeof(stable_maps), "%s/maps/ui.map", stable_folder);
		stable = sceIoGetstat(stable_maps, &stat) >= 0;
		if (!stable)
		{
			snprintf(stable_maps, sizeof(stable_maps), "%s/mcc/halo1/maps/ui.map", stable_folder);
			stable = sceIoGetstat(stable_maps, &stat) >= 0;
		}
		sceIoMkdir(VITA_DEFAULT_MAPS_ROOT, 0777);
		snprintf(fallback, sizeof(fallback),
			VITA_DEFAULT_MAPS_ROOT "=%s/maps;" VITA_DATA_DIRECTORY "/default.xbe=%s/default.xbe;"
			VITA_DATA_DIRECTORY "/mcc=%s/mcc;" VITA_DEFAULT_DATA_ROOT "/mcc=%s/data/mcc",
			stable_folder, stable_folder, stable_folder, stable_folder);
		setenv("HALO_READ_FALLBACK", fallback, 0);
		snprintf(said, sizeof(said), own ? "vita: insider app, its own Halo CE maps" : stable ?
			"vita: insider app, Halo CE's game files read from %s (never written there)" :
			"vita: insider app: no Halo CE maps in its folder or the stable app's (%s)", stable_folder);
		vita_host_log(said);
		own = own || stable;
#else
		int xita = !own && sceIoGetstat(VITA_XITA_MAPS_ROOT "/ui.map", &stat) >= 0;
#endif

		setenv("HALO_MAPS_ROOT", xita ? VITA_XITA_MAPS_ROOT : VITA_DEFAULT_MAPS_ROOT, 0);
		if (!own && !xita)
			show_missing_data();
	}
	setenv("HALO_SAVE_ROOT", VITA_DATA_DIRECTORY "/saves", 0);
	/* (Halo 2's own folder, d:\\halo2, beside the maps where Setup sends it:
	ux0:data/haloce-vita/halo2, not in data/) */
	setenv("HALO_HALO2_ROOT", VITA_DATA_DIRECTORY "/halo2", 0);
	setenv("HALO_NET_ONLINE", "false", 0);
	/* the Vita's 16:9 screen: 480 lines of 848 columns (the port widens the
	3D view and centres the menus) */
	setenv("HALO_DISPLAY_WIDTH", "848", 0);
	setenv("HALO_UPDATE_AUTO", "false", 0);
#ifdef HALO_VITA_H2_PREVIEW
	/* (the Halo 2 preview: its halo.log measures - frame timings every 300
	frames, the level build's memory, "bots: N asked for" as each map
	loads; an env.txt line changes them) */
	setenv("HALO_FRAME_TIMING", "300", 0);
	vita_host_log("vita: Halo 2 preview (test) build, data in " HALO_VITA_DATA_DIRECTORY);
#endif
#ifdef HALO_VITA_INSIDER
	insider_first_start();
#endif
	read_environment_file();
	vita_settings_load();
	{
		/* (vita_getenv.c) what a getenv costs, uncached and cached */
		void vita_getenv_report(void (*log)(const char *line), unsigned long long (*now_us)(void));

		vita_getenv_report(vita_host_log, vita_host_time_us);
	}
	movie_placeholders();
	vita_net_adhoc_probe();
	vita_net_selftest();
	{
		const char *crash_at = getenv("HALO_CRASH_AT");

		if (crash_at && atoi(crash_at) > 0)
			vita_host_thread_start_priority("tripwire", tripwire_thread, (void *)(unsigned long)atoi(crash_at), -1, 64);
	}
	{
		char message[128];
		snprintf(message, sizeof(message), "vita: arm %d MHz, bus %d MHz, gpu %d MHz, xbar %d MHz",
			scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(),
			scePowerGetGpuXbarClockFrequency());
		vita_host_log(message);
	}

	/* (debug) HALO_STARTUP_CHECKS=1: the clocks and the cost of the
	primitives the render path leans on, logged */
	if (getenv("HALO_STARTUP_CHECKS") && atoi(getenv("HALO_STARTUP_CHECKS")))
	{
		clock_check();
		primitive_benchmarks();
	}
	/* (perf/vita-audio-hw, debug) HALO_VITA_NGS_BENCH=1: the Vita's NGS
	audio engine against this build's mixer on the same voices (vita_ngs.c) */
	if (getenv("HALO_VITA_NGS_BENCH") && atoi(getenv("HALO_VITA_NGS_BENCH")))
	{
		void vita_ngs_bench(void);

		vita_ngs_bench();
	}
	/* (perf/vita-audio-hw, debug) HALO_VITA_NGS_AB=<directory>: the same sound
	mixed by this build's mixer and by NGS, compared (dsound_sdl.c) */
	if (getenv("HALO_VITA_NGS_AB") && *getenv("HALO_VITA_NGS_AB"))
	{
		void dsound_sdl_ngs_ab(const char *directory);

		dsound_sdl_ngs_ab(getenv("HALO_VITA_NGS_AB"));
	}
	{
		/* free space on the memory card: the cache files of the maps the
		game decompresses take up to 765 MB */
		struct { unsigned long long maximum, free; unsigned int cluster; unsigned int unknown; } space;
		char message[128];

		memset(&space, 0, sizeof(space));
		if (sceIoDevctl("ux0:", 0x3001, NULL, 0, &space, sizeof(space)) >= 0)
		{
			snprintf(message, sizeof(message), "vita: ux0: %llu MB free of %llu MB", space.free >> 20, space.maximum >> 20);
			vita_host_log(message);
		}
		else
		{
			/* (the devctl is refused on some firmware: the app manager's
			view of the device) */
			uint64_t maximum = 0, free = 0;

			if (sceAppMgrGetDevInfo("ux0:", &maximum, &free) >= 0)
				snprintf(message, sizeof(message), "vita: ux0: %llu MB free of %llu MB (app manager)", (unsigned long long)free >> 20, (unsigned long long)maximum >> 20);
			else
				snprintf(message, sizeof(message), "vita: ux0: free space unknown (devctl and app manager both refused)");
			vita_host_log(message);
		}
	}
	{
		SceUID thread = sceKernelCreateThread("halo", game_thread, 0x10000100, GAME_THREAD_STACK_SIZE, 0,
			0x10000 /* core 0 */, NULL);
		int status = 0;

		if (thread < 0)
		{
			vita_host_log("vita: cannot create the game thread");
			status = halo_main(1, arguments);
		}
		else
		{
			sceKernelStartThread(thread, 0, NULL);
			sceKernelWaitThreadEnd(thread, &status, NULL);
		}
		/* (never a return into _start: its __libc_fini_array and exit()
		would tear newlib down under the running threads. The game's own
		end - its menu's quit - goes through exit()'s handlers as before,
		process_end last; a game thread that ended in exit() already began
		the process's end, which is finished here) */
		if (__atomic_load_n(&process_exit_state, __ATOMIC_ACQUIRE) != 0)
			vita_process_exit(status);
		exit(status);
	}
}

/* The log goes to ux0:data/haloce-vita/halo.log through a thread of its
own: written from the game's threads, three sceIoWrite calls a line waited
for the memory card, which a background write or the cache file thread's
reads keep busy for up to a second (the frame after a checkpoint froze on a
log line while the checkpoint was being written). A line is copied into a
ring the log thread empties; a line that says it crashes for the dump is
written at once, with everything before it, since the crash follows. */
#define LOG_RING_SIZE (256 * 1024)
static char log_ring[LOG_RING_SIZE];
static volatile unsigned long log_head, log_tail; /* written up to / queued up to */
static volatile int log_lock;
static SceUID log_file = -1, log_semaphore = -1;
static int log_thread_state; /* 0 none, 1 running, -1 could not start */

static void log_acquire(void)
{
	while (__atomic_load_n(&log_lock, __ATOMIC_RELAXED) ||
		__atomic_exchange_n(&log_lock, 1, __ATOMIC_ACQUIRE))
		;
}

static void log_release(void)
{
	__atomic_store_n(&log_lock, 0, __ATOMIC_RELEASE);
}

/* writes what the ring holds (the log thread, or a crashing line's thread) */
static void log_drain(void)
{
	static volatile int draining;
	char chunk[16 * 1024];

	while (__atomic_load_n(&draining, __ATOMIC_RELAXED) ||
		__atomic_exchange_n(&draining, 1, __ATOMIC_ACQUIRE))
		sceKernelDelayThread(100);
	for (;;)
	{
		unsigned long length, start, first;

		/* (the lock is held only to read where the lines end: the bytes up
		to there are the drain's alone until log_head moves past them, so a
		log thread on the fourth core, put off by the system's processes
		there, never keeps the game's threads spinning at the lock) */
		log_acquire();
		length = log_tail - log_head;
		log_release();
		if (length > sizeof(chunk))
			length = sizeof(chunk);
		start = log_head % LOG_RING_SIZE;
		first = length < LOG_RING_SIZE - start ? length : LOG_RING_SIZE - start;
		memcpy(chunk, log_ring + start, first);
		memcpy(chunk + first, log_ring, length - first);
		log_acquire();
		log_head += length;
		log_release();
		if (!length)
			break;
		if (log_file >= 0)
			sceIoWrite(log_file, chunk, length);
	}
	__atomic_store_n(&draining, 0, __ATOMIC_RELEASE);
}

static int log_thread(SceSize arguments_size, void *arguments)
{
	(void)arguments_size;
	(void)arguments;
	/* (Fourth core helpers: the lines wait in the ring; a game's thread
	writes them itself only when the ring is full) */
	vita_host_fourth_core_join("log", 2);
	for (;;)
	{
		sceKernelWaitSema(log_semaphore, 1, NULL);
		log_drain();
	}
	return 0;
}

void vita_host_log(const char *line)
{
	char text[1100];
	unsigned long long now = sceKernelGetProcessTimeWide();
	int length;
	int crashing = strstr(line, "crash") != NULL;

	if (log_file < 0)
		log_file = sceIoOpen(VITA_DATA_DIRECTORY "/halo.log", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_APPEND, 0666);
	length = snprintf(text, sizeof(text), "%7llu.%03llu %s\n", now / 1000000ULL, now / 1000ULL % 1000ULL, line);
	if (length < 0)
		return;
	if (length >= (int)sizeof(text))
	{
		length = sizeof(text) - 1;
		text[length - 1] = '\n';
	}
	sceClibPrintf("%s", text);
	/* (the thread, its stack and its semaphore are made after the memory
	window: made before it, at the first line logged, they moved the window
	- and with it the game state, whose absolute pointers a campaign save
	keeps - so the previous build's save resumed into a crash in
	update_queues_reset_and_fill_with_lies) */
	if (log_thread_state == 0 && log_thread_allowed)
	{
		log_thread_state = -1;
		log_semaphore = sceKernelCreateSema("halo log", 0, 0, 0x7fffffff, NULL);
		if (log_semaphore >= 0)
		{
			SceUID thread = sceKernelCreateThread("halo log", log_thread, 0x10000100, 32 * 1024, 0, 0, NULL);

			if (thread >= 0 && sceKernelStartThread(thread, 0, NULL) >= 0)
				log_thread_state = 1;
		}
	}
	log_acquire();
	if (log_thread_state == 1 && !crashing && log_tail - log_head + (unsigned long)length <= LOG_RING_SIZE)
	{
		unsigned long start = log_tail % LOG_RING_SIZE;
		unsigned long first = (unsigned long)length < LOG_RING_SIZE - start ? (unsigned long)length : LOG_RING_SIZE - start;

		memcpy(log_ring + start, text, first);
		memcpy(log_ring, text + first, (unsigned long)length - first);
		log_tail += (unsigned long)length;
		log_release();
		sceKernelSignalSema(log_semaphore, 1);
		return;
	}
	log_release();
	/* (no thread, a full ring, or a crash on its way: in order, now) */
	log_drain();
	if (log_file >= 0)
		sceIoWrite(log_file, text, length);
}
