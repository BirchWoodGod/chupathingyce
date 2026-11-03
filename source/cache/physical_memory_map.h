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
#define TAG_CACHE_FIXED_SIZE HALO_PORT_TAG_CACHE_SIZE
#ifdef HALO_RELOCATABLE_TAG_CACHE
/* port (the builds whose tags are relocated where they load: the Vita, the
Pi and their harnesses): a Halo 2 level whose tags and biggest structure
BSP need more than the fixed tag cache (the Vita tier's 22 MB: its campaign
levels, its biggest multiplayer ones) is loaded into a large tag cache made
for it (physical_memory_tag_cache_fit): the window's texture cache home and
the fixed tag cache right above it, 44 MB at the same address every run
(a campaign save's pointers into the tags hold), the texture cache moved to
another block of the window meanwhile; with no room for that, a memory
block of its own (its saves do not resume). Given back when a map that fits
the fixed one loads. TAG_CACHE_SIZE is the current one's */
long physical_memory_tag_cache_size(void);
#define TAG_CACHE_SIZE (physical_memory_tag_cache_size())
/* the most a level may need of a large tag cache (the window's layout has
44 MB; a memory block of its own as much as needed) */
/* (fix/h2-campaign-fit) 44 MB: the whole of the span the large tag cache
is made in (the texture cache's 22 MB home and the fixed 22 MB tag cache),
not 40: Cairo Station (42.7 MB of tags and BSP with the 256 px textures),
Sacred Icon (42.1), Outskirts (42.5) and The Great Journey (40.2) fit it */
#define TAG_CACHE_LARGE_MAXIMUM_SIZE 0x2C00000
#else
#define TAG_CACHE_SIZE HALO_PORT_TAG_CACHE_SIZE
#define TAG_CACHE_LARGE_MAXIMUM_SIZE HALO_PORT_TAG_CACHE_SIZE
#endif
#else
#define TAG_CACHE_SIZE 0x1600000
#endif

/* port: the texture cache's pages of 16 KB - the Xbox's 1408 (22 MB) on the
Vita, Android and the servers; the desktop's PC quality tier 6144 (96 MB),
room for Halo 2 levels' full-size textures (h2_texture_sidecar.h). Nothing
of the cache is in a save or on the network */
/* port: the sound cache's bytes, pages of 4 KB. Halo 2 holds its sounds as
small chunks (3 MB of 16 KB pages, unknown_218850.cpp), this engine a
permutation as one block, and a Halo 2 level's looping ambience runs 80 to
95 pages each. The owner's Zanzibar dump (stabbed.txt, Oct 31): 15 blocks
locked, 482 of 1024 pages, the largest unlocked run 76, an 88-page ocean loop
refused ("SOUND CACHE BLOWN"). The desktop has the memory: 8 MB; the Xbox's 4
on the Vita, Android and the servers */
#if defined(HALO_LINUX) && !defined(HALO_VITA) && !defined(HALO_ANDROID) && !defined(HALO_DEDICATED_SERVER) && \
	!defined(HALO_GXM_NULL)
#define SOUND_CACHE_BYTES 0x800000
#else
#define SOUND_CACHE_BYTES 0x400000
#endif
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

#ifdef HALO_LINUX
/* port: the tag cache's size (TAG_CACHE_FIXED_SIZE but while a large one
is in use) */
long physical_memory_tag_cache_size(void);
/* port: a tag cache with room for bytes made the current one before a map's
tags are read: the fixed one when they fit it (a large one given back), else
(relocatable builds) a large one of at least bytes, kept for the next map
that needs no more. FALSE: no room for one (the fixed one is current) */
int physical_memory_tag_cache_fit(unsigned long bytes);
/* port: the relocation's bits for the current tag cache (one a word,
tag_relocate.c): a large one's own, NULL for the fixed one's */
unsigned char *physical_memory_tag_cache_relocation_bits(void);
/* port: whether a large tag cache is current */
int physical_memory_tag_cache_large(void);
/* port: whether the tag cache is where it will be the next time the map
loads (the fixed one, or a large one in the window's layout - not a memory
block of its own): a campaign save's pointers into it hold */
int physical_memory_tag_cache_pinned(void);
#endif

/* ---------- globals */

/* ---------- public code */

#endif // __PHYSICAL_MEMORY_MAP_H
