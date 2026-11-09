/*
BREAKABLE_SURFACES.C

*/

/* ---------- headers */

#include "cseries.h"
#include "breakable_surfaces.h"

#include "collision_bsp_definitions.h"
#include "collision_bsp.h" /* port: collision_surface_edge_ring_continues */

#include "bitmaps/bitmaps.h"
#include "cseries/errors.h"
#include "effects/material_effect_definitions.h"
#include "effects/particles.h"
#include "game/game_globals.h"
#include "math/geometry.h"
#include "math/real_math.h"
#include "objects/damage.h"
#include "objects/damage_effect_definitions.h"
#include "objects/objects.h"
#include "saved games/game_state.h"
#include "scenario/scenario.h"
#include "sound/game_sound.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/tag_groups.h"
#include "network_coop.h" /* port: port/linux/game/network_coop.c */
#include "collision_model_definitions.h" /* port: Halo 2 instances' panes */
#include "objects/object_definitions.h" /* port: (the same) */
#include "objects/damage_resistances.h" /* port: (the same) */

/* ---------- structures */

struct breakable_surface_globals
{
	boolean enabled;
	byte breakable_surface_flags[MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO][32];
	struct breakable_surface_datum breakable_surfaces[MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO][MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
};

/* ---------- prototypes */

boolean tag_index_is_group(long tag_index, long group_tag);

/* a networked break carries no damage effect (the host already dealt it).
tag 0 is the scenario, and reading it as a damage effect stops the game. */
static struct damage_breaking_effect_definition const *breakable_surface_breaking_effect(
	struct damage_data const *damage_data)
{
	static struct damage_breaking_effect_definition const none;

	if (damage_data && tag_index_is_group(damage_data->definition_index, DAMAGE_EFFECT_DEFINITION_TAG))
		return &damage_effect_definition_get(damage_data->definition_index)->breaking_effect;
	return &none;
}

/* January evaluates the j/k terms as one group in this translation unit.
   The shared helper must remain flat for its other exact consumers. */
static __inline real breakable_surface_plane_distance(
	real_plane3d const *plane,
	real_point3d const *point)
{
	return point->x * plane->n.i + (point->y * plane->n.j + point->z * plane->n.k) - plane->d;
}

static void breakable_surface_effect(
	short breakable_surface_index,
	const struct damage_data *damage_data,
	long seed_surface_index);

static boolean breakable_surface_indices_valid(
	short breakable_surface_index);

/* ---------- globals */

#ifdef HALO_LINUX
/* port: changes when a surface breaks (path_smoothing.c's memo: a
smoothing's pill tests read which surfaces are broken) */
volatile unsigned long halo_breakable_surfaces_serial;
#define HALO_BREAKABLE_SURFACE_BROKEN() (halo_breakable_surfaces_serial++)
#else
#define HALO_BREAKABLE_SURFACE_BROKEN() ((void)0)
#endif

static struct breakable_surface_globals *globals;

boolean breakable_surface_effect_enabled = TRUE;

/* port: what a structure bsp past the globals' (a scenario, from the map,
with more than MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO: the retail ones have
at most 13), or a breakable surface past MAXIMUM_BREAKABLE_SURFACES_PER_MAP
(the retail bsps have at most 32), reads and writes instead: never broken */
static struct breakable_surface_datum breakable_surface_scratch;
static byte breakable_surface_flags_scratch[32];
/* port: whether a map's malformed breakable surface was reported (once) */
static boolean warned_about_breakable_surfaces;

/* ---------- public code */

struct breakable_surface_datum *breakable_surface_get(
	short breakable_surface_index)
{
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 61, globals);
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 62, global_structure_bsp_index>=0 && global_structure_bsp_index<MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO);
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 63, breakable_surface_index>=0 && breakable_surface_index<MAXIMUM_BREAKABLE_SURFACES_PER_MAP);

	/* port: (breakable_surface_scratch) */
	if (!breakable_surface_indices_valid(breakable_surface_index))
	{
		breakable_surface_scratch.vitality = 1.0f;
		return &breakable_surface_scratch;
	}

	return &globals->breakable_surfaces[global_structure_bsp_index][breakable_surface_index];
}

void breakable_surfaces_initialize(
	void)
{
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 73, !globals);
	
	globals = (struct breakable_surface_globals *)game_state_malloc("breakable surface globals", 0, sizeof(struct breakable_surface_globals));
	return;
}

void breakable_surfaces_dispose(
	void)
{
	return;
}

void breakable_surfaces_initialize_for_new_map(
	void)
{
	short bsp_index;

	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 90, globals);

	globals->enabled = TRUE;

	for (bsp_index = 0; bsp_index<MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO; ++bsp_index)
	{
		short surface_index;

		csmemset(globals->breakable_surface_flags[bsp_index], NONE, sizeof(globals->breakable_surface_flags[bsp_index]));
		HALO_BREAKABLE_SURFACE_BROKEN();

		for (surface_index = 0; surface_index < MAXIMUM_BREAKABLE_SURFACES_PER_MAP; ++surface_index)
		{
			globals->breakable_surfaces[bsp_index][surface_index].vitality = 1.0f;
		}
	}

	return;
}

void breakable_surfaces_dispose_from_old_map(
	void)
{
	return;
}

void breakable_surfaces_enable(
	boolean state)
{
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 120, globals);
	
	globals->enabled = state;
	return;
}

void breakable_surfaces_reset(
	void)
{
	breakable_surfaces_initialize_for_new_map();
	return;
}

byte *breakable_surface_flags_get(
	void)
{
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 138, globals);
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 139, global_structure_bsp_index>=0 && global_structure_bsp_index<MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO);

	/* port: (breakable_surface_scratch: all there) */
	if (!breakable_surface_indices_valid(0))
	{
		csmemset(breakable_surface_flags_scratch, NONE, sizeof(breakable_surface_flags_scratch));
		return breakable_surface_flags_scratch;
	}

	return globals->breakable_surface_flags[global_structure_bsp_index];
}

boolean breakable_surface_extant(
	short breakable_surface_index)
{
	boolean result;

	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 147, breakable_surface_index==NONE || (breakable_surface_index>=0 && breakable_surface_index<MAXIMUM_BREAKABLE_SURFACES_PER_MAP));

	/* port: a breakable surface index (from the map) past the flags is
	never broken */
	result = breakable_surface_index==NONE ||
		!breakable_surface_indices_valid(breakable_surface_index) ||
		BIT_VECTOR_TEST_FLAG((long *)breakable_surface_flags_get(), breakable_surface_index);
	return result;
}

void breakable_surface_damage(
	short breakable_surface_index,
	struct damage_data *damage_data,
	long seed_surface_index)
{
	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 163, globals);

	if (globals->enabled)
	{
		/* port: and a breakable surface that fits the globals, of a material
		type (from the map) that is one (it indexes the damage's modifiers) */
		if (breakable_surface_index != NONE &&
			breakable_surface_indices_valid(breakable_surface_index) &&
			tag_index_is_group(damage_data->definition_index, DAMAGE_EFFECT_DEFINITION_TAG) &&
			damage_data->material_type >= 0 &&
			damage_data->material_type < NUMBER_OF_MATERIAL_TYPES)
		{
			struct breakable_surface_datum *surface = breakable_surface_get(breakable_surface_index);

			if (surface->vitality > 0.0f)
			{
				struct material_definition *material = scenario_material_definition_get(damage_data->material_type);

				if (material)
				{
					if (material->breakable_surface.maximum_vitality > 0.0f)
					{
						struct damage_effect_definition *definition = damage_effect_definition_get(damage_data->definition_index);
						struct damage_definition *damage = &definition->damage;
						real damage_amount = real_random_range(damage->damage_lower_bound, damage->damage_upper_bound);

						real damage_fraction = ((damage_amount - damage->damage_minimum) * damage_data->scale + damage->damage_minimum);

						damage_fraction *= damage->material_modifiers[damage_data->material_type];
						damage_fraction /= material->breakable_surface.maximum_vitality;

						surface->vitality -= damage_fraction;
					
						if (surface->vitality <= 0.0f)
						{
							BIT_VECTOR_SET_FLAG((long *)breakable_surface_flags_get(), breakable_surface_index, FALSE);
					HALO_BREAKABLE_SURFACE_BROKEN();

							breakable_surface_effect(breakable_surface_index, damage_data, seed_surface_index);
							/* port: and on network co-op's clients */
							network_coop_note_surface_broken(breakable_surface_index, &damage_data->epicenter);
						}
					}
				}
			}
		}
	}

	return;
}


void breakable_surface_damage_area_of_effect(
	const struct damage_data *damage_data)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	struct damage_effect_definition *damage_effect_definition;

	if (!tag_index_is_group(damage_data->definition_index, DAMAGE_EFFECT_DEFINITION_TAG))
		return;
	damage_effect_definition = damage_effect_definition_get(damage_data->definition_index);

	if (globals->enabled &&
		(damage_effect_definition->damage.damage_lower_bound != 0.0f || damage_effect_definition->damage.damage_upper_bound != 0.0f))
	{
		short breakable_surface_index;

		real cutoff_radius = damage_effect_definition->cutoff_radius;

		if (cutoff_radius > 4.0f)
		{
			error(_error_silent, "WARNING: area of effect breakable surface damage with radius %f", cutoff_radius);
		}

		/* port: no more than the globals hold (MAXIMUM_BREAKABLE_SURFACES_PER_MAP:
		a bsp's count is from the map, and a short counts them) */
		for (breakable_surface_index = 0;
			breakable_surface_index < structure_bsp->breakable_surfaces.count &&
				breakable_surface_index < MAXIMUM_BREAKABLE_SURFACES_PER_MAP;
			breakable_surface_index++)
		{
			if (breakable_surface_extant(breakable_surface_index))
			{
				struct structure_breakable_surface *breakable_surface = TAG_BLOCK_GET_ELEMENT(&structure_bsp->breakable_surfaces, breakable_surface_index, struct structure_breakable_surface);
				real radius = breakable_surface->bounding_radius;
				radius += cutoff_radius;

				if (point_in_sphere(&breakable_surface->centroid, &damage_data->epicenter, radius))
				{
					breakable_surface_get(breakable_surface_index)->vitality = 0.0f;
					BIT_VECTOR_SET_FLAG((long *)breakable_surface_flags_get(), breakable_surface_index, FALSE);
					HALO_BREAKABLE_SURFACE_BROKEN();
					breakable_surface_effect(breakable_surface_index, damage_data, breakable_surface->collision_surface_index);
					/* port: and on network co-op's clients */
					network_coop_note_surface_broken(breakable_surface_index, &damage_data->epicenter);
				}
			}
		}
	}
	
	return;
}

void breakable_surface_port_break(
	short breakable_surface_index,
	real_point3d const *epicenter)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	struct structure_breakable_surface *breakable_surface;
	struct damage_data damage;

	/* port: (nor one past the globals: breakable_surface_indices_valid) */
	if (breakable_surface_index < 0 || breakable_surface_index >= structure_bsp->breakable_surfaces.count ||
		!breakable_surface_indices_valid(breakable_surface_index) ||
		!breakable_surface_extant(breakable_surface_index))
	{
		return;
	}
	breakable_surface = TAG_BLOCK_GET_ELEMENT(&structure_bsp->breakable_surfaces, breakable_surface_index,
		struct structure_breakable_surface);
	/* (the shards fly away from the epicenter, all the effect reads) */
	csmemset(&damage, 0, sizeof(damage));
	damage.epicenter = *epicenter;
	breakable_surface_get(breakable_surface_index)->vitality = 0.0f;
	BIT_VECTOR_SET_FLAG((long *)breakable_surface_flags_get(), breakable_surface_index, FALSE);
	HALO_BREAKABLE_SURFACE_BROKEN();
	breakable_surface_effect(breakable_surface_index, &damage, breakable_surface->collision_surface_index);
}

#ifdef HALO_LINUX
/* port: whether the bsp's breakable surface is a pane of the instance
standing at position, and its local pane (breakable_surfaces.h) */
static boolean breakable_surface_port_instance_pane(
	struct structure_breakable_surface const *surface,
	struct object_datum const *object,
	short *local_pane)
{
	real const *at = (real const *)&surface->unused[2];
	struct object_definition const *definition;
	struct collision_model const *model;
	short material_index;
	boolean named = FALSE;

	if (surface->unused[0] != BREAKABLE_SURFACE_PORT_INSTANCE_MARK ||
		fabsf(at[0] - object->object.position.x) > 0.01f ||
		fabsf(at[1] - object->object.position.y) > 0.01f ||
		fabsf(at[2] - object->object.position.z) > 0.01f)
	{
		return FALSE;
	}
	/* (two instances may stand at one place - Old Mombasa's 507 and 508,
	a building's two sides -: the object the instance of the pane's
	definition, its collision model's pane material named "breakable D") */
	definition = object_definition_get(object->definition_index);
	if (definition->object.collision_model.index == NONE)
		return FALSE;
	model = collision_model_definition_get(definition->object.collision_model.index);
	for (material_index = 1; material_index < model->resistance.materials.count && !named; material_index++)
	{
		struct damage_resistance_material const *material = TAG_BLOCK_GET_ELEMENT(&model->resistance.materials,
			material_index, struct damage_resistance_material);
		long index;

		if (!strncmp(material->name, "breakable ", 10) && sscanf(material->name + 10, "%ld", &index) == 1 &&
			index == surface->unused[5])
		{
			named = TRUE;
		}
	}
	if (!named)
		return FALSE;
	*local_pane = (short)surface->unused[1];
	return TRUE;
}

/* port: the bsp's surfaces that are instances' panes, listed once a bsp
(none: no object test reads them). Every collision test against a scenery or
machine asks for its panes (collision_models.c): the walk over all the bsp's
breakable surfaces for each - an element lookup a surface, ~500 tests a tick
for each of 01b's 19 settling bodies - now over the marked ones alone, in the
same order (an unmarked surface is no instance's pane: the same answers) */
static short breakable_surface_port_marked[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
static struct structure_breakable_surface const *breakable_surface_port_marked_surfaces[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
static short breakable_surface_port_marked_count;

/* (perf/cairo-30fps) the marked surfaces by their instance's x (an
instance's panes are the marked surfaces standing within 0.01 of it: on
01b ~700 collision tests a tick each walked every marked surface, 3.5% of a
fight's tick on the harness): the ones whose x is a number in x order, the
rest (infinite or not a number: the walk's test passes or fails them as
before) apart. For an object at a finite x, (at - x) only grows with at,
so the surfaces within 0.01 are one run of the sorted list, found by a
binary search; each is then tested as the walk tests it. The answers are
the walk's: the flags are the same whatever order the panes come in, and
the pane asked for by its local index is the first in the walk's order.
HALO_BREAKABLE_SORTED=0: the walk, as before. */
static real breakable_surface_port_sorted_x[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
static short breakable_surface_port_sorted[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
static short breakable_surface_port_sorted_count;
static short breakable_surface_port_unsorted[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
static short breakable_surface_port_unsorted_count;

/* (a number, not infinite: x - x is NaN for both others) */
static __inline boolean breakable_surface_port_finite(real x)
{
	real difference = x - x;

	return difference == 0.0f;
}

static boolean breakable_surface_port_sorted_on(void)
{
	/* (read again at each "@set": a run's A/B) */
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int on = -1;

	if (on < 0 || seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_BREAKABLE_SORTED");

		seen = halo_settings_generation;
		on = !setting || atoi(setting) != 0;
	}
	return on > 0;
}

static boolean breakable_surface_port_check_on(void)
{
	static int on = -1;

	if (on < 0)
	{
		const char *setting = getenv("HALO_BREAKABLE_SORTED_CHECK");

		on = setting && atoi(setting) != 0;
	}
	return on > 0;
}

static void breakable_surface_port_check_note(boolean same, short count)
{
	static unsigned long checks, differ, with_panes;
	void platform_log(const char *format, ...);

	checks++;
	differ += !same;
	with_panes += count > 0;
	if (!same || checks % 100000 == 0)
		platform_log("breakable sorted check: %lu tests, %lu with panes, %lu differ%s", checks, with_panes, differ,
			same ? "" : " (THIS ONE)");
}

static void breakable_surface_port_sort_marked(void)
{
	short marked, sorted_count = 0, unsorted_count = 0;

	for (marked = 0; marked < breakable_surface_port_marked_count; marked++)
	{
		real x = ((real const *)&breakable_surface_port_marked_surfaces[marked]->unused[2])[0];

		if (breakable_surface_port_finite(x))
		{
			/* (insertion: equal x keep the walk's order) */
			short at = sorted_count;

			while (at > 0 && breakable_surface_port_sorted_x[at - 1] > x)
			{
				breakable_surface_port_sorted_x[at] = breakable_surface_port_sorted_x[at - 1];
				breakable_surface_port_sorted[at] = breakable_surface_port_sorted[at - 1];
				at--;
			}
			breakable_surface_port_sorted_x[at] = x;
			breakable_surface_port_sorted[at] = marked;
			sorted_count++;
		}
		else
			breakable_surface_port_unsorted[unsorted_count++] = marked;
	}
	breakable_surface_port_sorted_count = sorted_count;
	breakable_surface_port_unsorted_count = unsorted_count;
}

/* the marked surfaces (their places in the marked list) that may be panes
of an instance at x, into candidates; NONE: x is not finite, every marked
surface may be */
static short breakable_surface_port_candidates(
	real x,
	short *candidates)
{
	short low = 0, high = breakable_surface_port_sorted_count, count = 0, index;

	if (!breakable_surface_port_finite(x))
		return NONE;
	while (low < high)
	{
		short middle = (short)((low + high) / 2);

		if (breakable_surface_port_sorted_x[middle] - x >= -0.01f)
			high = middle;
		else
			low = (short)(middle + 1);
	}
	for (index = low; index < breakable_surface_port_sorted_count &&
		breakable_surface_port_sorted_x[index] - x <= 0.01f; index++)
	{
		candidates[count++] = breakable_surface_port_sorted[index];
	}
	for (index = 0; index < breakable_surface_port_unsorted_count; index++)
		candidates[count++] = breakable_surface_port_unsorted[index];
	return count;
}

static boolean breakable_surface_port_bsp_has_instances(
	struct structure_bsp const *structure_bsp)
{
	static struct structure_bsp const *counted_bsp;
	static unsigned long counted_generation;
	static long counted_count = -1;
	extern unsigned long halo_structure_bsp_generation;

	if (counted_bsp != structure_bsp || counted_generation != halo_structure_bsp_generation ||
		counted_count != structure_bsp->breakable_surfaces.count)
	{
		long index;

		breakable_surface_port_marked_count = 0;
		for (index = 0; index < structure_bsp->breakable_surfaces.count && index < MAXIMUM_BREAKABLE_SURFACES_PER_MAP; index++)
		{
			struct structure_breakable_surface const *surface =
				TAG_BLOCK_GET_ELEMENT(&structure_bsp->breakable_surfaces, index, struct structure_breakable_surface);

			if (surface->unused[0] == BREAKABLE_SURFACE_PORT_INSTANCE_MARK)
			{
				breakable_surface_port_marked[breakable_surface_port_marked_count] = (short)index;
				breakable_surface_port_marked_surfaces[breakable_surface_port_marked_count] = surface;
				breakable_surface_port_marked_count++;
			}
		}
		breakable_surface_port_sort_marked();
		counted_bsp = structure_bsp;
		counted_generation = halo_structure_bsp_generation;
		counted_count = structure_bsp->breakable_surfaces.count;
	}
	return breakable_surface_port_marked_count > 0;
}

short breakable_surface_port_object_pane(
	long object_index,
	short local_pane)
{
	struct structure_bsp *structure_bsp;
	struct object_datum *object;
	short index, marked;

	if (!globals || local_pane < 0 || global_structure_bsp_index == NONE ||
		(structure_bsp = global_structure_bsp_get()) == NULL ||
		!breakable_surface_port_bsp_has_instances(structure_bsp) ||
		(object = object_try_and_get_and_verify_type(object_index, _object_mask_scenery | _object_mask_machine)) == NULL)
	{
		return NONE;
	}
	if (breakable_surface_port_sorted_on())
	{
		short candidates[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
		short count = breakable_surface_port_candidates(object->object.position.x, candidates);

		if (count != NONE)
		{
			short candidate, first = NONE;

			/* (the first in the walk's order) */
			for (candidate = 0; candidate < count; candidate++)
			{
				short local;

				marked = candidates[candidate];
				if ((first == NONE || marked < first) &&
					breakable_surface_port_instance_pane(breakable_surface_port_marked_surfaces[marked], object, &local) &&
					local == local_pane)
				{
					first = marked;
				}
			}
			return first == NONE ? NONE : breakable_surface_port_marked[first];
		}
	}
	for (marked = 0; marked < breakable_surface_port_marked_count; marked++)
	{
		short local;

		index = breakable_surface_port_marked[marked];
		if (breakable_surface_port_instance_pane(breakable_surface_port_marked_surfaces[marked], object, &local) &&
			local == local_pane)
		{
			return index;
		}
	}
	return NONE;
}

short breakable_surface_port_object_flags(
	long object_index,
	byte *flags,
	short flags_size)
{
	struct structure_bsp *structure_bsp;
	struct object_datum *object;
	short index, marked, count = 0;

	if (!globals || global_structure_bsp_index == NONE ||
		(structure_bsp = global_structure_bsp_get()) == NULL ||
		!breakable_surface_port_bsp_has_instances(structure_bsp) ||
		(object = object_try_and_get_and_verify_type(object_index, _object_mask_scenery | _object_mask_machine)) == NULL)
	{
		return 0;
	}
	if (breakable_surface_port_sorted_on())
	{
		short candidates[MAXIMUM_BREAKABLE_SURFACES_PER_MAP];
		short candidate_count = breakable_surface_port_candidates(object->object.position.x, candidates);

		if (candidate_count != NONE)
		{
			short candidate;

			/* (the flags are the same in any order: the first pane clears
			them, each clears its own bit if broken, the count the largest) */
			for (candidate = 0; candidate < candidate_count; candidate++)
			{
				short local;

				marked = candidates[candidate];
				index = breakable_surface_port_marked[marked];
				if (breakable_surface_port_instance_pane(breakable_surface_port_marked_surfaces[marked], object, &local) &&
					local >= 0 && local < 8 * flags_size)
				{
					if (!count)
						csmemset(flags, NONE, flags_size);
					if (!breakable_surface_extant(index))
						BIT_VECTOR_SET_FLAG((long *)flags, local, FALSE);
					count = MAX(count, local + 1);
				}
			}
			if (breakable_surface_port_check_on() && flags_size <= 64)
			{
				/* (HALO_BREAKABLE_SORTED_CHECK=1: the walk's answer beside) */
				byte walked[64];
				short walked_count = 0;

				for (marked = 0; marked < breakable_surface_port_marked_count; marked++)
				{
					short local;

					index = breakable_surface_port_marked[marked];
					if (breakable_surface_port_instance_pane(breakable_surface_port_marked_surfaces[marked], object, &local) &&
						local >= 0 && local < 8 * flags_size)
					{
						if (!walked_count)
							csmemset(walked, NONE, flags_size);
						if (!breakable_surface_extant(index))
							BIT_VECTOR_SET_FLAG((long *)walked, local, FALSE);
						walked_count = MAX(walked_count, local + 1);
					}
				}
				breakable_surface_port_check_note(walked_count == count &&
					(!count || !memcmp(walked, flags, (size_t)flags_size)), count);
			}
			return count;
		}
	}
	for (marked = 0; marked < breakable_surface_port_marked_count; marked++)
	{
		short local;

		index = breakable_surface_port_marked[marked];
		if (breakable_surface_port_instance_pane(breakable_surface_port_marked_surfaces[marked], object, &local) &&
			local >= 0 && local < 8 * flags_size)
		{
			if (!count)
				csmemset(flags, NONE, flags_size);
			if (!breakable_surface_extant(index))
				BIT_VECTOR_SET_FLAG((long *)flags, local, FALSE);
			count = MAX(count, local + 1);
		}
	}
	return count;
}
#endif

/* ---------- private code */

/* port: whether a structure bsp index (the scenario's, from the map) and a
breakable surface index fit the globals (NONE, no bsp, is not reported) */
static boolean breakable_surface_indices_valid(
	short breakable_surface_index)
{
	if (global_structure_bsp_index >= 0 &&
		global_structure_bsp_index < MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO &&
		breakable_surface_index >= 0 &&
		breakable_surface_index < MAXIMUM_BREAKABLE_SURFACES_PER_MAP)
	{
		return TRUE;
	}

	if (global_structure_bsp_index != NONE && !warned_about_breakable_surfaces)
	{
		error(_error_silent, "breakable surface #%d of structure bsp #%d is past the engine's %d of %d bsps",
			breakable_surface_index,
			global_structure_bsp_index,
			MAXIMUM_BREAKABLE_SURFACES_PER_MAP,
			MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO);
		warned_about_breakable_surfaces = TRUE;
	}

	return FALSE;
}

static void breakable_surface_effect(
	short breakable_surface_index,
	const struct damage_data *damage_data,
	long seed_surface_index)
{
	struct breakable_surface const *breakable_surface;
	short surface_queue_read_index;
	short surface_queue_write_index;
	boolean total_bounds_valid;
	real_rectangle3d total_bounds;
	long surface_queue[MAXIMUM_BREAKABLE_SURFACE_QUEUE_SIZE];
	struct collision_surface const *collision_surface;
	long surface_index;
	real_plane3d s_plane;
	real_point3d origin;
	real_plane3d surface_plane;
	real_rectangle2d surface_bounds;
	real_plane3d t_plane;
	real_point3d surface_vertices3d[MAXIMUM_VERTICES_PER_COLLISION_SURFACE];
	real_point3d position;
	real_vector3d velocity;
	
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	struct collision_bsp *collision_bsp = global_collision_bsp_get();

#ifdef HALO_LINUX
	/* port: a Halo 2 pane's sound and shards (h2_vehicle_wrecks.c; no tag
	of them on a Halo CE level) */
	{
		extern void h2_breakable_broke(real_point3d const *centre, real radius);
		struct structure_bsp *h2_structure_bsp = global_structure_bsp_get();

		if (breakable_surface_index < h2_structure_bsp->breakable_surfaces.count)
		{
			struct structure_breakable_surface *pane = TAG_BLOCK_GET_ELEMENT(&h2_structure_bsp->breakable_surfaces,
				breakable_surface_index, struct structure_breakable_surface);

			h2_breakable_broke(&pane->centroid, pane->bounding_radius);
			/* (and the props resting on it fall: ragdolls_props.c) */
			{
				extern void ragdolls_props_note_surface_broken(real_point3d const *centre, real radius);

				ragdolls_props_note_surface_broken(&pane->centroid, pane->bounding_radius);
			}
		}
	}
#endif

	match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 251, damage_data);

	if (breakable_surface_effect_enabled)
	{
		long material_type;
		struct material_definition *material_def;
		short particle_effect_count;

		/* port: a seed surface (from the map) that is no surface of the
		bsp, or whose material, or its type, is none of the bsp's and the
		game's, breaks with no effect */
		if (!collision_bsp_valid_surface_index(collision_bsp, seed_surface_index))
		{
			return;
		}
		collision_surface = TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, seed_surface_index, struct collision_surface);
		material_type = NONE;
		if (collision_surface->material_index >= 0 &&
			collision_surface->material_index < structure_bsp->collision_materials.count)
		{
			material_type = TAG_BLOCK_GET_ELEMENT(&structure_bsp->collision_materials, collision_surface->material_index, struct structure_collision_material)->runtime_physics_material_type;
		}
		if (material_type < 0 ||
			material_type >= scenario_get_game_globals()->materials.count)
		{
			if (!warned_about_breakable_surfaces)
			{
				error(_error_silent, "breakable surface #%d's material #%d (type %ld) is none of the bsp's and the game's",
					breakable_surface_index,
					collision_surface->material_index,
					material_type);
				warned_about_breakable_surfaces = TRUE;
			}
			return;
		}
		material_def = TAG_BLOCK_GET_ELEMENT(&scenario_get_game_globals()->materials, material_type, struct material_definition);
		breakable_surface = &material_def->breakable_surface;
		/* port: no more particle effects than a material has
		(MAXIMUM_PARTICLE_EFFECTS_PER_BREAKABLE_SURFACE_DEFINITION: the count is
		from the map, a short counts them; the retail ones have at most 1) */
		particle_effect_count = (short)PIN(breakable_surface->particle_effects.count, 0,
			MAXIMUM_PARTICLE_EFFECTS_PER_BREAKABLE_SURFACE_DEFINITION);

		total_bounds_valid = FALSE;
		surface_queue_read_index = 0;
		surface_queue_write_index = 0;

		match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 266, collision_surface->breakable_surface_index==breakable_surface_index);

		surface_queue[surface_queue_write_index++] = seed_surface_index;

		while (surface_queue_read_index<surface_queue_write_index)
		{
			real_point2d surface_vertices2d[MAXIMUM_VERTICES_PER_COLLISION_SURFACE];
			boolean projection_sign;
			short projection_axis;
			short particle_index;
			struct collision_surface const *surface;
			long edge_index;
			short surface_vertex_index;
			short surface_queue_index;

			surface_index = surface_queue[surface_queue_read_index++];
			surface = TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, surface_index, struct collision_surface);

			edge_index = surface->first_edge_index;
			surface_vertex_index = 0;
			/* port: a surface whose ring of edges (from the map) is not one
			adds no shards; one longer than surface_vertices hold ends there
			(collision_surface_edge_ring_continues) */
			if (!collision_surface_edge_ring_continues(collision_bsp, edge_index, 0))
			{
				continue;
			}

			bsp3d_get_plane_from_designator(&collision_bsp->bsp3d, surface->plane_designator, &surface_plane);
			projection_axis = projection_from_vector3d(&surface_plane.n);
			projection_sign = projection_sign_from_vector3d(&surface_plane.n, projection_axis);
			
			do
			{
				struct collision_edge const *collision_edge = TAG_BLOCK_GET_ELEMENT(&collision_bsp->edges, edge_index, struct collision_edge);
				boolean reverse = (collision_edge->surface_indices[1] == surface_index);
				real_point3d const *vertex_point = &TAG_BLOCK_GET_ELEMENT(&collision_bsp->vertices, collision_edge->vertex_indices[!reverse], struct collision_vertex)->point;
				long adjacent_surface_index = collision_edge->surface_indices[!reverse];

				if (surface_vertex_index==0)
				{
					real_point3d const *next_vertex_point = &TAG_BLOCK_GET_ELEMENT(&collision_bsp->vertices, collision_edge->vertex_indices[reverse], struct collision_vertex)->point;
					real_vector3d t_normal;
					real_vector3d s_normal;

					if (surface_index==seed_surface_index)
					{
						real_point2d temp_2d;
						project_point3d(&damage_data->epicenter, projection_axis, projection_sign, &temp_2d);
						project_point2d(&temp_2d, &surface_plane, projection_axis, projection_sign, &origin);
					}
					else
					{
						origin = *vertex_point;
					}

					vector_from_points3d(vertex_point, next_vertex_point, &s_normal);
					normalize3d(&s_normal);

					cross_product3d(&s_normal, &surface_plane.n, &t_normal);

					plane3d_from_point_and_normal(&s_plane, &origin, &s_normal);
					plane3d_from_point_and_normal(&t_plane, &origin, &t_normal);

					surface_bounds.x1 = breakable_surface_plane_distance(&s_plane, vertex_point);
					surface_bounds.x0 = surface_bounds.x1;
					surface_bounds.y1 = breakable_surface_plane_distance(&t_plane, vertex_point);
					surface_bounds.y0 = surface_bounds.y1;
				}
				else
				{
					real s = breakable_surface_plane_distance(&s_plane, vertex_point);
					real t = breakable_surface_plane_distance(&t_plane, vertex_point);

					surface_bounds.x0 = MIN(s, surface_bounds.x0);
					surface_bounds.y0 = MIN(t, surface_bounds.y0);
					surface_bounds.x1 = MAX(s, surface_bounds.x1);
					surface_bounds.y1 = MAX(t, surface_bounds.y1);
				}
				
				match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 348, surface_vertex_index<MAXIMUM_VERTICES_PER_COLLISION_SURFACE);

				surface_vertices3d[surface_vertex_index] = *vertex_point;
				project_point3d(vertex_point, projection_axis, projection_sign, &surface_vertices2d[surface_vertex_index]);

				if (total_bounds_valid)
				{
					total_bounds.x0 = MIN(vertex_point->x, total_bounds.x0);
					total_bounds.y0 = MIN(vertex_point->y, total_bounds.y0);
					total_bounds.z0 = MIN(vertex_point->z, total_bounds.z0);
					total_bounds.x1 = MAX(vertex_point->x, total_bounds.x1);
					total_bounds.y1 = MAX(vertex_point->y, total_bounds.y1);
					total_bounds.z1 = MAX(vertex_point->z, total_bounds.z1);
				}
				else
				{
					total_bounds.x1 = vertex_point->x;
					total_bounds.x0 = total_bounds.x1;
					total_bounds.y1 = vertex_point->y;
					total_bounds.y0 = total_bounds.y1;
					total_bounds.z1 = vertex_point->z;
					total_bounds.z0 = total_bounds.z1;
					total_bounds_valid = TRUE;
				}

				for (surface_queue_index = 0; adjacent_surface_index!=NONE && surface_queue_index<surface_queue_write_index; surface_queue_index++)
				{
					if (surface_queue[surface_queue_index]==adjacent_surface_index)
					{
						adjacent_surface_index = NONE;
					}
				}

				/* port: an adjacent surface (from the map) that is no surface
				is not queued, nor any past the queue's room (the retail
				breakable surfaces have at most 122 surfaces) */
				if (adjacent_surface_index!=NONE &&
					collision_bsp_valid_surface_index(collision_bsp, adjacent_surface_index))
				{
					struct collision_surface const *adjacent = TAG_BLOCK_GET_ELEMENT(&collision_bsp->surfaces, adjacent_surface_index, struct collision_surface);

					if (adjacent->breakable_surface_index==breakable_surface_index &&
						adjacent->material_index==collision_surface->material_index)
					{
						match_assert("c:\\halo\\SOURCE\\physics\\breakable_surfaces.c", 388, surface_queue_write_index<MAXIMUM_BREAKABLE_SURFACE_QUEUE_SIZE);
						if (surface_queue_write_index < MAXIMUM_BREAKABLE_SURFACE_QUEUE_SIZE)
						{
							surface_queue[surface_queue_write_index++] = adjacent_surface_index;
						}
					}
				}

				edge_index = collision_edge->edge_indices[reverse];
				++surface_vertex_index;
			}
			while (edge_index!=surface->first_edge_index &&
				collision_surface_edge_ring_continues(collision_bsp, edge_index, surface_vertex_index));

			for (particle_index = 0; particle_index < particle_effect_count; ++particle_index)
			{
				struct breakable_surface_particle_effect const *particle_effect = TAG_BLOCK_GET_ELEMENT(&breakable_surface->particle_effects, particle_index, struct breakable_surface_particle_effect);
				
				if (particle_effect->particle.index!=NONE)
				{
					rectangle2d bounds;
					short t_index;

					if (particle_effect->density!=0.0f)
					{
						bounds.x0 = (short)fast_ftol(ceil(PIN(surface_bounds.x0 / particle_effect->density, -1000.f, 1000.f)));
						bounds.y0 = (short)fast_ftol(ceil(PIN(surface_bounds.y0 / particle_effect->density, -1000.f, 1000.f)));
						bounds.x1 = (short)fast_ftol(floor(PIN(surface_bounds.x1 / particle_effect->density, -1000.f, 1000.f)));
						bounds.y1 = (short)fast_ftol(floor(PIN(surface_bounds.y1 / particle_effect->density, -1000.f, 1000.f)));
					}
					else
					{
						if (surface_index==seed_surface_index)
						{
							bounds.y1 = 0;
							bounds.x1 = 0;
							bounds.y0 = 0;
							bounds.x0 = 0;
						}
						else
						{
							bounds.y0 = 1;
							bounds.x0 = 1;
							bounds.y1 = 0;
							bounds.x1 = 0;
						}
					}

					for (t_index = bounds.y0; t_index<=bounds.y1; ++t_index)
					{
						short s_index;

						for (s_index = bounds.x0; s_index<=bounds.x1; ++s_index)
						{
							real_point2d position_2d_test;

							position = origin;

							{
								real_point2d jitter;
								jitter.x = real_local_random_range(-0.75f, 0.75f);
								jitter.y = real_local_random_range(-0.75f, 0.75f);

								point_from_line3d(&position, &s_plane.n, ((real)s_index + jitter.x) * particle_effect->density, &position);
								point_from_line3d(&position, &t_plane.n, ((real)t_index + jitter.y) * particle_effect->density, &position);
							}

							project_point3d(&position, projection_axis, projection_sign, &position_2d_test);

							if (convex_hull2d_test_point(surface_vertex_index, surface_vertices2d, &position_2d_test, 0.0f))
							{
								struct damage_breaking_effect_definition const *breaking_effect;
								real_vector3d outward_vector;
								real distance;
								struct new_particle_data particle;

								velocity = *global_zero_vector3d;
								breaking_effect = breakable_surface_breaking_effect(damage_data);
								vector_from_points3d(&damage_data->epicenter, &position, &outward_vector);
								distance = normalize3d(&outward_vector);

								if (breaking_effect->outward_radius>0.0f)
								{
									real factor = PIN(1.0f - distance / breaking_effect->outward_radius, 0.0f, 1.0f);

									if (breaking_effect->outward_exponent != 0.0f)
									{
										factor = power(factor, breaking_effect->outward_exponent);
									}

									factor *= breaking_effect->outward_velocity;

									point_from_line3d((real_point3d *)&velocity, &outward_vector, factor, (real_point3d *)&velocity);
								}

								if (breaking_effect->forward_radius > 0.0f)
								{
									real factor = PIN(1.0f - distance / breaking_effect->forward_radius, 0.0f, 1.0f);

									if (breaking_effect->forward_exponent != 0.0f)
									{
										factor = power(factor, breaking_effect->forward_exponent);
									}

									factor *= breaking_effect->forward_velocity;

									point_from_line3d((real_point3d *)&velocity, &damage_data->direction, factor, (real_point3d *)&velocity);
								}

								if (particle_effect->velocity_scale_upper_bound > 0.0f)
								{
									real scale = real_local_random_range(particle_effect->velocity_scale_lower_bound, particle_effect->velocity_scale_upper_bound);
									scale_vector3d(&velocity, scale, &velocity);
								}

								particle.definition_index = particle_effect->particle.index;
								particle.object_index = NONE;
								particle.node_index = NONE;
								particle.local_player_index = NONE;
								particle.attached_to_local_player = FALSE;
								particle.dont_draw_first_person = FALSE;
								particle.dont_draw_third_person = FALSE;
								particle.position = position;
								particle.velocity = velocity;
								particle.direction = velocity;
								particle.initial_impulse = *global_zero_vector3d;
								particle.rotation = real_local_random_range(0.0f, 2*M_PI);
								particle.angular_velocity = real_local_random_range(particle_effect->angular_velocity_lower_bound, particle_effect->angular_velocity_upper_bound);
								particle.radius = real_local_random_range(particle_effect->radius_lower_bound, particle_effect->radius_upper_bound);

								{
									real u = real_local_random();

									rgb_colors_interpolate(
										&particle.color.rgb,
										particle_effect->flags & (
											FLAG(_breakable_surface_particle_effect_color_interpolate_in_hsv_bit) |
											FLAG(_breakable_surface_particle_effect_color_interpolate_along_farthest_hue_path_bit)
										),
										&particle_effect->tint_lower_bound.rgb,
										&particle_effect->tint_upper_bound.rgb,
										u
									);
								}

								particle.color.alpha = PIN(particle_effect->tint_lower_bound.alpha + (particle_effect->tint_upper_bound.alpha - particle_effect->tint_lower_bound.alpha) * real_local_random(), 0.0f, 1.0f);

								if (normalize3d(&particle.direction)==0.0f)
								{
									local_random_direction3d(&particle.direction);
								}

								particle_new(&particle);
							}
						}
					}
				}
			}
		}

		if (breakable_surface->sound.index != NONE && total_bounds_valid)
		{
			struct sound_location sound_location;

			set_real_point3d(&sound_location.position, (total_bounds.x0 + total_bounds.x1) * 0.5f, (total_bounds.y0 + total_bounds.y1) * 0.5f, (total_bounds.z0 + total_bounds.z1) * 0.5f);
			sound_location.forward = *global_forward3d;
			sound_location.translational_velocity = *global_zero_vector3d;
			sound_location.game_location = damage_data->location;
			unattached_impulse_sound_new(breakable_surface->sound.index, &sound_location, 1.0f);
		}
	}

	return;
}
