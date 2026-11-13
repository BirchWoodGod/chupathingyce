/*
PARTICLES.C

symbols in this file:
0008FAF0 0030:
	_particles_initialize (0000)
0008FB20 0010:
	_particles_initialize_for_new_map (0000)
0008FB30 0010:
	_particles_dispose_from_old_map (0000)
0008FB40 0020:
	_particles_dispose (0000)
0008FB60 0020:
	_particle_delete (0000)
0008FB80 0070:
	_particles_stop_on_first_person_weapon (0000)
0008FBF0 0010:
	_particles_disconnect_from_structure_bsp (0000)
0008FC00 00d0:
	_particles_reconnect_to_structure_bsp (0000)
0008FCD0 0010:
	_new_particle_is_visible (0000)
0008FCE0 0040:
	_particle_get_radius (0000)
0008FD20 0060:
	_valid_real_point3d (0000)
0008FD80 0060:
	_valid_real_argb_color (0000)
0008FDE0 0150:
	_particle_effect_new (0000)
0008FF30 0050:
	_particle_die (0000)
0008FF80 0180:
	_particle_next_sequence (0000)
00090100 00d0:
	_particle_next_frame (0000)
000901D0 00d0:
	_particle_update_frame_time (0000)
000902A0 03a0:
	_particle_update_physics (0000)
00090640 05a0:
	_particle_new (0000)
00090BE0 0120:
	_particles_update (0000)
0025A8F0 0008:
	??_C@_07GFBFDLBM@gravity?$AA@ (0000)
0025A8F8 0008:
	_particle_collision_effect_scale_bounds (0000)
0025A900 0011:
	??_C@_0BB@HHDONMHD@particles_update?$AA@ (0000)
0025A914 0023:
	??_C@_0CD@JPDMOBBK@couldn?8t?5allocate?5particle?5globa@ (0000)
0025A938 0023:
	??_C@_0CD@IKBENHKF@c?3?2halo?2SOURCE?2effects?2particles@ (0000)
0025A95C 0009:
	??_C@_08HIJBMAOA@?$CGdiffuse?$AA@ (0000)
0025A968 0007:
	??_C@_06IOIMBPOK@?$CGlight?$AA@ (0000)
0025A970 0031:
	??_C@_0DB@EEHLCDHM@?$CFs?3?5assert_valid_real_argb_color@ (0000)
0025A9A4 000d:
	??_C@_0N@MNPLGION@?$CGdata?9?$DOcolor?$AA@ (0000)
0025A9B4 002a:
	??_C@_0CK@EAOMHCPC@?$CFs?3?5assert_valid_real_point3d?$CI?$CFf@ (0000)
0025A9E0 0010:
	??_C@_0BA@IFGIHPJG@?$CGdata?9?$DOposition?$AA@ (0000)
0025A9F0 002b:
	??_C@_0CL@HMPNAHGK@?$CFs?3?5assert_valid_real_vector2d?$CI?$CF@ (0000)
0025AA1C 0010:
	??_C@_0BA@OHENJGHL@?$CGdata?9?$DOvelocity?$AA@ (0000)
002DD7A0 0600:
	_particles_update_section (0000)
*/

/* ---------- headers */

#include "effects/particles.h"

#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cseries/errors.h"
#include "cseries/profile.h"
#include "effects/effect_definitions.h"
#include "effects/effects.h"
#include "effects/material_effects.h"
#include "game/players.h"
#include "interface/first_person_weapons.h"
#include "memory/data.h"
#include "objects/object_lights.h"
#include "objects/objects.h"
#include "physics/point_physics.h"
#include "render/render.h"
#include "saved games/game_state.h"
#include "scenario/scenario.h"
#include "sound/game_sound.h"
#include "sound/sound_definitions.h"
#ifdef HALO_LINUX
#include "particle_budget.h"
#include <stdlib.h>
#include <string.h>
#include "h2_particle_styles.h"
#include "point_leaf_cache.h"
/* (HALO_ENV_ONCE: the diagnostics' switches read once a settings change - getenv walked
the whole environment for every particle refused, on the tick) */
#include "render_epoch.h"
#ifdef HALO_LINUX
#include "../../port/linux/game/h2_rules.h" /* (perf/ce-floor-2) h2_rules_level_fast */
#endif
#endif

/* ---------- constants */

enum
{
	MAXIMUM_PARTICLE_UNRENDERED_FRAME_COUNT = 15,
	NUMBER_OF_PARTICLE_EFFECT_MARKERS = 2
};

#define PARTICLE_SHARED_LIFESPAN 0.7f

enum particle_effect_markers
{
	_particle_effect_velocity_marker = 0,
	_particle_effect_gravity_marker
};

enum material_effect_event
{
	_material_effect_impact = 8
};

enum particle_collision_scale_bounds
{
	_particle_collision_scale_upper_bound = 0,
	_particle_collision_scale_lower_bound
};

enum particle_definition_flags
{
	_particle_definition_can_animate_backwards_bit = 0,
	_particle_definition_animation_stops_at_rest_bit,
	_particle_definition_animation_starts_on_random_frame_bit,
	_particle_definition_animate_once_per_frame_bit,
	_particle_definition_dies_at_rest_bit,
	_particle_definition_dies_on_contact_with_structure_bit,
	_particle_definition_tint_from_diffuse_texture_bit,
	_particle_definition_dies_on_contact_with_water_bit,
	_particle_definition_dies_on_contact_with_air_bit,
	_particle_definition_self_illuminated_bit,
	_particle_definition_random_horizontal_mirroring_bit,
	_particle_definition_random_vertical_mirroring_bit,
	NUMBER_OF_PARTICLE_DEFINITION_FLAGS
};

enum particle_states
{
	_particle_state_next_sequence_initial = 0,
	_particle_state_next_sequence_looping,
	_particle_state_still_looping,
	_particle_state_next_sequence_final,
	NUMBER_OF_PARTICLE_STATES
};

/* ---------- macros */

#define match_assert_valid_real_argb_color(file, line, color)		\
match_vassert(																\
	file,																\
	line,																\
	valid_real_argb_color(color),									\
	csprintf(															\
		temporary,														\
		"%s: assert_valid_real_argb_color(%f, %f, %f, %f)",			\
		#color, (*color).alpha,											\
		(*color).rgb.red, (*color).rgb.green, (*color).rgb.blue		\
	)																	\
)

#define match_assert_valid_real_rgb_color(file, line, rgb)			\
match_vassert(																\
	file,																\
	line,																\
	valid_real_rgb_color(rgb),										\
	csprintf(															\
		temporary,														\
		"%s: assert_valid_real_rgb_color(%f, %f, %f)",					\
		#rgb, (*rgb).red, (*rgb).green, (*rgb).blue					\
	)																	\
)

/* ---------- structures */

/* ---------- prototypes */

static boolean new_particle_is_visible(
	struct particle_definition const *definition,
	struct location const *location,
	real_point3d const *position,
	real radius);
static void particle_effect_new(
	struct particle_datum *particle,
	unsigned long group_tag,
	long effect_index,
	real scale);
static void particle_die(
	long particle_index);
static boolean particle_next_sequence(
	long particle_index);
static boolean particle_next_frame(
	long particle_index);
static boolean particle_update_frame_time(
	long particle_index,
	real dt);
static boolean particle_update_physics(
	long particle_index,
	real dt);
#ifdef HALO_LINUX
static void particle_h2_children(
	long particle_index,
	real dt);
#endif

/* ---------- globals */

// {upper, lower} bounds of the collision speed that scales a particle collision effect
real const particle_collision_effect_scale_bounds[2] = {1.5f, 0.5f};

static struct profile_section particles_update_section = {"particles_update", NONE, TRUE};
#ifdef HALO_LINUX
/* A frame was a tick on the Xbox. The native builds draw several frames per
tick (port/linux/game/render_interpolation.c), so what counted frames counts
30 Hz ticks of game time instead: particles that animate once a frame step
once a tick, and a particle is deleted once it has gone unrendered for
MAXIMUM_PARTICLE_UNRENDERED_FRAME_COUNT ticks, the frame index drawn at each
of the last ones kept here. */
static real particles_leftover_ticks = 0.f;
static long particles_update_ticks = 0;
static long particles_tick_frame_indices[MAXIMUM_PARTICLE_UNRENDERED_FRAME_COUNT + 1];
static long particles_tick_frame_head = 0;
#endif

#ifdef HALO_LINUX
/* (port) set while the menus' scene makes particles of its own (the
flaming helmet on CUSTOMIZATION's Spartan, port/linux/game/flaming_helmet.c):
the main menu has no player, so no player's potentially visible set, and
every new particle would be refused as unseen; the scene's camera draws
what it sees (render_location_visible) */
boolean particles_new_ignore_players_pvs = FALSE;

/* (port) set by effects.c while an effect makes a particle of its own (not
one attached to an object): where the effect's location is, in the world.
On a Halo 2 level a particle whose own point lies in solid ground - an
explosion's emitter offset along the grenade's forward, which points into
the ground as often as not (Halo 2's own detonation faces the projectile's
tumbling forward too) - takes that location's cell instead of not being
made: Halo 2's particles belong to their system, placed at the effect's
location, and are drawn wherever their points are. Refused, the frag's
fireball, flash and smoke all went missing as the grenade lay, the light
and the scorch alone left (insider.5 tester) */
real_point3d const *particle_new_effect_point = NULL;
#endif

static char const *particle_effect_marker_names[NUMBER_OF_PARTICLE_EFFECT_MARKERS] =
{
	"velocity",
	"gravity"
};

/* ---------- public code */

#ifdef HALO_LINUX
/* (tick_hash.c, HALO_TICK_HASH_MASK_FRAMES) each live particle's
last_rendered_frame_index made its distance from render.frame_index for the
hash, or put back: the game only ever compares the two (particles_update),
and the frames a run drew before the game began - the menus' and the
loading's, more or fewer with the machine's load - shift every one alike */
int halo_tick_hash_particle_frames_zero;

int halo_tick_hash_particle_frames(long *saved, int maximum, int restore)
{
	short absolute_index;
	int count = 0;

	if (!particle_data || !particle_data->valid)
		return 0;
	for (absolute_index = 0;
		absolute_index < (halo_tick_hash_particle_frames_zero ? particle_data->maximum_count : particle_data->count) &&
			count < maximum;
		absolute_index++)
	{
		struct particle_datum *particle = (struct particle_datum *)
			((char *)particle_data->data + particle_data->size * absolute_index);

		/* (zeroed: the free slots' too - a particle deleted keeps the field,
		and the frame it was last drawn in differs between runs) */
		if (!particle->header.identifier && !halo_tick_hash_particle_frames_zero)
			continue;
		if (restore)
			particle->last_rendered_frame_index = saved[count++];
		else
		{
			saved[count++] = particle->last_rendered_frame_index;
			particle->last_rendered_frame_index = halo_tick_hash_particle_frames_zero ? 0 :
				render.frame_index - particle->last_rendered_frame_index;
		}
	}
	return count;
}

void platform_log(const char *format, ...);

/* (main.c's @particles) the live particles counted by their tag, logged:
the most numerous first, at most 12 tags */
void halo_particles_census(void)
{
	long definitions[64], counts[64], radii_x100[64];
	short tags = 0, absolute_index, k;
	long total = 0;

	if (!particle_data || !particle_data->valid)
		return;
	for (absolute_index = 0; absolute_index < particle_data->count; absolute_index++)
	{
		struct particle_datum *particle = (struct particle_datum *)
			((char *)particle_data->data + particle_data->size * absolute_index);

		if (!particle->header.identifier)
			continue;
		total++;
		for (k = 0; k < tags && definitions[k] != particle->definition_index; k++)
			;
		if (k == tags && tags < 64)
		{
			definitions[tags] = particle->definition_index;
			counts[tags] = 0;
			radii_x100[tags++] = 0;
		}
		if (k < tags)
		{
			counts[k]++;
			if ((long)(particle->radius * 100.0f) > radii_x100[k])
				radii_x100[k] = (long)(particle->radius * 100.0f);
		}
	}
	platform_log("particles: %ld live, %d tags", total, (int)tags);
	for (k = 0; k < 12 && k < tags; k++)
	{
		short best = k, n;
		long swap;

		for (n = k + 1; n < tags; n++)
		{
			if (counts[n] > counts[best])
				best = n;
		}
		swap = counts[k], counts[k] = counts[best], counts[best] = swap;
		swap = definitions[k], definitions[k] = definitions[best], definitions[best] = swap;
		swap = radii_x100[k], radii_x100[k] = radii_x100[best], radii_x100[best] = swap;
		platform_log("particles:   %ld x %s (radius up to %.2f)", counts[k], tag_get_name(definitions[k]), radii_x100[k] / 100.0);
	}
}
#endif

void particles_initialize(
	void)
{
#ifdef HALO_LINUX
	/* the native builds' larger particle pool (halo_port_capacity.h);
	render_particles sizes its unchecked list of visible particles by the same
	value */
	particle_data = game_state_data_new("particle", HALO_PORT_MAXIMUM_PARTICLES, 0x70);
	/* (the Xbox's 1024 in a local game) */
	halo_data_set_local_limit(particle_data, 1024);
#else
	particle_data = game_state_data_new("particle", 1024, 0x70);
#endif
	if (!particle_data)
		error(_error_immediate, "couldn't allocate particle globals");

	return;
}

void particles_initialize_for_new_map(
	void)
{
	data_make_valid(particle_data);

	return;
}

void particles_dispose_from_old_map(
	void)
{
	data_make_invalid(particle_data);

	return;
}

void particles_dispose(
	void)
{
	if (particle_data)
		particle_data = NULL;

	return;
}

void particle_delete(
	long particle_index)
{
	datum_delete(particle_data, particle_index);

	return;
}

void particles_stop_on_first_person_weapon(
	short local_player_index)
{
	long particle_index;

	for (particle_index = data_next_index(particle_data, NONE);
		particle_index != NONE;
		particle_index = data_next_index(particle_data, particle_index))
	{
		struct particle_datum *particle = particle_get(particle_index);

		if (particle->local_player_index == local_player_index &&
			TEST_FLAG(particle->flags, _particle_datum_attached_to_local_player_bit) &&
			particle->object_index != NONE)
		{
			datum_delete(particle_data, particle_index);
		}
	}

	return;
}

void particles_disconnect_from_structure_bsp(
	void)
{
	return;
}

void particles_reconnect_to_structure_bsp(
	void)
{
	long particle_index;

	for (particle_index = data_next_index(particle_data, NONE);
		particle_index != NONE;
		particle_index = data_next_index(particle_data, particle_index))
	{
		struct particle_datum *particle = particle_get(particle_index);
		real_point3d const *position;

		if (particle->object_index == NONE)
		{
			position = &particle->position;
		}
		else if (TEST_FLAG(particle->flags, _particle_datum_attached_to_local_player_bit))
		{
			position = &first_person_weapon_get_node_matrix(
				particle->local_player_index,
				particle->node_index)->position;
		}
		else if (object_try_and_get(particle->object_index))
		{
			position = &object_get_node_matrix(
				particle->object_index,
				particle->node_index)->position;
		}
		else
		{
			position = NULL;
		}

		if (!position)
		{
			particle_delete(particle_index);
		}
		else
		{
			scenario_location_from_point(&particle->location, position);
			if (particle->location.cluster_index == NONE)
			{
				particle_delete(particle_index);
			}
		}
	}

	return;
}

static boolean new_particle_is_visible(
	struct particle_definition const *definition,
	struct location const *location,
	real_point3d const *position,
	real radius)
{
	if (scenario_location_potentially_visible_local(location))
		return TRUE;

	return FALSE;
}

real particle_get_radius(
	long particle_index)
{
	struct particle_datum *particle = particle_get(particle_index);
	struct particle_definition *definition = particle_definition_get(particle->definition_index);

	return ((definition->radius_upper_bound - definition->radius_lower_bound) *
			(particle->age / particle->lifespan) + definition->radius_lower_bound) *
		particle->radius;
}

boolean valid_real_argb_color(
	real_argb_color const *color)
{
	return valid_real(color->alpha) &&
		color->alpha >= 0.0f &&
		color->alpha <= 1.0f &&
		valid_real_rgb_color(&color->rgb);
}

static void particle_effect_new(
	struct particle_datum *particle,
	unsigned long group_tag,
	long effect_index,
	real scale)
{
	real_vector3d velocity;

	velocity.i = particle->translational_velocity.i * (1.0f / TICKS_PER_SECOND);
	velocity.j = particle->translational_velocity.j * (1.0f / TICKS_PER_SECOND);
	velocity.k = particle->translational_velocity.k * (1.0f / TICKS_PER_SECOND);

	if (group_tag == EFFECT_DEFINITION_TAG)
	{
		real_point3d marker_points[NUMBER_OF_PARTICLE_EFFECT_MARKERS];
		real_vector3d marker_forwards[NUMBER_OF_PARTICLE_EFFECT_MARKERS];

		marker_points[_particle_effect_gravity_marker] = particle->position;
		marker_points[_particle_effect_velocity_marker] = particle->position;
		marker_forwards[_particle_effect_velocity_marker] = particle->direction;
		marker_forwards[_particle_effect_gravity_marker] = *global_down3d;

		normalize3d(&marker_forwards[_particle_effect_velocity_marker]);

		effect_new_unattached_from_markers(
			effect_index,
			NONE,
			&velocity,
			NUMBER_OF_PARTICLE_EFFECT_MARKERS,
			particle_effect_marker_names,
			marker_points,
			marker_forwards,
			scale,
			0.0f,
			NULL,
			NULL,
			FALSE);
	}
	else if (group_tag == SOUND_DEFINITION_TAG)
	{
		struct sound_location sound_location;

		sound_location.position = particle->position;
		sound_location.forward = *global_forward3d;
		sound_location.translational_velocity = velocity;
		sound_location.game_location = particle->location;

		unattached_impulse_sound_new(effect_index, &sound_location, scale);
	}
	else
	{
		match_vassert(
			"c:\\halo\\SOURCE\\effects\\particles.c",
			799,
			FALSE,
			NULL);
	}

	return;
}

static void particle_die(
	long particle_index)
{
	struct particle_datum *particle = particle_get(particle_index);
	struct particle_definition *definition = particle_definition_get(particle->definition_index);

	if (definition->effect.index != NONE)
	{
		particle_effect_new(
			particle,
			definition->effect.group_tag,
			definition->effect.index,
			0.0f);
	}

	datum_delete(particle_data, particle_index);

	return;
}

static boolean particle_next_sequence(
	long particle_index)
{
	struct particle_datum *particle = particle_get(particle_index);
	struct particle_definition *definition = particle_definition_get(particle->definition_index);
	struct bitmap_group *bitmap = bitmap_group_get(definition->bitmap.index);
#ifdef HALO_LINUX
	/* (port) the next sequence is chosen in a local, and the particle's own
	is written only once one is found. With the tick on its own thread the
	render draws the state the previous tick left while this one runs
	(render_epoch.h): a particle this tick deletes is kept intact for that
	render, which draws it one last time. Here a particle at the end of its
	last sequence had its sequence set to NONE before it was deleted, so
	whenever the tick got there before the render did, the render skipped it
	(render_particles.c's check for a frame read mid-change). Particles that
	live for one frame went undrawn: the assault rifle's first-person muzzle
	flash (effects\particles\flash\flash h ar, one sprite a sequence,
	animates once a frame), most visibly on a30 (#32). */
	short sequence_index = NONE;
#define PARTICLE_NEXT_SEQUENCE_INDEX sequence_index
#else
#define PARTICLE_NEXT_SEQUENCE_INDEX particle->sequence_index

	particle->sequence_index = NONE;
#endif

	if (particle->state == _particle_state_next_sequence_initial)
	{
		if (definition->initial_sequence_count > 0)
		{
			PARTICLE_NEXT_SEQUENCE_INDEX = (short)(definition->first_sequence_index +
				local_random_range(0, definition->initial_sequence_count));
		}

		particle->state++;
	}

	if ((PARTICLE_NEXT_SEQUENCE_INDEX == NONE &&
			particle->state == _particle_state_next_sequence_looping) ||
		particle->state == _particle_state_still_looping)
	{
		if (particle->state == _particle_state_next_sequence_looping)
			particle->state = _particle_state_still_looping;

		if (particle->age < particle->lifespan &&
			definition->looping_sequence_count > 0)
		{
			PARTICLE_NEXT_SEQUENCE_INDEX = (short)(definition->initial_sequence_count +
				definition->first_sequence_index +
				local_random_range(0, definition->looping_sequence_count));
		}
		else
		{
			particle->state++;
		}
	}

	if (PARTICLE_NEXT_SEQUENCE_INDEX == NONE &&
		particle->state == _particle_state_next_sequence_final)
	{
		if (definition->final_sequence_count > 0)
		{
			PARTICLE_NEXT_SEQUENCE_INDEX = (short)(definition->looping_sequence_count +
				definition->initial_sequence_count +
				definition->first_sequence_index +
				local_random_range(0, definition->final_sequence_count));
		}

		particle->state++;
	}

	if (PARTICLE_NEXT_SEQUENCE_INDEX == NONE || !bitmap->sequences.count)
	{
		particle_die(particle_index);

		return FALSE;
	}

	particle->sequence_index = (short)PIN(PARTICLE_NEXT_SEQUENCE_INDEX, 0, bitmap->sequences.count - 1);
#undef PARTICLE_NEXT_SEQUENCE_INDEX

	return TRUE;
}

static boolean particle_next_frame(
	long particle_index)
{
	struct particle_datum *particle = particle_get(particle_index);
	struct particle_definition *definition = particle_definition_get(particle->definition_index);
	struct bitmap_group *bitmap = bitmap_group_get(definition->bitmap.index);
	boolean result = TRUE;

	particle->frame_time = 0.0f;

	if (TEST_FLAG(particle->flags, _particle_datum_animates_backwards_bit))
	{
		if (particle->frame_index > 0)
		{
			particle->frame_index--;
		}
		else
		{
			result = particle_next_sequence(particle_index);

			if (result)
			{
				struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
					&bitmap->sequences,
					particle->sequence_index,
					struct bitmap_group_sequence);

				particle->frame_index = (short)(sequence->sprites.count - 1);
			}
		}
	}
	else
	{
		struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
			&bitmap->sequences,
			particle->sequence_index,
			struct bitmap_group_sequence);

		if (particle->frame_index + 1 < sequence->sprites.count)
		{
			particle->frame_index++;
		}
		else
		{
			result = particle_next_sequence(particle_index);
#ifdef HALO_LINUX
			/* (port) one that died keeps the frame it is drawn at
			(particle_next_sequence) */
			if (result)
#endif
			particle->frame_index = 0;
		}
	}

	return result;
}

static boolean particle_update_frame_time(
	long particle_index,
	real dt)
{
	struct particle_datum *particle = particle_get(particle_index);
	struct particle_definition *definition = particle_definition_get(particle->definition_index);
	boolean result = TRUE;

	if (!TEST_FLAG(definition->flags, _particle_definition_animation_stops_at_rest_bit) ||
		!TEST_FLAG(particle->flags, _particle_datum_at_rest_bit))
	{
		if (TEST_FLAG(definition->flags, _particle_definition_animate_once_per_frame_bit))
		{
#ifdef HALO_LINUX
			if (dt != 0.0f && particles_update_ticks > 0)
#else
			if (dt != 0.0f)
#endif
				return particle_next_frame(particle_index);
		}
		else
		{
			if (particle->frame_time == -1.0f)
			{
				result = particle_next_frame(particle_index);
				particle->frame_time = 0.0f;
			}

			while (dt > 0.0f && result)
			{
				real frame_time_remaining = particle->frame_span - particle->frame_time;

				if (frame_time_remaining <= dt)
				{
					result = particle_next_frame(particle_index);
					dt = dt - frame_time_remaining;
				}
				else
				{
					particle->frame_time = dt + particle->frame_time;

					break;
				}
			}
		}
	}

	return result;
}

#ifdef HALO_LINUX
/* (port) a Halo 2 particle's attached particle system (its tag's
h2_particle_child, h2_effects.c): the rocket's fallout sparks trail flint
sparks, debris trails smoke. Halo 2 runs the attached system's emitter
from each particle as an effect's; here the child's rate a tick (its
fractions accumulated in the particle's spare byte) makes that many
children at the particle, flying from it along its own direction within
the cone at the child's velocity, at the child's radius. Not past three
quarters of the particles' data (a shower keeps room for the game's own
particles). Only drawing: particles are not in the game state */
static byte particle_h2_fractions[HALO_PORT_MAXIMUM_PARTICLES];

static void particle_h2_children(
	long particle_index,
	real dt)
{
	/* (the particle may have died in its physics this tick - a collision,
	rest -: gone, none) */
	struct particle_datum *particle = (struct particle_datum *)datum_try_and_get(particle_data, particle_index);
	struct particle_definition const *definition;
	struct h2_particle_child child;
	real expected, fraction;
	long count, i, absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(particle_index);
	real_point3d position;
	real_vector3d direction;

	if (!particle)
		return;
	definition = particle_definition_get(particle->definition_index);
	if (!h2_particle_style_child(definition, &child))
		return;
	/* (not past three quarters of a local game's 1024: the game's own
	particles keep their room) */
	if (particle_data->count > 768 || absolute_index < 0 || absolute_index >= HALO_PORT_MAXIMUM_PARTICLES)
		return;
	/* (the fraction of a child carried over, 0..255 of one: beside the
	particle, not in it - the datum has no spare byte - and no part of the
	game state) */
	expected = child.rate * dt * TICKS_PER_SECOND + particle_h2_fractions[absolute_index] / 255.0f;
	count = (long)expected;
	fraction = expected - (real)count;
	particle_h2_fractions[absolute_index] = (byte)(fraction * 255.0f);
	if (count <= 0)
		return;
	if (count > 8)
		count = 8;
	if (particle->object_index != NONE)
	{
		matrix4x3_transform_point(
			object_get_node_matrix(particle->object_index, particle->node_index),
			&particle->position,
			&position);
	}
	else
	{
		position = particle->position;
	}
	direction = particle->translational_velocity;
	if (normalize3d(&direction) <= 0.0001f)
	{
		direction = particle->direction;
		if (normalize3d(&direction) <= 0.0001f)
			set_real_vector3d(&direction, 0.0f, 0.0f, 1.0f);
	}
	for (i = 0; i < count; i++)
	{
		struct new_particle_data data;
		real_vector3d random, fly;
		real z = real_local_random_range(-1.0f, 1.0f), phi = real_local_random_range(0.0f, 2.0f * _pi);
		real r = square_root(1.0f - z * z), speed, angle;

		memset(&data, 0, sizeof(data));
		data.definition_index = child.definition_index;
		data.object_index = NONE;
		data.node_index = NONE;
		data.local_player_index = NONE;
		data.position = position;
		/* (a direction within the cone: the particle's turned toward a
		random one by a random part of the cone's angle) */
		set_real_vector3d(&random, r * cosine(phi), r * sine(phi), z);
		angle = real_local_random_range(0.0f, child.cone);
		if (child.cone >= _pi - 0.01f)
		{
			fly = random;
		}
		else
		{
			real along = dot_product3d(&random, &direction);

			random.i -= along * direction.i;
			random.j -= along * direction.j;
			random.k -= along * direction.k;
			if (normalize3d(&random) <= 0.0001f)
				random = direction;
			fly.i = direction.i * cosine(angle) + random.i * sine(angle);
			fly.j = direction.j * cosine(angle) + random.j * sine(angle);
			fly.k = direction.k * cosine(angle) + random.k * sine(angle);
		}
		speed = real_local_random_range(child.velocity[0], child.velocity[1]);
		data.direction = fly;
		scale_vector3d(&fly, speed, &data.velocity);
		data.initial_impulse = *global_zero_vector3d;
		data.rotation = real_local_random_range(0.0f, 2.0f * _pi);
		data.angular_velocity = 0.0f;
		data.radius = real_local_random_range(child.radius[0], child.radius[1]);
		data.color.alpha = data.color.rgb.red = data.color.rgb.green = data.color.rgb.blue = 1.0f;
		particle_new(&data);
	}
}
#endif

static boolean particle_update_physics(
	long particle_index,
	real dt)
{
	struct particle_datum *particle = particle_get(particle_index);
	struct particle_definition *definition = particle_definition_get(particle->definition_index);

	if (!TEST_FLAG(particle->flags, _particle_datum_at_rest_bit))
	{
		boolean settled = FALSE;
		struct point_physics_definition *physics = point_physics_definition_get(definition->physics.index);

		if (particle->object_index == NONE)
		{
			real_vector3d collision_normal;
			short collision_material_type;
			unsigned long collision_flags;

#ifdef HALO_LINUX
			/* (port) a Halo 2 particle's own gravity and drag (its tag's
			mark only: h2_particle_styles.h; its point physics then moves it) */
			if (h2_particle_styles_written)
				h2_particle_style_motion(definition, &particle->translational_velocity.i, dt);
#endif

#ifdef HALO_LINUX
			/* (port) the particle names its cell (point_leaf_cache.c) */
			collision_flags = point_physics_update_keyed(
				POINT_LEAF_KEY(_point_leaf_particle, particle_index),
#else
			collision_flags = point_physics_update(
#endif
				0,
				physics,
				&particle->location,
				NONE,
				&particle->position,
				&particle->translational_velocity,
				NULL,
				&collision_normal,
				&collision_material_type,
				particle_get_radius(particle_index),
				dt);

			if (TEST_FLAG(collision_flags, _point_physics_collided_with_structure_bit))
			{
				long collision_effect_index = definition->collision_effect.index;

				if (collision_effect_index != NONE ||
					definition->collision_material_effects.index)
				{
					real scale = (magnitude3d(&particle->translational_velocity) -
						particle_collision_effect_scale_bounds[_particle_collision_scale_lower_bound]) /
						(particle_collision_effect_scale_bounds[_particle_collision_scale_upper_bound] -
							particle_collision_effect_scale_bounds[_particle_collision_scale_lower_bound]);

					if (scale < 0.0f)
						scale = 0.0f;
					else if (scale > 1.0f)
						scale = 1.0f;

					if (collision_effect_index != NONE)
					{
						particle_effect_new(
							particle,
							definition->collision_effect.group_tag,
							collision_effect_index,
							scale);
					}

					if (definition->collision_material_effects.index != NONE &&
						material_effect_visible(&particle->position))
					{
						material_effect_new(
							definition->collision_material_effects.index,
							_material_effect_impact,
							collision_material_type,
							&particle->position,
							&collision_normal,
							&particle->location,
							scale);
					}
				}

				if (TEST_FLAG(definition->flags,
					_particle_definition_dies_on_contact_with_structure_bit))
				{
					if (definition->collision_effect.index == NONE)
						particle_die(particle_index);
					else
						particle_delete(particle_index);

					return FALSE;
				}
			}

			if ((TEST_FLAG(collision_flags, _point_physics_in_air_bit) &&
					TEST_FLAG(definition->flags,
						_particle_definition_dies_on_contact_with_air_bit)) ||
				(TEST_FLAG(collision_flags, _point_physics_in_water_bit) &&
					TEST_FLAG(definition->flags,
						_particle_definition_dies_on_contact_with_water_bit)))
			{
				particle_die(particle_index);

				return FALSE;
			}

			if (TEST_FLAG(collision_flags, _point_physics_collided_with_structure_bit) ||
				TEST_FLAG(collision_flags, _point_physics_collided_with_water_bit))
			{
				if (collision_normal.k > 0.8f)
					settled = TRUE;

				particle->frame_span = definition->frames_per_second_contact_deterioration +
					particle->frame_span;
			}
		}
		else
		{
			real radius;
			real friction;
			real mass;
			real scale;

			if (!TEST_FLAG(particle->flags, _particle_datum_attached_to_local_player_bit) &&
				!object_try_and_get(particle->object_index))
			{
				datum_delete(particle_data, particle_index);

				return FALSE;
			}

			radius = particle_get_radius(particle_index);
			friction = physics->air_friction * radius * radius;
			mass = point_physics_definition_get_mass(physics, radius);

			if (mass == 0.0f)
			{
				scale = (friction == 0.0f) ? 1.0f : 0.0f;
			}
			else
			{
				scale = 1.0f - friction / mass * dt;
				if (scale < 0.0f)
					scale = 0.0f;
				else if (scale > 1.0f)
					scale = 1.0f;
			}

			particle->translational_velocity.i = scale * particle->translational_velocity.i;
			particle->translational_velocity.j = scale * particle->translational_velocity.j;
			particle->translational_velocity.k = scale * particle->translational_velocity.k;

			particle->position.x = particle->translational_velocity.i * dt + particle->position.x;
			particle->position.y = particle->translational_velocity.j * dt + particle->position.y;
			particle->position.z = particle->translational_velocity.k * dt + particle->position.z;

			settled = TRUE;
		}

		if (magnitude_squared3d(&particle->translational_velocity) < 0.0625f)
		{
			if (settled)
			{
				if (TEST_FLAG(definition->flags, _particle_definition_dies_at_rest_bit))
				{
					particle_die(particle_index);

					return FALSE;
				}

				SET_FLAG(particle->flags, _particle_datum_at_rest_bit, TRUE);
			}
		}
		else
		{
			particle->direction = particle->translational_velocity;
		}

		particle->rotation = dt * particle->angular_velocity + particle->rotation;
	}
	else if (particle->object_index != NONE && !object_try_and_get(particle->object_index))
	{
		datum_delete(particle_data, particle_index);

		return FALSE;
	}

	return TRUE;
}

void particle_new(
	struct new_particle_data const *data)
{
	struct particle_definition *definition;
	struct particle_datum *particle;
	struct location location;
	real_point3d position;
	long particle_index;
#ifdef HALO_LINUX
	struct point_leaf_cell seed;
#endif

	match_assert_valid_real_vector3d(
		"c:\\halo\\SOURCE\\effects\\particles.c",
		109,
		&data->velocity);
	match_assert_valid_real_point3d(
		"c:\\halo\\SOURCE\\effects\\particles.c",
		110,
		&data->position);
	match_assert_valid_real_argb_color(
		"c:\\halo\\SOURCE\\effects\\particles.c",
		111,
		&data->color);

	if (data->definition_index == NONE)
		return;

	definition = particle_definition_get(data->definition_index);
#ifdef HALO_LINUX
	/* (port, tests) HALO_H2_DISTORTION_LOG=1: every distortion particle
	asked for logged, and why one is not made (Halo 2's distortion_ripple:
	h2_effects.c; none was seen live in the rocket and plasma tests) */
	{
		static int log_distortion = -1;

		if (log_distortion < 0)
			log_distortion = getenv("HALO_H2_DISTORTION_LOG") != NULL;
		if (log_distortion && strstr(tag_get_name(data->definition_index), "distortion"))
		{
			extern void platform_log(const char *format, ...);

			platform_log("distortion particle asked: %s at %.2f %.2f %.2f radius x%.2f object %08lx node %d%s, definition radius %.3f..%.3f lifespan %.2f..%.2f",
				tag_get_name(data->definition_index), data->position.x, data->position.y, data->position.z, data->radius,
				(unsigned long)data->object_index, (int)data->node_index, data->attached_to_local_player ? " (first person)" : "",
				definition->radius_lower_bound, definition->radius_upper_bound, definition->life_span_lower_bound, definition->life_span_upper_bound);
		}
	}
#endif

	if (data->object_index != NONE)
	{
		if (data->attached_to_local_player)
		{
			matrix4x3_transform_point(
				first_person_weapon_get_node_matrix(data->local_player_index, data->node_index),
				&data->position,
				&position);
		}
		else
		{
			matrix4x3_transform_point(
				object_get_node_matrix(data->object_index, data->node_index),
				&data->position,
				&position);
		}
	}
	else
	{
		position = data->position;
	}

#ifdef HALO_LINUX
	/* (port) the point's cell kept for the particle's first move
	(point_leaf_cache.c): the same leaf */
	scenario_location_from_point_seed(&location, &position, &seed);
#else
	scenario_location_from_point(&location, &position);
#endif
#ifdef HALO_LINUX
	if (location.leaf_index == NONE && particle_new_effect_point && data->object_index == NONE)
	{
		extern boolean h2_rules_level(void);

		if (h2_rules_level_fast())
		{
			struct location effect_location;

			scenario_location_from_point(&effect_location, particle_new_effect_point);
			if (effect_location.leaf_index != NONE)
				location = effect_location;
		}
	}
#endif

	if (location.leaf_index == NONE ||
#ifdef HALO_LINUX
		/* (port) the menus' scene (ui.map, no player: no player's potentially
		visible set) may make its own: particles_new_ignore_players_pvs */
		(!particles_new_ignore_players_pvs &&
		!new_particle_is_visible(definition, &location, &position, data->radius)))
#else
		!new_particle_is_visible(definition, &location, &position, data->radius))
#endif
	{
#ifdef HALO_LINUX
		if (HALO_ENV_ONCE("HALO_H2_DISTORTION_LOG") && strstr(tag_get_name(data->definition_index), "distortion"))
			platform_log("distortion particle not made: %s - %s", tag_get_name(data->definition_index), location.leaf_index == NONE ? "no leaf" : "not visible");
#endif
		return;
	}
#ifdef HALO_LINUX
	/* port: a particle the budget thins is not made when the budget's
	particles are all live, nor when no view could see it drawn (at its
	largest, from where it starts: particle_budget.c) */
	if (particle_budget_applies &&
		!particle_budget_admits(
			&position,
			MAX(definition->radius_lower_bound, definition->radius_upper_bound) * data->radius,
			definition->lod_cutoff))
	{
		if (HALO_ENV_ONCE("HALO_H2_DISTORTION_LOG") && strstr(tag_get_name(data->definition_index), "distortion"))
			platform_log("distortion particle not made: %s - the budget", tag_get_name(data->definition_index));
		return;
	}
#endif

	particle_index = datum_new(particle_data);

	if (particle_index == NONE)
	{
#ifdef HALO_LINUX
		if (HALO_ENV_ONCE("HALO_H2_DISTORTION_LOG") && strstr(tag_get_name(data->definition_index), "distortion"))
			platform_log("distortion particle not made: %s - no datum", tag_get_name(data->definition_index));
#endif
		return;
	}
#ifdef HALO_LINUX
	point_leaf_cache_seed_store(POINT_LEAF_KEY(_point_leaf_particle, particle_index), &seed);
#endif

	particle = particle_get(particle_index);
#ifdef HALO_LINUX
	/* (port) its attached system's carried fraction starts over (particle_h2_children) */
	if (DATUM_INDEX_TO_ABSOLUTE_INDEX(particle_index) >= 0 && DATUM_INDEX_TO_ABSOLUTE_INDEX(particle_index) < HALO_PORT_MAXIMUM_PARTICLES)
		particle_h2_fractions[DATUM_INDEX_TO_ABSOLUTE_INDEX(particle_index)] = 0;
#endif

	particle->flags = 0;
	if (TEST_FLAG(definition->flags, _particle_definition_can_animate_backwards_bit))
	{
		particle->flags |= local_random() &
			(unsigned)FLAG(_particle_datum_animates_backwards_bit);
	}
	if (TEST_FLAG(definition->flags, _particle_definition_random_horizontal_mirroring_bit))
	{
		particle->flags |= local_random() &
			(unsigned)FLAG(_particle_datum_u_mirror_bit);
	}
	if (TEST_FLAG(definition->flags, _particle_definition_random_vertical_mirroring_bit))
	{
		particle->flags |= local_random() &
			(unsigned)FLAG(_particle_datum_v_mirror_bit);
	}
	SET_FLAG(particle->flags, _particle_datum_dont_draw_first_person_bit,
		data->dont_draw_first_person);
	SET_FLAG(particle->flags, _particle_datum_dont_draw_third_person_bit,
		data->dont_draw_third_person);
#ifdef HALO_LINUX
	/* port: the menus' scene's own (the CUSTOMIZATION preview's flaming helmet) */
	SET_FLAG(particle->flags, _particle_datum_menu_scene_bit, particles_new_ignore_players_pvs);
#endif
	SET_FLAG(particle->flags, _particle_datum_attached_to_local_player_bit,
		data->attached_to_local_player);

	particle->definition_index = data->definition_index;
	particle->local_player_index = (byte)data->local_player_index;
	particle->object_index = data->object_index;
#ifdef HALO_LINUX
	/* port: a particle of no object has no node; the callers' creation data
	leaves node_index whatever their stack held, which the particle then
	copied into the game state (the tick hash saw it change with the depth
	of the stack above; nothing reads it without an object) */
	particle->node_index = data->object_index == NONE ? 0 : data->node_index;
#else
	particle->node_index = data->node_index;
#endif
	particle->state = _particle_state_next_sequence_initial;
	particle->last_rendered_frame_index = render.frame_index;

	particle->lifespan = real_local_random_range(
		definition->life_span_lower_bound,
		definition->life_span_upper_bound);
	if (particle->lifespan > PARTICLE_SHARED_LIFESPAN)
	{
		particle->lifespan = (particle->lifespan - PARTICLE_SHARED_LIFESPAN) /
			local_player_count() + PARTICLE_SHARED_LIFESPAN;
	}
#ifdef HALO_LINUX
	/* port: and the particle budget's share (particle_budget.c) */
	if (particle_budget_applies)
		particle->lifespan = particle_budget_lifespan(particle->lifespan);
#endif

	particle->frame_span = definition->frames_per_second_upper_bound != 0.0f
		? 1.0f / real_local_random_range(
			definition->frames_per_second_lower_bound,
			definition->frames_per_second_upper_bound)
		: FLT_MAX;
	particle->frame_time = -1.0f;

	particle->location = location;
#ifdef HALO_LINUX
	/* port: the location's bonus word is never set by the locators and never read
	(objects.c sets the objects' own): the stack's bytes otherwise went into the
	game state, differing with the depth of the stack above */
	particle->location.bonus = (word)NONE;
#endif
	particle->position = data->position;
	particle->direction = data->direction;
	particle->rotation = data->rotation;
	particle->radius = data->radius;
	particle->color = data->color;
	particle->translational_velocity = data->velocity;

	if (particle->object_index == NONE)
	{
		real mass = point_physics_definition_get_mass(
			point_physics_definition_get(definition->physics.index),
			particle_get_radius(particle_index));

		particle->translational_velocity.i = data->initial_impulse.i * mass +
			particle->translational_velocity.i;
		particle->translational_velocity.j = data->initial_impulse.j * mass +
			particle->translational_velocity.j;
		particle->translational_velocity.k = data->initial_impulse.k * mass +
			particle->translational_velocity.k;
	}

	particle->angular_velocity = data->angular_velocity;

	if (!TEST_FLAG(definition->flags, _particle_definition_self_illuminated_bit) ||
		TEST_FLAG(definition->flags, _particle_definition_tint_from_diffuse_texture_bit))
	{
		real_rgb_color light;
		real_rgb_color diffuse;

		light_particle(&position, &light, &diffuse, FALSE);

		match_assert_valid_real_rgb_color(
			"c:\\halo\\SOURCE\\effects\\particles.c",
			207,
			&light);
		match_assert_valid_real_rgb_color(
			"c:\\halo\\SOURCE\\effects\\particles.c",
			208,
			&diffuse);

		if (!TEST_FLAG(definition->flags, _particle_definition_self_illuminated_bit))
		{
			particle->color.rgb.red *= light.red;
			particle->color.rgb.green *= light.green;
			particle->color.rgb.blue *= light.blue;
		}

		if (TEST_FLAG(definition->flags, _particle_definition_tint_from_diffuse_texture_bit))
		{
			particle->color.rgb.red *= diffuse.red;
			particle->color.rgb.green *= diffuse.green;
			particle->color.rgb.blue *= diffuse.blue;
		}
	}

#ifdef HALO_LINUX
	/* (port) as the Xbox had it for one that dies here without a sequence:
	particle_next_sequence leaves the particle's own as it was */
	particle->sequence_index = NONE;
#endif
	if (particle_next_sequence(particle_index))
	{
		struct bitmap_group *bitmap = bitmap_group_get(definition->bitmap.index);
		struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
			&bitmap->sequences,
			particle->sequence_index,
			struct bitmap_group_sequence);

		if (TEST_FLAG(definition->flags,
			_particle_definition_animation_starts_on_random_frame_bit))
		{
			particle->frame_index = (short)((TEST_FLAG(particle->flags,
					_particle_datum_animates_backwards_bit) ? 1 : NONE) +
				local_random_range(0, (short)sequence->sprites.count));
		}
		else if (TEST_FLAG(particle->flags, _particle_datum_animates_backwards_bit))
		{
			particle->frame_index = (short)sequence->sprites.count;
		}
		else
		{
			particle->frame_index = NONE;
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port, perf/vita-gpu-effects) HALO_TICK_PROFILE=1: particles_update's
time split - every eighth live particle's steps timed (the clock read is a
0.7 us system call on the Vita: timing every particle would double the
cost), and the slots walked - reported every 300 calls as
"particles-update-split" (us a particle timed, scaled by eight per call) */
unsigned long long vita_host_time_us(void);
int halo_lines_profile_enabled(void);
static unsigned long long particles_split_us[4];
static unsigned long particles_split_timed, particles_split_live, particles_split_slots, particles_split_calls;
static unsigned long particles_split_physics_timed, particles_split_structure, particles_split_water;

extern unsigned char point_physics_split_sample;
extern unsigned long long point_physics_split_us[2];

static void particles_split_report(void)
{
	double timed = particles_split_timed ? (double)particles_split_timed : 1.0;
	double calls = (double)particles_split_calls;

	platform_log("particles-update-split: %.0f live %.0f slots walked a call; us a particle: check+age %.2f frame %.2f "
		"physics %.2f (%.0f%% of them moved: %.0f%% colliding with the structure, %.0f%% with water) children %.2f; of the physics: current %.2f vector test %.2f; est. ms a call %.3f",
		particles_split_live / calls, particles_split_slots / calls,
		particles_split_us[0] / timed, particles_split_us[1] / timed, particles_split_us[2] / timed,
		100.0 * particles_split_physics_timed / timed,
		particles_split_physics_timed ? 100.0 * particles_split_structure / particles_split_physics_timed : 0.0,
		particles_split_physics_timed ? 100.0 * particles_split_water / particles_split_physics_timed : 0.0,
		particles_split_us[3] / timed,
		point_physics_split_us[0] / timed, point_physics_split_us[1] / timed,
		(particles_split_us[0] + particles_split_us[1] + particles_split_us[2] + particles_split_us[3]) / timed *
			(particles_split_live / calls) / 1000.0);
	memset(particles_split_us, 0, sizeof(particles_split_us));
	point_physics_split_us[0] = point_physics_split_us[1] = 0;
	particles_split_timed = particles_split_live = particles_split_slots = particles_split_calls = 0;
	particles_split_physics_timed = particles_split_structure = particles_split_water = 0;
}
#endif

void particles_update(
	real dt)
{
	long particle_index;
#ifdef HALO_LINUX
	long unrendered_free;
	/* (perf/ce-floor) the per-particle split (clock reads every 8th
	particle and in its physics: ~500 a tick in b30's fight, a system call
	each on the Vita) on Halo 2 levels, or with HALO_TICK_PROFILE=3: on a
	Halo CE level the profile costs what 1.1.3's did (the floor check runs
	profiled) */
	int halo_tick_detail_enabled(void);
	boolean h2_rules_level(void);
	int split_on = halo_lines_profile_enabled() && vita_host_time_us && (halo_tick_detail_enabled() || h2_rules_level_fast());
	int halo_vita_gpu_particles(void);
	int prefetch = halo_vita_gpu_particles();
	unsigned long split_counter = 0;
#endif

	profile_enter(particles_update_section);

#ifdef HALO_LINUX
	{
		long tick;

		particles_leftover_ticks += dt * TICKS_PER_SECOND;
		particles_update_ticks = (long)particles_leftover_ticks;
		particles_leftover_ticks -= (real)particles_update_ticks;
		for (tick = 0;
			tick < MIN(particles_update_ticks, (long)NUMBEROF(particles_tick_frame_indices));
			tick++)
		{
			particles_tick_frame_head =
				(particles_tick_frame_head + 1) % NUMBEROF(particles_tick_frame_indices);
			particles_tick_frame_indices[particles_tick_frame_head] = render.frame_index;
		}
	}

	unrendered_free = particle_budget_unrendered_ticks(MAXIMUM_PARTICLE_UNRENDERED_FRAME_COUNT);
#endif
	for (particle_index = data_next_index(particle_data, NONE);
		particle_index != NONE;
		particle_index = data_next_index(particle_data, particle_index))
	{
#ifdef HALO_LINUX
		/* (perf/vita-gpu-effects: the slots two and three ahead asked of
		memory now - the walk's next particles, a cache miss a line on the
		Vita; HALO_VITA_GPU_PARTICLES=0 none) */
		if (prefetch)
		{
			char const *ahead = (char const *)particle_data->data + particle_data->size *
				(DATUM_INDEX_TO_ABSOLUTE_INDEX(particle_index) + 2);

			__builtin_prefetch(ahead);
			__builtin_prefetch(ahead + 32);
			__builtin_prefetch(ahead + 64);
			__builtin_prefetch(ahead + 96);
		}
		int split_this = split_on && (split_counter++ & 7) == 0;
		unsigned long long split_at = split_this ? vita_host_time_us() : 0, split_now;
#endif
		struct particle_datum *particle = particle_get(particle_index);
		struct particle_definition *definition = particle_definition_get(particle->definition_index);
		boolean was_new = (particle->age == 0.0f);

#ifdef HALO_LINUX
		/* (a free particle's undrawn time at Reduced and Low: particle_budget.c) */
		long unrendered = particle->object_index == NONE ? unrendered_free : MAXIMUM_PARTICLE_UNRENDERED_FRAME_COUNT;

		if (render.frame_index - particle->last_rendered_frame_index >
			unrendered &&
			particle->last_rendered_frame_index < particles_tick_frame_indices[
				(particles_tick_frame_head + NUMBEROF(particles_tick_frame_indices) - unrendered) %
					NUMBEROF(particles_tick_frame_indices)])
#else
		if (render.frame_index - particle->last_rendered_frame_index >
			MAXIMUM_PARTICLE_UNRENDERED_FRAME_COUNT)
#endif
		{
			datum_delete(particle_data, particle_index);
		}
		else
		{
			particle->age = dt + particle->age;

			if (particle->age >= particle->lifespan &&
				!was_new &&
				!definition->final_sequence_count)
			{
				particle_die(particle_index);
			}
			else
			{
#ifdef HALO_LINUX
				if (split_this)
				{
					split_now = vita_host_time_us();
					particles_split_us[0] += split_now - split_at;
					split_at = split_now;
				}
				if (particle_update_frame_time(particle_index, dt))
				{
					if (split_this)
					{
						split_now = vita_host_time_us();
						particles_split_us[1] += split_now - split_at;
						split_at = split_now;
						particles_split_physics_timed += !TEST_FLAG(particle->flags, _particle_datum_at_rest_bit) &&
							particle->object_index == NONE;
						if (!TEST_FLAG(particle->flags, _particle_datum_at_rest_bit) && particle->object_index == NONE &&
							definition->physics.index != NONE)
						{
							unsigned long physics_flags = point_physics_definition_get(definition->physics.index)->flags;

							particles_split_structure += TEST_FLAG(physics_flags, _point_physics_structure_collisions_bit) != 0;
							particles_split_water += TEST_FLAG(physics_flags, _point_physics_water_collisions_bit) != 0;
						}
					}
					point_physics_split_sample = (unsigned char)split_this;
					particle_update_physics(particle_index, dt);
					point_physics_split_sample = 0;
					if (split_this)
					{
						split_now = vita_host_time_us();
						particles_split_us[2] += split_now - split_at;
						split_at = split_now;
					}
				}
				else if (split_this)
				{
					split_now = vita_host_time_us();
					particles_split_us[1] += split_now - split_at;
					split_at = split_now;
				}
				/* (port) a Halo 2 particle's attached particle system: its
				children made from it (h2_particle_styles.h) */
				if (!was_new && h2_particle_children_written)
					particle_h2_children(particle_index, dt);
				if (split_this)
				{
					particles_split_us[3] += vita_host_time_us() - split_at;
					particles_split_timed++;
				}
#else
				if (particle_update_frame_time(particle_index, dt))
					particle_update_physics(particle_index, dt);
#endif
			}
		}
	}

#ifdef HALO_LINUX
	if (split_on)
	{
		particles_split_live += (unsigned long)particle_data->actual_count;
		particles_split_slots += (unsigned long)particle_data->count;
		if (++particles_split_calls >= 300)
			particles_split_report();
	}
#endif
	profile_exit(particles_update_section);

	return;
}

/* ---------- private code */
