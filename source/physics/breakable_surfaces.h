/*
BREAKABLE_SURFACES.H

header included in hcex build.
*/

#ifndef __BREAKABLE_SURFACES_H
#define __BREAKABLE_SURFACES_H
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_BREAKABLE_SURFACE_QUEUE_SIZE = 1024,
};

enum
{
	MAXIMUM_BREAKABLE_SURFACES_PER_MAP = 256,
	MAXIMUM_PARTICLE_EFFECTS_PER_BREAKABLE_SURFACE_DEFINITION = 8,
};

enum
{
	_breakable_surface_particle_effect_color_interpolate_in_hsv_bit = 0,
	_breakable_surface_particle_effect_color_interpolate_along_farthest_hue_path_bit,
	NUMBER_OF_BREAKABLE_SURFACE_PARTICLE_EFFECT_FLAGS,
};


/* ---------- macros */

/* ---------- structures */

struct breakable_surface_datum
{
	real vitality;
};

struct structure_breakable_surface
{
	real_point3d centroid;
	real bounding_radius;
	long collision_surface_index;
	long unused[7];
};

struct breakable_surface_particle_effect
{
	struct tag_reference particle;
	unsigned long flags;
	real density;
	real velocity_scale_lower_bound;
	real velocity_scale_upper_bound;
	real velocity_cone_angle;
	real angular_velocity_lower_bound;
	real angular_velocity_upper_bound;
	unsigned long unused1[2];
	real radius_lower_bound;
	real radius_upper_bound;
	unsigned long unused2[2];
	real_argb_color tint_lower_bound;
	real_argb_color tint_upper_bound;
	unsigned long unused3[7];
};

/* ---------- prototypes/BREAKABLE_SURFACES.C */

struct breakable_surface_datum *breakable_surface_get(
	short breakable_surface_index);
/* port: breaks a surface as damage at `epicenter` would, shards and all,
for a network co-op client the host told (port/linux/game/network_coop.c);
nothing if it is already broken */
void breakable_surface_port_break(
	short breakable_surface_index,
	real_point3d const *epicenter);
void breakable_surfaces_initialize(
	void);
void breakable_surfaces_dispose(
	void);
void breakable_surfaces_initialize_for_new_map(
	void);
void breakable_surfaces_dispose_from_old_map(
	void);
void breakable_surfaces_enable(
	boolean state);
void breakable_surfaces_reset(
	void);
byte *breakable_surface_flags_get(
	void);
boolean breakable_surface_extant(
	short breakable_surface_index);
void breakable_surface_damage(
	short breakable_surface_index,
	struct damage_data *damage_data,
	long seed_surface_index);
void breakable_surface_damage_area_of_effect(
	const struct damage_data *damage_data);

#ifdef HALO_LINUX
/* port: a Halo 2 instance's breakable panes (a window of a building placed
as an instance: Old Mombasa's first) are the structure bsp's breakable
surfaces past its own, each marked - its unused longs: the mark, its pane
among the instance's, the instance's position (port/linux/game/h2_level.c,
bsp_write) -; the instance's scenery object, standing there, carries the
panes in its collision model (its surfaces' breakable index the local pane) */
enum
{
	BREAKABLE_SURFACE_PORT_INSTANCE_MARK = 0x696E7374, /* 'inst' */
};
/* the breakable surface that is the object's local pane, NONE none */
short breakable_surface_port_object_pane(
	long object_index,
	short local_pane);
/* the object's panes' state as its collision model's breakable surfaces
read it (flags: a bit per local pane, set while it stands); the count of
its local panes, 0 none (an object not an instance's with panes) */
short breakable_surface_port_object_flags(
	long object_index,
	byte *flags,
	short flags_size);
#endif

/* ---------- globals */

/* ---------- public code */

#endif // __BREAKABLE_SURFACES_H
