/*
H3_CINE_OBJECTS.C

The characters and props of a Halo 3 cinematic's scenes (h3_cine_objects.h
says how).

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* ---------- headers */

#include "cseries.h"
#include "h3_cine_objects.h"
#include "h3_cache.h"
#include "h3_animation.h"
#include "h2_animation.h"
#include "h2_caps.h"
#include "h2_make_state.h"
#include "h2_scripts.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "render/render.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/tag_groups.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the C heap's own, as h3_animation.c's: not cseries' checked allocator) */
#undef malloc
#undef free
#undef realloc
#undef calloc
#include "h2_heap.h"

#define H3_ALIGN __attribute__((force_align_arg_pointer))

void platform_log(char const *format, ...);
boolean h3_level_odst(void);
void h2_scripts_object_hide(long object_index, boolean hide);

/* ---------- constants */

enum
{
	/* (MCC's and the 360's scenario, as h3_campaign.c reads them) */
	SCNR_CINEMATICS = 0x708,
	CINE_SCENES = 0x7C,
	CISC_OBJECTS = 0x3C,
	CISC_OBJECT_SIZE = 0x74,
	CISC_ATTACHMENT_SIZE = 0x38,
	MAXIMUM_CINEMATICS = 64,
	MAXIMUM_SCENES = 64,
	MAXIMUM_SCENE_OBJECTS = 256,
	MAXIMUM_MADE = 384,
	MADE_NAME_SIZE = 128,
	/* (Halo 3's jmad, MCC's layout: h3_animation.c's) */
	JMAD_NODES = 0x14,
	JMAD_NODE_SIZE = 0x20,
	JMAD_ANIMATIONS = 0x50,
	JMAD_ANIMATION_SIZE = 0x88,
	MAXIMUM_TRACKS = 2048,
	MAXIMUM_TRACK_NODES = H2_ANIMATION_MAXIMUM_TRACK_NODES,
};

/* ---------- structures */

/* (the make's: which made tag stands for which of the map's objects - names alone, a kept level comes back in another run) */
static struct
{
	long count;
	struct
	{
		char path[H3_CINE_OBJECT_PATH_SIZE];
		char variant[H3_CINE_OBJECT_NAME_SIZE];
		unsigned long group;
		char name[MADE_NAME_SIZE];
		boolean colored;
		float colors[2][3];
	} list[MAXIMUM_MADE];
} cine_made;
H2_MAKE_STATE(cine_made);

/* an animation kept for the level: its codec blocks, copied from the map's pages */
struct track
{
	long graph;
	char name[64];
	unsigned char *bytes;
	unsigned long static_size, animated_size, static_flags, animated_flags, movement;
	short frame_count, node_count, type;
	char (*node_names)[32];
};

static struct
{
	long count;
	struct track *list;
	unsigned long bytes;
	long failed;
} cine_tracks;

/* ---------- public code: what the scenes hold */

boolean h3_cine_objects_wanted(void)
{
	char const *setting = getenv("HALO_H3_CINE_OBJECTS");

	if (setting && setting[0])
		return atoi(setting) != 0;
	/* (the Vita's tier - its own make, HALO_H3_VITA_MAKE's - unless asked) */
	return h2_caps_tier() == _h2_caps_tier_pc && !h3_level_odst();
}

long h3_cine_objects_read(struct h3_cache *cache, long cisc_tag, struct h3_cine_object *objects, long room)
{
	struct h3_cache_tag t;
	long count = 0, i, read = 0;
	unsigned long elements = 0;

	if (!cache || cisc_tag == NONE || !h3_cache_tag_get(cache, cisc_tag, &t) || t.group_tag != 'cisc' || !t.address ||
		!h3_cache_block(cache, t.address + CISC_OBJECTS, CISC_OBJECT_SIZE, &count, &elements))
	{
		return 0;
	}
	for (i = 0; i < count && read < room; i++)
	{
		unsigned long at = elements + CISC_OBJECT_SIZE * (unsigned long)i, attachments = 0;
		struct h3_cine_object *o = &objects[read];
		struct h3_cache_tag ot;
		char const *variant;
		long attachment_count = 0, k;

		memset(o, 0, sizeof(*o));
		if (!h3_cache_read(cache, at, H3_CINE_OBJECT_NAME_SIZE - 1, o->name))
			continue;
		o->name[H3_CINE_OBJECT_NAME_SIZE - 1] = 0;
		variant = h3_cache_string(cache, h3_cache_read32(cache, at + 0x24));
		snprintf(o->variant, sizeof(o->variant), "%s", variant ? variant : "");
		o->graph = h3_cache_reference(cache, at + 0x28);
		o->tag = h3_cache_reference(cache, at + 0x38);
		o->group = o->tag != NONE && h3_cache_tag_get(cache, o->tag, &ot) ? ot.group_tag : 0;
		o->flags = h3_cache_read32(cache, at + 0x48);
		o->player_flags = h3_cache_read32(cache, at + 0x50);
		if (h3_cache_block(cache, at + 0x68, CISC_ATTACHMENT_SIZE, &attachment_count, &attachments))
		{
			for (k = 0; k < attachment_count && o->attachment_count < H3_CINE_OBJECT_ATTACHMENTS; k++)
			{
				unsigned long a = attachments + CISC_ATTACHMENT_SIZE * (unsigned long)k;
				struct h3_cine_attachment *c = &o->attachments[o->attachment_count];
				char const *marker;

				memset(c, 0, sizeof(*c));
				marker = h3_cache_string(cache, h3_cache_read32(cache, a));
				snprintf(c->parent_marker, sizeof(c->parent_marker), "%s", marker ? marker : "");
				h3_cache_read(cache, a + 4, H3_CINE_OBJECT_NAME_SIZE - 1, c->name);
				c->name[H3_CINE_OBJECT_NAME_SIZE - 1] = 0;
				marker = h3_cache_string(cache, h3_cache_read32(cache, a + 0x24));
				snprintf(c->child_marker, sizeof(c->child_marker), "%s", marker ? marker : "");
				c->tag = h3_cache_reference(cache, a + 0x28);
				if (c->tag != NONE)
					o->attachment_count++;
			}
		}
		read++;
	}
	return read;
}

void h3_cine_objects_each(struct h3_cache *cache, unsigned long scenario,
	void (*see)(void *context, long tag, char const *variant, boolean attached), void *context)
{
	static struct h3_cine_object objects[MAXIMUM_SCENE_OBJECTS];
	long cinematic_count = 0, c;
	unsigned long cinematics = 0;

	if (!cache || !scenario || h3_level_odst() ||
		!h3_cache_block(cache, scenario + SCNR_CINEMATICS, 0x10, &cinematic_count, &cinematics))
	{
		return;
	}
	for (c = 0; c < cinematic_count && c < MAXIMUM_CINEMATICS; c++)
	{
		long cine = h3_cache_reference(cache, cinematics + 0x10 * (unsigned long)c), scene_count = 0, s;
		struct h3_cache_tag t;
		unsigned long scenes = 0;

		if (cine == NONE || !h3_cache_tag_get(cache, cine, &t) || t.group_tag != 'cine' || !t.address ||
			!h3_cache_block(cache, t.address + CINE_SCENES, 0x10, &scene_count, &scenes))
		{
			continue;
		}
		for (s = 0; s < scene_count && s < MAXIMUM_SCENES; s++)
		{
			long count = h3_cine_objects_read(cache, h3_cache_reference(cache, scenes + 0x10 * (unsigned long)s), objects,
				MAXIMUM_SCENE_OBJECTS), k, a;

			for (k = 0; k < count; k++)
			{
				if (!(objects[k].flags & H3_CINE_OBJECT_FLAG_SCENARIO) && objects[k].tag != NONE)
					see(context, objects[k].tag, objects[k].variant, FALSE);
				for (a = 0; a < objects[k].attachment_count; a++)
					see(context, objects[k].attachments[a].tag, "", TRUE);
			}
		}
	}
}

void h3_cine_objects_made_clear(void)
{
	memset(&cine_made, 0, sizeof(cine_made));
}

void h3_cine_objects_made_add(char const *path, char const *variant, unsigned long group, char const *made_name, float const (*colors)[3])
{
	if (!path || !made_name || cine_made.count >= MAXIMUM_MADE)
		return;
	snprintf(cine_made.list[cine_made.count].path, H3_CINE_OBJECT_PATH_SIZE, "%s", path);
	snprintf(cine_made.list[cine_made.count].variant, H3_CINE_OBJECT_NAME_SIZE, "%s", variant ? variant : "");
	cine_made.list[cine_made.count].group = group;
	snprintf(cine_made.list[cine_made.count].name, MADE_NAME_SIZE, "%s", made_name);
	cine_made.list[cine_made.count].colored = colors != NULL;
	if (colors)
		memcpy(cine_made.list[cine_made.count].colors, colors, sizeof(cine_made.list[cine_made.count].colors));
	cine_made.count++;
}

long h3_cine_objects_made_find(char const *path, char const *variant)
{
	long i, any = NONE;

	for (i = 0; path && i < cine_made.count; i++)
	{
		if (strcmp(cine_made.list[i].path, path))
			continue;
		if (variant && !strcmp(cine_made.list[i].variant, variant))
			return tag_loaded((long)cine_made.list[i].group, cine_made.list[i].name);
		if (any == NONE)
			any = i;
	}
	return any != NONE ? tag_loaded((long)cine_made.list[any].group, cine_made.list[any].name) : NONE;
}

boolean h3_cine_objects_made_colors(char const *path, char const *variant, real_rgb_color *colors)
{
	long i, found = NONE;
	int k;

	for (i = 0; path && i < cine_made.count && found == NONE; i++)
	{
		if (!strcmp(cine_made.list[i].path, path) && (!variant || !strcmp(cine_made.list[i].variant, variant)))
			found = i;
	}
	if (found == NONE || !cine_made.list[found].colored)
		return FALSE;
	for (k = 0; k < 4; k++)
	{
		colors[k].red = k < 2 ? 1.0f : cine_made.list[found].colors[k - 2][0];
		colors[k].green = k < 2 ? 1.0f : cine_made.list[found].colors[k - 2][1];
		colors[k].blue = k < 2 ? 1.0f : cine_made.list[found].colors[k - 2][2];
	}
	return TRUE;
}

long h3_cine_objects_made_count(void)
{
	return cine_made.count;
}

/* ---------- public code: the animations kept */

void h3_cine_tracks_clear(void)
{
	long i;

	for (i = 0; i < cine_tracks.count; i++)
	{
		free(cine_tracks.list[i].bytes);
		free(cine_tracks.list[i].node_names);
	}
	free(cine_tracks.list);
	memset(&cine_tracks, 0, sizeof(cine_tracks));
}

/* an animation's name as the scripts give it: '-' for '_' (h3_campaign_vehicles.inc's vignette_names_alike) */
static boolean names_alike(char const *a, char const *b)
{
	for (; *a && *b; a++, b++)
	{
		if (*a != *b && !((*a == '-' || *a == '_') && (*b == '-' || *b == '_')))
			return FALSE;
	}
	return *a == *b;
}

long h3_cine_tracks_find(long graph, char const *name)
{
	long i;

	for (i = 0; name && i < cine_tracks.count; i++)
	{
		if (cine_tracks.list[i].graph == graph && names_alike(cine_tracks.list[i].name, name))
			return i;
	}
	return NONE;
}

H3_ALIGN long h3_cine_tracks_keep(struct h3_cache *cache, long graph, char const *const *names, long name_count, long *kept)
{
	struct h3_cache_tag t;
	struct h2_graph_source source;
	struct h3_animation_source *opened;
	long count = 0, node_count = 0, i, n, made = 0;
	unsigned long animations = 0, nodes = 0;
	char why[160];
	char (*node_names)[32] = NULL;

	for (n = 0; n < name_count; n++)
		kept[n] = h3_cine_tracks_find(graph, names[n]);
	for (n = 0; n < name_count && kept[n] != NONE; n++)
		;
	if (n == name_count)
		return 0;
	if (!cache || graph == NONE || !h3_cache_tag_get(cache, graph, &t) || t.group_tag != 'jmad' || !t.address ||
		!h3_cache_block(cache, t.address + JMAD_NODES, JMAD_NODE_SIZE, &node_count, &nodes) || node_count < 1 ||
		node_count > MAXIMUM_TRACK_NODES || !h3_cache_block(cache, t.address + JMAD_ANIMATIONS, JMAD_ANIMATION_SIZE, &count, &animations))
	{
		cine_tracks.failed += name_count;
		platform_log("h3 cine objects: graph %s cannot be read (%ld nodes, %ld animations)", graph != NONE ? h3_cache_tag_name(cache, graph) :
			"(none)", node_count, count);
		return 0;
	}
	why[0] = 0;
	opened = h3_animation_source_open(cache, graph, &source, why, sizeof(why));
	if (!opened)
	{
		cine_tracks.failed += name_count;
		platform_log("h3 cine objects: graph %s: %s", h3_cache_tag_name(cache, graph), why[0] ? why : "not read");
		return 0;
	}
	node_names = calloc((size_t)node_count, 32);
	for (i = 0; node_names && i < node_count; i++)
	{
		char const *text = h3_cache_string(cache, h3_cache_read32(cache, nodes + JMAD_NODE_SIZE * (unsigned long)i));

		snprintf(node_names[i], 32, "%s", text ? text : "");
	}
	for (n = 0; node_names && n < name_count; n++)
	{
		struct h2_animation_data data;
		struct track *track;
		unsigned long entry = 0, size;
		unsigned char const *head;

		if (kept[n] != NONE)
			continue;
		for (i = 0; i < count; i++)
		{
			char const *text = h3_cache_string(cache, h3_cache_read32(cache, animations + JMAD_ANIMATION_SIZE * (unsigned long)i));

			if (text && names_alike(text, names[n]))
				break;
		}
		if (i == count)
		{
			cine_tracks.failed++;
			platform_log("h3 cine objects: %s: no animation %s", h3_cache_tag_name(cache, graph), names[n]);
			continue;
		}
		entry = animations + JMAD_ANIMATION_SIZE * (unsigned long)i;
		head = h3_cache_at(cache, entry + 0x0C, 8);
		if (!head || !source.animation_data(source.context, entry, &data) || !data.bytes)
		{
			cine_tracks.failed++;
			platform_log("h3 cine objects: %s: %s: its data is not in this map", h3_cache_tag_name(cache, graph), names[n]);
			continue;
		}
		if (cine_tracks.count % 64 == 0)
		{
			struct track *grown = cine_tracks.count < MAXIMUM_TRACKS ?
				realloc(cine_tracks.list, (size_t)(cine_tracks.count + 64) * sizeof(*grown)) : NULL;

			if (!grown)
				break;
			cine_tracks.list = grown;
		}
		size = data.static_size + data.animated_size + data.static_flags + data.animated_flags + data.movement;
		track = &cine_tracks.list[cine_tracks.count];
		memset(track, 0, sizeof(*track));
		track->graph = graph;
		snprintf(track->name, sizeof(track->name), "%s", names[n]);
		/* (the entry: its nodes' count at 0xC's last byte, its frames at 0x10, its type at 0x12) */
		track->node_count = head[3];
		track->frame_count = (short)(head[4] | (head[5] << 8));
		track->type = head[6];
		track->static_size = data.static_size, track->animated_size = data.animated_size;
		track->static_flags = data.static_flags, track->animated_flags = data.animated_flags, track->movement = data.movement;
		if (track->node_count < 1 || track->node_count > node_count || track->frame_count < 1 ||
			!(track->bytes = malloc(size ? size : 1)) || !(track->node_names = calloc((size_t)track->node_count, 32)))
		{
			free(track->bytes);
			cine_tracks.failed++;
			platform_log("h3 cine objects: %s: %s: %d nodes, %d frames: not kept", h3_cache_tag_name(cache, graph), names[n],
				(int)track->node_count, (int)track->frame_count);
			continue;
		}
		memcpy(track->bytes, data.bytes, size);
		memcpy(track->node_names, node_names, 32 * (size_t)track->node_count);
		cine_tracks.bytes += size;
		kept[n] = cine_tracks.count++;
		made++;
	}
	free(node_names);
	h3_animation_source_close(opened);
	return made;
}

void h3_cine_tracks_figures(long *count, unsigned long *bytes, long *failed)
{
	*count = cine_tracks.count;
	*bytes = cine_tracks.bytes;
	*failed = cine_tracks.failed;
}

/* ---------- public code: the scenes' objects in play */

/* (the scenes' objects made, for the map's location: h3_cine_objects_location_fallback) */
static struct
{
	long count;
	long objects[256];
	boolean camera_set;
	real_point3d camera;
	short camera_cluster;           /* (the cluster the camera was in last, NONE) */
	long logged;
} cine_live = { 0, { 0 }, FALSE, { { 0.0f } }, NONE, 0 };

static void live_add(long object_index)
{
	if (object_index != NONE && cine_live.count < (long)NUMBEROF(cine_live.objects))
		cine_live.objects[cine_live.count++] = object_index;
}

static void live_remove(long object_index)
{
	long i;

	for (i = 0; i < cine_live.count; i++)
		if (cine_live.objects[i] == object_index)
			cine_live.objects[i] = cine_live.objects[--cine_live.count];
}

void h3_cine_objects_forget(void)
{
	memset(&cine_live, 0, sizeof(cine_live));
	cine_live.camera_cluster = NONE;
}

void h3_cine_objects_camera(real_point3d const *position)
{
	cine_live.camera_set = position != NULL;
	if (position)
	{
		struct location at;

		cine_live.camera = *position;
		scenario_location_from_point(&at, position);
		if (at.cluster_index != NONE)
			cine_live.camera_cluster = at.cluster_index;
	}
	else
		cine_live.camera_cluster = NONE;
}

/* (a cinematic begins) the cluster its view begins in: the player's, where the camera was until now */
void h3_cine_objects_view_from(long unit_index)
{
	struct object_datum *unit = unit_index != NONE ? object_try_and_get(unit_index) : NULL;

	if (unit && unit->object.location.cluster_index != NONE)
		cine_live.camera_cluster = unit->object.location.cluster_index;
}

/* (objects.c through h2_campaign.c's h2_instance_location_fallback, an object whose place is in none of the map's
clusters) a scene object outside the map placed in the cluster the view is drawn from: the camera's, else - a camera
out of the map too - the one the renderer drew the last frame from (structure_visibility.c keeps the last leaf the
camera was in, and draws that cluster's), else the one the camera was in last: Halo 3 draws a scene's objects wherever they are (cinematic_activate_scene_object: always active,
drawn by the scripted camera's own visibility - cinematic_start's scripted camera PVS). This engine draws an object by
its cluster: a space shot's ships and Earth, the Pelican's hull the camera is inside, were in none and not drawn.
HALO_H3_CINE_OUTSIDE=0: not */
boolean h3_cine_objects_location_fallback(long object_index, struct location *location)
{
	struct location camera;
	long i;

	if (!cine_live.count || location->cluster_index != NONE)
		return FALSE;
	for (i = 0; i < cine_live.count && cine_live.objects[i] != object_index; i++)
		;
	if (i == cine_live.count || (getenv("HALO_H3_CINE_OUTSIDE") && !atoi(getenv("HALO_H3_CINE_OUTSIDE"))))
		return FALSE;
	camera.cluster_index = NONE;
	if (cine_live.camera_set)
		scenario_location_from_point(&camera, &cine_live.camera);
	location->leaf_index = NONE;
	{
		struct structure_bsp *structure = global_structure_bsp_get();
		long drawn = render.cluster_index, clusters = structure ? structure->clusters.count : 0;

		location->cluster_index = (short)(camera.cluster_index != NONE ? camera.cluster_index :
			drawn >= 0 && drawn < clusters ? drawn : cine_live.camera_cluster >= 0 && cine_live.camera_cluster < clusters ?
			cine_live.camera_cluster : 0);
	}
	if (getenv("HALO_H3_CINE_OBJECT_LOG") && atoi(getenv("HALO_H3_CINE_OBJECT_LOG")) && cine_live.logged++ < 24)
		platform_log("h3 cine objects: %s outside the map: drawn in cluster %d (the camera's %d, last %d)",
			tag_get_name(object_get(object_index)->definition_index), (int)location->cluster_index, (int)camera.cluster_index,
			(int)cine_live.camera_cluster);
	return TRUE;
}

long h3_cine_object_make(long definition, real_point3d const *position, real_vector3d const *forward, real_vector3d const *up,
	real_rgb_color const *colors)
{
	struct object_placement_data placement;
	long object;

	if (definition == NONE)
		return NONE;
	object_placement_data_new(&placement, definition, NONE);
	placement.position = *position;
	placement.forward = *forward;
	placement.up = *up;
	if (colors)
		memcpy(placement.change_colors, colors, sizeof(placement.change_colors));
	object = object_new(&placement);
	live_add(object);
	/* (its colours its variant's, whatever its made kind's own list would pick - as an actor's unit takes its variant's, actors.c) */
	if (object != NONE && colors)
	{
		struct object_datum *datum = object_get(object);
		int k;

		for (k = 0; k < NUMBER_OF_OBJECT_CHANGE_COLORS && k < 4; k++)
		{
			datum->object.base_change_colors[k] = colors[k];
			datum->object.outgoing_change_colors[k] = colors[k];
		}
	}
	return object;
}

long h3_cine_object_animate(long object_index, long track_index, real_point3d const *position, real_vector3d const *forward,
	real_vector3d const *up)
{
	struct track const *track;
	struct h2_animation_source *source;

	if (object_index == NONE || track_index < 0 || track_index >= cine_tracks.count)
		return 0;
	track = &cine_tracks.list[track_index];
	source = h2_animation_source_make(track->bytes, track->static_size, track->animated_size, track->static_flags, track->animated_flags,
		track->movement, track->frame_count, track->node_count, track->type);
	if (!source)
	{
		platform_log("h3 cine objects: %s: not of a form this reads (%d nodes, %d frames, type %d, flags %lu/%lu)", track->name,
			(int)track->node_count, (int)track->frame_count, (int)track->type, track->static_flags, track->animated_flags);
		return 0;
	}
	return h2_cinematics_object_animation_given(object_index, source, (char const (*)[32])track->node_names, track->node_count, position,
		forward, up, track->name);
}

void h3_cine_object_frame(long object_index, long frame)
{
	h2_cinematics_object_frame_set(object_index, frame);
}

void h3_cine_object_hide(long object_index, boolean hide)
{
	if (object_index != NONE)
		h2_scripts_object_hide(object_index, hide);
}

void h3_cine_object_destroy(long object_index)
{
	if (object_index == NONE)
		return;
	h2_cinematics_object_stop(object_index);
	h2_scripts_object_hide(object_index, FALSE);
	live_remove(object_index);
	if (object_try_and_get(object_index))
		object_delete(object_index);
}
