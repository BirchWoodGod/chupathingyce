/*
OBJECT_BOUNDS_CACHE.C

(port, after OpenCE: Addison Bair's "Pass over far objects on a packed copy of
their bounding spheres" and MrBruh's "Forget the object bounds cache in the
game state load procs")

The objects' bounding spheres packed by absolute index, so the collision
queries' object walks (collisions.c: collision_get_features_in_sphere's and
collision_test_vector's) pass over the far objects of a crowded cluster
without reading each one's datum: a fight's clusters hold a few hundred
objects, every biped and vehicle mass point asks for its features each tick,
every line of sight walks the clusters the line crosses, and each object read
is a cache miss and a write (its marker stamp).

Written by the spheres' only writer (object_compute_node_matrices), with the
same values; an entry counts only for its object (the datum index, salt and
all) and for the game state it was written in (halo_map_generation, bumped
whenever the game state is replaced: a revert, a loaded game, a new map), and
an object's entry is forgotten when it is made (objects.c). The walks run
their own test on the copy: the same objects are passed over and the same
features gathered, in order. Only the tick's thread reads it (or the one
thread, without a tick thread): another thread's walks read the objects as
before. Kept out of the game state, whose layout the saved games share.
*/

/* ---------- headers */

#include "cseries.h"
#include "math/real_math.h"
#include "object_bounds_cache.h"
#include "native_switch.h"
#include "objects/objects.h"
#include <string.h>

/* ---------- globals */

struct object_bounds object_bounds_cache[OBJECT_BOUNDS_CACHE_ENTRIES];
/* (HALO_BOUNDS_CACHE_FULL: 1 every entry, the default; 0 the first 2048, as
before; 2 every entry, each one read compared with its object's sphere. The
copy is written for every object whatever the switch, so a change mid-run
finds it current) */
unsigned long object_bounds_cache_limit = OBJECT_BOUNDS_CACHE_RETAIL_ENTRIES;
int object_bounds_cache_check;
unsigned long object_bounds_cache_generation_mask = ~0UL;
unsigned long object_bounds_cache_seen = (unsigned long)-1;
static int object_bounds_cache_mode = -1;
static unsigned long object_bounds_cache_mode_seen;
static unsigned long object_bounds_cache_checked, object_bounds_cache_different;

/* ---------- public code */

void object_bounds_cache_update(
	long object_index,
	real_point3d const *center,
	real radius)
{
	unsigned long absolute_index = (unsigned long)(object_index & 0xFFFF);

	if (absolute_index < OBJECT_BOUNDS_CACHE_ENTRIES)
	{
		struct object_bounds *bounds = &object_bounds_cache[absolute_index];

		bounds->object_index = object_index;
		bounds->generation = halo_map_generation;
		bounds->center = *center;
		bounds->radius = radius;
	}

	return;
}

void object_bounds_cache_forget(
	long object_index)
{
	unsigned long absolute_index = (unsigned long)(object_index & 0xFFFF);

	if (absolute_index < OBJECT_BOUNDS_CACHE_ENTRIES)
	{
		object_bounds_cache[absolute_index].object_index = NONE;
	}

	return;
}

/* A game state load (a revert, a checkpoint read back, a level's start
snapshot) makes every entry stale (halo_map_generation), and the objects a
Halo 2 level leaves asleep - most of its scenery and machines - never
compute their node matrices again, so their entries stayed stale for the
rest of the level: Cairo Station's fights read 41% of the collision walks'
candidates from their datums (perf/grunt-tick census). Each live object's
entry is made again here from its own sphere, which is what its matrices'
last computation left (the sphere's only writer) and what the load put
back: the walks' copy is the datum's, as when the computation writes it. */
void object_bounds_cache_refill(
	void)
{
	unsigned long absolute_index;

	if (!object_header_data || !object_header_data->data)
		return;
	for (absolute_index = 0;
		absolute_index < (unsigned long)object_header_data->count && absolute_index < OBJECT_BOUNDS_CACHE_ENTRIES;
		absolute_index++)
	{
		struct object_header_datum const *header = (struct object_header_datum const *)
			((char const *)object_header_data->data + object_header_data->size * absolute_index);
		struct object_bounds *bounds = &object_bounds_cache[absolute_index];

		if (!header->identifier || !header->datum)
			continue;
		bounds->object_index = (long)(((unsigned long)(unsigned short)header->identifier << 16) | absolute_index);
		bounds->generation = halo_map_generation | OBJECT_BOUNDS_CACHE_REFILLED;
		bounds->center = header->datum->object.bounding_sphere_center;
		bounds->radius = header->datum->object.bounding_sphere_radius;
	}

	return;
}

void object_bounds_cache_refresh(
	void)
{
	object_bounds_cache_seen = halo_settings_generation;
	halo_native_switch("HALO_BOUNDS_CACHE_FULL", &object_bounds_cache_mode, &object_bounds_cache_mode_seen);
	object_bounds_cache_limit = object_bounds_cache_mode ? OBJECT_BOUNDS_CACHE_ENTRIES : OBJECT_BOUNDS_CACHE_RETAIL_ENTRIES;
	object_bounds_cache_check = object_bounds_cache_mode == 2;
	object_bounds_cache_generation_mask = object_bounds_cache_mode ? ~OBJECT_BOUNDS_CACHE_REFILLED : ~0UL;

	return;
}

void object_bounds_cache_verify(
	long object_index,
	struct object_bounds const *bounds)
{
	struct object_datum const *object = (struct object_datum const *)object_try_and_get_and_verify_type(object_index, _object_mask_all);

	boolean different = !object ||
		memcmp(&object->object.bounding_sphere_center, &bounds->center, sizeof(bounds->center)) ||
		memcmp(&object->object.bounding_sphere_radius, &bounds->radius, sizeof(bounds->radius));

	object_bounds_cache_checked++;
	if (different)
		object_bounds_cache_different++;
	if ((object_bounds_cache_checked & 0x3FFFF) == 0 || (different && object_bounds_cache_different <= 3))
	{
		platform_log("bounds cache check (HALO_BOUNDS_CACHE_FULL=2): %lu entries read, %lu different from their objects",
			object_bounds_cache_checked, object_bounds_cache_different);
	}

	return;
}
