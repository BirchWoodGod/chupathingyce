/*
H3_LEVEL.H

A Halo 3 level played by this engine (h3_level.c) straight from the
player's own MCC Halo 3 map (guardian.map, riverworld.map, zanzibar.map ...
with shared.map beside it), as a Halo 2 level is (h2_level.h, "a level with
no file"): nothing is written anywhere. As the level loads, its tags are
made in memory, into the tag cache - its structure BSP's render geometry
(the clusters' and the instanced geometry's) and collision, its lighting as
this engine's lightmaps, its bitmaps, its render methods as environment and
transparent shaders, its sky and ocean - with the player, his weapons and
the game's globals from the kit Halo 2's levels use (h2kit.pack, made once
per card from the player's Halo CE map). What the engine reads of the level
as a file (the BSP, the pixels, the kit's data) is served from memory and
the kit's pack by h3_level_direct_read. PC only for now (HALO_H3_LEVELS=1);
on the Vita the calls below are stubs that say no.
*/

#ifndef __H3_LEVEL_H
#define __H3_LEVEL_H

#include "cseries.h"

/* ---------- constants */

enum
{
	H3_LEVEL_WHY_SIZE = 192,
	/* the make's version (the header's 0x704: what made the level's tags) */
	H3_LEVEL_MAKE_VERSION = 12,
};

/* ---------- structures */

struct h3_level_build_result
{
	long tag_count;
	long kit_tag_count;
	long bsp_bytes;
	boolean too_big;            /* the tags and BSP more than the room */
	long tag_bytes;
	long bitmap_bytes;
	long lightmap_bytes;
	long surfaces;
	long vertices;
	long materials;
	long clusters;
	long instances;
	long instances_left_out;
	long instances_lightmapped;
	long instances_vertex_lit;    /* (instances lit by their per-vertex light, a texel block a triangle) */
	long instances_vertex_averaged; /* (a level made again to fit: instances lit by their per-vertex light averaged, a patch) */
	long object_instances;
	long model_vertices;
	long sceneries;
	long models;
	unsigned long heap_peak;
	unsigned long long microseconds;
	char why[H3_LEVEL_WHY_SIZE];
};

/* ---------- prototypes/H3_LEVEL.C: a level with no file */

/* whether Halo 3 maps are played (HALO_H3_LEVELS=1; PC only) */
boolean h3_level_direct_enabled(void);

/* (h3up) Halo 3's own folder, as Halo 2's (h2_level.h's H2_MAPS_FOLDER): the
player's MCC Halo 3 maps with their shared.map and info\ - Halo 2's MCC maps
have a shared.map of their own, so the two games' maps cannot share the maps
folder. The maps folder is looked at when a map is not here (a desktop set up
before). Looked at only with HALO_H3_LEVELS on */
#define H3_MAPS_FOLDER "d:\\halo3\\maps\\"
/* the folder Halo 3's map `name` is in: H3_MAPS_FOLDER if it is there, else
the maps folder */
char const *h3_maps_directory_of(char const *name);

/* (cache_files.c, a direct Halo 3 level made) the tag cache room it came to,
kept in memory (no file): the next prepare of that level writes it at the
header's 0x730 so the level is made at once in the tag cache it needs, not
first in the fixed one and again in the large (Guardian: 25.7 MB of tags) */
void h3_level_direct_room_remember(char const *name, unsigned long room);
/* (map_loaders.c's resolve) the level maps_directory/name.map named, to be
made as it loads: its header made for the loader's slot, path (path_size)
the MCC map's own; FALSE and why if it cannot be */
boolean h3_level_direct_prepare(char const *maps_directory, char const *name, char *path, long path_size, char *why,
	long why_size);
/* (cache_files_windows.c) the header (0x800 bytes) of the direct level
prepared for name, if one was */
boolean h3_level_direct_header(char const *name, void *header);
/* (cache_files.c, where the tag data would be read) the level's tags made
into the tag cache at tags (room bytes, linked where they lie), its header
made whole into header; FALSE and why if not */
boolean h3_level_direct_make(char const *name, unsigned char *tags, unsigned long room, void *header, char *why,
	long why_size);
/* (the cache file thread) size bytes at offset of the level's virtual file
into buffer (zeros where it holds nothing) */
boolean h3_level_direct_read(unsigned long offset, unsigned long size, void *buffer);
/* the direct level let go if it is the one named (NULL or "": whichever) */
void h3_level_direct_unload_named(char const *name);
/* whether the level loaded now is a direct Halo 3 one */
boolean h3_level_direct_loaded(void);
/* (scene_packs.c's clear of the tag cache's free room before the BSP is
read) the range of the tag cache a made level's BSP already lies in - served
from there when the loader reads it -: FALSE if none */
boolean h3_level_direct_in_place_range(unsigned char **first, unsigned char **end);

/* (h3vita) the level's image codecs, for the maps h3_spartan.c makes of a
Halo 3 model's (the sandbox's weapons, vehicles and arms): an RGBA image
with power-of-two sides encoded with its mips - DXT5 if any texel is not
opaque, else DXT1 - the bytes in *out (the caller frees), its format (14 or
16) and mip count; rgba is worked in place */
boolean h3_level_image_encode(unsigned char *rgba, unsigned long w, unsigned long h, unsigned char **out,
	unsigned long *out_size, unsigned short *format, unsigned short *mipmaps);
/* a normal map (RGBA: x, y about 128) as this engine's P8 bump with its mips,
swizzled (format 17; the caller frees); NULL if the sides are not powers of two */
unsigned char *h3_level_bump_p8_make(unsigned char const *rgba, unsigned long w, unsigned long h, unsigned long *size,
	unsigned short *mipmaps);

#endif
