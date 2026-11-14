/*
OBJECTS.C
*/

/* ---------- headers */

/* (objects.h: this file defines the functions its inline lookups stand in for) */
#define HALO_OBJECTS_C
#include "cseries.h"
#include "objects.h"
#ifdef HALO_LINUX
#include "../../port/linux/game/h2_level_fast.h" /* (perf/ce-floor-2) the Halo 2 level tests inline */
#endif
#ifdef HALO_LINUX
#include "ai_rays.h" /* (perf/parallel-tick-2) the AI rays' world-change hook */
#endif
#ifdef HALO_LINUX
#include "render_epoch.h"
/* the header walks below bypass data_iterator: the same test (a header the
tick tombstoned this epoch is gone for the tick, one it created is not yet
there for the render) */
#define OBJECT_HEADER_LIVE(header, absolute_index) \
	((header)->identifier && !halo_epoch_datum_hidden_from_caller_inline(object_header_data, (absolute_index)))
/* objects_update by object type and phase (HALO_TICK_PROFILE=2:
objects_phases.h) */
#include "objects_phases.h"
/* the bounding spheres' packed copy for the collision walks
(object_bounds_cache.c) */
#include "object_bounds_cache.h"
#include "native_switch.h"
#include "h2_render_only.h"
#include "h2_render_nodes.h"
#include <stdlib.h>
void platform_log(const char *format, ...);
#define OBJECT_STEP_BEGIN(phase) HALO_OBJECTS_PHASE_PUSH(phase)
#define OBJECT_STEP_END() HALO_OBJECTS_PHASE_POP()
/* (perf/ce-floor) the splits inside nodes (anim, prep, tree, rnodes):
objects_phases.h */
#define OBJECT_SUBSTEP_BEGIN(phase) HALO_OBJECTS_SUBPHASE_PUSH(phase)
#define OBJECT_SUBSTEP_END() HALO_OBJECTS_SUBPHASE_POP()
#else
#define OBJECT_HEADER_LIVE(header, absolute_index) ((header)->identifier)
#define OBJECT_STEP_BEGIN(phase) ((void)0)
#define OBJECT_STEP_END() ((void)0)
#define OBJECT_SUBSTEP_BEGIN(phase) ((void)0)
#define OBJECT_SUBSTEP_END() ((void)0)
#endif

#include "damage.h"
#include "light_definitions.h"
#include "object_lights.h"
#include "object_types.h"

#include "ai/ai_debug.h"
#include "bitmaps/bitmaps.h"
#include "cache/predicted_resources.h"
#include "cseries/errors.h"
#include "cseries/profile.h"
#include "devices/device_definitions.h"
#include "devices/devices.h"
#include "devices/device_machines.h"
#include "editor/editor_stubs.h"
#include "effects/contrail_definitions.h"
#include "effects/contrails.h"
#include "effects/effect_definitions.h"
#include "effects/effects.h"
#include "effects/particle_system_definitions.h"
#include "effects/particle_systems.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "items/weapons.h"
#include "main/console.h"
#include "math/periodic_functions.h"
#include "memory/memory_pool.h"
#include "models/model_animation_definitions.h"
#include "models/model_definitions.h"
#include "models/models.h"
#include "objects/widgets/widgets.h"
#include "physics/collision_bsp.h"
#include "physics/collision_model_definitions.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/collision_models.h"
#include "physics/collision_usage.h"
#include "physics/collisions.h"
#include "physics/physics.h"
#include "physics/physics_definitions.h"
#include "render/render_debug.h"
#include "saved games/game_state.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "sound/sound_definitions.h"
#include "sound/game_sound.h"
#include "structures/structure_bsp_definitions.h"
#include "units/units.h"
#ifdef HALO_LINUX
#include "render/render.h"
#include "units/bipeds.h"
#include "h2_object_sleep.h" /* port: Halo 2's object sleep, port/linux/game/h2_object_sleep.c */
#include "ptick.h" /* port: the parallel tick's speculative runs, port/linux/game/ptick.c */
#ifdef HALO_LINUX
#include "../../port/linux/game/h2_rules.h" /* (perf/ce-floor-2) h2_rules_level_fast */
#endif
#endif

/* ---------- constants */


/* ---------- macros */

#define MAXIMUM_DUMPS 1024

/* port: the garbage collection (objects_garbage_collection). With many
players spread over a level and many bodies (co-op's extra enemies), every
body was in some player's view, none could go, and the whole collection
(every garbage object's visibility, the memory pool compacted) ran again
every tick on the host. In network co-op only (single player and
multiplayer keep the game's own collection), a player sees garbage no
further off than GARBAGE_VISIBLE_DISTANCE (world units, about 90 metres),
and a collection of active garbage that left too much is tried again only
after GARBAGE_ACTIVE_RETRY_TICKS. Running short of memory or objects still
collects at once. */
#define GARBAGE_VISIBLE_DISTANCE 30.0f
#define GARBAGE_ACTIVE_RETRY_TICKS TICKS_PER_SECOND


// This is dangerous, bungie returns the same value regardless of whether the index is valid
/* port: an index is 1-4 for the incoming functions and 5-8 for the outgoing
ones (the Xbox read both through incoming_function_values, which the
outgoing ones follow; retail uses up to 8). Anything else is a map's bad
index, which reads no function: 0 */
#define OBJECT_INCOMING_FUNCTION_GET_VALUE(object, index)	\
((unsigned long)((index)-1)>=NUMBER_OF_INCOMING_OBJECT_FUNCTIONS+NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS ? \
0.f :														\
(index)>=NUMBER_OF_INCOMING_OBJECT_FUNCTIONS+1 ?			\
(object)->object.outgoing_function_values[(index)-NUMBER_OF_INCOMING_OBJECT_FUNCTIONS-1] : \
(object)->object.incoming_function_values[(index)-1])

#define OBJECT_FRAME_INDEX_GET(object_index) ((object_index) + game_time_get())

/* ---------- structures */

struct object_globals
{
	boolean initial_placement;
	boolean object_marker_initialized;
	boolean force_garbage_collection;
	short active_garbage_object_count;
	long first_garbage_object_index;
	unsigned long last_active_cluster_bits[16];
	unsigned long active_cluster_bits[16];
	long last_garbage_warn_time;
	short pvs_activation_type;
	union
	{
		long object_index;
		short cluster_index;
	} pvs_activation;
};

/* port: when a collection of active garbage may be tried again (NONE: at
once); not in the game state, so a revert, which takes the clock back, puts
it right (objects_garbage_active_due) */
static long garbage_active_retry_time = NONE;

struct object_memory_release_function
{
	void(*init_function)(unsigned char *, short);
	boolean(*function)(char *, unsigned char *, unsigned char *, short);
};

struct dump_datum
{
	long definition_index;
	short object_type;
	short maximum_size;
	long total_size;
	short count;
	short active_count;
	short garbage_count;
	short dead_count;
	short outside_map_count;
	short at_rest_count;
};

/* ---------- prototypes */

#ifdef HALO_LINUX
/* port/linux/game/network_objects.c's: a client of the distributed netcode
makes the host's objects at the host's datum indices, and deletes them only
on the host's word */
long network_objects_new_object_index(void);
boolean network_objects_creating_host_object(void);
/* (port: Forge's placement, port/linux/game/forge.c: the object chosen, as
it is, not the game type's in its place) */
extern int forge_placing_exact;
boolean network_objects_may_delete(long object_index);
/* port/linux/game/network_coop.c's: the co-op host's object census looks at each object made */
void network_coop_note_object_new(long object_index);
/* port/linux/game/ragdolls_props.c: an object a script made, a loose crate's
physics from the next tick */
void ragdolls_props_note_made_by_name(long object_index);
/* port/linux/game/first_person_legs.c's (from OpenCE): the last map's
waist and mesh forgotten */
void first_person_legs_reset(void);
/* port/linux/game/ragdolls.c's: the last map's ragdolls let go */
void ragdolls_reset(void);
#endif
/* port/linux/game/network_coop.c's: the scripts' attaching, on co-op's clients */
void network_coop_note_attach(long parent_index, char const *parent_marker_name, long child_index,
	char const *child_marker_name);
void network_coop_note_detach(long parent_index, long child_index);
boolean network_coop_active(void);

static void object_connect_lights(long object_index, boolean disconnect, boolean reconnect);
static void object_name_list_allocate(void);
static void object_name_list_free(void);
static void object_name_list_clear(void);
static void object_name_list_new(long object_index, short name_index);
static void object_name_list_delete(long object_index);
static long object_name_list_lookup(short name_index);
static long recursive_object_adder(
	long object_index,
	boolean(*add_object_function)(long, void *),
	void *custom_data,
	long object_count,
	long maximum_count,
	long *object_indices);
static long sort_dumps(struct dump_datum const *dump1, struct dump_datum const *dump2);
static void object_add_to_dump(long object_index, struct dump_datum *dump);
static void object_dump_write(FILE *stream, struct dump_datum *dump);
static short object_find_region_permutations_available_with_variant(struct model_region *region, short variant_number, short *available_indices);
static boolean object_select_random_region_permutations_by_variant(long object_index, struct model *model, short variant_number);
#ifdef HALO_LINUX
static void object_extra_regions_allocate(void);
static void object_extra_regions_clear(long object_index);
#endif
static short object_determine_variant_number(long object_index, struct model *model);
static void object_choose_random_region_permutations(long object_index);
static void object_add_to_list(long *first_object_reference, long object_index);
static void object_remove_from_list(long *first_object_reference, long object_index);
static void attachments_delete(long object_index);
static void object_create_attachments(long object_index);
static void object_delete_attachments(long object_index);
static void object_delete_recursive(long object_index, boolean delete_siblings);
static void object_compute_function_values(long object_index);
static void object_compute_change_colors(long object_index);
#ifdef HALO_LINUX
void objects_asleep_functions_update(long object_index);
static void objects_asleep_functions_forget(long object_index);
#endif
static void object_model_nodes_error(long model_index, struct model const *model);
static void object_definition_data_error(long definition_index, char const *problem);

/* ---------- globals */

static const struct object_memory_release_function object_memory_release_procs[3] =
{
	{ NULL, ai_release_inactive_swarms },
	{ ai_find_inactive_encounters, ai_release_inactive_encounters },
	{ NULL, NULL }
};
static long *object_name_list = NULL;
static struct memory_pool *object_memory_pool = NULL;
static struct object_globals *object_globals = NULL;

boolean debug_objects_names;
boolean debug_objects_pathfinding_spheres;
boolean debug_objects_physics;
boolean debug_objects_root_node;

long global_object_marker;

struct cluster_partition noncollideable_object_cluster_partition;
struct cluster_partition collideable_object_cluster_partition;

boolean debug_object_garbage_collection;

struct data_array *object_header_data;

boolean debug_objects_position_velocity = FALSE;

/* ---------- public code */

long cluster_get_first_noncollideable_object(
	long *reference_index,
	short cluster_index)
{
	return cluster_partition_get_first_datum(
		&noncollideable_object_cluster_partition,
		reference_index,
		cluster_index);
}

long cluster_get_next_noncollideable_object(
	long *reference_index)
{
	return cluster_partition_get_next_datum(
		&noncollideable_object_cluster_partition,
		reference_index);
}

long cluster_get_first_collideable_object(
	long *reference_index,
	short cluster_index)
{
	return cluster_partition_get_first_datum(
		&collideable_object_cluster_partition,
		reference_index,
		cluster_index);
}

long cluster_get_next_collideable_object(
	long *reference_index)
{
	return cluster_partition_get_next_datum(
		&collideable_object_cluster_partition,
		reference_index);
}

#ifdef HALO_LINUX
long cluster_get_collideable_objects(
	short cluster_index,
	long *object_indices,
	long maximum)
{
	return cluster_partition_get_cluster_datums(
		&collideable_object_cluster_partition,
		cluster_index,
		object_indices,
		maximum);
}
#endif

short object_get_next_cluster(
	struct object_cluster_iterator *iterator,
	long object_index)
{
	match_assert(
		"c:\\halo\\SOURCE\\objects\\objects.c",
		1049,
		iterator->cluster_partition==&collideable_object_cluster_partition || iterator->cluster_partition==&noncollideable_object_cluster_partition);

	return cluster_partition_get_next_cluster(iterator->cluster_partition, &iterator->reference_index);
}

#if defined(HALO_LINUX) && defined(HALO_RELEASE)
/* (perf/ce-floor-2, objects.h) the one copy of each lookup: not inlined
into this file's callers either */
#define OBJECT_LOOKUP_ONE_COPY __attribute__((noinline))
#else
#define OBJECT_LOOKUP_ONE_COPY
#endif

OBJECT_LOOKUP_ONE_COPY void *object_try_and_get_and_verify_type(
	long object_index,
	unsigned long valid_type_flags)
{
	struct object_header_datum* header = object_header_try_and_get(object_index);
	void *result = NULL;

	if (header)
	{
		if (TEST_FLAG(valid_type_flags, header->type))
		{
			result = header->datum;
		}
	}

	return result;
}

#if defined(HALO_LINUX) && defined(HALO_RELEASE)
/* (perf/ce-floor-2) release builds: the usual case - the header in range,
in use with a matching identifier, nothing noted (the read log off) and the
array carrying no epoch marks - answered with scratch registers only (no
saved registers to push and pop: ~12k calls a tick in Halo CE's fights);
anything else to the lookup as before (object_get_and_verify_type_full).
datum_get's test, the same answer. */
static void *object_get_and_verify_type_full(long object_index, unsigned long valid_type_flags);

OBJECT_LOOKUP_ONE_COPY void *object_get_and_verify_type(
	long object_index,
	unsigned long valid_type_flags)
{
	struct data_array const *data = object_header_data;
	short absolute_index = (short)object_index;
	short identifier = (short)(object_index >> 16);

	if (__builtin_expect(!halo_ptick_logging, 1) && absolute_index >= 0 && absolute_index < data->count)
	{
		struct datum_header const *header = (struct datum_header const *)((char const *)data->data + data->size * absolute_index);

		/* (an array the threaded tick has marked this epoch: the marks read
		inline too, as datum_get_inline does - the Vita's tick thread) */
		if (header->identifier && (!identifier || identifier == header->identifier) &&
			(!data->name[TAG_STRING_LENGTH] || datum_unmarked_inline(data, absolute_index)))
		{
			return ((struct object_header_datum const *)header)->datum;
		}
	}
	return object_get_and_verify_type_full(object_index, valid_type_flags);
}

__attribute__((noinline)) static void *object_get_and_verify_type_full(
	long object_index,
	unsigned long valid_type_flags)
#else
OBJECT_LOOKUP_ONE_COPY void *object_get_and_verify_type(
	long object_index,
	unsigned long valid_type_flags)
#endif
{
	struct object_datum *result = object_header_get(object_index)->datum;

	match_vassert(
		"c:\\halo\\SOURCE\\objects\\objects.c",
		1690,
		TEST_FLAG(valid_type_flags, result->object.type),
		csprintf(
			temporary,
			"got an object type we didn't expect (expected one of 0x%08x but got #%d).",
			valid_type_flags,
			result->object.type));

	return result;
}

#if defined(HALO_LINUX) && defined(HALO_RELEASE)
/* (perf/ce-floor-2) this file's own lookups are the functions above too
(objects.h): one copy each in the binary */
#endif

#if defined(HALO_LINUX) && !defined(HALO_RELEASE) && !defined(HALO_OBJECTS_NO_INLINE)
/* (perf/cairo-30fps, test builds) this file's own lookups inline from here
on when the function's check passes; else the function, which asserts */
static __inline void *object_get_and_verify_type_local(long object_index, unsigned long valid_type_flags)
{
	struct object_datum *result = (struct object_datum *)object_header_get(object_index)->datum;

	if (__builtin_expect(TEST_FLAG(valid_type_flags, result->object.type) != 0, 1))
		return result;
	return (object_get_and_verify_type)(object_index, valid_type_flags);
}

#define object_get_and_verify_type(object_index, valid_type_flags) \
	object_get_and_verify_type_local((object_index), (valid_type_flags))
#endif

#ifdef HALO_LINUX
/* (perf/vita-data-layout) the object iterators' type bitmaps: a bit a slot
of the header array for each object type, set where a header of that type
may be (a superset: a deleted object's bit stays until the next rebuild),
and the slots made since the last rebuild whose type is not known yet in
oit_any_bits. object_iterator_next skips to the next slot whose bit is set
for one of its types and tests it exactly as before: the same objects in
the same order, without reading the headers of the other types - Cairo
Station's iterators (Halo 2's phantoms, the props, the players' update)
walked ~2 000 headers 370 times a tick, the costliest walk of the tick in
instructions. Kept by data.c's new-datum watch and the type's assignment
(object_new); anything else that wrote the array (a game state read back, a
new map, the array's datum counter not where the watch left it, game time
going back) is found at the next iterator and the bitmaps rebuilt from the
headers. Only the tick's thread alone uses them (not a speculating parallel
tick's helpers). HALO_OBJECT_ITERATOR_BITS=1 on (DEFAULT OFF: Cairo's callgrind
showed the walks' instructions up, 154k -> 333k a tick even for one- or
two-type walks - a bitmap word per answer costs more than reading the ~16
headers it skips, and the 24 KB header array stays in L2), 2 both (each answer
compared: "object iterator bits check" lines). */
#define OIT_WORDS (HALO_PORT_MAXIMUM_OBJECTS_PER_MAP / 32)
static unsigned long oit_type_bits[NUMBER_OF_OBJECT_TYPES][OIT_WORDS];
static unsigned long oit_any_bits[OIT_WORDS];
static struct
{
	boolean valid;
	struct data_array *array;
	void *data;
	unsigned long map_generation;
	long game_time;
	short next_identifier;
} oit;
static int oit_mode = -1;
static unsigned long oit_mode_seen, oit_census[5]; /* rebuilds, fast answers, checks, differ, slots skipped */
void halo_data_watch(int slot, struct data_array *data, void (*watch_new)(struct data_array *data, long index));
extern volatile unsigned long halo_settings_generation;

static void oit_note_new(struct data_array *data, long index)
{
	short expected = (short)(oit.next_identifier + 1);
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(index);

	if (!oit.valid || data != oit.array)
		return;
	if (!expected)
		expected = (short)0x8000;
	if (data->next_identifier != expected || absolute_index >= OIT_WORDS * 32)
	{
		oit.valid = FALSE;
		return;
	}
	oit_any_bits[absolute_index >> 5] |= 1UL << (absolute_index & 31);
	oit.next_identifier = data->next_identifier;
}

/* object_new: the header's type is known */
static void oit_note_type(long object_index, short type)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);

	if (oit.valid && type >= 0 && type < NUMBER_OF_OBJECT_TYPES && absolute_index < OIT_WORDS * 32)
		oit_type_bits[type][absolute_index >> 5] |= 1UL << (absolute_index & 31);
}

/* whether the bitmaps stand for the array now (rebuilt when they do not); FALSE: walk the headers */
static boolean oit_usable(void)
{
	struct data_array *data = object_header_data;
	long now;

	/* (default OFF since callgrind showed no win - see above: a probe for the train) */
	if (oit_mode < 0 || oit_mode_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_OBJECT_ITERATOR_BITS");
		int value = setting && *setting ? atoi(setting) : 0;

		oit_mode_seen = halo_settings_generation;
		if (value != oit_mode)
			oit.valid = FALSE;
		oit_mode = value < 0 ? 0 : value;
	}
	if (!oit_mode || !data || data->maximum_count > OIT_WORDS * 32 || !halo_epoch_mutator_alone_inline() ||
		halo_ptick_speculating)
	{
		return FALSE;
	}
	now = game_time_get();
	if (!oit.valid || oit.array != data || oit.data != data->data || oit.map_generation != halo_map_generation ||
		oit.next_identifier != data->next_identifier || now < oit.game_time)
	{
		struct object_header_datum const *header = (struct object_header_datum const *)data->data;
		short i;

		memset(oit_type_bits, 0, sizeof(oit_type_bits));
		memset(oit_any_bits, 0, sizeof(oit_any_bits));
		for (i = 0; i < data->count; i++, header++)
		{
			if (header->identifier)
			{
				if (header->type < NUMBER_OF_OBJECT_TYPES)
					oit_type_bits[header->type][i >> 5] |= 1UL << (i & 31);
				else
					oit_any_bits[i >> 5] |= 1UL << (i & 31);
			}
		}
		oit.valid = TRUE;
		oit.array = data;
		oit.data = data->data;
		oit.map_generation = halo_map_generation;
		oit.next_identifier = data->next_identifier;
		halo_data_watch(1, data, oit_note_new);
		oit_census[0]++;
	}
	oit.game_time = now;
	return TRUE;
}

/* the first slot at or after absolute_index that may hold one of type_flags' types - one or two of them (count: none) */
static short oit_next_candidate(unsigned long type_flags, short absolute_index, short count)
{
	long word = absolute_index >> 5;
	long last_word = ((long)count + 31) >> 5;
	unsigned long first_mask = ~0UL << (absolute_index & 31);
	unsigned long types = type_flags & ((1UL << NUMBER_OF_OBJECT_TYPES) - 1);
	int type0 = __builtin_ctzl(types), type1 = (types & (types - 1)) ? __builtin_ctzl(types & (types - 1)) : -1;

	for (; word < last_word; word++, first_mask = ~0UL)
	{
		unsigned long bits = oit_any_bits[word] | oit_type_bits[type0][word] | (type1 >= 0 ? oit_type_bits[type1][word] : 0);

		bits &= first_mask;
		if (bits)
		{
			short found = (short)((word << 5) + __builtin_ctzl(bits));

			return found < count ? found : count;
		}
	}
	return count;
}
#endif

void object_iterator_new(
	struct object_iterator *iterator,
	unsigned long type_flags,
	byte flags)
{
	data_verify(object_header_data);
	iterator->signature = OBJECT_ITERATOR_SIGNATURE;
	iterator->type_flags = type_flags;
	iterator->flags = flags;
	iterator->absolute_index = 0;
	iterator->index = NONE;

	return;
}

#ifdef HALO_LINUX
/* (perf/ce-floor-2) object_iterator_next's walk through the type bitmaps
(HALO_OBJECT_ITERATOR_BITS, default off), out of line: the iterator's
plain walk is hot on every level and this was 1.4 KB of it */
__attribute__((noinline)) static void *object_iterator_next_bits(
	struct object_iterator *iterator,
	short abs_index)
{
	struct object_header_datum *header;
	void *result = NULL;
	short count = object_header_data->count;
	short start = abs_index;
	long check_index = NONE;

	while (TRUE)
	{
		short next = oit_next_candidate(iterator->type_flags, abs_index, count);

		oit_census[4] += next - abs_index;
		abs_index = next;
		if (abs_index >= count)
			break;
		header = (struct object_header_datum *)((char*)object_header_data->data + sizeof(struct object_header_datum) * abs_index);
		abs_index++;
		if ((iterator->flags&header->flags)==iterator->flags &&
			TEST_FLAG(iterator->type_flags, header->type) &&
			OBJECT_HEADER_LIVE(header, abs_index - 1))
		{
			check_index = DATUM_INDEX_NEW(abs_index - 1, header->identifier);
			result = header->datum;
			break;
		}
	}
	oit_census[1]++;
	if (oit_mode != 2)
	{
		if (result)
			iterator->index = check_index;
		iterator->absolute_index = abs_index;
		return result;
	}
	/* (mode 2: the walk below from the same start, compared) */
	{
		short fast_end = abs_index;
		void *fast_result = result;

		abs_index = start;
		result = NULL;
		header = (struct object_header_datum *)((char*)object_header_data->data + sizeof(struct object_header_datum) * abs_index);
		while (abs_index<object_header_data->count)
		{
			long index = DATUM_INDEX_NEW(abs_index++, header->identifier);

			if ((iterator->flags&header->flags)==iterator->flags &&
				TEST_FLAG(iterator->type_flags, header->type) &&
				OBJECT_HEADER_LIVE(header, abs_index - 1))
			{
				iterator->index = index;
				result = header->datum;
				break;
			}
			++header;
		}
		oit_census[2]++;
		if (result != fast_result || (result && abs_index != fast_end) || (result && iterator->index != check_index))
		{
			oit_census[3]++;
			if (oit_census[3] <= 8)
				platform_log("object iterator bits check: differ at tick %ld (types %08lx, from %d: walk %d %p, bits %d %p)",
					(long)game_time_get(), iterator->type_flags, start, abs_index, result, fast_end, fast_result);
		}
		if ((oit_census[2] & 0xffff) == 0)
			platform_log("object iterator bits: rebuilds %lu, answers %lu, checks %lu, differ %lu, slots skipped %lu",
				oit_census[0], oit_census[1], oit_census[2], oit_census[3], oit_census[4]);
		iterator->absolute_index = abs_index;
		return result;
	}
}
#endif

void *object_iterator_next(
	struct object_iterator *iterator)
{
	short abs_index;
	struct object_header_datum *header;
	void *result = NULL;

	match_vassert(
		"c:\\halo\\SOURCE\\objects\\objects.c",
		1720,
		iterator->signature==OBJECT_ITERATOR_SIGNATURE,
		"uninitialized iterator passed to object_iterator_next()");

	data_verify(object_header_data);
	
	abs_index = iterator->absolute_index;

	// The operation to get this header is inlined in the original code?
	header = (struct object_header_datum *)((char*)object_header_data->data + sizeof(struct object_header_datum) * abs_index);

#ifdef HALO_LINUX
	/* (the bitmaps pay off for one or two types: a walk for more types meets
	their headers often enough that reading them is as cheap - Cairo's
	all-object walks cost 3.5x the instructions through the bitmaps) */
	/* (perf/ce-floor-2) the bitmaps' setting known off and unchanged: no
	further test (oit_usable's answer then is FALSE) */
	if ((oit_mode != 0 || oit_mode_seen != halo_settings_generation) &&
		(iterator->type_flags & ((1UL << NUMBER_OF_OBJECT_TYPES) - 1)) &&
		__builtin_popcountl(iterator->type_flags & ((1UL << NUMBER_OF_OBJECT_TYPES) - 1)) <= 2 &&
		oit_usable())
	{
		return object_iterator_next_bits(iterator, abs_index);
	}
#endif
	while (abs_index<object_header_data->count)
	{
		long index = DATUM_INDEX_NEW(abs_index++, header->identifier);
#ifdef HALO_LINUX
		/* (port) the type and flags first: they are the header's own bytes,
		while the liveness test asks the render epoch about the slot (a call
		and a fence), which every header of another type paid for too */
		if ((iterator->flags&header->flags)==iterator->flags &&
			TEST_FLAG(iterator->type_flags, header->type) &&
			OBJECT_HEADER_LIVE(header, abs_index - 1))
		{
			iterator->index = index;
			result = header->datum;
			break;
		}
#else
		if (OBJECT_HEADER_LIVE(header, abs_index - 1))
		{
			if ((iterator->flags&header->flags)==iterator->flags &&
				TEST_FLAG(iterator->type_flags, header->type))
			{
				iterator->index = index;
				result = header->datum;
				break;
			}
		}
#endif
		++header;
	}
	iterator->absolute_index = abs_index;

	return result;
}

long object_get_ultimate_parent(
	long object_index)
{
	long result = NONE;
	struct object_datum *object;
	for (;object_index!=NONE; object_index = object->object.parent_object_index)
	{
		result = object_index;
		object = object_get(object_index);
	}

	return result;
}

void object_add_scenario_permutation(
	long object_index,
	struct scenario_object_permutation *permutation)
{
	return;
}

void object_set_object_index_for_name_index(
	short name_index,
	long object_index)
{
	/* port: and one the name list holds (a map's count; retail has up to
	448 names) */
	if (VALID_INDEX(name_index, MIN(global_scenario_get()->object_names.count, MAXIMUM_OBJECT_NAMES_PER_SCENARIO)))
	{
		object_name_list[name_index] = object_index;
	}

	return;
}

void objects_fix_for_deleted_object(
	long deleted_object_index)
{
	struct object_datum *object;

	struct object_iterator iterator;
#ifdef HALO_LINUX
	/* (port) the types with a handler: object_types.c */
	unsigned long object_types_handling_deleted_objects(void);
	unsigned long handling_types = object_types_handling_deleted_objects();

#ifdef HALO_RELEASE
	/* (port) only the objects of those types are visited: an object's
	umbrella shield (the other reference cleared here) is never anything
	but NONE - object_new sets it so, and nothing in the game sets it to an
	object (damage.c only reads it) - so the clearing below never found an
	object to clear, and the walk read every object in the game (~1000 in
	b30's beach fight, a cache miss each on the Vita) for every projectile
	that hit. The headers are still walked in order; the handlers are
	called for the same objects in the same order. (Builds with assertions
	visit every object and check that no umbrella shield names the deleted
	object.) */
	object_iterator_new(&iterator, handling_types, 0);
#else
	object_iterator_new(&iterator, _object_mask_all, 0);
#endif
#else
	object_iterator_new(&iterator, _object_mask_all, 0);
#endif

	for (object = (struct object_datum *)object_iterator_next(&iterator);
		object;
		object = (struct object_datum *)object_iterator_next(&iterator))
	{
		if (object->object.umbrella_shield_object_index==deleted_object_index)
		{
#if defined(HALO_LINUX) && !defined(HALO_RELEASE)
			match_vassert("c:\\halo\\SOURCE\\objects\\objects.c", __LINE__, FALSE,
				"objects_fix_for_deleted_object: an umbrella shield named an object (a release build skips the objects that have no handler)");
#endif
			object->object.umbrella_shield_object_index = NONE;
		}
#ifdef HALO_LINUX
		if (TEST_FLAG(handling_types, object->object.type))
#endif
		object_type_handle_deleted_object(iterator.index, deleted_object_index);
	}

	return;
}

void object_set_garbage(
	long object_index,
	boolean garbage)
{
	struct object_datum *garbage_object;
	struct object_datum* object = object_get(object_index);
	
	long garbage_object_index;

#ifdef HALO_LINUX
	/* (ptick.h) the garbage list is the objects' global state: a speculative
	run that would change it stops */
	if (HALO_PTICK_GUARDED(_ptick_abort_other, "garbage list") || HALO_PTICK_SPECULATING())
		return;
#endif
	for (garbage_object_index = object_globals->first_garbage_object_index;
		garbage_object_index!=NONE;
		garbage_object_index = garbage_object->object.next_garbage_object_index)
	{
		garbage_object = object_get(garbage_object_index);
		match_assert(
			"c:\\halo\\SOURCE\\objects\\objects.c",
			1952,
			TEST_FLAG(garbage_object->object.flags, _object_garbage_bit));
	}

	if (garbage)
	{
		if (!TEST_FLAG(object->object.flags, _object_garbage_bit))
		{
			if (!TEST_FLAG(object->object.flags, _object_cannot_be_garbage_bit))
			{
				object->object.next_garbage_object_index = object_globals->first_garbage_object_index;
				object_globals->first_garbage_object_index = object_index;
				SET_FLAG(object->object.flags, _object_garbage_bit, TRUE);
			}
		}
	}
	else
	{
		if (TEST_FLAG(object->object.flags, _object_garbage_bit))
		{
			long *garbage_object_index;
			for (garbage_object_index = &object_globals->first_garbage_object_index;
				*garbage_object_index!=object_index;
				garbage_object_index = &object_get(*garbage_object_index)->object.next_garbage_object_index)
			{
			}

			*garbage_object_index = object->object.next_garbage_object_index;
			object->object.next_garbage_object_index = NONE;
			SET_FLAG(object->object.flags, _object_garbage_bit, FALSE);
		}
	}

	for (garbage_object_index = object_globals->first_garbage_object_index;
		garbage_object_index!=NONE;
		garbage_object_index = garbage_object->object.next_garbage_object_index)
	{
		garbage_object = object_get(garbage_object_index);
		match_assert(
			"c:\\halo\\SOURCE\\objects\\objects.c",
			2006,
			TEST_FLAG(garbage_object->object.flags, _object_garbage_bit));
	}

	return;
}

void garbage_collect_now(
	void)
{
#ifdef HALO_LINUX
	if (HALO_PTICK_GUARDED(_ptick_abort_other, "garbage collect now") || HALO_PTICK_SPECULATING())
		return;
#endif
	object_globals->force_garbage_collection = TRUE;

	return;
}

void objects_information_get(
	struct objects_information *information)
{
	short i;
	struct object_header_datum *header;

	memset(information, 0, sizeof(*information));
	
	header = (struct object_header_datum *)object_header_data->data;
	for (i = 0; i<object_header_data->count; header++)
	{
		if (OBJECT_HEADER_LIVE(header, i))
		{
			information->object_count++;
			if (TEST_FLAG(header->flags, _object_header_active_bit))
			{
				information->active_object_count++;
			}
		}

		i++;
	}
	
	information->used_memory = 1.f - (real)memory_pool_get_contiguous_free_size(object_memory_pool) / (real)OBJECT_MEMORY_POOL_SIZE;
	
	return;
}

void object_pvs_set_object(
	long object_index)
{
	if (object_index == NONE)
	{
		object_globals->pvs_activation_type = _pvs_activation_normal;
	}
	else
	{
		object_globals->pvs_activation_type = _pvs_activation_object;
		object_globals->pvs_activation.object_index = object_index;
	}

	return;
}

void object_pvs_set_camera_point(
	short camera_point_index)
{
	if (camera_point_index == NONE)
	{
		object_globals->pvs_activation_type = _pvs_activation_normal;
	}
	else
	{
		struct location location;
		struct scenario_cutscene_camera_point *point = (struct scenario_cutscene_camera_point *)TAG_BLOCK_GET_ELEMENT(
			&global_scenario_get()->cutscene_camera_points,
			camera_point_index,
			struct scenario_cutscene_camera_point);

		scenario_location_from_point(&location, &point->position);
		if (location.cluster_index==NONE)
		{
			error(
				_error_silent,
				"object_pvs_set_camera_point: camera point %s is outside the map",
				point->name);
			object_globals->pvs_activation_type = FALSE;
		}
		else
		{
			object_globals->pvs_activation_type = _pvs_activation_cluster;
			object_globals->pvs_activation.cluster_index = location.cluster_index;
		}
	}

	return;
}

void objects_port_set_activating_cluster(
	short cluster_index)
{
	/* port: any negative index is none (a co-op host's, from the network:
	-5 or 0x8001 were stored, and the cluster PVS read before its array) */
	if (cluster_index < 0 || cluster_index >= global_structure_bsp_get()->clusters.count)
	{
		object_globals->pvs_activation_type = _pvs_activation_normal;
		return;
	}
	object_globals->pvs_activation_type = _pvs_activation_cluster;
	object_globals->pvs_activation.cluster_index = cluster_index;
}

void object_pvs_clear(void)
{
	object_globals->pvs_activation_type = _pvs_activation_normal;

	return;
}

short objects_get_activating_cluster_index(
	void)
{
	struct object_header_datum *header;
	short result = NONE;

	switch (object_globals->pvs_activation_type)
	{
	case _pvs_activation_cluster:
		result = object_globals->pvs_activation.cluster_index;
		break;
	case _pvs_activation_object:
	{
		long index = object_globals->pvs_activation.object_index;

		header = object_header_try_and_get(index);
		if (header && FLAG(header->type) && header->datum)
		{
			struct object_datum *parent_object = object_get(object_get_ultimate_parent(object_globals->pvs_activation.object_index));

			if (TEST_FLAG(parent_object->object.flags, _object_connected_to_map_bit))
			{
				if (parent_object->object.location.cluster_index!=NONE)
				{
					match_assert(
						"c:\\halo\\SOURCE\\objects\\objects.c",
						2279,
						parent_object->object.location.cluster_index>=0 &&
						parent_object->object.location.cluster_index<global_structure_bsp_get()->clusters.count);
					result = parent_object->object.location.cluster_index;
				}
			}
		}
		else
		{
			object_globals->pvs_activation_type = _pvs_activation_normal;
		}
		break;
	}
	default:
		break;
	}

	return result;
}

void object_definition_predict(
	long definition_index)
{
	if (definition_index!=NONE)
	{
		struct object_definition *object_definition = object_definition_get(definition_index);
		predicted_resources_precache(&object_definition->object.predicted_resources);
	}

	return;
}

void object_predict(
	long object_index)
{
	while (object_index!=NONE)
	{
		struct object_datum *object = object_get(object_index);

		object_definition_predict(object->definition_index);
		object_predict(object->object.first_child_object_index);
		
		object_index = object->object.next_object_index;
	}

	return;
}

void object_beautify(
	long object_index,
	boolean beautiful)
{
	if (object_index!=NONE)
	{
		SET_FLAG(object_get(object_index)->object.flags, _object_movie_star_bit, beautiful);
	}

	return;
}

OBJECT_LOOKUP_ONE_COPY void *object_header_block_get(
	long object_index,
	struct object_header_block_reference *reference)
{
#if defined(HALO_LINUX) && defined(HALO_RELEASE)
	/* (perf/ce-floor-2) the datum through the lean lookup above (the
	header's datum: object_get's answer), its block at the offset; the
	assertions below are not checked in release builds */
	return (byte *)object_get_and_verify_type(object_index, _object_mask_all) + reference->offset;
#else
	struct object_header_datum *object_header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2443, reference->offset>0);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2444, reference->offset+reference->size<=object_header->data_size);

	return (byte *)object + reference->offset;
#endif
}

static long object_header_new(
	struct data_array *data, 
	long index,
	short size)
{
	index = (index==NONE ? datum_new(data) : datum_new_at_index(data, index));
	
	if (index!=NONE)
	{
		struct object_header_datum *header = (struct object_header_datum *)datum_get(data, index);
		if (memory_pool_block_allocate(object_memory_pool, (void**)&header->datum, size))
		{
			header->data_size = size;
			memset(header->datum, 0, size);
		}
		else
		{
			datum_delete(data, index);
			index = NONE;
		}
	}
#ifdef HALO_LINUX
	if (index!=NONE && data==object_header_data)
		network_coop_note_object_new(index);
#endif

	return index;
}

static void object_header_delete(
	struct data_array *data,
	long object_index)
{
	struct object_header_datum *object_header = (struct object_header_datum *)datum_get(data, object_index);

	if (object_header->datum)
	{
		memory_pool_block_free(object_memory_pool, (void**)&object_header->datum);
	}

#ifdef HALO_LINUX
	halo_ptick_object_deleted(object_index); /* (ptick.h) */
#endif
	datum_delete(data, object_index);
#ifdef HALO_LINUX
	/* a tick overlapping a render: the render may still draw the object
	from its tombstoned header (render_epoch.h), so its block pointer stays */
	if (halo_epoch_active && halo_epoch_on_mutator())
		return;
#endif
	object_header->datum = NULL;
	object_header->flags = 0;

	return;
}

boolean object_header_block_allocate(
	long object_index,
	short block_reference_offset,
	short size)
{
	boolean result;
	struct object_header_datum *object_header = object_header_get(object_index);

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2459, size>=0);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2460, object_header->data_size+size<=SHORT_MAX);

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2462, block_reference_offset>=0);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2463, block_reference_offset+sizeof(struct object_header_block_reference)<=object_header->data_size);

	if (memory_pool_block_reallocate(
		object_memory_pool,
		(void **)&object_header->datum,
		size + object_header->data_size))
	{
		struct object_header_block_reference *block;
		short original_size = object_header->data_size;

		object_header->data_size+= size;
		block = (struct object_header_block_reference *)((byte *)object_get(object_index) + block_reference_offset);
		
		block->offset = original_size;
		block->size = size;

		memset(((byte *)object_header->datum) + block->offset, 0, size);
		result = TRUE;
	}
	else
	{
		result = FALSE;
	}

	return result;
}

void object_scripting_set_collideable(
	long object_index,
	boolean collideable)
{
	if (object_index!=NONE)
	{
		struct object_datum *object = object_get(object_index);
		SET_FLAG(object->object.flags, _object_no_collisions_bit, !collideable);
	}

	return;
}

#ifdef HALO_LINUX
/* (perf/parallel-tick-2) A helper thread's object marks (mt_spin.c: a
thread beside the tick, halo_mt_parallel and not the mutator) are its own:
a stamp per object slot in a table of the thread's, not the objects' magic
numbers, so its collision queries neither take the marker lock (every
parallel line of sight serialised on it before) nor touch what the tick's
own marks read. The tick's path is as it was. */
#include "render_epoch.h"
#ifdef HALO_LINUX
boolean h2_scripts_level(void);   /* port: h2_scripts.c */
#endif
static __thread struct
{
	unsigned long stamp;
	unsigned long *stamps;
	long count;
} thread_object_marker;
/* (objects.h object_mark_inline) nonzero between a helper's begin and end;
(perf/cairo-tick) the threads with theirs on counted (objects.h) */
static __thread int thread_object_marks_on;
volatile int halo_thread_object_marks_threads;

__attribute__((noinline)) int halo_thread_object_marks_read(void)
{
	return thread_object_marks_on;
}

static __attribute__((noinline)) void thread_object_marks_set(int value)
{
	if (value)
	{
		__atomic_add_fetch(&halo_thread_object_marks_threads, 1, __ATOMIC_SEQ_CST);
		thread_object_marks_on = 1;
	}
	else
	{
		thread_object_marks_on = 0;
		__atomic_sub_fetch(&halo_thread_object_marks_threads, 1, __ATOMIC_SEQ_CST);
	}
}

/* a helper running one of the tick's items (the render thread, which also
walks objects under the marker while a phase is open, keeps the lock and
the shared stamps: its session is decided at begin, held in the flag) */
int halo_thread_marks_wanted(void)
{
	static int wanted = -1;

	if (wanted < 0)
		wanted = !(getenv("HALO_PTICK_THREAD_MARKS") && atoi(getenv("HALO_PTICK_THREAD_MARKS")) == 0);
	return wanted;
}

static __inline__ int thread_object_marker_here(void)
{
	/* (the tick view is set on a helper only while it runs an item, and
	stays through an item that outlives its phase) */
	return halo_epoch_tick_view && !halo_epoch_on_mutator_inline() && halo_thread_marks_wanted();
}

static __inline__ unsigned long *thread_object_marker_slot(long object_index)
{
	long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);

	if (absolute < 0 || absolute >= thread_object_marker.count)
		return NULL;
	return &thread_object_marker.stamps[absolute];
}

/* (perf/engine-cleanup) a helper's own mark and unmarked test, out of line:
the compiler hoists a thread-local address (on the Vita an emulated-TLS call)
to its function's entry and out of loops, above the tests guarding it -
inlined into object_mark_function's callers (objects_in_clusters_by_indices,
find_objects_from_point_vector) it was computed on every call, helpers off */
static __attribute__((noinline)) boolean thread_object_mark(long object_index)
{
	unsigned long *slot = thread_object_marker_slot(object_index);

	if (slot && *slot != thread_object_marker.stamp)
	{
		*slot = thread_object_marker.stamp;
		return TRUE;
	}
	return FALSE;
}

static __attribute__((noinline)) boolean thread_object_unmarked(long object_index)
{
	unsigned long *slot = thread_object_marker_slot(object_index);

	return slot ? *slot != thread_object_marker.stamp : FALSE;
}

/* (a helper's marker lock) */
/* (out of line: the thread-local table's address never on the common path) */
static __attribute__((noinline)) boolean thread_object_marker_begin(void)
{
	long count = object_header_data ? object_header_data->maximum_count : 0;

	if (!thread_object_marker_here())
		return FALSE;
	if (thread_object_marker.count != count)
	{
		/* (the array's size is the build's object count: made once; a new
		size - none expected - leaves the old array behind, the game's free
		being the debug allocator's) */
		thread_object_marker.stamps = count > 0 ? (unsigned long *)malloc((size_t)count * sizeof(unsigned long)) : NULL;
		if (thread_object_marker.stamps)
			memset(thread_object_marker.stamps, 0, (size_t)count * sizeof(unsigned long));
		thread_object_marker.count = thread_object_marker.stamps ? count : 0;
		thread_object_marker.stamp = 0;
	}
	thread_object_marker.stamp++;
	thread_object_marks_set(1);
	halo_ptick_walk_begin(); /* (ptick.h) a helper's list walk begins */
	return TRUE;
}
#endif

#ifdef HALO_LINUX
/* (perf/vita-data-layout-2) the marker's stamps beside the objects (objects.h) */
int object_marks_mode;
long object_mark_stamps[HALO_PORT_MAXIMUM_OBJECTS_PER_MAP];
static unsigned long object_marks_census[3]; /* answers compared, differ, copies */

/* the live objects' stamps from their magic numbers (to_stamps), or back */
static void object_marks_copy(boolean to_stamps)
{
	short absolute_index;

	if (!object_header_data)
		return;
	for (absolute_index = 0; absolute_index < object_header_data->count &&
		absolute_index < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP; absolute_index++)
	{
		struct object_header_datum *header = (struct object_header_datum *)
			((char *)object_header_data->data + object_header_data->size * absolute_index);

		if (!header->identifier || !header->datum)
			continue;
		if (to_stamps)
			object_mark_stamps[absolute_index] = header->datum->object.magic_number;
		else
			header->datum->object.magic_number = object_mark_stamps[absolute_index];
	}
	object_marks_census[2]++;
}

/* (object_marker_begin, between sessions) a new HALO_OBJECT_MARKS: what
the new mode reads brought up to date from what the old one wrote */
static void object_marks_set_mode(int mode)
{
	int old = object_marks_mode;

	if (mode == old)
		return;
	if (old == 0)
		object_marks_copy(TRUE);
	else if (old == 1)
		object_marks_copy(FALSE);
	object_marks_mode = mode;
}

/* (game_state.c, after a game state is read back) the objects' magic
numbers are the saved ones: the stamps made the same */
void object_marks_after_load(void)
{
	if (object_marks_mode)
		object_marks_copy(TRUE);
}

/* (HALO_OBJECT_MARKS=2) both stamps written (set) or read, the answers
compared: the magic number's given */
boolean object_mark_both(long object_index, struct object_datum *object, boolean set)
{
	long *stamp = &object_mark_stamps[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)];
	boolean by_magic = object->object.magic_number != global_object_marker;
	boolean by_stamp = *stamp != global_object_marker;

	object_marks_census[0]++;
	if (by_magic != by_stamp && ++object_marks_census[1] <= 8)
	{
		platform_log("object marks check: object %08lx differs (magic %ld, stamp %ld, marker %ld) at tick %ld",
			(unsigned long)object_index, (long)object->object.magic_number, *stamp, global_object_marker,
			(long)game_time_get());
	}
	if ((object_marks_census[0] & 0xfffff) == 0)
	{
		platform_log("object marks check: %lu answers compared, %lu differ, %lu copies", object_marks_census[0],
			object_marks_census[1], object_marks_census[2]);
	}
	if (set)
	{
		object->object.magic_number = global_object_marker;
		*stamp = global_object_marker;
	}
	return by_magic;
}
#endif

void object_marker_begin(
	void)
{
#ifdef HALO_LINUX
	if (thread_object_marker_here() && thread_object_marker_begin())
		return;
	halo_marker_lock(_halo_marker_object);
#endif
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 3503, !object_globals->object_marker_initialized);

#ifdef HALO_LINUX
	/* (between sessions: HALO_OBJECT_MARKS changed - objects.h) */
	{
		static int mode = -1;
		static unsigned long mode_seen;

		if (halo_native_switch("HALO_OBJECT_MARKS", &mode, &mode_seen))
			object_marks_set_mode(mode > 2 ? 1 : mode);
	}
#endif
	++global_object_marker;
	object_globals->object_marker_initialized = TRUE;

	return;
}

void object_marker_end(
	void)
{
#ifdef HALO_LINUX
	if (halo_thread_object_marks_active)
	{
		halo_ptick_walk_end(); /* (ptick.h) the walk ends: torn if a relink ran meanwhile */
		thread_object_marks_set(0);
		return;
	}
#endif
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 3514, object_globals->object_marker_initialized);

	object_globals->object_marker_initialized = FALSE;
#ifdef HALO_LINUX
	halo_marker_unlock(_halo_marker_object);
#endif

	return;
}

#ifdef HALO_LINUX
/* (ptick.c) the object globals block, saved around a speculative run (its
counters, the garbage list head) */
void *halo_ptick_object_globals(long *size)
{
	*size = sizeof(*object_globals);
	return object_globals;
}

void halo_ptick_object_globals_set(void *block)
{
	object_globals = (struct object_globals *)block;
}

/* (ptick.c) a kept speculation's garbage count added */
void halo_ptick_garbage_add(short count)
{
	object_globals->active_garbage_object_count += count;
}

/* (ptick.c) a speculation's private copy folded into the real block at its
commit: the active garbage count is a sum (its increments added), the
rest must not have changed meanwhile. Returns 0 when the speculation is
invalid */
int halo_ptick_object_globals_merge(const void *start, const void *end)
{
	const struct object_globals *s = (const struct object_globals *)start, *e = (const struct object_globals *)end;
	struct object_globals real = *object_globals, probe = *s;

	probe.active_garbage_object_count = real.active_garbage_object_count;
	if (memcmp(&probe, &real, sizeof(real)) != 0)
		return 0;
	object_globals->active_garbage_object_count += (short)(e->active_garbage_object_count - s->active_garbage_object_count);
	if (e->first_garbage_object_index != s->first_garbage_object_index || e->force_garbage_collection != s->force_garbage_collection)
		return 0;
	return 1;
}

/* (ptick.c) a marker session a speculative run's longjmp left open */
void halo_ptick_object_marker_cleanup(void)
{
	/* (a helper's session is its thread-local one; nothing of the tick's
	is its to end) */
	if (halo_thread_object_marks_active)
	{
		object_marker_end();
		return;
	}
	if (halo_epoch_tick_view && !halo_epoch_on_mutator_inline())
		return;
	if (object_globals->object_marker_initialized)
		object_marker_end();
}
#endif

boolean object_unmarked_function(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	boolean result;

#ifdef HALO_LINUX
	if (halo_thread_object_marks_active)
		return thread_object_unmarked(object_index);
#endif
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 3526, object_globals->object_marker_initialized);

#ifdef HALO_LINUX
	result = !object_mark_stamped(object_index, object);
#else
	result = object->object.magic_number!=global_object_marker;
#endif
	
	return result;
}

#ifdef HALO_LINUX
/* (tick_hash.c, HALO_TICK_HASH_MASK) every object's marker stamp saved and
cleared, or put back: the hash leaves the stamps out */
int halo_tick_hash_object_marks(long *saved, int maximum, int restore)
{
	short absolute_index;
	int count = 0;

	for (absolute_index = 0; absolute_index < object_header_data->count && count < maximum; absolute_index++)
	{
		struct object_header_datum *header = (struct object_header_datum *)
			((char *)object_header_data->data + object_header_data->size * absolute_index);

		if (!header->identifier || !header->datum)
			continue;
		if (restore)
			header->datum->object.magic_number = saved[count++];
		else
		{
			saved[count++] = header->datum->object.magic_number;
			header->datum->object.magic_number = 0;
		}
	}
	return count;
}

/* (tick_hash.c, HALO_TICK_HASH_MASK=2) every object's cached render state
(the render's, render_objects.c: which objects are drawn, and how often their
lighting is prepared, change it) saved and cleared, or put back */
int halo_tick_hash_object_render_states(long *saved, int maximum, int restore)
{
	short absolute_index;
	int count = 0;

	for (absolute_index = 0; absolute_index < object_header_data->count && count < maximum; absolute_index++)
	{
		struct object_header_datum *header = (struct object_header_datum *)
			((char *)object_header_data->data + object_header_data->size * absolute_index);

		if (!header->identifier || !header->datum)
			continue;
		if (restore)
			header->datum->object.cached_render_state_index = saved[count++];
		else
		{
			saved[count++] = header->datum->object.cached_render_state_index;
			header->datum->object.cached_render_state_index = 0;
		}
	}
	return count;
}

/* (tick_hash.c, HALO_TICK_HASH_MASK) the objects' pool hashed as its live
objects, in header order (the pool's free and compacted-away bytes keep
stale stamps); called with the stamps cleared */
unsigned long long halo_tick_hash_live_objects(void)
{
	unsigned long long hash = 0xCBF29CE484222325ULL;
	short absolute_index;

	for (absolute_index = 0; absolute_index < object_header_data->count; absolute_index++)
	{
		struct object_header_datum *header = (struct object_header_datum *)
			((char *)object_header_data->data + object_header_data->size * absolute_index);
		const unsigned char *bytes;
		long size;

		if (!header->identifier || !header->datum)
			continue;
		hash = (hash ^ (unsigned long)absolute_index) * 0x100000001B3ULL;
		bytes = (const unsigned char *)header->datum;
		for (size = 0; size + 4 <= header->data_size; size += 4)
		{
			/* (the marker stamp, at 8, and the cached render state index are set by the render thread's marking too, at any moment) */
			hash = (hash ^ (size == 8 || size == 4 + (long)offsetof(struct _object_datum, cached_render_state_index) ? 0 :
				*(const unsigned int *)(bytes + size))) * 0x100000001B3ULL;
		}
	}
	return hash;
}

/* (tick_hash.c, HALO_TICK_HASH_ARRAYS=objects) every live object: its header index, its size, its bytes;
the size of the whole is returned first by halo_tick_hash_live_objects_size */
unsigned long halo_tick_hash_live_objects_size(void)
{
	unsigned long total = 0;
	short absolute_index;

	for (absolute_index = 0; absolute_index < object_header_data->count; absolute_index++)
	{
		struct object_header_datum *header = (struct object_header_datum *)
			((char *)object_header_data->data + object_header_data->size * absolute_index);

		if (!header->identifier || !header->datum)
			continue;
		total += 8 + 128 + ((header->data_size & ~3) + 63) / 64 * 4;
	}
	return total;
}

void halo_tick_hash_live_objects_write(void *out)
{
	short absolute_index;

	for (absolute_index = 0; absolute_index < object_header_data->count; absolute_index++)
	{
		struct object_header_datum *header = (struct object_header_datum *)
			((char *)object_header_data->data + object_header_data->size * absolute_index);
		unsigned int head[2];

		if (!header->identifier || !header->datum)
			continue;
		head[0] = (unsigned int)absolute_index;
		head[1] = (unsigned int)(header->data_size & ~3);
		fwrite(head, sizeof(head), 1, (FILE *)out);
		{
			/* (the first 128 bytes whole, then a hash of each 64-byte block) */
			const unsigned char *bytes = (const unsigned char *)header->datum;
			unsigned char first[128];
			unsigned long offset, k;

			memset(first, 0, sizeof(first));
			memcpy(first, bytes, head[1] < 128 ? head[1] : 128);
			fwrite(first, 1, 128, (FILE *)out);
			for (offset = 0; offset < head[1]; offset += 64)
			{
				unsigned int hash = 2166136261u;

				for (k = offset; k < offset + 64 && k < head[1]; k++)
					hash = (hash ^ bytes[k]) * 16777619u;
				fwrite(&hash, sizeof(hash), 1, (FILE *)out);
			}
		}
	}
}
#endif

boolean object_mark_function(
	long object_index)
{
	boolean result;
	struct object_datum *object = object_get(object_index);

#ifdef HALO_LINUX
	if (halo_thread_object_marks_active)
		return thread_object_mark(object_index);
#endif
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 3543, object_globals->object_marker_initialized);

#ifdef HALO_LINUX
	result = object_mark_stamp(object_index, object);
#else
	if (object->object.magic_number!=global_object_marker)
	{
		object->object.magic_number = global_object_marker;
		result = TRUE;
	}
	else
	{
		result = FALSE;
	}
#endif

	return result;
}

void objects_place(
	void)
{
	object_globals->initial_placement = TRUE;
	object_types_place_all(global_scenario_get());
	object_globals->initial_placement = FALSE;

	return;
}

long find_objects_from_point_vector(
	real_point3d const *position,
	real_vector3d const *direction, 
	boolean (*add_object_function)(long, void *),
	void *custom_data,
	long maximum_object_count,
	long *object_indices)
{
	long state = 0;

	if (scenario_leaf_index_from_point(position)!=NONE)
	{
		short cluster_index = TAG_BLOCK_GET_ELEMENT(
			&global_structure_bsp_get()->leaves,
			scenario_leaf_index_from_point(position) & LONG_MAX,
			struct structure_leaf)->cluster_index;

		if (cluster_index!=NONE)
		{
			unsigned long *cluster_pvs;
			short i;
			short bit_vector_size;

			object_marker_begin();

			cluster_pvs = structure_bsp_get_cluster_pvs(global_structure_bsp_get(), cluster_index);
			bit_vector_size = BIT_VECTOR_SIZE_IN_LONGS(global_structure_bsp_get()->clusters.count);

			for (i = 0; i<bit_vector_size; ++i)
			{
				if (cluster_pvs[i])
				{
					short offset = (short)(i << 5);
					short size = MIN(offset + LONG_BITS, global_structure_bsp_get()->clusters.count);
					short j;

					for (j = offset; j<size; ++j)
					{
						if (BIT_VECTOR_TEST_FLAG(cluster_pvs, j))
						{
							long reference;
							long k;
							for (k = cluster_get_first_collideable_object(&reference, j);
								k!=NONE;
								k = cluster_get_next_collideable_object(&reference))
							{
								if (object_mark_function(k))
								{
									state = recursive_object_adder(
										k,
										add_object_function,
										custom_data,
										state,
										maximum_object_count,
										object_indices);
								}
							}
						}
					}
				}
			}

			object_marker_end();
		}
	}

	return state;
}

void objects_dump_memory(
	void)
{
	struct dump_datum dumps[MAXIMUM_DUMPS];
	struct dump_datum dumps_by_type[NUMBER_OF_OBJECT_TYPES];
	struct object_iterator iterator;

	struct object_datum *object;
	struct object_header_datum *header;
	FILE *file;
	short object_type;
	short object_num;

	short dump_count = 0;
	short overflowed_count = 0;

	memset(dumps, 0, sizeof(dumps));
	memset(dumps_by_type, 0, sizeof(dumps_by_type));
	
	for (object_type = 0; object_type<NUMBER_OF_OBJECT_TYPES; ++object_type)
	{
		dumps_by_type[object_type].object_type = object_type;
		dumps_by_type[object_type].definition_index = NONE;
	}
	
	object_iterator_new(&iterator, _object_mask_all, 0);
	
	while (object = (struct object_datum *)object_iterator_next(&iterator))
	{
		short index = NONE;
		
		for (object_num = 0; object_num<dump_count; ++object_num)
		{
			if (dumps[object_num].definition_index==object->definition_index)
			{
				index = object_num;
				break;
			}
		}

		if (index==NONE)
		{
			if (dump_count<(short)NUMBEROF(dumps))
			{
				index = dump_count++;
				dumps[index].object_type = NONE;
				dumps[index].definition_index = object->definition_index;
			}
			else
			{
				++overflowed_count;
			}
		}

		header = object_header_get(iterator.index);

		if (index!=NONE)
		{
			object_add_to_dump(iterator.index, &dumps[index]);
		}

		match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 4905, (header->type >= 0) && (header->type < NUMBER_OF_OBJECT_TYPES));
		object_add_to_dump(iterator.index, &dumps_by_type[header->type]);
	}

	qsort(
		dumps,
		dump_count,
		sizeof(struct dump_datum),
		(int(__cdecl *)(const void *, const void *))sort_dumps);
	qsort(
		dumps_by_type,
		NUMBEROF(dumps_by_type),
		sizeof(struct dump_datum),
		(int(__cdecl *)(const void *, const void *))sort_dumps);

	file = fopen("d:\\object_memory.txt", "a+b");
	if (file)
	{
		{
			struct objects_information information;

			objects_information_get(&information);

			fprintf(
				file,
				"#%d objects (#%d active) using %3.2f%% of available memory\n\n",
				information.object_count,
				information.active_object_count,
				100.f * information.used_memory);
		}
		
		fprintf(file, "OBJECTS BY TYPE\n");
		fprintf(file, "number (active) [garbage/   dead/outside/at-rest] maxsize totsize\n");
		for (object_type = 0; object_type<NUMBER_OF_OBJECT_TYPES; object_type++)
		{
			object_dump_write(file, &dumps_by_type[object_type]);
		}

		fprintf(file, "\n");
		fprintf(file, "OBJECTS BY DEFINITION\n");
		fprintf(file, "number (active) [garbage/   dead/outside/at-rest] maxsize totsize\n");
		for (object_num = 0; object_num<dump_count; object_num++)
		{
			object_dump_write(file, &dumps[object_num]);
		}

		fprintf(file, "\n");

		if (overflowed_count>0)
		{
			fprintf(
				file,
				"WARNING: overflowed MAXIMUM_DUMPS (%d), this dump does not include %d objects that would not fit!\n",
				MAXIMUM_DUMPS,
				overflowed_count);
		}

		fprintf(file, "\n");
		fclose(file);
	}

	return;
}

void objects_initialize(
	void)
{
	damage_initialize();
	widgets_initialize();
	object_types_initialize();
	lights_initialize();

	if (!game_in_editor())
	{
		object_header_data = game_state_data_new("object", MAXIMUM_OBJECTS_PER_MAP, sizeof(struct object_header_datum));
		object_memory_pool = game_state_memory_pool_new("objects", OBJECT_MEMORY_POOL_SIZE);
	}
	else
	{
#ifdef HALO_LINUX
		/* five times the native builds' object limit would not fit a data
		array's short count */
		object_header_data = data_new("object", SHORT_MAX, sizeof(struct object_header_datum));
#else
		object_header_data = data_new("object", MAXIMUM_OBJECTS_PER_MAP*5, sizeof(struct object_header_datum));
#endif
		object_memory_pool = memory_pool_new("objects", OBJECT_MEMORY_POOL_SIZE*5);
	}
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 216, object_header_data && object_memory_pool);

	object_globals = (struct object_globals *)game_state_malloc("object globals", NULL, sizeof(*object_globals));
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 219, object_globals);
#ifdef HALO_LINUX
	object_extra_regions_allocate();
#endif

	object_name_list_allocate();
	cluster_partition_new(&collideable_object_cluster_partition, "collideable object");
	cluster_partition_new(&noncollideable_object_cluster_partition, "noncollideable object");
#ifdef HALO_LINUX
	collideable_object_cluster_partition.datum_data = object_header_data;
	noncollideable_object_cluster_partition.datum_data = object_header_data;
	halo_epoch_guard_constructions(object_header_data);
#endif

	return;
}

void objects_initialize_for_new_map(
	void)
{
	damage_initialize_for_new_map();
	widgets_initialize_for_new_map();
	object_types_initialize_for_new_map();
	lights_initialize_for_new_map();
#ifdef HALO_LINUX
	/* port: the last map's waist and mesh forgotten
	(port/linux/game/first_person_legs.c) */
	first_person_legs_reset();
	/* port: the last map's ragdolls let go (port/linux/game/ragdolls.c) */
	ragdolls_reset();
	/* port: Halo 2's object sleep forgotten (port/linux/game/h2_object_sleep.c) */
	h2_object_sleep_reset();
#endif
	
	data_make_valid(object_header_data);
	object_name_list_clear();
#ifdef HALO_LINUX
	object_extra_regions_clear(NONE);
#endif

	cluster_partition_make_valid(&collideable_object_cluster_partition);
	cluster_partition_make_valid(&noncollideable_object_cluster_partition);
	memset(object_globals->last_active_cluster_bits, 0, sizeof(object_globals->last_active_cluster_bits));
	memset(object_globals->active_cluster_bits, 0, sizeof(object_globals->active_cluster_bits));
	object_globals->pvs_activation_type = 0;
	object_globals->object_marker_initialized = FALSE;
	global_object_marker = 0;
	object_globals->first_garbage_object_index = NONE;
	object_globals->active_garbage_object_count = 0;
	object_globals->last_garbage_warn_time = 0;

	return;
}

void objects_dispose_from_old_map(
	void)
{
#ifdef HALO_LINUX
	/* port: the map's Jolt level mesh no longer kept for a revert
	(port/linux/game/ragdolls_props.c) */
	{
		void ragdolls_props_map_left(void);

		ragdolls_props_map_left();
		/* (and the map's ragdolls, props and Jolt world let go now, as the
		next map's objects_initialize_for_new_map does: kept until then,
		03b's world - 3.2 MB of the Vita's C heap - lay through 04a's load,
		its AI's and sounds' steps, which ran the heap out) */
		ragdolls_reset();
	}
#endif
	damage_dispose_from_old_map();
	widgets_dispose_from_old_map();
	object_types_dispose_from_old_map();
	lights_dispose_from_old_map();

	if (object_header_data->valid)
	{
		long i;
		for (i = data_next_index(object_header_data, NONE);
			i!=NONE;
			i = data_next_index(object_header_data, i))
		{
			struct data_array *data = object_header_data;
			struct object_header_datum *header = object_header_get(i);
			
			if (header->datum)
			{
				memory_pool_block_free(object_memory_pool, (void**)&header->datum);
			}

#ifdef HALO_LINUX
			halo_ptick_object_deleted(i); /* (ptick.h) */
#endif
			datum_delete(data, i);
			header->datum = NULL;
			header->flags = 0;
		}
		data_make_invalid(object_header_data);
	}

	cluster_partition_make_invalid(&collideable_object_cluster_partition);
	cluster_partition_make_invalid(&noncollideable_object_cluster_partition);

	return;
}

void objects_dispose(
	void)
{
	widgets_dispose();
	object_types_dispose();
	lights_dispose();

	if (!game_in_editor())
	{
		if (object_header_data)
		{
			object_header_data = 0;
		}
	}
	else
	{
		data_dispose(object_header_data);
	}

	if (object_memory_pool)
	{
		object_memory_pool = NULL;
	}

	object_name_list_free();
	cluster_partition_delete(&collideable_object_cluster_partition);
	cluster_partition_delete(&noncollideable_object_cluster_partition);

	return;
}

void object_activate(
	long object_index)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);

	if (!TEST_FLAG(header->flags, _object_header_active_bit) &&
		!TEST_FLAG(object->object.flags, _object_cannot_be_activated_bit) &&
		object->object.parent_object_index==NONE)
	{
		SET_FLAG(header->flags, _object_header_active_bit, TRUE);
	}

	return;
}

void object_deactivate(
	long object_index)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);

	if (TEST_FLAG(header->flags, _object_header_active_bit))
	{
		SET_FLAG(header->flags, _object_header_active_bit, FALSE);
	}

	return;
}

void object_reset(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	object->object.translational_velocity = *global_zero_vector3d;
	object->object.angular_velocity = *global_zero_vector3d;
	SET_FLAG(object->object.flags, _object_at_rest_bit, FALSE);
#ifdef HALO_LINUX
	h2_object_sleep_wake_fast(object_index); /* (port) Halo 2's object sleep */
#endif
	object_type_reset(object_index);

	return;
}

void object_placement_data_new(
	struct object_placement_data *data,
	long definition_index,
	long owner_object_index)
{
	long i;
	struct object_header_datum *header;

	memset(data, 0, sizeof(*data));

	data->definition_index = definition_index;
	data->flags = 0;
	data->forward = *global_forward3d;
	data->up = *global_up3d;
	data->variant_number = 0;

	header = object_header_try_and_get(owner_object_index);
	if (header && FLAG(header->type) && header->datum)
	{
		struct object_datum *object = header->datum;

		data->owner_object_index = owner_object_index;
		data->owner_player_index = object->object.owner_player_index;
		data->owner_team_index = object->object.owner_team_index;
	}
	else
	{
		data->owner_object_index = NONE;
		data->owner_player_index = NONE;
		data->owner_team_index = NONE;
	}

	i = 0;
	do
	{
		data->change_colors[i] = *global_real_rgb_white;
		i++;
	}
	while (i<NUMBEROF(data->change_colors));

	return;
}

#ifdef HALO_LINUX
/* (port, ptick.h) the shared-list half of object_disconnect_from_map (above) */
void object_disconnect_from_map_list_half(
	long object_index)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = header->datum;

	/* (ptick.h) the sphere it leaves the lists with, for the pending speculations' validation */
	halo_ptick_relink_event(&object->object.bounding_sphere_center, object->object.bounding_sphere_radius);
	halo_ptick_relink_begin();
	cluster_partition_disconnect(
		(TEST_FLAG(object->object.flags, _object_has_collision_model_bit) ?
			&collideable_object_cluster_partition :
			&noncollideable_object_cluster_partition
		),
		object_index,
		&object->object.first_cluster_reference_index);
	halo_ptick_relink_end();
}
#endif

void object_disconnect_from_map(
	long object_index)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = header->datum;

#ifdef HALO_LINUX
	ai_rays_world_changed_at(0);
#endif

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 957, DATUM_INDEX_TO_IDENTIFIER(object_index));
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 958, TEST_FLAG(object->object.flags, _object_connected_to_map_bit));

	if (object->object.parent_object_index!=NONE)
	{
#ifdef HALO_LINUX
		objects_asleep_functions_forget(object->object.parent_object_index); /* (perf/vita-native: its tree changes) */
#endif
		object_remove_from_list(&object_get(object->object.parent_object_index)->object.first_child_object_index, object_index);
	}
	else
	{
		/* (port, ptick.h: the partition half now, or at the commit; the
		deactivation now in both cases) */
		if (!(halo_ptick_speculating && halo_ptick_defer_object(_ptick_deferred_disconnect, object_index)))
			object_disconnect_from_map_list_half(object_index);
		if (TEST_FLAG(header->flags, _object_header_automatically_deactivate_bit))
		{
			object_deactivate(object_index);
		}
	}

	SET_FLAG(object->object.flags, _object_connected_to_map_bit, FALSE);
	SET_FLAG(header->flags, _object_header_connected_to_map_bit, FALSE);

	return;
}

short object_get_first_cluster(
	struct object_cluster_iterator *iterator,
	long object_index)
{
	long ultimate_parent_index = object_get_ultimate_parent(object_index);
	
	iterator->cluster_partition = TEST_FLAG(object_get(ultimate_parent_index)->object.flags, _object_has_collision_model_bit) ?
		&collideable_object_cluster_partition :
		&noncollideable_object_cluster_partition;

	return cluster_partition_get_first_cluster(
		iterator->cluster_partition,
		&iterator->reference_index,
		object_get(ultimate_parent_index)->object.first_cluster_reference_index);
}

real_matrix4x3 *object_get_node_matrices(
	long object_index)
{
#ifdef HALO_LINUX
	/* while a frame is drawn, the pose between the last two ticks
	(port/linux/game/render_interpolation.c) */
	real_matrix4x3 *interpolated = render_interpolation_object_node_matrices(object_index);

	if (interpolated)
		return interpolated;
#endif
	return (real_matrix4x3 *)object_header_block_get(object_index, &object_get(object_index)->object.node_matrices);
}

char const *object_get_attachment_marker_name(
	long object_index,
	short attachment_index)
{
	const char *result;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (VALID_INDEX(attachment_index, object_definition->object.attachments.count))
	{
		result = TAG_BLOCK_GET_ELEMENT(
			&object_definition->object.attachments,
			attachment_index,
			struct object_attachment_definition)->marker_name;
	}
	else
	{
		result = NULL;
	}

	return result;
}

boolean object_has_node(
	long object_index,
	short node_index)
{
	struct object_datum *object = object_get(object_index);
	long model_index = object_definition_get(object->definition_index)->object.model.index;
	boolean result = FALSE;

	if (model_index==NONE)
	{
		if (!node_index)
		{
			result = TRUE;
		}
	}
	else
	{
		struct model *model = model_definition_get(model_index);
		if (VALID_INDEX(node_index, model->nodes.count))
		{
			result = TRUE;
		}
	}

	return result;
}

void object_set_automatic_deactivation(
	long object_index,
	boolean automatic_deactivation)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);

	SET_FLAG(header->flags, _object_header_automatically_deactivate_bit, automatic_deactivation);
	
	if (automatic_deactivation)
	{
		if (object->object.parent_object_index==NONE && object->object.location.cluster_index==NONE)
		{
			object_deactivate(object_index);
		}
	}
	else
	{
		if (!TEST_FLAG(header->flags, _object_header_active_bit))
		{
			object_activate(object_index);
		}
	}

	return;
}

void object_set_visibility(
	long object_index,
	boolean visible_flag)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (object_definition->object.model.index!=NONE)
	{
		if (TEST_FLAG(object->object.flags, _object_invisible_bit) && visible_flag)
		{
			object_connect_lights(object_index, FALSE, TRUE);
		}
		else if (!TEST_FLAG(object->object.flags, _object_invisible_bit) && !visible_flag)
		{
			object_connect_lights(object_index, TRUE, FALSE);
		}
	}

	if (!visible_flag || object_definition->object.model.index!=NONE)
	{
		struct object_header_datum *header = object_header_get(object_index);

		SET_FLAG(object->object.flags, _object_invisible_bit, !visible_flag);
		SET_FLAG(header->flags, _object_header_visible_bit, visible_flag);
	}

	return;
}

void object_get_velocities(
	long object_index,
	real_vector3d *translational_velocity,
	real_vector3d *angular_velocity)
{
	struct object_datum *ultimate_parent = object_get(object_index);

#ifdef HALO_LINUX
	/* port: the render asks this too (object_render_state_refresh's
	lighting interpolation, the motion sensor) while the tick, on a thread
	of its own (HALO_TICK_THREAD, the Vita's), detaches objects (a weapon
	dropped, a unit out of its vehicle): each parent read once (as the tick
	reads it) and checked, the walk stopping at one the render no longer
	sees (it was checked, then read again: object_get(NONE)) */
	for (;;)
	{
		long parent_object_index = *(volatile long *)&ultimate_parent->object.parent_object_index;
		struct object_datum *parent = parent_object_index!=NONE ? object_try_and_get(parent_object_index) : NULL;

		if (!parent)
			break;
		ultimate_parent = parent;
	}
#else
	while (ultimate_parent->object.parent_object_index!=NONE)
	{
		ultimate_parent = object_get(ultimate_parent->object.parent_object_index);
	}
#endif

	if (translational_velocity)
	{
		*translational_velocity = ultimate_parent->object.translational_velocity;
	}

	if (angular_velocity)
	{
		*angular_velocity = ultimate_parent->object.angular_velocity;
	}

	return;
}

struct location *object_get_location(
	long object_index,
	struct location *location)
{
	*location = object_get(object_get_ultimate_parent(object_index))->object.location;

	return location;
}

void object_start_interpolation(
	long object_index,
	short frame_count)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);
	short node_count = model_definition_get(object_definition->object.model.index)->nodes.count;

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1523, !TEST_FLAG(_object_mask_cannot_interpolate, object->object.type));

	memcpy(
		object_header_block_get(object_index, &object->object.original_node_orientations),
		object_header_block_get(object_index, &object->object.node_orientations),
		sizeof(real_orientation)*node_count);
	if (frame_count>=
		object->object.animation.interpolation_frame_count-
		object->object.animation.interpolation_frame_index
	)
	{
		object->object.animation.interpolation_frame_index = 0;
		object->object.animation.interpolation_frame_count = frame_count;
	}

	return;
}

void object_offset_interpolation(
	long object_index,
	real_vector3d *offset)
{
	struct object_datum *object = object_get(object_index);

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1546, !TEST_FLAG(_object_mask_cannot_interpolate, object->object.type));

	if (object->object.animation.interpolation_frame_count)
	{
		real_orientation* orientation = (real_orientation *)object_header_block_get(
			object_index,
			&object->object.original_node_orientations);
		orientation->translation.x+= offset->i;
		orientation->translation.y+= offset->j;
		orientation->translation.z+= offset->k;
	}

	return;
}

void object_permute_region(
	long object_index,
	char *permutation_name,
	short desired_region_index,
	boolean active_flag)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (object_definition->object.model.index!=NONE)
	{
		short region_index;
		struct model* model = model_definition_get(object_definition->object.model.index);
		
		/* port: no more regions than the object's region_permutations holds
		(a map's count; retail has up to 8) */
		for (region_index = 0; region_index<MIN(model->regions.count, OBJECT_REGIONS_WITH_STATE); region_index++)
		{
			if (desired_region_index==NONE || desired_region_index==region_index)
			{
				short permutation_index;
				struct model_region *region = TAG_BLOCK_GET_ELEMENT(
					&model->regions,
					region_index,
					struct model_region);

				/* port: no more permutations than a region has room for (a map's
				count, which a short counter would never reach; retail has up
				to 12) */
				for (permutation_index = 0; permutation_index<MIN(region->permutations.count, MAXIMUM_PERMUTATIONS_PER_MODEL_REGION); permutation_index++)
				{
					struct model_region_permutation *permutation = TAG_BLOCK_GET_ELEMENT(
						&region->permutations,
						permutation_index,
						struct model_region_permutation);
					
					if (!_stricmp(permutation->name, permutation_name))
					{
						object_region_permutation_set(object_index, region_index, (byte)(active_flag ? permutation_index : 0));
						break;
					}
				}
			}
		}
	}

	return;
}

/* port: the side table of an object's regions past its datum's
MAXIMUM_REGIONS_PER_OBJECT (objects.h): one entry per absolute object index,
valid for the object index (its identifier) that wrote it last - a new object
in the slot reads permutation 0 and no damage until its creation chooses its
regions (object_select_random_region_permutations_by_variant; object_new
clears its slot first). It lives in the game state (game_state_malloc in
objects_initialize, cleared for each map), so a saved game and a revert keep a
destroyed region 8+ destroyed and its damage, as the datum's regions_destroyed
flags and its first 8 regions are kept. */
enum { OBJECT_EXTRA_REGIONS = OBJECT_REGIONS_WITH_STATE - MAXIMUM_REGIONS_PER_OBJECT };
static struct object_extra_regions
{
	long object_index;
	byte region_damage[OBJECT_EXTRA_REGIONS];
	byte region_permutations[OBJECT_EXTRA_REGIONS];
} *object_extra_regions;

static struct object_extra_regions *object_extra_regions_get(
	long object_index,
	boolean create)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	struct object_extra_regions *extra;

	if (object_index == NONE || !object_extra_regions ||
		absolute_index < 0 || absolute_index >= HALO_PORT_MAXIMUM_OBJECTS_PER_MAP)
		return NULL;
	extra = &object_extra_regions[absolute_index];
	if (extra->object_index != object_index)
	{
		if (!create)
			return NULL;
		csmemset(extra, 0, sizeof(*extra));
		extra->object_index = object_index;
	}
	return extra;
}

static void object_extra_regions_allocate(
	void)
{
	object_extra_regions = (struct object_extra_regions *)game_state_malloc("object extra regions", NULL,
		HALO_PORT_MAXIMUM_OBJECTS_PER_MAP * sizeof(*object_extra_regions));
	object_extra_regions_clear(NONE);
}

/* NONE: every slot (a new map); else the object's slot, owned by it with
no damage and permutation 0 (a new object) */
static void object_extra_regions_clear(
	long object_index)
{
	long absolute_index;

	if (!object_extra_regions)
		return;
	if (object_index == NONE)
	{
		long i;
		for (i = 0; i < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP; i++)
		{
			csmemset(&object_extra_regions[i], 0, sizeof(object_extra_regions[i]));
			object_extra_regions[i].object_index = NONE;
		}
		return;
	}
	absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	if (absolute_index >= 0 && absolute_index < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP)
	{
		csmemset(&object_extra_regions[absolute_index], 0, sizeof(object_extra_regions[absolute_index]));
		object_extra_regions[absolute_index].object_index = object_index;
	}
}

byte object_region_permutation_get(
	long object_index,
	short region_index)
{
	struct object_extra_regions *extra;

	if (region_index >= 0 && region_index < MAXIMUM_REGIONS_PER_OBJECT)
		return object_get(object_index)->object.region_permutations[region_index];
	if (region_index < MAXIMUM_REGIONS_PER_OBJECT || region_index >= OBJECT_REGIONS_WITH_STATE)
		return 0;
	extra = object_extra_regions_get(object_index, FALSE);
	return extra ? extra->region_permutations[region_index - MAXIMUM_REGIONS_PER_OBJECT] : 0;
}

void object_region_permutation_set(
	long object_index,
	short region_index,
	byte permutation_index)
{
	struct object_extra_regions *extra;

	if (region_index >= 0 && region_index < MAXIMUM_REGIONS_PER_OBJECT)
		object_get(object_index)->object.region_permutations[region_index] = permutation_index;
	else if (region_index >= MAXIMUM_REGIONS_PER_OBJECT && region_index < OBJECT_REGIONS_WITH_STATE &&
		(extra = object_extra_regions_get(object_index, TRUE)) != NULL)
	{
		extra->region_permutations[region_index - MAXIMUM_REGIONS_PER_OBJECT] = permutation_index;
	}
}

byte object_region_damage_get(
	long object_index,
	short region_index)
{
	struct object_extra_regions *extra;

	if (region_index >= 0 && region_index < MAXIMUM_REGIONS_PER_OBJECT)
		return object_get(object_index)->object.region_damage[region_index];
	if (region_index < MAXIMUM_REGIONS_PER_OBJECT || region_index >= OBJECT_REGIONS_WITH_STATE)
		return 0;
	extra = object_extra_regions_get(object_index, FALSE);
	return extra ? extra->region_damage[region_index - MAXIMUM_REGIONS_PER_OBJECT] : 0;
}

void object_region_damage_set(
	long object_index,
	short region_index,
	byte damage)
{
	struct object_extra_regions *extra;

	if (region_index >= 0 && region_index < MAXIMUM_REGIONS_PER_OBJECT)
		object_get(object_index)->object.region_damage[region_index] = damage;
	else if (region_index >= MAXIMUM_REGIONS_PER_OBJECT && region_index < OBJECT_REGIONS_WITH_STATE &&
		(extra = object_extra_regions_get(object_index, TRUE)) != NULL)
	{
		extra->region_damage[region_index - MAXIMUM_REGIONS_PER_OBJECT] = damage;
	}
}

byte *object_region_permutations_all(
	long object_index,
	byte *out)
{
	struct object_extra_regions *extra = object_extra_regions_get(object_index, FALSE);

	/* (perf/ce-floor) constant sizes: a few moves inline, not two calls into
	the C library (every object_get_marker_by_name: ~870 a tick in Halo CE's
	fights) */
	__builtin_memcpy(out, object_get(object_index)->object.region_permutations, MAXIMUM_REGIONS_PER_OBJECT);
	if (extra)
		__builtin_memcpy(out + MAXIMUM_REGIONS_PER_OBJECT, extra->region_permutations, OBJECT_EXTRA_REGIONS);
	else
		__builtin_memset(out + MAXIMUM_REGIONS_PER_OBJECT, 0, OBJECT_EXTRA_REGIONS);
	return out;
}

boolean object_get_function_value(
	long object_index,
	short function_index,
	real *value_reference)
{
	boolean result;
	struct object_datum *object = object_get(object_index);

	
	if (function_index==NONE)
	{
		*value_reference = 1.f;
		result = TRUE;
	}
#ifdef HALO_LINUX
	/* port: a Halo 2 Banshee's "wingtips", past its four functions (its
	canopy has its fourth): h2_vehicle_boost.c */
	else if (function_index==4)
	{
		extern real h2_vehicle_wingtip_value(long vehicle_index);

		*value_reference = h2_vehicle_wingtip_value(object_index);
		result = TRUE;
	}
	/* port: the Warthog's "jump" tail lights and the lights scaled by
	flashlights_allowed: h2_vehicle_boost.c */
	else if (function_index==5)
	{
		extern real h2_vehicle_tail_value(long vehicle_index);

		*value_reference = h2_vehicle_tail_value(object_index);
		result = TRUE;
	}
	else if (function_index==6)
	{
		extern real h2_vehicle_flashlight_value(long vehicle_index);

		*value_reference = h2_vehicle_flashlight_value(object_index);
		result = TRUE;
	}
#endif
	else
	{
		match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1654, function_index>=0 && function_index<NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS);

		/* port: a function the object can have (a map's index, from an
		attachment, a widget or a shader; retail's are NONE or 0-3), or
		it reads as off */
		if (VALID_INDEX(function_index, NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS))
		{
			*value_reference = object->object.outgoing_function_values[function_index];

			result = TEST_FLAG(object->object.functions_active_flags, function_index);
		}
		else
		{
			static boolean function_index_reported = FALSE;

			if (!function_index_reported)
			{
				function_index_reported = TRUE;
				error(
					_error_silent,
					"### ERROR %s asked for function #%d; it reads as off",
					tag_get_name(object->definition_index),
					function_index);
			}
			*value_reference = 0.f;
			result = FALSE;
		}
	}
	
	return result;
}

short objects_in_clusters_by_indices(
	unsigned long class_flags,
	short cluster_count,
	short const *cluster_indices,
	short maximum_object_count,
	long *object_indices)
{
	short cluster_index;

	short object_count = 0;

	if (!class_flags)
	{
		class_flags = NONE;
	}

	object_marker_begin();

	for (cluster_index = 0; cluster_index<cluster_count; ++cluster_index)
	{
		short cluster_num = cluster_indices[cluster_index];
		if (TEST_FLAG(class_flags, 0))
		{
			long reference;
			long object_index;

			for (object_index = cluster_get_first_collideable_object(&reference, cluster_num);
				object_index!=NONE;
				object_index = cluster_get_next_collideable_object(&reference))
			{
				if (object_mark_function(object_index))
				{
					if (object_count>=maximum_object_count)
					{
						object_marker_end();
						return object_count;
					}
					object_indices[object_count++] = object_index;
				}
			}
		}

		if (TEST_FLAG(class_flags, 1))
		{
			long reference;
			long object_index;

			for (object_index = cluster_get_first_noncollideable_object(&reference, cluster_num);
				object_index!=NONE;
				object_index = cluster_get_next_noncollideable_object(&reference))
			{
				if (object_mark_function(object_index))
				{
					if (object_count>=maximum_object_count)
					{
						object_marker_end();
						return object_count;
					}
					object_indices[object_count++] = object_index;
				}
			}
		}
	}

	object_marker_end();

	return object_count;
}

long object_index_from_name_index(
	short name_index)
{
	return name_index>=0 && name_index<MAXIMUM_OBJECT_NAMES_PER_SCENARIO ? object_name_list[name_index] : NONE;
}

void objects_disconnect_from_structure_bsp(
	void)
{
	struct object_datum *object;
	struct object_iterator iterator;

	object_iterator_new(&iterator, _object_mask_all, 0);
	while (object = (struct object_datum *)object_iterator_next(&iterator))
	{
		if (TEST_FLAG(object->object.flags, _object_connected_to_map_bit) &&
			object->object.parent_object_index==NONE)
		{
			object_disconnect_from_map(iterator.index);

			SET_FLAG(object->object.flags, _object_connected_to_map_bit, TRUE);
		}

		object_type_disconnect_from_structure_bsp(iterator.index);
	}

	return;
}

boolean object_visible_to_any_player(
	long object_index)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);
	boolean visible = FALSE;

	if (TEST_FLAG(header->flags, _object_header_active_bit) &&
		TEST_FLAG(object->object.flags, _object_connected_to_map_bit) &&
		!TEST_FLAG(object->object.flags, _object_outside_of_map_bit))
	{
		short cluster_index;
		struct object_cluster_iterator iterator;

		const unsigned long* pvs = players_get_combined_pvs();

		for (cluster_index = object_get_first_cluster(&iterator, object_index);
			cluster_index!=NONE && !BIT_VECTOR_TEST_FLAG(pvs, cluster_index);
			cluster_index = object_get_next_cluster(&iterator, object_index))
		{
			;
		}

		if (cluster_index!=NONE)
		{
			long player_index;
			const real radius_squared = object->object.bounding_sphere_radius*object->object.bounding_sphere_radius;
			
			for (player_index = data_next_index(player_data, NONE);
				player_index!=NONE;
				player_index = data_next_index(player_data, player_index))
			{
				struct player_datum *player = player_get(player_index);
				
				if (player->unit_index!=NONE)
				{
					real player_distance_squared;
					real_point3d player_position;

					unit_get_head_position(player->unit_index, &player_position);
					player_distance_squared = distance_squared3d(&player_position, &object->object.bounding_sphere_center);
					
					if (player_distance_squared<radius_squared)
					{
						visible = TRUE;
						break;
					}
					else
					{
						real_vector3d eye_to_point;
						
						real const sloppy_maximum_field_of_view = DEGREES_TO_RADIANS(45);
						struct unit_datum const *unit = unit_get(player->unit_index);
						real distance = normalize3d(vector_from_points3d(&player_position, &object->object.bounding_sphere_center, &eye_to_point));

						if ((!network_coop_active() || distance <= GARBAGE_VISIBLE_DISTANCE) &&
							dot_product3d(&unit->unit.desired_aiming_vector, &eye_to_point) > cosine(arctangent(object->object.bounding_sphere_radius, distance) + sloppy_maximum_field_of_view))
						{
							visible = TRUE;
							break;
						}
					}					
				}
			}
		}
	}

	return visible;
}

void object_pvs_activate(
	long object_index)
{
	object_pvs_set_object(object_index);

	return;
}

void objects_scripting_set_scale(
	long object_index,
	real scale,
	short interpolation_frame_count)
{
	if (object_index!=NONE)
	{
		struct object_datum *object = object_get(object_index);
		object->object.scale = scale;
		if (!TEST_FLAG(_object_mask_cannot_interpolate, object->object.type))
		{
			object_start_interpolation(object_index, interpolation_frame_count);
		}
	}

	return;
}

/* port: declared, not left implicit: an undeclared call reads its result as a whole
int, where these narrower results fill only part of the register (an x86 build with
link-time optimisation read the rest as garbage: every init.txt command was refused as
"playing in another's game"; the Vita's ARM ABI widens them, but see tools/vita_build.py) */
boolean network_game_distributed_client(void);

static void object_delete_initial_recursive(
	long object_index,
	boolean delete_siblings)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);

	/* port: a client of the distributed netcode deletes the host's objects
	on the host's word, a flag the host returns or resets included, so a
	client's flag deletion is no bug (ChupathingyCE 2ec77029, CC0: it halted
	debug builds in CTF games online; release builds check nothing) */
	/* port: nor an Infection zombie's skull, which the host deletes as the
	zombie drops it (port/linux/game/infection.c) */
	if (game_engine_running() && object->object.type == _object_type_weapon &&
		!network_game_distributed_client() && !infection_active())
	{
		match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 829, !(weapon_is_flag(object_index)));
	}
	
	if (object->object.first_child_object_index!=NONE)
	{
		object_delete_initial_recursive(object->object.first_child_object_index, TRUE);
	}

	if (delete_siblings)
	{
		if (object->object.next_object_index!=NONE)
		{
			object_delete_initial_recursive(object->object.next_object_index, TRUE);
		}
	}

#ifdef HALO_LINUX
	ai_rays_world_changed_at(1);
#endif
	SET_FLAG(header->flags, _object_header_being_deleted_bit, TRUE);

	object_set_visibility(object_index, FALSE);
	object_name_list_delete(object_index);

	return;
}

void object_delete(
	long object_index)
{
#ifdef HALO_LINUX
	if (!network_objects_may_delete(object_index))
		return;
#endif
#ifdef HALO_LINUX
	/* (ptick.h) a speculative run deletes only in its own tree (the flags written
	are the snapshot's); the serial side's deletion of an object is a write into it */
	if (HALO_PTICK_SPECULATING() && !halo_ptick_in_tree(object_index))
		halo_ptick_guard(_ptick_abort_other, "delete other");
	halo_ptick_touch(object_index);
#endif
	object_delete_initial_recursive(object_index, FALSE);

	return;
}

#ifdef HALO_LINUX
/* port: a Halo 2 level's collision carrier (no model, a collision model: an
instance of the structure's, h2_level.c) whose origin and middle are both in
solid ground still shows some face to the open: the cluster just in front of
the first of its surfaces that has one, so the collision tests find it */
static boolean object_carrier_location(
	long object_index,
	struct location *location)
{
	extern boolean h2_rules_level(void);
	struct object_datum *object = object_get(object_index);
	struct object_definition *definition = object_definition_get(object->definition_index);
	struct collision_model *collision;
	struct collision_node *node;
	struct collision_bsp *bsp;
	real_matrix4x3 const *matrix;
	long i;

	if (!h2_rules_level_fast() || definition->object.model.index!=NONE || definition->object.collision_model.index==NONE)
		return FALSE;
	collision = collision_model_definition_get(definition->object.collision_model.index);
	if (collision->nodes.count<1)
		return FALSE;
	node = TAG_BLOCK_GET_ELEMENT(&collision->nodes, 0, struct collision_node);
	if (node->bsps.count<1)
		return FALSE;
	bsp = TAG_BLOCK_GET_ELEMENT(&node->bsps, 0, struct collision_bsp);
	matrix = object_get_node_matrix(object_index, 0);
	for (i = 0; i<bsp->surfaces.count; i++)
	{
		struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, i, struct collision_surface);
		real_plane3d *plane = TAG_BLOCK_GET_ELEMENT(&bsp->bsp3d.planes, surface->plane_designator & 0x7FFFFFFF, real_plane3d);
		real side = surface->plane_designator<0 ? -0.05f : 0.05f;
		real_point3d middle = { 0.f, 0.f, 0.f }, world;
		long edge_index = surface->first_edge_index, count = 0;

		do
		{
			struct collision_edge *edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, struct collision_edge);
			int which = edge->surface_indices[0]==i ? 0 : 1;
			struct collision_vertex *vertex = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, edge->vertex_indices[which], struct collision_vertex);

			middle.x += vertex->point.x;
			middle.y += vertex->point.y;
			middle.z += vertex->point.z;
			count++;
			edge_index = edge->edge_indices[which];
		}
		while (edge_index!=surface->first_edge_index && count<256);
		middle.x = middle.x/count + plane->n.i*side;
		middle.y = middle.y/count + plane->n.j*side;
		middle.z = middle.z/count + plane->n.k*side;
		matrix4x3_transform_point(matrix, &middle, &world);
		scenario_location_from_point(location, &world);
		if (location->cluster_index!=NONE)
			return TRUE;
	}

	return FALSE;
}
#endif

static boolean object_has_always_active_child(long object_index);

#ifdef HALO_LINUX
/* (perf/vita-native) An object put back in the map where it was: a machine
whose device position changed is translated to its own position every tick
(machine_update: ~37 gears and doors a tick on Cairo Station), and each
time its bounding sphere's centre was walked down the bsp for its leaf and
the sphere through the cluster portals for its clusters - both functions of
the structure bsp (halo_structure_bsp_generation), the centre and the
radius alone, as the lights' are (object_lights.c, light_clusters_in_sphere).
Kept by object while those stay the same bits; the lists are then relinked
as ever (cluster_partition_reconnect_to_clusters). HALO_OBJECT_RELINK_CACHE=0
walks as before; =2 walks too and compares (the log names a difference). */
#define OBJECT_RELINK_CACHE_ENTRIES 256
#define OBJECT_RELINK_CACHE_CLUSTERS 12
struct object_relink_cache_entry
{
	long object_index;
	unsigned long structure_bsp_generation;
	real_point3d center;
	struct location location; /* (of the centre; cluster NONE: not kept) */
	real radius;
	short clusters_location_cluster_index;
	short cluster_count; /* (NONE: not kept) */
	short cluster_indices[OBJECT_RELINK_CACHE_CLUSTERS];
};
static struct object_relink_cache_entry *object_relink_cache_entries;
static int object_relink_cache_mode = -1;
static unsigned long object_relink_cache_mode_seen;
unsigned long object_relink_cache_census[5]; /* location hits, misses, cluster hits, misses, mismatches */

static struct object_relink_cache_entry *object_relink_cache_entry_get(
	long object_index,
	real_point3d const *center)
{
	extern unsigned long halo_structure_bsp_generation;
	struct object_relink_cache_entry *entry;

	/* (native_switch.h; its entries hold what they were asked with: good under any value) */
	halo_native_switch("HALO_OBJECT_RELINK_CACHE", &object_relink_cache_mode, &object_relink_cache_mode_seen);
	if (object_relink_cache_mode && !object_relink_cache_entries)
	{
		object_relink_cache_entries = (struct object_relink_cache_entry *)calloc(OBJECT_RELINK_CACHE_ENTRIES, sizeof(*object_relink_cache_entries));
	}
	/* (the tick's own thread only: a helper's speculative run walks) */
	if (!object_relink_cache_mode || !object_relink_cache_entries || !halo_epoch_mutator_alone_inline() || halo_ptick_speculating)
		return NULL;
	entry = &object_relink_cache_entries[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index) % OBJECT_RELINK_CACHE_ENTRIES];
	if (entry->object_index != object_index ||
		entry->structure_bsp_generation != halo_structure_bsp_generation ||
		memcmp(&entry->center, center, sizeof(entry->center)))
	{
		entry->object_index = object_index;
		entry->structure_bsp_generation = halo_structure_bsp_generation;
		entry->center = *center;
		entry->location.cluster_index = NONE;
		entry->cluster_count = NONE;
	}
	return entry;
}

/* scenario_location_from_point for an object's bounding sphere centre */
static void object_relink_location_from_center(
	long object_index,
	struct location *location,
	real_point3d const *center)
{
	struct object_relink_cache_entry *entry = object_relink_cache_entry_get(object_index, center);

	if (entry && entry->location.cluster_index != NONE)
	{
		object_relink_cache_census[0]++;
		*location = entry->location;
		if (object_relink_cache_mode == 2)
		{
			struct location walked;

			scenario_location_from_point(&walked, center);
			if (walked.leaf_index != location->leaf_index || walked.cluster_index != location->cluster_index ||
				walked.bonus != location->bonus)
			{
				if (object_relink_cache_census[4]++ < 8)
					platform_log("object relink cache: object 0x%08lx kept leaf %ld cluster %d, the walk found leaf %ld cluster %d",
						(unsigned long)object_index, (long)location->leaf_index, (int)location->cluster_index,
						(long)walked.leaf_index, (int)walked.cluster_index);
				*location = walked;
			}
		}
		return;
	}
	object_relink_cache_census[1]++;
	scenario_location_from_point(location, center);
	if (entry && location->cluster_index != NONE)
		entry->location = *location;
}

/* cluster_partition_clusters_in_sphere for an object's bounding sphere */
static short object_relink_clusters_in_sphere(
	long object_index,
	real_point3d const *center,
	real radius,
	struct location const *location,
	short *cluster_indices)
{
	struct object_relink_cache_entry *entry = object_relink_cache_entry_get(object_index, center);
	short cluster_count;

	{
		/* (HALO_OBJECT_RELINK_CACHE_LOG=1: the census every 20000 relinks) */
		static int log_on = -1;

		if (log_on < 0)
			log_on = getenv("HALO_OBJECT_RELINK_CACHE_LOG") != NULL;
		if (log_on && (object_relink_cache_census[2] + object_relink_cache_census[3]) % 20000 == 19999)
			platform_log("object relink cache: location %lu kept / %lu walked, clusters %lu kept / %lu walked, %lu mismatches",
				object_relink_cache_census[0], object_relink_cache_census[1], object_relink_cache_census[2],
				object_relink_cache_census[3], object_relink_cache_census[4]);
	}
	if (entry && entry->cluster_count != NONE &&
		entry->clusters_location_cluster_index == location->cluster_index &&
		!memcmp(&entry->radius, &radius, sizeof(radius)))
	{
		object_relink_cache_census[2]++;
		cluster_count = entry->cluster_count;
		memcpy(cluster_indices, entry->cluster_indices, cluster_count * sizeof(*cluster_indices));
		if (object_relink_cache_mode == 2)
		{
			short walked_indices[CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS];
			short walked_count = cluster_partition_clusters_in_sphere(center, radius, location, walked_indices);

			if (walked_count != cluster_count || memcmp(walked_indices, cluster_indices, cluster_count * sizeof(*cluster_indices)))
			{
				if (object_relink_cache_census[4]++ < 8)
					platform_log("object relink cache: object 0x%08lx kept %d clusters, the walk found %d",
						(unsigned long)object_index, (int)cluster_count, (int)walked_count);
				memcpy(cluster_indices, walked_indices, walked_count * sizeof(*cluster_indices));
				cluster_count = walked_count;
			}
		}
		return cluster_count;
	}
	object_relink_cache_census[3]++;
	cluster_count = cluster_partition_clusters_in_sphere(center, radius, location, cluster_indices);
	if (entry)
	{
		if (cluster_count <= OBJECT_RELINK_CACHE_CLUSTERS)
		{
			entry->radius = radius;
			entry->clusters_location_cluster_index = location->cluster_index;
			entry->cluster_count = cluster_count;
			memcpy(entry->cluster_indices, cluster_indices, cluster_count * sizeof(*cluster_indices));
		}
		else
			entry->cluster_count = NONE;
	}
	return cluster_count;
}
#endif

#ifdef HALO_LINUX
/* (port, ptick.h) the half of object_reconnect_to_map that touches the shared
cluster lists and the activation: run at once by a serial update, recorded by a
speculative one and replayed at its commit (the object's fields are then
what the serial run would have had at this point) */
void object_reconnect_to_map_list_half(
	long object_index,
	real_point3d const *center,
	real radius,
	struct location const *location)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = header->datum;

	/* (ptick.h) the sphere it enters the lists with, for the pending speculations' validation */
	halo_ptick_relink_event(center, radius);
	halo_ptick_relink_begin();
	{
		/* (perf/vita-native: cluster_partition_reconnect, its clusters kept
		while the object's sphere stays - object_relink_clusters_in_sphere) */
		short cluster_indices[CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS];
		short cluster_count;

		HALO_OBJECTS_PHASE_PUSH(_objects_phase_map);
		cluster_count = object_relink_clusters_in_sphere(object_index, center, radius, location, cluster_indices);
		cluster_partition_reconnect_to_clusters(
			(TEST_FLAG(object_get(object_index)->object.flags, _object_has_collision_model_bit) ?
				&collideable_object_cluster_partition :
				&noncollideable_object_cluster_partition
			),
			object_index,
			&object->object.first_cluster_reference_index,
			cluster_count,
			cluster_indices);
		HALO_OBJECTS_PHASE_POP();
	}
	halo_ptick_relink_end();
}
#endif

void object_reconnect_to_map(
	long object_index,
	struct location const *location)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = header->datum;

#ifdef HALO_LINUX
	ai_rays_world_changed_at(2);
#endif

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 879, DATUM_INDEX_TO_IDENTIFIER(object_index));
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 880, !TEST_FLAG(object->object.flags, _object_connected_to_map_bit));
#ifdef HALO_LINUX
	/* (port) placed, moved or attached: awake (Halo 2's 0xb75a0, 0xb93b0; h2_object_sleep.c) */
	h2_object_sleep_wake_fast(object_index);
#endif

	if (object->object.parent_object_index!=NONE)
	{
		struct object_datum *parent_object = object_get(object->object.parent_object_index);
#ifdef HALO_LINUX
		objects_asleep_functions_forget(object->object.parent_object_index); /* (perf/vita-native: its tree changes) */
#endif
		object_add_to_list(&parent_object->object.first_child_object_index, object_index);

		SET_FLAG(header->flags, _object_header_child_bit, TRUE);
		object->object.location.cluster_index =NONE;
	}
	else
	{
#ifdef HALO_LINUX
		/* location may point here after the if below: declared inside it,
		the location would be read after its lifetime ended, which an
		optimising compiler is free to break (release builds crashed placing
		objects at level start, reading a stack slot reused meanwhile) */
		struct location bounding_sphere_location;

#endif
		if (!location)
		{
#ifndef HALO_LINUX
			struct location bounding_sphere_location;
#endif

#ifdef HALO_LINUX
			/* (perf/vita-native: kept while the centre stays) */
			object_relink_location_from_center(object_index, &bounding_sphere_location, &object->object.bounding_sphere_center);
#else
			scenario_location_from_point(&bounding_sphere_location, &object->object.bounding_sphere_center);
#endif
			location = &bounding_sphere_location;

			if (bounding_sphere_location.cluster_index==NONE)
			{
				scenario_location_from_point(&bounding_sphere_location, &object->object.position);
#ifdef HALO_LINUX
				if (bounding_sphere_location.cluster_index==NONE)
				{
					struct location carrier;

					if (object_carrier_location(object_index, &carrier))
						bounding_sphere_location = carrier;
				}
#endif
			}
		}

		if (location->cluster_index!=NONE)
		{
			object->object.location = *location;
#ifdef HALO_LINUX
			/* (port) the original game's bug: the locations made on the
			stack never set bonus (only scenario_location_award_bonus
			writes it, to NONE, and play never reads it), so the stack's
			garbage was copied into the object - into game state, saved
			games and the resting lights' hash below (Sierra-III's handoff,
			5.6) */
			object->object.location.bonus = (word)NONE;
#endif
			header->cluster_index = object->object.location.cluster_index;

			SET_FLAG(object->object.flags, _object_outside_of_map_bit, FALSE);
		}
		else
		{
			SET_FLAG(object->object.flags, _object_outside_of_map_bit, TRUE);
		}

		SET_FLAG(header->flags, _object_header_child_bit, FALSE);

		/* (port, ptick.h) the shared-list half: now, or recorded for the commit */
		/* (the global's test first, as every ptick guard: nothing speculates -> no call) */
		if (!(halo_ptick_speculating && halo_ptick_defer_reconnect(object_index, &object->object.bounding_sphere_center, object->object.bounding_sphere_radius, &object->object.location)))
			object_reconnect_to_map_list_half(object_index, &object->object.bounding_sphere_center, object->object.bounding_sphere_radius, &object->object.location);

		/* (the activation runs now in both cases: it reads the header's cluster and the
		PVS, touches flags and lights, never the partition lists - the speculative
		run's later code sees the active bit as the serial run's does) */
		if (TEST_FLAG(header->flags, _object_header_automatically_deactivate_bit))
		{
			/* (port: a root carrying an always-active child stays active -
			object_has_always_active_child, objects_update) */
			if ((header->cluster_index==NONE || !BIT_VECTOR_TEST_FLAG(players_get_combined_pvs(), header->cluster_index)) &&
				!(header->cluster_index != NONE && object_has_always_active_child(object_index)))
			{
				if (TEST_FLAG(object->object.flags, _object_deleted_when_deactivated_bit))
				{
					object_delete(object_index);
				}
			}
			else
			{
				object_activate(object_index);
			}
		}
	}

	SET_FLAG(object->object.flags, _object_connected_to_map_bit, TRUE);
	SET_FLAG(header->flags, _object_header_connected_to_map_bit, TRUE);
	
	return;
}

real_matrix4x3 *object_get_node_matrix(
	long object_index,
	short node_index)
{
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1060, object_has_node(object_index, node_index));
	/* port: a node the object has no matrix for (an index a map's data
	gave) is its first node, which every object has, not whatever lies
	past its matrices */
	{
		struct object_datum *object = object_get(object_index);

		if (node_index < 0 ||
			node_index >= object->object.node_matrices.size / (short)sizeof(real_matrix4x3))
		{
			static boolean logged = FALSE;

			if (!logged)
			{
				logged = TRUE;
				error(_error_silent, "object %08lx has no node #%d: its first node is used",
					(unsigned long)object_index, node_index);
			}
			node_index = 0;
		}
	}

#ifdef HALO_LINUX
	{
		real_matrix4x3 *interpolated = render_interpolation_object_node_matrices(object_index);

		if (interpolated)
			return &interpolated[node_index];
	}
#endif
	return &((real_matrix4x3 *)object_header_block_get(object_index, &object_get(object_index)->object.node_matrices))[node_index];
}

#ifdef HALO_LINUX
extern boolean h2_player_physics_level(void);
#endif

short object_get_marker_by_name(
	long object_index,
	char const *name,
	struct object_marker *markers,
	short maximum_marker_count)
{
	short marker;

	struct object_datum const *object = object_get(object_index);
	struct object_definition const *object_definition = object_definition_get(object->definition_index);
	struct object_datum *matrix_object = object_get(object_index);
	real_matrix4x3 const *matrices = (real_matrix4x3 *)object_header_block_get(object_index,
		&matrix_object->object.node_matrices);
	/* port: all its regions' permutations, a side table's past the datum's
	(objects.h: the Enforcer's right shield generator's marker, region 8) */
	byte region_permutations[OBJECT_REGIONS_WITH_STATE];

	object_region_permutations_all(object_index, region_permutations);

	marker = model_get_marker_by_name(
		object_definition->object.model.index,
		name,
		region_permutations,
		FALSE,
		NONE,
		matrices,
		TEST_FLAG(object->object.flags, _object_mirrored_bit),
		markers,
		maximum_marker_count);
#ifdef HALO_LINUX
	/* port: a Halo 2 level's models name their markers with spaces
	(h2_weapons.c), its scripts with underscores - 00a's and 05b's Prophets
	attached to their thrones' "driver_cinematic" */
	if (marker==0 && name && strchr(name, '_') && strlen(name) < 64 && h2_player_physics_level_fast())
	{
		char spaced[64];
		char *c;

		csstrcpy(spaced, name);
		for (c = spaced; *c; c++)
		{
			if (*c=='_')
				*c = ' ';
		}
		marker = model_get_marker_by_name(
			object_definition->object.model.index,
			spaced,
			region_permutations,
			FALSE,
			NONE,
			matrices,
			TEST_FLAG(object->object.flags, _object_mirrored_bit),
			markers,
			maximum_marker_count);
	}
#endif

	if (marker==0)
	{
		match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1113, maximum_marker_count>0);
		
		markers[marker].node_index = 0;
		matrix4x3_identity(&markers->node_matrix);
		markers[marker].matrix = *object_get_node_matrix(object_index, 0);

		if (TEST_FLAG(object->object.flags, _object_mirrored_bit))
		{
			negate_vector3d(&markers[0].matrix.left, &markers[0].matrix.left);
		}

		if (name && name[0]=='\0')
		{
			marker = 1;
		}
	}

	return marker;
}

void object_align_marker_to_matrix(
	struct object_datum *object,
	struct object_marker const *child_marker,
	real_matrix4x3 const *destination_matrix)
{
	real_matrix4x3 marker_transform_matrix;
	real_matrix4x3 final_matrix;

	real_vector3d vector;

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1173, object);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1174, child_marker);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1175, destination_matrix);

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1177, valid_real_matrix4x3(destination_matrix));

	matrix4x3_from_point_and_vectors(&final_matrix, &object->object.position, &object->object.forward, &object->object.up);
	
	matrix4x3_inverse(&final_matrix, &marker_transform_matrix);
	matrix4x3_multiply(&marker_transform_matrix, &child_marker->matrix, &marker_transform_matrix);
	matrix4x3_inverse(&marker_transform_matrix, &marker_transform_matrix);
	matrix4x3_multiply(destination_matrix, &marker_transform_matrix, &final_matrix);

	object->object.position = final_matrix.position;
	object->object.forward = final_matrix.forward;

	cross_product3d(&final_matrix.forward, &final_matrix.up, &vector);
	cross_product3d(&vector, &final_matrix.forward, &object->object.up);

	normalize3d(&object->object.forward);
	normalize3d(&object->object.up);

	return;
}

void object_detach(
	long child_object_index)
{
	real_matrix4x3 object_translation_matrix;
	real_matrix4x3 matrix;
	real_matrix4x3 object_rotation_matrix;

	real_matrix4x3 *node_matrix;

	struct object_datum *child_object = object_get(child_object_index);
	struct object_datum *parent_object = object_get(child_object->object.parent_object_index);

#ifdef HALO_LINUX
	/* (port) the parent it leaves: awake (Halo 2's object sleep) */
	h2_object_sleep_wake_fast(child_object->object.parent_object_index);
#endif
	object_disconnect_from_map(child_object_index);
	node_matrix = object_get_node_matrix(child_object->object.parent_object_index, child_object->object.parent_node_index);

	matrix4x3_translation(&object_translation_matrix, &child_object->object.position);
	matrix4x3_rotation_from_vectors(&object_rotation_matrix, &child_object->object.forward, &child_object->object.up);
	matrix4x3_multiply(node_matrix, &object_translation_matrix, &matrix);
	matrix4x3_multiply(&matrix, &object_rotation_matrix, &matrix);
	matrix4x3_to_point_and_vectors(
		&matrix,
		&child_object->object.position,
		&child_object->object.forward,
		&child_object->object.up);

	child_object->object.translational_velocity = parent_object->object.translational_velocity;
	child_object->object.angular_velocity = parent_object->object.angular_velocity;
	child_object->object.parent_node_index = NONE;
	child_object->object.parent_object_index = NONE;

	object_reconnect_to_map(child_object_index, NULL);
	object_activate(child_object_index);

	return;
}

real_point3d *object_get_origin(
	long object_index,
	real_point3d *origin)
{
	struct object_datum *object = object_get(object_index);

	if (object->object.parent_object_index==NONE)
	{
		*origin = object->object.position;
	}
	else
	{
		real_matrix4x3 *matrix = object_get_node_matrix(object->object.parent_object_index, object->object.parent_node_index);
		matrix4x3_transform_point(matrix, &object->object.position, origin);
	}

	return origin;
}

void object_get_orientation(
	long object_index,
	real_vector3d *forward,
	real_vector3d *up)
{
	struct object_datum *object = object_get(object_index);

	if (object->object.parent_object_index==NONE)
	{
		if (forward)
		{
			*forward = object->object.forward;
		}
		if (up)
		{
			*up = object->object.up;
		}
	}
	else
	{
		real_matrix4x3 *node_matrix = object_get_node_matrix(
			object->object.parent_object_index,
			object->object.parent_node_index);

		if (forward)
		{
			matrix4x3_transform_normal(node_matrix, &object->object.forward, forward);
		}
		if (up)
		{
			matrix4x3_transform_normal(node_matrix, &object->object.up, up);
		}
	}

	if (forward && up)
	{
		match_assert_valid_real_vector3d_axes2("c:\\halo\\SOURCE\\objects\\objects.c", 1462, forward, up);
	}

	return;
}

real_matrix4x3 *object_get_world_matrix(
	long object_index,
	real_matrix4x3 *matrix)
{
	struct object_datum *object = object_get(object_index);
	matrix4x3_from_point_and_vectors(matrix, &object->object.position, &object->object.forward, &object->object.up);

	if (object->object.parent_object_index!=NONE)
	{
		real_matrix4x3* node_matrix = object_get_node_matrix(object->object.parent_object_index, object->object.parent_node_index);
		matrix4x3_multiply(node_matrix, matrix, matrix);
	}

	return matrix;
}

void object_inverse_kinematics(
	long hand_object_index,
	char *hand_marker_name,
	long grip_object_index,
	char *grip_marker_name,
	real_matrix4x3 *node_matrices)
{
	struct object_marker hand_marker;
	struct object_marker grip_marker;
	real_matrix4x3 desired_hand_matrix;

	struct object_datum *hand_object = object_get(hand_object_index);
	struct object_definition *hand_object_definition = object_definition_get(hand_object->definition_index);
	struct model *hand_model = model_definition_get(hand_object_definition->object.model.index);
	
	if (object_get_marker_by_name(hand_object_index, hand_marker_name, &hand_marker, 1) && 
		object_get_marker_by_name(grip_object_index, grip_marker_name, &grip_marker, 1))
	{
		short hand_node_index = hand_marker.node_index;
		short hand_parent_node_index = TAG_BLOCK_GET_ELEMENT(&hand_model->nodes, hand_node_index, struct model_node)->parent_node_index;
		short desired_hand_index = NONE;

		if (hand_parent_node_index!=NONE)
		{
			desired_hand_index = TAG_BLOCK_GET_ELEMENT(&hand_model->nodes, hand_parent_node_index, struct model_node)->parent_node_index;
		}

		if (desired_hand_index!=NONE)
		{
			matrix4x3_inverse(&hand_marker.node_matrix, &desired_hand_matrix);
			matrix4x3_multiply(&grip_marker.matrix, &desired_hand_matrix, &desired_hand_matrix);
			inverse_kinematics_adjust_matrices(
				&desired_hand_matrix,
				&node_matrices[desired_hand_index],
				&node_matrices[hand_parent_node_index],
				&node_matrices[hand_node_index]);
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (perf/grunt-tick-2) objects_in_sphere's walk with the far objects passed
over by their packed bounding spheres (object_bounds_cache.c): the walk
below gathered every object of the clusters (each one's header read and
marked), then kept those of the types whose sphere reaches the centre, in
the order gathered. An object the packed copy of its sphere puts out of
reach is out of reach by the same test on the same values, wherever it is
met: it would never be kept, and left unmarked it is passed over again in
the next cluster. The others are marked and tested as before, so the same
objects are kept in the same order. Only while the gathering could not
have been cut short (fewer live objects than its array holds). Doors'
automatic opening (every fourth tick each), obstacles, the players' update:
~27k instructions a call on Cairo's Grunt fight. HALO_OBJECTS_IN_SPHERE_BOUNDS=0
as before, 2 both and compared. */
static short objects_in_sphere_bounds(
	unsigned long class_flags,
	unsigned long type_flags,
	short cluster_count,
	short const *cluster_indices,
	real_point3d const *center,
	real radius,
	long *object_indices,
	short maximum_count)
{
	short cluster, result = 0;
	real_point3d center_value = *center;

	object_marker_begin();
	for (cluster = 0; cluster < cluster_count && result < maximum_count; cluster++)
	{
		short cluster_num = cluster_indices[cluster];
		int list;

		for (list = 0; list < 2 && result < maximum_count; list++)
		{
			long reference;
			long object_index;

			if (!TEST_FLAG(class_flags, list))
				continue;
			for (object_index = list ? cluster_get_first_noncollideable_object(&reference, cluster_num) :
					cluster_get_first_collideable_object(&reference, cluster_num);
				object_index != NONE && result < maximum_count;
				object_index = list ? cluster_get_next_noncollideable_object(&reference) :
					cluster_get_next_collideable_object(&reference))
			{
				struct object_header_datum const *header = object_header_get(object_index);
				struct object_datum *object;

				if (!TEST_FLAG(header->flags, _object_header_child_bit))
				{
					struct object_bounds const *bounds = object_bounds_cache_get(object_index);

					if (bounds && !point_in_sphere(&center_value, &bounds->center, bounds->radius + radius))
						continue;
				}
				if (!object_mark_function(object_index))
					continue;
				object = object_get(object_index);
				if (TEST_FLAG(type_flags, object->object.type) &&
					point_in_sphere(center, &object->object.bounding_sphere_center, (object->object.bounding_sphere_radius)+radius))
				{
					object_indices[result++] = object_index;
				}
			}
		}
	}
	object_marker_end();
	return result;
}
#endif

short objects_in_sphere(
	unsigned long class_flags,
	unsigned long type_flags,
	struct location const *location,
	real_point3d const *center,
	real radius,
	long *object_indices,
	short maximum_count)
{
	long temporary_object_indices[MAXIMUM_OBJECTS_PER_MAP];
	short cluster_indices[MAXIMUM_CLUSTERS_PER_STRUCTURE];

#ifdef HALO_LINUX
	halo_ptick_query_sphere(center, radius); /* (ptick.h) a speculative run's query volume */
#endif

	short cluster_count;
	short object_count_in_clusters;
	short object_index;
	
	short result = 0;

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1779, location);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1780, center);
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 1781, object_indices);

	if (!type_flags)
	{
		type_flags = NONE;
	}

	cluster_count = structure_clusters_in_sphere(
		location->cluster_index,
		center,
		radius,
		NUMBEROF(cluster_indices),
		cluster_indices);
#ifdef HALO_LINUX
	{
		static int bounds_mode = -1;
		static unsigned long bounds_seen;

		halo_native_switch("HALO_OBJECTS_IN_SPHERE_BOUNDS", &bounds_mode, &bounds_seen);
		if (bounds_mode && !halo_ptick_speculating && !halo_thread_object_marks_active && object_bounds_cache_usable() &&
			object_header_data->actual_count < (long)NUMBEROF(temporary_object_indices))
		{
			short kept = objects_in_sphere_bounds(class_flags ? class_flags : NONE, type_flags, cluster_count, cluster_indices,
				center, radius, object_indices, maximum_count);

			if (bounds_mode != 2)
				return kept;
			{
				/* (2: the walk below too, its answer compared) */
				static unsigned long checks, differ;
				long kept_indices[64];
				short kept_count = kept < (short)NUMBEROF(kept_indices) ? kept : (short)NUMBEROF(kept_indices);

				memcpy(kept_indices, object_indices, kept_count * sizeof(long));
				object_count_in_clusters = objects_in_clusters_by_indices(class_flags, cluster_count, cluster_indices,
					NUMBEROF(temporary_object_indices), temporary_object_indices);
				for (object_index = 0; object_index<object_count_in_clusters && result<maximum_count; ++object_index)
				{
					struct object_datum *object = object_get(temporary_object_indices[object_index]);
					if (TEST_FLAG(type_flags, object->object.type) &&
						point_in_sphere(center, &object->object.bounding_sphere_center, (object->object.bounding_sphere_radius)+radius))
					{
						object_indices[result++] = temporary_object_indices[object_index];
					}
				}
				checks++;
				if ((result != kept || memcmp(kept_indices, object_indices, kept_count * sizeof(long))) && differ++ < 8)
					platform_log("objects in sphere bounds check: %d kept, the walk %d (%lu of %lu differ)", kept, result, differ, checks);
				if (checks % 20000 == 0)
					platform_log("objects in sphere bounds check: %lu calls, %lu differ", checks, differ);
				return result;
			}
		}
	}
#endif
	object_count_in_clusters = objects_in_clusters_by_indices(
		class_flags,
		cluster_count,
		cluster_indices,
		NUMBEROF(temporary_object_indices),
		temporary_object_indices);
	for (object_index = 0; object_index<object_count_in_clusters && result<maximum_count; ++object_index)
	{
		struct object_datum *object = object_get(temporary_object_indices[object_index]);
		if (TEST_FLAG(type_flags, object->object.type) &&
			point_in_sphere(center, &object->object.bounding_sphere_center, (object->object.bounding_sphere_radius)+radius))
		{
			object_indices[result++] = temporary_object_indices[object_index];
		}
		
	}

	return result;
}

void objects_reconnect_to_structure_bsp(
	void)
{
	struct object_datum *object;

	struct object_iterator iterator;

	object_iterator_new(&iterator, _object_mask_all, 0);
	
	while(object = (struct object_datum *)object_iterator_next(&iterator))
	{
		if (TEST_FLAG(object->object.flags, _object_connected_to_map_bit) &&
			object->object.parent_object_index==NONE)
		{
			struct location scenario_location;

			SET_FLAG(object->object.flags, _object_connected_to_map_bit, FALSE);
			
			object->object.location.cluster_index = NONE;
			object_header_get(iterator.index)->cluster_index = NONE;
		
			scenario_location_from_point(&scenario_location, &object->object.bounding_sphere_center);
			if (scenario_location.cluster_index==NONE)
			{
				struct collision_bsp_test_sphere_result result;
				collision_bsp_test_sphere(
					global_collision_bsp_get(),
					0,
					NULL,
					&object->object.bounding_sphere_center,
					object->object.bounding_sphere_radius,
					&result);

				if (result.leaf_count)
				{
					scenario_location.leaf_index = result.leaf_indices[0];
					if (result.leaf_indices[0] == -1)
					{
						scenario_location.cluster_index = -1;
					}
					else
					{
						scenario_location.cluster_index = TAG_BLOCK_GET_ELEMENT(
							&global_structure_bsp_get()->leaves,
							result.leaf_indices[0] & LONG_MAX,
							struct structure_leaf)->cluster_index;
					}
				}
				else
				{
					scenario_location_from_point(&scenario_location, &object->object.position);
				}
			}
			object_reconnect_to_map(iterator.index, &scenario_location);
		}
	}
	
	return;
}

void objects_paparazzi(
	void)
{
	struct object_datum *object;
	struct object_iterator iterator;

	object_iterator_new(&iterator, _object_mask_all, 0);

	while (object = (struct object_datum *)object_iterator_next(&iterator))
	{
		if (TEST_FLAG(object->object.flags, _object_movie_star_bit))
		{
			object_delete_initial_recursive(iterator.index, 0);
		}
	}

	return;
}

void object_export_function_values(
	long object_index)
{
	short i;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	for (i = 0; i<NUMBEROF(object->object.incoming_function_values); ++i)
	{
		if (object_definition->object.function_modes[i])
		{
			short region_index;
			real_matrix4x3 *node_matrix;

			real value = 0.f;

			switch (object_definition->object.function_modes[i])
			{
			case _object_function_recent_body_damage:
				value = object->object.current_body_damage;
				break;
			case _object_function_recent_shield_damage:
				value = object->object.current_shield_damage;
				break;
			case _object_function_body_vitality:
				value = object->object.body_vitality;
				break;
			case _object_function_shield_vitality:
				value = object->object.shield_vitality;
				value = MIN(value, 1.f);
				break;
		
			case _object_function_random_constant:
				if (object->object.incoming_function_values[i]==1.f)
				{
					value = real_random();
				}
				break;
			case _object_function_alive:
				value = TEST_FLAG(object->object.damage_flags, _object_dead_bit) ? 0.f : 1.f;
				break;
			case _object_function_compass:
				node_matrix = object_get_node_matrix(object_index, 0);
				if (fabs(node_matrix->forward.k) < 0.995f)
				{
					value = signed_angular_difference(global_scenario_get()->local_north, arctangent(node_matrix->forward.i, node_matrix->forward.j));
					value = (0.15915494f * value) + 0.5f;
					value = PIN(value, 0.f, 1.f);
				}
				else
				{
					value = object->object.incoming_function_values[i];
				}
				break;
			default:
				region_index = object_definition->object.function_modes[i]-_object_function_first_region_damage;
				match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2630, region_index>=0 && region_index<MAXIMUM_REGIONS_PER_OBJECT);
				/* port: a region the object has, or 0 (a map's function mode;
				retail's are 0-5, 10, 18 and 19) */
				if (VALID_INDEX(region_index, MAXIMUM_REGIONS_PER_OBJECT))
				{
					value = object->object.region_damage[region_index] / 255.f;
				}
				else
				{
					object_definition_data_error(object->definition_index, "function mode; it reads 0");
				}
				break;
			}
			object->object.incoming_function_values[i] = value;
		}
		
	}

#ifdef HALO_LINUX
	/* port: a Halo 2 level's scripts' values for the slots given their
	names (port/linux/game/h2_scripts.c, object_set_function_variable) -
	after the modes, so a script's value wins over a default (alive: 1);
	and the converted objects' functions named "h2:NAME" (h2_level.c: out k
	scales in k) take NAME's value in their in slot */
	{
		extern void h2_scripts_object_function_values(long object_index, long definition_index, real *incoming);
		extern boolean h2_scripts_object_function_value(long object_index, char const *name, real *value);
		short function_count = (short)MIN(object_definition->object.functions.count, NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS);

		extern long const *const h2_scripts_variable_count;

		/* (perf/ce-floor-2) no variable set: neither finds a value */
		if (*h2_scripts_variable_count)
		{
			h2_scripts_object_function_values(object_index, object->definition_index, object->object.incoming_function_values);
			for (i = 0; i < function_count; i++)
			{
				struct object_function_definition *function = TAG_BLOCK_GET_ELEMENT(
					&object_definition->object.functions,
					i,
					struct object_function_definition);
				real value;
				short slot = function->scale_function_by_function_index - 1;

				if (function->usage[0] == 'h' && function->usage[1] == '2' && function->usage[2] == ':' &&
					slot >= 0 && slot < (short)NUMBEROF(object->object.incoming_function_values) &&
					h2_scripts_object_function_value(object_index, function->usage + 3, &value))
				{
					object->object.incoming_function_values[slot] = value;
				}
			}
		}
	}
#endif

	return;
}

// These local variants preserve the original XDK 3911 operand provenance for
// this large function.  They are semantically identical to the shared matrix
// validation macros, but the typed aliases reproduce the January codegen.
#define ocnm_root_matrix_internal(file, line, matrix, string) \
match_vassert(file, line, valid_real((*matrix).scale), csprintf(temporary, "%s had a bad scale %f", string, (*matrix).scale)); \
match_vassert(file, line, valid_real_normal3d(&(*matrix).forward), csprintf(temporary, "%s had a bad forward (%f,%f,%f)", string, (*matrix).forward.i, (*matrix).forward.j, (*matrix).forward.k)); \
match_vassert(file, line, valid_real_normal3d(&(*matrix).left), csprintf(temporary, "%s had a bad left (%f,%f,%f)", string, (*matrix).left.i, (*matrix).left.j, (*matrix).left.k)); \
match_vassert(file, line, valid_real_normal3d(&(*matrix).up), csprintf(temporary, "%s had a bad up (%f,%f,%f)", string, (*matrix).up.i, (*matrix).up.j, (*matrix).up.k)); \
match_vassert(file, line, valid_real_point3d(&(*matrix).position), csprintf(temporary, "%s had a bad position (%f,%f,%f)", string, (*matrix).position.x, (*matrix).position.y, (*matrix).position.z)); \
match_vassert(file, line, \
	valid_realcmp(dot_product3d(&(*matrix).forward, &(*matrix).left), 0.f), \
	csprintf(temporary, "%s had a forward (%f,%f,%f) not perpendicular to left (%f,%f,%f)", string, (*matrix).forward.i, (*matrix).forward.j, (*matrix).forward.k, (*matrix).left.i, (*matrix).left.j, (*matrix).left.k)); \
match_vassert(file, line, \
	valid_realcmp(dot_product3d(ocnm_left, &(*matrix).up), 0.f), \
	csprintf(temporary, "%s had a up (%f,%f,%f) not perpendicular to left (%f,%f,%f)", string, (*matrix).up.i, (*matrix).up.j, (*matrix).up.k, (*matrix).left.i, (*matrix).left.j, (*matrix).left.k)); \
match_vassert(file, line, \
	valid_realcmp(dot_product3d(ocnm_forward, ocnm_up), 0.f), \
	csprintf(temporary, "%s had a forward (%f,%f,%f) not perpendicular to up (%f,%f,%f)", string, (*matrix).forward.i, (*matrix).forward.j, (*matrix).forward.k, (*matrix).up.i, (*matrix).up.j, (*matrix).up.k)); \
match_vassert(file, line, valid_real_matrix4x3(matrix), csprintf(temporary, "%s: assert_valid_real_matrix4x3", string));

#define ocnm_root_matrix_custom(file, line, matrix, custom_string) \
if (!valid_real_matrix4x3(matrix)) \
{ \
	char const *string = (custom_string); \
	real_vector3d const *ocnm_forward = &(*matrix).forward; \
	real_vector3d const *ocnm_left = &(*matrix).left; \
	real_vector3d const *ocnm_up = &(*matrix).up; \
	ocnm_root_matrix_internal(file, line, matrix, string); \
}

#define ocnm_parent_matrix_internal(file, line, matrix, string) \
match_vassert(file, line, valid_real((*matrix).scale), csprintf(temporary, "%s had a bad scale %f", string, (*matrix).scale)); \
match_vassert(file, line, valid_real_normal3d(&(*matrix).forward), csprintf(temporary, "%s had a bad forward (%f,%f,%f)", string, (*matrix).forward.i, (*matrix).forward.j, (*matrix).forward.k)); \
match_vassert(file, line, valid_real_normal3d(&(*matrix).left), csprintf(temporary, "%s had a bad left (%f,%f,%f)", string, (*matrix).left.i, (*matrix).left.j, (*matrix).left.k)); \
match_vassert(file, line, valid_real_normal3d(&(*matrix).up), csprintf(temporary, "%s had a bad up (%f,%f,%f)", string, (*matrix).up.i, (*matrix).up.j, (*matrix).up.k)); \
match_vassert(file, line, valid_real_point3d(&(*matrix).position), csprintf(temporary, "%s had a bad position (%f,%f,%f)", string, (*matrix).position.x, (*matrix).position.y, (*matrix).position.z)); \
match_vassert(file, line, \
	valid_realcmp(dot_product3d(&(*matrix).forward, &(*matrix).left), 0.f), \
	csprintf(temporary, "%s had a forward (%f,%f,%f) not perpendicular to left (%f,%f,%f)", string, (*matrix).forward.i, (*matrix).forward.j, (*matrix).forward.k, (*matrix).left.i, (*matrix).left.j, (*matrix).left.k)); \
match_vassert(file, line, \
	valid_realcmp(dot_product3d(ocnm_up, ocnm_left), 0.f), \
	csprintf(temporary, "%s had a up (%f,%f,%f) not perpendicular to left (%f,%f,%f)", string, (*matrix).up.i, (*matrix).up.j, (*matrix).up.k, (*matrix).left.i, (*matrix).left.j, (*matrix).left.k)); \
match_vassert(file, line, \
	valid_realcmp(dot_product3d(&(*matrix).forward, &(*matrix).up), 0.f), \
	csprintf(temporary, "%s had a forward (%f,%f,%f) not perpendicular to up (%f,%f,%f)", string, (*matrix).forward.i, (*matrix).forward.j, (*matrix).forward.k, (*matrix).up.i, (*matrix).up.j, (*matrix).up.k)); \
match_vassert(file, line, valid_real_matrix4x3(matrix), csprintf(temporary, "%s: assert_valid_real_matrix4x3", string));

#define ocnm_parent_matrix_custom(file, line, matrix, custom_string) \
if (!valid_real_matrix4x3(matrix)) \
{ \
	char const *string = (custom_string); \
	real_vector3d const *ocnm_left = &(*matrix).left; \
	real_vector3d const *ocnm_up = &(*matrix).up; \
	ocnm_parent_matrix_internal(file, line, matrix, string); \
}

#ifdef HALO_LINUX
/* (perf/h2-tick-gap) [0] node matrix computes, [1] of them repeats within
a tick, since the last census (h2_cinematics.c) */
unsigned long object_node_compute_census[2];
#endif

#ifdef HALO_LINUX
/* (perf/vita-data-layout) the models' node links (parent, next sibling,
first child) packed: object_compute_node_matrices walks each object's node
tree every update, reading three shorts from each node of the model's tag
data - a node is 156 bytes, so a line (and on the Vita a cache miss) per
node per object. The same links, copied once per model and map into 3
bytes a node, are walked instead: the same values, the same walk. Kept by
the model tag's index (512 slots), checked against the model's address, node
count and the map's generation; a model with a link a byte cannot hold walks
its tag. HALO_NODE_LINKS=0 the tag's as before, 2 both
compared ("node links check"). */
#define NODE_LINKS_MODELS 512
static struct node_links_entry
{
	struct model const *model;
	unsigned long generation;
	short count;
	signed char links[MAXIMUM_NODES_PER_MODEL][3];
} node_links_cache[NODE_LINKS_MODELS];
static unsigned long node_links_census[3];

static signed char const (*model_node_links_get(struct model const *model, long model_tag_index, short count))[3]
{
	static int mode = -1;
	static unsigned long mode_seen;
	struct node_links_entry *entry;
	unsigned long slot;
	short k;

	if (halo_native_switch("HALO_NODE_LINKS", &mode, &mode_seen))
		memset(node_links_cache, 0, sizeof(node_links_cache));
	if (!mode || count <= 0 || count > MAXIMUM_NODES_PER_MODEL || !halo_epoch_mutator_alone_inline())
		return NULL;
	slot = (unsigned long)DATUM_INDEX_TO_ABSOLUTE_INDEX(model_tag_index);
	entry = &node_links_cache[slot % NODE_LINKS_MODELS];
	if (entry->model != model || entry->generation != halo_map_generation || entry->count != count)
	{
		for (k = 0; k < count; k++)
		{
			struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, k, struct model_node);

			if (node->parent_node_index < -1 || node->parent_node_index > 127 ||
				node->next_sibling_node_index < -1 || node->next_sibling_node_index > 127 ||
				node->first_child_node_index < -1 || node->first_child_node_index > 127)
			{
				entry->model = NULL;
				return NULL;
			}
			entry->links[k][0] = (signed char)node->parent_node_index;
			entry->links[k][1] = (signed char)node->next_sibling_node_index;
			entry->links[k][2] = (signed char)node->first_child_node_index;
		}
		entry->model = model;
		entry->generation = halo_map_generation;
		entry->count = count;
		node_links_census[0]++;
	}
	else if (mode == 2)
	{
		for (k = 0; k < count; k++)
		{
			struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, k, struct model_node);

			node_links_census[1]++;
			if (entry->links[k][0] != node->parent_node_index || entry->links[k][1] != node->next_sibling_node_index ||
				entry->links[k][2] != node->first_child_node_index)
			{
				if (++node_links_census[2] <= 8)
					platform_log("node links check: model %p node %d differs from the tag's", (void const *)model, k);
				entry->model = NULL;
				return NULL;
			}
		}
		if ((node_links_census[1] & 0xfffff) < (unsigned long)count)
			platform_log("node links: copies made %lu, nodes checked %lu, differ %lu", node_links_census[0], node_links_census[1], node_links_census[2]);
	}
	return (signed char const (*)[3])entry->links;
}
#endif

#ifdef HALO_LINUX
/* (perf/vita-data-layout-2 probe, HALO_PB_NODE_PREFETCH=n nodes, default 0
off) the object's node matrices are written whole every update - ~1.5-2.6 KB
a biped, cold since the last tick (callgrind with the Vita's caches: the
writes' misses are the node matrices' largest stall). The first n nodes'
matrices and orientations asked for (for writing) before the animation is
decoded, and in the tree's walk each node's matrix n nodes on: hints only,
nothing read or written (callgrind cannot see them: the train measures) */
static int node_prefetch_nodes;

static __inline void node_prefetch_settings(void)
{
	static unsigned long seen = ~0UL;

	if (seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_PB_NODE_PREFETCH");

		seen = halo_settings_generation;
		node_prefetch_nodes = setting ? atoi(setting) : 0;
		if (node_prefetch_nodes < 0)
			node_prefetch_nodes = 0;
		if (node_prefetch_nodes > 16)
			node_prefetch_nodes = 16;
	}
}

static __inline void node_prefetch_matrix(real_matrix4x3 const *matrix)
{
	__builtin_prefetch(matrix, 1);
	__builtin_prefetch((char const *)(matrix + 1) - 1, 1);
}
#endif

void object_compute_node_matrices(
	long object_index)
{
	real_orientation cannot_interpolate_node_orientations_storage[MAXIMUM_NODES_PER_MODEL];
#ifdef HALO_LINUX
	/* (perf/h2-render-nodes, h2_render_nodes.c: none until the tree asks) */
	struct h2_render_nodes_compute render_nodes_compute = { NONE, 0 };
	ai_rays_world_changed_at(3);
#endif
	short node_stack[MAXIMUM_NODES_PER_MODEL];
	real_matrix4x3 center_matrix;
	real_matrix4x3 offset_matrix;
	real_matrix4x3 node_matrix;
	real_matrix4x3 object_translation_matrix;
	real_matrix4x3 object_rotation_matrix;
	real_point3d center;
	real_matrix4x3 parent_node_matrix_no_scale_no_mirror;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);
	
	real_matrix4x3 *object_nodes = (real_matrix4x3 *)object_header_block_get(object_index, &object->object.node_matrices);
	real_orientation *node_orientations =
		TEST_FLAG(_object_mask_cannot_interpolate, object->object.type) ?
		cannot_interpolate_node_orientations_storage :
		(real_orientation *)object_header_block_get(object_index, &object->object.node_orientations);

	OBJECT_STEP_BEGIN(_objects_phase_nodes);
	/* port: a model without nodes is placed like no model (a map's count) */
	if (object_definition->object.model.index!=NONE &&
		model_definition_get(object_definition->object.model.index)->nodes.count>0)
	{
		real_matrix4x3 *object_node_matrix;
		boolean world_relative;

		short node_count;
		short node_index;
		long unknown_var;
#ifdef HALO_LINUX
		unsigned long long deferred_nodes;
#endif

		struct object_type_definition *object_type_definition = object_type_definition_get(object->object.type);
		
		struct model *model = model_definition_get(object_definition->object.model.index);
		/* port: the nodes node_stack and the orientations hold (a map's count) */
		short model_node_count = (short)MIN(model->nodes.count, MAXIMUM_NODES_PER_MODEL);
#ifdef HALO_LINUX
		/* (the probe above: the first nodes' blocks while the animation decodes) */
		node_prefetch_settings();
		if (node_prefetch_nodes > 0)
		{
			short k;

			for (k = 0; k < node_prefetch_nodes && k < model_node_count; k++)
			{
				node_prefetch_matrix(&object_nodes[k]);
				__builtin_prefetch(&node_orientations[k], 1);
			}
		}
#endif

		if (object->object.parent_object_index==NONE)
		{
			object_node_matrix = NULL;
		}
		else
		{
			object_node_matrix = object_get_node_matrix(object->object.parent_object_index, object->object.parent_node_index);
		}

		world_relative = FALSE;

#ifdef HALO_LINUX
		/* (perf/vita-native-2) an object not drawn: its render-only nodes'
		keyframes not decoded, here to the interpolation (h2_render_only.c) */
		/* (perf/ce-floor-2) none such: what the call would do (h2_render_only.h) */
		if (h2_render_only_definitions)
			h2_render_only_begin(object_index, object->definition_index);
		else
			h2_render_only_skip_mask = 0;
#endif
		OBJECT_SUBSTEP_BEGIN(_objects_phase_nodes_anim);
		if (object->object.animation.animation_graph_index!=NONE)
		{
			if (object->object.animation.state.index!=NONE)
			{
				short frame_index;

				struct animation_graph *animation_graph = animation_graph_definition_get(
					object->object.animation.animation_graph_index);
				struct animation *animation = TAG_BLOCK_GET_ELEMENT(
					&animation_graph->animations,
					object->object.animation.state.index,
					struct animation);

				if (TEST_FLAG(object->object.flags, _object_animates_automatically_bit) && animation->frame_count>0)
				{

					frame_index = OBJECT_FRAME_INDEX_GET(object_index) % (unsigned long)animation->frame_count;

					match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2704, frame_index>=0)
				}
				else
				{
					frame_index = object->object.animation.state.frame_index;
				}

				animation_get_node_orientations(model, animation, frame_index, node_orientations);
				world_relative = TEST_FLAG(animation->flags, _animation_world_relative_bit);
			}
			else
			{
				model_get_node_orientations(model, node_orientations);
			}
		}
		else
		{
			model_get_node_orientations(model, node_orientations);
		}

		if (object_definition->object.animation_graph.index!=NONE)
		{
			short overlay_index;

			struct animation_graph *animation_graph= animation_graph_definition_get(object_definition->object.animation_graph.index);
			
			for (overlay_index = 0; overlay_index<animation_graph->object_overlays.count; ++overlay_index)
			{
				struct animation_graph_object_overlay* overlay = TAG_BLOCK_GET_ELEMENT(
					&animation_graph->object_overlays,
					overlay_index,
					struct animation_graph_object_overlay);

				/* port: an animation the graph has (a map's index), and a function
				the object has room for (a map's index; NONE read before the
				functions; retail's are 0-3) */
				if (VALID_INDEX(overlay->animation_index, animation_graph->animations.count) &&
					VALID_INDEX(overlay->function_index, MIN(object_definition->object.functions.count, NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS)))
				{
					struct object_function_definition* function = TAG_BLOCK_GET_ELEMENT(
						&object_definition->object.functions,
						overlay->function_index,
						struct object_function_definition);
					struct animation *animation = TAG_BLOCK_GET_ELEMENT(
						&animation_graph->animations,
						overlay->animation_index,
						struct animation);
					real value= object->object.outgoing_function_values[overlay->function_index];

					/* port: no more nodes than the model has, which is all the
					orientations hold (a map's animation; retail's overlays have
					the model's count) */
					if (animation->node_count>model_node_count)
					{
						object_definition_data_error(object->definition_index, "overlay animation (more nodes than its model); it is skipped");
					}
					else if (overlay->mode==_object_overlay_mode_frame)
					{
						real frame_index;
						if (TEST_FLAG(function->flags, _object_function_additive_bit))
						{
							frame_index = animation->frame_count*value;
						}
						else
						{
							frame_index = (animation->frame_count-1) * value;
						}

						overlay_animation_apply_continuous(animation, frame_index, node_orientations);
					}
					/* port: and a frame to pick (a map's frame count of 0 divided
					by zero) */
					else if (overlay->mode==_object_overlay_mode_scale && animation->frame_count>0)
					{
						short frame_index = OBJECT_FRAME_INDEX_GET(object_index) % (unsigned long)animation->frame_count;

						overlay_animation_apply_scaled(
							animation,
							frame_index,
							value,
							node_orientations);
					}
				}
			}
		}

		// Scale the object orientations
		if (object->object.scale>0.f)
		{
			node_orientations[0].scale*= object->object.scale;
			node_orientations[0].translation.x*= object->object.scale;
			node_orientations[0].translation.y*= object->object.scale;
			node_orientations[0].translation.z*= object->object.scale;
		}


		OBJECT_SUBSTEP_END();

		if (object_definition->object.animation_graph.index!=NONE)
		{
			OBJECT_SUBSTEP_BEGIN(_objects_phase_nodes_prep);
			object_type_preprocess_node_orientations(object_index, node_orientations);
			OBJECT_SUBSTEP_END();
		}

		OBJECT_SUBSTEP_BEGIN(_objects_phase_nodes_tree);

		if (object->object.animation.interpolation_frame_count>0)
		{
			match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2777, !TEST_FLAG(_object_mask_cannot_interpolate, object->object.type));

			interpolate_node_orientations(
				model->nodes.count,
				(real_orientation *)object_header_block_get(
					object_index,
					&object->object.original_node_orientations
				),
				node_orientations,
				object->object.animation.interpolation_frame_index,
				object->object.animation.interpolation_frame_count);
		}
#ifdef HALO_LINUX
		if (h2_render_only_skip_mask) /* (perf/ce-floor-2: all it does is clear it) */
			h2_render_only_end();
#endif

		if (!world_relative)
		{
			match_vassert(
				"c:\\halo\\SOURCE\\objects\\objects.c",
				2786,
				valid_real_point3d(&object->object.position), 
				csprintf(
					temporary,
					"%s had a bad position before compute_node_matrices (%f,%f,%f)",
					tag_get_name(object->definition_index),
					object->object.position.x,
					object->object.position.y,
					object->object.position.z));
			{
				real_vector3d const *validated_forward = &object->object.forward;

				match_vassert(
					"c:\\halo\\SOURCE\\objects\\objects.c",
					2787,
					valid_real_vector3d_axes2(validated_forward, &object->object.up),
					csprintf(
						temporary,
						"%s had a bad forward and up before compute_node_matrices (%f,%f,%f)x(%f,%f,%f)",
						tag_get_name(object->definition_index),
						object->object.forward.i,
						object->object.forward.j,
						object->object.forward.k,
						object->object.up.i,
						object->object.up.j,
						object->object.up.k));
			}
		}

		node_index = 0;
		node_count = 1;
		unknown_var = 0;
		node_stack[0] = 0;
#ifdef HALO_LINUX
		/* (perf/h2-render-nodes) Halo 2's render-only subtrees' matrices
		left to the render (h2_render_nodes.c) */
		OBJECT_SUBSTEP_BEGIN(_objects_phase_nodes_rnodes);
		/* (perf/ce-floor-2) none such: the compute stays empty, as the call leaves
		it (h2_render_nodes.h) */
		deferred_nodes = h2_render_nodes_definition_count ? h2_render_nodes_begin(object_index, object, &render_nodes_compute) : 0;
		OBJECT_SUBSTEP_END();
#endif
#ifdef HALO_LINUX
		signed char const (*node_links)[3] = model_node_links_get(model, object_definition->object.model.index, model_node_count);
#endif

		while (TRUE)
		{
			short node_stack_index = node_stack[node_index++];
			short next_sibling_node_index;
#ifdef HALO_LINUX
			/* (the probe above: n nodes on - the tree's order is nearly the nodes') */
			if (node_prefetch_nodes > 0 && node_stack_index + node_prefetch_nodes < model_node_count)
				node_prefetch_matrix(&object_nodes[node_stack_index + node_prefetch_nodes]);
			/* (the node's three links: the packed copy's, or the tag's) */
			/* (the tag node's address only - not read under packed links; kept non-NULL so a
			merged reader of node-> still gets the right values) */
			struct model_node *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, node_stack_index, struct model_node);
			short node_parent = node_links ? node_links[node_stack_index][0] : node->parent_node_index;
			short node_next_sibling = node_links ? node_links[node_stack_index][1] : node->next_sibling_node_index;
			short node_first_child = node_links ? node_links[node_stack_index][2] : node->first_child_node_index;
#else
			struct model_node *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, node_stack_index, struct model_node);
#endif
			
#ifdef HALO_LINUX
			/* (a deferred node: neither it nor anything below it made here -
			all below it deferred too; its siblings as ever) */
			if (deferred_nodes && node_stack_index < 64 && (deferred_nodes >> node_stack_index & 1))
			{
				if (node_next_sibling != NONE && VALID_INDEX(node_next_sibling, model_node_count) &&
					node_count < MAXIMUM_NODES_PER_MODEL)
				{
					node_stack[node_count++] = node_next_sibling;
				}
				if (node_index == node_count)
					break;
				continue;
			}
#endif
			if (node_stack_index==0)
			{
				matrix4x3_from_orientation(&node_matrix, node_orientations);
				
				if (!world_relative)
				{
					matrix4x3_translation(&object_translation_matrix, &object->object.position);
					matrix4x3_rotation_from_vectors(&object_rotation_matrix, &object->object.forward, &object->object.up);

					if (TEST_FLAG(object->object.flags, _object_mirrored_bit))
					{
						object_rotation_matrix.left.i = -object_rotation_matrix.left.i;
						object_rotation_matrix.left.j = -object_rotation_matrix.left.j;
						object_rotation_matrix.left.k = -object_rotation_matrix.left.k;
					}

					if (object_definition->object.physics.index!=NONE)
					{
						struct physics_definition *physics_definition= physics_definition_get(object_definition->object.physics.index);
						set_real_point3d(&center, -physics_definition->center_of_mass.x, -physics_definition->center_of_mass.y, -physics_definition->center_of_mass.z);
						matrix4x3_translation(&center_matrix, &center);
						matrix4x3_multiply(&object_rotation_matrix, &center_matrix, &object_rotation_matrix);
					}

					matrix4x3_translation(&offset_matrix, &object_definition->object.origin_offset);
					matrix4x3_multiply(&object_rotation_matrix, &offset_matrix, &object_rotation_matrix);

					if (object_node_matrix)
					{
						real_matrix4x3 const *validated_parent_node_matrix;

						if (object_node_matrix->scale!=1.f)
						{
							real scaled_z;

							object_translation_matrix.position.x *= object_node_matrix->scale;
							object_translation_matrix.position.y *= object_node_matrix->scale;
							scaled_z = object_translation_matrix.position.z * object_node_matrix->scale;

							parent_node_matrix_no_scale_no_mirror= *object_node_matrix;
							object_translation_matrix.position.z = scaled_z;
							object_node_matrix= &parent_node_matrix_no_scale_no_mirror;
							parent_node_matrix_no_scale_no_mirror.scale= 1.f;
						}

						if (TEST_FLAG(object_get(object->object.parent_object_index)->object.flags, _object_mirrored_bit))
						{
							if (object_node_matrix!=&parent_node_matrix_no_scale_no_mirror)
							{
								parent_node_matrix_no_scale_no_mirror = *object_node_matrix;
								object_node_matrix = &parent_node_matrix_no_scale_no_mirror;
							}

							negate_vector3d(&object_node_matrix->left, &object_node_matrix->left);
						}

						validated_parent_node_matrix = object_node_matrix;
						ocnm_parent_matrix_custom(
							"c:\\halo\\SOURCE\\objects\\objects.c",
							2871,
							validated_parent_node_matrix,
							csprintf(
								temporary,
								"%s as parent node of %s",
								tag_get_name(object_get(object->object.parent_object_index)->definition_index),
								tag_get_name(object->definition_index)));


						matrix4x3_multiply(object_node_matrix, &object_translation_matrix, &object_nodes[node_stack_index]);
						matrix4x3_multiply(&object_nodes[node_stack_index], &object_rotation_matrix, &object_nodes[node_stack_index]);
						matrix4x3_multiply(&object_nodes[node_stack_index], &node_matrix, &object_nodes[node_stack_index]);
					}
					else
					{
						matrix4x3_multiply(&object_translation_matrix, &object_rotation_matrix, &object_nodes[node_stack_index]);
						matrix4x3_multiply(&object_nodes[node_stack_index], &node_matrix, &object_nodes[node_stack_index]);
					}
				}
				else
				{
					object_nodes[node_stack_index] = node_matrix;
				}

				if (!valid_real_matrix4x3(&object_nodes[node_stack_index]))
				{
					real_matrix4x3 const *validated_root_node_matrix;

					error(_error_silent, "object_compute_node_matrices FAILURE on root node of %s", tag_get_name(object->definition_index));
					error(
						_error_silent,
						"  object: pos %f %f %f, fwd %f %f %f, up %f %f %f",
						object->object.position.x,
						object->object.position.y,
						object->object.position.z,
						object->object.forward.i,
						object->object.forward.j,
						object->object.forward.k,
						object->object.up.i,
						object->object.up.j,
						object->object.up.k);

					if (object_definition->object.physics.index!=NONE)
					{
						struct physics_definition *physics_definition= physics_definition_get(object_definition->object.physics.index);
						error(
							_error_silent,
							"  center-of-mass translation %f %f %f",
							-physics_definition->center_of_mass.x,
							-physics_definition->center_of_mass.y,
							-physics_definition->center_of_mass.z);
					}
					error(
						_error_silent,
						"  origin-offset %f %f %f",
						object_definition->object.origin_offset.x,
						object_definition->object.origin_offset.y,
						object_definition->object.origin_offset.z);

					if (object_node_matrix)
					{
						error(
							_error_silent,
							"  parent-node matrix fwd  %f %f %f",
							object_node_matrix->forward.i,
							object_node_matrix->forward.j,
							object_node_matrix->forward.k);
						error(
							_error_silent,
							"                     left %f %f %f",
							object_node_matrix->left.i,
							object_node_matrix->left.j,
							object_node_matrix->left.k);
						error(
							_error_silent,
							"                     up   %f %f %f",
							object_node_matrix->up.i,
							object_node_matrix->up.j,
							object_node_matrix->up.k);
						error(
							_error_silent,
							"                     posn %f %f %f",
							object_node_matrix->position.x,
							object_node_matrix->position.y,
							object_node_matrix->position.z);
						error(_error_silent, "                     scale (jason's ugly secret) %f", object_node_matrix->scale);
					}
					else
					{
						error(_error_silent, "  no parent node");
					}

					error(_error_silent, "");
					error(
						_error_silent,
						"computed matrix fwd  %f %f %f",
						object_nodes[node_stack_index].forward.i,
						object_nodes[node_stack_index].forward.j,
						object_nodes[node_stack_index].forward.k);
					error(
						_error_silent,
						"                left %f %f %f",
						object_nodes[node_stack_index].left.i,
						object_nodes[node_stack_index].left.j,
						object_nodes[node_stack_index].left.k);
					error(
						_error_silent,
						"                up   %f %f %f",
						object_nodes[node_stack_index].up.i,
						object_nodes[node_stack_index].up.j,
						object_nodes[node_stack_index].up.k);
					error(_error_silent, "                posn %f %f %f",
						object_nodes[node_stack_index].position.x,
						object_nodes[node_stack_index].position.y,
						object_nodes[node_stack_index].position.z);
					error(_error_silent, "                scale %f", object_nodes[node_stack_index].scale);

					validated_root_node_matrix = &object_nodes[node_stack_index];
					ocnm_root_matrix_custom(
						"c:\\halo\\SOURCE\\objects\\objects.c",
						2921,
						validated_root_node_matrix,
						"object_compute_node_matrices root node matrix");
				}
			}
			else
			{
				real_orientation *orientation = &node_orientations[node_stack_index];
				#ifdef HALO_LINUX
				short parent_node_index = node_parent;
#else
				short parent_node_index = node->parent_node_index;
#endif

				#ifdef HALO_LINUX
				match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2929, node_parent!=NONE);
#else
				match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2929, node->parent_node_index!=NONE);
#endif
				/* port: a parent the model doesn't have is the root (a map's index) */
				if (!VALID_INDEX(parent_node_index, model_node_count))
				{
					object_model_nodes_error(object_definition->object.model.index, model);
					parent_node_index = 0;
				}
				/* (perf/vita-native-2) matrix4x3_from_orientation then
				matrix4x3_multiply, as one (the same bits) */
				matrix4x3_multiply_orientation(
					&object_nodes[parent_node_index],
					orientation,
					&object_nodes[node_stack_index]);
			}

			if (node_stack_index==0)
			{
				real_matrix4x3 *final_matrix = &object_nodes[node_stack_index];
				if (!valid_real_matrix4x3(final_matrix))
				{
					char *name2 = tag_get_name(object->definition_index);
					char *string = name2;
					match_assert_valid_real_matrix4x3_internal("c:\\halo\\SOURCE\\objects\\objects.c", 2935, final_matrix, string);
				}
			}

			#ifdef HALO_LINUX
			next_sibling_node_index = node_next_sibling;
#else
			next_sibling_node_index = node->next_sibling_node_index;
#endif

			/* port: only nodes the model has, and no more than node_stack holds
			(a map's links, which could go in a loop) */
			if (next_sibling_node_index!=NONE)
			{
				if (VALID_INDEX(next_sibling_node_index, model_node_count) && node_count<MAXIMUM_NODES_PER_MODEL)
				{
					node_stack[node_count++] = next_sibling_node_index;
				}
				else
				{
					object_model_nodes_error(object_definition->object.model.index, model);
				}
			}
#ifdef HALO_LINUX
			if (node_first_child!=NONE)
			{
				if (VALID_INDEX(node_first_child, model_node_count) && node_count<MAXIMUM_NODES_PER_MODEL)
				{
					node_stack[node_count++] = node_first_child;
#else
			if (node->first_child_node_index!=NONE)
			{
				if (VALID_INDEX(node->first_child_node_index, model_node_count) && node_count<MAXIMUM_NODES_PER_MODEL)
				{
					node_stack[node_count++] = node->first_child_node_index;
#endif
				}
				else
				{
					object_model_nodes_error(object_definition->object.model.index, model);
				}
			}

			if (node_index==node_count)
			{
				break;
			}
		}
#ifdef HALO_LINUX
		(void)deferred_nodes;
#endif
		OBJECT_SUBSTEP_END();
	}
	else
	{
		object_nodes[0].scale = 1.f;
		object_nodes[0].forward = object->object.forward;
		object_nodes[0].up = object->object.up;
		cross_product3d(&object_nodes[0].up, &object_nodes[0].forward, &object_nodes[0].left);
		object_nodes[0].position = object->object.position;
	}

#ifdef HALO_LINUX
	/* port: a Halo 2 level's cinematics pose the objects they animate
	(port/linux/game/h2_cinematics.c) */
	{
		extern void h2_cinematics_node_matrices(long object_index, real_matrix4x3 *matrices, short matrix_count,
			struct h2_render_nodes_compute *render_nodes);
		extern boolean h2_cinematics_ever;

		/* (perf/ce-floor-3: the function's nothing-to-pose answer, until a
		pose was ever taken - h2_cinematics.c) */
		if (h2_cinematics_ever)
			h2_cinematics_node_matrices(object_index, object_nodes,
				(short)(object->object.node_matrices.size / (short)sizeof(real_matrix4x3)), &render_nodes_compute);
	}
	/* (perf/h2-render-nodes) the deferred subtrees' parents kept as the
	tree made them, before any postprocess (h2_render_nodes.c) */
	if (render_nodes_compute.definition != NONE) /* (perf/ce-floor-2: the function's own first test) */
		h2_render_nodes_end(object_index, &render_nodes_compute, object_nodes);
	/* (perf/h2-tick-gap, HALO_TICK_PROFILE) the computes a tick, and those
	of an object whose matrices this tick had computed already
	(h2_cinematics.c's census line) */
	{
		static long computed_tick[MAXIMUM_OBJECTS_PER_MAP];
		long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
		long tick = game_time_get();

		object_node_compute_census[0]++;
		if (absolute_index >= 0 && absolute_index < MAXIMUM_OBJECTS_PER_MAP)
		{
			if (computed_tick[absolute_index] == tick + 1)
				object_node_compute_census[1]++;
			computed_tick[absolute_index] = tick + 1;
		}
	}
#endif
	matrix4x3_transform_point(object_nodes, &object_definition->object.bounding_offset, &object->object.bounding_sphere_center);
	object->object.bounding_sphere_radius = object_definition->object.bounding_radius;
	
	if (object->object.scale > 0.f)
	{
		object->object.bounding_sphere_radius *= object->object.scale;
	}
#ifdef HALO_LINUX
	/* (port) and the packed copy the collision walks read
	(object_bounds_cache.c) */
	object_bounds_cache_update(object_index, &object->object.bounding_sphere_center, object->object.bounding_sphere_radius);
#endif

	OBJECT_STEP_END();
	return;
}

#undef ocnm_root_matrix_custom
#undef ocnm_root_matrix_internal
#undef ocnm_parent_matrix_custom
#undef ocnm_parent_matrix_internal

static void object_postprocess_node_matrices(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (object_definition->object.model.index!=NONE &&
		object_definition->object.animation_graph.index != NONE)
	{
		real_matrix4x3 *matrices = (real_matrix4x3 *)object_header_block_get(
				object_index,
				&object->object.node_matrices);
		object_type_postprocess_node_matrices(object_index, matrices);
	}

	return;
}

static void object_choose_random_change_colors(
	long object_index,
	real_rgb_color *placement_change_colors)
{
	short cc_index;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	for (cc_index =0; cc_index<NUMBEROF(object->object.base_change_colors); cc_index++)
	{
		object->object.base_change_colors[cc_index] = placement_change_colors[cc_index];

		if (cc_index<object_definition->object.change_colors.count)
		{
			short permutation_index;

			struct object_change_color_definition *cc = TAG_BLOCK_GET_ELEMENT(
				&object_definition->object.change_colors,
				cc_index,
				struct object_change_color_definition);
			real weight = fmod(
				fabs(
					object->object.position.x*315.89313f +
					object->object.position.y*587.12946f +
					object->object.position.z*744.12415f +
					(real)cc_index*431.12894f
				), 
				1.f);

			/* port: no more than the short counter reaches (a map's count;
			retail has up to 8) */
			for (permutation_index =0; permutation_index<MIN(cc->permutations.count, SHORT_MAX); permutation_index++)
			{
				struct object_change_color_permutation *permutation = TAG_BLOCK_GET_ELEMENT(
					&cc->permutations,
					permutation_index,
					struct object_change_color_permutation);
				if (weight<=permutation->weight)
				{
					rgb_colors_interpolate(
						&object->object.base_change_colors[cc_index],
						1,
						&permutation->color_lower_bound,
						&permutation->color_upper_bound,
						fmod(fabs(object->object.position.y) + cc_index*0.71211f, 1.f));
					break;
				}
			}
#ifdef HALO_LINUX
			/* port: a Halo 2 object's permutations grouped by its model's
			variant (port/linux/game/h2_materials.h: group v's weights v
			added, past 1, which no Halo CE tag's are): picked again in its
			variant's group, else group 0, the default variant's (above's
			pick when that is first); none of either, the placement's */
			{
				short variant = object->object.variant_number, group = 0, found = 0, pass;

				for (permutation_index =0; permutation_index<MIN(cc->permutations.count, SHORT_MAX); permutation_index++)
				{
					real w = TAG_BLOCK_GET_ELEMENT(&cc->permutations, permutation_index, struct object_change_color_permutation)->weight;

					if (w>1.f)
					{
						found = 1;
					}
				}
				for (pass = 0; found && pass<2; pass++)
				{
					group = pass==0 ? variant : 0;
					if (pass==0 && group<=0)
					{
						continue;
					}
					object->object.base_change_colors[cc_index] = placement_change_colors[cc_index];
					for (permutation_index =0; permutation_index<MIN(cc->permutations.count, SHORT_MAX); permutation_index++)
					{
						struct object_change_color_permutation *permutation = TAG_BLOCK_GET_ELEMENT(
							&cc->permutations,
							permutation_index,
							struct object_change_color_permutation);
						short in = (short)(permutation->weight>1.f ? (long)permutation->weight : 0);

						if (in==group && weight*0.999f + (real)group<=permutation->weight)
						{
							rgb_colors_interpolate(
								&object->object.base_change_colors[cc_index],
								1,
								&permutation->color_lower_bound,
								&permutation->color_upper_bound,
								fmod(fabs(object->object.position.y) + cc_index*0.71211f, 1.f));
							found = 2;
							break;
						}
					}
					if (found==2)
					{
						break;
					}
				}
			}
#endif
		}

		object->object.outgoing_change_colors[cc_index].red = PIN(object->object.base_change_colors[cc_index].red, 0.f, 1.f);
		object->object.outgoing_change_colors[cc_index].green = PIN(object->object.base_change_colors[cc_index].green, 0.f, 1.f);
		object->object.outgoing_change_colors[cc_index].blue = PIN(object->object.base_change_colors[cc_index].blue, 0.f, 1.f);
	}

	return;
}

void objects_scripting_detach(
	long parent_object_index,
	long child_object_index)
{
	if (parent_object_index!=NONE &&
		child_object_index!=NONE &&
		object_get(child_object_index)->object.parent_object_index == parent_object_index)
	{
		network_coop_note_detach(parent_object_index, child_object_index);
		object_detach(child_object_index);
	}

	return;
}

void object_render_debug(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (debug_objects_root_node)
	{
		render_debug_matrix(TRUE, object_get_node_matrix(object_index, 0), 0.3f);
	}

	if (debug_objects_names)
	{
		if (object->object.name_index!=NONE)
		{
			real_point3d origin;

			struct scenario_object_name* object_name = TAG_BLOCK_GET_ELEMENT(
				&global_scenario_get()->object_names,
				object->object.name_index,
				struct scenario_object_name);
			object_get_origin(object_index, &origin);
			render_debug_string_at_point(FALSE, &origin, object_name->name, global_real_argb_purple);
		}
	}

	if (debug_objects_position_velocity)
	{
		real_vector3d velocity;
		real_matrix4x3 world_matrix;
		
		char* model_name = strrchr(object_definition->object.model.name, '\\');
		object_get_world_matrix(object_index, &world_matrix);
		object_get_velocities(object_index, &velocity, NULL);

		model_name = model_name ? &model_name[1] : object_definition->object.model.name;
		
		render_debug_string_at_point(0, &world_matrix.position, model_name, global_real_argb_orange);
		render_debug_matrix(TRUE, &world_matrix, object->object.bounding_sphere_radius);
		render_debug_vector(TRUE, &world_matrix.position, &velocity, 1.f, global_real_argb_yellow);
	}

	if (debug_objects_bounding_spheres &&
		(object_definition->object.model.index!=NONE ||object_definition->object.collision_model.index!=NONE))
	{
		const real_argb_color *draw_color = global_real_argb_black;

		// Bounding sphere is colored differently based on a couple factors:
		// Red: Invalid bounding sphere
		// Yellow: Active object
		// Black: Inactive object
		if (object->object.bounding_sphere_radius<=0.f)
		{
			draw_color = global_real_argb_red;
		}
		else
		{
			if (TEST_FLAG(object_header_get(object_index)->flags, _object_header_active_bit))
			{
				draw_color = global_real_argb_yellow;
			}
		}

		render_debug_sphere(
			TRUE,
			&object->object.bounding_sphere_center,
			object->object.bounding_sphere_radius>0.f ? object->object.bounding_sphere_radius : 1.f,
			draw_color);
	}

	if (debug_objects_collision_models)
	{
		struct collision_model_instance collision_model_instance;
		if (collision_model_instance_new(&collision_model_instance, object_index))
		{
			render_debug_collision_model(&collision_model_instance);
		}
	}

	if (debug_objects_physics)
	{
		struct physics_instance physics_instance;
		if (physics_instance_new(&physics_instance, object_index))
		{
			render_debug_physics(&physics_instance);
		}
	}

	if (debug_objects_pathfinding_spheres)
	{
		if (!TEST_FLAG(object->object.flags, _object_invisible_bit) &&
			!TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		{
			if (
				object->object.type != _object_type_machine ||
				TEST_FLAG(((struct machine_definition *)object_definition)->machine.flags, _machine_is_pathfinding_obstacle_bit) &&
				(
					!TEST_FLAG(
						((struct machine_definition *)object_definition)->machine.flags, 
						_machine_is_not_pathfinding_obstacle_when_open_bit
					) ||
					((struct machine_datum *)object)->device.position!=1.f)
				)
			{
				if (object_definition->object.collision_model.index!=NONE)
				{
					real_matrix4x3 world_matrix;
					short sphere_index;

					struct collision_model* collision_model = collision_model_definition_get(
						object_definition->object.collision_model.index);
					
					object_get_world_matrix(object_index, &world_matrix);

					// Render all pathfinding spheres

					for (sphere_index = 0; sphere_index<collision_model->pathfinding_spheres.count; ++sphere_index)
					{
						real_point3d origin;

						struct pathfinding_sphere *pathfinding_sphere = TAG_BLOCK_GET_ELEMENT(
							&collision_model->pathfinding_spheres,
							sphere_index,
							struct pathfinding_sphere);

						if (pathfinding_sphere->node_index!=NONE)
						{
							real_matrix4x3 *node_matrix = object_get_node_matrix(
								object_index,
								pathfinding_sphere->node_index);
							matrix4x3_transform_point(
								node_matrix,
								&pathfinding_sphere->center,
								&origin);
						}
						else
						{
							matrix4x3_transform_point(
								&world_matrix,
								&pathfinding_sphere->center,
								&origin);
						}
						render_debug_sphere(
							TRUE,
							&origin,
							pathfinding_sphere->radius,
							global_real_argb_blue);
					}


					if (collision_model->pathfinding_box.x0<collision_model->pathfinding_box.x1 &&
						collision_model->pathfinding_box.y0<collision_model->pathfinding_box.y1 &&
						collision_model->pathfinding_box.z0<collision_model->pathfinding_box.z1)
					{
						real_point3d line_points[NUMBER_OF_VERTICES_PER_LINE][NUMBER_OF_VERTICES_PER_LINE][NUMBER_OF_VERTICES_PER_LINE];
						short i;
						short j;
						short k;

						for (i = 0; i<NUMBER_OF_VERTICES_PER_LINE; ++i)
						{
							for (j = 0; j<NUMBER_OF_VERTICES_PER_LINE; ++j)
							{
								for (k = 0; k<NUMBER_OF_VERTICES_PER_LINE; ++k)
								{
									line_points[i][j][k].x = collision_model->pathfinding_box.n[i + 0];	// x0 and x1
									line_points[i][j][k].y = collision_model->pathfinding_box.n[j + 2];	// y0 and y1
									line_points[i][j][k].z = collision_model->pathfinding_box.n[k + 4];	// z0 and z1
									matrix4x3_transform_point(
										&world_matrix,
										&line_points[i][j][k],
										&line_points[i][j][k]);
								}
							}
						}


						for (i = 0; i < NUMBER_OF_VERTICES_PER_LINE; i++)
						{
							for (j = 0; j < NUMBER_OF_VERTICES_PER_LINE; j++)
							{
								for (k = 0; k < NUMBER_OF_VERTICES_PER_LINE; k++)
								{
									if (i==0)
									{
										render_debug_line(
											TRUE,
											&line_points[0][j][k],
											&line_points[1][j][k],
											global_real_argb_blue);
									}
										
									if (j==0)
									{
										render_debug_line(
											TRUE,
											&line_points[i][0][k],
											&line_points[i][1][k],
											global_real_argb_blue);
									}

									if (k==0)
									{
										render_debug_line(
											TRUE,
											&line_points[i][j][0],
											&line_points[i][j][1],
											global_real_argb_blue);
									}
								}
							}
						}
					}
				}
			}
		}
	}

	return;
}

static void attachments_new(
	long object_index)
{
	short attachment_num;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);
	/* port: no more attachments than the object holds (a map's count; the rest
	aren't made) */
	short attachment_count = (short)MIN(object_definition->object.attachments.count, MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT);

	if (object_definition->object.attachments.count>MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT &&
		model_data_report_once(object_definition))
	{
		error(
			_error_silent,
			"### ERROR %s has %ld attachments; only the first %d are made",
			tag_get_name(object->definition_index),
			object_definition->object.attachments.count,
			MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT);
	}

	for (attachment_num = 0; attachment_num<attachment_count; attachment_num++)
	{
		struct object_attachment_definition* attachment = TAG_BLOCK_GET_ELEMENT(
			&object_definition->object.attachments,
			attachment_num,
			struct object_attachment_definition);
		short attachment_type = NONE;
		long attachment_index = NONE;

		if (attachment->type.index!=NONE)
		{
			switch (attachment->type.group_tag)
			{
			case LIGHT_DEFINITION_TAG:
				attachment_type = _object_attachment_type_light;
				break;
			case LOOPING_SOUND_DEFINITION_TAG:
				attachment_type = _object_attachment_type_looping_sound;
				break;
			case EFFECT_DEFINITION_TAG:
				attachment_type = _object_attachment_type_effect;
				break;
			case CONTRAIL_DEFINITION_TAG:
				attachment_type = _object_attachment_type_contrail;
				break;
			case PARTICLE_SYSTEM_DEFINITION_TAG:
				attachment_type = _object_attachment_type_particle_system;
				break;
			}
		}

		switch (attachment_type)
		{
		case _object_attachment_type_light:
			attachment_index = light_new(
				attachment->type.index,
				object_index,
				attachment_num,
				attachment->primary_scale_function_reference-1,
				attachment->change_color_reference-1);

			if (attachment_index!=NONE)
			{
				SET_FLAG(object->object.flags, _object_has_attached_lights_bit, TRUE);
			}
			break;
		case _object_attachment_type_looping_sound:
			attachment_index = game_looping_sound_new(
				object_index,
				attachment->type.index,
				attachment->marker_name,
				attachment->primary_scale_function_reference-1);

			if (attachment_index!=NONE)
			{
				SET_FLAG(object->object.flags, _object_has_attached_looping_sounds_bit, TRUE);
			}
			break;
		case _object_attachment_type_effect:
			attachment_index = effect_new_looping(
				attachment->type.index,
				object_index,
				attachment->primary_scale_function_reference-1,
				attachment->secondary_scale_function_reference-1,
				attachment->change_color_reference-1);
			break;
		case _object_attachment_type_contrail:
			attachment_index = contrail_new(attachment->type.index, object_index, attachment_num);
			break;
		case _object_attachment_type_particle_system:
			attachment_index = particle_system_new_attached(attachment->type.index, object_index, attachment_num);
			break;
		}

#ifdef HALO_LINUX
		/* (ptick.h) an attachment made on an object outside the speculating tree
		(the datum guard stops the making first; this is the net) */
		if (HALO_PTICK_SPECULATING() && !halo_ptick_in_tree(object_index))
			halo_ptick_guard(_ptick_abort_other, "attach to other");
		halo_ptick_touch(object_index);
#endif
		object->object.attachment_types[attachment_num] = attachment_type;
		object->object.attachment_indices[attachment_num] = attachment_index;
	}

	return;
}

void object_set_position(
	long object_index,
	real_point3d const *position,
	real_vector3d const *forward,
	real_vector3d const *up)
{
	struct object_datum *object = object_get(object_index);

	object_disconnect_from_map(object_index);

	if (position)
	{
		object->object.position = *position;
	}

	if (forward)
	{
		object->object.forward = *forward;
		if (up)
		{
			object->object.up = *up;
		}
		else
		{
			real_vector3d right = {forward->j, -forward->i, 0.f};
			if (normalize3d(&right)==0.f)
			{
				right.i = 1.f;
				right.k = 0.f;
				right.j = 0.f;
			}
			cross_product3d(&right, forward, &object->object.up);
		}
	}

	object_compute_node_matrices(object_index);
	object_reconnect_to_map(object_index, NULL);

	return;
}

void object_translate(
	long object_index,
	real_point3d const *new_position,
	struct location const *new_location)
{
	struct object_datum *object = object_get(object_index);

	match_assert_valid_real_point3d(
		"c:\\halo\\SOURCE\\objects\\objects.c",
		562, 
		new_position);

	object_disconnect_from_map(object_index);
	object->object.position = *new_position;
	object_reconnect_to_map(object_index, new_location);

	return;
}

long object_new(
	struct object_placement_data *data)
{
	long object_index = NONE;
#ifdef HALO_LINUX
	unsigned long epoch_scope = halo_epoch_scope_begin();
#endif
	long definition_index = data->definition_index;

	OBJECT_STEP_BEGIN(_objects_phase_create);
	match_assert_valid_real_point3d("c:\\halo\\SOURCE\\objects\\objects.c", 618, &data->position)
	match_assert_valid_real_vector3d_axes2("c:\\halo\\SOURCE\\objects\\objects.c", 619, &data->forward, &data->up);
	match_assert_valid_real_vector3d("c:\\halo\\SOURCE\\objects\\objects.c", 620, &data->angular_velocity);
	match_assert_valid_real_vector3d("c:\\halo\\SOURCE\\objects\\objects.c", 621, &data->translational_velocity);

	if (game_engine_running() && definition_index!=NONE
#ifdef HALO_LINUX
		/* (the host's object, which the host made as the game type has it) */
		&& !network_objects_creating_host_object()
		/* (what Forge's monitor chose: a flamethrower, a Scorpion where the
		vehicle set has Warthogs) */
		&& !forge_placing_exact
#endif
		)
	{
		definition_index = game_engine_remap_object_definition(definition_index);
	}

	/* port: only an object whose type is its tag's group (a map's type, which
	picks the datum's size, the type's functions and how the rest of the tag
	is read; retail's all match). The object isn't made */
	if (definition_index!=NONE &&
		object_definition_index_to_object_type(definition_index)!=object_definition_get(definition_index)->object.type)
	{
		if (model_data_report_once(object_definition_get(definition_index)))
		{
			error(
				_error_silent,
				"### ERROR %s has object type #%d, not its tag's; it isn't made",
				tag_get_name(definition_index),
				object_definition_get(definition_index)->object.type);
		}
		definition_index = NONE;
	}

	if (definition_index!=NONE)
	{
		struct object_definition *object_definition = object_definition_get(definition_index);
		struct object_type_definition *type_definition = object_type_definition_get(object_definition->object.type);

#ifdef HALO_LINUX
		object_index = object_header_new(object_header_data, network_objects_new_object_index(),
			type_definition->game_datum_size);
#else
		object_index = object_header_new(object_header_data, NONE, type_definition->game_datum_size);
#endif

		if (object_index!=NONE)
		{
			short node_count;

			struct object_header_datum *object_header = object_header_get(object_index);
			struct object_datum *object = object_get(object_index);
			boolean success = TRUE;

#ifdef HALO_LINUX
			/* (port) a datum's earlier object's packed bounding sphere is not
			this one's (object_bounds_cache.c) */
			object_bounds_cache_forget(object_index);
			/* (port) nor its regions past the datum's 8 */
			object_extra_regions_clear(object_index);
#endif
			SET_FLAG(object_header->flags, _object_header_being_created_bit, TRUE);
			SET_FLAG(object_header->flags, _object_header_automatically_deactivate_bit, TRUE);

			object_header->type = object_definition->object.type;
#ifdef HALO_LINUX
			oit_note_type(object_index, object_header->type);
#endif
			object->definition_index = definition_index;
			object->object.type = object_definition->object.type;
			
			object_type_adjust_placement(object_index, data);
			
			object->object.position = data->position;
			object->object.forward = data->forward;
			object->object.up = data->up;
			object->object.translational_velocity = data->translational_velocity;
			object->object.angular_velocity = data->angular_velocity;
			
			// Preserve the January inline schedule without emitting a point_from_line3d COMDAT.
			{
				real_point3d const *p = &object->object.position;
				real_vector3d const *v = &object->object.up;
				real t = data->height;
				real_point3d *result = &object->object.position;
				real height = t;

				result->x = (v->i*height) + p->x;
				result->y = (v->j*height) + p->y;
				result->z = (v->k*height) + p->z;
			}

			SET_FLAG(object->object.flags, _object_mirrored_bit, TEST_FLAG(data->flags, _new_object_mirrored_bit));

			object->object.location.cluster_index = NONE;
			object_header->cluster_index = NONE;

			object->object.magic_number = global_object_marker-1;
#ifdef HALO_LINUX
			/* (its stamp beside it too: objects.h object_mark_stamp) */
			object_mark_stamps[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)] = global_object_marker-1;
#endif
			object->object.umbrella_shield_object_index = NONE;
			object->object.first_cluster_reference_index = NONE;
			object->object.animation.state.index = NONE;
			object->object.animation.animation_graph_index = object_definition->object.animation_graph.index;
			object->object.cached_render_state_index = NONE;
			object->object.parent_object_index = NONE;
			object->object.next_object_index = NONE;
			object->object.first_child_object_index = NONE;
			object->object.name_index = NONE;
			object->object.shield_damage_decay_timer = NONE;
			object->object.body_damage_decay_timer = NONE;

			if (TEST_FLAG(object_definition->object.flags, _object_does_not_cast_shadow_bit))
			{
				SET_FLAG(object->object.flags, _object_shadowless_bit, TRUE);
			}

			SET_FLAG(object->object.flags, _object_has_collision_model_bit, object_definition->object.collision_model.index!=NONE);

			object_set_visibility(object_index, object_definition->object.model.index!=NONE);
			object->object.owner_team_index = data->owner_team_index;
			object->object.owner_player_index = data->owner_player_index;
			object->object.owner_object_index = data->owner_object_index;
			object->object.variant_number = data->variant_number;
			object->object.forced_shader_permutation_index = object_definition->object.forced_shader_permutation_index;

			if (object_definition->object.model.index==NONE)
			{
				node_count =1;
			}
			else
			{
				long model_node_count = model_definition_get(object_definition->object.model.index)->nodes.count;

				/* port: the root's matrix at least, which the object always has
				(a map's model with no nodes is placed like no model). And no
				more nodes than a block's size, a short, can hold: past that the
				size wrapped and the matrices overran the object (a map's count;
				the object isn't made) */
				if (model_node_count==0)
				{
					node_count = 1;
				}
				else if (model_node_count<0 ||
					model_node_count>SHORT_MAX/(long)sizeof(struct real_matrix4x3))
				{
					if (model_data_report_once(model_definition_get(object_definition->object.model.index)))
					{
						error(
							_error_silent,
							"### ERROR model %s has %ld nodes; %s isn't made",
							tag_get_name(object_definition->object.model.index),
							model_node_count,
							tag_get_name(definition_index));
					}
					node_count = NONE;
				}
				else
				{
					node_count = (short)model_node_count;
				}
			}

			if (node_count>0 &&
				object_header_block_allocate(
				object_index,
				offsetof(struct object_datum, object.node_matrices),
				sizeof(struct real_matrix4x3) * node_count))
			{
				if (!TEST_FLAG(_object_mask_cannot_interpolate, object_definition->object.type) &&
					(
						!object_header_block_allocate(
							object_index,
							offsetof(struct object_datum, object.node_orientations),
							sizeof(struct real_orientation) * node_count
						) ||
						!object_header_block_allocate(
							object_index,
							offsetof(struct object_datum, object.original_node_orientations),
							sizeof(struct real_orientation) * node_count
						)
					)
				)
				{
					success = FALSE;
				}
			}
			else	
			{
				success = FALSE;
			}

			// Get the object, we do this so we can verify that we're able to retrieve it in the future
			object = object_get(object_index);

			if (success && object_type_new(object_index))
			{
				boolean original_deleted_when_deactivated = TEST_FLAG(object->object.flags, _object_deleted_when_deactivated_bit);

				if (original_deleted_when_deactivated &&
					TEST_FLAG(data->flags, _new_object_never_automatically_delete_bit))
				{
					SET_FLAG(object->object.flags, _object_deleted_when_deactivated_bit, FALSE);
				}

				object_choose_random_change_colors(object_index, data->change_colors);
				object_choose_random_region_permutations(object_index);
				object_initialize_vitality(object_index, NULL, NULL);
				object_compute_node_matrices(object_index);
				object_reconnect_to_map(object_index, NULL);
				object_postprocess_node_matrices(object_index);
				object_type_export_function_values(object_index);
				object_compute_function_values(object_index);
				object_compute_change_colors(object_index);

				object_create_attachments(object_index);

				// Restore value
				SET_FLAG(object->object.flags, _object_deleted_when_deactivated_bit, original_deleted_when_deactivated);

				if (!TEST_FLAG(object_header->flags, _object_header_active_bit) &&
					TEST_FLAG(object->object.flags, _object_deleted_when_deactivated_bit))
				{
					if (TEST_FLAG(data->flags, _new_object_never_automatically_delete_bit))
					{
						if (object->object.location.cluster_index!=NONE)
						{
							object_delete(object_index);
						}
					}
					else
					{
						object_delete(object_index);
					}
				}
			}
			else
			{
				success = FALSE;
			}

			if (!success)
			{
				object_type_delete(object_index);
				object_header_delete(object_header_data, object_index);
				object_index = NONE;
			}
			else
			{
				if (object_definition->object.creation_effect.index!=NONE)
				{
					effect_new_from_object(
						object_definition->object.creation_effect.index,
						object_index,
						object_index,
						NONE,
						0.f,
						0.f,
						NULL,
						NULL);
				}
#ifdef HALO_LINUX
				/* port: Halo 2's variant child objects - the Enforcer's
				frontal shields (h2_biped.c) */
				{
					extern void h2_bipeds_children_create(long object_index);
					h2_bipeds_children_create(object_index);
				}
#endif
			}
		}
	}

	if (object_index==NONE && definition_index!=NONE)
	{
		char string[512];
		/* port: snprintf (a map's tag's name may be any length) */
		snprintf(string, sizeof(string), "OUT OF OBJECTS: cannot create %s",
			tag_name_strip_path(tag_get_name(definition_index)));
		console_printf(FALSE, "%s", string);
		error(_error_log, "%s", string);
	}
	
#ifdef HALO_LINUX
	/* complete, with everything created for it: a render may draw it from
	here on (render_epoch.h) */
	halo_epoch_scope_ready(epoch_scope);
#endif
	OBJECT_STEP_END();
#ifdef HALO_LINUX
	if (object_index != NONE)
		halo_ptick_object_created(object_index); /* (ptick.h) */
#endif
	return object_index;
}


void object_attach_to_node(
	long parent_object_index,
	long child_object_index,
	short parent_node_index)
{
	long object_index;
	struct object_datum *object;

#ifdef HALO_LINUX
	/* (ptick.h) an attach writes the parent and the child: a speculative run
	may do it inside its own tree only; the serial side's is a write into both */
	if (HALO_PTICK_SPECULATING() && (!halo_ptick_in_tree(parent_object_index) || !halo_ptick_in_tree(child_object_index)))
		halo_ptick_guard(_ptick_abort_other, "attach other");
	halo_ptick_touch(parent_object_index);
	halo_ptick_touch(child_object_index);
#endif
	void *(*get_object)(
		long,
		unsigned long) = object_get_and_verify_type;
	boolean (*has_node)(
		long,
		short) = object_has_node;
	real_matrix4x3 *(*get_node_matrix)(
		long,
		short) = object_get_node_matrix;

	boolean valid = TRUE;

	for (
		object_index = parent_object_index;
		object_index!=NONE;
		object_index = object->object.parent_object_index)
	{
		object = object_get(object_index);

		if (object_index==child_object_index)
		{
			valid = FALSE;
			break;
		}
	}

	match_vassert(
		"c:\\halo\\SOURCE\\objects\\objects.c",
		1225,
		valid,
		"cannot attach an object to one of its children");

	if (valid)
	{
		real_matrix4x3 inverse_node_matrix;

		struct object_datum *child_object = (struct object_datum *)get_object(child_object_index, _object_mask_all);
		struct object_datum *parent_object = (struct object_datum *)get_object(parent_object_index, _object_mask_all);
		boolean connected_to_map = TEST_FLAG(child_object->object.flags, _object_connected_to_map_bit);

		match_vassert(
			"c:\\halo\\SOURCE\\objects\\objects.c",
			1235,
			has_node(parent_object_index, parent_node_index),
			"object_has_node(parent_object_index, parent_node_index)");

		if (connected_to_map)
		{
			object_disconnect_from_map(child_object_index);
		}
		
		matrix4x3_inverse(get_node_matrix(parent_object_index, parent_node_index), &inverse_node_matrix);
		matrix4x3_transform_point(&inverse_node_matrix, &child_object->object.position, &child_object->object.position);
		matrix4x3_transform_normal(&inverse_node_matrix, &child_object->object.forward, &child_object->object.forward);
		matrix4x3_transform_normal(&inverse_node_matrix, &child_object->object.up, &child_object->object.up);

		child_object->object.parent_object_index = parent_object_index;
		child_object->object.parent_node_index = parent_node_index;

		if (connected_to_map)
		{
			object_reconnect_to_map(child_object_index, NULL);
		}

		{
			struct object_header_datum *header = object_header_get(child_object_index);
			struct object_datum *deactivated_object = (struct object_datum *)get_object(child_object_index, _object_mask_all);

			if (TEST_FLAG(header->flags, _object_header_active_bit))
			{
				SET_FLAG(header->flags, _object_header_active_bit, FALSE);
			}
		}

		{
			struct object_header_datum *header = object_header_get(child_object_index);
			SET_FLAG(header->flags, _object_header_do_not_update_bit, TRUE);
		}

		object_compute_node_matrices(child_object_index);
	}
	
	return;
}

boolean object_force_inside_bsp(
	long object_index,
	real_point3d const *known_good_point)
{
	struct collision_result collision;

	struct object_datum *object = object_get(object_index);
	boolean result = FALSE;

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2365, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)));
	if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] = 19;
	
	if (collision_test_line(_collision_test_for_projectiles_flags, known_good_point, &object->object.position, NONE, &collision) ||
		object->object.location.cluster_index==NONE)
	{
		if (collision.location.cluster_index!=NONE)
		{
			object_translate(object_index, &collision.point, &collision.location);
			object_compute_node_matrices(object_index);
			result = TRUE;
		}
	}
	else
	{
		result = TRUE;
	}

	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2387, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
	if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;

	return result;
}

#ifdef HALO_LINUX
/* (port) the render frame each object was last drawn in, by slot: the
render stamps it as it draws the object (render_objects.c), and the tick
asks it before cosmetic work nobody would see (object_drawn_within). Read
across threads: a frame index read mid-change only says "not drawn" or
"drawn" a frame early or late. */
static volatile long objects_drawn_frame[HALO_PORT_MAXIMUM_OBJECTS_PER_MAP];
static volatile short objects_drawn_identifier[HALO_PORT_MAXIMUM_OBJECTS_PER_MAP];

void object_note_drawn(
	long object_index)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);

	if (object_index != NONE && absolute_index < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP)
	{
		objects_drawn_frame[absolute_index] = render.frame_index;
		objects_drawn_identifier[absolute_index] = DATUM_INDEX_TO_IDENTIFIER(object_index);
	}
}

boolean object_drawn_within(
	long object_index,
	long frames)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);

	return object_index != NONE && absolute_index < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP &&
		objects_drawn_identifier[absolute_index] == DATUM_INDEX_TO_IDENTIFIER(object_index) &&
		render.frame_index - objects_drawn_frame[absolute_index] <= frames;
}
#endif

#ifdef HALO_LINUX
/* (port) An object's attached lights are taken off the map and put back
every tick (object_connect_lights below, for every unit and item: the
dynamic lighting flag is never cleared): the marker found by name, the
light's sphere, its clusters' reference lists. In a multiplayer game the
weapons lying about and the bodies (24 players: about 30 and 20) did it
every tick at rest, unmoved, for 7% of a client's objects update. Such an
object's lights are left connected when nothing they are placed from has
changed since the last time: the object's place, scale and animation state
(its node matrices', so its markers'), its function values (a light's size
and brightness), its attachments and its location, kept as a hash by the
object's slot; a body still relaxing onto the ground moves its nodes, and
is put back every tick until done. The lights stay in the same clusters at the same
places; only the order of the clusters' light lists differs (a light put
back goes last), which the render alone reads. Moving, carried, living or
outside a multiplayer game: put back every tick as before. */
static unsigned long *objects_resting_lights_hash;
static short *objects_resting_lights_identifier;

static unsigned long objects_resting_lights_mix(
	unsigned long hash,
	void const *data,
	long size)
{
	/* (a word at a time: the data are words, sizes multiples of 4 but for
	a byte array's tail) */
	byte const *bytes = (byte const *)data;
	long i;

	for (i = 0; i + 4 <= size; i += 4)
	{
		unsigned long word;

		memcpy(&word, bytes + i, sizeof(word));
		hash = (hash ^ word) * 16777619ul;
		hash ^= hash >> 15;
	}
	for (; i < size; i++)
		hash = (hash ^ bytes[i]) * 16777619ul;
	return hash;
}

static boolean objects_resting_lights_unchanged(
	long object_index,
	struct object_header_datum *header,
	struct object_datum *object)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	short identifier = DATUM_INDEX_TO_IDENTIFIER(object_index);
	unsigned long hash = 2166136261ul;
	boolean resting;

	/* (ptick.h) a speculative run leaves the table alone: the commit, or
	the serial run, decides and records */
	if (HALO_PTICK_SPECULATING())
		return FALSE;
	resting = game_engine_running() &&
		TEST_FLAG(object->object.flags, _object_has_attached_lights_bit) &&
		object->object.parent_object_index == NONE &&
		TEST_FLAG(object->object.flags, _object_at_rest_bit) &&
		(TEST_FLAG(_object_mask_item, header->type) ||
			(header->type == _object_type_biped && TEST_FLAG(object->object.damage_flags, _object_dead_bit))) &&
		absolute_index < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP;
	if (!resting)
	{
		if (objects_resting_lights_identifier && absolute_index < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP)
			objects_resting_lights_identifier[absolute_index] = 0;
		return FALSE;
	}
	if (!objects_resting_lights_hash)
	{
		objects_resting_lights_hash = (unsigned long *)calloc(HALO_PORT_MAXIMUM_OBJECTS_PER_MAP, sizeof(*objects_resting_lights_hash));
		objects_resting_lights_identifier = (short *)calloc(HALO_PORT_MAXIMUM_OBJECTS_PER_MAP, sizeof(*objects_resting_lights_identifier));
		if (!objects_resting_lights_hash || !objects_resting_lights_identifier)
		{
			free(objects_resting_lights_hash);
			free(objects_resting_lights_identifier);
			objects_resting_lights_hash = NULL;
			objects_resting_lights_identifier = NULL;
			return FALSE;
		}
	}
	/* (what the node matrices, and so the lights' markers, are made from
	at rest: the root's place and the animation's state; a body's
	relaxation, which moves its nodes, is waited out) */
	if (header->type == _object_type_biped)
	{
		struct biped_datum *biped = biped_get(object_index);

		if (TEST_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit) &&
			biped->biped.limp_body_current_relaxation_iterations < biped->biped.limp_body_max_relaxation_iterations)
		{
			objects_resting_lights_identifier[absolute_index] = 0;
			return FALSE;
		}
	}
	hash = objects_resting_lights_mix(hash, &object->object.position, sizeof(object->object.position));
	hash = objects_resting_lights_mix(hash, &object->object.forward, sizeof(object->object.forward));
	hash = objects_resting_lights_mix(hash, &object->object.up, sizeof(object->object.up));
	hash = objects_resting_lights_mix(hash, &object->object.scale, sizeof(object->object.scale));
	hash = objects_resting_lights_mix(hash, &object->object.animation, sizeof(object->object.animation));
	hash = objects_resting_lights_mix(hash, object->object.incoming_function_values, sizeof(object->object.incoming_function_values));
	hash = objects_resting_lights_mix(hash, object->object.outgoing_function_values, sizeof(object->object.outgoing_function_values));
	hash = objects_resting_lights_mix(hash, object->object.attachment_types, sizeof(object->object.attachment_types));
	hash = objects_resting_lights_mix(hash, object->object.attachment_indices, sizeof(object->object.attachment_indices));
	hash = objects_resting_lights_mix(hash, &object->object.location, sizeof(object->object.location));
	if (objects_resting_lights_identifier[absolute_index] == identifier && identifier &&
		objects_resting_lights_hash[absolute_index] == hash)
	{
		return TRUE;
	}
	objects_resting_lights_identifier[absolute_index] = identifier;
	objects_resting_lights_hash[absolute_index] = hash;
	return FALSE;
}
#endif

static boolean object_update(
	long object_index)
{
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	boolean result = TRUE;
	if (!TEST_FLAG(header->flags, _object_header_do_not_update_bit))
	{
#ifdef HALO_LINUX
		/* (port) Halo 2's object sleep: the activity this update found
		(h2_object_sleep.c; the result, TRUE here before, was never read) */
		struct h2_object_sleep_snapshot sleep_snapshot;
		/* (perf/ce-floor-2) its answer is FALSE on any other level: asked there
		only (h2_object_sleep_active ends "&& h2_rules_level_fast()") */
		boolean sleep_rule = h2_rules_level_fast() && h2_object_sleep_active();

		result = FALSE;
		if (sleep_rule)
			h2_object_sleep_type_before(object_index, header->type, &sleep_snapshot);
		/* (dead bipeds counted apart: "corpse", and "corpse_rest" once at
		rest; objects_phases.c's slots 12 and 13) */
		HALO_OBJECTS_OBJECT_PUSH(header->type == _object_type_biped && TEST_FLAG(object->object.damage_flags, _object_dead_bit) ?
			(TEST_FLAG(object->object.flags, _object_at_rest_bit) ? 13 : 12) : header->type);
#endif
		if (TEST_FLAG(object->object.flags, _object_garbage_bit))
		{
#ifdef HALO_LINUX
			/* (ptick.h) a speculative run counts its own, added at the commit */
			if (!(halo_ptick_speculating && halo_ptick_garbage_counted())) /* (perf/ce-floor-2: its own test inline first) */
#endif
			++object_globals->active_garbage_object_count;
		}

		if (object->object.animation.interpolation_frame_count)
		{
			match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 2508, !TEST_FLAG(_object_mask_cannot_interpolate, object->object.type));
			if (++object->object.animation.interpolation_frame_index>=
				object->object.animation.interpolation_frame_count)
			{
				object->object.animation.interpolation_frame_count = 0;
			}
		}

#ifdef HALO_LINUX
		/* port: an elevator's riders carried by this tick's movement
		(OpenCE's 30, device_machines.h): where its node is before its
		update, and moved by how far it went once its nodes are recomputed */
		real_point3d elevator_before;
		boolean elevator_carry = header->type == _object_type_machine &&
			machine_elevator_carry_begin(object_index, &elevator_before);
		/* (port) a Halo 2 level's machine: its riders kept on the nodes
		they stand on (h2_machine_riders.c) */
		if (header->type == _object_type_machine)
		{
			extern void h2_machine_riders_begin(long machine_index);

			h2_machine_riders_begin(object_index);
		}
#endif
		OBJECT_STEP_BEGIN(_objects_phase_type); object_type_update(object_index); OBJECT_STEP_END();
#ifdef HALO_LINUX
		if (sleep_rule)
		{
			result |= h2_object_sleep_type_activity(object_index, header->type, &sleep_snapshot);
			result |= h2_object_sleep_object_activity(object_index);
		}
#endif
		if (object_definition->object.collision_model.index!=NONE)
		{
			OBJECT_STEP_BEGIN(_objects_phase_damage); object_damage_update(object_index); OBJECT_STEP_END();
		}

		OBJECT_STEP_BEGIN(_objects_phase_functions); object_type_export_function_values(object_index); OBJECT_STEP_END();

#ifdef HALO_LINUX
		/* (port) Halo 2 rebuilds the node matrices and bounding sphere only
		of objects woken this tick (0xb7060): an awake one that nothing moved
		- a weapon on its rack, a machine whose power is changing - keeps
		them (h2_object_sleep.c) */
		if (!TEST_FLAG(object->object.flags, _object_do_not_recompute_node_matrices_bit) &&
			(!sleep_rule || h2_object_sleep_woken(object_index)))
#else
		if (!TEST_FLAG(object->object.flags, _object_do_not_recompute_node_matrices_bit))
#endif
		{
#ifdef HALO_LINUX
			/* HALO_STATIC_SCENERY=1 (opt-in): a scenery object with no
			animation graph, parent or children has node matrices that are
			a function of its position, orientation, scale and flags alone;
			when none of those changed since they were last computed, the
			matrices are what they are already, and the (hundreds of) static
			props skip the recompute. Anything else recomputes as before. */
			static int static_scenery = -1;
			struct scenery_matrix_key { short identifier; short pad; unsigned long flags; real_point3d position; real_vector3d forward; real_vector3d up; real scale; };
			static struct scenery_matrix_key *keys;
			int skip = 0;

			if (static_scenery < 0)
			{
				const char *setting = getenv("HALO_STATIC_SCENERY");
				static_scenery = setting && atoi(setting) != 0;
				if (static_scenery)
					keys = (struct scenery_matrix_key *)calloc(HALO_PORT_MAXIMUM_OBJECTS_PER_MAP, sizeof(*keys));
			}
			if (static_scenery && keys && header->type == _object_type_scenery &&
				object->object.animation.animation_graph_index == NONE &&
				object->object.parent_object_index == NONE && object->object.first_child_object_index == NONE &&
				DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index) < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP)
			{
				struct scenery_matrix_key *key = &keys[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)];
				struct scenery_matrix_key now;

				memset(&now, 0, sizeof(now));
				now.identifier = DATUM_INDEX_TO_IDENTIFIER(object_index);
				now.flags = object->object.flags;
				now.position = object->object.position;
				now.forward = object->object.forward;
				now.up = object->object.up;
				now.scale = object->object.scale;
				if (memcmp(&now, key, sizeof(now)) == 0)
					skip = 1;
				else
					*key = now;
			}
			if (!skip)
			{
				object_compute_node_matrices(object_index);
			}
			if (elevator_carry)
				machine_elevator_carry_end(object_index, &elevator_before);
			if (header->type == _object_type_machine)
			{
				extern void ragdolls_props_swing_nodes_apply(long object_index);

				/* (ptick.h) the props world is one (ragdolls_props.c): a helper
				leaves a prop's swing to the serial run on the tick's thread */
				if (halo_ptick_speculating && halo_ptick_guard_on_helper(_ptick_abort_other, "props swing"))
					return FALSE;
				extern void h2_machine_riders_end(long machine_index);

				/* (a swinging prop's nodes where it is drawn: its collision
				with them, ragdolls_props.c; then its riders moved) */
				ragdolls_props_swing_nodes_apply(object_index);
				h2_machine_riders_end(object_index);
			}
#else
			object_compute_node_matrices(object_index);
#endif
		}

		OBJECT_STEP_BEGIN(_objects_phase_functions);
		object_compute_function_values(object_index);
		object_compute_change_colors(object_index);
		OBJECT_STEP_END();

		if (
			TEST_FLAG(object->object.flags, _object_dynamic_lighting_recompute_bit) &&
			(
				!TEST_FLAG(object->object.flags, _object_invisible_bit) ||
				object_definition_get(object->definition_index)->object.model.index==NONE
			)
		)
		{
#ifdef HALO_LINUX
			/* (port: left as they are at rest, above) */
			if (!objects_resting_lights_unchanged(object_index, header, object))
#endif
			{
			/* (port, ptick.h: a speculative run records each light's list half, object_lights.c) */
			OBJECT_STEP_BEGIN(_objects_phase_lights); object_connect_lights(object_index, TRUE, TRUE); OBJECT_STEP_END();
			}
		}

		// Update children (if we have any)
		if (object->object.first_child_object_index!=NONE)
		{
			result |= object_update(object->object.first_child_object_index);
		}

		if (object->object.parent_object_index!=NONE)
		{
			if (object->object.next_object_index!=NONE)
			{
				result |= object_update(object->object.next_object_index);
			}
		}

#ifdef HALO_LINUX
		if (!sleep_rule || h2_object_sleep_woken(object_index))
#endif
		{
		OBJECT_STEP_BEGIN(_objects_phase_nodes); object_postprocess_node_matrices(object_index); OBJECT_STEP_END();
		}
#ifdef HALO_LINUX
		HALO_OBJECTS_OBJECT_POP();
#endif
	}

	return result;
}

#ifdef HALO_LINUX
/* (port) a root asleep (Halo 2's object sleep, h2_object_sleep.c): its
object functions - this engine's time-driven periodic values, which Halo 2
exports on demand - and the change colours they scale are kept current,
for it and its children; nothing else of it changes while it sleeps */
static boolean objects_asleep_functions_update_recursive(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *definition = object_definition_get(object->definition_index);
	long child_index;
	boolean any = FALSE;

	if (definition->object.functions.count > 0)
	{
		object_compute_function_values(object_index);
		object_compute_change_colors(object_index);
		any = TRUE;
	}
	for (child_index = object->object.first_child_object_index; child_index != NONE;
		child_index = object_get(child_index)->object.next_object_index)
	{
		any |= objects_asleep_functions_update_recursive(child_index);
	}
	return any;
}

/* (perf/vita-native) A root asleep whose tree has no object function at all
(a crate, a rock, a weapon on the floor: nearly all of Cairo Station's ~280
roots asleep a tick) had its datum, its definition and its children read
every tick to find that out again - "loop: object" 1.6 ms a tick on the
Vita. Which roots those are is kept by slot, under the root's identifier:
a definition's function count is the map's, an object's definition is its
own for life, and its tree changes only through object_add_to_list and
object_remove_from_list, which forget the tree's root here
(objects_asleep_functions_forget). Forgotten whole when the game state is
replaced (halo_map_generation). The same functions are computed, for the
same objects. HALO_ASLEEP_FUNCTIONS_CACHE=0: every root walked, as before;
=2: walked too, and a root kept as having none that has one named in the log. */
static unsigned short *asleep_functions_none; /* by absolute index: the identifier of a root with none (0: not known) */
static unsigned long asleep_functions_map_generation;
static int asleep_functions_mode = -1;
static unsigned long asleep_functions_mode_seen;
unsigned long objects_asleep_functions_census[3]; /* kept, walked, mismatches */

static void objects_asleep_functions_forget(
	long object_index)
{
	if (asleep_functions_none)
	{
		long depth;

		/* (the tree's root: a parent's parent... - never deep; a loop in bad data ends) */
		for (depth = 0; depth < 16; depth++)
		{
			struct object_datum *object = object_try_and_get(object_index);

			if (!object || object->object.parent_object_index == NONE)
				break;
			object_index = object->object.parent_object_index;
		}
		if (DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index) < HALO_PORT_MAXIMUM_OBJECTS_PER_MAP)
			asleep_functions_none[DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index)] = 0;
	}
}

void objects_asleep_functions_update(
	long object_index)
{
	unsigned long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	unsigned short identifier = (unsigned short)DATUM_INDEX_TO_IDENTIFIER(object_index);

	/* (native_switch.h; the table is kept right while off too: the trees' changes forget their roots) */
	halo_native_switch("HALO_ASLEEP_FUNCTIONS_CACHE", &asleep_functions_mode, &asleep_functions_mode_seen);
	if (asleep_functions_mode && !asleep_functions_none)
	{
		asleep_functions_none = (unsigned short *)calloc(HALO_PORT_MAXIMUM_OBJECTS_PER_MAP, sizeof(*asleep_functions_none));
		asleep_functions_map_generation = halo_map_generation;
	}
	if (!asleep_functions_mode || !asleep_functions_none || absolute >= HALO_PORT_MAXIMUM_OBJECTS_PER_MAP ||
		!halo_epoch_mutator_alone_inline() || halo_ptick_speculating)
	{
		objects_asleep_functions_update_recursive(object_index);
		return;
	}
	if (asleep_functions_map_generation != halo_map_generation)
	{
		memset(asleep_functions_none, 0, HALO_PORT_MAXIMUM_OBJECTS_PER_MAP * sizeof(*asleep_functions_none));
		asleep_functions_map_generation = halo_map_generation;
	}
	{
		/* (HALO_ASLEEP_FUNCTIONS_LOG=1: the census every 100000 roots) */
		static int log_on = -1;

		if (log_on < 0)
			log_on = getenv("HALO_ASLEEP_FUNCTIONS_LOG") != NULL;
		if (log_on && (objects_asleep_functions_census[0] + objects_asleep_functions_census[1]) % 100000 == 99999)
			platform_log("asleep functions: %lu roots kept as having none, %lu walked, %lu mismatches",
				objects_asleep_functions_census[0], objects_asleep_functions_census[1], objects_asleep_functions_census[2]);
	}
	if (identifier && asleep_functions_none[absolute] == identifier)
	{
		objects_asleep_functions_census[0]++;
		if (asleep_functions_mode == 2 && objects_asleep_functions_update_recursive(object_index) &&
			objects_asleep_functions_census[2]++ < 8)
		{
			platform_log("asleep functions: root 0x%08lx (%s) kept as having none has one", (unsigned long)object_index,
				tag_get_name(object_get(object_index)->definition_index));
		}
		return;
	}
	objects_asleep_functions_census[1]++;
	if (!objects_asleep_functions_update_recursive(object_index))
		asleep_functions_none[absolute] = identifier;
}
#endif

void object_compute_node_matrices_recursive(
	long object_index)
{
	long child_index;
	struct object_datum *child_object;
	struct object_datum *object = object_get(object_index);
	
	object_compute_node_matrices(object_index);

	for (
		child_index = object->object.first_child_object_index;
		child_index!=NONE;
		child_index = child_object->object.next_object_index)
	{
		child_object = object_get(child_index);
		object_compute_node_matrices_recursive(child_index);
	}
	
	return;
}

long object_new_from_scenario(
	struct scenario_object_datum *scenario_object,
	struct tag_block *palette)
{
	struct object_placement_data placement_data;
	
	long result = NONE;

#ifdef HALO_LINUX
	/* port: a placement the mode layout's canvas takes away is not made
	(port/linux/game/forge_canvas.inc: Ark Editor's BLANK CANVAS; idle, one
	test, in any game without such a layout) */
	{
		extern boolean forge_canvas_placement_removed(struct scenario_object_datum const *placement);

		if (forge_canvas_placement_removed(scenario_object))
			return NONE;
	}
#endif

	/* port: a palette entry the scenario has (a map's index; retail's are
	all NONE or in range) */
	if (VALID_INDEX(scenario_object->palette_entry_index, palette->count) &&
		(
			!object_globals->initial_placement ||
			!TEST_FLAG(scenario_object->placement_flags, _scenario_object_placement_not_automatic_bit)
		))
	{
		if (scenario_object->name_index==NONE ||
			object_name_list_lookup(scenario_object->name_index)==NONE)
		{
			long definition_index = TAG_BLOCK_GET_ELEMENT(
				palette,
				scenario_object->palette_entry_index,
				struct scenario_object_palette_entry
			)->reference.index;

			if (definition_index!=NONE)
			{
				object_placement_data_new(&placement_data, definition_index, NONE);
				placement_data.position = scenario_object->position;
				vectors3d_from_euler_angles3d(
					&placement_data.forward,
					&placement_data.up,
					&scenario_object->rotation);
				placement_data.variant_number = scenario_object->variant_number;
				
				result = object_new(&placement_data);
				if (result!=NONE)
				{
					object_type_place(result, scenario_object);
					if (scenario_object->name_index!=NONE)
					{
						object_name_list_new(result, scenario_object->name_index);
					}
#ifdef HALO_LINUX
					/* port: (forge_canvas.inc) the placement's object, for the
					layout editor's list of the map's own things */
					{
						extern void forge_canvas_placement_made(struct scenario_object_datum const *placement, long object_index);

						forge_canvas_placement_made(scenario_object, result);
					}
#endif
				}
			}
		}
	}

	return result;
}

void object_attach_to_marker(
	long parent_object_index,
	char const *parent_marker_name,
	long child_object_index,
	char const *child_marker_name)
{
	struct object_marker parent_marker;
	struct object_marker child_marker;
	real_matrix4x3 inverted_matrix;

	struct object_datum *child_object = object_get(child_object_index);

#ifdef HALO_LINUX
	/* (ptick.h) as object_attach_to_node's: before the child's disconnect is deferred */
	if (HALO_PTICK_SPECULATING() && (!halo_ptick_in_tree(parent_object_index) || !halo_ptick_in_tree(child_object_index)))
		halo_ptick_guard(_ptick_abort_other, "attach other");
#endif
	object_get_marker_by_name(parent_object_index, parent_marker_name, &parent_marker, 1);
	object_get_marker_by_name(child_object_index, child_marker_name, &child_marker, 1);
	object_disconnect_from_map(child_object_index);
	
	if (child_marker_name && *child_marker_name)
	{
		object_align_marker_to_matrix(child_object, &child_marker, &parent_marker.matrix);
	}
	else
	{
		matrix4x3_inverse(&child_marker.node_matrix, &inverted_matrix);
		matrix4x3_transform_point(&inverted_matrix, &parent_marker.matrix.position, &child_object->object.position);
		matrix4x3_transform_normal(&inverted_matrix, &parent_marker.matrix.forward, &child_object->object.forward);
		matrix4x3_transform_normal(&inverted_matrix, &parent_marker.matrix.up, &child_object->object.up);
	}

	object_reconnect_to_map(child_object_index, NULL);
	object_attach_to_node(parent_object_index, child_object_index, parent_marker.node_index);

	return;
}

long object_new_by_name(
	short name_index)
{
	long placement_tag_block_element_size;
	struct scenario *scenario = global_scenario_get();


	struct scenario_object_name* name = TAG_BLOCK_GET_ELEMENT(
		&scenario->object_names,
		name_index,
		struct scenario_object_name);

	struct tag_block* datum;
	struct tag_block *palette;
	struct scenario_object_datum *object;

	/* port: a name that names no placement (one past the names, or whose
	type has no placements or whose placement is not there: a map's) makes
	no object, rather than one of whatever its fields read as */
	if (!VALID_INDEX(name_index, scenario->object_names.count) ||
		!VALID_INDEX(name->runtime_object_type, NUMBER_OF_OBJECT_TYPES) ||
		object_type_definition_get(name->runtime_object_type)->placement_tag_block_offset == NONE ||
		object_type_definition_get(name->runtime_object_type)->palette_tag_block_offset == NONE)
	{
		return NONE;
	}

	datum = scenario_get_object_type_scenario_datums(
		scenario,
		name->runtime_object_type,
		&placement_tag_block_element_size);
	if (!VALID_INDEX(name->runtime_scenario_datum_index, datum->count))
		return NONE;

	palette = scenario_get_object_type_scenario_palette(
		scenario,
		name->runtime_object_type);

	object = (struct scenario_object_datum *)tag_block_get_element_with_size(
			datum,
			name->runtime_scenario_datum_index,
			placement_tag_block_element_size);

#ifdef HALO_LINUX
	/* port: a Halo 2 level's gear made by a script turns from now
	(device_machines.h) */
	{
		long object_index = object_new_from_scenario(object, palette);

		machine_port_made_by_name(object_index);
		ragdolls_props_note_made_by_name(object_index);
		return object_index;
	}
#else
	return object_new_from_scenario(
		object,
		palette);
#endif
}

void objects_scripting_attach(
	long parent_object_index,
	char const *parent_marker_name,
	long child_object_index,
	char const *child_marker_name)
{
	if (parent_object_index!=NONE &&
		child_object_index !=NONE &&
		object_get(child_object_index)->object.parent_object_index==NONE)
	{
		network_coop_note_attach(parent_object_index, parent_marker_name, child_object_index, child_marker_name);
		object_attach_to_marker(parent_object_index, parent_marker_name, child_object_index, child_marker_name);
#ifdef HALO_LINUX
		/* port: a Halo 2 level's vehicle on another object: its position is
		its centre of mass's, its nodes drawn back from it, and the marker's
		place is its model's - the Pelican's Scorpion hung and was let go half
		a world unit low, through the road at Metropolis */
		{
			boolean h2_scripts_level(void);
			struct object_datum *child = object_get(child_object_index);

			if (h2_scripts_level_fast() && child->object.type == _object_type_vehicle && child->object.parent_object_index == parent_object_index)
			{
				struct object_definition *definition = object_definition_get(child->definition_index);

				if (definition->object.physics.index != NONE)
				{
					real_point3d const *com = &physics_definition_get(definition->object.physics.index)->center_of_mass;
					real_vector3d left;

					cross_product3d(&child->object.up, &child->object.forward, &left);
					child->object.position.x += child->object.forward.i * com->x + left.i * com->y + child->object.up.i * com->z;
					child->object.position.y += child->object.forward.j * com->x + left.j * com->y + child->object.up.j * com->z;
					child->object.position.z += child->object.forward.k * com->x + left.k * com->y + child->object.up.k * com->z;
				}
			}
		}
		/* port: a Halo 2 level's weapon or equipment put on a rack or
		another non-unit (01b's weapon racks) stays on its marker, as Halo
		2's do - the big racks' arms carry theirs out as the rack opens -,
		marked so a unit can take it off the rack (item_port_on_rack,
		players.c's pickup). Left free on the floor beneath, as before, the
		racks' weapons fell out of them (tester's report on insider.8) */
		{
			boolean h2_scripts_level(void);

			/* (not a gun at a trigger marker: the Scarab's, a hidden weapon the
			scripts fire, weapon_hold_trigger, that goes where it goes) */
			if (h2_scripts_level_fast() && TEST_FLAG(_object_mask_item, object_get(child_object_index)->object.type) &&
				!TEST_FLAG(_object_mask_unit, object_get(parent_object_index)->object.type) &&
				!(parent_marker_name && strstr(parent_marker_name, "trigger")) &&
				object_get(child_object_index)->object.parent_object_index == parent_object_index)
			{
				((struct item_datum *)object_get(child_object_index))->item.flags |= FLAG(_item_port_on_rack_bit);
			}
		}
#endif
	}

	return;
}

void object_delete_immediately(
	long object_index)
{
#ifdef HALO_LINUX
	if (!network_objects_may_delete(object_index))
		return;
#endif
	object_delete_initial_recursive(object_index, FALSE);
	OBJECT_STEP_BEGIN(_objects_phase_create);
	object_delete_recursive(object_index, FALSE);
	OBJECT_STEP_END();

	return;
}

#ifdef HALO_LINUX
/* the active garbage limits are per 16 players: a session of up to 128
keeps proportionally more garbage around, campaign and smaller games the
Xbox's amount */
static long active_garbage_limit(
	long limit_per_16_players)
{
	long player_count = player_data ? player_data->actual_count : 0;
	/* (perf/vita-preset-cuts) HALO_GARBAGE_SCALE, 1 (the Xbox's amounts) down to 0.2: the dead and dropped
	things kept while a player is near (bodies, spent weapons) are collected from this fraction of the
	Xbox's trigger and target on - 50 and 30 active - when no player sees them; a body in view stays */
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen;
	static real scale = 1.f;

	if (seen != halo_settings_generation + 1)
	{
		const char *setting = getenv("HALO_GARBAGE_SCALE");

		seen = halo_settings_generation + 1;
		scale = setting && *setting ? (real)atof(setting) : 1.f;
		if (scale < 0.2f || scale > 1.f)
			scale = 1.f;
	}
	return (long)(limit_per_16_players * scale * MAX(16, player_count) / 16);
}

/* port: whether a collection of active garbage may be tried
(GARBAGE_ACTIVE_RETRY_TICKS: in network co-op) */
static boolean objects_garbage_active_due(
	void)
{
	long now = game_time_get();

	if (!network_coop_active())
		return TRUE;
	if (garbage_active_retry_time != NONE && garbage_active_retry_time - now > GARBAGE_ACTIVE_RETRY_TICKS)
		garbage_active_retry_time = NONE;
	return garbage_active_retry_time == NONE || now >= garbage_active_retry_time;
}
#endif

void objects_garbage_collection(
	void)
{
	short garbage_collect_mode = NONE;

	if (object_globals->force_garbage_collection)
	{
		garbage_collect_mode = _garbage_collect_everything;
	}
	else if (memory_pool_get_contiguous_free_size(object_memory_pool)<=GARBAGE_LIMIT_FREE_MEMORY_CRITICAL)
	{
		memory_pool_compact(object_memory_pool);
		
		if (memory_pool_get_contiguous_free_size(object_memory_pool)<=GARBAGE_LIMIT_FREE_MEMORY_TRIGGER)
		{
			garbage_collect_mode = _garbage_collect_for_space;
		}
	}
	else
	{
		if (MAXIMUM_OBJECTS_PER_MAP-object_header_data->actual_count<=GARBAGE_LIMIT_FREE_OBJECTS_TRIGGER)
		{
			garbage_collect_mode = _garbage_collect_for_space;
		}
		else
		{
#ifdef HALO_LINUX
			if (object_globals->active_garbage_object_count>=active_garbage_limit(GARBAGE_LIMIT_ACTIVE_GARBAGE_TRIGGER) &&
				objects_garbage_active_due())
#else
			if (object_globals->active_garbage_object_count>=GARBAGE_LIMIT_ACTIVE_GARBAGE_TRIGGER)
#endif
			{
				garbage_collect_mode = _garbage_collect_active_objects;
			}
		}
	}
	
	if (garbage_collect_mode!=NONE)
	{
		long garbage_collect_mode_wide;
		short garbage_object_count = 0;
		short collected_count = 0;
		boolean should_collect = FALSE;

		{
			long garbage_object_indices[MAXIMUM_OBJECTS_PER_MAP];

			if (debug_object_garbage_collection)
			{
				console_printf(
					FALSE,
					"#%d objects using 0x%x bytes (0x%x contiguous free)",
					object_header_data->actual_count,
					OBJECT_MEMORY_POOL_SIZE - memory_pool_get_free_size(object_memory_pool),
					memory_pool_get_contiguous_free_size(object_memory_pool));
			}

			{
				long garbage_object_index;
				struct object_datum *object;

				for (
					garbage_object_index = object_globals->first_garbage_object_index;
					garbage_object_index!=NONE;
					garbage_object_index = object->object.next_garbage_object_index)
				{
					object = object_get(garbage_object_index);

					match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 4289, garbage_object_count<MAXIMUM_OBJECTS_PER_MAP);

					garbage_object_indices[garbage_object_count++] = garbage_object_index;
				}
			}

			garbage_collect_mode_wide = garbage_collect_mode;

			while (TRUE)
			{
				long object_index;
				struct object_header_datum *header;
				boolean garbage_collect;

				switch (garbage_collect_mode_wide)
				{
				case _garbage_collect_everything:
					should_collect = FALSE;
					break;
				case _garbage_collect_active_objects:
#ifdef HALO_LINUX
					should_collect = object_globals->active_garbage_object_count<=
						active_garbage_limit(GARBAGE_LIMIT_ACTIVE_GARBAGE_TARGET);
#else
					should_collect = object_globals->active_garbage_object_count<=GARBAGE_LIMIT_ACTIVE_GARBAGE_TARGET;
#endif
					break;
				case _garbage_collect_for_space:
					should_collect =
						memory_pool_get_free_size(object_memory_pool)>=GARBAGE_LIMIT_FREE_MEMORY_TRIGGER &&
						MAXIMUM_OBJECTS_PER_MAP-object_header_data->count>=GARBAGE_LIMIT_FREE_OBJECTS_TARGET;
					break;
				default:
					match_vassert("c:\\halo\\SOURCE\\objects\\objects.c", 4314, FALSE, NULL);
					break;
				}

				if (should_collect || garbage_object_count==0)
				{
					break;
				}


				object_index = garbage_object_indices[--garbage_object_count];
				header = object_header_get(object_index);
				garbage_collect = TRUE;

				if (garbage_collect_mode==_garbage_collect_active_objects)
				{
					garbage_collect = TEST_FLAG(header->flags, _object_header_active_bit);
				}

				if (object_visible_to_any_player(object_index))
				{
					garbage_collect = FALSE;
				}

				if (garbage_collect)
				{
					struct object_datum *garbage_object = object_get(object_index);

					if (TEST_FLAG(_object_mask_unit, garbage_object->object.type) &&
						!TEST_FLAG(garbage_object->object.damage_flags, _object_dead_bit))
					{
						error(
							_error_silent,
							"WARNING: garbage collecting a living unit (%s)",
							ai_debug_describe_actor(NONE, object_index, TRUE, temporary, NUMBEROF(temporary)));
					}


					if (TEST_FLAG(header->flags, _object_header_active_bit))
					{
						--object_globals->active_garbage_object_count;
					}

					object_set_garbage(object_index, FALSE);
					object_delete_immediately(object_index);
					collected_count++;
				}
			}

			}

		/* port: in network co-op, active garbage left above its target is
		tried again later, and nothing collected moves nothing to compact */
		if (garbage_collect_mode == _garbage_collect_active_objects)
			garbage_active_retry_time = should_collect ? NONE : game_time_get() + GARBAGE_ACTIVE_RETRY_TICKS;
		if (!network_coop_active() || collected_count > 0 ||
			garbage_collect_mode != _garbage_collect_active_objects)
			memory_pool_compact(object_memory_pool);
		
		if (debug_object_garbage_collection)
		{
			console_printf(
				FALSE,
				"compacted to #%d with 0x%x contiguous bytes free",
				object_header_data->actual_count,
				memory_pool_get_contiguous_free_size(object_memory_pool));
		}

		if (!should_collect)
		{
			char warningbuf[512];
#ifdef HALO_LINUX
			/* (port) the release procs keep their state here as structures:
			aligned as one */
			unsigned char release_proc_working_memory[4096] __attribute__((aligned(8)));
#else
			unsigned char release_proc_working_memory[4096];
#endif
			char released_resultbuf[512];
			const struct object_memory_release_function *current_release_procs = object_memory_release_procs;
			boolean v0 = FALSE;
			boolean garbage_collection_after_first_attempt = FALSE;
			boolean garbage_should_warn = object_globals->last_garbage_warn_time==NONE || object_globals->last_garbage_warn_time+150<game_time_get();
			boolean update_time = FALSE;

			while (TRUE)
			{
				boolean debug_garbage_collection = FALSE;
				boolean status_still_critical = FALSE;

				switch (garbage_collect_mode_wide)
				{
				case _garbage_collect_for_space:
				{
					long free_size = memory_pool_get_contiguous_free_size(object_memory_pool);
					long free_objects = MAXIMUM_OBJECTS_PER_MAP-object_header_data->count;
					boolean debug_slots_free = FALSE;

					if (free_size<=GARBAGE_LIMIT_FREE_MEMORY_CRITICAL/2)
					{
						status_still_critical = TRUE;
						debug_garbage_collection = TRUE;
					}
					else
					{
						if (free_objects<=GARBAGE_LIMIT_FREE_OBJECTS_CRITICAL)
						{
							status_still_critical = TRUE;
							debug_garbage_collection = TRUE;
							debug_slots_free = TRUE;
						}
						else
						{
							if (free_size<=GARBAGE_LIMIT_FREE_MEMORY_CRITICAL)
							{
								debug_garbage_collection = TRUE;
							}
							else
							{
								if (free_objects<=GARBAGE_LIMIT_FREE_OBJECTS_TRIGGER)
								{
									debug_garbage_collection = TRUE;
									debug_slots_free = TRUE;
								}
							}
						}
					}

					if (debug_slots_free)
					{
						sprintf(warningbuf, "%d slots free", free_objects);
					}
					else
					{
						sprintf(warningbuf, "%4.2f%% memory free", ((free_size * 100.f) / (real)OBJECT_MEMORY_POOL_SIZE));
					}
				}
					break;
				}

				/* (port: in network co-op as often as the warning, not every
				tick: a host kept critical by many enemies wrote it to
				debug.txt each tick) */
				if ((status_still_critical || garbage_collection_after_first_attempt) &&
					(garbage_should_warn || !network_coop_active()))
				{
					char tempbuffer[512];
					const char *status;
					
					if (garbage_collection_after_first_attempt)
					{
						status = status_still_critical ? "still " : "not ";
					}
					else
					{
						status = "";
					}

					sprintf(tempbuffer, "garbage collection %scritical (%s)", status, warningbuf);
					console_printf(FALSE, "%s", tempbuffer);
					error(_error_log, "%s", tempbuffer);
					update_time = TRUE;
				}
				else if (debug_garbage_collection && garbage_should_warn)
				{
					error(_error_silent, "garbage collection warning (%s)", warningbuf);
					update_time = TRUE;
				}

				if (status_still_critical)
				{
					if (current_release_procs->function)
					{
						boolean result = FALSE;

						while (current_release_procs->function && !result)
						{
							boolean more_to_release = FALSE;

							if (!v0 && current_release_procs->init_function)
							{
								current_release_procs->init_function(
									release_proc_working_memory,
									sizeof(release_proc_working_memory));
								v0 = TRUE;
							}

							result = current_release_procs->function(
								released_resultbuf,
								&more_to_release,
								release_proc_working_memory,
								sizeof(release_proc_working_memory));

							if (result)
							{
								char tempbuffer[512];

								sprintf(tempbuffer, "removing objects: %s", released_resultbuf);
								console_printf(FALSE, "%s", tempbuffer);
								error(_error_log, "%s", tempbuffer);
							}

							if (!more_to_release)
							{
								++current_release_procs;
								v0 = FALSE;
							}
						}

						if (!result)
						{
							break;
						}

						garbage_collection_after_first_attempt = TRUE;
						memory_pool_compact(object_memory_pool);
					}
					else
					{
						break;
					}
				}
				else
				{
					break;
				}
			}

			if (update_time)
			{
				object_globals->last_garbage_warn_time = game_time_get();
			}
		}
	}

	object_globals->force_garbage_collection = FALSE;

	return;
}



#ifdef HALO_LINUX
/* (port) HALO_FRAME_TIMING: the objects in the game by type with each frame
report (frame_timing.c), and the most there have been. A count that only
grows names what a game mode never cleans up (a Custom Edition match got
slower the longer it ran: 26 objects drawn a frame at first, 153 three
minutes on). Read from the main thread while the tick may run: the array's
slots stay where they are, so a count may be one off, nothing worse. */
void halo_objects_census_report(void)
{
	static const char *names[16] = { "biped", "vehicle", "weapon", "equipment", "garbage", "projectile", "scenery",
		"machine", "control", "light_fixture", "placeholder", "sound_scenery", "t12", "t13", "t14", "t15" };
	static long peak;
	long counts[16] = { 0 }, total = 0, index, type;
	char line[512];
	int n = 0;
	const unsigned char *slot;

	if (!object_header_data || !object_header_data->valid || !object_header_data->data)
		return;
	slot = (const unsigned char *)object_header_data->data;
	for (index = 0; index < object_header_data->maximum_count; index++, slot += object_header_data->size)
	{
		const struct object_header_datum *header = (const struct object_header_datum *)slot;

		if (header->identifier)
		{
			counts[header->type & 15]++;
			total++;
		}
	}
	if (total > peak)
		peak = total;
	for (type = 0; type < 16; type++)
		if (counts[type])
			n += snprintf(line + n, sizeof(line) - n, " %s %ld", names[type], counts[type]);
	platform_log("objects: %ld in the game (most %ld):%s", total, peak, line);
}
#endif

#ifdef HALO_LINUX
/* render_epoch.c: the object pool's integrity, checked at the joins */
int halo_objects_pool_check(const char *when)
{
	return object_memory_pool ? memory_pool_check(object_memory_pool, when) : 0;
}
#endif

#ifdef HALO_LINUX
/* HALO_SCENERY_UPDATE_DIVISOR=n (a Vita quality setting, "Scenery updates";
the Vita's default is a quarter): scenery, hundreds of static props that do
nothing but recompute node matrices and functions every tick, is updated
every nth tick, staggered by its index. The stagger counts the passes of
objects_update itself: it used to count the passes that updated the first
object slot, and once that object went inactive or away (a marine left
behind, as in a campaign save of a50 that is resumed), the count stopped,
so three props in four were never updated again (GitHub #10). Scenery with
something attached (children: needles, a plasma grenade, anything
object_attach_to_node puts on it) is updated every tick: a child is
updated only through its parent, and a needle stuck in a crate that is not
updated never detonates - and any projectile in the map makes
game_safe_to_save refuse, so a50's game_save_no_timeout waited for the
rest of the level and no checkpoint was taken after a resume. Scenery
with an animation graph is updated every tick as well: an update advances
its animation by one frame, so a skipped update played it at a quarter of
its speed - a50's escape cutscene animates the Covenant dropship as
scenery (scenery_animation_start), and it was still in the middle of the
hangar when the cameras looked for it at the bay (GitHub #20). */
static long objects_scenery_update_divisor = -1;
static unsigned long objects_scenery_update_pass;
static unsigned long objects_scenery_update_settings_seen;

/* (port) HALO_NET_REMOTE_LOD (network.remote_lod, the Vita's Multiplayer row
Unseen players): auto, the default, in a game of more than 16 players (the
owner, Oct 11 2026: only crossplay's PC games are that large); 1 always; 0
never. On a client
of a multiplayer game, another
machine's player's living biped, on foot, that the render has not drawn in
the last 4 frames and whose player is not firing, throwing, meleeing,
reloading, swapping, jumping or acting this tick, is updated every other
tick (its held weapon with it). Its place still follows the host's word
every tick (network_distributed.c moves it toward where the host has it);
what runs at half rate while it is out of view is its own movement between
the host's words, its animation, its footsteps and its weapon's upkeep. In
view, or doing any of those, it is updated every tick. A 24-player client:
-16% of its tick (24 players on Hang 'Em High, most remote players out of
view at any time). */
enum
{
	_objects_remote_lod_never,
	_objects_remote_lod_always,
	_objects_remote_lod_large_games,
};
/* (more players than this make a game large: crossplay_guard.h's 16) */
#define OBJECTS_REMOTE_LOD_LARGE_PLAYERS 16

static int objects_remote_lod_mode = -1;
static unsigned long objects_remote_lod_settings_seen;

/* the players in the game, counted once a tick */
static long objects_remote_lod_players(void)
{
	static long counted_tick = -1;
	static long count;

	if (counted_tick != (long)game_time_get())
	{
		struct data_iterator iterator;

		count = 0;
		data_iterator_new(&iterator, player_data);
		while (data_iterator_next(&iterator))
		{
			count++;
		}
		counted_tick = (long)game_time_get();
	}
	return count;
}

/* whether unseen remote players go at half rate now (said in the log when
that changes: the setting, or Auto's game passing 16 players) */
static boolean objects_remote_lod_active(void)
{
	static int reported = -1;
	boolean active = objects_remote_lod_mode == _objects_remote_lod_always ||
		(objects_remote_lod_mode == _objects_remote_lod_large_games &&
			objects_remote_lod_players() > OBJECTS_REMOTE_LOD_LARGE_PLAYERS);

	if (active != reported)
	{
		reported = active;
		error(_error_silent, "objects: unseen remote players at %s (%s, %ld players)", active ? "half rate" : "full rate",
			objects_remote_lod_mode == _objects_remote_lod_always ? "Reduced" : "Auto", objects_remote_lod_players());
	}
	return active;
}

static __attribute__((noinline)) void objects_remote_lod_refresh(void)
{
	extern volatile unsigned long halo_settings_generation;
	char const *setting = getenv("HALO_NET_REMOTE_LOD");

	objects_remote_lod_settings_seen = halo_settings_generation;
	objects_remote_lod_mode = !setting || !setting[0] || !strcmp(setting, "auto") ? _objects_remote_lod_large_games :
		atoi(setting) != 0 ? _objects_remote_lod_always : _objects_remote_lod_never;
}

static __attribute__((noinline)) boolean objects_remote_lod_skipped_biped(
	short absolute_index,
	struct object_header_datum const *header);

/* (perf/ce-floor-3) its first tests inline - the setting, a biped, the
tick's half - (every object's update asks: ~230 calls a tick in Halo CE's
b30 fight, each a call far away in the text); the rest, a biped's, the
function below, as before */
static __inline__ boolean objects_remote_lod_skipped(
	short absolute_index,
	struct object_header_datum const *header)
{
	extern volatile unsigned long halo_settings_generation;

	if (objects_remote_lod_mode < 0 || objects_remote_lod_settings_seen != halo_settings_generation)
		objects_remote_lod_refresh();
	if (objects_remote_lod_mode == _objects_remote_lod_never || header->type != _object_type_biped ||
		((absolute_index + game_time_get()) & 1) == 0)
	{
		return FALSE;
	}
	return objects_remote_lod_skipped_biped(absolute_index, header);
}

static __attribute__((noinline)) boolean objects_remote_lod_skipped_biped(
	short absolute_index,
	struct object_header_datum const *header)
{
	struct unit_datum const *unit;
	struct player_datum const *player;

	unit = (struct unit_datum const *)header->datum;
	if (unit->unit.player_index == NONE ||
		unit->object.parent_object_index != NONE ||
		TEST_FLAG(unit->object.damage_flags, _object_dead_bit) ||
		(unit->unit.control_flags & (FLAG(_unit_control_jump_bit) | FLAG(_unit_control_action_bit) |
			FLAG(_unit_control_use_equipment_bit) | FLAG(_unit_control_weapon_reload_bit) |
			FLAG(_unit_control_weapon_primary_trigger_bit) | FLAG(_unit_control_weapon_secondary_trigger_bit) |
			FLAG(_unit_control_throw_grenade_bit) | FLAG(_unit_control_swap_weapons_bit))) ||
		!network_game_distributed_client() || !game_engine_running() ||
		!objects_remote_lod_active())
	{
		return FALSE;
	}
	player = (struct player_datum const *)player_try_and_get(unit->unit.player_index);
	return player && player->local_player_index == NONE &&
		!object_drawn_within(DATUM_INDEX_NEW(absolute_index, header->identifier), 4);
}

/* (port, Halo 2 levels) whether a root object carries an always-active object
(one whose header's automatically-deactivate bit is clear: an AI actor's unit,
a scripted device) among its children: an AI-driven vehicle, a Phantom with
its pilot. Such a root is not deactivated outside the players' PVS - Halo 2
keeps its AI vehicles flying out of view (04a's dogfight Phantoms and Banshees
fly their paths offscreen; the FAST harness looped for ever when they froze).
HALO_H2_PVS_CHILDREN=0: the root alone decides, as CE's code reads */
static boolean object_has_always_active_child(
	long object_index)
{
	static int children_rule = -1;
	long child_index;

	if (children_rule < 0)
	{
		char const *knob = getenv("HALO_H2_PVS_CHILDREN");

		children_rule = !knob || atoi(knob) != 0;
	}
	if (!children_rule)
		return FALSE;
	for (child_index = object_get(object_index)->object.first_child_object_index;
		child_index != NONE;
		child_index = object_get(child_index)->object.next_object_index)
	{
		struct object_header_datum const *child_header = object_header_try_and_get(child_index);

		if (child_header && child_header->datum &&
			(!TEST_FLAG(child_header->flags, _object_header_automatically_deactivate_bit) ||
				object_has_always_active_child(child_index)))
		{
			return TRUE;
		}
	}
	return FALSE;
}

static boolean objects_scenery_update_skipped(
	short absolute_index,
	struct object_header_datum const *header)
{
	return objects_scenery_update_divisor > 1 && header->type == _object_type_scenery &&
		header->datum->object.first_child_object_index == NONE &&
		header->datum->object.animation.animation_graph_index == NONE &&
		(unsigned long)(absolute_index + objects_scenery_update_pass) % (unsigned long)objects_scenery_update_divisor != 0;
}
#endif

#ifdef HALO_LINUX
/* (port) HALO_TICK_PROFILE (the performance logging switch): an
objects_update of more than 50 ms is logged as "objects-hitch" with the
three objects whose updates took longest, each with the part of its time
spent waiting for the cache lock (the caches the render shares: a texture
it reads from a Custom Edition map file holds the lock throughout) and
reading map files itself (custom_edition_cache.c). On the Vita a hitch of
Extinction's tick (450-550 ms, every tick, as the player looked about) came
with 104 ms a frame of the tick's waits for the cache lock. Each object's
update is timed: two clock reads (~1.4 us on the Vita) per object updated,
with the switch on only. */
#define OBJECTS_HITCH_US 50000
#define OBJECTS_HITCH_SLOWEST 3
unsigned long long vita_host_time_us(void);
extern volatile unsigned long long halo_cache_lock_wait_us[2];
extern volatile unsigned long long halo_map_read_us[2];
extern volatile unsigned long long halo_cache_lock_tick_longest_us;
extern const char *volatile halo_cache_lock_tick_longest_site;
extern const char *volatile halo_cache_lock_tick_longest_holder;
struct objects_hitch_object
{
	long object_index;
	short type;
	unsigned long long us, lock_wait_us, read_us;
};
static int objects_hitch_on = -1;
static unsigned long long objects_hitch_started;
static unsigned long objects_hitch_updated;
static struct objects_hitch_object objects_hitch_slowest[OBJECTS_HITCH_SLOWEST];
/* (vehicles.c) a vehicle's kind, driver and rest, for the line */
int vehicle_hitch_describe(long vehicle_index, char *line, int size);

static void objects_hitch_begin(void)
{
	if (objects_hitch_on < 0)
	{
		const char *setting = getenv("HALO_TICK_PROFILE");

		objects_hitch_on = setting && atoi(setting) > 0;
	}
	if (objects_hitch_on)
	{
		csmemset(objects_hitch_slowest, 0, sizeof(objects_hitch_slowest));
		objects_hitch_updated = 0;
		halo_cache_lock_tick_longest_us = 0;
		objects_hitch_started = vita_host_time_us();
	}
}

/* (ptick.c) the loop's update as a plain function */
static int object_update_for_ptick(long object_index)
{
	return object_update(object_index);
}

/* (ptick.c) the loop's own test of a header slot, for the look-ahead: would
the loop update this root? (its conditions below, in their order; the two
loop-wide flags kept here for it) */
static boolean objects_update_dont_update_object, objects_update_sleep_rule;

static int objects_update_root_wanted(long absolute_index, long *object_index_out, short *type_out)
{
	struct object_header_datum *header;
	long object_index;

	if (absolute_index < 0 || absolute_index >= object_header_data->count)
		return 0;
	header = (struct object_header_datum *)((char *)object_header_data->data + object_header_data->size * absolute_index);
	if (!(header->identifier &&
		TEST_FLAG(header->flags, _object_header_active_bit) &&
		!TEST_FLAG(header->flags, _object_header_being_created_bit) &&
		OBJECT_HEADER_LIVE(header, absolute_index)))
		return 0;
	object_index = DATUM_INDEX_NEW(absolute_index, header->identifier);
	if (!header->datum || header->datum->object.parent_object_index != NONE)
		return 0;
	if (objects_update_dont_update_object &&
		!(TEST_FLAG(_object_mask_unit, header->type) && unit_get(object_index)->unit.player_index != NONE))
		return 0;
	if (objects_scenery_update_skipped((short)absolute_index, header) || objects_remote_lod_skipped((short)absolute_index, header))
		return 0;
	if (objects_update_sleep_rule && !h2_object_sleep_awake(object_index))
		return 0;
	*object_index_out = object_index;
	*type_out = header->type;
	return 1;
}

/* (perf/ce-floor, objects.h) the noted lookups, while the read log is on */
struct object_header_datum *object_header_get_noted(long index)
{
	HALO_PTICK_READ(index);
	return (struct object_header_datum *)datum_get(object_header_data, index);
}

struct object_header_datum *object_header_try_and_get_noted(long index)
{
	HALO_PTICK_READ(index);
	return (struct object_header_datum *)datum_try_and_get(object_header_data, index);
}

/* one object's update: its time, and the waits and reads in it */
static boolean objects_hitch_object_update(long object_index, short type)
{
	unsigned long long started, lock_wait, read, us;
	int slot;
	boolean active;
	extern int halo_ptick_loop_open;

	/* (perf/ce-floor) no HALO_PTICK in this loop (halo_ptick_objects_update_begin
	decided it from halo_ptick_mode() for the whole loop): the update alone, as
	1.1.3 ran it - no call to read the mode for every object */
	if (__builtin_expect(!halo_ptick_loop_open, 1) && !objects_hitch_on)
		return object_update(object_index);
	/* (port) HALO_PTICK=2: the root speculated at its serial point and kept
	when valid (ptick.h); otherwise the update as before */
	if (halo_ptick_mode() == 2)
	{
		int kept_result;

		if (halo_ptick_speculate_commit(object_index, type, object_update_for_ptick, &kept_result))
			active = (boolean)kept_result;
		else
		{
			active = object_update(object_index);
			halo_ptick_rerun_done(object_index, type);
		}
		/* the roots ahead of this one speculated (HALO_PTICK_LOOKAHEAD) */
		halo_ptick_lookahead(object_index, objects_update_root_wanted, object_update_for_ptick);
		return active;
	}
	/* (port) HALO_PTICK=1: the speculative DRY run before the update (ptick.h) */
	if (halo_ptick_mode() == 1)
	{
		halo_ptick_dry_run(object_index, type, object_update_for_ptick);
		started = vita_host_time_us();
		active = object_update(object_index);
		halo_ptick_dry_note_time(object_index, vita_host_time_us() - started);
		return active;
	}
	if (!objects_hitch_on)
		return object_update(object_index);
	lock_wait = halo_cache_lock_wait_us[1];
	read = halo_map_read_us[1];
	started = vita_host_time_us();
	active = object_update(object_index);
	us = vita_host_time_us() - started;
	objects_hitch_updated++;
	for (slot = 0; slot < OBJECTS_HITCH_SLOWEST; slot++)
	{
		if (us > objects_hitch_slowest[slot].us)
		{
			memmove(&objects_hitch_slowest[slot + 1], &objects_hitch_slowest[slot],
				(OBJECTS_HITCH_SLOWEST - 1 - slot) * sizeof(objects_hitch_slowest[0]));
			objects_hitch_slowest[slot].object_index = object_index;
			objects_hitch_slowest[slot].type = type;
			objects_hitch_slowest[slot].us = us;
			objects_hitch_slowest[slot].lock_wait_us = halo_cache_lock_wait_us[1] - lock_wait;
			objects_hitch_slowest[slot].read_us = halo_map_read_us[1] - read;
			break;
		}
	}
	return active;
}

static void objects_hitch_end(unsigned long long lock_wait_before, unsigned long long read_before)
{
	static const char *names[16] = { "biped", "vehicle", "weapon", "equipment", "garbage", "projectile", "scenery",
		"machine", "control", "light_fixture", "placeholder", "sound_scenery", "t12", "t13", "t14", "t15" };
	unsigned long long us;
	char line[1024];
	int length, slot;

	if (!objects_hitch_on)
		return;
	us = vita_host_time_us() - objects_hitch_started;
	if (us < OBJECTS_HITCH_US)
		return;
	length = snprintf(line, sizeof(line), "objects-hitch: objects_update %.1f ms, %lu objects updated, cache lock waits %.1f ms, "
		"map file reads %.1f ms; slowest:", us / 1000.0, objects_hitch_updated,
		(halo_cache_lock_wait_us[1] - lock_wait_before) / 1000.0, (halo_map_read_us[1] - read_before) / 1000.0);
	for (slot = 0; slot < OBJECTS_HITCH_SLOWEST && objects_hitch_slowest[slot].us; slot++)
	{
		struct objects_hitch_object *slowest = &objects_hitch_slowest[slot];
		struct object_datum *object = object_try_and_get(slowest->object_index);

		length += snprintf(line + length, sizeof(line) - length, " %s '%s' %.1f ms (lock %.1f, reads %.1f)",
			names[slowest->type & 15], object ? tag_get_name(object->definition_index) : "(deleted)",
			slowest->us / 1000.0, slowest->lock_wait_us / 1000.0, slowest->read_us / 1000.0);
		if (object && slowest->type == _object_type_vehicle && length < (int)sizeof(line))
			length += vehicle_hitch_describe(slowest->object_index, line + length, sizeof(line) - length);
		if (length >= (int)sizeof(line))
			break;
	}
	if (halo_cache_lock_tick_longest_us && length < (int)sizeof(line))
	{
		snprintf(line + length, sizeof(line) - length, "; longest lock wait %.1f ms in %s, behind %s",
			halo_cache_lock_tick_longest_us / 1000.0,
			halo_cache_lock_tick_longest_site ? halo_cache_lock_tick_longest_site : "?",
			halo_cache_lock_tick_longest_holder ? halo_cache_lock_tick_longest_holder : "?");
	}
	platform_log("%s", line);
}
#endif

#ifdef HALO_LINUX
static int objects_prefetch_lines;
#endif
void objects_update(
	void)
{
	static struct profile_section section = {"objects_update", NONE, TRUE};

	unsigned long *last_active_cluster_bits;
	unsigned long *active_cluster_bits;
	short cluster_count;
	short i;
	struct object_header_datum *object_header;

	boolean dont_update_object = ((game_time_get()&1)!=0) && game_players_are_double_speed();
#ifdef HALO_LINUX
	unsigned long long hitch_lock_wait = halo_cache_lock_wait_us[1], hitch_read = halo_map_read_us[1];
	/* (port) Halo 2's object sleep on a Halo 2 level (h2_object_sleep.c) */
	boolean objects_sleep_rule = h2_object_sleep_active();

	objects_hitch_begin();
	halo_objects_phases_begin();
	h2_object_sleep_census();
	{
		/* (Halo 2's effect play distances: this tick's view of the last
		frame's visible clusters, h2_play_distance.c) */
		extern void h2_play_distance_tick_begin(void);

		h2_play_distance_tick_begin();
	}
#endif

	profile_enter(section);

	object_globals->active_garbage_object_count = 0;
	
	last_active_cluster_bits = object_globals->last_active_cluster_bits;
	active_cluster_bits = object_globals->active_cluster_bits;
	cluster_count = global_structure_bsp_get()->clusters.count;

	memcpy(last_active_cluster_bits, active_cluster_bits, BIT_VECTOR_SIZE_IN_BYTES(cluster_count));
	memcpy(active_cluster_bits, players_get_combined_pvs(), BIT_VECTOR_SIZE_IN_BYTES(cluster_count));

	if (csmemcmp(last_active_cluster_bits, active_cluster_bits, BIT_VECTOR_SIZE_IN_BYTES(cluster_count)))
	{
		object_header = (struct object_header_datum *)object_header_data->data;
		for (i = 0; i<object_header_data->count; ++object_header)
		{
			if (OBJECT_HEADER_LIVE(object_header, i) &&
				TEST_FLAG(object_header->flags, _object_header_automatically_deactivate_bit) &&
				TEST_FLAG(object_header->flags, _object_header_connected_to_map_bit))
			{
				if (TEST_FLAG(object_header->flags, _object_header_active_bit))
				{
#ifdef HALO_LINUX
					/* port: a Halo 2 level's switch_bsp can leave an active object of the map in no cluster of the
					new BSP (08a: switch_bsp 1, the player teleported to e2_test - the mission's own test script): it
					is in no active cluster, deactivated (or deleted) as one outside them; the assert halted here, the
					real engine goes on */
					if (object_header->cluster_index == NONE && h2_scripts_level_fast())
					{
						if (!object_has_always_active_child(DATUM_INDEX_NEW(i, object_header->identifier)))
						{
							if (TEST_FLAG(object_header->datum->object.flags, _object_deleted_when_deactivated_bit))
								object_delete_initial_recursive(i, FALSE);
							else
								object_deactivate(i);
						}
					}
					else
#endif
					{
					match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 369, object_header->cluster_index!=NONE);
					if (!BIT_VECTOR_TEST_FLAG(active_cluster_bits, object_header->cluster_index) &&
						!object_has_always_active_child(DATUM_INDEX_NEW(i, object_header->identifier)))
					{
						if (TEST_FLAG(object_header->datum->object.flags, _object_deleted_when_deactivated_bit))
						{
							object_delete_initial_recursive(i, FALSE);
						}
						else
						{
							object_deactivate(i);
						}
					}
					}
				}
				else if (
					!TEST_FLAG(object_header->flags, _object_header_child_bit) &&
					object_header->cluster_index != NONE &&
					BIT_VECTOR_TEST_FLAG(active_cluster_bits, object_header->cluster_index)
				)
				{
					object_activate(i);
				}
			}

			++i;
		}

		structure_decals_update(
			last_active_cluster_bits,
			active_cluster_bits,
			cluster_count);
	}

#ifdef HALO_LINUX
	{
		extern volatile unsigned long halo_settings_generation;

		if (objects_scenery_update_divisor < 0 || objects_scenery_update_settings_seen != halo_settings_generation)
		{
			const char *setting = getenv("HALO_SCENERY_UPDATE_DIVISOR");

			objects_scenery_update_settings_seen = halo_settings_generation;
			objects_scenery_update_divisor = setting ? atoi(setting) : 1;
			if (objects_scenery_update_divisor < 1)
				objects_scenery_update_divisor = 1;
		}
		objects_scenery_update_pass++;
		{
			static unsigned long prefetch_seen = (unsigned long)-1;

			if (prefetch_seen != halo_settings_generation)
			{
				const char *setting = getenv("HALO_PB_PREFETCH");

				prefetch_seen = halo_settings_generation;
				objects_prefetch_lines = setting ? atoi(setting) : 0;
				if (objects_prefetch_lines > 64)
					objects_prefetch_lines = 64;
			}
		}
	}
#endif
#ifdef HALO_LINUX
	/* (HALO_PVS_LOG=1) the activation's census every 300 ticks: the clusters
	the players' PVS holds, the objects in the game and those active (the
	roots this loop updates; a child goes with its root) */
	{
		static int pvs_log_enabled = -1;
		static unsigned long pvs_log_ticks, pvs_log_objects, pvs_log_active, pvs_log_clusters;

		if (pvs_log_enabled < 0)
			pvs_log_enabled = getenv("HALO_PVS_LOG") != NULL;
		if (pvs_log_enabled)
		{
			struct object_header_datum const *h = (struct object_header_datum const *)object_header_data->data;
			short c;

			for (i = 0; i < object_header_data->count; i++, h++)
			{
				if (h->identifier)
				{
					pvs_log_objects++;
					if (TEST_FLAG(h->flags, _object_header_active_bit))
						pvs_log_active++;
				}
			}
			for (c = 0; c < cluster_count; c++)
				pvs_log_clusters += BIT_VECTOR_TEST_FLAG(active_cluster_bits, c) ? 1 : 0;
			if (++pvs_log_ticks == 300)
			{
				platform_log("pvs census (300 ticks, tick %ld): clusters active %.1f of %d, objects %.1f, active %.1f",
					game_time_get(), pvs_log_clusters / 300.0, cluster_count, pvs_log_objects / 300.0, pvs_log_active / 300.0);
				pvs_log_ticks = pvs_log_objects = pvs_log_active = pvs_log_clusters = 0;
			}
		}
	}
	/* (port, ptick.h) the parallel tick's loop state for this tick; the
	look-ahead waits where Halo 2's object sleep brackets each update */
	objects_update_dont_update_object = dont_update_object;
	objects_update_sleep_rule = objects_sleep_rule;
	halo_ptick_objects_update_begin(!objects_sleep_rule, objects_update_root_wanted, object_update_for_ptick);
#endif
	object_header = (struct object_header_datum *)object_header_data->data;
	for (i = 0; i<object_header_data->count; ++object_header)
	{
#ifdef HALO_LINUX
		/* (port, ptick.h) a root speculated ahead is taken as the loop would
		have found it then: its own run may have deactivated it */
		{
			long pending_index;
			short pending_type;

			if (halo_ptick_lookahead_on && halo_ptick_pending_root(i, &pending_index, &pending_type))
			{
				/* (Halo 2's object sleep: begin ran at the speculation; a rerun
				does it again inside; the decision at this, its serial point) */
				if (objects_sleep_rule)
				{
					boolean pending_active = objects_hitch_object_update(pending_index, pending_type);

					h2_object_sleep_end(pending_index, pending_active);
				}
				else
					objects_hitch_object_update(pending_index, pending_type);
				++i;
				continue;
			}
		}
		/* (port) the header's own flags before the liveness test, which asks
		the render epoch about the slot (a call for every object in the game,
		twice a tick): the same objects pass, in the same order */
		if (object_header->identifier &&
			TEST_FLAG(object_header->flags, _object_header_active_bit) &&
			!TEST_FLAG(object_header->flags, _object_header_being_created_bit) &&
			OBJECT_HEADER_LIVE(object_header, i))
#else
		if (OBJECT_HEADER_LIVE(object_header, i))
#endif
		{
#ifdef HALO_LINUX
			/* (perf/vita-data-layout probe, HALO_PB_PREFETCH=n lines, default 0
			off) the next active root's record asked for while this one updates:
			a hint, nothing read or written */
			if (objects_prefetch_lines > 0)
			{
				struct object_header_datum const *ahead = object_header + 1;
				short j;

				for (j = i + 1; j < object_header_data->count && j < i + 64; j++, ahead++)
				{
					if (ahead->identifier && TEST_FLAG(ahead->flags, _object_header_active_bit) && ahead->datum)
					{
						int line;

						for (line = 0; line < objects_prefetch_lines; line++)
							__builtin_prefetch((char const *)ahead->datum + 32 * line);
						break;
					}
				}
			}
#endif
#ifndef HALO_LINUX
			if (TEST_FLAG(object_header->flags, _object_header_active_bit) &&
				!TEST_FLAG(object_header->flags, _object_header_being_created_bit))
#endif
			{
				long object_index = DATUM_INDEX_NEW(i, object_header->identifier);
				match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 416, object_get(object_index)->object.parent_object_index==NONE);
				match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 417, object_get(object_index)->object.next_object_index==NONE);
			
				if (!dont_update_object ||
					TEST_FLAG(_object_mask_unit, object_header->type) &&
					unit_get(object_index)->unit.player_index!=NONE)
				{
	#ifdef HALO_LINUX
				/* (the scenery divisor: above objects_update) */
				if (!objects_scenery_update_skipped(i, object_header) &&
					!objects_remote_lod_skipped(i, object_header))
				{
					/* (port) Halo 2's object sleep (h2_object_sleep.c): a root
					asleep is left alone - its garbage still counted, as an
					active garbage object -; an awake one's activity decides */
					if (objects_sleep_rule)
					{
						if (h2_object_sleep_awake(object_index))
						{
							boolean active;

							h2_object_sleep_begin(object_index);
							active = objects_hitch_object_update(object_index, object_header->type);
							h2_object_sleep_end(object_index, active);
						}
						else
						{
							h2_object_sleep_note_asleep(object_index, object_header->type);
							if (TEST_FLAG(object_header->datum->object.flags, _object_garbage_bit))
								++object_globals->active_garbage_object_count;
							objects_asleep_functions_update(object_index);
						}
					}
					else
						objects_hitch_object_update(object_index, object_header->type);
				}
#else
				object_update(object_index);
#endif
				}
			}
		}
		++i;
	}
#ifdef HALO_LINUX
	/* (port, ptick.h) the look-ahead window closed and the helpers' phase
	ended HERE, before the pass below updates the roots created this tick,
	deletes and collects garbage: those relink objects serially, and a
	pending speculation's snapshot restored after them put an old cluster
	reference head back over references they had freed (a50's first tick) */
	halo_ptick_objects_update_end();
#endif

	object_header = (struct object_header_datum *)object_header_data->data;
	for (i = 0; i<object_header_data->count; ++object_header)
	{
#ifdef HALO_LINUX
		/* (port) a header with none of the three flags below has nothing
		done to it here (its "do not update" flag is clear already): the
		liveness test is asked only of the others */
		if (object_header->identifier &&
			(object_header->flags & (FLAG(_object_header_do_not_update_bit) |
				FLAG(_object_header_being_created_bit) | FLAG(_object_header_being_deleted_bit))) &&
			OBJECT_HEADER_LIVE(object_header, i))
#else
		if (OBJECT_HEADER_LIVE(object_header, i))
#endif
		{
			SET_FLAG(object_header->flags, _object_header_do_not_update_bit, FALSE);

			if (TEST_FLAG(object_header->flags, _object_header_being_created_bit))
			{
				SET_FLAG(
					object_header->flags,
					_object_header_being_created_bit,
					FALSE);
				object_update(DATUM_INDEX_NEW(i, object_header->identifier));
			}

			if (TEST_FLAG(object_header->flags, _object_header_being_deleted_bit))
			{
				OBJECT_STEP_BEGIN(_objects_phase_create);
				object_delete_recursive(DATUM_INDEX_NEW(i, object_header->identifier), FALSE);
				OBJECT_STEP_END();
			}
		}
		++i;
	}

	OBJECT_STEP_BEGIN(_objects_phase_create);
	objects_garbage_collection();
	OBJECT_STEP_END();

	profile_exit(section);
#ifdef HALO_LINUX
	halo_objects_phases_end();
	objects_hitch_end(hitch_lock_wait, hitch_read);
#endif

	return;
}

boolean debug_objects_bounding_spheres = TRUE;
boolean debug_objects_collision_models = TRUE;

void objects_memory_compact(
	void)
{
	objects_garbage_collection();
	memory_pool_compact(object_memory_pool);
	return;
}

/* ---------- private code */

static void object_connect_lights(
	long object_index,
	boolean disconnect,
	boolean reconnect)
{
	struct object_datum *object = object_get(object_index);

	if (TEST_FLAG(object->object.flags, _object_has_attached_lights_bit))
	{
		short i;
		struct object_definition *object_definition = object_definition_get(object->definition_index);
		
		/* port: the attachments attachments_new made (a map's count) */
		for (i =0; i<MIN(object_definition->object.attachments.count, MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT); ++i)
		{
			if (!object->object.attachment_types[i] && object->object.attachment_indices[i]!=NONE)
			{
#ifdef HALO_LINUX
				/* (port: a dark light left off the map, object_lights.c) */
				light_attached_reconnect(object->object.attachment_indices[i], disconnect, reconnect);
#else
				if (disconnect)
				{
					light_disconnect_from_map(object->object.attachment_indices[i]);
				}
				if (reconnect)
				{
					light_reconnect_to_map(object->object.attachment_indices[i]);
				}
#endif
			}
		}
	}

	return;
}

static void object_name_list_allocate(
	void)
{
	object_name_list = (long*)game_state_malloc("object name list", NULL, MAXIMUM_OBJECT_NAMES_PER_SCENARIO * sizeof(*object_name_list));
	match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 4072, object_name_list);

	return;
}

static void object_name_list_free(
	void)
{
	// Bungie never free'd this properly

	return;
}

static void object_name_list_clear(
	void)
{
	memset(object_name_list, NONE, MAXIMUM_OBJECT_NAMES_PER_SCENARIO * sizeof(*object_name_list));

	return;
}

static void object_name_list_new(
	long object_index,
	short name_index)
{
	struct object_datum *object = object_get(object_index);

	match_assert(
		"c:\\halo\\SOURCE\\objects\\objects.c",
		4099,
		name_index>=0 && name_index<MAXIMUM_OBJECT_NAMES_PER_SCENARIO);

	/* port: only a name the scenario has and the name list holds (a map's
	index; the lookup gave NONE for any other, so it came here; retail's
	are below 448) */
	if (!VALID_INDEX(name_index, MIN(global_scenario_get()->object_names.count, MAXIMUM_OBJECT_NAMES_PER_SCENARIO)))
	{
		static boolean name_index_reported = FALSE;

		if (!name_index_reported)
		{
			name_index_reported = TRUE;
			error(
				_error_silent,
				"### ERROR %s was placed with name #%d, which the scenario doesn't have; it is left unnamed",
				tag_get_name(object->definition_index),
				name_index);
		}
	}
	else if (object_name_list[name_index]==NONE)
	{
		object_name_list[name_index] = object_index;
		object->object.name_index = name_index;
	}
	else
	{
		error(
			_error_silent,
			"an object with the name '%s' already exists!", 
			TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->object_names, name_index, struct scenario_object_name)->name);
	}

	return;
}

static void object_name_list_delete(
	long object_index)
{
	struct object_datum *object = object_get(object_index);

	if (object->object.name_index!=NONE)
	{
		short i;
		struct scenario *scenario = global_scenario_get();
		object->object.name_index = NONE;

		/* port: no more than the name list holds (a map's count, which a short
		counter would never reach; retail has up to 448) */
		for (i =0; i<MIN(scenario->object_names.count, MAXIMUM_OBJECT_NAMES_PER_SCENARIO); ++i)
		{
			if (object_name_list[i]==object_index)
			{
				object_name_list[i] = NONE;
			}
		}
	}

	return;
}

static long object_name_list_lookup(
	short name_index)
{
	return VALID_INDEX(name_index, MAXIMUM_OBJECT_NAMES_PER_SCENARIO) ? object_name_list[name_index] : NONE;
}

static long recursive_object_adder(
	long object_index,
	boolean(*add_object_function)(long, void *),
	void *custom_data,
	long object_count,
	long maximum_count,
	long *object_indices)
{
	struct object_datum *object = object_get(object_index);
	
	if (object_count<maximum_count)
	{
		if (!add_object_function || add_object_function(object_index, custom_data))
		{
			object_indices[object_count++] = object_index;
		}
		
		if (object->object.first_child_object_index!=NONE)
		{
			object_count = recursive_object_adder(
				object->object.first_child_object_index,
				add_object_function,
				custom_data,
				object_count,
				maximum_count,
				object_indices);
		}

		if (object->object.next_object_index!=NONE)
		{
			object_count = recursive_object_adder(
				object->object.next_object_index,
				add_object_function,
				custom_data,
				object_count,
				maximum_count,
				object_indices);
		}
	}

	return object_count;
}

static long sort_dumps(
	struct dump_datum const *dump1,
	struct dump_datum const *dump2)
{
	long result;
	if (dump1->total_size < dump2->total_size)
	{
		result = 1;
	}
	else if (dump1->total_size <= dump2->total_size)
	{
		result = 0;
	}
	else
	{
		result = -1;
	}

	return result;
}

static void object_add_to_dump(
	long object_index,
	struct dump_datum *dump)
{
	long parent_index;
	struct object_datum *parent;
	struct object_header_datum *header = object_header_get(object_index);
	struct object_datum *object = object_get(object_index);


	if (header->data_size>dump->maximum_size)
	{
		dump->maximum_size = header->data_size;
	}

	dump->total_size+= header->data_size;
	dump->count++;

	if (TEST_FLAG(header->flags, _object_header_active_bit))
	{
		dump->active_count++;
	}

	if (TEST_FLAG(object->object.flags, _object_garbage_bit))
	{
		dump->garbage_count++;
	}

	if (TEST_FLAG(object->object.damage_flags, _object_dead_bit))
	{
		dump->dead_count++;
	}

	if (TEST_FLAG(object->object.flags, _object_at_rest_bit))
	{
		dump->at_rest_count++;
	}

	parent_index = object_get_ultimate_parent(object_index);
	parent = object_get(parent_index);
	if (TEST_FLAG(parent->object.flags, _object_outside_of_map_bit) || parent->object.location.cluster_index==NONE)
	{
		dump->outside_map_count++;
	}
	return;
}

static void object_dump_write(
	FILE *stream,
	struct dump_datum *dump)
{
	const char *name = "unknown";
	if (dump->definition_index!=NONE)
	{
		name = tag_get_name(dump->definition_index);
	}
	else
	{
		if (dump->object_type!=NONE)
		{
			name = object_type_get_name(dump->object_type);
		}
	}

	fprintf(
		stream,
		"% 6d (% 6d) [% 7d/% 7d/% 7d/% 7d] % 7d % 7d %s\r\n",
		dump->count,
		dump->active_count,
		dump->garbage_count,
		dump->dead_count,
		dump->outside_map_count,
		dump->at_rest_count,
		dump->maximum_size,
		dump->total_size,
		name);

	return;
}

static short object_find_region_permutations_available_with_variant(
	struct model_region *region,
	short variant_number,
	short *available_indices)
{
	short i;
	short result = 0;

	/* port: no more permutations than a region has room for, and the caller's
	available_indices holds (a map's count) */
	for (i = 0; i<MIN(region->permutations.count, MAXIMUM_PERMUTATIONS_PER_MODEL_REGION); i++)
	{
		struct model_region_permutation* permutation = TAG_BLOCK_GET_ELEMENT(
			&region->permutations,
			i,
			struct model_region_permutation);
		if (!TEST_FLAG(permutation->flags, _model_region_permutation_cannot_be_chosen_randomly_bit))
		{
			if (permutation->variant_number==variant_number ||
				variant_number==NONE && permutation->variant_number< 100)
			{
				available_indices[result++] = i;
			}
		}
	}

	return result;
}

static boolean object_select_random_region_permutations_by_variant(
	long object_index,
	struct model *model,
	short variant_number)
{
	short available_permutation_indices[32];
	short region_index;

	struct object_datum *object = object_get(object_index);
	boolean result = TRUE;

	/* port: no more regions than the object's region_permutations holds (a
	map's count; past them are the change colors and the node blocks; retail
	has up to 8) */
	for (region_index =0; region_index<MIN(model->regions.count, OBJECT_REGIONS_WITH_STATE); region_index++)
	{
		struct model_region *region = TAG_BLOCK_GET_ELEMENT(&model->regions, region_index, struct model_region);
		short permutation_index = object_find_region_permutations_available_with_variant(region, variant_number, available_permutation_indices);
		
		if (permutation_index==0 && variant_number!=NONE)
		{
			permutation_index = object_find_region_permutations_available_with_variant(region, 0, available_permutation_indices);
		}

		if (!permutation_index)
		{
			object_region_permutation_set(object_index, region_index, 0);
			result = FALSE;
		}
		else
		{
			short permutation_num = permutation_index==1 ? 0 : random_range(0, permutation_index);
			object_region_permutation_set(object_index, region_index, (byte)available_permutation_indices[permutation_num]);
		}
	}

	return result;
}

static short object_determine_variant_number(
	long object_index,
	struct model *model)
{
	short region_index;

	struct object_datum *object = object_get(object_index);
	short result = 0;

	/* port: the regions object_select_random_region_permutations_by_variant
	chose for (a map's count) */
	for (region_index =0; region_index<MIN(model->regions.count, MAXIMUM_REGIONS_PER_OBJECT)&& !result; region_index++)
	{
		struct model_region* region = TAG_BLOCK_GET_ELEMENT(&model->regions, region_index, struct model_region);
		if (object->object.region_permutations[region_index] < region->permutations.count)
		{
			result = TAG_BLOCK_GET_ELEMENT(
				&region->permutations,
				object->object.region_permutations[region_index],
				struct model_region_permutation
			)->variant_number;
		}
	}

	return result;
}

static void object_choose_random_region_permutations(long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (object_definition->object.model.index!=NONE)
	{
		struct model* model = model_definition_get(object_definition->object.model.index);
#ifdef HALO_LINUX
		short placed_variant_number = object->object.variant_number;
#endif
		if (object->object.variant_number <= 0 ||
			!object_select_random_region_permutations_by_variant(object_index, model, object->object.variant_number))
		{
			object_select_random_region_permutations_by_variant(object_index, model, NONE);
			object->object.variant_number = object_determine_variant_number(object_index, model);
			if (object->object.variant_number > 0)
			{
				object_select_random_region_permutations_by_variant(object_index, model, object->object.variant_number);
			}
		}
#ifdef HALO_LINUX
		/* port: a Halo 2 campaign character's model variant
		(port/linux/game/h2_ai.c) */
		{
			extern void h2_ai_object_variant(long object_index, short variant_number);

			h2_ai_object_variant(object_index, placed_variant_number);
		}
#endif
	}

	return;
}

static void object_add_to_list(
	long *first_object_reference,
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	object->object.next_object_index = *first_object_reference;
	*first_object_reference = object_index;

	return;
}

static void object_remove_from_list(
	long *first_object_reference,
	long object_index)
{
	while (*first_object_reference!=NONE)
	{
		struct object_datum *object = object_get(*first_object_reference);

		if (*first_object_reference==object_index)
		{
			*first_object_reference = object->object.next_object_index;
			object->object.next_object_index = NONE;
			break;
		}

		first_object_reference = &object->object.next_object_index;

		match_assert("c:\\halo\\SOURCE\\objects\\objects.c", 3179, *first_object_reference!=NONE);
	}
	
	return;
}

static void attachments_delete(
	long object_index)
{
	short attachment_index;
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	/* port: the attachments attachments_new made (a map's count) */
	for (attachment_index =0; attachment_index<MIN(object_definition->object.attachments.count, MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT); ++attachment_index)
	{
		if (object->object.attachment_types[attachment_index]!=NONE &&
			object->object.attachment_indices[attachment_index]!=NONE)
		{
			switch (object->object.attachment_types[attachment_index])
			{
			case _object_attachment_type_light:
				light_delete(object->object.attachment_indices[attachment_index]);
				break;
			case _object_attachment_type_looping_sound:
				game_looping_sound_delete(object->object.attachment_indices[attachment_index]);
				break;
			case _object_attachment_type_effect:
				effect_delete(object->object.attachment_indices[attachment_index]);
				break;
			case _object_attachment_type_contrail:
				object_compute_node_matrices(object_index);
				contrail_owner_collision(object->object.attachment_indices[attachment_index], TRUE, 0.f);
				break;
			case _object_attachment_type_particle_system:
				particle_system_orphan(object->object.attachment_indices[attachment_index]);
				break;
			default:
				break;
			}
		}
	}

	return;
}

/* port: a map's object definition with a bad count, index or type, reported
once (most of these are read every tick) */
static void object_definition_data_error(
	long definition_index,
	char const *problem)
{
	if (model_data_report_once(object_definition_get(definition_index)))
	{
		error(
			_error_silent,
			"### ERROR %s has a bad %s",
			tag_get_name(definition_index),
			problem);
	}

	return;
}

/* port: a map's model with a bad node list, reported once (the matrices are
built every tick) */
static void object_model_nodes_error(
	long model_index,
	struct model const *model)
{
	if (model_data_report_once(model))
	{
		error(
			_error_silent,
			"### ERROR model %s has a bad node list; its bad links are skipped",
			tag_get_name(model_index));
	}

	return;
}

static void object_create_attachments(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	widgets_new(object_index);
	attachments_new(object_index);

	return;
}

static void object_delete_attachments(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	object_type_definition_get(object->object.type);
	widgets_delete(object_index);
	attachments_delete(object_index);

	return;
}

static void object_delete_recursive(
	long object_index,
	boolean delete_siblings)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (TEST_FLAG(object->object.flags, _object_garbage_bit))
	{
		object_set_garbage(object_index, FALSE);
	}

	object_deleted_procs_call(object_index);
	if (object->object.first_child_object_index!=NONE)
	{
		object_delete_recursive(object->object.first_child_object_index, TRUE);
	}

	if (delete_siblings && object->object.next_object_index!=NONE)
	{
		object_delete_recursive(object->object.next_object_index, TRUE);
	}

	object_deactivate(object_index);
	object_delete_attachments(object_index);

	if (TEST_FLAG(object->object.flags, _object_connected_to_map_bit))
	{
		object_disconnect_from_map(object_index);
	}
	
	object_type_delete(object_index);
	object_header_delete(object_header_data, object_index);

	return;
}

static void object_compute_function_values(
	long object_index)
{
	short function_index;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);
	real huh = (57 * DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index) + game_time_get()) * 0.033333335f;
	/* port: no more functions than the object holds values for (a map's count;
	past them are the attachments and the node blocks; retail has up to 4) */
	short function_count = (short)MIN(object_definition->object.functions.count, NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS);

	if (object_definition->object.functions.count>NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS)
	{
		object_definition_data_error(object->definition_index, "function count; only the first 4 are computed");
	}

	for (function_index = 0; function_index<function_count; ++function_index)
	{
		real value;
		real output;

		struct object_function_definition* function = TAG_BLOCK_GET_ELEMENT(
			&object_definition->object.functions,
			function_index,
			struct object_function_definition);
		boolean function_is_active = TRUE;
		real period = function->runtime_one_over_period;

		if (function->scale_period_by_function_index)
		{
			real function_value = OBJECT_INCOMING_FUNCTION_GET_VALUE(object, function->scale_period_by_function_index);
			if (function_value>0.f)
			{
				period = period/function_value;
			}
		}

		value = periodic_function_evaluate(function->function_type, huh*period);

		if (function->scale_function_by_function_index)
		{
			value*= OBJECT_INCOMING_FUNCTION_GET_VALUE(object, function->scale_function_by_function_index);
		}

		if (TEST_FLAG(function->flags, _object_function_invert_function_bit))
		{
			value = 1.f-value;
		}

		if (function->wobble_magnitude!=0.f)
		{
			real val = periodic_function_evaluate(function->wobble_function_type, huh*function->wobble_period);
			value+= (2.f*function->wobble_magnitude * (val-0.5f));
		}

		if (function->square_wave_threshold!=0.f)
		{
			value = value>function->square_wave_threshold ? 1.f : 0.f ;
		}

		if (function->step_count>1)
		{
			real floor_value = floor(function->step_count*value);
			value = floor_value*function->runtime_reciprocal_step_count;
		}

		if (function->runtime_reciprocal_sawtooth_count>0.f)
		{
			value = fmod(value, function->runtime_reciprocal_sawtooth_count);
		}

		if (function->add_function_index)
		{
			value+= OBJECT_INCOMING_FUNCTION_GET_VALUE(object, function->add_function_index);
			value = MIN(value, 1.f);
		}

		if (function->scale_result_by_function_index)
		{
			value*= OBJECT_INCOMING_FUNCTION_GET_VALUE(object, function->scale_result_by_function_index);
		}

		output = transition_function_evaluate(function->map_result_to_transition_function, value);

		if (function->scale_by>0.f)
		{
			output*= function->scale_by;
		}

		if (function->bounds_mode==_object_function_scale_to_fit_bounds)
		{
			output*= (function->upper_bound-function->lower_bound);
			output+= function->lower_bound;

			if (function->lower_bound+_real_epsilon>=output)
			{
				function_is_active = TEST_FLAG(function->flags, _object_function_does_not_deactivate_below_lower_bound_bit);
			}
		}
		else
		{
			if (function->lower_bound+_real_epsilon>=output)
			{
				output = function->lower_bound;
				function_is_active = TEST_FLAG(function->flags, _object_function_does_not_deactivate_below_lower_bound_bit);
			}

			if (output>function->upper_bound)
			{
				output = function->upper_bound;
			}

			if (function->bounds_mode==_object_function_clip_to_bounds_and_normalize)
			{
				output = (output-function->lower_bound)*function->runtime_reciprocal_bounds_range;
			}
		}

		/* port: (an index of no function turns nothing off: the map's, and a
		flag past the byte's) */
		if (function->turn_off_with_function_index!=NONE &&
			function->turn_off_with_function_index>=0 &&
			function->turn_off_with_function_index<NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS &&
			!TEST_FLAG(object->object.functions_active_flags, function->turn_off_with_function_index))
		{
			function_is_active = FALSE;
		}

		if (TEST_FLAG(function->flags, _object_function_clip_to_bounds_and_normalize))
		{
			output = fmod(output+object->object.outgoing_function_values[function_index], 1.f);
		}

		object->object.outgoing_function_values[function_index] = output;
		SET_FLAG(object->object.functions_active_flags, function_index, function_is_active);
	}

	return;
}

#ifdef HALO_LINUX
/* (port) a scenery object just damaged whose change colours its functions
scale (Halo 2 levels' explosive fusion coils: their glow whitens as their
body vitality falls - h2_level.c): its functions and change colours again,
as an updated object's are; scenery is not updated each tick. Render
only: nothing of it is in the game's state that the network compares */
void object_refresh_scaled_change_colors_after_damage(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (object->object.type == _object_type_scenery &&
		TEST_FLAG(object_definition->object.runtime_flags, _object_runtime_scaled_change_colors_bit))
	{
		object_type_export_function_values(object_index);
		object_compute_function_values(object_index);
		object_compute_change_colors(object_index);
	}
}
#endif

static void object_compute_change_colors(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (TEST_FLAG(object_definition->object.runtime_flags, _object_runtime_scaled_change_colors_bit))
	{
		short cc_index;
		/* port: no more change colors than the object holds (a map's count;
		past them are the node blocks; retail has up to 3) */
		short change_color_count = (short)MIN(object_definition->object.change_colors.count, NUMBER_OF_OBJECT_CHANGE_COLORS);

		if (object_definition->object.change_colors.count>NUMBER_OF_OBJECT_CHANGE_COLORS)
		{
			object_definition_data_error(object->definition_index, "change color count; only the first 4 are used");
		}
		for (cc_index = 0; cc_index<change_color_count; cc_index++)
		{
			struct object_change_color_definition *change_color = TAG_BLOCK_GET_ELEMENT(
				&object_definition->object.change_colors,
				cc_index,
				struct object_change_color_definition);

			if (change_color->scaled_by)
			{
				rgb_colors_interpolate(
					&object->object.outgoing_change_colors[cc_index],
					change_color->scale_flags,
					&change_color->color_lower_bound,
					&change_color->color_upper_bound,
#ifdef HALO_LINUX
					/* port: a function's value held to 0..1 (a Halo 2 fusion
					coil's glow scaled by its body vitality, below 0 once an
					explosion has used it up, made a colour of 7.6 and 13.45
					and failed rgb_colors_interpolate's check) */
					PIN(OBJECT_INCOMING_FUNCTION_GET_VALUE(object, change_color->scaled_by), 0.f, 1.f));
#else
					OBJECT_INCOMING_FUNCTION_GET_VALUE(object, change_color->scaled_by));
#endif
			}

			if (change_color->darken_by)
			{
				const real scale = OBJECT_INCOMING_FUNCTION_GET_VALUE(object, change_color->darken_by);
				object->object.outgoing_change_colors[cc_index].red*= scale;
				object->object.outgoing_change_colors[cc_index].green*= scale;
				object->object.outgoing_change_colors[cc_index].blue*= scale;
			}

			object->object.outgoing_change_colors[cc_index].red = PIN(
				object->object.outgoing_change_colors[cc_index].red, 
				0.f,
				1.f);
			object->object.outgoing_change_colors[cc_index].green = PIN(
				object->object.outgoing_change_colors[cc_index].green,
				0.f,
				1.f);
			object->object.outgoing_change_colors[cc_index].blue = PIN(
				object->object.outgoing_change_colors[cc_index].blue,
				0.f,
				1.f);
		}
	}

	return;
}
