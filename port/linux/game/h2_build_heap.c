/*
H2_BUILD_HEAP.C

The Halo 2 level builder's heap (h2_build_heap.h): TLSF over memory blocks
of user RAM for its small allocations, a memory block of its own for each
large one (given back as soon as it is freed: the level's tag data, grown a
quarter at a time to 20 MB, would otherwise leave every size it passed
through in the heap's blocks).
*/

/* ---------- headers */

#include "h2_build_heap.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#if H2_BUILD_HEAP
#include "../../third_party/tlsf/tlsf.h"
#ifdef HALO_VITA
/* (port/vita/host/vita_main.c) */
void *vita_host_block_alloc(const char *name, unsigned long size, int *uid);
void vita_host_block_free(int uid);
unsigned long vita_host_free_user_bytes(void);
#else
#include <sys/mman.h>
#ifdef _WIN32
/* (the Windows build of the gxm-null level builder, tools/windows_build.py:
no execinfo there - the trace keeps no frames) */
static int backtrace(void **frames, int size)
{
	(void)frames;
	(void)size;
	return 0;
}
#else
#include <execinfo.h>
#endif
#endif
#endif

void platform_log(char const *format, ...);

#if H2_BUILD_HEAP

/* ---------- constants */

enum
{
	/* the small allocations' blocks: each this size */
	BUILD_HEAP_BLOCK_BYTES = 2 * 1024 * 1024,
	BUILD_HEAP_MAXIMUM_BLOCKS = 64,
	/* an allocation this large or larger: a block of its own */
	BUILD_HEAP_LARGE_BYTES = 128 * 1024,
	BUILD_HEAP_MAXIMUM_LARGE = 512,
	/* the most its blocks may hold: on the Vita the system's free user RAM
less a margin when a build begins (60-70 MB free with the menus up), on
the harness 64 MB (HALO_H2_BUILD_HEAP_MB either way) */
	BUILD_HEAP_DEFAULT_MB = 64,
	/* the most an allocation the heap has no room for may take of the C
	heap during a build */
	BUILD_HEAP_C_HEAP_MOST = 4 * 1024 * 1024,
	BUILD_HEAP_VITA_MARGIN_MB = 8,
	BUILD_HEAP_PAGE = 4096,
	/* (every allocation aligned as the C library's on these targets, and
	for the builder's SSE/NEON moves) */
	BUILD_HEAP_ALIGNMENT = 16,
	/* (harness, HALO_H2_BUILD_HEAP_TRACE=1) the live allocations' callers */
	BUILD_HEAP_TRACE_SLOTS = 1 << 18,
	BUILD_HEAP_TRACE_FRAMES = 5,
};

/* ---------- structures */

struct heap_block
{
	unsigned char *base;
	unsigned long bytes;
	int uid;
	/* (the small blocks) its pool in the heap, and the bytes given out in it */
	pool_t pool;
	unsigned long in_use;
	/* (the large ones) the bytes asked for */
	unsigned long size;
};

/* ---------- globals */

static struct
{
	pthread_mutex_t lock;
	/* a build runs: allocations are the heap's */
	int active;
	tlsf_t heap;
	struct heap_block blocks[BUILD_HEAP_MAXIMUM_BLOCKS];
	long block_count;
	struct heap_block large[BUILD_HEAP_MAXIMUM_LARGE];
	long large_count;
	/* the blocks' bytes, now and at most */
	unsigned long block_bytes, block_peak;
	/* bytes given out now and at most since the build began; allocations
	the heap had no room for (the C heap's) */
	unsigned long in_use, peak, refused;
	long limit_mb;
	int trace;
	/* memory blocks made since the build began */
	unsigned long blocks_made;
	/* large allocations refused outright since the build began (no room in
	the heap, too large for the C heap): h2_build_heap_refused_large */
	unsigned long refused_large;
} build_heap = { PTHREAD_MUTEX_INITIALIZER, 0, NULL, { { NULL } }, 0, { { NULL } }, 0, 0, 0, 0, 0, 0, -1, -1, 0, 0 };

#ifndef HALO_VITA
static struct
{
	void *pointer;
	void *frames[BUILD_HEAP_TRACE_FRAMES];
} *build_heap_trace;
#endif

/* ---------- private code */

static void *block_get(unsigned long bytes, int *uid)
{
	build_heap.blocks_made++;
#ifdef HALO_VITA
	return vita_host_block_alloc("halo_h2_build_heap", bytes, uid);
#else
	void *p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);

	*uid = -1;
	return p == MAP_FAILED ? NULL : p;
#endif
}

static void block_put(void *base, unsigned long bytes, int uid)
{
#ifdef HALO_VITA
	(void)base;
	(void)bytes;
	vita_host_block_free(uid);
#else
	(void)uid;
	munmap(base, bytes);
#endif
}

static unsigned long limit_bytes(void)
{
	if (build_heap.limit_mb < 0)
	{
		char const *setting = getenv("HALO_H2_BUILD_HEAP_MB");

		build_heap.limit_mb = setting ? atol(setting) : BUILD_HEAP_DEFAULT_MB;
#ifdef HALO_VITA
		if (!setting)
		{
			/* (what this build may have of what is free now, with what the
			heap already holds) */
			long free_mb = (long)(vita_host_free_user_bytes() / (1024 * 1024)) + (long)(build_heap.block_bytes / (1024 * 1024));

			build_heap.limit_mb = free_mb > BUILD_HEAP_VITA_MARGIN_MB ? free_mb - BUILD_HEAP_VITA_MARGIN_MB : 0;
			/* (at least 48 MB tried: Vita3K's free figure does not follow
			blocks given back, and a block the system has no room for is only
			refused - its allocations the C heap's) */
			if (build_heap.limit_mb < 48)
				build_heap.limit_mb = 48;
		}
#endif
		if (build_heap.limit_mb < 0)
			build_heap.limit_mb = 0;
	}
	return (unsigned long)build_heap.limit_mb * 1024 * 1024;
}

static void blocks_added(unsigned long bytes)
{
	build_heap.block_bytes += bytes;
	if (build_heap.block_bytes > build_heap.block_peak)
		build_heap.block_peak = build_heap.block_bytes;
}

/* the small block pointer lies in (-1: none) */
static long small_block_of(void const *pointer)
{
	long i;

	for (i = 0; i < build_heap.block_count; i++)
	{
		if ((unsigned char const *)pointer >= build_heap.blocks[i].base &&
			(unsigned char const *)pointer < build_heap.blocks[i].base + build_heap.blocks[i].bytes)
			return i;
	}
	return -1;
}

/* the large allocation pointer is (-1: none) */
static long large_of(void const *pointer)
{
	long i;

	for (i = 0; i < build_heap.large_count; i++)
	{
		if (build_heap.large[i].base == pointer)
			return i;
	}
	return -1;
}

static int owns_unlocked(void const *pointer)
{
	return small_block_of(pointer) >= 0 || large_of(pointer) >= 0;
}

/* a small block more (the heap made in the first); FALSE at the limit or
with no memory */
static int grow_unlocked(void)
{
	unsigned long bytes = BUILD_HEAP_BLOCK_BYTES;
	unsigned char *base;
	pool_t pool;
	int uid = -1;

	if (build_heap.block_count >= BUILD_HEAP_MAXIMUM_BLOCKS || build_heap.block_bytes + bytes > limit_bytes())
		return 0;
	base = block_get(bytes, &uid);
	if (!base)
		return 0;
	if (!build_heap.heap)
	{
		build_heap.heap = tlsf_create_with_pool(base, bytes);
		pool = build_heap.heap ? tlsf_get_pool(build_heap.heap) : NULL;
	}
	else
		pool = tlsf_add_pool(build_heap.heap, base, bytes);
	if (!pool)
	{
		block_put(base, bytes, uid);
		return 0;
	}
	memset(&build_heap.blocks[build_heap.block_count], 0, sizeof(build_heap.blocks[0]));
	build_heap.blocks[build_heap.block_count].base = base;
	build_heap.blocks[build_heap.block_count].bytes = bytes;
	build_heap.blocks[build_heap.block_count].uid = uid;
	build_heap.blocks[build_heap.block_count].pool = pool;
	build_heap.block_count++;
	blocks_added(bytes);
	return 1;
}

/* every small block given back (nothing of them in use) */
static void small_blocks_release_unlocked(void)
{
	long i;

	build_heap.heap = NULL;
	for (i = build_heap.block_count - 1; i >= 0; i--)
	{
		block_put(build_heap.blocks[i].base, build_heap.blocks[i].bytes, build_heap.blocks[i].uid);
		build_heap.block_bytes -= build_heap.blocks[i].bytes;
	}
	build_heap.block_count = 0;
}

/* (harness) a live allocation's callers, or none */
static void trace_note(void *pointer, int add)
{
#ifndef HALO_VITA
	unsigned long slot, probe;

	if (build_heap.trace < 0)
		build_heap.trace = getenv("HALO_H2_BUILD_HEAP_TRACE") && atoi(getenv("HALO_H2_BUILD_HEAP_TRACE"));
	if (!build_heap.trace)
		return;
	if (!build_heap_trace)
	{
		build_heap_trace = mmap(NULL, sizeof(*build_heap_trace) * BUILD_HEAP_TRACE_SLOTS, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (build_heap_trace == MAP_FAILED)
		{
			build_heap_trace = NULL;
			build_heap.trace = 0;
			return;
		}
	}
	slot = ((unsigned long)pointer >> 4) * 2654435761UL % BUILD_HEAP_TRACE_SLOTS;
	for (probe = 0; probe < BUILD_HEAP_TRACE_SLOTS; probe++, slot = (slot + 1) % BUILD_HEAP_TRACE_SLOTS)
	{
		if (add && (!build_heap_trace[slot].pointer || build_heap_trace[slot].pointer == (void *)1))
		{
			void *frames[BUILD_HEAP_TRACE_FRAMES + 2];
			int count = backtrace(frames, BUILD_HEAP_TRACE_FRAMES + 2), i;

			build_heap_trace[slot].pointer = pointer;
			for (i = 0; i < BUILD_HEAP_TRACE_FRAMES; i++)
				build_heap_trace[slot].frames[i] = i + 2 < count ? frames[i + 2] : NULL;
			return;
		}
		if (!add && build_heap_trace[slot].pointer == pointer)
		{
			/* (a tombstone: the probes past it go on) */
			build_heap_trace[slot].pointer = (void *)1;
			return;
		}
		if (!build_heap_trace[slot].pointer)
			return;
	}
#else
	(void)pointer;
	(void)add;
#endif
}

static void trace_log_live(void)
{
#ifndef HALO_VITA
	unsigned long slot;
	long logged = 0;

	if (!build_heap_trace)
		return;
	for (slot = 0; slot < BUILD_HEAP_TRACE_SLOTS && logged < 24; slot++)
	{
		if (build_heap_trace[slot].pointer && build_heap_trace[slot].pointer != (void *)1)
		{
			platform_log("h2 build heap: still held: %p (%lu bytes) from %p %p %p %p %p", build_heap_trace[slot].pointer,
				large_of(build_heap_trace[slot].pointer) >= 0 ? build_heap.large[large_of(build_heap_trace[slot].pointer)].size :
				(unsigned long)tlsf_block_size(build_heap_trace[slot].pointer),
				build_heap_trace[slot].frames[0], build_heap_trace[slot].frames[1], build_heap_trace[slot].frames[2],
				build_heap_trace[slot].frames[3], build_heap_trace[slot].frames[4]);
			logged++;
		}
	}
#endif
}

/* (harness, debug) the live allocations' bytes by their two nearest callers,
the most first */
void h2_build_heap_trace_log(char const *when)
{
#ifndef HALO_VITA
	enum { SITES = 4096, TOP = 20 };
	static struct { void *a, *b; unsigned long bytes, count; } sites[SITES];
	unsigned long slot, used = 0, i, j;

	pthread_mutex_lock(&build_heap.lock);
	if (!build_heap_trace)
	{
		pthread_mutex_unlock(&build_heap.lock);
		return;
	}
	memset(sites, 0, sizeof(sites));
	for (slot = 0; slot < BUILD_HEAP_TRACE_SLOTS; slot++)
	{
		void *pointer = build_heap_trace[slot].pointer;
		unsigned long bytes;

		if (!pointer || pointer == (void *)1)
			continue;
		bytes = large_of(pointer) >= 0 ? build_heap.large[large_of(pointer)].size : (unsigned long)tlsf_block_size(pointer);
		for (i = 0; i < used; i++)
			if (sites[i].a == build_heap_trace[slot].frames[1] && sites[i].b == build_heap_trace[slot].frames[2])
				break;
		if (i == used)
		{
			if (used == SITES)
				continue;
			sites[used].a = build_heap_trace[slot].frames[1];
			sites[used].b = build_heap_trace[slot].frames[2];
			used++;
		}
		sites[i].bytes += bytes;
		sites[i].count++;
	}
	for (j = 0; j < TOP && j < used; j++)
	{
		unsigned long best = j;

		for (i = j + 1; i < used; i++)
			if (sites[i].bytes > sites[best].bytes)
				best = i;
		if (best != j)
		{
			sites[SITES - 1] = sites[j];
			sites[j] = sites[best];
			sites[best] = sites[SITES - 1];
		}
		platform_log("h2 build heap at %s: %lu KB in %lu from %p %p", when, sites[j].bytes / 1024, sites[j].count,
			sites[j].a, sites[j].b);
	}
	pthread_mutex_unlock(&build_heap.lock);
#else
	(void)when;
#endif
}

static void *allocate_unlocked(size_t size)
{
	void *p = NULL;

	if (!size)
		size = 1;
	if (size >= BUILD_HEAP_LARGE_BYTES)
	{
		/* (a block of its own, whole pages) */
		unsigned long bytes = ((unsigned long)size + BUILD_HEAP_PAGE - 1) & ~(unsigned long)(BUILD_HEAP_PAGE - 1);
		int uid = -1;

		if (build_heap.large_count < BUILD_HEAP_MAXIMUM_LARGE && build_heap.block_bytes + bytes <= limit_bytes())
			p = block_get(bytes, &uid);
		if (p)
		{
			struct heap_block *large = &build_heap.large[build_heap.large_count++];

			memset(large, 0, sizeof(*large));
			large->base = p;
			large->bytes = bytes;
			large->uid = uid;
			large->size = (unsigned long)size;
			blocks_added(bytes);
			build_heap.in_use += bytes;
		}
		/* (no room for a block of its own: the small blocks' free room, if
		any is that long - what smaller ones let go of there) */
		else if (build_heap.heap && size <= BUILD_HEAP_BLOCK_BYTES / 2 &&
			(p = tlsf_memalign(build_heap.heap, BUILD_HEAP_ALIGNMENT, size)) != NULL)
		{
			long block = small_block_of(p);
			unsigned long bytes = (unsigned long)tlsf_block_size(p);

			if (block >= 0)
				build_heap.blocks[block].in_use += bytes;
			build_heap.in_use += bytes;
		}
	}
	else
	{
		long block;

		if (build_heap.heap)
			p = tlsf_memalign(build_heap.heap, BUILD_HEAP_ALIGNMENT, size);
		if (!p && grow_unlocked())
			p = tlsf_memalign(build_heap.heap, BUILD_HEAP_ALIGNMENT, size);
		if (p && (block = small_block_of(p)) >= 0)
		{
			unsigned long bytes = (unsigned long)tlsf_block_size(p);

			build_heap.blocks[block].in_use += bytes;
			build_heap.in_use += bytes;
		}
	}
	if (p)
	{
		if (build_heap.in_use > build_heap.peak)
			build_heap.peak = build_heap.in_use;
		trace_note(p, 1);
	}
	else
	{
		build_heap.refused++;
		if (getenv("HALO_H2_DEBUG"))
		{
			unsigned long small = 0, small_used = 0, large = 0;
			long i;

			for (i = 0; i < build_heap.block_count; i++)
				small += build_heap.blocks[i].bytes, small_used += build_heap.blocks[i].in_use;
			for (i = 0; i < build_heap.large_count; i++)
				large += build_heap.large[i].bytes;
			platform_log("h2 build heap: %lu bytes refused (%lu KB in use, %lu KB of blocks: %ld small %lu KB holding %lu KB, %ld large %lu KB; "
				"room %ld MB)", (unsigned long)size, build_heap.in_use / 1024, build_heap.block_bytes / 1024, build_heap.block_count,
				small / 1024, small_used / 1024, build_heap.large_count, large / 1024, build_heap.limit_mb);
		}
	}
	return p;
}

/* the bytes of the heap's allocation at pointer that may be read */
static unsigned long size_unlocked(void *pointer)
{
	long large = large_of(pointer);

	return large >= 0 ? build_heap.large[large].size : (unsigned long)tlsf_block_size(pointer);
}

static void release_unlocked(void *pointer)
{
	long large = large_of(pointer);

	trace_note(pointer, 0);
	if (large >= 0)
	{
		struct heap_block block = build_heap.large[large];

		build_heap.large[large] = build_heap.large[--build_heap.large_count];
		build_heap.in_use = build_heap.in_use > block.bytes ? build_heap.in_use - block.bytes : 0;
		build_heap.block_bytes -= block.bytes;
		block_put(block.base, block.bytes, block.uid);
	}
	else
	{
		long block = small_block_of(pointer);
		unsigned long bytes = (unsigned long)tlsf_block_size(pointer);

		if (block >= 0)
			build_heap.blocks[block].in_use = build_heap.blocks[block].in_use > bytes ? build_heap.blocks[block].in_use - bytes : 0;
		build_heap.in_use = build_heap.in_use > bytes ? build_heap.in_use - bytes : 0;
		tlsf_free(build_heap.heap, pointer);
		/* (an empty block past the first, which holds the heap's own
		structure, given back while a build runs on) */
		if (block > 0 && !build_heap.blocks[block].in_use)
		{
			struct heap_block empty = build_heap.blocks[block];

			tlsf_remove_pool(build_heap.heap, empty.pool);
			build_heap.blocks[block] = build_heap.blocks[--build_heap.block_count];
			build_heap.block_bytes -= empty.bytes;
			block_put(empty.base, empty.bytes, empty.uid);
		}
	}
	/* (the last of what a build kept past its end: the blocks back) */
	if (!build_heap.active && !build_heap.in_use && build_heap.heap)
		small_blocks_release_unlocked();
}

/* ---------- public code */

void h2_build_heap_begin(void)
{
	pthread_mutex_lock(&build_heap.lock);
	build_heap.active = 1;
	build_heap.blocks_made = 0;
	/* (the limit taken again: what is free now) */
	build_heap.limit_mb = -1;
	limit_bytes();
	build_heap.peak = build_heap.in_use;
	build_heap.block_peak = build_heap.block_bytes;
	build_heap.refused = 0;
	build_heap.refused_large = 0;
	pthread_mutex_unlock(&build_heap.lock);
}

void h2_build_heap_end(void)
{
	unsigned long in_use, peak, blocks, blocks_now, refused;

	pthread_mutex_lock(&build_heap.lock);
	build_heap.active = 0;
	in_use = build_heap.in_use;
	peak = build_heap.peak;
	blocks = build_heap.block_peak;
	refused = build_heap.refused;
	if (in_use)
		trace_log_live();
	if (!in_use && build_heap.heap)
		small_blocks_release_unlocked();
	blocks_now = build_heap.block_bytes;
	pthread_mutex_unlock(&build_heap.lock);
	platform_log("h2 level: the build's own heap (user RAM): %lu KB at most in %lu KB of blocks at most (room %ld MB, %lu "
		"blocks made), %lu KB still held (%lu KB of blocks kept), %lu allocations it had no room for (the C heap's)", peak / 1024,
		blocks / 1024, build_heap.limit_mb, build_heap.blocks_made, in_use / 1024, blocks_now / 1024, refused);
}

void *h2_build_heap_malloc(size_t size)
{
	void *p = NULL;

	int active;

	pthread_mutex_lock(&build_heap.lock);
	active = build_heap.active;
	if (active)
		p = allocate_unlocked(size);
	pthread_mutex_unlock(&build_heap.lock);
#ifndef HALO_VITA
	/* (harness, debug) HALO_H2_BUILD_HEAP_TRACE_AT_KB: the live allocations
	by caller once, when the heap first holds that much, or (0) first has no
	room for one of 4 MB or more (with HALO_H2_BUILD_HEAP_TRACE=1) */
	{
		static int traced;
		char const *at = getenv("HALO_H2_BUILD_HEAP_TRACE_AT_KB");

		if (!traced && at && active && ((p && atol(at) > 0 && build_heap.in_use / 1024 >= (unsigned long)atol(at)) ||
			(!p && atol(at) == 0 && size >= BUILD_HEAP_C_HEAP_MOST)))
		{
			traced = 1;
			h2_build_heap_trace_log("its most");
		}
	}
#endif
	/* (a large one the heap had no room for is refused, not the C heap's:
	the Vita's has 14-21 MB free, and the builder's large buffers - the tag
	data's room, a BSP's - try less when refused (bytes_reserve). The
	harness's C heap took a campaign level's 28 MB tag data whole and hid
	it) */
	if (!p && active && size >= BUILD_HEAP_C_HEAP_MOST)
	{
		pthread_mutex_lock(&build_heap.lock);
		build_heap.refused_large++;
		pthread_mutex_unlock(&build_heap.lock);
		return NULL;
	}
	return p ? p : malloc(size);
}

void *h2_build_heap_calloc(size_t count, size_t size)
{
	void *p;

	if (count && size > (size_t)-1 / count)
		return NULL;
	p = h2_build_heap_malloc(count * size);
	if (p)
		memset(p, 0, count * size);
	return p;
}

void h2_build_heap_free(void *pointer)
{
	if (!pointer)
		return;
	pthread_mutex_lock(&build_heap.lock);
	if (owns_unlocked(pointer))
	{
		release_unlocked(pointer);
		pthread_mutex_unlock(&build_heap.lock);
		return;
	}
	pthread_mutex_unlock(&build_heap.lock);
	free(pointer);
}

void *h2_build_heap_realloc(void *pointer, size_t size)
{
	void *moved = NULL;
	unsigned long old_size;

	if (!pointer)
		return h2_build_heap_malloc(size);
	if (!size)
	{
		h2_build_heap_free(pointer);
		return NULL;
	}
	pthread_mutex_lock(&build_heap.lock);
	if (!owns_unlocked(pointer))
	{
		pthread_mutex_unlock(&build_heap.lock);
		/* (the C heap's: grown there) */
		return realloc(pointer, size);
	}
	old_size = size_unlocked(pointer);
	/* (one that still fits stays; else moved, within the heap if it has
	room) */
	if ((size_t)old_size >= size)
	{
		pthread_mutex_unlock(&build_heap.lock);
		return pointer;
	}
	moved = allocate_unlocked(size);
	if (moved)
	{
		memcpy(moved, pointer, old_size < size ? old_size : size);
		release_unlocked(pointer);
		pthread_mutex_unlock(&build_heap.lock);
		return moved;
	}
	pthread_mutex_unlock(&build_heap.lock);
	/* (no room in the heap: the C heap's, a small one) */
	if (size >= BUILD_HEAP_C_HEAP_MOST)
		return NULL;
	moved = malloc(size);
	if (moved)
	{
		memcpy(moved, pointer, old_size < size ? old_size : size);
		h2_build_heap_free(pointer);
	}
	return moved;
}

int h2_build_heap_active(void)
{
	int active;

	pthread_mutex_lock(&build_heap.lock);
	active = build_heap.active;
	pthread_mutex_unlock(&build_heap.lock);
	return active;
}

int h2_build_heap_owns(void const *pointer)
{
	int owns;

	if (!pointer || (!build_heap.block_count && !build_heap.large_count))
		return 0;
	pthread_mutex_lock(&build_heap.lock);
	owns = owns_unlocked(pointer);
	pthread_mutex_unlock(&build_heap.lock);
	return owns;
}

void h2_build_heap_figures(unsigned long *in_use, unsigned long *peak, unsigned long *blocks)
{
	pthread_mutex_lock(&build_heap.lock);
	*in_use = build_heap.in_use;
	*peak = build_heap.peak;
	*blocks = build_heap.block_bytes;
	pthread_mutex_unlock(&build_heap.lock);
}

unsigned long h2_build_heap_refused_large(void)
{
	unsigned long count;

	pthread_mutex_lock(&build_heap.lock);
	count = build_heap.refused_large;
	pthread_mutex_unlock(&build_heap.lock);
	return count;
}

#else

void h2_build_heap_trace_log(char const *when)
{
	(void)when;
}

void h2_build_heap_begin(void)
{
}

void h2_build_heap_end(void)
{
}

void *h2_build_heap_malloc(size_t size)
{
	return malloc(size);
}

void *h2_build_heap_calloc(size_t count, size_t size)
{
	return calloc(count, size);
}

void *h2_build_heap_realloc(void *pointer, size_t size)
{
	return realloc(pointer, size);
}

void h2_build_heap_free(void *pointer)
{
	free(pointer);
}

int h2_build_heap_active(void)
{
	return 0;
}

int h2_build_heap_owns(void const *pointer)
{
	(void)pointer;
	return 0;
}

void h2_build_heap_figures(unsigned long *in_use, unsigned long *peak, unsigned long *blocks)
{
	*in_use = *peak = *blocks = 0;
}

unsigned long h2_build_heap_refused_large(void)
{
	return 0;
}

#endif
