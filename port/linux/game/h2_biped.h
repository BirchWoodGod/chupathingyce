/*
H2_BIPED.H

Halo 2's multiplayer player models made this engine's bipeds (h2_biped.c):
the Spartan (objects\characters\masterchief\masterchief_mp) and the Elite
(objects\characters\elite\elite_mp), read from the player's own MCC Halo 2
maps (shared.map holds them) while a Halo 2 level is built (h2_level.c), and
written into that level's cache file as tags of this engine's: each one's
render model as a model of its own skeleton (its nodes, markers, regions and
permutations, its five levels of detail, skinned vertices of up to two nodes
each), its shaders as model shaders (the base map, and a multipurpose map
made from its change colour map: the primary colour's mask where this
engine's model shaders read colour change, the secondary's kept beside it),
its collision model, its animation graph (h2_animation.c) and a biped made
from the stock multiplayer biped with these in it. The game's multiplayer
unit is then the Spartan: every player and bot on the level.

h2_level.c calls this module through a host (struct h2_biped_host): the
bitmaps it streams into the file, the tag data it lays out, the tag table.
Nothing of h2_level.c's own structures is seen here, so the two files merge
apart.

The customization side (h2_player_models_*: the models and their
permutations by name, a player's choice and colours, and the identity every
machine of a game agrees on) is at the end.
*/

#ifndef __H2_BIPED_H
#define __H2_BIPED_H

#include "cseries.h"

struct h2_cache;

/* ---------- constants */

enum
{
	/* the bipeds made, in this order */
	H2_BIPED_SPARTAN = 0,
	H2_BIPED_ELITE,
	/* (a campaign level's: its characters' bipeds, for the AI - h2_ai.c;
	made only on a level of Halo 2's campaign, from the level's own map) */
	H2_BIPED_FIRST_CAMPAIGN,
	H2_BIPED_CAMPAIGN_ELITE = H2_BIPED_FIRST_CAMPAIGN,
	H2_BIPED_GRUNT,
	H2_BIPED_JACKAL,
	H2_BIPED_MARINE,
	H2_BIPED_HUNTER,
	H2_BIPED_BUGGER,
	H2_BIPED_BRUTE,
	/* (the cutscenes' characters: Tartarus and the Prophets) */
	H2_BIPED_TARTARUS,
	H2_BIPED_PROPHET_MERCY,
	H2_BIPED_PROPHET_TRUTH,
	H2_BIPED_PROPHET_MINOR,
	H2_BIPED_PROPHET_REGRET,
	H2_BIPED_REGRET_HOLOGRAM,
	NUMBER_OF_H2_BIPEDS,

	/* this engine's levels of detail (super low .. super high) */
	H2_BIPED_DETAIL_LEVELS = 5,
	H2_BIPED_MAXIMUM_PERMUTATIONS = 16,
	H2_BIPED_MAXIMUM_REGIONS = 12,
	H2_BIPED_NAME_SIZE = 32,
};

/* ---------- structures */

/* what h2_level.c lends: its cache, its bitmaps (gathered), and while the
tags are written its tag data (a region of it: offsets, linked at link) and
its table */
struct h2_biped_host
{
	void *context;
	struct h2_cache *cache;

	/* (gathering) a Halo 2 bitmap tag's first image as a bitmap of the
	level (its index), or NONE; a bitmap made here (its pixels as this
	engine's file holds them, given to the level), or NONE */
	long (*bitmap_for)(void *context, long h2_tag);
	long (*bitmap_made)(void *context, char const *path, unsigned short width, unsigned short height,
		unsigned short format, unsigned short mipmaps, unsigned char *pixels, unsigned long size);
	/* (h2_materials.h) a Halo 2 bump map as this engine's (P8), within the
	level's bump budget, or NONE */
	long (*bump_for)(void *context, long h2_tag);
	/* (optional) a made bitmap's full-size pixels (the same format) for the
	PC tier's sidecar (h2_texture_sidecar.h): given to the level */
	void (*sidecar_made)(void *context, long bitmap, unsigned short width, unsigned short height, unsigned char *pixels,
		unsigned long size);
	/* (optional) a Halo 2 bitmap's mean alpha, 0..1, < 0 unknown (a
	material's detail map: a part of the specular mask) */
	float (*mean_alpha)(void *context, long h2_tag);

	/* (optional, the Vita tier) the build's spill file: a model's vertices
	and strips put there once made, read back straight into the tag data as
	they are written (put: FALSE, no room on the card - they stay in
	memory) */
	boolean (*spill_put)(void *context, void const *bytes, unsigned long size, unsigned long *offset);
	boolean (*spill_get)(void *context, void *bytes, unsigned long size, unsigned long offset);

	/* (writing) the tag data: size bytes zeroed (their offset); where an
	offset is now; a block at a field (its elements' offset); a data field;
	a reference (group and tag id; id 0xFFFFFFFF none) */
	unsigned long (*alloc)(void *context, unsigned long size);
	unsigned char *(*at)(void *context, unsigned long offset);
	unsigned long (*block)(void *context, unsigned long field, long count, unsigned long element_size);
	void (*data)(void *context, unsigned long field, void const *bytes, unsigned long size);
	void (*reference)(void *context, unsigned long field, unsigned long group, unsigned long id);
	boolean (*failed)(void *context);
	unsigned long link;

	/* (writing) the tag table: a tag's id, its root's offset (0: none),
	its root set; a bitmap of the level's tag id; a tag of the globals'
	pack by group and name (its index, NONE) */
	unsigned long (*tag_id)(void *context, long index);
	unsigned long (*root_of)(void *context, long index);
	void (*set_root)(void *context, long index, unsigned long offset);
	unsigned long (*bitmap_tag_id)(void *context, long bitmap);
	long (*kit_find)(void *context, unsigned long group, char const *name);

	/* (writing) this engine's collision BSP at field from Halo 2's at h2
	(its eight blocks), its surfaces' material material (NONE: theirs) */
	boolean (*collision_convert)(void *context, unsigned long field, unsigned long h2, short material);

	/* (writing) the scenario's root (its offset; 0 none): tests may place
	the bipeds in it (HALO_H2_BIPED_SHOWCASE) */
	unsigned long scenario_root;

	/* (writing) the vertex and index buffers' tables (offsets: 12 bytes an
	entry) and the first entry free in each for these models' parts */
	unsigned long vertex_table;
	unsigned long index_table;
	long first_buffer;
	long first_index_buffer;
};

/* the models gathered */
struct h2_bipeds;

/* what was made, for the log and the reports */
struct h2_biped_report
{
	char name[H2_BIPED_NAME_SIZE];
	long nodes;
	long markers;
	long regions;
	long permutations;
	long triangles[H2_BIPED_DETAIL_LEVELS];
	long vertices[H2_BIPED_DETAIL_LEVELS];
	long animations;
	long animation_bytes;
	long model_bytes;
	long bitmap_bytes;
	boolean made;
};

/* ---------- prototypes/H2_BIPED.C */

/* the player models of the cache's shared map read (models, shaders,
bitmaps given to the host, animations decoded); NULL if none could be or
HALO_H2_NO_BIPEDS */
struct h2_bipeds *h2_bipeds_gather(
	struct h2_biped_host const *host);

void h2_bipeds_free(
	struct h2_bipeds *bipeds);

/* the tags they are (after the level's), and each one's group and name */
long h2_bipeds_tag_count(
	struct h2_bipeds const *bipeds);
boolean h2_bipeds_tag_describe(
	struct h2_bipeds const *bipeds,
	long index,
	unsigned long *group,
	char *name,
	long name_size);

/* the vertex and index buffer entries their models' parts take */
long h2_bipeds_buffer_count(
	struct h2_bipeds const *bipeds);

/* their tags written, the first of them first_tag in the table; the
globals' multiplayer unit made the Spartan */
boolean h2_bipeds_write(
	struct h2_bipeds *bipeds,
	struct h2_biped_host const *host,
	long first_tag);

/* (after h2_bipeds_write) a biped's tag index in the level's table, NONE
if it was not made (the AI's units, h2_ai.c) */
long h2_bipeds_biped_tag(
	struct h2_bipeds const *bipeds,
	short biped);

/* (before h2_bipeds_write: the scenario's placements) a biped's tag index
were its tags written from first_tag, NONE if it was not made */
long h2_bipeds_biped_tag_planned(
	struct h2_bipeds const *bipeds,
	short biped,
	long first_tag);

/* (runtime) a biped's name (its tags' "h2\\characters\\<name>_mp\\...") and
the Halo 2 biped it is made of, NULL past the last */
char const *h2_bipeds_source_name(
	short biped);
char const *h2_bipeds_source_path(
	short biped);

/* (a placement of one, the scenario's bipeds') its Halo 2 variant (a string
id) as the placement's variant number (h2_ai_object_variant: the
variant's index + 1), NONE if none or the placed biped is not the one it
is made from */
short h2_bipeds_variant_number(
	struct h2_cache *cache,
	short biped,
	long h2_biped_tag,
	unsigned long variant_name);

/* what was made of one (FALSE: not made) */
boolean h2_bipeds_report(
	struct h2_bipeds const *bipeds,
	short biped,
	struct h2_biped_report *report);

#endif
