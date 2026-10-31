/*
H3_SPARTAN.H

Halo 3's multiplayer Spartan read from the player's own MCC files
(h3_spartan.c): objects\characters\masterchief\mp_masterchief\mp_masterchief,
whose tags every multiplayer map of halo3\maps holds and whose vertices and
largest textures are pages of shared.map. Nothing of it is shipped: it is
read on the player's machine, a look at a time (a permutation of each region),
and made what this engine's model tags hold: triangles by material, skinned to
at most two nodes of the skeleton it is given, its colour change masks made a
multipurpose map.

Halo 3's Spartan has Halo CE's cyborg's and Halo 2's Spartan's biped (the same
bones, the same lengths: only its default pose, arms forward, and its fingers
and toes differ), so it is rebound by node name: each vertex moved by its
nodes' default pose to the skeleton's default pose, and a node the skeleton
lacks (a finger, a toe) skinned to its nearest ancestor it has. It then plays
that skeleton's animations as they are.

PC only for now (h3_spartan_offered): the read inflates shared.map's page of
535 MB up to the model.
*/

#ifndef __H3_SPARTAN_H
#define __H3_SPARTAN_H

#include "cseries.h"

/* ---------- constants */

enum
{
	H3_SPARTAN_MAXIMUM_NODES = 64,
	H3_SPARTAN_MAXIMUM_MATERIALS = 12,
	H3_SPARTAN_MAXIMUM_BITMAPS = 24,
	H3_SPARTAN_NAME_SIZE = 64,
	H3_SPARTAN_WHY_SIZE = 160,

	/* this engine's bitmap format of a made multipurpose map (A4R4G4B4) */
	H3_SPARTAN_FORMAT_A4R4G4B4 = 9,
};

/* the map files tried for its tags, the first found (any multiplayer map) */
#define H3_SPARTAN_MAPS { "guardian", "zanzibar", "riverworld", "construct", "isolation", "chill" }

/* ---------- structures */

/* the skeleton it is rebound to: each node's name (Halo CE's "bip01 l thigh"
and Halo 2's "l thigh" are both taken) and its default inverse matrix as a
model tag holds it: scale, forward, left, up, position */
struct h3_spartan_skeleton
{
	short node_count;
	char names[H3_SPARTAN_MAXIMUM_NODES][32];
	short parents[H3_SPARTAN_MAXIMUM_NODES];
	float inverse[H3_SPARTAN_MAXIMUM_NODES][13];
};

struct h3_spartan_vertex
{
	float position[3];
	float normal[3];
	float binormal[3];
	float tangent[3];
	float uv[2];
	unsigned char nodes[2];
	float weight;               /* the first node's */
};

struct h3_spartan_part
{
	short material;
	long vertex_count;
	struct h3_spartan_vertex *vertices;
	long triangle_count;
	unsigned short *triangles;  /* three each */
};

/* a bitmap as this engine's file holds it: DXT levels one after another (14,
15, 16 as this engine's formats), or a swizzled A4R4G4B4 of one level */
struct h3_spartan_bitmap
{
	char name[H3_SPARTAN_NAME_SIZE];
	unsigned short width;
	unsigned short height;
	unsigned short format;
	unsigned short mipmaps;
	unsigned char *pixels;
	unsigned long size;
};

struct h3_spartan_material
{
	char name[H3_SPARTAN_NAME_SIZE];
	short base_bitmap;
	short multipurpose_bitmap;   /* NONE: none */
	boolean change_colour;
};

struct h3_spartan
{
	short part_count;
	struct h3_spartan_part parts[H3_SPARTAN_MAXIMUM_MATERIALS];
	short material_count;
	struct h3_spartan_material materials[H3_SPARTAN_MAXIMUM_MATERIALS];
	short bitmap_count;
	struct h3_spartan_bitmap bitmaps[H3_SPARTAN_MAXIMUM_BITMAPS];
	float radius;
	long triangles;
	long vertices;
	unsigned long source_bytes;  /* what was read of shared.map, inflated */
};

/* ---------- prototypes/H3_SPARTAN.C */

/* whether the row is offered: not on the Vita, not with HALO_H3_MODELS=0, and
the player's content folder holds shared.map and a multiplayer map */
boolean h3_spartan_offered(
	void);

/* halo3\maps' folder (ending in a separator): FALSE if there is none */
boolean h3_spartan_maps_directory(
	char *out,
	unsigned long out_size);

/* the Spartan read and rebound to skeleton; look: the permutations wanted,
"helmet=mp_eod,chest=mp_cqb" (NULL or a region not named: base); NULL, and
why, if it cannot be */
struct h3_spartan *h3_spartan_read(
	struct h3_spartan_skeleton const *skeleton,
	char const *look,
	char *why,
	long why_size);

void h3_spartan_free(
	struct h3_spartan *spartan);

/* every region's permutations, written to the log: the list a helmet and
armour customization would offer (h3_spartan_command) */
void h3_spartan_log_permutations(
	void);

#endif
