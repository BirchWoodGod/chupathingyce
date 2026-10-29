/*
BOTS_NAV.C

(port) The bots' map knowledge beyond the engine's path searches (bots.c's
bots, through bots_nav.h).

The engine's searches (source/ai/path.c) walk the level's walkable surfaces
across the edges they share, and nothing else: a ledge a player jumps onto,
a balcony he drops off, a railing he hops over are not ways to them, and
neither are the teleporters (bots.c weighs those itself). A bot whose goal
was on ground its search never reached walked as near as it came and on in
a straight line with jumps, into the wall between (the live servers' moves
lines: tall walls before two thirds of the stuck bots on Chiron TL34, whose
rooms only teleporters join, and most of the rest on Damnation and Wizard).

Here, once a map (a bounded step a tick as the bots' first ticks run):

- The regions: the walkable surfaces joined across their shared edges (a
  union of each with its walkable neighbours), so that whether a search can
  get from one surface to another is known before it is asked.
- The jumps: from each walkable surface's open edges (a wall's foot, a
  ledge's lip, a balcony's rail), a few points along each, the ground a few
  steps out beyond them looked for among the walkable surfaces (a grid of
  their extents; no rays): higher by no more than the bots' biped jumps
  (its tag's jump velocity against the gravity, crouched in the air: the
  feet come up), lower by no more than it falls unharmed (the globals'
  falling damage), or level across a gap. One a place (three units) for
  each pair of regions and kind; those between regions first, then those
  within one (a shortcut: a drop the walk goes far round for). Each is
  tested with a few rays (room to rise at the edge, over the lip at the
  landing's height, nothing between the edge and the ground below, room to
  stand on the landing; a railing in the way a jump clears makes it a jump
  over the railing), and kept.
- The hops: the jumps, and bots.c's teleporters and ladders; the way from
  one region to another is a search over them (Dijkstra's, straight lines
  between them); bots.c sends its bot to the first hop's entrance and takes
  it (bots_follow_path), then searches on from where it comes out.

A hop that fails a bot (it does not come out where the hop goes) is left be
a while by every bot, and for the map after three failures with none taken.
halo.log has the regions and jumps found and, each minute, the hops taken.
*/

#include "cseries.h"
#include "game/game.h"
#include "game/game_globals.h"
#include "objects/objects.h"
#include "units/units.h"
#include "units/bipeds.h"
#include "units/biped_definitions.h"
#include "physics/physics.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/collisions.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tag_files.h"

#include "bots_nav.h"
#include "h2_rules.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);

/* ---------- constants */

/* a pathfinding surface's flag: walkable (path.c's) */
#define NAV_WALKABLE_BIT 6
/* the corners of a surface looked at (its ring of edges) */
#define NAV_CORNERS 16
/* the walkable surfaces' grid: cells this wide, hashed into these buckets */
#define NAV_CELL 2.0f
#define NAV_BUCKETS 16384
/* the work of a tick: surfaces joined, put in the grid, whose edges are
looked at; jumps tested (a few rays each) */
#define NAV_REGIONS_A_TICK 250
#define NAV_GRID_A_TICK 50
/* (and the work of a tick, whatever the surfaces: the grid's cells filled,
the edges' look-ups; for the Vita's host, its step ~20 times the PC's) */
#define NAV_GRID_WORK_A_TICK 300
#define NAV_EDGES_WORK_A_TICK 600
#define NAV_EDGES_A_TICK 30
#define NAV_TESTS_A_TICK 1
/* the jumps found, before they are tested: one a place this wide for each
two regions and kind */
#define NAV_CANDIDATES 3072
#define NAV_CANDIDATE_SLOTS 8192
#define NAV_PLACE 3.0f
/* a jump within one region is kept when it goes up or down this much at
least (else the walk is beside it) */
#define NAV_SAME_REGION_RISE 0.8f
/* the start regions whose reach is kept */
#define NAV_REACH_CACHE 16
/* port: the surfaces closed to the regions (bots.c's doors, shut as the
map begins) */
#define NAV_MAXIMUM_CLOSED 512

enum
{
	_nav_phase_idle = 0,
	_nav_phase_regions,
	_nav_phase_grid,
	_nav_phase_edges,
	_nav_phase_tests,
	_nav_phase_done,
	_nav_phase_none,
};

struct nav_candidate
{
	long from_surface;
	long to_surface;
	long from_region;
	long to_region;
	real_point3d edge;
	real_vector3d out;
	real_point3d over;
	real_point3d landing;
	real distance;
	real rise;
	short kind;
	/* port: (a Halo 2 level) a running jump across a gap */
	boolean running;
};

/* ---------- globals */

static struct
{
	short phase;
	struct structure_bsp const *structure;
	long surface_count;
	long *region;
	long *parent;
	long region_count;
	long walkable_count;
	long largest_region;
	long largest_region_size;
	long cursor;
	/* the grid: a bucket's first entry, and the entries (a surface, the next) */
	long buckets[NAV_BUCKETS];
	long *entry_surface;
	long *entry_next;
	/* each surface's extent across (low x, low y, high x, high y), for the
	grid's look-ups to pass over those not under a point at once */
	real *extents;
	long entry_count;
	long entry_capacity;
	/* the jumps found, those between regions first: a slot's candidate */
	struct nav_candidate *candidates;
	long candidate_count;
	long *slots;
	long tested;
	long kept_by_kind[NUMBER_OF_BOTS_HOPS];
	long kept_joining;
	long rejected;
	long dropped;
	/* the hops (bots.c's teleporters and ladders first), and by the region
	they are taken from: the first of each region's, in turn */
	struct bots_nav_hop hops[BOTS_NAV_MAXIMUM_HOPS];
	long hop_count;
	long hop_from_region[BOTS_NAV_MAXIMUM_HOPS];
	long hop_to_region[BOTS_NAV_MAXIMUM_HOPS];
	long *region_first_hop;
	long hop_order[BOTS_NAV_MAXIMUM_HOPS];
	boolean hops_indexed;
	/* the biped's jump */
	boolean biped_known;
	real jump_height;
	real crouch_gain;
	real safe_drop;
	real up_maximum;
	/* port: (a Halo 2 level) running jumps across a gap: the run's speed (a
	tick's, the globals' player information), whether they are looked for */
	boolean long_jumps;
	real run_speed;
	/* port: a Halo 2 level (its walkable surfaces the level builder's:
	h2_level.c, a short riser walkable too) */
	boolean h2;
	/* port: (a Halo 2 level) the jumps left out as traps (nav_mark_traps) */
	long traps;
	/* the least up a surface's normal is that the biped walks on (its tag's
	runtime minimum), and the surfaces so joined to the regions: a ramp the
	AI's walkable surfaces leave out (Prisoner's, Wizard's) */
	real minimum_normal_k;
	byte *ramp;
	long ramp_count;
	long ramp_cursor;
	long ramp_joins;
	long roof_cursor;
	long roofed_count;
	/* the regions a start region reaches (a bit each), the latest kept */
	struct
	{
		long start_region;
		long stamp;
		long hop_generation;
		unsigned long *bits;
	} reach[NAV_REACH_CACHE];
	long reach_stamp;
	long hop_generation;
	long started_tick;
	long made_tick;
	/* the work of the tick's step so far (NAV_*_WORK_A_TICK), and the
	surface's edge the edges' step goes on from */
	long work;
	long edge_cursor;

	/* port: the surfaces closed to the regions (bots_nav_close_surface), a
	byte each once the regions begin */
	long closed[NAV_MAXIMUM_CLOSED];
	long closed_count;
	byte *closed_map;
	/* halo.log's line */
	long routes_asked;
	long routes_found;
	long routes_none;
	/* port: (halo.log) the routes asked and found none as the jumps were
	made: those after, the ways the made jumps give */
	long routes_asked_made;
	long routes_none_made;
	long hop_successes[NUMBER_OF_BOTS_HOPS];
	long hop_failures[NUMBER_OF_BOTS_HOPS];
} nav;

/* ---------- small helpers */

static real nav_distance2d(real_point3d const *a, real_point3d const *b)
{
	real dx = a->x - b->x, dy = a->y - b->y;

	return (real)sqrt(dx * dx + dy * dy);
}

static real nav_distance3d(real_point3d const *a, real_point3d const *b)
{
	real dx = a->x - b->x, dy = a->y - b->y, dz = a->z - b->z;

	return (real)sqrt(dx * dx + dy * dy + dz * dz);
}

static struct collision_bsp const *nav_bsp(void)
{
	if (!nav.structure || nav.structure->collision_bsp.count <= 0)
		return NULL;
	return TAG_BLOCK_GET_ELEMENT(&nav.structure->collision_bsp, 0, struct collision_bsp);
}

static boolean nav_closed(long surface_index)
{
	return nav.closed_map && surface_index >= 0 && surface_index < nav.surface_count && nav.closed_map[surface_index];
}

static boolean nav_walkable(long surface_index)
{
	byte const *flags = (byte const *)nav.structure->pathfinding_surfaces.address;

	return surface_index >= 0 && surface_index < nav.surface_count && TEST_FLAG(flags[surface_index], NAV_WALKABLE_BIT) &&
		!nav_closed(surface_index);
}

/* a surface's corners (its ring of edges) and the surface across each edge
(NONE for none); 0 for one not the bsp's */
static long nav_corners(struct collision_bsp const *bsp, long surface_index, real_point3d *corners, long *neighbours)
{
	struct collision_surface const *surface;
	long edge_index, count = 0;

	if (surface_index < 0 || surface_index >= bsp->surfaces.count)
		return 0;
	surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, surface_index, struct collision_surface);
	edge_index = surface->first_edge_index;
	do
	{
		struct collision_edge const *edge;
		boolean right;

		if (edge_index < 0 || edge_index >= bsp->edges.count)
			return 0;
		edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, struct collision_edge);
		right = edge->surface_indices[1] == surface_index;
		if (!VALID_INDEX(edge->vertex_indices[right], bsp->vertices.count))
			return 0;
		corners[count] = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, edge->vertex_indices[right], struct collision_vertex)->point;
		if (neighbours)
			neighbours[count] = edge->surface_indices[!right];
		count++;
		edge_index = edge->edge_indices[right];
	} while (edge_index != surface->first_edge_index && count < NAV_CORNERS);
	return count;
}

/* the height of a surface (its corners' plane) at a point across, FALSE when
the point is not over it (or it stands on edge) */
static boolean nav_surface_height(real_point3d const *corners, long count, real x, real y, real *z)
{
	real_vector3d normal = { 0.0f, 0.0f, 0.0f };
	long index, previous;
	boolean inside = FALSE;

	for (index = 0, previous = count - 1; index < count; previous = index++)
	{
		real_point3d const *a = &corners[previous], *b = &corners[index];

		/* (Newell's normal) */
		normal.i += (a->y - b->y) * (a->z + b->z);
		normal.j += (a->z - b->z) * (a->x + b->x);
		normal.k += (a->x - b->x) * (a->y + b->y);
		if ((b->y > y) != (a->y > y) && x < (a->x - b->x) * (y - b->y) / (a->y - b->y) + b->x)
			inside = !inside;
	}
	if (!inside || fabs(normal.k) < 1e-5f)
		return FALSE;
	*z = corners[0].z - (normal.i * (x - corners[0].x) + normal.j * (y - corners[0].y)) / normal.k;
	return TRUE;
}

/* zeroed memory (the game's malloc, debug_memory.c's: its free takes no
other's - calloc is the C library's) */
static void *nav_zeroed(size_t count, size_t size)
{
	void *memory = malloc(count * size);

	if (memory)
		memset(memory, 0, count * size);
	return memory;
}

static unsigned long nav_bucket(long ix, long iy)
{
	return ((unsigned long)ix * 73856093UL ^ (unsigned long)iy * 19349663UL) & (NAV_BUCKETS - 1);
}

static long nav_cell(real value)
{
	return (long)floor(value / NAV_CELL);
}

/* ---------- the memory */

static void nav_free(void)
{
	long index;

	/* (the game's free, debug_memory.c's, takes no NULL) */
	if (nav.region)
		free(nav.region);
	if (nav.parent)
		free(nav.parent);
	if (nav.entry_surface)
		free(nav.entry_surface);
	if (nav.entry_next)
		free(nav.entry_next);
	if (nav.extents)
		free(nav.extents);
	if (nav.candidates)
		free(nav.candidates);
	if (nav.slots)
		free(nav.slots);
	if (nav.region_first_hop)
		free(nav.region_first_hop);
	if (nav.ramp)
		free(nav.ramp);
	if (nav.closed_map)
		free(nav.closed_map);
	nav.closed_map = NULL;
	for (index = 0; index < NAV_REACH_CACHE; index++)
	{
		if (nav.reach[index].bits)
			free(nav.reach[index].bits);
	}
	nav.region = NULL;
	nav.parent = NULL;
	nav.entry_surface = NULL;
	nav.entry_next = NULL;
	nav.extents = NULL;
	nav.candidates = NULL;
	nav.slots = NULL;
	nav.region_first_hop = NULL;
	nav.ramp = NULL;
	for (index = 0; index < NAV_REACH_CACHE; index++)
		nav.reach[index].bits = NULL;
}

void bots_nav_reset(void)
{
	nav_free();
	csmemset(&nav, 0, sizeof(nav));
	nav.phase = _nav_phase_idle;
}

/* port: (a Halo 2 level) how far across a running jump carries the bot
onto ground this much higher (lower: negative), from the edge to where it
lands: the time in the air (the jump's velocity up against the gravity) at
the run's speed, kept well short of it (the run up is not straight, the
landing wants its feet on the ground); 0 for none */
static real nav_long_reach(real rise)
{
	real velocity, discriminant, ticks;

	if (!nav.long_jumps || global_gravity <= 0.0f || rise > nav.jump_height * 0.85f)
		return 0.0f;
	velocity = (real)sqrt(2.0f * global_gravity * nav.jump_height);
	discriminant = velocity * velocity - 2.0f * global_gravity * rise;
	if (discriminant <= 0.0f)
		return 0.0f;
	ticks = (velocity + (real)sqrt(discriminant)) / global_gravity;
	return MAX(0.0f, nav.run_speed * ticks * 0.9f - 0.2f);
}

void bots_nav_set_biped(long biped_definition_index)
{
	struct biped_definition const *definition;
	struct game_globals *globals = scenario_get_game_globals();
	real velocity, harmful = 3.0f;

	if (nav.biped_known || biped_definition_index == NONE)
		return;
	definition = biped_definition_get(biped_definition_index);
	velocity = definition->biped.jump_velocity;
	nav.jump_height = global_gravity > 0.0f ? velocity * velocity / (2.0f * global_gravity) : 0.0f;
	nav.crouch_gain = MAX(0.0f, definition->biped.collision_height_standing - definition->biped.collision_height_crouching);
	/* (the globals' falling damage: its distance's lower bound, a mirror of
	bipeds.c's block, whose first two words are unused) */
	if (globals && globals->falling_damage.count > 0)
	{
		real const *bounds = (real const *)((byte const *)TAG_BLOCK_GET_ELEMENT(&globals->falling_damage, 0, byte) + 8);

		if (bounds[0] > 0.5f && bounds[0] < 20.0f)
			harmful = bounds[0];
	}
	nav.safe_drop = harmful * 0.9f;
	/* (a jump up kept a little short of the highest: the bot leaves the edge
	running, and lands with its feet tucked) */
	nav.up_maximum = PIN(nav.jump_height * 0.95f + nav.crouch_gain * 0.6f, 0.3f, 2.0f);
	nav.minimum_normal_k = definition->biped.runtime_minimum_normal_k > 0.1f ? definition->biped.runtime_minimum_normal_k :
		(real)cos(definition->biped.maximum_slope_angle);
	if (nav.minimum_normal_k < 0.3f || nav.minimum_normal_k > 0.99f)
		nav.minimum_normal_k = 0.7f;
	/* port: (a Halo 2 level) the running jumps across a gap a Halo 2
	player makes - Warlock's onto its middle platform from the raised floor
	about it - at the run's speed (the globals' player information, what the
	biped moves at here) */
	nav.h2 = h2_rules_level();
	nav.long_jumps = nav.h2 && nav.jump_height > 0.3f;
	nav.run_speed = 2.25f / TICKS_PER_SECOND;
	if (globals && globals->player_information.count > 0)
	{
		struct game_globals_player_information const *information =
			TAG_BLOCK_GET_ELEMENT(&globals->player_information, 0, struct game_globals_player_information);

		if (information->run_forward_speed > 0.5f && information->run_forward_speed < 10.0f)
			nav.run_speed = information->run_forward_speed / TICKS_PER_SECOND;
	}
	if (nav.long_jumps)
		platform_log("bots: nav: running jumps across gaps: the run %.2f a second, %.2f across level, %.2f onto %.2f higher",
			nav.run_speed * TICKS_PER_SECOND, nav_long_reach(0.0f), nav_long_reach(0.5f), 0.5f);
	nav.biped_known = TRUE;
	platform_log("bots: nav: the biped jumps %.2f (velocity %.3f, gravity %.5f), crouched %.2f higher, falls %.2f unharmed; "
		"jumps up %.2f at most, drops %.2f; walks up slopes of normal %.2f", nav.jump_height, velocity, global_gravity,
		nav.crouch_gain, harmful, nav.up_maximum, nav.safe_drop, nav.minimum_normal_k);
}

real bots_nav_jump_height(void)
{
	return nav.biped_known ? nav.jump_height : 0.6f;
}

/* ---------- the regions */

static long nav_find(long surface_index)
{
	while (nav.parent[surface_index] != surface_index)
	{
		nav.parent[surface_index] = nav.parent[nav.parent[surface_index]];
		surface_index = nav.parent[surface_index];
	}
	return surface_index;
}

static boolean nav_begin(void)
{
	struct structure_bsp const *structure = global_structure_bsp_get();
	struct collision_bsp const *bsp;
	long index;

	if (!structure || structure->collision_bsp.count <= 0 || structure->pathfinding_surfaces.count <= 0)
		return FALSE;
	nav.structure = structure;
	bsp = nav_bsp();
	nav.surface_count = MIN((long)bsp->surfaces.count, (long)structure->pathfinding_surfaces.count);
	if (nav.surface_count <= 0)
		return FALSE;
	nav.region = (long *)malloc(sizeof(long) * (size_t)nav.surface_count);
	nav.parent = (long *)malloc(sizeof(long) * (size_t)nav.surface_count);
	nav.ramp = (byte *)nav_zeroed((size_t)nav.surface_count, 1);
	/* port: (the surfaces closed to the regions: bots.c's doors) */
	if (nav.closed_count)
	{
		nav.closed_map = (byte *)nav_zeroed((size_t)nav.surface_count, 1);
		for (index = 0; nav.closed_map && index < nav.closed_count; index++)
		{
			if (nav.closed[index] >= 0 && nav.closed[index] < nav.surface_count)
				nav.closed_map[nav.closed[index]] = 1;
		}
	}
	/* (the grid's and the jumps' memory taken as their steps begin, each a
	tick of its own: all at once was the making's longest tick) */
	if (!nav.region || !nav.parent || !nav.ramp)
	{
		platform_log("bots: nav: no memory for %ld surfaces", nav.surface_count);
		nav_free();
		return FALSE;
	}
	for (index = 0; index < nav.surface_count; index++)
	{
		nav.parent[index] = index;
		nav.region[index] = NONE;
	}
	nav.cursor = 0;
	return TRUE;
}

/* the grid's memory (its first step), the jumps' (theirs): FALSE for none */
static boolean nav_grid_begin(void)
{
	long index;

	nav.entry_capacity = nav.surface_count * 10 + 64;
	nav.entry_surface = (long *)malloc(sizeof(long) * (size_t)nav.entry_capacity);
	nav.entry_next = (long *)malloc(sizeof(long) * (size_t)nav.entry_capacity);
	nav.extents = (real *)malloc(sizeof(real) * 4 * (size_t)nav.surface_count);
	if (!nav.entry_surface || !nav.entry_next || !nav.extents)
		return FALSE;
	for (index = 0; index < NAV_BUCKETS; index++)
		nav.buckets[index] = NONE;
	return TRUE;
}

static boolean nav_edges_begin(void)
{
	long index;

	nav.candidates = (struct nav_candidate *)malloc(sizeof(struct nav_candidate) * NAV_CANDIDATES);
	nav.slots = (long *)malloc(sizeof(long) * NAV_CANDIDATE_SLOTS);
	if (!nav.candidates || !nav.slots)
		return FALSE;
	for (index = 0; index < NAV_CANDIDATE_SLOTS; index++)
		nav.slots[index] = NONE;
	return TRUE;
}

/* whether a surface is one the biped walks on though not one of the AI's
walkable ones: facing up, no steeper than the biped climbs (a ramp) */
static boolean nav_ramp_surface(struct collision_bsp const *bsp, long surface_index)
{
	real_point3d corners[NAV_CORNERS];
	real_vector3d normal = { 0.0f, 0.0f, 0.0f };
	long count, index, previous;
	real length;

	if (surface_index < 0 || surface_index >= nav.surface_count || nav_walkable(surface_index) || nav_closed(surface_index))
		return FALSE;
	count = nav_corners(bsp, surface_index, corners, NULL);
	if (count < 3)
		return FALSE;
	for (index = 0, previous = count - 1; index < count; previous = index++)
	{
		real_point3d const *a = &corners[previous], *b = &corners[index];

		normal.i += (a->y - b->y) * (a->z + b->z);
		normal.j += (a->z - b->z) * (a->x + b->x);
		normal.k += (a->x - b->x) * (a->y + b->y);
	}
	length = (real)sqrt(normal.i * normal.i + normal.j * normal.j + normal.k * normal.k);
	/* (the ring's turn: a surface's corners go round it one way, seen from
	its front; up-facing either way taken, the steepness the measure) */
	return length > 1e-4f && (real)fabs(normal.k) / length >= nav.minimum_normal_k;
}

/* a surface the regions take: walkable or a ramp, with room above it (the
level half a biped's height over its middle closes it: a floor going on
under a wall, which joined rooms the wall parts - Chiron TL34's) */
static boolean nav_standable(long surface_index)
{
	return surface_index >= 0 && surface_index < nav.surface_count && nav.ramp[surface_index] != 2 &&
		!nav_closed(surface_index) && (nav.ramp[surface_index] == 1 || nav_walkable(surface_index));
}

#define NAV_ROOFS_A_TICK 16
static void nav_roof_test(struct collision_bsp const *bsp, long surface_index)
{
	real_point3d corners[NAV_CORNERS], middle = { 0.0f, 0.0f, 0.0f };
	real_vector3d up = { 0.0f, 0.0f, 0.35f };
	struct collision_result collision;
	long count, corner;

	count = nav_corners(bsp, surface_index, corners, NULL);
	if (count < 3)
		return;
	for (corner = 0; corner < count; corner++)
	{
		middle.x += corners[corner].x / (real)count;
		middle.y += corners[corner].y / (real)count;
		middle.z += corners[corner].z / (real)count;
	}
	middle.z += 0.05f;
	if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_back_facing_surfaces_bit), &middle, &up, NONE, &collision))
	{
		nav.ramp[surface_index] = 2;
		nav.roofed_count++;
	}
}

/* a step of the unions: each walkable surface with its walkable neighbours,
and a ramp with its walkable or ramp neighbours; then the regions numbered
(the walkable surfaces'), their sizes */
static boolean nav_regions_step(void)
{
	struct collision_bsp const *bsp = nav_bsp();
	long last = MIN(nav.cursor + NAV_REGIONS_A_TICK, nav.surface_count);

	/* (the ramps first, a step a tick: what joins a surface's neighbours
	needs them all) */
	if (nav.ramp_cursor < nav.surface_count)
	{
		long end = MIN(nav.ramp_cursor + NAV_REGIONS_A_TICK, nav.surface_count);

		for (; nav.ramp_cursor < end; nav.ramp_cursor++)
		{
			if (nav_ramp_surface(bsp, nav.ramp_cursor))
			{
				nav.ramp[nav.ramp_cursor] = 1;
				nav.ramp_count++;
			}
		}
		return FALSE;
	}
	/* (then the room above each, a step a tick: a ray each) */
	if (nav.roof_cursor < nav.surface_count)
	{
		long end = nav.roof_cursor, tested = 0;

		for (; nav.roof_cursor < nav.surface_count && tested < NAV_ROOFS_A_TICK; nav.roof_cursor++)
		{
			if (nav.ramp[nav.roof_cursor] == 1 || nav_walkable(nav.roof_cursor))
			{
				nav_roof_test(bsp, nav.roof_cursor);
				tested++;
			}
		}
		(void)end;
		return FALSE;
	}

	for (; nav.cursor < last; nav.cursor++)
	{
		real_point3d corners[NAV_CORNERS];
		long neighbours[NAV_CORNERS];
		long count, corner;

		if (!nav_standable(nav.cursor))
			continue;
		count = nav_corners(bsp, nav.cursor, corners, neighbours);
		for (corner = 0; corner < count; corner++)
		{
			if (nav_standable(neighbours[corner]))
			{
				long a = nav_find(nav.cursor), b = nav_find(neighbours[corner]);

				if (a != b)
				{
					nav.parent[MAX(a, b)] = MIN(a, b);
					if (nav.ramp[nav.cursor] || nav.ramp[neighbours[corner]])
						nav.ramp_joins++;
				}
			}
		}
	}
	if (nav.cursor < nav.surface_count)
		return FALSE;
	{
		long index;
		long *sizes;

		nav.region_count = 0;
		nav.walkable_count = 0;
		for (index = 0; index < nav.surface_count; index++)
		{
			long root;

			if (!nav_walkable(index) || nav.ramp[index] == 2)
				continue;
			nav.walkable_count++;
			root = nav_find(index);
			if (nav.region[root] == NONE)
				nav.region[root] = nav.region_count++;
			nav.region[index] = nav.region[root];
		}
		/* (a ramp joined to walkable ground is in its region: a bot stands
		on one, a goal lies on one; one alone, in none) */
		for (index = 0; index < nav.surface_count; index++)
		{
			long root;

			if (nav.ramp[index] != 1)
				continue;
			root = nav_find(index);
			nav.region[index] = nav.region[root];
		}
		sizes = (long *)nav_zeroed((size_t)MAX(nav.region_count, 1), sizeof(long));
		if (sizes)
		{
			for (index = 0; index < nav.surface_count; index++)
			{
				if (nav.region[index] != NONE)
					sizes[nav.region[index]]++;
			}
			for (index = 0; index < nav.region_count; index++)
			{
				if (sizes[index] > nav.largest_region_size)
				{
					nav.largest_region_size = sizes[index];
					nav.largest_region = index;
				}
			}
			/* (debug: HALO_BOT_NAV_LOG, each region's size and extent) */
			if (getenv("HALO_BOT_NAV_LOG"))
			{
				long region;

				for (region = 0; region < nav.region_count; region++)
				{
					real_point3d low = { REAL_MAX, REAL_MAX, REAL_MAX }, high = { -REAL_MAX, -REAL_MAX, -REAL_MAX };

					for (index = 0; index < nav.surface_count; index++)
					{
						real_point3d corners[NAV_CORNERS];
						long count, corner;

						if (nav.region[index] != region)
							continue;
						count = nav_corners(bsp, index, corners, NULL);
						for (corner = 0; corner < count; corner++)
						{
							low.x = MIN(low.x, corners[corner].x);
							low.y = MIN(low.y, corners[corner].y);
							low.z = MIN(low.z, corners[corner].z);
							high.x = MAX(high.x, corners[corner].x);
							high.y = MAX(high.y, corners[corner].y);
							high.z = MAX(high.z, corners[corner].z);
						}
					}
					platform_log("bots: nav: region %ld: %ld surfaces, (%.1f %.1f %.1f) to (%.1f %.1f %.1f)", region, sizes[region],
						low.x, low.y, low.z, high.x, high.y, high.z);
				}
			}
			free(sizes);
		}
		/* (debug: HALO_BOT_NAV_DUMP=1, every surface of the level's
		collision in halo.log: its region, whether a ramp and walkable, its
		corners) */
		if (getenv("HALO_BOT_NAV_DUMP"))
		{
			for (index = 0; index < (long)bsp->surfaces.count; index++)
			{
				real_point3d corners[NAV_CORNERS];
				long count = nav_corners(bsp, index, corners, NULL), corner, used;
				boolean inside = index < nav.surface_count;
				char line[NAV_CORNERS * 32 + 64];

				used = snprintf(line, sizeof(line), "%ld %ld %d %d", index, inside ? nav.region[index] : NONE,
					inside ? (int)nav.ramp[index] : 0, inside ? (int)nav_walkable(index) : 0);
				for (corner = 0; corner < count && used < (long)sizeof(line) - 40; corner++)
					used += snprintf(line + used, sizeof(line) - (size_t)used, " %.3f %.3f %.3f", corners[corner].x,
						corners[corner].y, corners[corner].z);
				platform_log("bots: navdump %s", line);
			}
		}
	}
	free(nav.parent);
	nav.parent = NULL;
	nav.cursor = 0;
	return TRUE;
}

/* ---------- the grid */

static boolean nav_grid_step(void)
{
	struct collision_bsp const *bsp = nav_bsp();
	long last = MIN(nav.cursor + NAV_GRID_A_TICK, nav.surface_count);

	for (; nav.cursor < last && nav.work < NAV_GRID_WORK_A_TICK; nav.cursor++)
	{
		real_point3d corners[NAV_CORNERS];
		long count, corner, ix, iy;
		real low_x = REAL_MAX, low_y = REAL_MAX, high_x = -REAL_MAX, high_y = -REAL_MAX;

		if (nav.region[nav.cursor] == NONE)
			continue;
		count = nav_corners(bsp, nav.cursor, corners, NULL);
		if (count < 3)
			continue;
		for (corner = 0; corner < count; corner++)
		{
			low_x = MIN(low_x, corners[corner].x);
			low_y = MIN(low_y, corners[corner].y);
			high_x = MAX(high_x, corners[corner].x);
			high_y = MAX(high_y, corners[corner].y);
		}
		nav.extents[nav.cursor * 4 + 0] = low_x;
		nav.extents[nav.cursor * 4 + 1] = low_y;
		nav.extents[nav.cursor * 4 + 2] = high_x;
		nav.extents[nav.cursor * 4 + 3] = high_y;
		/* (a surface over a great many cells - a level's whole floor - in
		its cells all the same: at most 32 by 32) */
		for (ix = nav_cell(low_x); ix <= nav_cell(high_x) && ix - nav_cell(low_x) < 32; ix++)
		{
			for (iy = nav_cell(low_y); iy <= nav_cell(high_y) && iy - nav_cell(low_y) < 32; iy++)
			{
				unsigned long bucket = nav_bucket(ix, iy);

				if (nav.entry_count >= nav.entry_capacity)
				{
					long capacity = nav.entry_capacity * 2;
					long *surfaces = (long *)realloc(nav.entry_surface, sizeof(long) * (size_t)capacity);
					long *nexts = surfaces ? (long *)realloc(nav.entry_next, sizeof(long) * (size_t)capacity) : NULL;

					if (surfaces)
						nav.entry_surface = surfaces;
					if (!surfaces || !nexts)
						return TRUE;
					nav.entry_next = nexts;
					nav.entry_capacity = capacity;
				}
				nav.work++;
				nav.entry_surface[nav.entry_count] = nav.cursor;
				nav.entry_next[nav.entry_count] = nav.buckets[bucket];
				nav.buckets[bucket] = nav.entry_count++;
			}
		}
	}
	if (nav.cursor < nav.surface_count)
		return FALSE;
	nav.cursor = 0;
	return TRUE;
}

/* the walkable surface under a point across nearest its height (within
`above` over it and `below` under it), NONE for none, its height in *z */
static long nav_ground_at(real x, real y, real z, real above, real below, long except, real *ground_z)
{
	struct collision_bsp const *bsp = nav_bsp();
	unsigned long bucket = nav_bucket(nav_cell(x), nav_cell(y));
	long entry, best = NONE;
	real best_off = REAL_MAX;

	for (entry = nav.buckets[bucket]; entry != NONE; entry = nav.entry_next[entry])
	{
		long surface_index = nav.entry_surface[entry];

		nav.work++;
		real_point3d corners[NAV_CORNERS];
		long count;
		real height;

		if (surface_index == except || x < nav.extents[surface_index * 4 + 0] || y < nav.extents[surface_index * 4 + 1] ||
			x > nav.extents[surface_index * 4 + 2] || y > nav.extents[surface_index * 4 + 3])
		{
			continue;
		}
		count = nav_corners(bsp, surface_index, corners, NULL);
		if (count < 3 || !nav_surface_height(corners, count, x, y, &height))
			continue;
		if (height > z + above || height < z - below)
			continue;
		/* (the highest under the reach above, as a biped lands on the first
		it comes down onto: the nearest above or below, the higher first) */
		if (fabs(height - z) < best_off)
		{
			best_off = (real)fabs(height - z);
			best = surface_index;
			*ground_z = height;
		}
	}
	return best;
}

/* ---------- the jumps found */

static void nav_candidate_add(struct nav_candidate const *candidate)
{
	unsigned long key = (unsigned long)candidate->from_region * 2654435761UL ^ (unsigned long)candidate->to_region * 40503UL ^
		(unsigned long)(long)floor(candidate->edge.x / NAV_PLACE) * 73856093UL ^
		(unsigned long)(long)floor(candidate->edge.y / NAV_PLACE) * 19349663UL ^ (unsigned long)candidate->kind * 83492791UL;
	long slot = (long)(key & (NAV_CANDIDATE_SLOTS - 1)), probes;

	for (probes = 0; probes < 32; probes++, slot = (slot + 1) & (NAV_CANDIDATE_SLOTS - 1))
	{
		struct nav_candidate *other;

		if (nav.slots[slot] == NONE)
		{
			if (nav.candidate_count >= NAV_CANDIDATES)
			{
				nav.dropped++;
				return;
			}
			nav.candidates[nav.candidate_count] = *candidate;
			nav.slots[slot] = nav.candidate_count++;
			return;
		}
		other = &nav.candidates[nav.slots[slot]];
		if (other->from_region == candidate->from_region && other->to_region == candidate->to_region &&
			other->kind == candidate->kind && (long)floor(other->edge.x / NAV_PLACE) == (long)floor(candidate->edge.x / NAV_PLACE) &&
			(long)floor(other->edge.y / NAV_PLACE) == (long)floor(candidate->edge.y / NAV_PLACE))
		{
			/* (the shorter way across kept) */
			if (candidate->distance < other->distance)
				*other = *candidate;
			return;
		}
	}
	nav.dropped++;
}

/* port: (a Halo 2 level) whether a surface stands on edge (a wall, a
step's riser): its corners' plane nearer upright than lying */
static boolean nav_steep(struct collision_bsp const *bsp, long surface_index)
{
	real_point3d corners[NAV_CORNERS];
	real_vector3d normal = { 0.0f, 0.0f, 0.0f };
	long count = nav_corners(bsp, surface_index, corners, NULL), index, previous;
	real length;

	nav.work++;
	if (count < 3)
		return TRUE;
	for (index = 0, previous = count - 1; index < count; previous = index++)
	{
		real_point3d const *a = &corners[previous], *b = &corners[index];

		normal.i += (a->y - b->y) * (a->z + b->z);
		normal.j += (a->z - b->z) * (a->x + b->x);
		normal.k += (a->x - b->x) * (a->y + b->y);
	}
	length = (real)sqrt(normal.i * normal.i + normal.j * normal.j + normal.k * normal.k);
	return length < 1e-6f || (real)fabs(normal.k) / length < 0.5f;
}

/* port: (a Halo 2 level) whether a walkable riser beside an edge is a
step's (it joins ground at another height: the next tread) or only a
ledge's rim - the level builder makes a short upright face walkable, a
slab's edge too (Warlock's raised floors about its middle): the edge to
the rim is open, the ground beyond looked for. Two of the riser's pieces
looked through */
static boolean nav_rim(struct collision_bsp const *bsp, long riser, long from, real edge_z)
{
	long pieces[3] = { riser, NONE, NONE }, piece_count = 1, piece;

	if (!nav.h2 || !nav_steep(bsp, riser))
		return FALSE;
	for (piece = 0; piece < piece_count; piece++)
	{
		real_point3d corners[NAV_CORNERS];
		long neighbours[NAV_CORNERS];
		long count = nav_corners(bsp, pieces[piece], corners, neighbours), corner;

		for (corner = 0; corner < count; corner++)
		{
			long next = neighbours[corner], other;

			if (next == from || next == pieces[0] || next == pieces[1] || !nav_standable(next))
				continue;
			if (nav_steep(bsp, next))
			{
				if (piece_count < (long)NUMBEROF(pieces))
					pieces[piece_count++] = next;
				continue;
			}
			/* (a tread at another height: a step) */
			{
				real_point3d tread[NAV_CORNERS];
				long tread_count = nav_corners(bsp, next, tread, NULL);
				real z = 0.0f;

				for (other = 0; other < tread_count; other++)
					z += tread[other].z / (real)MAX(tread_count, 1);
				if (tread_count >= 3 && fabs(z - edge_z) > 0.1f)
					return FALSE;
			}
		}
	}
	return TRUE;
}

/* a step of the surfaces' open edges: the ground beyond each looked for */
static boolean nav_edges_step(void)
{
	static real const steps[] = { 0.45f, 0.9f, 1.5f, 2.1f, 2.4f, 2.7f, 3.0f, 3.3f, 3.6f, 4.0f, 4.5f };
	/* (Halo CE's: the first four; a Halo 2 level's running jumps, all) */
	long step_count = nav.long_jumps ? (long)NUMBEROF(steps) : 4;
	struct collision_bsp const *bsp = nav_bsp();
	long last = MIN(nav.cursor + NAV_EDGES_A_TICK, nav.surface_count);

	if (nav.work >= NAV_EDGES_WORK_A_TICK)
		return FALSE;

	for (; nav.cursor < last && nav.work < NAV_EDGES_WORK_A_TICK; nav.cursor++, nav.edge_cursor = 0)
	{
		real_point3d corners[NAV_CORNERS], middle = { 0.0f, 0.0f, 0.0f };
		long neighbours[NAV_CORNERS];
		long count, corner, from_region = nav.region[nav.cursor];

		if (from_region == NONE)
			continue;
		count = nav_corners(bsp, nav.cursor, corners, neighbours);
		if (count < 3)
			continue;
		/* port: (a Halo 2 level) a riser is not jumped from: its rim's
		ground is, beyond it */
		if (nav.h2 && nav_steep(bsp, nav.cursor))
			continue;
		for (corner = 0; corner < count; corner++)
		{
			middle.x += corners[corner].x / (real)count;
			middle.y += corners[corner].y / (real)count;
			middle.z += corners[corner].z / (real)count;
		}
		/* (an edge at a time, the tick's work allowing: a surface of many
		long open edges over a crowded grid, Sidewinder's, took a ms) */
		for (corner = nav.edge_cursor; corner < count; corner++)
		{
			real_point3d const *a = &corners[corner], *b = &corners[(corner + 1) % count];
			real dx = b->x - a->x, dy = b->y - a->y, length = (real)sqrt(dx * dx + dy * dy);
			real_vector3d out;
			long samples, sample;

			if (nav.work >= NAV_EDGES_WORK_A_TICK)
			{
				nav.edge_cursor = corner;
				return FALSE;
			}

			/* (an edge to another walkable surface, or a ramp, is walked
			across) */
			if ((nav_standable(neighbours[corner]) && !nav_rim(bsp, neighbours[corner], nav.cursor, (a->z + b->z) * 0.5f)) ||
				length < 0.3f)
			{
				continue;
			}
			out.i = dy / length;
			out.j = -dx / length;
			out.k = 0.0f;
			if ((middle.x - a->x) * out.i + (middle.y - a->y) * out.j > 0.0f)
			{
				out.i = -out.i;
				out.j = -out.j;
			}
			samples = PIN((long)(length / 1.5f) + 1, 1, 4);
			for (sample = 0; sample < samples; sample++)
			{
				real along = ((real)sample + 0.5f) / (real)samples;
				struct nav_candidate candidate;
				long step;
				/* port: (a running jump's) the ground under the gap first
				found, how far below the edge (none: REAL_MAX) */
				real below = REAL_MAX;

				candidate.edge.x = a->x + (b->x - a->x) * along;
				candidate.edge.y = a->y + (b->y - a->y) * along;
				candidate.edge.z = a->z + (b->z - a->z) * along;
				for (step = 0; step < step_count; step++)
				{
					real x = candidate.edge.x + out.i * steps[step], y = candidate.edge.y + out.j * steps[step], z;
					long surface_index = nav_ground_at(x, y, candidate.edge.z, nav.up_maximum, nav.safe_drop, nav.cursor, &z);
					long to_region;
					real rise;
					boolean running = FALSE;

					if (surface_index == NONE)
						continue;
					to_region = nav.region[surface_index];
					rise = z - candidate.edge.z;
					/* port: (a Halo 2 level) past the drop beside the edge,
					higher ground across the gap a running jump reaches: a
					platform, the floor beyond a pit; the gap's own floor
					and the edge's own region looked past) */
					if (below != REAL_MAX)
					{
						/* (and the fall after the jump's rise unharmed) */
						if (to_region == from_region || rise < below + 0.8f || rise < nav.jump_height - nav.safe_drop)
							continue;
						if (steps[step] > nav_long_reach(rise))
							break;
						running = TRUE;
					}
					/* (ground beside the edge, a step's height: walked onto
					already, or the wall's foot's own floor) */
					else if (to_region == from_region && fabs(rise) < NAV_SAME_REGION_RISE)
						break;
					/* (up and across far: none; a level gap a short way only;
					port: a Halo 2 level's running jump, as far as it carries) */
					else if ((rise > 0.25f && steps[step] > 1.6f) || (fabs(rise) <= 0.25f && steps[step] > 1.6f))
					{
						if (steps[step] > nav_long_reach(rise) || rise < nav.jump_height - nav.safe_drop)
							break;
						running = TRUE;
					}
					candidate.from_surface = nav.cursor;
					candidate.to_surface = surface_index;
					candidate.from_region = from_region;
					candidate.to_region = to_region;
					candidate.out = out;
					candidate.over.x = x;
					candidate.over.y = y;
					candidate.over.z = z;
					candidate.landing = candidate.over;
					candidate.distance = steps[step];
					candidate.rise = rise;
					candidate.kind = rise > 0.25f ? _bots_hop_jump_up : rise < -0.5f ? _bots_hop_drop : _bots_hop_gap;
					candidate.running = running;
					/* (the landing a little further on, when that is on it too) */
					{
						real further_z;
						long further = nav_ground_at(x + out.i * 0.35f, y + out.j * 0.35f, z, 0.3f, 0.3f, NONE, &further_z);

						if (further == surface_index || (further != NONE && nav.region[further] == to_region))
						{
							candidate.landing.x = x + out.i * 0.35f;
							candidate.landing.y = y + out.j * 0.35f;
							candidate.landing.z = further_z;
						}
					}
					nav_candidate_add(&candidate);
					/* port: (a Halo 2 level: a drop beside the edge, and on
					across for a running jump over it) */
					if (nav.long_jumps && !running && rise < -0.5f)
					{
						below = rise;
						continue;
					}
					break;
				}
			}
		}
	}
	if (nav.cursor < nav.surface_count)
		return FALSE;
	nav.cursor = 0;
	return TRUE;
}

/* ---------- the jumps tested */

static boolean nav_ray(real_point3d const *from, real_point3d const *to)
{
	struct collision_result collision;
	real_vector3d vector = { to->x - from->x, to->y - from->y, to->z - from->z };

	return !collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_back_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
		FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit), from, &vector, NONE, &collision);
}

/* (the surface nav_region_below found last) */
static long nav_below_surface;

/* the ground under a point (rays: the level alone), its walkable region,
NONE for none */
static long nav_region_below(real_point3d const *point, real depth, real *z)
{
	struct collision_result collision;
	real_point3d start = *point;
	real_vector3d down = { 0.0f, 0.0f, -depth };

	start.z += 0.3f;
	down.k -= 0.3f;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
		&start, &down, NONE, &collision) || collision.type != _collision_result_structure)
	{
		return NONE;
	}
	*z = collision.point.z;
	nav_below_surface = collision.surface_index;
	return collision.surface_index >= 0 && collision.surface_index < nav.surface_count ? nav.region[collision.surface_index] : NONE;
}

/* a jump's rays: where it is taken from (on the ground of its region, back
from the edge), room to rise there, over the lip at the landing's height (a
railing in the way of a walk off it, cleared by a jump), nothing between
the edge and the ground below it, room to stand at the landing; the hop
made of it. FALSE for none */
static boolean nav_candidate_test(struct nav_candidate const *candidate, struct bots_nav_hop *hop)
{
	long takeoff_surface = candidate->from_surface;
	real_point3d takeoff, a, b;
	real z, top;
	boolean needs_jump = FALSE;
	long region;

	takeoff.x = candidate->edge.x - candidate->out.i * 0.35f;
	takeoff.y = candidate->edge.y - candidate->out.j * 0.35f;
	takeoff.z = candidate->edge.z;
	region = nav_region_below(&takeoff, 0.6f, &z);
	if (region != candidate->from_region || fabs(z - candidate->edge.z) > 0.35f)
	{
		takeoff.x = candidate->edge.x - candidate->out.i * 0.15f;
		takeoff.y = candidate->edge.y - candidate->out.j * 0.15f;
		region = nav_region_below(&takeoff, 0.6f, &z);
		if (region != candidate->from_region || fabs(z - candidate->edge.z) > 0.35f)
			return FALSE;
	}
	takeoff.z = z;
	/* (the landing's ground, and room to stand there: a biped's height) */
	region = nav_region_below(&candidate->landing, 0.6f, &z);
	if (region != candidate->to_region || fabs(z - candidate->landing.z) > 0.35f)
		return FALSE;
	a = candidate->landing;
	a.z = z + 0.1f;
	b = a;
	b.z += 0.65f;
	if (!nav_ray(&a, &b))
		return FALSE;
	/* port: (a Halo 2 level) a running jump: taken from a run up further
	back on its ground, as far as there is (two units at most); room to rise
	at the edge, and the arc over the gap clear - up to over the higher of
	the two floors, across, and down onto the landing */
	if (candidate->running)
	{
		static real const backs[] = { 2.0f, 1.4f, 0.9f };
		real_point3d top_middle, top_edge;
		long back;

		for (back = 0; back < (long)NUMBEROF(backs); back++)
		{
			real_point3d run = { candidate->edge.x - candidate->out.i * backs[back], candidate->edge.y - candidate->out.j * backs[back],
				candidate->edge.z };
			real run_z;

			if (nav_region_below(&run, 0.6f, &run_z) != candidate->from_region || fabs(run_z - takeoff.z) > 0.35f)
				continue;
			a = run;
			a.z = run_z + 0.3f;
			b = takeoff;
			b.z += 0.3f;
			if (!nav_ray(&a, &b))
				continue;
			takeoff = run;
			takeoff.z = run_z;
			takeoff_surface = nav_below_surface;
			break;
		}
		top = MAX(candidate->edge.z, candidate->landing.z) + 0.5f;
		top = MIN(top, candidate->edge.z + nav.jump_height * 0.9f);
		top_edge = candidate->edge;
		top_edge.z = top;
		top_middle.x = (candidate->edge.x + candidate->landing.x) * 0.5f;
		top_middle.y = (candidate->edge.y + candidate->landing.y) * 0.5f;
		top_middle.z = top;
		a = candidate->edge;
		a.z += 0.3f;
		b = candidate->landing;
		b.z += 0.3f;
		if (!nav_ray(&a, &top_edge) || !nav_ray(&top_edge, &top_middle) || !nav_ray(&top_middle, &b))
			return FALSE;
		needs_jump = TRUE;
	}
	else if (candidate->kind == _bots_hop_jump_up)
	{
		/* (room to rise at the edge, up to over the landing's floor with
		the body; then across at a knee's height over it) */
		top = candidate->landing.z + 0.75f;
		a = takeoff;
		a.z += 0.3f;
		b = takeoff;
		b.z = top;
		if (!nav_ray(&a, &b))
			return FALSE;
		a = takeoff;
		a.z = candidate->landing.z + 0.3f;
		b = candidate->landing;
		b.z += 0.3f;
		if (!nav_ray(&a, &b))
			return FALSE;
		needs_jump = TRUE;
	}
	else
	{
		/* (off the edge at a knee's height; else over a railing a jump
		clears) */
		a = takeoff;
		a.z += 0.3f;
		b = candidate->over;
		b.z = takeoff.z + 0.3f;
		if (!nav_ray(&a, &b))
		{
			a.z = takeoff.z + MIN(nav.jump_height * 0.8f, 0.8f);
			b.z = a.z;
			if (!nav_ray(&a, &b))
				return FALSE;
			/* (the fall after a hop is the higher: unharmed still) */
			if (-candidate->rise + nav.jump_height > nav.safe_drop)
				return FALSE;
			needs_jump = TRUE;
		}
		/* (down to the ground beyond: nothing between) */
		a = b;
		b = candidate->landing;
		b.z += 0.15f;
		if (candidate->rise < -0.3f && !nav_ray(&a, &b))
			return FALSE;
		if (candidate->kind == _bots_hop_gap && candidate->distance > 0.8f)
			needs_jump = TRUE;
	}
	csmemset(hop, 0, sizeof(*hop));
	hop->kind = candidate->kind;
	hop->needs_jump = needs_jump;
	hop->teleporter_index = NONE;
	hop->entrance = takeoff;
	hop->entrance_surface_index = takeoff_surface;
	hop->exit = candidate->landing;
	hop->exit_surface_index = candidate->to_surface;
	hop->edge = candidate->edge;
	hop->running = candidate->running;
	hop->cost = nav_distance3d(&takeoff, &candidate->landing) + 1.0f;
	return TRUE;
}

static boolean nav_tests_step(void)
{
	long tests;

	/* port: (a Halo 2 level: its running jumps more to test, two a tick) */
	for (tests = 0; tests < NAV_TESTS_A_TICK * (nav.long_jumps ? 2 : 1) && nav.cursor < nav.candidate_count * 2; nav.cursor++)
	{
		/* (those between regions first, those within one after) */
		long index = nav.cursor % nav.candidate_count;
		boolean joining_pass = nav.cursor < nav.candidate_count;
		struct nav_candidate const *candidate = &nav.candidates[index];
		struct bots_nav_hop hop;

		if ((candidate->from_region != candidate->to_region) != joining_pass)
			continue;
		tests++;
		nav.tested++;
		if (nav.hop_count >= BOTS_NAV_MAXIMUM_HOPS)
		{
			nav.dropped++;
			continue;
		}
		if (!nav_candidate_test(candidate, &hop))
		{
			nav.rejected++;
			continue;
		}
		nav.hops[nav.hop_count++] = hop;
		nav.kept_by_kind[hop.kind]++;
		if (candidate->from_region != candidate->to_region)
			nav.kept_joining++;
		/* (debug: HALO_BOT_NAV_LOG, each jump kept) */
		if (getenv("HALO_BOT_NAV_LOG"))
			platform_log("bots: nav: hop %ld %s%s%s from (%.2f %.2f %.2f) r%ld to (%.2f %.2f %.2f) r%ld, %.2f across, %+.2f",
				nav.hop_count, hop.kind == _bots_hop_jump_up ? "up" : hop.kind == _bots_hop_drop ? "drop" : "gap",
				hop.needs_jump ? " (jumped)" : "", hop.running ? " (running)" : "", hop.entrance.x, hop.entrance.y, hop.entrance.z, candidate->from_region,
				hop.exit.x, hop.exit.y, hop.exit.z, candidate->to_region, candidate->distance, candidate->rise);
	}
	return nav.cursor >= nav.candidate_count * 2;
}

/* ---------- the hops by region */

/* port: (a Halo 2 level) the jumps into a region no hop leads back out of
to the level's largest region (its main floor): a ledge, a pit, a slab's
top - a jump there strands its bot (Ascension's, once the running jumps
and the rims' drops were found): left out of the ways, unless the bot is
stranded already. The regions that reach the largest found backwards over
the hops (a lift, a teleporter, a drop out of it) */
static void nav_mark_traps(void)
{
	byte *home;
	long index, traps = 0;
	boolean grown = TRUE;

	if (!nav.h2 || nav.region_count <= 1 || nav.largest_region < 0 || nav.largest_region >= nav.region_count)
		return;
	home = (byte *)nav_zeroed((size_t)nav.region_count, 1);
	if (!home)
		return;
	home[nav.largest_region] = 1;
	while (grown)
	{
		grown = FALSE;
		for (index = 0; index < nav.hop_count; index++)
		{
			long from = nav.hop_from_region[index], to = nav.hop_to_region[index];

			if (from != NONE && to != NONE && home[to] && !home[from] &&
				!(nav.hops[index].failures >= 3 && !nav.hops[index].successes))
			{
				home[from] = 1;
				grown = TRUE;
			}
		}
	}
	for (index = 0; index < nav.hop_count; index++)
	{
		long from = nav.hop_from_region[index], to = nav.hop_to_region[index];
		struct bots_nav_hop *hop = &nav.hops[index];

		hop->trap = hop->kind >= _bots_hop_jump_up && hop->kind <= _bots_hop_gap && from != NONE && to != NONE && home[from] &&
			!home[to];
		traps += hop->trap;
	}
	if (nav.phase == _nav_phase_done && traps != nav.traps)
		platform_log("bots: nav: %ld jumps into regions with no way back to the largest left out", traps);
	nav.traps = traps;
	free(home);
}

static void nav_index_hops(void)
{
	long index, region;
	long *counts;

	if (nav.region_first_hop)
		free(nav.region_first_hop);
	nav.region_first_hop = (long *)nav_zeroed((size_t)nav.region_count + 2, sizeof(long));
	if (!nav.region_first_hop)
		return;
	counts = nav.region_first_hop;
	for (index = 0; index < nav.hop_count; index++)
	{
		nav.hop_from_region[index] = bots_nav_region(nav.hops[index].entrance_surface_index);
		nav.hop_to_region[index] = bots_nav_region(nav.hops[index].exit_surface_index);
		if (nav.hop_from_region[index] != NONE)
			counts[nav.hop_from_region[index] + 1]++;
	}
	for (region = 0; region < nav.region_count; region++)
		counts[region + 1] += counts[region];
	/* (a counting sort: each region's hops after the earlier regions') */
	{
		long *next = (long *)nav_zeroed((size_t)nav.region_count + 1, sizeof(long));

		if (!next)
			return;
		for (region = 0; region < nav.region_count; region++)
			next[region] = counts[region];
		for (index = 0; index < nav.hop_count; index++)
		{
			long from = nav.hop_from_region[index];

			if (from != NONE)
				nav.hop_order[next[from]++] = index;
		}
		free(next);
	}
	nav.hops_indexed = TRUE;
	nav.hop_generation++;
	nav_mark_traps();
}

/* ---------- the tick's step */

void bots_nav_update(void)
{
	long now = game_time_get();

	nav.work = 0;
	switch (nav.phase)
	{
	case _nav_phase_idle:
		nav.started_tick = now;
		if (!nav_begin())
		{
			nav.phase = _nav_phase_none;
			platform_log("bots: nav: the level has no walkable surfaces");
			return;
		}
		nav.phase = _nav_phase_regions;
		break;
	case _nav_phase_regions:
		if (nav.biped_known && nav_regions_step())
		{
			nav.phase = _nav_phase_grid;
			/* (the teleporters and ladders join regions already) */
			nav_index_hops();
		}
		break;
	case _nav_phase_grid:
		if (!nav.entry_surface)
		{
			if (!nav_grid_begin())
			{
				platform_log("bots: nav: no memory for the grid");
				nav.phase = _nav_phase_none;
			}
			break;
		}
		if (nav_grid_step())
			nav.phase = _nav_phase_edges;
		break;
	case _nav_phase_edges:
		if (!nav.candidates)
		{
			if (!nav_edges_begin())
			{
				platform_log("bots: nav: no memory for the jumps");
				nav.phase = _nav_phase_none;
			}
			break;
		}
		/* (the jumps wait for the biped's) */
		if (nav.biped_known && nav_edges_step())
			nav.phase = _nav_phase_tests;
		break;
	case _nav_phase_tests:
		if (nav.candidate_count <= 0 || nav_tests_step())
		{
			nav.phase = _nav_phase_done;
			nav.made_tick = now;
			nav.routes_asked_made = nav.routes_asked;
			nav.routes_none_made = nav.routes_none;
			nav_index_hops();
			/* (the memory of the making let go) */
			free(nav.candidates);
			free(nav.slots);
			free(nav.entry_surface);
			free(nav.entry_next);
			free(nav.extents);
			nav.extents = NULL;
			nav.candidates = NULL;
			nav.slots = NULL;
			nav.entry_surface = NULL;
			nav.entry_next = NULL;
			platform_log("bots: nav: %ld walkable surfaces in %ld regions (the largest %ld surfaces; %ld ramps, %ld joins, %ld with no room above); jumps found %ld (%ld more "
				"dropped), tested %ld, kept %ld (up %ld, drops %ld, gaps %ld; %ld joining regions), %ld rejected; %ld hops with "
				"the teleporters and ladders; made in %ld ticks", nav.walkable_count, nav.region_count, nav.largest_region_size,
				MAX(nav.ramp_count, 0), nav.ramp_joins, nav.roofed_count, nav.candidate_count, nav.dropped, nav.tested,
				nav.kept_by_kind[_bots_hop_jump_up] + nav.kept_by_kind[_bots_hop_drop] + nav.kept_by_kind[_bots_hop_gap],
				nav.kept_by_kind[_bots_hop_jump_up], nav.kept_by_kind[_bots_hop_drop], nav.kept_by_kind[_bots_hop_gap],
				nav.kept_joining, nav.rejected, nav.hop_count, now - nav.started_tick);
		}
		break;
	default:
		break;
	}
}

short bots_nav_phase(void)
{
	return nav.phase;
}

boolean bots_nav_ready(void)
{
	return nav.phase >= _nav_phase_grid && nav.phase != _nav_phase_none && nav.region;
}

void bots_nav_add_teleporter(long teleporter_index, boolean ladder, real_point3d const *entrance,
	long entrance_surface_index, real_point3d const *exit, long exit_surface_index)
{
	struct bots_nav_hop *hop;

	if (nav.hop_count >= BOTS_NAV_MAXIMUM_HOPS || entrance_surface_index == NONE || exit_surface_index == NONE)
		return;
	hop = &nav.hops[nav.hop_count++];
	csmemset(hop, 0, sizeof(*hop));
	hop->kind = ladder ? _bots_hop_ladder : _bots_hop_teleporter;
	hop->teleporter_index = teleporter_index;
	hop->entrance = *entrance;
	hop->entrance_surface_index = entrance_surface_index;
	hop->exit = *exit;
	hop->exit_surface_index = exit_surface_index;
	hop->edge = *entrance;
	/* (a teleporter's a moment; a ladder's climb, a unit a second) */
	hop->cost = ladder ? 2.0f + (real)fabs(exit->z - entrance->z) : 2.0f;
	if (nav.region)
		nav_index_hops();
}

boolean bots_nav_ramp(long surface_index)
{
	return nav.ramp && nav.phase >= _nav_phase_grid && nav.phase != _nav_phase_none && surface_index >= 0 &&
		surface_index < nav.surface_count && nav.ramp[surface_index] == 1;
}

long bots_nav_region(long surface_index)
{
	if (!nav.region || nav.phase < _nav_phase_grid || nav.phase == _nav_phase_none || surface_index < 0 ||
		surface_index >= nav.surface_count)
	{
		return NONE;
	}
	return nav.region[surface_index];
}

long bots_nav_hop_count(void)
{
	return nav.hop_count;
}

struct bots_nav_hop *bots_nav_hop_get(long hop_index)
{
	return hop_index >= 0 && hop_index < nav.hop_count ? &nav.hops[hop_index] : NULL;
}

/* (a route through closed doors asked: bots_nav_route_closed; through
the hops resting after a failure: bots_nav_route_resting) */
static boolean nav_through_closed;
static boolean nav_through_resting;

boolean bots_nav_hop_usable(long hop_index, long now)
{
	struct bots_nav_hop const *hop = bots_nav_hop_get(hop_index);

	return hop && (now >= hop->rest_until_tick || nav_through_resting) && !(hop->failures >= 3 && !hop->successes) && !hop->trap &&
		(!hop->closed || nav_through_closed);
}

boolean bots_nav_close_surface(long surface_index)
{
	if (nav.phase != _nav_phase_idle || nav.closed_count >= NAV_MAXIMUM_CLOSED || surface_index < 0)
		return FALSE;
	nav.closed[nav.closed_count++] = surface_index;
	return TRUE;
}

long bots_nav_add_door(long door_index, real_point3d const *entrance, long entrance_surface_index,
	real_point3d const *edge, real_point3d const *exit, long exit_surface_index)
{
	struct bots_nav_hop *hop;

	if (nav.hop_count >= BOTS_NAV_MAXIMUM_HOPS || entrance_surface_index == NONE || exit_surface_index == NONE ||
		!nav.region)
	{
		return NONE;
	}
	hop = &nav.hops[nav.hop_count++];
	csmemset(hop, 0, sizeof(*hop));
	hop->kind = _bots_hop_door;
	hop->teleporter_index = door_index;
	hop->entrance = *entrance;
	hop->entrance_surface_index = entrance_surface_index;
	hop->exit = *exit;
	hop->exit_surface_index = exit_surface_index;
	hop->edge = *edge;
	hop->cost = nav_distance3d(entrance, exit);
	nav_index_hops();
	return nav.hop_count - 1;
}

long bots_nav_add_lift(real_point3d const *entrance, long entrance_surface_index, real_point3d const *exit,
	long exit_surface_index)
{
	struct bots_nav_hop *hop;
	long index, exit_region = bots_nav_region(exit_surface_index);

	if (nav.hop_count >= BOTS_NAV_MAXIMUM_HOPS || entrance_surface_index == NONE || exit_region == NONE ||
		bots_nav_region(entrance_surface_index) == NONE || !nav.region)
	{
		return NONE;
	}
	for (index = 0; index < nav.hop_count; index++)
	{
		if (nav.hops[index].kind == _bots_hop_lift && nav_distance3d(&nav.hops[index].entrance, entrance) < 3.0f &&
			bots_nav_region(nav.hops[index].exit_surface_index) == exit_region)
		{
			return NONE;
		}
	}
	hop = &nav.hops[nav.hop_count++];
	csmemset(hop, 0, sizeof(*hop));
	hop->kind = _bots_hop_lift;
	hop->teleporter_index = NONE;
	hop->entrance = *entrance;
	hop->entrance_surface_index = entrance_surface_index;
	hop->exit = *exit;
	hop->exit_surface_index = exit_surface_index;
	hop->edge = *entrance;
	/* (a ride a bot came out of where it goes: one success) */
	hop->successes = 1;
	hop->cost = nav_distance3d(entrance, exit) + 2.0f;
	nav_index_hops();
	return nav.hop_count - 1;
}

long bots_nav_forget_jumps_into(real_point3d const *bottom, real_point3d const *top, real radius)
{
	long index, count = 0;

	for (index = 0; index < nav.hop_count; index++)
	{
		struct bots_nav_hop *hop = &nav.hops[index];

		if (hop->kind < _bots_hop_jump_up || hop->kind > _bots_hop_gap || hop->exit.z < MIN(bottom->z, top->z) - 0.5f ||
			hop->exit.z > MAX(bottom->z, top->z) + 0.5f ||
			(nav_distance2d(&hop->exit, bottom) > radius && nav_distance2d(&hop->exit, top) > radius))
		{
			continue;
		}
		hop->failures = 3;
		hop->successes = 0;
		count++;
	}
	if (count)
	{
		nav.hop_generation++;
		nav_mark_traps();
	}
	return count;
}

void bots_nav_hop_set_closed(long hop_index, boolean closed)
{
	struct bots_nav_hop *hop = bots_nav_hop_get(hop_index);

	if (hop && hop->closed != closed)
	{
		hop->closed = closed;
		nav.hop_generation++;
	}
}

void bots_nav_hop_result(long hop_index, boolean success, long now)
{
	struct bots_nav_hop *hop = bots_nav_hop_get(hop_index);

	if (!hop)
		return;
	if (success)
	{
		hop->successes++;
		nav.hop_successes[hop->kind]++;
		return;
	}
	hop->failures++;
	nav.hop_failures[hop->kind]++;
	hop->rest_until_tick = now + TICKS_PER_SECOND * 20;
	/* (the reach known changes with it) */
	if (hop->failures >= 3 && !hop->successes)
		nav.hop_generation++;
}

long bots_nav_next_jump_from(long region, long *cursor)
{
	if (!nav.hops_indexed || !nav.region_first_hop || region < 0 || region >= nav.region_count)
		return NONE;
	while (nav.region_first_hop[region] + *cursor < nav.region_first_hop[region + 1])
	{
		long hop_index = nav.hop_order[nav.region_first_hop[region] + (*cursor)++];

		if (nav.hops[hop_index].kind >= _bots_hop_jump_up && nav.hops[hop_index].kind <= _bots_hop_gap)
			return hop_index;
	}
	return NONE;
}

/* ---------- the way between regions */

struct nav_heap_item
{
	real key;
	long hop;
};

static void nav_heap_push(struct nav_heap_item *heap, long *count, real key, long hop)
{
	long position = (*count)++;

	while (position > 0)
	{
		long parent = (position - 1) / 2;

		if (heap[parent].key <= key)
			break;
		heap[position] = heap[parent];
		position = parent;
	}
	heap[position].key = key;
	heap[position].hop = hop;
}

static struct nav_heap_item nav_heap_pop(struct nav_heap_item *heap, long *count)
{
	struct nav_heap_item top = heap[0], last = heap[--(*count)];
	long position = 0;

	for (;;)
	{
		long child = position * 2 + 1;

		if (child >= *count)
			break;
		if (child + 1 < *count && heap[child + 1].key < heap[child].key)
			child++;
		if (heap[child].key >= last.key)
			break;
		heap[position] = heap[child];
		position = child;
	}
	if (*count > 0)
		heap[position] = last;
	return top;
}

static long nav_route(long start_surface_index, real_point3d const *start, long goal_surface_index,
	real_point3d const *goal, long now, real *cost, long *door_hop);

long bots_nav_route(long start_surface_index, real_point3d const *start, long goal_surface_index,
	real_point3d const *goal, long now, real *cost)
{
	return nav_route(start_surface_index, start, goal_surface_index, goal, now, cost, NULL);
}

long bots_nav_route_closed(long start_surface_index, real_point3d const *start, long goal_surface_index,
	real_point3d const *goal, long now, long *door_hop)
{
	long hop_index;

	nav_through_closed = TRUE;
	hop_index = nav_route(start_surface_index, start, goal_surface_index, goal, now, NULL, door_hop);
	nav_through_closed = FALSE;
	return hop_index;
}

long bots_nav_route_resting(long start_surface_index, real_point3d const *start, long goal_surface_index,
	real_point3d const *goal, long now, real *cost)
{
	long hop_index;

	nav_through_resting = TRUE;
	hop_index = nav_route(start_surface_index, start, goal_surface_index, goal, now, cost, NULL);
	nav_through_resting = FALSE;
	return hop_index;
}

/* the way (port: and the first closed door on it, *door_hop: NONE for
none) */
static long nav_route(long start_surface_index, real_point3d const *start, long goal_surface_index,
	real_point3d const *goal, long now, real *cost, long *door_hop)
{
	/* (each hop, and the goal, pushed at most a few times) */
	static struct nav_heap_item heap[BOTS_NAV_MAXIMUM_HOPS * 4 + 8];
	real arrive[BOTS_NAV_MAXIMUM_HOPS];
	long first[BOTS_NAV_MAXIMUM_HOPS];
	static long first_door[BOTS_NAV_MAXIMUM_HOPS];
	long heap_count = 0, index;
	long start_region = bots_nav_region(start_surface_index), goal_region = bots_nav_region(goal_surface_index);
	real best = REAL_MAX;
	long best_first = BOTS_NAV_NO_WAY;

	if (door_hop)
		*door_hop = NONE;
	if (start_region == NONE || goal_region == NONE || start_region == goal_region || !nav.hops_indexed ||
		!nav.region_first_hop)
	{
		return NONE;
	}
	nav.routes_asked++;
	for (index = 0; index < nav.hop_count; index++)
	{
		arrive[index] = REAL_MAX;
		first[index] = NONE;
	}
	for (index = nav.region_first_hop[start_region]; index < nav.region_first_hop[start_region + 1]; index++)
	{
		long hop_index = nav.hop_order[index];
		real key;

		if (!bots_nav_hop_usable(hop_index, now) || nav.hop_to_region[hop_index] == NONE)
			continue;
		key = nav_distance3d(start, &nav.hops[hop_index].entrance) + nav.hops[hop_index].cost;
		if (key < arrive[hop_index])
		{
			arrive[hop_index] = key;
			first[hop_index] = hop_index;
			first_door[hop_index] = nav.hops[hop_index].closed ? hop_index : NONE;
			nav_heap_push(heap, &heap_count, key, hop_index);
		}
	}
	while (heap_count > 0)
	{
		struct nav_heap_item item = nav_heap_pop(heap, &heap_count);
		long to_region;

		if (item.key >= best)
			break;
		/* (the goal reached: the way's first hop) */
		if (item.hop < 0)
		{
			best = item.key;
			best_first = first[-item.hop - 1];
			if (door_hop)
				*door_hop = first_door[-item.hop - 1];
			break;
		}
		if (item.key > arrive[item.hop])
			continue;
		to_region = nav.hop_to_region[item.hop];
		if (to_region == goal_region)
		{
			real total = item.key + nav_distance3d(&nav.hops[item.hop].exit, goal);

			if (total < best && heap_count < (long)NUMBEROF(heap))
				nav_heap_push(heap, &heap_count, total, -item.hop - 1);
			continue;
		}
		for (index = nav.region_first_hop[to_region]; index < nav.region_first_hop[to_region + 1]; index++)
		{
			long hop_index = nav.hop_order[index];
			real key;

			if (!bots_nav_hop_usable(hop_index, now) || nav.hop_to_region[hop_index] == NONE)
				continue;
			key = item.key + nav_distance3d(&nav.hops[item.hop].exit, &nav.hops[hop_index].entrance) + nav.hops[hop_index].cost;
			if (key < arrive[hop_index] && heap_count < (long)NUMBEROF(heap))
			{
				arrive[hop_index] = key;
				first[hop_index] = first[item.hop];
				first_door[hop_index] = first_door[item.hop] != NONE ? first_door[item.hop] :
					nav.hops[hop_index].closed ? hop_index : NONE;
				nav_heap_push(heap, &heap_count, key, hop_index);
			}
		}
	}
	if (best_first == BOTS_NAV_NO_WAY)
		nav.routes_none++;
	else
		nav.routes_found++;
	if (cost)
		*cost = best;
	return best_first;
}

/* the regions a start region reaches, a bit each (kept for the latest few) */
static unsigned long const *nav_reach(long start_region, long now)
{
	long slot, oldest = 0, words = (nav.region_count + 31) / 32;
	long *queue;
	unsigned long *bits;
	long head = 0, tail = 0;

	for (slot = 0; slot < NAV_REACH_CACHE; slot++)
	{
		if (nav.reach[slot].bits && nav.reach[slot].start_region == start_region &&
			nav.reach[slot].hop_generation == nav.hop_generation)
		{
			nav.reach[slot].stamp = ++nav.reach_stamp;
			return nav.reach[slot].bits;
		}
		if (nav.reach[slot].stamp < nav.reach[oldest].stamp)
			oldest = slot;
	}
	if (!nav.reach[oldest].bits)
		nav.reach[oldest].bits = (unsigned long *)malloc(sizeof(unsigned long) * (size_t)MAX(words, 1));
	queue = (long *)malloc(sizeof(long) * (size_t)MAX(nav.region_count, 1));
	if (!nav.reach[oldest].bits || !queue)
	{
		if (queue)
			free(queue);
		return NULL;
	}
	bits = nav.reach[oldest].bits;
	csmemset(bits, 0, sizeof(unsigned long) * (size_t)MAX(words, 1));
	bits[start_region / 32] |= 1UL << (start_region % 32);
	queue[tail++] = start_region;
	while (head < tail)
	{
		long region = queue[head++], index;

		for (index = nav.region_first_hop[region]; index < nav.region_first_hop[region + 1]; index++)
		{
			long hop_index = nav.hop_order[index];
			long to = nav.hop_to_region[hop_index];

			/* (a hop resting now is one still: the reach is the map's) */
			if (to == NONE || (nav.hops[hop_index].failures >= 3 && !nav.hops[hop_index].successes) || nav.hops[hop_index].trap)
				continue;
			if (!(bits[to / 32] & (1UL << (to % 32))))
			{
				bits[to / 32] |= 1UL << (to % 32);
				queue[tail++] = to;
			}
		}
	}
	free(queue);
	(void)now;
	nav.reach[oldest].start_region = start_region;
	nav.reach[oldest].hop_generation = nav.hop_generation;
	nav.reach[oldest].stamp = ++nav.reach_stamp;
	return bits;
}

boolean bots_nav_reachable(long start_surface_index, long goal_surface_index, long now)
{
	long start_region = bots_nav_region(start_surface_index), goal_region = bots_nav_region(goal_surface_index);
	unsigned long const *bits;

	if (start_region == NONE || goal_region == NONE || start_region == goal_region || !nav.hops_indexed ||
		!nav.region_first_hop)
	{
		return TRUE;
	}
	bits = nav_reach(start_region, now);
	return !bits || (bits[goal_region / 32] & (1UL << (goal_region % 32))) != 0;
}

void bots_nav_report(long now)
{
	if (nav.phase != _nav_phase_done)
		return;
	platform_log("bots: nav at tick %ld: routes asked %ld, found %ld, none %ld (since the jumps were made at tick %ld: asked %ld, none %ld); "
		"hops taken/failed: teleporter %ld/%ld, ladder %ld/%ld, "
		"up %ld/%ld, drop %ld/%ld, gap %ld/%ld, door %ld/%ld, lift %ld/%ld", now, nav.routes_asked, nav.routes_found, nav.routes_none,
		nav.made_tick, nav.routes_asked - nav.routes_asked_made, nav.routes_none - nav.routes_none_made,
		nav.hop_successes[_bots_hop_teleporter], nav.hop_failures[_bots_hop_teleporter],
		nav.hop_successes[_bots_hop_ladder], nav.hop_failures[_bots_hop_ladder],
		nav.hop_successes[_bots_hop_jump_up], nav.hop_failures[_bots_hop_jump_up],
		nav.hop_successes[_bots_hop_drop], nav.hop_failures[_bots_hop_drop],
		nav.hop_successes[_bots_hop_gap], nav.hop_failures[_bots_hop_gap],
		nav.hop_successes[_bots_hop_door], nav.hop_failures[_bots_hop_door],
		nav.hop_successes[_bots_hop_lift], nav.hop_failures[_bots_hop_lift]);
}
