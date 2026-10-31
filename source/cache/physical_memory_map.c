/*
PHYSICAL_MEMORY_MAP.C

symbols in this file:
001AD660 00f0:
	_physical_memory_allocate (0000)
001AD750 00a0:
	_physical_memory_verify (0000)
001AD7F0 0040:
	_physical_memory_free (0000)
001AD830 0010:
	_physical_memory_get_game_state_base_address (0000)
001AD840 0010:
	_physical_memory_get_tag_cache_base_address (0000)
001AD850 0010:
	_physical_memory_get_texture_cache_base_address (0000)
001AD860 0010:
	_physical_memory_get_sound_cache_base_address (0000)
002A76A0 0035:
	??_C@_0DF@JIMKNOMI@physical_memory_map_globals?4soun@ (0000)
002A76D8 0037:
	??_C@_0DH@HFDEEEDC@physical_memory_map_globals?4text@ (0000)
002A7710 005a:
	??_C@_0FK@BLCIEIND@?$CIunsigned?5long?$CJphysical_memory_m@ (0000)
002A7770 005c:
	??_C@_0FM@EHFFGLDK@?$CIunsigned?5long?$CJphysical_memory_m@ (0000)
002A77CC 002b:
	??_C@_0CL@BKHLOEEB@c?3?2halo?2SOURCE?2cache?2physical_me@ (0000)
002A77F8 001e:
	??_C@_0BO@DKDCAKMK@page_status?5?$DN?$DN?5PAGE_READWRITE?$AA@ (0000)
004D1074 0010:
	_physical_memory_map_globals (0000)
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries_windows.h"
#include "cache/physical_memory_map.h"

/* ---------- constants */

#ifdef HALO_LINUX
/* the native builds' larger game state, placed above the tag cache
(halo_port_capacity.h); the verified part is the CPU part, as on the Xbox */
#define GAME_STATE_BASE_ADDRESS HALO_PORT_GAME_STATE_BASE_ADDRESS
#define GAME_STATE_SIZE HALO_PORT_GAME_STATE_SIZE
#define GAME_STATE_VERIFY_SIZE HALO_PORT_GAME_STATE_CPU_SIZE
#else
#define GAME_STATE_BASE_ADDRESS 0x80061000
#define GAME_STATE_SIZE 0x345000
#define GAME_STATE_VERIFY_SIZE 0x305000
#endif
#define TAG_CACHE_BASE_ADDRESS 0x803A6000
#define TEXTURE_CACHE_SIZE TEXTURE_CACHE_BYTES
#define SOUND_CACHE_SIZE SOUND_CACHE_BYTES

/* ---------- macros */

/* ---------- structures */

struct physical_memory_map_globals
{
	void *game_state_base_address;
	void *tag_cache_base_address;
	void *texture_cache_base_address;
	void *sound_cache_base_address;
};

/* ---------- prototypes */

/* ---------- globals */

static struct physical_memory_map_globals physical_memory_map_globals;

#ifdef HALO_RELOCATABLE_TAG_CACHE
/* port: a Halo 2 level's large tag cache (physical_memory_tag_cache_fit) */
static struct
{
	void *base;
	unsigned long size;
	/* (the window's layout: the texture cache's home and the fixed tag cache
	above it the large one, the texture cache moved below; NULL: a memory
	block of its own) its relocation bits, and the texture cache moved */
	void *texture_moved;
	unsigned char *bits;
} large_tag_cache;

/* (port/linux/src/xbox_memory.c) zeroed memory outside the window, which
the GPU may read (its structure BSP's vertices are drawn where they are) */
void *halo_large_tag_cache_acquire(unsigned long bytes);
void halo_large_tag_cache_release(void *address);
/* (cache/xbox_texture_cache.c) whether the texture cache may be moved now
(none of its memory stolen) */
int texture_cache_rebase_allowed(void);
char *getenv(const char *name);
#endif

/* ---------- public code */

void physical_memory_allocate(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	/* port: cache file pointers are relocated as they are read
	(port/linux/src/tag_relocate.c), so neither block needs its Xbox address */
	physical_memory_map_globals.game_state_base_address = XPhysicalAlloc(GAME_STATE_SIZE, -1, 0, PAGE_READWRITE);
	match_assert(__FILE__, __LINE__, physical_memory_map_globals.game_state_base_address);
	physical_memory_map_globals.tag_cache_base_address = XPhysicalAlloc(TAG_CACHE_FIXED_SIZE, -1, 0, PAGE_READWRITE);
	match_assert(__FILE__, __LINE__, physical_memory_map_globals.tag_cache_base_address);
#else
	physical_memory_map_globals.game_state_base_address = XPhysicalAlloc(GAME_STATE_SIZE, GAME_STATE_BASE_ADDRESS & 0x7FFFFFFF, 0, PAGE_READWRITE);
#line 46 "c:\\halo\\SOURCE\\cache\\physical_memory_map.c"
	match_assert(__FILE__, __LINE__, (unsigned long)physical_memory_map_globals.game_state_base_address==GAME_STATE_BASE_ADDRESS);

	physical_memory_map_globals.tag_cache_base_address = XPhysicalAlloc(TAG_CACHE_SIZE, TAG_CACHE_BASE_ADDRESS & 0x7FFFFFFF, 0, PAGE_READWRITE);
#line 50 "c:\\halo\\SOURCE\\cache\\physical_memory_map.c"
	match_assert(__FILE__, __LINE__, (unsigned long)physical_memory_map_globals.tag_cache_base_address==TAG_CACHE_BASE_ADDRESS);

#endif

	physical_memory_map_globals.texture_cache_base_address = XPhysicalAlloc(TEXTURE_CACHE_SIZE, -1, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
#line 55 "c:\\halo\\SOURCE\\cache\\physical_memory_map.c"
	match_assert(__FILE__, __LINE__, physical_memory_map_globals.texture_cache_base_address);

	physical_memory_map_globals.sound_cache_base_address = XPhysicalAlloc(SOUND_CACHE_SIZE, -1, 0, PAGE_READWRITE);
#line 58 "c:\\halo\\SOURCE\\cache\\physical_memory_map.c"
	match_assert(__FILE__, __LINE__, physical_memory_map_globals.sound_cache_base_address);
#ifdef HALO_LINUX
	{
		/* (port) a campaign save resumes only with the game state where it
		was when the save was made (port/linux/src/xbox_memory.c) */
		void platform_log(const char *format, ...);

		platform_log("game state at %p, tag cache at %p, texture cache at %p, sound cache at %p",
			physical_memory_map_globals.game_state_base_address, physical_memory_map_globals.tag_cache_base_address,
			physical_memory_map_globals.texture_cache_base_address, physical_memory_map_globals.sound_cache_base_address);
	}
#endif

	return;
}

void physical_memory_verify(
	void)
{
	byte *address;
	unsigned long page_status;

	for (address = physical_memory_map_globals.tag_cache_base_address;
#ifdef HALO_LINUX
		address < (byte *)physical_memory_map_globals.tag_cache_base_address + TAG_CACHE_FIXED_SIZE;
#else
		address < (byte *)physical_memory_map_globals.tag_cache_base_address + TAG_CACHE_SIZE;
#endif
		address += 0x1000)
	{
		page_status = XQueryMemoryProtect(address);
#line 77 "c:\\halo\\SOURCE\\cache\\physical_memory_map.c"
		match_assert(__FILE__, __LINE__, page_status == PAGE_READWRITE);
	}

	for (address = physical_memory_map_globals.game_state_base_address;
		address < (byte *)physical_memory_map_globals.game_state_base_address + GAME_STATE_VERIFY_SIZE;
		address += 0x1000)
	{
		page_status = XQueryMemoryProtect(address);
#line 86 "c:\\halo\\SOURCE\\cache\\physical_memory_map.c"
		match_assert(__FILE__, __LINE__, page_status == PAGE_READWRITE);
	}

	return;
}

void physical_memory_free(
	void)
{
	if (physical_memory_map_globals.game_state_base_address)
		XPhysicalFree(physical_memory_map_globals.game_state_base_address);
	if (physical_memory_map_globals.tag_cache_base_address)
		XPhysicalFree(physical_memory_map_globals.tag_cache_base_address);
	if (physical_memory_map_globals.texture_cache_base_address)
		XPhysicalFree(physical_memory_map_globals.texture_cache_base_address);
	if (physical_memory_map_globals.sound_cache_base_address)
		XPhysicalFree(physical_memory_map_globals.sound_cache_base_address);

	return;
}

void *physical_memory_get_game_state_base_address(
	void)
{
	return physical_memory_map_globals.game_state_base_address;
}

void *physical_memory_get_tag_cache_base_address(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	if (large_tag_cache.base)
		return large_tag_cache.base;
#endif
	return physical_memory_map_globals.tag_cache_base_address;
}

#ifdef HALO_LINUX
long physical_memory_tag_cache_size(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	if (large_tag_cache.base)
		return (long)large_tag_cache.size;
#endif
	return TAG_CACHE_FIXED_SIZE;
}

int physical_memory_tag_cache_large(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	return large_tag_cache.base != NULL;
#else
	return FALSE;
#endif
}

unsigned char *physical_memory_tag_cache_relocation_bits(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	if (large_tag_cache.base)
		return large_tag_cache.bits;
#endif
	return NULL;
}

#ifdef HALO_RELOCATABLE_TAG_CACHE
/* the large tag cache given back (the texture cache home again) */
static void large_tag_cache_release(
	void)
{
	if (!large_tag_cache.base)
		return;
	if (large_tag_cache.texture_moved)
	{
		XPhysicalFree(large_tag_cache.texture_moved);
		XPhysicalFree(large_tag_cache.bits);
	}
	else
		halo_large_tag_cache_release(large_tag_cache.base);
	csmemset(&large_tag_cache, 0, sizeof(large_tag_cache));
}

/* a large tag cache of bytes in the window, at an address every run has:
the texture cache's home and the fixed tag cache right above it (laid out
so at start-up: physical_memory_allocate), the texture cache moved to
another block of the window while it is (the cache is closed and opened
again around this - cache_files.c). A campaign save keeps pointers into
the tags: there they are where the save left them the next time */
static boolean large_tag_cache_in_window(
	unsigned long bytes)
{
	byte *texture_home = (byte *)physical_memory_map_globals.texture_cache_base_address;
	byte *tag_home = (byte *)physical_memory_map_globals.tag_cache_base_address;
	unsigned long size = TAG_CACHE_FIXED_SIZE + TEXTURE_CACHE_SIZE;
	void *moved;
	unsigned char *bits;

	if (getenv("HALO_LARGE_TAG_CACHE_BLOCK") || texture_home + TEXTURE_CACHE_SIZE != tag_home || bytes > size ||
		!texture_cache_rebase_allowed())
		return FALSE;
	moved = XPhysicalAlloc(TEXTURE_CACHE_SIZE, -1, 0, PAGE_READWRITE | PAGE_WRITECOMBINE);
	if (!moved)
		return FALSE;
	bits = XPhysicalAlloc(size / 32, -1, 0, PAGE_READWRITE);
	if (!bits)
	{
		XPhysicalFree(moved);
		return FALSE;
	}
	csmemset(bits, 0, size / 32);
	large_tag_cache.base = texture_home;
	large_tag_cache.size = size;
	large_tag_cache.texture_moved = moved;
	large_tag_cache.bits = bits;
	return TRUE;
}
#endif

int physical_memory_tag_cache_fit(
	unsigned long bytes)
{
	void platform_log(const char *format, ...);

	if (bytes <= TAG_CACHE_FIXED_SIZE)
	{
#ifdef HALO_RELOCATABLE_TAG_CACHE
		if (large_tag_cache.base)
		{
			platform_log("tag cache: the large one (%lu KB) given back: the map's %lu KB fit the fixed one",
				large_tag_cache.size / 1024, bytes / 1024);
			large_tag_cache_release();
		}
#endif
		return TRUE;
	}
#ifdef HALO_RELOCATABLE_TAG_CACHE
	if (bytes > TAG_CACHE_LARGE_MAXIMUM_SIZE)
	{
		platform_log("tag cache: a map needs %lu KB, more than a large one has (%lu KB)", bytes / 1024,
			(unsigned long)TAG_CACHE_LARGE_MAXIMUM_SIZE / 1024);
		return FALSE;
	}
	/* (whole megabytes: a level of a few KB more than the last one's makes
	no new one) */
	bytes = (bytes + 0xFFFFFUL) & ~0xFFFFFUL;
	if (large_tag_cache.base && large_tag_cache.size >= bytes)
		return TRUE;
	large_tag_cache_release();
	if (large_tag_cache_in_window(bytes))
	{
		platform_log("tag cache: a large one of %lu KB at %p in the window (the texture cache's home and the fixed tag "
			"cache; the texture cache moved to %p)", large_tag_cache.size / 1024, large_tag_cache.base,
			large_tag_cache.texture_moved);
		return TRUE;
	}
	/* (no room in the window for the texture cache moved: a memory block of
	its own, and its relocation bits after it) */
	large_tag_cache.base = halo_large_tag_cache_acquire(bytes + bytes / 32);
	if (!large_tag_cache.base)
	{
		platform_log("tag cache: no room for a large one of %lu KB: the map is not loaded", bytes / 1024);
		return FALSE;
	}
	large_tag_cache.size = bytes;
	large_tag_cache.bits = (unsigned char *)large_tag_cache.base + bytes;
	platform_log("tag cache: a large one of %lu KB at %p, a memory block of its own (no room in the window to move the "
		"texture cache: its campaign saves do not resume after a restart)", bytes / 1024, large_tag_cache.base);
	return TRUE;
#else
	return FALSE;
#endif
}
#endif

void *physical_memory_get_texture_cache_base_address(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	if (large_tag_cache.texture_moved)
		return large_tag_cache.texture_moved;
#endif
	return physical_memory_map_globals.texture_cache_base_address;
}

#ifdef HALO_LINUX
int physical_memory_tag_cache_pinned(
	void)
{
#ifdef HALO_RELOCATABLE_TAG_CACHE
	return !large_tag_cache.base || large_tag_cache.texture_moved != NULL;
#else
	return TRUE;
#endif
}
#endif

void *physical_memory_get_sound_cache_base_address(
	void)
{
	return physical_memory_map_globals.sound_cache_base_address;
}

/* ---------- private code */
