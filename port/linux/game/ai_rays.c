/* ai_rays.c

(perf/parallel-tick-2) The AI's lines of sight cast ahead by the tick's
spinning helpers (ai_rays.h). */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#if defined(__linux__) && !defined(HALO_VITA)
#include <execinfo.h>
#endif

#include "cseries.h"
#include "ai/actors.h"
#include "ai/ai.h"
#include "ai/ai_debug.h"
#include "ai/props.h"
#include "objects/objects.h"
#include "units/units.h"

#include "ai_rays.h"
#include "mt_spin.h"
#include "render_epoch.h"

void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void) __attribute__((weak));

/* (actors.c: the iterator's layout, as the decompiled units each declare it) */
struct actor_iterator
{
	struct data_iterator encounter_iterator;
	boolean iterated_encounterless_list;
	boolean active_only;
	byte pad[2];
	long index;
	long next_index;
};

__thread int ai_rays_helper_casting;
__thread short ai_rays_cast_first_answer, ai_rays_cast_moot_reached;

/* (perf/engine-cleanup, ai_rays.h AI_RAYS_HELPER_CASTING) as render_epoch.h's
tick view: a plain count of the threads casting for the tick, read first; the
thread-local flag (a call on the Vita, emulated TLS) through a call the
compiler cannot hoist, only when some thread casts */
volatile int ai_rays_helper_casting_threads;

__attribute__((noinline)) int ai_rays_helper_casting_read(void)
{
	return ai_rays_helper_casting;
}

/* (a helper's first-ray answer written out of line: no thread-local address
hoisted into ai_test_line_of_sight's entry) */
__attribute__((noinline)) void ai_rays_note_first_answer(short answer)
{
	ai_rays_cast_moot_reached = 1;
	ai_rays_cast_first_answer = answer;
}
int ai_rays_phase_open;

#define AI_RAYS_MAXIMUM_SLOTS 1024
#define AI_RAYS_BUCKETS 256

enum
{
	_ai_ray_free,
	_ai_ray_taken_by_helper,
	_ai_ray_done,
	_ai_ray_claimed_by_tick
};

struct ai_ray_slot
{
	struct ai_ray_query query;
	long actor_index;
	volatile int state;
	short answer, first_answer, moot_reached;
	short next_in_bucket;
};

static struct
{
	int open;
	struct ai_ray_slot slots[AI_RAYS_MAXIMUM_SLOTS];
	/* the slots filled (published for the helpers) and the helpers' cursor */
	volatile long count;
	volatile long next;
	/* the slots by their query's hash (the tick's lookups; the tick alone
	adds and looks up) */
	short buckets[AI_RAYS_BUCKETS];
	int helpers;
	/* (=3) the slots cast by the tick at the start */
	int tick_cast;
	/* the open phase was begun at the last tick's end (ai_rays_prefetch) */
	int prefetched;
	/* (any thread) the collision world changed under the phase: every slot is
	a miss, the phase ends at the next begin */
	volatile int invalidated;
} rays;

static int ai_rays_ahead_setting(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int ahead = 1;

	if (seen != halo_settings_generation)
	{
		const char *value = getenv("HALO_PTICK_AI_LOS_AHEAD");

		seen = halo_settings_generation;
		ahead = !(value && atoi(value) == 0);
	}
	return ahead;
}

static unsigned long ai_rays_hash(struct ai_ray_query const *query)
{
	unsigned char const *bytes = (unsigned char const *)query;
	unsigned long hash = 2166136261UL, k;

	for (k = 0; k < sizeof(*query); k++)
		hash = (hash ^ bytes[k]) * 16777619UL;
	return hash;
}

static struct
{
	unsigned long phases, predicted, pushed, lookups, hits, claimed, again, misses, checks, differ, overflows, world_changes;
	unsigned long prefetches, prefetch_used, invalidations;
	/* the world-change hooks by site (disconnect, reconnect, node matrices, delete), the tick's then other threads' */
	unsigned long site[8];
	unsigned long long helper_us, helper_rays, predict_us;
} stats;

int ai_rays_setting(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int setting = 0;

	if (seen != halo_settings_generation)
	{
		const char *value = getenv("HALO_PTICK_AI_LOS");

		seen = halo_settings_generation;
		setting = value ? atoi(value) : 0;
	}
	return setting;
}

static __inline unsigned long long now_us(void)
{
	return vita_host_time_us ? vita_host_time_us() : 0;
}

/* (a helper) the next slot not taken: cast */
static int ai_rays_take(void *context, int thread)
{
	long index;
	struct ai_ray_slot *slot;
	int expected = _ai_ray_free;
	unsigned long long from;

	(void)context;
	(void)thread;
	for (;;)
	{
		index = __atomic_load_n(&rays.next, __ATOMIC_ACQUIRE);
		if (index >= __atomic_load_n(&rays.count, __ATOMIC_ACQUIRE))
			return 2;
		if (__atomic_compare_exchange_n(&rays.next, &index, index + 1, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
			break;
	}
	slot = &rays.slots[index];
	if (!__atomic_compare_exchange_n(&slot->state, &expected, _ai_ray_taken_by_helper, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
		return 0;
	from = now_us();
	__atomic_add_fetch(&ai_rays_helper_casting_threads, 1, __ATOMIC_SEQ_CST);
	ai_rays_helper_casting = 1;
	ai_rays_cast_first_answer = NONE;
	ai_rays_cast_moot_reached = 0;
	slot->answer = ai_test_line_of_sight_unless_moot(&slot->query.p0, slot->query.p0_cluster_index, &slot->query.p1,
		slot->query.p1_cluster_index, slot->query.mode, slot->query.test_line_of_fire, slot->query.ignore_object_index,
		slot->query.ignore_vehicles, NULL, NULL);
	slot->first_answer = ai_rays_cast_first_answer;
	slot->moot_reached = ai_rays_cast_moot_reached;
	ai_rays_helper_casting = 0;
	__atomic_sub_fetch(&ai_rays_helper_casting_threads, 1, __ATOMIC_SEQ_CST);
	__atomic_store_n(&slot->state, _ai_ray_done, __ATOMIC_RELEASE);
	if (from)
		__atomic_add_fetch(&stats.helper_us, now_us() - from, __ATOMIC_RELAXED);
	__atomic_add_fetch(&stats.helper_rays, 1, __ATOMIC_RELAXED);
	return 0;
}

static void ai_rays_add(long actor_index, struct ai_ray_query const *query)
{
	long index = rays.count;
	struct ai_ray_slot *slot;

	if (index >= AI_RAYS_MAXIMUM_SLOTS)
	{
		stats.overflows++;
		return;
	}
	slot = &rays.slots[index];
	slot->query = *query;
	slot->actor_index = actor_index;
	slot->answer = NONE;
	slot->state = _ai_ray_free;
	{
		unsigned long bucket = ai_rays_hash(query) & (AI_RAYS_BUCKETS - 1);

		slot->next_in_bucket = rays.buckets[bucket];
		rays.buckets[bucket] = (short)index;
	}
	/* (the slot's bytes before its count: the helpers read count first) */
	__atomic_store_n(&rays.count, index + 1, __ATOMIC_RELEASE);
}

/* the one prop status refresh actor_perception_update gives this actor
this tick, as its arithmetic finds it from the state now: the first prop in
the list whose timer, advanced and scaled as there, reaches the actor's
highest; its line of sight is the prop_status_refresh one. (The Halo 2
perception slice and the LOD rest may skip it, a swarm prop's unit may be
re-picked, the actor's vehicle may change: each a miss, cast by the tick.) */
boolean actor_perception_h2_prop_timer(void);

static void ai_rays_predict_actor(long actor_index, struct actor_datum *actor)
{
	struct prop_iterator iterator;
	struct prop_datum *prop;

	struct unit_datum *actor_unit;
	long actor_vehicle_index = NONE;
	real_point3d head;
	short cluster;

	if (actor->meta.dormant || actor->meta.swarm || !actor->meta.active || actor->meta.unit_index == NONE)
		return;
	/* (actor_input_update samples these from the unit at the actor's turn:
	the same values now, the units standing still through ai_update) */
	actor_unit = unit_get(actor->meta.unit_index);
	if (!actor_unit)
		return;
	unit_get_head_position(actor->meta.unit_index, &head);
	cluster = object_get(object_get_ultimate_parent(actor->meta.unit_index))->object.location.cluster_index;
	if (actor_unit->object.parent_object_index != NONE &&
		object_get(actor_unit->object.parent_object_index)->object.type == _object_type_vehicle)
	{
		actor_vehicle_index = actor_unit->object.parent_object_index;
	}
	prop_iterator_new(&iterator, actor_index);
	while ((prop = prop_iterator_next(&iterator)) != NULL)
	{
		short prop_timer = (short)(prop->timer + 1);

		if (actor_perception_h2_prop_timer())
			prop_timer = prop->timer;
		else
		{
			if (!prop->enemy)
				prop_timer >>= 3;
			if (prop->quantized_distance >= 3)
				prop_timer >>= 1;
		}
		if (prop_timer >= actor->meta.highest_prop_timer)
		{
			struct ai_ray_query query;
			struct unit_datum *unit;
			long ultimate_parent_index;

			if (prop->unit_index == NONE)
				return;
			unit = unit_get(prop->unit_index);
			if (!unit)
				return;
			memset(&query, 0, sizeof(query));
			query.p0 = head;
			query.p0_cluster_index = cluster;
			unit_get_head_position(prop->unit_index, &query.p1);
			ultimate_parent_index = object_get_ultimate_parent(prop->unit_index);
			query.p1_cluster_index = object_get(ultimate_parent_index)->object.location.cluster_index;
			query.mode = prop->player && prop->enemy ? _ai_line_of_sight_expand_target : _ai_line_of_sight_normal;
			query.test_line_of_fire = FALSE;
			query.ignore_object_index = NONE;
			if (unit->object.parent_object_index != NONE &&
				object_get(unit->object.parent_object_index)->object.type == _object_type_vehicle)
			{
				query.ignore_object_index = unit->object.parent_object_index;
			}
			query.ignore_vehicles = actor_vehicle_index != NONE;
			ai_rays_add(actor_index, &query);
			stats.predicted++;
			return;
		}
	}
}

/* the prediction and the phase's opening (both entries) */
static void ai_rays_open(int prefetch)
{
	struct actor_iterator iterator;
	struct actor_datum *actor;
	unsigned long long from;
	long k;

	from = now_us();
	rays.count = 0;
	rays.next = 0;
	rays.invalidated = 0;
	for (k = 0; k < AI_RAYS_BUCKETS; k++)
		rays.buckets[k] = NONE;
	actor_iterator_new(&iterator, TRUE);
	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		if (!actor->meta.erase_next_tick && actor->state.mode > 0 /* _actor_mode_braindead */)
			ai_rays_predict_actor(iterator.index, actor);
	}
	if (from)
		stats.predict_us += now_us() - from;
	rays.prefetched = prefetch;
	if (ai_rays_setting() == 3)
	{
		/* (=3: the experiment that tells time from threads - the TICK casts
		every predicted ray itself here, at the phase's start, no helper
		involved; the lookups then compare the start's answer with the one
		cast at the use. A difference is a change of the world during
		ai_update that the hooks did not catch) */
		long index;

		for (index = 0; index < rays.count; index++)
		{
			struct ai_ray_slot *slot = &rays.slots[index];

			__atomic_add_fetch(&ai_rays_helper_casting_threads, 1, __ATOMIC_SEQ_CST);
			ai_rays_helper_casting = 1;
			ai_rays_cast_first_answer = NONE;
			ai_rays_cast_moot_reached = 0;
			slot->answer = ai_test_line_of_sight_unless_moot(&slot->query.p0, slot->query.p0_cluster_index, &slot->query.p1,
				slot->query.p1_cluster_index, slot->query.mode, slot->query.test_line_of_fire, slot->query.ignore_object_index,
				slot->query.ignore_vehicles, NULL, NULL);
			slot->first_answer = ai_rays_cast_first_answer;
			slot->moot_reached = ai_rays_cast_moot_reached;
			ai_rays_helper_casting = 0;
			__atomic_sub_fetch(&ai_rays_helper_casting_threads, 1, __ATOMIC_SEQ_CST);
			slot->state = _ai_ray_done;
		}
		rays.helpers = 0;
		rays.tick_cast = 1;
	}
	else
	{
		rays.helpers = halo_ptick_workers_begin(ai_rays_take, NULL);
		rays.tick_cast = 0;
	}
	rays.open = 1;
	ai_rays_phase_open = rays.helpers;
}

static int ai_rays_may_open(void)
{
	/* (the thread that runs the tick: the tick thread when there is one, else
	the game's; the helpers made at the first phase when no tick thread made
	them) */
	return ai_rays_setting() && !(halo_epoch_threaded && !halo_epoch_on_mutator()) && halo_mt_spin_workers() &&
		!ai_debug.render_lineofsight;
}

void ai_rays_phase_begin(void)
{
	if (rays.open && rays.prefetched && !__atomic_load_n(&rays.invalidated, __ATOMIC_SEQ_CST) && ai_rays_may_open())
	{
		/* (the last tick's end predicted and the helpers have been casting
		since: the phase goes on into this ai_update) */
		rays.prefetched = 0;
		stats.prefetch_used++;
		stats.phases++;
		return;
	}
	if (rays.open)
		ai_rays_phase_end();
	if (!ai_rays_may_open())
		return;
	ai_rays_open(0);
	stats.phases++;
}

void ai_rays_prefetch(void)
{
	if (rays.open)
		ai_rays_phase_end();
	if (!ai_rays_ahead_setting() || ai_rays_setting() == 3 || !ai_rays_may_open())
		return;
	ai_rays_open(1);
	stats.prefetches++;
}

void ai_rays_discard(void)
{
	long index;

	__atomic_store_n(&rays.invalidated, 1, __ATOMIC_SEQ_CST);
	for (index = 0; index < rays.count; index++)
		rays.slots[index].state = _ai_ray_claimed_by_tick;
}

void ai_rays_world_changed_slow(int site)
{
	long index;

	if (!rays.open || !rays.helpers)
		return;
	if (site >= 0 && site < 4)
		stats.site[site + (halo_epoch_threaded && !halo_epoch_on_mutator() ? 4 : 0)]++;
#if defined(__linux__) && !defined(HALO_VITA)
	/* (HALO_PTICK_AI_LOS_TRACE=1: the first few other-thread changes' callers) */
	if (halo_epoch_threaded && !halo_epoch_on_mutator() && getenv("HALO_PTICK_AI_LOS_TRACE"))
	{
		static int traced[4];

		if (traced[site & 3]++ < 3)
		{
			void *frames[12];
			int count = backtrace(frames, 12), k;
			char line[400];
			int at = snprintf(line, sizeof(line), "ai rays trace site %d thread %d (tick view %d):", site, halo_thread_index(), halo_epoch_tick_view);

			for (k = 0; k < count && at < (int)sizeof(line) - 12; k++)
				at += snprintf(line + at, sizeof(line) - at, " %p", frames[k]);
			platform_log("%s", line);
		}
	}
#endif
	/* (another thread's change - the game thread's deferred calls at the
	join, a map change: the slots are all misses from here and the phase ends
	at the tick's next begin; the tick's own change ends it now) */
	__atomic_store_n(&rays.invalidated, 1, __ATOMIC_SEQ_CST);
	stats.invalidations++;
	if (halo_epoch_threaded && !halo_epoch_on_mutator())
		return;
	stats.world_changes++;
	halo_ptick_workers_end();
	rays.helpers = 0;
	ai_rays_phase_open = 0;
	/* (every answer dropped: cast before the change) */
	for (index = 0; index < rays.count; index++)
		rays.slots[index].state = _ai_ray_claimed_by_tick;
}

void ai_rays_phase_end(void)
{
	if (!rays.open)
		return;
	if (rays.helpers)
		halo_ptick_workers_end();
	rays.open = 0;
	rays.helpers = 0;
	ai_rays_phase_open = 0;
	if (stats.phases % 300 == 0)
	{
		platform_log("ai rays: %lu phases: %lu predicted + %lu pushed; %lu lookups: %lu from a helper, %lu claimed by the "
			"tick, %lu under way (cast again), %lu misses; helpers cast %llu rays, %.1f us each; prediction %.1f us a phase; "
			"%lu overflows, %lu world changes; cast ahead: %lu tick ends, %lu used, %lu invalidated%s", stats.phases, stats.predicted,
			stats.pushed, stats.lookups, stats.hits, stats.claimed, stats.again, stats.misses, stats.helper_rays,
			stats.helper_rays ? (double)stats.helper_us / stats.helper_rays : 0.0, (double)stats.predict_us / stats.phases,
			stats.overflows, stats.world_changes, stats.prefetches, stats.prefetch_used, stats.invalidations,
			stats.checks ? " (check mode)" : "");
		platform_log("ai rays world changes by site (disconnect/reconnect/nodes/delete): tick %lu/%lu/%lu/%lu, others %lu/%lu/%lu/%lu",
			stats.site[0], stats.site[1], stats.site[2], stats.site[3], stats.site[4], stats.site[5], stats.site[6], stats.site[7]);
		if (stats.checks)
			platform_log("ai rays check: %lu answers compared, %lu differ", stats.checks, stats.differ);
	}
}

void ai_rays_push(long actor_index, struct ai_ray_query const *query)
{
	if (!rays.open)
		return;
	ai_rays_add(actor_index, query);
	stats.pushed++;
}

int ai_rays_lookup(struct ai_ray_query const *query, short *answer, short *first_answer, short *moot_reached)
{
	short index;

	if (!rays.open || (!rays.helpers && !rays.tick_cast) || __atomic_load_n(&rays.invalidated, __ATOMIC_SEQ_CST))
		return 0;
	stats.lookups++;
	for (index = rays.buckets[ai_rays_hash(query) & (AI_RAYS_BUCKETS - 1)]; index != NONE; index = rays.slots[index].next_in_bucket)
	{
		struct ai_ray_slot *slot = &rays.slots[index];
		int state;

		if (memcmp(&slot->query, query, sizeof(*query)) != 0)
			continue;
		state = __atomic_load_n(&slot->state, __ATOMIC_ACQUIRE);
		if (state == _ai_ray_claimed_by_tick)
			continue;
		if (state == _ai_ray_free)
		{
			int expected = _ai_ray_free;

			if (__atomic_compare_exchange_n(&slot->state, &expected, _ai_ray_claimed_by_tick, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
			{
				stats.claimed++;
				return 0;
			}
			state = expected;
		}
		if (state == _ai_ray_taken_by_helper)
		{
			/* (under way: the helper may be off its core for long - cast by
			the tick; the helper's answer lands unused) */
			stats.again++;
			__atomic_store_n(&slot->state, _ai_ray_claimed_by_tick, __ATOMIC_RELEASE);
			return 0;
		}
		if (state == _ai_ray_done)
		{
			*answer = slot->answer;
			*first_answer = slot->first_answer;
			*moot_reached = slot->moot_reached;
			stats.hits++;
			if (ai_rays_setting() >= 2)
			{
				short again, again_first, again_moot;

				/* (the tick's own cast, no lookup inside it) */
				__atomic_add_fetch(&ai_rays_helper_casting_threads, 1, __ATOMIC_SEQ_CST);
				ai_rays_helper_casting = 1;
				ai_rays_cast_first_answer = NONE;
				ai_rays_cast_moot_reached = 0;
				again = ai_test_line_of_sight_unless_moot(&query->p0, query->p0_cluster_index, &query->p1,
					query->p1_cluster_index, query->mode, query->test_line_of_fire, query->ignore_object_index,
					query->ignore_vehicles, NULL, NULL);
				again_first = ai_rays_cast_first_answer;
				again_moot = ai_rays_cast_moot_reached;
				ai_rays_helper_casting = 0;
				__atomic_sub_fetch(&ai_rays_helper_casting_threads, 1, __ATOMIC_SEQ_CST);
				stats.checks++;
				if (again != *answer || again_first != *first_answer || again_moot != *moot_reached)
				{
					if (stats.differ++ < 8)
						platform_log("ai rays check: a helper's answers %d/%d/%d differ from the tick's %d/%d/%d (slot %d)",
							*answer, *first_answer, *moot_reached, again, again_first, again_moot, index);
					*answer = again;
					*first_answer = again_first;
					*moot_reached = again_moot;
				}
			}
			/* (one use: the serial cast would have been one) */
			__atomic_store_n(&slot->state, _ai_ray_claimed_by_tick, __ATOMIC_RELEASE);
			return 1;
		}
	}
	stats.misses++;
	return 0;
}
