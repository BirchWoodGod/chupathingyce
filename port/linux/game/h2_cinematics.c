/*
H2_CINEMATICS.C

port: a Halo 2 level's cinematics played by its scripts (h2_scripts.c):
the camera's animations (camera_set_animation_relative), the objects'
(custom_animation_relative, custom_animation(_loop), scenery_animation_start
(_relative, _loop)), read from the player's own map as they are asked for
(h2_animation_decode_raw) and played a frame a tick.

A cinematic camera's graph (objects\characters\cinematic_camera\...) has one
node, the camera: its place each frame is the camera's, relative to the
anchor the script names (a cutscene flag: its position and facing). An
object's animation moves the object as its graph's root node moves,
relative to its anchor (an object: its place when the animation starts);
the object is moved whole (this engine's objects keep their own animation:
a character's limbs are not posed yet). The camera's field of view is the
script's (camera_set_field_of_view), 60 degrees by default.

The axes: a node's rotation (Halo 2's quaternion) turns its x axis to the
camera's forward and its z axis to its up.
*/

/* ---------- headers */

#include "cseries.h"
#include "h2_scripts.h"
#include "h2_cache.h"
#include "h2_animation.h"
#include "game/game.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "game/players.h"
#include "objects/object_definitions.h"
#include "models/model_definitions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_groups.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#undef malloc
#undef free
#undef realloc
#undef calloc

#define H2_ALIGN __attribute__((force_align_arg_pointer))

void platform_log(char const *format, ...);
long game_time_get(void);

/* ---------- constants */

enum
{
	JMAD_NODES = 0x0C,
	JMAD_NODE_SIZE = 0x20,
	JMAD_ANIMATIONS = 0x2C,
	JMAD_ANIMATION_SIZE = 0x60,
	MAXIMUM_OBJECT_ANIMATIONS = 96,
	CUTSCENE_FLAG_SIZE = 0x5C,
};

/* ---------- structures */

/* a place: a point, its axes and its scale (an animation's node scale -
x01's capital ship 0.019 of its model, the matte paintings a fifth: the
space shots' sets are models shrunk about the camera) */
struct place
{
	real_point3d position;
	real_vector3d forward;
	real_vector3d left;
	real_vector3d up;
	/* (its children's places scaled by it - Cortana's hologram in 01b's
	x02 too; 0 is 1) */
	real scale;
};

/* an animation's root node, a place a frame (relative to its anchor); and
every node's pose a frame (Halo 2's, relative to its parent), the nodes'
names and what the animation sets of each (bit 0 rotation, 1 translation) */
struct track
{
	struct place *frames;
	short frame_count;
	struct h2_animation_pose *poses;
	unsigned char *sets;
	short node_count;
	/* (a frame's scale not 1: the object's scale is the animation's) */
	boolean scaled;
	char (*node_names)[32];
};

struct object_animation
{
	long object_index;
	/* (a test's: the root kept where its first frame is) */
	boolean in_place;
	/* (the object's model's nodes: the animation's node of each, NONE) */
	short *node_map;
	short node_map_count;
	struct track track;
	struct place anchor;
	long start_time;
	boolean loop;
};

/* ---------- globals */

static struct
{
	boolean camera_active;
	struct track camera;
	struct place camera_anchor;
	long camera_start;
	real field_of_view;
	struct object_animation objects[MAXIMUM_OBJECT_ANIMATIONS];
	long object_count;
	long decoded, failed, objects_missing;
	boolean test_in_place;
} h2_cine;

/* ---------- private code */

static void place_from_quaternion(float const q[4], float const t[3], struct place *place)
{
	float x = q[0], y = q[1], z = q[2], w = q[3];
	float n = x * x + y * y + z * z + w * w;

	if (getenv("HALO_H2_CINEMATIC_CONJUGATE"))
		x = -x, y = -y, z = -z;
	if (n > 0.0f)
	{
		float s = 1.0f / sqrtf(n);

		x *= s, y *= s, z *= s, w *= s;
	}
	else
		w = 1.0f;
	/* (the rotation's columns: its x, y and z axes) */
	place->forward.i = 1.0f - 2.0f * (y * y + z * z);
	place->forward.j = 2.0f * (x * y + w * z);
	place->forward.k = 2.0f * (x * z - w * y);
	place->left.i = 2.0f * (x * y - w * z);
	place->left.j = 1.0f - 2.0f * (x * x + z * z);
	place->left.k = 2.0f * (y * z + w * x);
	place->up.i = 2.0f * (x * z + w * y);
	place->up.j = 2.0f * (y * z - w * x);
	place->up.k = 1.0f - 2.0f * (x * x + y * y);
	place->position.x = t[0], place->position.y = t[1], place->position.z = t[2];
	place->scale = 1.0f;
}

/* child (relative to parent) made absolute */
static void place_compose(struct place const *parent, struct place const *child, struct place *out)
{
	struct place r;

	real parent_scale = parent->scale > 0.0f ? parent->scale : 1.0f;
	real child_scale = child->scale > 0.0f ? child->scale : 1.0f;

#define AXIS(v) \
	{ parent->forward.i * (v).i + parent->left.i * (v).j + parent->up.i * (v).k, \
	  parent->forward.j * (v).i + parent->left.j * (v).j + parent->up.j * (v).k, \
	  parent->forward.k * (v).i + parent->left.k * (v).j + parent->up.k * (v).k }
	{
		real_vector3d f = child->forward, l = child->left, u = child->up;
		real_vector3d p;

		p.i = child->position.x * parent_scale, p.j = child->position.y * parent_scale, p.k = child->position.z * parent_scale;
		{
			real fi[3] = AXIS(f), li[3] = AXIS(l), ui[3] = AXIS(u), pi[3] = AXIS(p);

			r.forward.i = fi[0], r.forward.j = fi[1], r.forward.k = fi[2];
			r.left.i = li[0], r.left.j = li[1], r.left.k = li[2];
			r.up.i = ui[0], r.up.j = ui[1], r.up.k = ui[2];
			r.position.x = parent->position.x + pi[0];
			r.position.y = parent->position.y + pi[1];
			r.position.z = parent->position.z + pi[2];
		}
	}
#undef AXIS
	r.scale = parent_scale * child_scale;
	*out = r;
}

/* a cutscene flag's place (its facing: yaw and pitch) */
static boolean flag_place(short flag_index, struct place *place)
{
	struct scenario *scenario = global_scenario_get();
	unsigned char const *flag;
	float yaw, pitch;

	if (flag_index < 0 || flag_index >= scenario->cutscene_flags.count)
		return FALSE;
	flag = (unsigned char const *)scenario->cutscene_flags.address + CUTSCENE_FLAG_SIZE * flag_index;
	memcpy(&place->position, flag + 0x24, sizeof(place->position));
	memcpy(&yaw, flag + 0x30, 4);
	memcpy(&pitch, flag + 0x34, 4);
	place->forward.i = cosf(yaw) * cosf(pitch), place->forward.j = sinf(yaw) * cosf(pitch), place->forward.k = sinf(pitch);
	place->left.i = -sinf(yaw), place->left.j = cosf(yaw), place->left.k = 0.0f;
	place->up.i = -cosf(yaw) * sinf(pitch), place->up.j = -sinf(yaw) * sinf(pitch), place->up.k = cosf(pitch);
	place->scale = 1.0f;
	return TRUE;
}

/* an object's place */
static boolean object_place(long object_index, struct place *place)
{
	struct object_datum *object = object_index != NONE ? object_try_and_get(object_index) : NULL;

	if (!object)
		return FALSE;
	object_get_origin(object_index, &place->position);
	place->forward = object->object.forward;
	place->up = object->object.up;
	place->left.i = place->up.j * place->forward.k - place->up.k * place->forward.j;
	place->left.j = place->up.k * place->forward.i - place->up.i * place->forward.k;
	place->left.k = place->up.i * place->forward.j - place->up.j * place->forward.i;
	place->scale = 1.0f;
	return TRUE;
}

static void track_free(struct track *track)
{
	free(track->frames);
	free(track->poses);
	free(track->sets);
	free(track->node_names);
	memset(track, 0, sizeof(*track));
}

/* a graph's (Halo 2's handle) animation named name, its root node's
places; FALSE if it is not there */
H2_ALIGN static boolean track_decode(long graph_handle, char const *name, struct track *track)
{
	struct h2_cache *cache = h2_scripts_cache();
	struct h2_cache_tag tag;
	long jmad, count, i, animation = NONE;
	unsigned long animations;
	struct h2_animation_pose *poses = NULL;
	unsigned char *sets = NULL;
	short node_count = 0, frame_count = 0, type = 0;

	memset(track, 0, sizeof(*track));
	if (!cache || !name || (jmad = h2_cache_tag_from_handle(cache, (unsigned long)graph_handle)) == NONE ||
		!h2_cache_tag_get(cache, jmad, &tag) || !h2_cache_block(cache, tag.address + JMAD_ANIMATIONS, JMAD_ANIMATION_SIZE, &count, &animations))
	{
		h2_cine.failed++;
		return FALSE;
	}
	for (i = 0; i < count && animation == NONE; i++)
	{
		char text[128];

		if (h2_cache_string(cache, h2_cache_read32(cache, animations + JMAD_ANIMATION_SIZE * i), text, sizeof(text)) && !strcmp(text, name))
			animation = i;
	}
	if (animation == NONE || !h2_animation_decode_raw(cache, jmad, animation, &poses, &sets, &node_count, &frame_count, &type) ||
		node_count < 1 || frame_count < 1)
	{
		platform_log("h2 cinematics: %s of %s cannot be played", name, h2_cache_tag_name(cache, jmad));
		free(poses);
		free(sets);
		h2_cine.failed++;
		return FALSE;
	}
	track->frames = malloc(sizeof(struct place) * (size_t)frame_count);
	if (track->frames)
	{
		for (i = 0; i < frame_count; i++)
		{
			struct h2_animation_pose const *pose = &poses[(long)node_count * i];

			place_from_quaternion(pose->rotation, pose->translation, &track->frames[i]);
			/* (its root's scale, HALO_H2_CINEMATIC_NO_SCALE: none) */
			if (pose->scale > 0.0001f && pose->scale < 10000.0f && fabsf(pose->scale - 1.0f) > 0.0001f &&
				!getenv("HALO_H2_CINEMATIC_NO_SCALE"))
			{
				track->frames[i].scale = pose->scale;
				track->scaled = TRUE;
			}
		}
		track->frame_count = frame_count;
	}
	/* (a graph of nodes: every node's poses kept, and the nodes' names) */
	if (node_count > 1 && (track->node_names = malloc(32 * (size_t)node_count)) != NULL)
	{
		unsigned long nodes;
		long node_block_count;

		track->poses = poses, poses = NULL;
		track->sets = sets, sets = NULL;
		track->node_count = node_count;
		/* (any node scaled: its matrices' scales the animation's) */
		for (i = 0; i < (long)node_count * frame_count && !track->scaled && !getenv("HALO_H2_CINEMATIC_NO_SCALE"); i++)
		{
			if ((track->sets[i % node_count] & 4) && fabsf(track->poses[i].scale - 1.0f) > 0.0001f)
				track->scaled = TRUE;
		}
		memset(track->node_names, 0, 32 * (size_t)node_count);
		if (h2_cache_block(cache, tag.address + JMAD_NODES, JMAD_NODE_SIZE, &node_block_count, &nodes))
		{
			for (i = 0; i < node_count && i < node_block_count; i++)
				h2_cache_string(cache, h2_cache_read32(cache, nodes + JMAD_NODE_SIZE * i), track->node_names[i], 32);
		}
	}
	free(poses);
	free(sets);
	h2_cine.decoded++;
	return track->frames != NULL;
}

static long track_frame(struct track const *track, long start, boolean loop)
{
	long frame = game_time_get() - start;

	if (frame < 0)
		frame = 0;
	if (loop && track->frame_count > 0)
		return frame % track->frame_count;
	return frame < track->frame_count ? frame : track->frame_count - 1;
}

/* ---------- public code */

void h2_cinematics_dispose(void)
{
	long i;

	track_free(&h2_cine.camera);
	for (i = 0; i < h2_cine.object_count; i++)
	{
		track_free(&h2_cine.objects[i].track);
		free(h2_cine.objects[i].node_map);
	}
	memset(&h2_cine, 0, sizeof(h2_cine));
}

/* (a checkpoint reverted to) the animations stopped */
void h2_cinematics_reset(void)
{
	long i;

	for (i = 0; i < h2_cine.object_count; i++)
	{
		track_free(&h2_cine.objects[i].track);
		free(h2_cine.objects[i].node_map);
	}
	h2_cine.object_count = 0;
	h2_cine.camera_active = FALSE;
}

/* camera_set_animation_relative (graph, animation, unit, flag): the camera
played relative to the flag (or the unit, or the world); its frames */
long h2_cinematics_camera_animation(long graph_handle, char const *name, long unit_index, short flag_index)
{
	struct track track;

	if (!track_decode(graph_handle, name, &track))
		return 0;
	track_free(&h2_cine.camera);
	h2_cine.camera = track;
	if (!flag_place(flag_index, &h2_cine.camera_anchor) && !object_place(unit_index, &h2_cine.camera_anchor))
	{
		memset(&h2_cine.camera_anchor, 0, sizeof(h2_cine.camera_anchor));
		h2_cine.camera_anchor.forward.i = h2_cine.camera_anchor.left.j = h2_cine.camera_anchor.up.k = 1.0f;
	}
	h2_cine.camera_start = game_time_get();
	h2_cine.camera_active = TRUE;
	if (getenv("HALO_H2_CINEMATIC_LOG"))
		platform_log("h2 cinematics: camera %s: anchor %.2f %.2f %.2f fwd %.2f %.2f %.2f, first frame %.2f %.2f %.2f fwd %.2f %.2f %.2f",
			name, h2_cine.camera_anchor.position.x, h2_cine.camera_anchor.position.y, h2_cine.camera_anchor.position.z,
			h2_cine.camera_anchor.forward.i, h2_cine.camera_anchor.forward.j, h2_cine.camera_anchor.forward.k,
			track.frames[0].position.x, track.frames[0].position.y, track.frames[0].position.z,
			track.frames[0].forward.i, track.frames[0].forward.j, track.frames[0].forward.k);
	return track.frame_count;
}

void h2_cinematics_camera_stop(void)
{
	h2_cine.camera_active = FALSE;
}

/* camera_set_field_of_view (degrees, ticks) */
void h2_cinematics_field_of_view(real degrees)
{
	h2_cine.field_of_view = degrees;
}

/* camera_time: the ticks the camera's animation has left; NONE when none
plays */
long h2_cinematics_camera_time(void)
{
	if (!h2_cine.camera_active)
		return NONE;
	return MAX(0, h2_cine.camera.frame_count - 1 - (game_time_get() - h2_cine.camera_start));
}

/* (camera_scripting.c) the camera's place now, while an animation plays */
boolean h2_cinematics_camera_frame(real_point3d *position, real_vector3d *forward, real_vector3d *up, real *field_of_view)
{
	struct place place;
	real degrees;

	if (!h2_cine.camera_active || !h2_cine.camera.frame_count)
		return FALSE;
	place_compose(&h2_cine.camera_anchor, &h2_cine.camera.frames[track_frame(&h2_cine.camera, h2_cine.camera_start, FALSE)], &place);
	*position = place.position;
	*forward = place.forward;
	*up = place.up;
	degrees = h2_cine.field_of_view > 1.0f ? h2_cine.field_of_view : 60.0f;
	if (degrees > 89.0f)
		degrees = 89.0f;
	*field_of_view = degrees * 3.14159265f / 180.0f;
	return valid_real_vector3d_axes2(forward, up) &&
		fabsf(position->x) < 5000.0f && fabsf(position->y) < 5000.0f && fabsf(position->z) < 5000.0f;
}

/* an object animated (custom_animation_relative, scenery_animation_start
and their kin): relative to anchor_object, or the flag, or where it is
now; its frames (0: none) */
long h2_cinematics_object_animation(long object_index, long graph_handle, char const *name, long anchor_object, short anchor_flag,
	boolean loop)
{
	struct object_animation *animation = NULL;
	long i;

	if (object_index == NONE || !object_try_and_get(object_index))
	{
		if (h2_cine.objects_missing++ < 16)
			platform_log("h2 cinematics: %s: its object is not there", name ? name : "?");
		return 0;
	}
	for (i = 0; i < h2_cine.object_count && !animation; i++)
	{
		if (h2_cine.objects[i].object_index == object_index)
			animation = &h2_cine.objects[i];
	}
	if (!animation)
	{
		if (h2_cine.object_count >= MAXIMUM_OBJECT_ANIMATIONS)
			return 0;
		animation = &h2_cine.objects[h2_cine.object_count++];
		memset(animation, 0, sizeof(*animation));
	}
	track_free(&animation->track);
	free(animation->node_map);
	animation->node_map = NULL;
	animation->node_map_count = 0;
	animation->object_index = object_index;
	if (!track_decode(graph_handle, name, &animation->track))
	{
		*animation = h2_cine.objects[--h2_cine.object_count];
		return 0;
	}
	if (anchor_flag == H2_CINEMATICS_CAMERA_ANCHOR && !object_try_and_get(anchor_object) && h2_cine.camera_active &&
		!getenv("HALO_H2_NO_CAMERA_ANCHOR"))
	{
		animation->anchor = h2_cine.camera_anchor;
		if (h2_cine.objects_missing++ < 16)
			platform_log("h2 cinematics: %s: its anchor object is not there, the camera's anchor instead", name ? name : "?");
	}
	else if (!object_place(anchor_object, &animation->anchor) && !flag_place(anchor_flag, &animation->anchor))
	{
		/* (where it is now, its first frame there) */
		struct place here, first = animation->track.frames[0];

		object_place(object_index, &here);
		/* (the anchor: here less the first frame's offset, its axes kept) */
		animation->anchor = here;
		animation->anchor.position.x -= here.forward.i * first.position.x + here.left.i * first.position.y + here.up.i * first.position.z;
		animation->anchor.position.y -= here.forward.j * first.position.x + here.left.j * first.position.y + here.up.j * first.position.z;
		animation->anchor.position.z -= here.forward.k * first.position.x + here.left.k * first.position.y + here.up.k * first.position.z;
	}
	animation->start_time = game_time_get();
	animation->loop = loop;
	animation->in_place = h2_cine.test_in_place;
	if (h2_cine.test_in_place)
		animation->anchor.position.z += 0.65f;
	/* (its model's nodes found in the animation by name) */
	if (animation->track.node_count > 1)
	{
		struct object_datum *object = object_get(object_index);
		struct object_definition *definition = object_definition_get(object->definition_index);

		if (definition->object.model.index != NONE)
		{
			struct model *model = model_definition_get(definition->object.model.index);
			short n, k, found = 0;

			animation->node_map = malloc(sizeof(short) * (size_t)(model->nodes.count > 0 ? model->nodes.count : 1));
			for (n = 0; animation->node_map && n < model->nodes.count; n++)
			{
				struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, n, struct model_node);

				animation->node_map[n] = NONE;
				for (k = 0; k < animation->track.node_count; k++)
				{
					if (!strncmp(node->name, animation->track.node_names[k], 31))
					{
						animation->node_map[n] = k;
						found++;
						break;
					}
				}
			}
			animation->node_map_count = animation->node_map ? model->nodes.count : 0;
			/* (a model the animation names none of the nodes of - this
			engine's stand-in for it - is moved whole) */
			if (found < 2)
			{
				free(animation->node_map);
				animation->node_map = NULL;
				animation->node_map_count = 0;
			}
			if (getenv("HALO_H2_CINEMATIC_LOG"))
				platform_log("h2 cinematics: %s: %d of its model's %d nodes in the animation's %d", name, found, (int)model->nodes.count,
					(int)animation->track.node_count);
			if (getenv("HALO_H2_CINEMATIC_LOG") && animation->node_map)
			{
				for (n = 0; n < model->nodes.count && n < 8; n++)
				{
					struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, n, struct model_node);
					short m = animation->node_map[n];
					struct h2_animation_pose const *pose = m != NONE ? &animation->track.poses[m] : NULL;

					platform_log("h2 cinematics: node %d %s parent %d: model %.3f %.3f %.3f q %.3f %.3f %.3f %.3f | animation %.3f %.3f %.3f q %.3f %.3f %.3f %.3f sets %d",
						n, node->name, node->parent_node_index, node->default_translation.x, node->default_translation.y, node->default_translation.z,
						node->default_rotation.v.i, node->default_rotation.v.j, node->default_rotation.v.k, node->default_rotation.w,
						pose ? pose->translation[0] : 0.0f, pose ? pose->translation[1] : 0.0f, pose ? pose->translation[2] : 0.0f,
						pose ? pose->rotation[0] : 0.0f, pose ? pose->rotation[1] : 0.0f, pose ? pose->rotation[2] : 0.0f, pose ? pose->rotation[3] : 0.0f,
						m != NONE ? animation->track.sets[m] : -1);
				}
			}
		}
	}
	if (getenv("HALO_H2_CINEMATIC_LOG"))
	{
		struct place here;

		object_place(object_index, &here);
		platform_log("h2 cinematics: object %s: at %.2f %.2f %.2f; anchor %.2f %.2f %.2f fwd %.2f %.2f %.2f, first frame %.2f %.2f %.2f",
			name, here.position.x, here.position.y, here.position.z, animation->anchor.position.x, animation->anchor.position.y,
			animation->anchor.position.z, animation->anchor.forward.i, animation->anchor.forward.j, animation->anchor.forward.k,
			animation->track.frames[0].position.x, animation->track.frames[0].position.y, animation->track.frames[0].position.z);
	}
	return animation->track.frame_count;
}

/* the ticks an object's animation has left (NONE: none plays) */
long h2_cinematics_object_time(long object_index)
{
	long i;

	for (i = 0; i < h2_cine.object_count; i++)
	{
		struct object_animation const *a = &h2_cine.objects[i];

		if (a->object_index == object_index)
			return a->loop ? 0 : MAX(0, a->track.frame_count - 1 - (game_time_get() - a->start_time));
	}
	return NONE;
}

/* an object's animation stopped (unit_stop_custom_animation, a deleted
object) */
void h2_cinematics_object_stop(long object_index)
{
	long i;

	for (i = 0; i < h2_cine.object_count; i++)
	{
		if (h2_cine.objects[i].object_index == object_index)
		{
			track_free(&h2_cine.objects[i].track);
			free(h2_cine.objects[i].node_map);
			h2_cine.objects[i] = h2_cine.objects[--h2_cine.object_count];
			return;
		}
	}
}

/* (h2_scripts_update, each tick) the animated objects moved; those done
or gone let go */
void h2_cinematics_update(void)
{
	long i;

	/* (a test: HALO_H2_CINEMATIC_TEST="<graph tag>|<animation>" plays it,
	looped, on the first player's unit where it stands) */
	{
		static long tested_time = NONE;
		char const *test = getenv("HALO_H2_CINEMATIC_TEST");
		struct h2_cache *cache = h2_scripts_cache();

		/* (again after a checkpoint is reverted to) */
		if (tested_time != NONE && game_time_get() < tested_time)
			tested_time = NONE;
		if (test && cache && tested_time == NONE)
		{
			long player_index = data_next_index(player_data, NONE);
			long unit = player_index != NONE ? player_get(player_index)->unit_index : NONE;
			char graph[256], *bar;

			snprintf(graph, sizeof(graph), "%s", test);
			bar = strchr(graph, '|');
			if (unit != NONE && bar && game_time_get() > (getenv("HALO_H2_CINEMATIC_TEST_TICK") ? atol(getenv("HALO_H2_CINEMATIC_TEST_TICK")) : 150))
			{
				struct h2_cache_tag tag;
				long jmad;

				*bar = 0;
				jmad = h2_cache_tag_find(cache, 'jmad', graph);
				tested_time = game_time_get();
				/* (HALO_H2_CINEMATIC_TEST_BIPED=marine: on one of the level's
				Halo 2 bipeds made there, three units in front of the player) */
				if (getenv("HALO_H2_CINEMATIC_TEST_BIPED"))
				{
					char biped_name[128];
					long definition;

					snprintf(biped_name, sizeof(biped_name), "h2\\characters\\%s_mp\\%s_mp", getenv("HALO_H2_CINEMATIC_TEST_BIPED"),
						getenv("HALO_H2_CINEMATIC_TEST_BIPED"));
					definition = tag_loaded('bipd', biped_name);
					if (definition != NONE)
					{
						struct object_placement_data data;
						struct object_datum *player_unit = object_get(unit);

						object_placement_data_new(&data, definition, NONE);
						object_get_origin(unit, &data.position);
						data.position.x += (getenv("HALO_H2_CINEMATIC_TEST_DISTANCE") ? (real)atof(getenv("HALO_H2_CINEMATIC_TEST_DISTANCE")) : 3.0f) * player_unit->object.forward.i;
						data.position.y += (getenv("HALO_H2_CINEMATIC_TEST_DISTANCE") ? (real)atof(getenv("HALO_H2_CINEMATIC_TEST_DISTANCE")) : 3.0f) * player_unit->object.forward.j;
						data.forward.i = -player_unit->object.forward.i, data.forward.j = -player_unit->object.forward.j, data.forward.k = 0.0f;
						unit = object_new(&data);
						platform_log("h2 cinematics: test biped %s made: %08lX", biped_name, (unsigned long)unit);
					}
					else
						platform_log("h2 cinematics: test biped %s: not in the level", biped_name);
				}
				h2_cine.test_in_place = getenv("HALO_H2_CINEMATIC_TEST_IN_PLACE") != NULL;
				if (unit != NONE && jmad != NONE && h2_cache_tag_get(cache, jmad, &tag))
					platform_log("h2 cinematics: test %s %s: %ld frames", graph, bar + 1,
						h2_cinematics_object_animation(unit, (long)tag.handle, bar + 1, NONE, NONE, TRUE));
			}
		}
	}

	for (i = 0; i < h2_cine.object_count;)
	{
		struct object_animation *a = &h2_cine.objects[i];
		struct place place;
		long elapsed = game_time_get() - a->start_time;

		if (!object_try_and_get(a->object_index) || (!a->loop && elapsed > a->track.frame_count + 30))
		{
			track_free(&a->track);
			free(a->node_map);
			*a = h2_cine.objects[--h2_cine.object_count];
			continue;
		}
		place_compose(&a->anchor, &a->track.frames[a->in_place ? 0 : track_frame(&a->track, a->start_time, a->loop)], &place);
		if (valid_real_vector3d_axes2(&place.forward, &place.up) && fabsf(place.position.x) < 5000.0f &&
			fabsf(place.position.y) < 5000.0f && fabsf(place.position.z) < 5000.0f)
		{
			/* (an object attached to another - 05a's Regret hologram on its
			projector - keeps its place in its parent node's space: the world
			place written there was transformed again, thousands of units
			off, and halted object_compute_node_matrices) */
			struct object_datum *object = object_get(a->object_index);

			if (object->object.parent_object_index != NONE)
			{
				real_matrix4x3 inverse;
				struct place world = place;

				matrix4x3_inverse(object_get_node_matrix(object->object.parent_object_index, object->object.parent_node_index),
					&inverse);
				matrix4x3_transform_point(&inverse, &world.position, &place.position);
				matrix4x3_transform_normal(&inverse, &world.forward, &place.forward);
				matrix4x3_transform_normal(&inverse, &world.up, &place.up);
				/* (made orthonormal again: the parent's matrix's rounding and
				scale left them a little off, and the node matrices' check is
				strict) */
				normalize3d(&place.forward);
				{
					real along = dot_product3d(&place.up, &place.forward);

					place.up.i -= along * place.forward.i;
					place.up.j -= along * place.forward.j;
					place.up.k -= along * place.forward.k;
				}
				normalize3d(&place.up);
			}
			object_set_position(a->object_index, &place.position, &place.forward, &place.up);
			/* (its scale the animation's: Halo 2's cinematic sets are models
			shrunk by their animations - x01's ships and matte paintings;
			drawn whole size, the camera stood inside them) */
			if (a->track.scaled)
				object_get(a->object_index)->object.scale = place.scale;
		}
		i++;
	}
}

/* (objects.c, object_compute_node_matrices) an animated object's nodes
posed as its animation poses them at the frame now: each the animation's
node of its name (its rotation and translation where the animation sets
them, else the model's default), under its parent, the root under the
anchor */
void h2_cinematics_node_matrices(long object_index, real_matrix4x3 *matrices, short matrix_count)
{
	struct object_animation const *a = NULL;
	struct object_datum *object;
	struct model *model;
	struct place world[MAXIMUM_NODES_PER_MODEL];
	boolean done[MAXIMUM_NODES_PER_MODEL];
	long i, frame, pass;
	short count;

	for (i = 0; i < h2_cine.object_count && !a; i++)
	{
		if (h2_cine.objects[i].object_index == object_index && h2_cine.objects[i].node_map)
			a = &h2_cine.objects[i];
	}
	if (!a || !(object = object_try_and_get(object_index)) ||
		object_definition_get(object->definition_index)->object.model.index == NONE)
	{
		return;
	}
	model = model_definition_get(object_definition_get(object->definition_index)->object.model.index);
	count = (short)MIN(MIN(model->nodes.count, a->node_map_count), MIN(matrix_count, MAXIMUM_NODES_PER_MODEL));
	frame = track_frame(&a->track, a->start_time, a->loop);
	memset(done, 0, sizeof(done));
	/* (parents first: a pass for each depth, the models' parents before
	their children as a rule) */
	for (pass = 0; pass < count; pass++)
	{
		boolean all = TRUE;

		for (i = 0; i < count; i++)
		{
			struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, i, struct model_node);
			short k = a->node_map[i], parent = node->parent_node_index;
			float rotation[4], translation[3], scale = 1.0f;
			struct place local;

			if (done[i])
				continue;
			if (parent >= 0 && parent < count && !done[parent])
			{
				all = FALSE;
				continue;
			}
			/* (the model's defaults are this engine's quaternions: Halo 2's
			conjugated) */
			rotation[0] = -node->default_rotation.v.i, rotation[1] = -node->default_rotation.v.j;
			rotation[2] = -node->default_rotation.v.k, rotation[3] = node->default_rotation.w;
			translation[0] = node->default_translation.x, translation[1] = node->default_translation.y;
			translation[2] = node->default_translation.z;
			/* (the root, when the animation has no node of its name: the
			animation's root) */
			if (k == NONE && (parent < 0 || parent >= count))
				k = 0;
			if (getenv("HALO_H2_CINEMATIC_TEST_DEFAULTS") && parent >= 0 && parent < count)
				k = NONE;
			if (k != NONE && k < a->track.node_count)
			{
				struct h2_animation_pose const *pose = &a->track.poses[(long)a->track.node_count * frame + k];

				if (a->track.sets[k] & 1)
					memcpy(rotation, pose->rotation, sizeof(rotation));
				if (a->track.sets[k] & 2)
					memcpy(translation, (a->in_place && k == 0 ? &a->track.poses[k] : pose)->translation, sizeof(translation));
				if ((a->track.sets[k] & 4) && pose->scale > 0.001f && pose->scale < 100.0f && !getenv("HALO_H2_CINEMATIC_NO_SCALE"))
					scale = pose->scale;
			}
			place_from_quaternion(rotation, translation, &local);
			local.scale = scale;
			place_compose(parent >= 0 && parent < count ? &world[parent] : &a->anchor, &local, &world[i]);
			done[i] = TRUE;
		}
		if (all)
			break;
	}
	if (getenv("HALO_H2_CINEMATIC_LOG") && frame % 30 == 0 && count > 0)
	{
		float change = 0.0f;
		long n, c;

		for (n = 0; n < a->track.node_count; n++)
			for (c = 0; c < 4; c++)
				change += fabsf(a->track.poses[(long)a->track.node_count * frame + n].rotation[c] - a->track.poses[n].rotation[c]);
		platform_log("h2 cinematics: frame %ld rotation change from frame 0: %.3f (sets %d %d %d)", frame, change,
			a->track.sets[0], a->track.sets[1], a->track.sets[a->track.node_count / 2]);
	}
	if (getenv("HALO_H2_CINEMATIC_LOG") && frame % 30 == 0 && count > 0)
	{
		real_point3d origin;

		object_get_origin(object_index, &origin);
		platform_log("h2 cinematics: posed %08lX (vitality %.2f damage flags %04X flags %08lX) frame %ld: node 0 %.2f %.2f %.2f (%s), node %d %.2f %.2f %.2f; object at %.2f %.2f %.2f",
			(unsigned long)object_index, object->object.body_vitality, (unsigned)object->object.damage_flags, (unsigned long)object->object.flags,
			frame, world[0].position.x, world[0].position.y, world[0].position.z,
			TAG_BLOCK_GET_ELEMENT(&model->nodes, 0, struct model_node)->name, count - 1, world[count - 1].position.x,
			world[count - 1].position.y, world[count - 1].position.z, origin.x, origin.y, origin.z);
	}
	if (getenv("HALO_H2_CINEMATIC_LOG") && frame % 60 == 1)
	{
		for (i = 0; i < count && i < 6; i++)
		{
			/* (this engine's own, relative to its node 0; ours, relative to ours) */
			real_matrix4x3 const *m0 = &matrices[0], *m = &matrices[i];
			real dx = m->position.x - m0->position.x, dy = m->position.y - m0->position.y, dz = m->position.z - m0->position.z;
			real ex = world[i].position.x - world[0].position.x, ey = world[i].position.y - world[0].position.y, ez = world[i].position.z - world[0].position.z;

			platform_log("h2 cinematics: compare node %ld: engine fwd %.2f %.2f %.2f up %.2f %.2f %.2f off %.3f %.3f %.3f | ours fwd %.2f %.2f %.2f up %.2f %.2f %.2f off %.3f %.3f %.3f",
				i, m->forward.i, m->forward.j, m->forward.k, m->up.i, m->up.j, m->up.k, dx, dy, dz,
				world[i].forward.i, world[i].forward.j, world[i].forward.k, world[i].up.i, world[i].up.j, world[i].up.k, ex, ey, ez);
		}
	}
	for (i = 0; i < count; i++)
	{
		if (!done[i] || !valid_real_vector3d_axes2(&world[i].forward, &world[i].up))
			continue;
		matrices[i].scale = world[i].scale > 0.0f ? world[i].scale : 1.0f;
		matrices[i].forward = world[i].forward;
		matrices[i].left = world[i].left;
		matrices[i].up = world[i].up;
		matrices[i].position = world[i].position;
	}
}

/* the counts: animations decoded, not found */
void h2_cinematics_counts(long *decoded, long *failed, long *objects_missing)
{
	*decoded = h2_cine.decoded;
	*failed = h2_cine.failed;
	*objects_missing = h2_cine.objects_missing;
}
