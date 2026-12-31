/*
H3_CINE_OBJECTS.H

The characters and props of a Halo 3 cinematic's scenes, read from the
player's own map and played on this engine.

A cinematic's scene ('cisc') lists its objects (0x3C, 0x74 each): a name
(0, 32 characters), the model variant's string id (0x24), the scene's
animation graph for the object (0x28), the object's tag (0x38), flags
(0x48: bit 0 the object is the scenario's own, bit 1 it is not made or
hidden by the scene, bit 3 it is not animated), the players it is shown to
(0x50) and its attachments (0x68, 0x38 each: the parent's marker, the
attached object's name, its own marker, its tag at 0x28).

The level's make keeps, for each object the scene makes itself and each
attachment, an object of this engine (h3_characters.c: a biped as the
mission's characters are made, anything else a scenery puppet of the
object's model with its nodes and markers): no AI, collision or physics.
It leaves here which made tag stands for which of Halo 3's objects.

At run time the scene's shot scripts (h3_campaign.c walks them as it times
the shots) make an object, show it and start its animation relative to
the scene's anchor, hide it, and at the scene's end let it go
(summers-aaron/halo-3-xbox-360 at f0728e3: cinematics.cpp
cinematic_object_create, cinematic_object_create_from_cinematic_scene,
cinematic_activate_scene_object, cinematic_destroy; camera_scripting.cpp
scripted_camera_show_object, scripted_camera_hide_object,
scripted_camera_start_object_animation). The animations are read from the
map, not made into the level, and posed a frame a tick by the cutscene
poser Halo 2's levels use (h2_cinematics.c).

HALO_H3_CINE_OBJECTS=0: none of it (the scenes empty, as before); on the
Vita's tier off unless HALO_H3_CINE_OBJECTS=1.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef __H3_CINE_OBJECTS_H
#define __H3_CINE_OBJECTS_H

#include "cseries.h"
#include "math/real_math.h"

struct h3_cache;

/* ---------- constants */

enum
{
	H3_CINE_OBJECT_NAME_SIZE = 32,
	H3_CINE_OBJECT_PATH_SIZE = 160,
	H3_CINE_OBJECT_ATTACHMENTS = 4,
	/* (cisc 0x48) */
	H3_CINE_OBJECT_FLAG_SCENARIO = 1,
	H3_CINE_OBJECT_FLAG_KEPT = 2,
	H3_CINE_OBJECT_FLAG_NOT_ANIMATED = 8,
};

/* ---------- structures */

struct h3_cine_attachment
{
	char parent_marker[H3_CINE_OBJECT_NAME_SIZE];
	char child_marker[H3_CINE_OBJECT_NAME_SIZE];
	char name[H3_CINE_OBJECT_NAME_SIZE];
	long tag;                   /* (the map's) */
};

/* a scene's object as its scene lists it */
struct h3_cine_object
{
	char name[H3_CINE_OBJECT_NAME_SIZE];
	char variant[H3_CINE_OBJECT_NAME_SIZE];
	long tag;                   /* the object's tag (the map's), NONE */
	unsigned long group;        /* its group ('bipd', 'scen', 'vehi' ...) */
	long graph;                 /* the scene's graph for it (a jmad), NONE */
	unsigned long flags;
	unsigned long player_flags;
	short attachment_count;
	struct h3_cine_attachment attachments[H3_CINE_OBJECT_ATTACHMENTS];
};

/* ---------- prototypes/H3_CINE_OBJECTS.C */

/* whether a level's scene objects are made and played */
boolean h3_cine_objects_wanted(void);

/* (the make, the game) the objects of the scene tag cisc_tag into objects
(room of them): how many were read */
long h3_cine_objects_read(struct h3_cache *cache, long cisc_tag, struct h3_cine_object *objects, long room);

/* (the make) every scene object of the scenario's cinematics, and every
attachment, given to see (its tag, its variant - "" the object's own -,
whether it is an attachment): each once a tag and variant */
void h3_cine_objects_each(struct h3_cache *cache, unsigned long scenario,
	void (*see)(void *context, long tag, char const *variant, boolean attached), void *context);

/* (the make) no made objects yet; the made tag (this engine's group and
name) that stands for the map's tag path and variant */
void h3_cine_objects_made_clear(void);
void h3_cine_objects_made_add(char const *path, char const *variant, unsigned long group, char const *made_name, float const (*colors)[3]);
/* (the game) the made tag of a path and variant ("" or NULL: any of the
path's), its definition index (NONE: none made) */
long h3_cine_objects_made_find(char const *path, char const *variant);
/* (the same) its change colours - this engine's four: A and B white, C and D the object's primary and secondary in that
variant -; FALSE: none of its own */
boolean h3_cine_objects_made_colors(char const *path, char const *variant, union real_rgb_color *colors);
long h3_cine_objects_made_count(void);

/* (the game, as a level's cinematics are gathered) the animations its shot
scripts name kept: their codec blocks copied from the map's pages, a track
each. tracks_keep: names (name_count) of the graph kept, each one's track
in kept (NONE: none); how many were read now */
void h3_cine_tracks_clear(void);
long h3_cine_tracks_keep(struct h3_cache *cache, long graph, char const *const *names, long name_count, long *kept);
long h3_cine_tracks_find(long graph, char const *name);
void h3_cine_tracks_figures(long *count, unsigned long *bytes, long *failed);

/* (the game) an object of a made definition at a place; its track played on
it relative to an anchor (its frames: 0 none), the frame it is posed at,
hidden or shown, let go */
long h3_cine_object_make(long definition, union real_point3d const *position, union real_vector3d const *forward,
	union real_vector3d const *up, union real_rgb_color const *colors);
long h3_cine_object_animate(long object_index, long track, union real_point3d const *position, union real_vector3d const *forward,
	union real_vector3d const *up);
void h3_cine_object_frame(long object_index, long frame);
void h3_cine_object_hide(long object_index, boolean hide);
void h3_cine_object_destroy(long object_index);
/* (h3_campaign.c, each update a cinematic plays: NULL none) where its camera is */
void h3_cine_objects_camera(union real_point3d const *position);
void h3_cine_objects_forget(void);
void h3_cine_objects_view_from(long unit_index);

#endif
