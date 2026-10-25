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

/* a place: a point and its axes */
struct place
{
	real_point3d position;
	real_vector3d forward;
	real_vector3d left;
	real_vector3d up;
};

/* an animation's root node, a place a frame (relative to its anchor) */
struct track
{
	struct place *frames;
	short frame_count;
};

struct object_animation
{
	long object_index;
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
}

/* child (relative to parent) made absolute */
static void place_compose(struct place const *parent, struct place const *child, struct place *out)
{
	struct place r;

#define AXIS(v) \
	{ parent->forward.i * (v).i + parent->left.i * (v).j + parent->up.i * (v).k, \
	  parent->forward.j * (v).i + parent->left.j * (v).j + parent->up.j * (v).k, \
	  parent->forward.k * (v).i + parent->left.k * (v).j + parent->up.k * (v).k }
	{
		real_vector3d f = child->forward, l = child->left, u = child->up;
		real_vector3d p;

		p.i = child->position.x, p.j = child->position.y, p.k = child->position.z;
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
	return TRUE;
}

static void track_free(struct track *track)
{
	free(track->frames);
	track->frames = NULL;
	track->frame_count = 0;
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
		}
		track->frame_count = frame_count;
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
		track_free(&h2_cine.objects[i].track);
	memset(&h2_cine, 0, sizeof(h2_cine));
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
	animation->object_index = object_index;
	if (!track_decode(graph_handle, name, &animation->track))
	{
		*animation = h2_cine.objects[--h2_cine.object_count];
		return 0;
	}
	if (!object_place(anchor_object, &animation->anchor) && !flag_place(anchor_flag, &animation->anchor))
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

	for (i = 0; i < h2_cine.object_count;)
	{
		struct object_animation *a = &h2_cine.objects[i];
		struct place place;
		long elapsed = game_time_get() - a->start_time;

		if (!object_try_and_get(a->object_index) || (!a->loop && elapsed > a->track.frame_count + 30))
		{
			track_free(&a->track);
			*a = h2_cine.objects[--h2_cine.object_count];
			continue;
		}
		place_compose(&a->anchor, &a->track.frames[track_frame(&a->track, a->start_time, a->loop)], &place);
		if (valid_real_vector3d_axes2(&place.forward, &place.up) && fabsf(place.position.x) < 5000.0f &&
			fabsf(place.position.y) < 5000.0f && fabsf(place.position.z) < 5000.0f)
		{
			object_set_position(a->object_index, &place.position, &place.forward, &place.up);
		}
		i++;
	}
}

/* the counts: animations decoded, not found */
void h2_cinematics_counts(long *decoded, long *failed, long *objects_missing)
{
	*decoded = h2_cine.decoded;
	*failed = h2_cine.failed;
	*objects_missing = h2_cine.objects_missing;
}
