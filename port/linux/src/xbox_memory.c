/*
XBOX_MEMORY.C

Xbox contiguous memory (XPhysicalAlloc) and page protection for the Linux
build.

On the Xbox, physical memory at address P is visible at virtual address
0x80000000 + P. The game asks for its game state and tag cache at fixed
addresses that way (physical_memory_map.c), and Direct3D resources carry
physical addresses in their Data fields. A 32-bit Linux process on a 64-bit
kernel owns the whole 4 GB address space, so the layer reserves the same
virtual window at start-up and allocates page-granular blocks inside it:
placed requests at exactly the address asked for, the rest top-down as the
Xbox kernel does.

The experimental Halo Custom Edition map loading needs the window Custom
Edition tag data are linked to, 0x40440000, reserved the same way when
HALO_CUSTOM_EDITION is set (docs/custom_edition_caches.md).
*/

#include "platform.h"
#include "port_config.h"
#include "../game/cache_file_formats.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#ifndef HALO_VITA
#include <sys/mman.h>
#endif
#include <unistd.h>
#ifdef HALO_VITA
#include "vita_host.h"
#endif

#define PAGE_SIZE_BYTES 0x1000UL
#define CONTIGUOUS_PAGE_COUNT (PLATFORM_CONTIGUOUS_SIZE / PAGE_SIZE_BYTES)

/* per page: 0 free, otherwise the protection of the block (PAGE_*); the
first page of a block also records the block length */
static DWORD page_protection[CONTIGUOUS_PAGE_COUNT];
static unsigned long block_page_count[CONTIGUOUS_PAGE_COUNT];
#if !defined(HALO_VITA) && defined(__GLIBC__)
/* (harness, debug) HALO_WINDOW_CENSUS=1: each block's callers, for
platform_contiguous_census: what holds the window, by who asked */
#include <execinfo.h>
enum { WINDOW_CENSUS_FRAMES = 6 };
static void *block_callers[CONTIGUOUS_PAGE_COUNT][WINDOW_CENSUS_FRAMES];
static int window_census_on(void)
{
	static int on = -1;

	if (on < 0)
		on = getenv("HALO_WINDOW_CENSUS") && atoi(getenv("HALO_WINDOW_CENSUS")) != 0;
	return on;
}
#endif
static BOOL arena_reserved = FALSE;
static pthread_mutex_t arena_lock = PTHREAD_MUTEX_INITIALIZER;
static void *custom_edition_tag_cache = NULL;
static unsigned long window_floor_page(void);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
#define SIDE_BLOCKS
/* (the side blocks, below) */
static BOOL side_free(void *address);
static unsigned long side_block_size(const void *address);
#if !defined(HALO_VITA)
static void side_range_reserve(void);
#endif
#endif

#ifdef HALO_VITA
/* no page protection on the Vita: protections are only recorded */
unsigned long platform_contiguous_base;

/* Where the blocks are laid out from, top down. The game state lives in
the window and keeps absolute pointers (data arrays to their datums,
object headers to objects, memory pool links, and the tag data it points
into), which a campaign save keeps too: a save resumes only with every
block where it was. The window itself lands where the system puts it,
which moves by a megabyte whenever the program's data segment crosses a
megabyte (v1.0 and v1.0.1: window at 0x86400000; a build whose data
segment reached 10 MB: 0x86500000, and v1.0.1 saves did not resume). The
blocks are therefore laid out from v1.0's window top, 0x8D400000, down -
the game state at 0x8C0E4000 as in v1.0 and v1.0.1 - whenever the window
reaches that high; the space above stays unused. */
#define VITA_LAYOUT_TOP 0x8D400000UL
static unsigned long layout_top_page = CONTIGUOUS_PAGE_COUNT;

static void contiguous_arena_reserve(void)
{
	unsigned long size = 0;
	void *arena = vita_host_arena(&size);

	if (arena && size >= PLATFORM_CONTIGUOUS_SIZE)
	{
		unsigned long base = (unsigned long)arena;

		platform_contiguous_base = base;
		/* the first page stays unused: physical address 0 means none */
		page_protection[0] = PAGE_NOACCESS;
		block_page_count[0] = 1;
		arena_reserved = TRUE;
		if (VITA_LAYOUT_TOP > base + 64UL * 1024 * 1024 && VITA_LAYOUT_TOP <= base + PLATFORM_CONTIGUOUS_SIZE)
		{
			layout_top_page = (VITA_LAYOUT_TOP - base) / PAGE_SIZE_BYTES;
			platform_log("memory window at 0x%08lx: blocks laid out from 0x%08lx down, as in v1.0 and v1.0.1",
				base, VITA_LAYOUT_TOP);
		}
		else
		{
			platform_log("memory window at 0x%08lx: WARNING: it does not reach 0x%08lx, so the blocks are not where "
				"v1.0 and v1.0.1 put them, and their campaign saves will not resume (the level starts over)",
				base, VITA_LAYOUT_TOP);
		}
	}
	else
	{
		platform_log("the host has no %lu byte memory window (it has %lu)",
			(unsigned long)PLATFORM_CONTIGUOUS_SIZE, size);
	}
}
#else
static int protection_to_host(DWORD protect)
{
	switch (protect & 0xff)
	{
	case PAGE_NOACCESS: return PROT_NONE;
	case PAGE_READONLY: return PROT_READ;
	case PAGE_EXECUTE: return PROT_EXEC;
	case PAGE_EXECUTE_READ: return PROT_READ | PROT_EXEC;
	case PAGE_EXECUTE_READWRITE: return PROT_READ | PROT_WRITE | PROT_EXEC;
	default: return PROT_READ | PROT_WRITE;
	}
}

/* Reserve the window before anything else can map into it. */
__attribute__((constructor(101)))
static void contiguous_arena_reserve(void)
{
	void *wanted = (void *)PLATFORM_CONTIGUOUS_BASE;
	void *result = mmap(wanted, PLATFORM_CONTIGUOUS_SIZE, PROT_NONE,
		MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);

	if (result == wanted)
	{
		arena_reserved = TRUE;
#if defined(HALO_GXM_NULL)
		/* (and the side blocks' range after it, now: under valgrind the
		process's own mappings were placed there before the first side
		block was asked for - no Halo 2 texture bases, the texture cache's
		every bitmap) */
		side_range_reserve();
#endif
	}
	else
	{
		if (result != MAP_FAILED)
			munmap(result, PLATFORM_CONTIGUOUS_SIZE);
		platform_log("cannot reserve the Xbox contiguous memory window at %p (%s)",
			wanted, strerror(errno));
	}
}
#endif

/* The Custom Edition tag cache, with room for OpenSauce's memory upgrades,
reserved and committed (lazily, pages are backed when touched) before
anything else can map into it; only when asked for, since it takes 36 MB of
address space below 2 GB. */
#ifndef HALO_VITA
__attribute__((constructor(102)))
static void custom_edition_tag_cache_reserve(void)
{
	void *wanted = (void *)CUSTOM_EDITION_TAG_CACHE_ADDRESS;
	void *result;

	/* (HALO_CUSTOM_EDITION_RELOCATE=1: none, so that the tags are loaded
	elsewhere and moved, as on the Vita - for the harness) */
	/* (the environment variable only: the settings are not read this
	early; without the window the tags are moved instead) */
	if (!getenv("HALO_CUSTOM_EDITION") || !strcmp(getenv("HALO_CUSTOM_EDITION"), "0") ||
		(getenv("HALO_CUSTOM_EDITION_RELOCATE") && atoi(getenv("HALO_CUSTOM_EDITION_RELOCATE"))))
		return;
	result = mmap(wanted, CUSTOM_EDITION_TAG_CACHE_BYTES_UPGRADED, PROT_READ | PROT_WRITE,
		MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
	if (result == wanted)
	{
		custom_edition_tag_cache = result;
	}
	else
	{
		if (result != MAP_FAILED)
			munmap(result, CUSTOM_EDITION_TAG_CACHE_BYTES_UPGRADED);
		platform_log("cannot reserve the Custom Edition tag cache at %p (%s)",
			wanted, strerror(errno));
	}
}
#endif

int halo_custom_edition_enabled(void)
{
	/* game.custom_edition (port_config.c); its environment variable, which
	the Vita's settings panel sets ("0" off), is read first and every time,
	so the panel's change takes at the next map list */
	const char *setting = getenv("HALO_CUSTOM_EDITION");

	if (setting)
		return setting[0] && strcmp(setting, "0") != 0 && strcmp(setting, "false") != 0;
	return config_boolean("game.custom_edition");
}

int halo_mcc_mods_enabled(void)
{
	/* game.mcc_mods (port_config.c): experimental, off unless chosen; read
	as halo_custom_edition_enabled is (the Vita's panel sets the variable,
	"0" off), and only with PC maps on */
	const char *setting = getenv("HALO_MCC_MODS");

	if (!halo_custom_edition_enabled())
		return 0;
	if (setting)
		return setting[0] && strcmp(setting, "0") != 0 && strcmp(setting, "false") != 0;
	return config_boolean("game.mcc_mods");
}

int halo_content_library_found(void)
{
#ifdef HALO_DEDICATED_SERVER
	/* (the dedicated server plays the Xbox maps alone) */
	return 0;
#else
	/* the Halo content folder (paths.content, HALO_CONTENT_ROOT, or found:
	xbox_files.c), holding MCC's halo1 maps; none, the Xbox maps alone */
	return platform_mcc_root(NULL, 0);
#endif
}

void *halo_custom_edition_tag_cache(void)
{
	return custom_edition_tag_cache;
}

#ifdef HALO_VITA
static int custom_edition_block = -1;
#else
static unsigned long custom_edition_mapping_bytes;
#endif
static void *custom_edition_allocation;

void *halo_custom_edition_tag_cache_acquire(unsigned long bytes)
{
	if (custom_edition_tag_cache)
		return bytes <= CUSTOM_EDITION_TAG_CACHE_BYTES_UPGRADED ? custom_edition_tag_cache : NULL;
	halo_custom_edition_tag_cache_release();
	bytes = (bytes + 0xFFFFUL) & ~0xFFFFUL;
#ifdef HALO_VITA
	/* a memory block of its own, outside the window (whose layout the
	campaign saves depend on), for as long as the map is loaded */
	custom_edition_allocation = vita_host_block_alloc("halo_custom_edition", bytes, &custom_edition_block);
#else
	{
		/* (perf/vita-data-layout) at the Custom Edition window's address when it
		is free, as the Xbox maps' tags always sit at the same place: the game
		state keeps raw pointers into the tags (a recorded animation's event
		stream, the HUD's messages, script threads), so an address that moved
		with the system's mmap randomisation made two runs of one build differ
		in the tick hash on MCC's maps - and a saved game would point into a
		tag cache that is no longer there. Anywhere else when it is taken. */
		void *result = MAP_FAILED;
		/* (debug) HALO_CE_TAG_CACHE_AT=<hex address>: there instead, as the
		Vita's memory block moves - the campaign save's tag pointer rebase
		(game_state.c) tested on the PC */
		unsigned long wanted = getenv("HALO_CE_TAG_CACHE_AT") ?
			strtoul(getenv("HALO_CE_TAG_CACHE_AT"), NULL, 16) & ~0xFFFFUL : CUSTOM_EDITION_TAG_CACHE_ADDRESS;

		if (bytes <= CUSTOM_EDITION_TAG_CACHE_BYTES_UPGRADED || wanted != CUSTOM_EDITION_TAG_CACHE_ADDRESS)
		{
			result = mmap((void *)wanted, bytes, PROT_READ | PROT_WRITE,
				MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
			if (result != MAP_FAILED && result != (void *)wanted)
			{
				munmap(result, bytes);
				result = MAP_FAILED;
			}
		}
		if (result == MAP_FAILED)
			result = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
		if (result != MAP_FAILED)
		{
			custom_edition_allocation = result;
			custom_edition_mapping_bytes = bytes;
		}
	}
#endif
	if (!custom_edition_allocation)
		platform_log("custom edition: no room for a %lu KB tag cache", bytes / 1024);
	else
		platform_log("custom edition: %lu KB tag cache at %p", bytes / 1024, custom_edition_allocation);
	return custom_edition_allocation;
}

void halo_custom_edition_tag_cache_release(void)
{
	if (!custom_edition_allocation)
		return;
#ifdef HALO_VITA
	vita_host_block_free(custom_edition_block);
	custom_edition_block = -1;
#else
	munmap(custom_edition_allocation, custom_edition_mapping_bytes);
	custom_edition_mapping_bytes = 0;
#endif
	custom_edition_allocation = NULL;
}

/* A Halo 2 level's large tag cache (source/cache/physical_memory_map.c):
its tags and biggest structure BSP need more than the fixed one. A memory
block of its own outside the window, as a Custom Edition map's tag cache,
for as long as such levels are loaded; on the Vita mapped for the GPU,
which draws the structure BSP's vertices where they are (d3d8_gxm.c's
memory_is_static). Zeroed. One at a time. */
#ifdef HALO_VITA
void *vgxm_mapped_block_alloc(const char *name, unsigned long size, int *uid);
void vgxm_mapped_block_free(void *base, int uid);
static int large_tag_cache_block = -1;
#endif
static void *large_tag_cache_allocation;
static unsigned long large_tag_cache_bytes;

void *halo_large_tag_cache_acquire(unsigned long bytes)
{
	void *result = NULL;

	if (large_tag_cache_allocation)
		return NULL;
	bytes = (bytes + 0xFFFFUL) & ~0xFFFFUL;
#ifdef HALO_VITA
	result = vgxm_mapped_block_alloc("halo_h2_tag_cache", bytes, &large_tag_cache_block);
	if (result)
		memset(result, 0, bytes);
#else
	result = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	if (result == MAP_FAILED)
		result = NULL;
#endif
	if (result)
	{
		large_tag_cache_allocation = result;
		large_tag_cache_bytes = bytes;
	}
	return result;
}

void halo_large_tag_cache_release(void *address)
{
	if (!address || address != large_tag_cache_allocation)
		return;
#ifdef HALO_VITA
	vgxm_mapped_block_free(address, large_tag_cache_block);
	large_tag_cache_block = -1;
#else
	munmap(address, large_tag_cache_bytes);
#endif
	large_tag_cache_allocation = NULL;
	large_tag_cache_bytes = 0;
}

/* A Halo 2 world's vertices and triangles apart from its tag cache (a
level whose tags, structure BSP and whole world room are more than the
tag cache holds: h2_world_load.inc world_room_carve). The GPU reads them
where they are (d3d8_gxm.c memory_is_static asks halo_world_geometry_holds):
on the Vita and its harness video memory first, the renderer's CDRAM
bookkeeping counting it (vgxm_geometry_block_alloc), else user RAM mapped
for the GPU, cached, as the large tag cache; elsewhere memory mapped of its
own. One at a time (a BSP switch gives the last back first). */
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
void *vgxm_geometry_block_alloc(unsigned long size, int *slot);
void vgxm_geometry_block_free(int slot);
#endif
extern void (*platform_renderer_map_unloaded)(void);
static struct
{
	unsigned char *base;
	unsigned long bytes;
	int slot, uid;
	const char *kind;
} world_geometry = { NULL, 0, -1, -1, NULL };

unsigned char *halo_world_geometry_acquire(unsigned long bytes)
{
	void *result = NULL;
	static int memory = -1;

	if (world_geometry.base || !bytes)
		return NULL;
	/* (HALO_H2_WORLD_APART_MEMORY=user: user RAM first, a test) */
	if (memory < 0)
		memory = getenv("HALO_H2_WORLD_APART_MEMORY") && !strcmp(getenv("HALO_H2_WORLD_APART_MEMORY"), "user");
	bytes = (bytes + 0xFFFFUL) & ~0xFFFFUL;
	world_geometry.slot = world_geometry.uid = -1;
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
	if (!memory)
	{
		result = vgxm_geometry_block_alloc(bytes, &world_geometry.slot);
		world_geometry.kind = "video memory (CDRAM)";
	}
#endif
	if (!result)
	{
#ifdef HALO_VITA
		result = vgxm_mapped_block_alloc("halo_h2_world_geometry", bytes, &world_geometry.uid);
#else
		result = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
		if (result == MAP_FAILED)
			result = NULL;
#endif
		world_geometry.kind = "user RAM";
	}
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
	/* (none: the texture pool - a cache, which grew into the video memory
	the last BSP's geometry gave back - given back as at a map's change, its
	textures decoded again as they are drawn, and the video memory tried
	again. The dev Vita's 03a: a revert to BSP 0 after BSP 3 found 6 MB of
	CDRAM for its 13 MB and the switch was refused, the game stopped at its
	tick) */
	if (!result && !memory && platform_renderer_map_unloaded)
	{
		platform_log("memory: no room for a world's %lu KB of geometry: the texture pool given back for it", bytes / 1024);
		platform_renderer_map_unloaded();
		result = vgxm_geometry_block_alloc(bytes, &world_geometry.slot);
		world_geometry.kind = "video memory (CDRAM)";
	}
#endif
	if (!result)
	{
		platform_log("memory: no room for a world's %lu KB of geometry (video memory nor user RAM)", bytes / 1024);
		return NULL;
	}
	world_geometry.base = result;
	world_geometry.bytes = bytes;
	platform_log("memory: a world's geometry, %lu KB, in %s at %p", bytes / 1024, world_geometry.kind, result);
	return world_geometry.base;
}

void halo_world_geometry_release(void *address)
{
	if (!address || address != world_geometry.base)
		return;
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
	if (world_geometry.slot >= 0)
		vgxm_geometry_block_free(world_geometry.slot);
	else
#endif
#ifdef HALO_VITA
		vgxm_mapped_block_free(world_geometry.base, world_geometry.uid);
#else
		munmap(world_geometry.base, world_geometry.bytes);
#endif
	world_geometry.base = NULL;
	world_geometry.bytes = 0;
	world_geometry.slot = world_geometry.uid = -1;
}

/* whether [address, address + size) lies in it */
int halo_world_geometry_holds(const void *address, unsigned long size)
{
	return world_geometry.base && (const unsigned char *)address >= world_geometry.base &&
		(const unsigned char *)address + size <= world_geometry.base + world_geometry.bytes;
}

/* Memory blocks of their own (user memory: neither the C heap, a fixed
48 MB on the Vita that the system's libraries share, nor the window, whose
room below the game's blocks the map's Direct3D buffers need) for a Custom
Edition map's structure BSP vertices, its relocation bitmap and the working
memory of its conversion; zeroed. A few at a time.
A block the system refuses comes from the C heap while that keeps
CUSTOM_EDITION_HEAP_RESERVE free: on the Vita user RAM can run out in a
long campaign mission (Ben's 343 Guilty Spark from MCC's files, 1.2.0
insider.4: the texture pool's, the shader compiler's, the checkpoint
copy's and the menus' pictures' blocks left none by 400 s, while the C heap
had 25 MB free), and a structure BSP switch refused for its 1 MB window
loaded the old BSP again, 2.5 s, every tick its trigger volume asked - the
game froze on "Loading" with its sounds playing. Neither: on the Vita the
checkpoint copy (16 MB, the largest of them) is given back and the system
asked again. (HALO_CE_MEMORY_HEAP=2, to test that: the checkpoint copy
given back at the first block after it is made. HALO_CE_MEMORY_HEAP=1:
every block from the C heap, to test the fallback.) */
#define CUSTOM_EDITION_MEMORY_BLOCKS 8
#define CUSTOM_EDITION_HEAP_RESERVE (8ul * 1024 * 1024)

static struct
{
	void *address;
	unsigned long bytes;
	int uid;
} custom_edition_memory_blocks[CUSTOM_EDITION_MEMORY_BLOCKS];

void *halo_custom_edition_memory_alloc(unsigned long bytes)
{
	void *result = NULL;
	int index;
	int uid = -1;
	unsigned long heap_free_before = (unsigned long)-1;
	boolean copy_released = FALSE;

	(void)copy_released;

	bytes = (bytes + PAGE_SIZE_BYTES - 1) & ~(PAGE_SIZE_BYTES - 1);
	if (!bytes)
		bytes = PAGE_SIZE_BYTES;
	pthread_mutex_lock(&arena_lock);
	for (index = 0; index < CUSTOM_EDITION_MEMORY_BLOCKS && custom_edition_memory_blocks[index].address; index++)
		;
	if (index < CUSTOM_EDITION_MEMORY_BLOCKS)
	{
		static int heap_only = -1;

		if (heap_only < 0)
			heap_only = getenv("HALO_CE_MEMORY_HEAP") ? atoi(getenv("HALO_CE_MEMORY_HEAP")) : 0;
		if (heap_only)
			;
		else
		{
#ifdef HALO_VITA
		result = vita_host_block_alloc("halo_custom_edition_data", bytes, &uid);
		if (result)
			memset(result, 0, bytes);
#else
		result = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (result == MAP_FAILED)
			result = NULL;
#endif
		}
		if (!result)
		{
			unsigned long heap_used, heap_capacity;
			static unsigned long heap_blocks;

			platform_heap_usage(&heap_used, &heap_capacity);
			if (heap_only == 2)
				;
			else if (!heap_capacity || (heap_used < heap_capacity && heap_capacity - heap_used >= bytes + CUSTOM_EDITION_HEAP_RESERVE))
			{
				result = calloc(1, bytes);
				uid = -2;
			}
			if (result && heap_blocks++ < 8)
				heap_free_before = heap_capacity ? (heap_capacity - heap_used) / 1024 : 0;
#ifdef HALO_VITA
			/* (and with no room there either, the checkpoint copy's 16 MB
			given back: game_state_xbox.c) */
			if (!result)
			{
				boolean game_state_checkpoint_copy_release(void);

				pthread_mutex_unlock(&arena_lock);
				copy_released = game_state_checkpoint_copy_release();
				pthread_mutex_lock(&arena_lock);
				if ((copy_released || heap_only == 2) && !custom_edition_memory_blocks[index].address)
				{
					uid = -1;
					result = vita_host_block_alloc("halo_custom_edition_data", bytes, &uid);
					if (result)
						memset(result, 0, bytes);
				}
			}
#endif
		}
		if (result)
		{
			custom_edition_memory_blocks[index].address = result;
			custom_edition_memory_blocks[index].bytes = bytes;
			custom_edition_memory_blocks[index].uid = uid;
		}
	}
	pthread_mutex_unlock(&arena_lock);
	if (heap_free_before != (unsigned long)-1)
		platform_log("custom edition: a %lu KB memory block from the C heap (%lu KB of it free before): the system had no "
			"room for it", bytes / 1024, heap_free_before);
	if (!result)
		platform_log("custom edition: no room for a %lu KB memory block", bytes / 1024);
	return result;
}

void halo_custom_edition_memory_free(void *address)
{
	int index;

	if (!address)
		return;
	pthread_mutex_lock(&arena_lock);
	for (index = 0; index < CUSTOM_EDITION_MEMORY_BLOCKS; index++)
	{
		if (custom_edition_memory_blocks[index].address == address)
		{
			if (custom_edition_memory_blocks[index].uid == -2)
				free(address);
			else
			{
#ifdef HALO_VITA
			vita_host_block_free(custom_edition_memory_blocks[index].uid);
#else
			munmap(address, custom_edition_memory_blocks[index].bytes);
#endif
			}
			custom_edition_memory_blocks[index].address = NULL;
			break;
		}
	}
	pthread_mutex_unlock(&arena_lock);
}

void platform_contiguous_usage(unsigned long *used, unsigned long *free_bytes)
{
#ifdef HALO_VITA
	unsigned long top = layout_top_page;
#else
	unsigned long top = CONTIGUOUS_PAGE_COUNT;
#endif
	unsigned long page, used_pages = 0, free_pages = 0;

	pthread_mutex_lock(&arena_lock);
	for (page = window_floor_page(); page < top; page++)
	{
		if (page_protection[page])
			used_pages++;
		else
			free_pages++;
	}
	pthread_mutex_unlock(&arena_lock);
	*used = used_pages * PAGE_SIZE_BYTES;
	*free_bytes = free_pages * PAGE_SIZE_BYTES;
}

void (*platform_memory_renderer_report)(char *text, unsigned long size);
void (*platform_renderer_map_unloaded)(void);

void platform_contiguous_census(const char *when);
unsigned long platform_contiguous_largest_free(void);

void platform_memory_log(const char *when, const char *map_name)
{
	unsigned long heap_used, heap_capacity, window_used, window_free;
	char renderer[192];

	platform_heap_usage(&heap_used, &heap_capacity);
	platform_contiguous_usage(&window_used, &window_free);
	renderer[0] = 0;
	if (platform_memory_renderer_report)
		platform_memory_renderer_report(renderer, sizeof(renderer));
	platform_log("memory: %s %s: C heap %lu KB in use (of %lu KB), window %lu KB in use, %lu KB free%s%s", when,
		map_name && *map_name ? map_name : "-", heap_used / 1024, heap_capacity / 1024, window_used / 1024,
		window_free / 1024, renderer[0] ? "; " : "", renderer);
	{
		void platform_heap_census_log(const char *when);

		platform_heap_census_log(when);
	}
#ifndef HALO_VITA
	platform_contiguous_census(when);
#endif
}

/* (harness, HALO_WINDOW_CENSUS=1) the window's live blocks: each one's
place, size and callers (addresses for addr2line -f -e halo), largest
first, and the largest free run; logged as "window census" lines */
void platform_contiguous_census(const char *when)
{
#if !defined(HALO_VITA) && defined(__GLIBC__)
	unsigned long page, used = 0;
	unsigned long firsts[512];
	long count = 0, i, j;

	if (!window_census_on())
		return;
	pthread_mutex_lock(&arena_lock);
	for (page = 0; page < CONTIGUOUS_PAGE_COUNT && count < 512; page++)
		if (block_page_count[page] && page_protection[page])
			firsts[count++] = page, used += block_page_count[page];
	for (i = 0; i < count; i++)
		for (j = i + 1; j < count; j++)
			if (block_page_count[firsts[j]] > block_page_count[firsts[i]])
			{
				unsigned long t = firsts[i];

				firsts[i] = firsts[j];
				firsts[j] = t;
			}
	platform_log("window census (%s): %ld blocks, %lu KB", when, count, used * 4);
	for (i = 0; i < count; i++)
	{
		void *const *c = block_callers[firsts[i]];

		platform_log("window census: %6lu KB at +%lu KB: %p %p %p %p %p %p", block_page_count[firsts[i]] * 4,
			firsts[i] * 4UL, c[0], c[1], c[2], c[3], c[4], c[5]);
	}
	pthread_mutex_unlock(&arena_lock);
	platform_log("window census: largest free run %lu KB", platform_contiguous_largest_free() / 1024);
	{
		unsigned long side_blocks, side_bytes = platform_contiguous_side_usage(&side_blocks);

		platform_log("window census: side blocks (outside the window) %lu KB in %lu blocks", side_bytes / 1024,
			side_blocks);
	}
#else
	(void)when;
#endif
}

BOOL platform_is_contiguous(const void *address)
{
	unsigned long value = (unsigned long)address;

	return value >= PLATFORM_CONTIGUOUS_BASE && value - PLATFORM_CONTIGUOUS_BASE < PLATFORM_CONTIGUOUS_SIZE;
}

static BOOL pages_free(unsigned long first, unsigned long count)
{
	unsigned long page;

	if (first + count > CONTIGUOUS_PAGE_COUNT)
		return FALSE;
	for (page = first; page < first + count; page++)
	{
		if (page_protection[page])
			return FALSE;
	}
	return TRUE;
}

/* The lowest page a block may be laid out at (top down) without a place
asked for: 0, but in the harness HALO_WINDOW_FLOOR_KB=n keeps them n KB up,
so that the room below the game's blocks is the Vita's - its blocks are laid
out from 106 MB up the 112 MB window (VITA_LAYOUT_TOP), the harness's from
the top of 128 MB: 22528 KB matches */
static unsigned long window_floor_page(void)
{
#ifdef HALO_VITA
	return 0;
#else
	static long floor = -1;

	if (floor < 0)
	{
		const char *setting = getenv("HALO_WINDOW_FLOOR_KB");

		floor = setting ? atol(setting) / 4 : 0;
		if (floor < 0 || (unsigned long)floor >= CONTIGUOUS_PAGE_COUNT)
			floor = 0;
	}
	return (unsigned long)floor;
#endif
}

/* (under arena_lock) a block laid out at first, count pages: the lowest
page ever handed out (blocks come top-down) said when it is lower - on the
Vita, and in the harness made like it (HALO_WINDOW_FLOOR_KB) */
static void window_lowest_note(unsigned long first, unsigned long count)
{
	static unsigned long lowest = CONTIGUOUS_PAGE_COUNT;

#ifndef HALO_VITA
	if (!window_floor_page())
		return;
#endif
	if (first < lowest && count >= 256)
	{
		lowest = first;
		platform_log("memory window: %lu KB block, %lu KB of %lu KB in use at most", count * 4,
			(CONTIGUOUS_PAGE_COUNT - lowest) * 4, CONTIGUOUS_PAGE_COUNT * 4);
	}
}

/* (under arena_lock) top-down first fit of count pages between floor and
top, aligned: its first page, or CONTIGUOUS_PAGE_COUNT */
static unsigned long contiguous_fit(unsigned long count, unsigned long alignment_pages, unsigned long floor,
	unsigned long top)
{
	unsigned long candidate;

	if (count > top || top - count < floor)
		return CONTIGUOUS_PAGE_COUNT;
	candidate = top - count;
	for (;;)
	{
		candidate -= candidate % alignment_pages;
		if (candidate < floor)
			break;
		if (pages_free(candidate, count))
			return candidate;
		if (candidate == 0)
			break;
		candidate--;
	}
	return CONTIGUOUS_PAGE_COUNT;
}

void *platform_contiguous_alloc(unsigned long size, unsigned long alignment,
	unsigned long physical_address, DWORD protect)
{
	unsigned long count = (size + PAGE_SIZE_BYTES - 1) / PAGE_SIZE_BYTES;
	unsigned long alignment_pages = alignment > PAGE_SIZE_BYTES ? alignment / PAGE_SIZE_BYTES : 1;
	unsigned long first = CONTIGUOUS_PAGE_COUNT;
	unsigned long page;
	void *address;

	if (!count)
		count = 1;
	protect &= ~(PAGE_WRITECOMBINE | PAGE_NOCACHE);
	if (!protect)
		protect = PAGE_READWRITE;

	pthread_mutex_lock(&arena_lock);
#ifdef HALO_VITA
	if (!arena_reserved)
		contiguous_arena_reserve();
#endif
	if (!arena_reserved)
	{
		pthread_mutex_unlock(&arena_lock);
		return NULL;
	}
	if (physical_address != PLATFORM_ANY_PHYSICAL_ADDRESS)
	{
		unsigned long wanted = (physical_address & ~PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES;

		if (pages_free(wanted, count))
			first = wanted;
	}
	else if (count <= CONTIGUOUS_PAGE_COUNT)
	{
		/* top-down first fit, like the Xbox contiguous allocator */
#ifdef HALO_VITA
		unsigned long top = layout_top_page;
#else
		unsigned long top = CONTIGUOUS_PAGE_COUNT;
#endif
		first = contiguous_fit(count, alignment_pages, window_floor_page(), top);
#ifdef HALO_VITA
		/* (no room under v1.0's top: the window's pages above it, which the
		pinned layout leaves unused - a block that fit before never comes
		here, so nothing a campaign save points at moves; Halo 2's levels and
		the menus' pictures took the window under it full on the main app,
		Nov 2 2026) */
		if (first == CONTIGUOUS_PAGE_COUNT && top < CONTIGUOUS_PAGE_COUNT)
		{
			static unsigned long above_logged;

			first = contiguous_fit(count, alignment_pages, top, CONTIGUOUS_PAGE_COUNT);
			/* (the first 16: a window full under its top made one a block,
			95,000 lines in 40 minutes of Vita3K's c10) */
			if (first != CONTIGUOUS_PAGE_COUNT && above_logged++ < 16)
				platform_log("memory window: a %lu KB block above 0x%08lx (no room under it)", count * 4,
					platform_contiguous_base + top * PAGE_SIZE_BYTES);
		}
#endif
	}
	if (first == CONTIGUOUS_PAGE_COUNT)
	{
		pthread_mutex_unlock(&arena_lock);
		return NULL;
	}

	address = (void *)(PLATFORM_CONTIGUOUS_BASE + first * PAGE_SIZE_BYTES);
	memory_watch_forget(address, count * PAGE_SIZE_BYTES);
#ifdef HALO_VITA
	memset(address, 0, count * PAGE_SIZE_BYTES);
#else
	/* map fresh zeroed pages over the reservation */
	if (mmap(address, count * PAGE_SIZE_BYTES, protection_to_host(protect),
		MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != address)
	{
		pthread_mutex_unlock(&arena_lock);
		return NULL;
	}
#endif
	for (page = first; page < first + count; page++)
		page_protection[page] = protect;
	block_page_count[first] = count;
#if !defined(HALO_VITA) && defined(__GLIBC__)
	if (window_census_on())
	{
		void *frames[WINDOW_CENSUS_FRAMES + 1];
		int got = backtrace(frames, WINDOW_CENSUS_FRAMES + 1), k;

		for (k = 0; k < WINDOW_CENSUS_FRAMES; k++)
			block_callers[first][k] = k + 1 < got ? frames[k + 1] : NULL;
	}
#endif
	window_lowest_note(first, count);
	pthread_mutex_unlock(&arena_lock);
	return address;
}

/* the bytes of the block that starts at address (0: none) */
unsigned long platform_contiguous_block_size(const void *address)
{
	unsigned long first, count;

#ifdef SIDE_BLOCKS
	if (!platform_is_contiguous(address))
		return side_block_size(address);
#else
	if (!platform_is_contiguous(address))
		return 0;
#endif
	first = ((unsigned long)address - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES;
	pthread_mutex_lock(&arena_lock);
	count = block_page_count[first];
	pthread_mutex_unlock(&arena_lock);
	return count * PAGE_SIZE_BYTES;
}

/* (scene_packs.c, under nothing) the largest run of free pages a block
could be laid out in now, in bytes: what a big allocation may take without
leaving the game's caches none */
unsigned long platform_contiguous_largest_free(void)
{
#ifdef HALO_VITA
	unsigned long top = layout_top_page;
#else
	unsigned long top = CONTIGUOUS_PAGE_COUNT;
#endif
	unsigned long page, run = 0, largest = 0;

	pthread_mutex_lock(&arena_lock);
	for (page = window_floor_page(); arena_reserved && page < top; page++)
	{
		run = page_protection[page] ? 0 : run + 1;
		if (run > largest)
			largest = run;
	}
#ifdef HALO_VITA
	/* (the pages above v1.0's top, which a block with no room under it
	takes - platform_contiguous_alloc: as much room for a pack's build as
	under it. The owner's insider: 3.8 MB free in one piece under the top
	at the menus, 23 MB above it unused, and the live background 'not
	built: there is no room for the pack's build') */
	run = 0;
	for (page = top; arena_reserved && page < CONTIGUOUS_PAGE_COUNT; page++)
	{
		run = page_protection[page] ? 0 : run + 1;
		if (run > largest)
			largest = run;
	}
#endif
	pthread_mutex_unlock(&arena_lock);
	return largest * PAGE_SIZE_BYTES;
}

/* (scene_packs.c) a block of platform_contiguous_alloc's made size bytes
long by taking the free pages just below it (blocks come top-down: the
next block's place), its bytes where they were - the caller moves them
down to the new start it is given. NULL (the block as it was) if those
pages are not free. A block grown so needs no second block beside it: a
pack's tags growing to 9 MB took 6 MB and 8 MB at once (insider.25) */
void *platform_contiguous_grow_down(void *address, unsigned long size)
{
	unsigned long first, count, wanted, extra, page;
	void *grown;

	if (!platform_is_contiguous(address))
		return NULL;
	first = ((unsigned long)address - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES;
	wanted = (size + PAGE_SIZE_BYTES - 1) / PAGE_SIZE_BYTES;
	pthread_mutex_lock(&arena_lock);
	count = block_page_count[first];
	if (!count || wanted <= count)
	{
		pthread_mutex_unlock(&arena_lock);
		return count ? address : NULL;
	}
	extra = wanted - count;
	if (first < extra || first - extra < window_floor_page() || !pages_free(first - extra, extra))
	{
		pthread_mutex_unlock(&arena_lock);
		return NULL;
	}
	grown = (void *)(PLATFORM_CONTIGUOUS_BASE + (first - extra) * PAGE_SIZE_BYTES);
	memory_watch_forget(grown, extra * PAGE_SIZE_BYTES);
#ifdef HALO_VITA
	memset(grown, 0, extra * PAGE_SIZE_BYTES);
#else
	if (mmap(grown, extra * PAGE_SIZE_BYTES, protection_to_host(page_protection[first]),
		MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != grown)
	{
		pthread_mutex_unlock(&arena_lock);
		return NULL;
	}
#endif
	for (page = first - extra; page < first; page++)
		page_protection[page] = page_protection[first];
	block_page_count[first] = 0;
	block_page_count[first - extra] = wanted;
	window_lowest_note(first - extra, wanted);
	pthread_mutex_unlock(&arena_lock);
	return grown;
}

void platform_contiguous_free(void *address)
{
	unsigned long first, count, page;

#ifdef SIDE_BLOCKS
	if (!platform_is_contiguous(address))
	{
		side_free(address);
		return;
	}
#else
	if (!platform_is_contiguous(address))
		return;
#endif
	first = ((unsigned long)address - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES;
	pthread_mutex_lock(&arena_lock);
	count = block_page_count[first];
	if (count)
	{
		memory_watch_forget(address, count * PAGE_SIZE_BYTES);
#ifndef HALO_VITA
		mmap(address, count * PAGE_SIZE_BYTES, PROT_NONE,
			MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED, -1, 0);
#endif
		for (page = first; page < first + count; page++)
			page_protection[page] = 0;
		block_page_count[first] = 0;
	}
	pthread_mutex_unlock(&arena_lock);
}

/* ---------- the side blocks

The menus' pictures (menu_tags.c's Direct3D textures: 11 MB in 304 blocks
at 1.2.0's main menu, read again in a game for its pause screens) need not
be in the window: no campaign save points into them, the GPU never reads
them where they are (vita_textures.c decodes them into its pool), and the
window's room under v1.0's top is what Halo 2's levels and the campaign's
missions run short of. Made between platform_contiguous_side_begin and end,
their memory comes from blocks of their own, 1 MB each holding the small
pictures and one for each picture over 512 KB, given back when emptied: on
the Vita user RAM, in the gxm-null harness pages mapped above its window.
A side block's address goes through PLATFORM_VIRTUAL_TO_PHYSICAL and back
as the window's do (on the Vita the arithmetic is modulo 2^32, in the
harness the mask keeps it). None to be had: the window, as before (and on
the PC tiers, whose window has room enough, always). The pictures are the
same; Halo CE's menus draw as they did. */

static pthread_t side_thread;
static int side_depth;

void platform_contiguous_side_begin(void)
{
	pthread_mutex_lock(&arena_lock);
	side_thread = pthread_self();
	side_depth++;
	pthread_mutex_unlock(&arena_lock);
}

void platform_contiguous_side_end(void)
{
	pthread_mutex_lock(&arena_lock);
	if (side_depth > 0)
		side_depth--;
	pthread_mutex_unlock(&arena_lock);
}

BOOL platform_contiguous_side_wanted(void)
{
	BOOL wanted;

	pthread_mutex_lock(&arena_lock);
	wanted = side_depth > 0 && pthread_equal(side_thread, pthread_self());
	pthread_mutex_unlock(&arena_lock);
	return wanted;
}

#ifdef SIDE_BLOCKS
void vita_texture_decodes_quiesce(void);

#define SIDE_CHUNK_PAGES 256 /* 1 MB */
#define SIDE_CHUNK_COUNT 64

/* a side block: 1 MB of pages for small pictures, or one picture's */
struct side_chunk
{
	unsigned long base; /* 0: none */
	unsigned long pages;
	unsigned long used;
	int uid;
	BOOL single;
	/* (emptied, being given back: no block's, nor the slot free yet) */
	BOOL retiring;
	/* (small) per page: its block's pages at its first, 0xFFFF inside one */
	unsigned short blocks[SIDE_CHUNK_PAGES];
	/* (vita_memory_watch.c) per page, or per 1/256 of a single one; kept
	with the slot, so a lookup racing a block given back reads no memory
	freed */
	unsigned long generations[SIDE_CHUNK_PAGES];
};

static struct side_chunk side_chunks[SIDE_CHUNK_COUNT];
static pthread_mutex_t side_lock = PTHREAD_MUTEX_INITIALIZER;

/* a side block's memory: on the Vita user RAM (vita_gxm.c), in the harness
pages mapped at slot's place in a range of its own above the window, where
PLATFORM_VIRTUAL_TO_PHYSICAL's mask and back keep the address */
#ifdef HALO_VITA
void *vgxm_user_block_alloc(const char *name, unsigned long size, int *uid);
void vgxm_user_block_free(void *base, int uid);

static void *side_memory_alloc(unsigned long slot, unsigned long bytes, int *uid)
{
	(void)slot;
	return vgxm_user_block_alloc("halo_menu_pictures", bytes, uid);
}

static void side_memory_free(void *base, unsigned long bytes, int uid)
{
	(void)bytes;
	vgxm_user_block_free(base, uid);
}
#else
#define SIDE_RANGE_BASE (PLATFORM_CONTIGUOUS_BASE + PLATFORM_CONTIGUOUS_SIZE)
#define SIDE_SLOT_BYTES 0x400000UL /* 4 MB */

static int side_range_reserved = 0;

static void side_range_reserve(void)
{
	if (!side_range_reserved)
	{
		int reserved;

		void *range = mmap((void *)SIDE_RANGE_BASE, SIDE_CHUNK_COUNT * SIDE_SLOT_BYTES, PROT_NONE,
			MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);

		reserved = range == (void *)SIDE_RANGE_BASE ? 1 : -1;
		if (range != MAP_FAILED && reserved < 0)
			munmap(range, SIDE_CHUNK_COUNT * SIDE_SLOT_BYTES);
		if (reserved < 0)
			platform_log("memory: no room for the side blocks at 0x%08lx: the menus' pictures in the window",
				(unsigned long)SIDE_RANGE_BASE);
		side_range_reserved = reserved;
	}
}

static void *side_memory_alloc(unsigned long slot, unsigned long bytes, int *uid)
{
	void *base = (void *)(SIDE_RANGE_BASE + slot * SIDE_SLOT_BYTES);

	if (bytes > SIDE_SLOT_BYTES)
		return NULL;
	side_range_reserve();
	if (side_range_reserved < 0 || mmap(base, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != base)
		return NULL;
	*uid = 0;
	return base;
}

static void side_memory_free(void *base, unsigned long bytes, int uid)
{
	(void)uid;
	mmap(base, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED, -1, 0);
}
#endif

/* (under side_lock) the chunk address is in, or NULL */
static struct side_chunk *side_chunk_of(unsigned long address)
{
	long index;

	for (index = 0; index < SIDE_CHUNK_COUNT; index++)
	{
		struct side_chunk *chunk = &side_chunks[index];

		if (chunk->base && !chunk->retiring && address >= chunk->base &&
			address - chunk->base < chunk->pages * PAGE_SIZE_BYTES)
			return chunk;
	}
	return NULL;
}

/* (under side_lock) the first of count free pages in a small chunk, or -1 */
static long side_chunk_fit(struct side_chunk *chunk, unsigned long count)
{
	unsigned long page = 0, run = 0;

	if (chunk->single || chunk->retiring)
		return -1;
	for (page = 0; page < chunk->pages; page++)
	{
		run = chunk->blocks[page] ? 0 : run + 1;
		if (run == count)
			return (long)(page + 1 - count);
	}
	return -1;
}

static struct side_chunk *side_chunk_new(unsigned long pages, BOOL single)
{
	struct side_chunk *chunk = NULL;
	long index;
	int uid = -1;
	void *base;

	for (index = 0; index < SIDE_CHUNK_COUNT && !chunk; index++)
		if (!side_chunks[index].base)
			chunk = &side_chunks[index];
	if (!chunk)
		return NULL;
	base = side_memory_alloc((unsigned long)(chunk - side_chunks), pages * PAGE_SIZE_BYTES, &uid);
	if (!base)
		return NULL;
	memset(chunk->blocks, 0, sizeof(chunk->blocks));
	chunk->pages = pages;
	chunk->used = 0;
	chunk->uid = uid;
	chunk->single = single;
	chunk->retiring = FALSE;
	chunk->base = (unsigned long)base;
	return chunk;
}

void *platform_contiguous_side_alloc(unsigned long size, unsigned long alignment)
{
	unsigned long count = (size + PAGE_SIZE_BYTES - 1) / PAGE_SIZE_BYTES;
	struct side_chunk *chunk = NULL;
	long first = -1, index;
	void *address;

	if (!count)
		count = 1;
	/* (the blocks are page-aligned, no more) */
	if (alignment > PAGE_SIZE_BYTES)
		return NULL;
	pthread_mutex_lock(&side_lock);
	if (count > SIDE_CHUNK_PAGES / 2)
	{
		chunk = side_chunk_new(count, TRUE);
		first = chunk ? 0 : -1;
	}
	else
	{
		for (index = 0; index < SIDE_CHUNK_COUNT && first < 0; index++)
			if (side_chunks[index].base && (first = side_chunk_fit(&side_chunks[index], count)) >= 0)
				chunk = &side_chunks[index];
		if (first < 0 && (chunk = side_chunk_new(SIDE_CHUNK_PAGES, FALSE)) != NULL)
			first = 0;
	}
	if (first < 0)
	{
		pthread_mutex_unlock(&side_lock);
		return NULL;
	}
	if (!chunk->single)
	{
		unsigned long page;

		for (page = (unsigned long)first; page < (unsigned long)first + count; page++)
			chunk->blocks[page] = 0xFFFF;
		chunk->blocks[first] = (unsigned short)count;
	}
	chunk->used += count;
	address = (void *)(chunk->base + (unsigned long)first * PAGE_SIZE_BYTES);
	pthread_mutex_unlock(&side_lock);
	memset(address, 0, count * PAGE_SIZE_BYTES);
	memory_watch_forget(address, count * PAGE_SIZE_BYTES);
	return address;
}

/* the side block's bytes at address, freed: TRUE if it was one */
static BOOL side_free(void *address)
{
	struct side_chunk *chunk;
	unsigned long first, count, bytes = 0;
	int uid = -1;
	void *base = NULL;

	pthread_mutex_lock(&side_lock);
	chunk = side_chunk_of((unsigned long)address);
	if (!chunk)
	{
		pthread_mutex_unlock(&side_lock);
		return FALSE;
	}
	first = ((unsigned long)address - chunk->base) / PAGE_SIZE_BYTES;
	count = chunk->single ? (first ? 0 : chunk->pages) : chunk->blocks[first] != 0xFFFF ? chunk->blocks[first] : 0;
	pthread_mutex_unlock(&side_lock);
	if (!count)
		return TRUE;
	memory_watch_forget(address, count * PAGE_SIZE_BYTES);
	pthread_mutex_lock(&side_lock);
	if (!chunk->single)
	{
		unsigned long page;

		for (page = first; page < first + count; page++)
			chunk->blocks[page] = 0;
	}
	chunk->used -= count;
	if (!chunk->used)
	{
		/* (emptied: given back - its pages no longer readable, so no
		texture decodes from them again) */
		base = (void *)chunk->base;
		bytes = chunk->pages * PAGE_SIZE_BYTES;
		uid = chunk->uid;
		chunk->retiring = TRUE;
	}
	pthread_mutex_unlock(&side_lock);
	if (base)
	{
		/* (a decode in the background may still be reading it) */
		vita_texture_decodes_quiesce();
		side_memory_free(base, bytes, uid);
		pthread_mutex_lock(&side_lock);
		chunk->base = 0;
		chunk->retiring = FALSE;
		pthread_mutex_unlock(&side_lock);
	}
	return TRUE;
}

static unsigned long side_block_size(const void *address)
{
	struct side_chunk *chunk;
	unsigned long first, count = 0;

	pthread_mutex_lock(&side_lock);
	chunk = side_chunk_of((unsigned long)address);
	if (chunk)
	{
		first = ((unsigned long)address - chunk->base) / PAGE_SIZE_BYTES;
		count = chunk->single ? (first ? 0 : chunk->pages) : chunk->blocks[first] != 0xFFFF ? chunk->blocks[first] : 0;
	}
	pthread_mutex_unlock(&side_lock);
	return count * PAGE_SIZE_BYTES;
}

BOOL platform_contiguous_readable(const void *address, unsigned long size)
{
	struct side_chunk *chunk;
	unsigned long value = (unsigned long)address;
	BOOL readable;

	if (!size)
		size = 1;
	if (platform_is_contiguous(address))
		return platform_is_contiguous((const char *)address + size - 1);
	pthread_mutex_lock(&side_lock);
	chunk = side_chunk_of(value);
	readable = chunk && value - chunk->base + size <= chunk->pages * PAGE_SIZE_BYTES;
	pthread_mutex_unlock(&side_lock);
	return readable;
}

/* (under side_lock) the generation slots of a chunk's pages */
static unsigned long side_slot(struct side_chunk *chunk, unsigned long address)
{
	unsigned long page = (address - chunk->base) / PAGE_SIZE_BYTES;

	if (page >= chunk->pages)
		page = chunk->pages - 1;
	return page * SIDE_CHUNK_PAGES / chunk->pages;
}

void platform_contiguous_side_mark(unsigned long address, unsigned long size, unsigned long serial)
{
	struct side_chunk *chunk;

	pthread_mutex_lock(&side_lock);
	chunk = side_chunk_of(address);
	if (chunk && size)
	{
		unsigned long slot, last = side_slot(chunk, address + size - 1);

		for (slot = side_slot(chunk, address); slot <= last; slot++)
			chunk->generations[slot] = serial;
	}
	pthread_mutex_unlock(&side_lock);
}

unsigned long platform_contiguous_side_generation(unsigned long address, unsigned long size)
{
	struct side_chunk *chunk;
	unsigned long newest = 0;

	pthread_mutex_lock(&side_lock);
	chunk = side_chunk_of(address);
	if (chunk && size)
	{
		unsigned long slot, last = side_slot(chunk, address + size - 1);

		for (slot = side_slot(chunk, address); slot <= last; slot++)
			if (chunk->generations[slot] > newest)
				newest = chunk->generations[slot];
	}
	pthread_mutex_unlock(&side_lock);
	return newest;
}

unsigned long platform_contiguous_side_usage(unsigned long *blocks)
{
	unsigned long bytes = 0, count = 0, page;
	long index;

	pthread_mutex_lock(&side_lock);
	for (index = 0; index < SIDE_CHUNK_COUNT; index++)
	{
		struct side_chunk *chunk = &side_chunks[index];

		if (!chunk->base)
			continue;
		bytes += chunk->used * PAGE_SIZE_BYTES;
		if (chunk->single)
			count++;
		else
			for (page = 0; page < chunk->pages; page++)
				count += chunk->blocks[page] && chunk->blocks[page] != 0xFFFF;
	}
	pthread_mutex_unlock(&side_lock);
	if (blocks)
		*blocks = count;
	return bytes;
}
#else
void *platform_contiguous_side_alloc(unsigned long size, unsigned long alignment)
{
	(void)size;
	(void)alignment;
	return NULL;
}

BOOL platform_contiguous_readable(const void *address, unsigned long size)
{
	return platform_is_contiguous(address) && platform_is_contiguous((const char *)address + (size ? size - 1 : 0));
}

void platform_contiguous_side_mark(unsigned long address, unsigned long size, unsigned long serial)
{
	(void)address;
	(void)size;
	(void)serial;
}

unsigned long platform_contiguous_side_generation(unsigned long address, unsigned long size)
{
	(void)address;
	(void)size;
	return 0;
}

unsigned long platform_contiguous_side_usage(unsigned long *blocks)
{
	if (blocks)
		*blocks = 0;
	return 0;
}
#endif

/* ---------- XAPI */

LPVOID WINAPI XPhysicalAlloc(SIZE_T size, ULONG_PTR physical_address, ULONG_PTR alignment, DWORD protect)
{
	/* A highest-acceptable address inside the window places the block
	there, which is how the game gets its fixed game state and tag cache
	addresses; anything else may go anywhere. */
	void *result = platform_contiguous_alloc(size, alignment,
		physical_address < PLATFORM_CONTIGUOUS_SIZE ? physical_address : PLATFORM_ANY_PHYSICAL_ADDRESS,
		protect);

	if (!result)
	{
		platform_log("XPhysicalAlloc: cannot allocate %lu bytes (physical address 0x%08lx)",
			(unsigned long)size, (unsigned long)physical_address);
		SetLastError(ERROR_NOT_ENOUGH_MEMORY);
	}
	return result;
}

VOID WINAPI XPhysicalFree(LPVOID address)
{
	platform_contiguous_free(address);
}

BOOL WINAPI VirtualProtect(LPVOID address, SIZE_T size, DWORD new_protect, PDWORD old_protect)
{
	unsigned long start = (unsigned long)address & ~(PAGE_SIZE_BYTES - 1);
	unsigned long end = ((unsigned long)address + size + PAGE_SIZE_BYTES - 1) & ~(PAGE_SIZE_BYTES - 1);

	if (old_protect)
		*old_protect = platform_is_contiguous(address) ?
			page_protection[(start - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES] : PAGE_READWRITE;
	memory_watch_forget((void *)start, end - start);
#ifndef HALO_VITA
	if (mprotect((void *)start, end - start, protection_to_host(new_protect)) != 0)
	{
		platform_set_last_error_from_errno(errno);
		return FALSE;
	}
#endif
	if (platform_is_contiguous((void *)start))
	{
		unsigned long page;

		pthread_mutex_lock(&arena_lock);
		for (page = (start - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES;
			page < (end - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES && page < CONTIGUOUS_PAGE_COUNT;
			page++)
		{
			if (page_protection[page])
				page_protection[page] = new_protect & ~(PAGE_WRITECOMBINE | PAGE_NOCACHE);
		}
		pthread_mutex_unlock(&arena_lock);
	}
	return TRUE;
}

VOID WINAPI XPhysicalProtect(LPVOID address, SIZE_T size, DWORD new_protect)
{
	VirtualProtect(address, size, new_protect, NULL);
}

DWORD WINAPI XQueryMemoryProtect(LPVOID address)
{
	DWORD protect = PAGE_READWRITE;

	if (platform_is_contiguous(address))
	{
		pthread_mutex_lock(&arena_lock);
		protect = page_protection[((unsigned long)address - PLATFORM_CONTIGUOUS_BASE) / PAGE_SIZE_BYTES];
		pthread_mutex_unlock(&arena_lock);
		if (!protect)
			protect = PAGE_NOACCESS;
	}
	return protect;
}
