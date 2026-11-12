/*
OBJECT_BOUNDS_CACHE.H

(port) The objects' bounding spheres packed by absolute index, for the
collision queries' object walks: object_bounds_cache.c
*/

#ifndef __OBJECT_BOUNDS_CACHE_H
#define __OBJECT_BOUNDS_CACHE_H
#pragma once

#include "render_epoch.h"
#include "halo_port_capacity.h"

/* ---------- constants */

enum
{
	/* the absolute indices covered: every object a map can have (a Halo 2
	level's 8192; perf/grunt-tick - Cairo Station's fights have objects
	past the retail 2048, which the walks read as before, 41% of the
	feature walks' candidates there). HALO_BOUNDS_CACHE_FULL=0: only the
	first 2048 read from the copy, as before */
	OBJECT_BOUNDS_CACHE_ENTRIES = HALO_PORT_MAXIMUM_OBJECTS_PER_MAP,
	OBJECT_BOUNDS_CACHE_RETAIL_ENTRIES = 2048,
};

#define OBJECT_BOUNDS_CACHE_REFILLED 0x80000000UL

/* ---------- structures */

struct object_bounds
{
	long object_index;
	unsigned long generation;
	real_point3d center;
	real radius;
};

/* ---------- globals */

extern struct object_bounds object_bounds_cache[OBJECT_BOUNDS_CACHE_ENTRIES];
/* (HALO_BOUNDS_CACHE_FULL) the absolute indices the walks read from the copy,
and 2: each entry they read compared with its object's own sphere */
extern unsigned long object_bounds_cache_limit;
extern int object_bounds_cache_check;
extern unsigned long object_bounds_cache_seen;
/* (HALO_BOUNDS_CACHE_FULL) the generation bits an entry is matched on: an
entry refilled after a game state load (object_bounds_cache_refill) has
OBJECT_BOUNDS_CACHE_REFILLED set, which the old mode (0) does not match */
extern unsigned long object_bounds_cache_generation_mask;
extern volatile unsigned long halo_settings_generation;

/* ---------- prototypes */

/* object_compute_node_matrices, as it sets the object's bounding sphere */
void object_bounds_cache_update(long object_index, real_point3d const *center, real radius);
/* an object made in the datum (objects.c) */
void object_bounds_cache_forget(long object_index);
/* (HALO_BOUNDS_CACHE_FULL) after a game state load: every object's entry
made again from its own sphere (game_state.c's after-load procs) */
void object_bounds_cache_refill(void);
/* (HALO_BOUNDS_CACHE_FULL) the switch read again after a settings change */
void object_bounds_cache_refresh(void);
/* (HALO_BOUNDS_CACHE_FULL=2) an entry the walks read compared with its object */
void object_bounds_cache_verify(long object_index, struct object_bounds const *bounds);

/* ---------- inline code */

/* whether the walks may read the copy: on the tick's thread (or the only one) */
static __inline__ boolean object_bounds_cache_usable(
	void)
{
	if (object_bounds_cache_seen != halo_settings_generation)
		object_bounds_cache_refresh();
	return halo_epoch_mutator_alone_inline();
}

/* the object's bounding sphere as last computed, or NULL when it is not known */
static __inline__ struct object_bounds const *object_bounds_cache_get(
	long object_index)
{
	unsigned long absolute_index = (unsigned long)(object_index & 0xFFFF);
	struct object_bounds const *bounds;

	if (absolute_index >= object_bounds_cache_limit)
	{
		return NULL;
	}
	bounds = &object_bounds_cache[absolute_index];
	if (bounds->object_index != object_index ||
		(bounds->generation & object_bounds_cache_generation_mask) != halo_map_generation)
	{
		return NULL;
	}
	if (object_bounds_cache_check)
		object_bounds_cache_verify(object_index, bounds);

	return bounds;
}

#endif
