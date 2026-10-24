/*
PHYSICAL_MEMORY_MAP.H

header included in hcex build.
*/

#ifndef __PHYSICAL_MEMORY_MAP_H
#define __PHYSICAL_MEMORY_MAP_H
#pragma once

/* ---------- constants */

/* port: the tag cache's size, which the loader checks a map's tag data and
structure bsps against (cache_files.c): the Xbox's 22 MB, but on the
desktop's PC tier 64 MB, room for a Halo 2 campaign level's tags and
structure BSP (port/linux/include/halo_port_capacity.h). An Xbox map's tags
are linked to the cache's start either way, so it loads as before */
#ifdef HALO_LINUX
#define TAG_CACHE_SIZE HALO_PORT_TAG_CACHE_SIZE
#else
#define TAG_CACHE_SIZE 0x1600000
#endif

/* port: the texture cache's pages of 16 KB - the Xbox's 1408 (22 MB) on the
Vita, Android and the servers; the desktop's PC quality tier 6144 (96 MB),
room for Halo 2 levels' full-size textures (h2_texture_sidecar.h). Nothing
of the cache is in a save or on the network */
#if defined(HALO_LINUX) && !defined(HALO_VITA) && !defined(HALO_ANDROID) && !defined(HALO_DEDICATED_SERVER) && \
	!defined(HALO_GXM_NULL)
#define TEXTURE_CACHE_PAGES 0x1800
#define HALO_PC_TEXTURE_TIER 1
#else
#define TEXTURE_CACHE_PAGES 0x580
#endif
#define TEXTURE_CACHE_BYTES ((unsigned long)TEXTURE_CACHE_PAGES << 14)

/* ---------- macros */

/* ---------- structures */

/* ---------- prototypes/PHYSICAL_MEMORY_MAP.C */

void physical_memory_allocate(void);
void physical_memory_verify(void);
void physical_memory_free(void);

void *physical_memory_get_game_state_base_address(void);
void *physical_memory_get_tag_cache_base_address(void);
void *physical_memory_get_texture_cache_base_address(void);
void *physical_memory_get_sound_cache_base_address(void);

/* ---------- globals */

/* ---------- public code */

#endif // __PHYSICAL_MEMORY_MAP_H
