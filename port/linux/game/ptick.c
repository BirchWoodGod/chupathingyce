/* ptick.c

The parallel game tick's speculation side (ptick.h; the design in
~/halo-test-out/ptick-runs/NOTES.md). This file: the mode switch, the
speculative run of one root's update tree with its snapshot and restore,
the guards' abort (longjmp), the deferrals' record, and the DRY census.

A tree = the root object and every descendant (first_child_object_index,
next_object_index): what object_update(root) updates. Its snapshot is each
object's header datum and the whole datum block the header points to
(data_size bytes: the object datum and its header blocks - node matrices,
orientations - which object_header_block_allocate places inside it). */

#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

#include "cseries.h"
#include "objects/objects.h"
#include "render_epoch.h"
#include "ptick.h"

void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void);
/* (objects_phases.c) the phase stack's depth, to unwind after a longjmp */
int halo_objects_phases_mark(void);
void halo_objects_phases_unwind(int mark);
/* (objects.c, structures.c) a marker session left open by a longjmp */
void halo_ptick_object_marker_cleanup(void);
void halo_ptick_cluster_marker_cleanup(void);
/* (tick_hash.c, HALO_PTICK_CHECK) every game-state allocation's hash now */
int halo_tick_hash_allocations_now(unsigned long long *out, int maximum);
int halo_game_state_allocation(int index, const char **name, void **base, unsigned long *size);
/* (collision_usage.c) the collision users' stack a longjmp may leave pushed */
extern short global_current_collision_user_depth;

__thread int halo_ptick_speculating;

/* ---------- the switch */

int halo_ptick_mode(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK");

	return setting ? atoi(setting) : 0;
}

static int log_enabled(void)
{
	static int enabled = -1;

	if (enabled < 0)
	{
		const char *setting = getenv("HALO_PTICK_LOG");
		const char *check = getenv("HALO_PTICK_CHECK");

		enabled = (setting && atoi(setting) != 0) || (check && atoi(check) != 0);
	}
	return enabled;
}

static int check_enabled(void)
{
	static int enabled = -1;

	if (enabled < 0)
	{
		const char *setting = getenv("HALO_PTICK_CHECK");

		enabled = setting && atoi(setting) != 0;
	}
	return enabled;
}

/* ---------- the speculative run's state (the thread's own) */

#define PTICK_TREE_MAXIMUM 32
#define PTICK_SNAPSHOT_BYTES (512 * 1024)

struct tree_object
{
	long object_index;
	struct object_header_datum header;
	unsigned long offset;
	unsigned long size;
};

static __thread struct
{
	jmp_buf escape;
	int aborted;
	int abort_reason;
	const char *abort_name;
	int phases_mark;
	/* the tree's snapshot */
	int count;
	struct tree_object objects[PTICK_TREE_MAXIMUM];
	unsigned long used;
	/* the deferrals this item recorded */
	unsigned long deferred[NUMBER_OF_PTICK_DEFERRALS];
	/* HALO_PTICK_SOFT: the side effects passed over (a bit per reason) and
	the stand-in random seeds (global, local) */
	unsigned soft_hits;
	unsigned long soft_counts[NUMBER_OF_PTICK_ABORTS];
	unsigned long seeds[2];
} run;
static __thread unsigned char *snapshot;

/* ---------- the census (the tick thread's) */

#define CENSUS_TYPES 16
#define CENSUS_NAMES 12

static struct
{
	unsigned long ticks;
	unsigned long roots, clean;
	unsigned long long roots_us, clean_us;
	unsigned long aborts[NUMBER_OF_PTICK_ABORTS];
	unsigned long long abort_us[NUMBER_OF_PTICK_ABORTS];
	unsigned long by_type_roots[CENSUS_TYPES], by_type_clean[CENSUS_TYPES];
	unsigned long long by_type_us[CENSUS_TYPES], by_type_clean_us[CENSUS_TYPES];
	unsigned long deferred[NUMBER_OF_PTICK_DEFERRALS];
	/* the arrays datum_new aborted on, by name */
	char names[CENSUS_NAMES][32];
	unsigned long name_counts[CENSUS_NAMES];
	unsigned long snapshot_bytes, trees_too_big;
	unsigned long long dry_us;
	/* the last root's outcome, for the time note that follows */
	int last_outcome;
	unsigned last_hits;
	short last_type;
	unsigned long check_items, check_differences;
	/* (HALO_PTICK_SOFT) roots and their time by the set of side effects
	they hit: the share that stays valid under a set of deferrals */
	unsigned long bins[1 << NUMBER_OF_PTICK_ABORTS];
	unsigned long long bins_us[1 << NUMBER_OF_PTICK_ABORTS];
	unsigned long soft_events[NUMBER_OF_PTICK_ABORTS];
	unsigned long drawing_roots, random_draws;
} census;

static int soft_mask(void)
{
	static int mask = -1;

	if (mask < 0)
	{
		const char *setting = getenv("HALO_PTICK_SOFT");

		mask = setting ? (int)strtol(setting, NULL, 0) : 0;
	}
	return mask;
}

/* the roots whose side effects all lie in the set, and their time */
static void bins_in_set(unsigned set, unsigned long *roots, unsigned long long *us)
{
	unsigned hits;

	*roots = 0;
	*us = 0;
	for (hits = 0; hits < (1u << NUMBER_OF_PTICK_ABORTS); hits++)
		if ((hits & ~set) == 0)
		{
			*roots += census.bins[hits];
			*us += census.bins_us[hits];
		}
}

static const char *const abort_names[NUMBER_OF_PTICK_ABORTS] = {
	"none", "datum_new", "datum_delete", "pool", "random", "local_random", "damage", "sound", "network", "other",
	"tree_too_big"
};
static const char *const deferral_names[NUMBER_OF_PTICK_DEFERRALS] = { "reconnect", "disconnect", "lights" };
static const char *const type_names[CENSUS_TYPES] = {
	"biped", "vehicle", "weapon", "equipment", "garbage", "projectile", "scenery", "machine", "control",
	"light_fixture", "placeholder", "sound_scenery", "t12", "t13", "t14", "t15"
};

static void census_name(const char *name)
{
	int k;

	if (!name)
		name = "?";
	for (k = 0; k < CENSUS_NAMES; k++)
	{
		if (!census.name_counts[k])
		{
			strncpy(census.names[k], name, sizeof(census.names[k]) - 1);
			census.names[k][sizeof(census.names[k]) - 1] = 0;
		}
		if (!strncmp(census.names[k], name, sizeof(census.names[k]) - 1))
		{
			census.name_counts[k]++;
			return;
		}
	}
}

static void census_report(void)
{
	char line[1024];
	int n = 0, k;

	if (++census.ticks % 300 || !log_enabled())
		return;
#define APPEND(...) do { if (n < (int)sizeof(line) - 1) { int w = snprintf(line + n, sizeof(line) - n, __VA_ARGS__); \
	n += w > 0 ? w : 0; if (n > (int)sizeof(line) - 1) n = (int)sizeof(line) - 1; } } while (0)
	APPEND("ptick-dry (300 ticks): roots %.1f/tick %.2f ms, clean %.1f (%.0f%% of roots, %.0f%% of time %.2f ms); dry cost %.2f ms/tick;",
		census.roots / 300.0, census.roots_us / 300000.0, census.clean / 300.0,
		census.roots ? 100.0 * census.clean / census.roots : 0.0,
		census.roots_us ? 100.0 * (double)census.clean_us / (double)census.roots_us : 0.0,
		census.clean_us / 300000.0, census.dry_us / 300000.0);
	APPEND(" aborts/tick:");
	for (k = 1; k < NUMBER_OF_PTICK_ABORTS; k++)
		if (census.aborts[k])
			APPEND(" %s %.1f (%.2f ms)", abort_names[k], census.aborts[k] / 300.0, census.abort_us[k] / 300000.0);
	APPEND("; deferred/tick:");
	for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
		APPEND(" %s %.1f", deferral_names[k], census.deferred[k] / 300.0);
	APPEND("; snapshot %.1f KB/tick", census.snapshot_bytes / 300.0 / 1024.0);
	if (census.trees_too_big)
		APPEND(", trees too big %lu", census.trees_too_big);
	if (census.check_items)
		APPEND("; check %lu items, %lu differ", census.check_items, census.check_differences);
	platform_log("%s", line);
	if (soft_mask())
	{
		/* the deferral sets: what each would raise the valid share to */
		static const struct { const char *name; unsigned set; } sets[] = {
			{ "as designed", 0 },
			{ "+sound", 1u << _ptick_abort_sound },
			{ "+creation", (1u << _ptick_abort_datum_new) | (1u << _ptick_abort_datum_delete) | (1u << _ptick_abort_pool) },
			{ "+damage", 1u << _ptick_abort_damage },
			{ "+random", (1u << _ptick_abort_random) | (1u << _ptick_abort_local_random) },
			{ "+sound+creation", (1u << _ptick_abort_sound) | (1u << _ptick_abort_datum_new) | (1u << _ptick_abort_datum_delete) | (1u << _ptick_abort_pool) },
			{ "+sound+creation+damage", (1u << _ptick_abort_sound) | (1u << _ptick_abort_datum_new) | (1u << _ptick_abort_datum_delete) | (1u << _ptick_abort_pool) | (1u << _ptick_abort_damage) },
			{ "+all but random", ~((1u << _ptick_abort_random) | (1u << _ptick_abort_local_random) | (1u << _ptick_abort_tree_too_big)) },
			{ "+everything", ~(1u << _ptick_abort_tree_too_big) },
		};
		unsigned k;

		n = 0;
		APPEND("ptick-dry deferrals (valid roots %% / time %%):");
		for (k = 0; k < sizeof(sets) / sizeof(sets[0]); k++)
		{
			unsigned long roots;
			unsigned long long us;

			bins_in_set(sets[k].set, &roots, &us);
			APPEND(" %s %.0f/%.0f;", sets[k].name, census.roots ? 100.0 * roots / census.roots : 0.0,
				census.roots_us ? 100.0 * (double)us / (double)census.roots_us : 0.0);
		}
		APPEND(" soft events/tick:");
		for (k = 1; k < NUMBER_OF_PTICK_ABORTS; k++)
			if (census.soft_events[k])
				APPEND(" %s %.1f", abort_names[k], census.soft_events[k] / 300.0);
		APPEND("; roots drawing random %.1f/tick (%.1f draws)", census.drawing_roots / 300.0, census.random_draws / 300.0);
		platform_log("%s", line);
	}
	n = 0;
	APPEND("ptick-dry by type (clean/roots per tick, clean ms of ms):");
	for (k = 0; k < CENSUS_TYPES; k++)
		if (census.by_type_roots[k])
			APPEND(" %s %.1f/%.1f %.2f of %.2f;", type_names[k], census.by_type_clean[k] / 300.0, census.by_type_roots[k] / 300.0,
				census.by_type_clean_us[k] / 300000.0, census.by_type_us[k] / 300000.0);
	APPEND(" datum_new arrays:");
	for (k = 0; k < CENSUS_NAMES && census.name_counts[k]; k++)
		APPEND(" %s %.1f", census.names[k], census.name_counts[k] / 300.0);
	platform_log("%s", line);
#undef APPEND
	memset(&census, 0, sizeof(census));
}

/* ---------- the guards' side */

int halo_ptick_guard(int reason, const char *name)
{
	if (!halo_ptick_speculating)
		return 0;
	if (soft_mask() & (1 << reason))
	{
		run.soft_hits |= 1u << reason;
		run.soft_counts[reason]++;
		if (reason == _ptick_abort_datum_new || reason == _ptick_abort_datum_delete)
			census_name(name);
		return 1;
	}
	run.aborted = 1;
	run.abort_reason = reason;
	run.abort_name = name;
	longjmp(run.escape, 1);
	return 1;
}

void halo_game_state_range(void **base, unsigned long *size);

int halo_ptick_guard_datum(int reason, const struct data_array *data)
{
	void *base;
	unsigned long size;

	if (!halo_ptick_speculating)
		return 0;
	halo_game_state_range(&base, &size);
	if ((const char *)data < (const char *)base || (const char *)data >= (const char *)base + size)
		return 0;
	return halo_ptick_guard(reason, data->name);
}

unsigned long *halo_ptick_soft_random_seed(int local)
{
	return &run.seeds[local ? 1 : 0];
}

int halo_ptick_defer(int what)
{
	if (!halo_ptick_speculating)
		return 0;
	if (what >= 0 && what < NUMBER_OF_PTICK_DEFERRALS)
		run.deferred[what]++;
	return 1;
}

/* ---------- the tree's snapshot */

static int tree_add(long object_index)
{
	struct object_header_datum *header;

	if (object_index == NONE)
		return 1;
	header = object_header_get(object_index);
	if (!header || !header->datum)
		return 1;
	if (run.count >= PTICK_TREE_MAXIMUM || run.used + header->data_size > PTICK_SNAPSHOT_BYTES)
		return 0;
	run.objects[run.count].object_index = object_index;
	run.objects[run.count].header = *header;
	run.objects[run.count].offset = run.used;
	run.objects[run.count].size = (unsigned long)header->data_size;
	memcpy(snapshot + run.used, header->datum, header->data_size);
	run.used += header->data_size;
	run.count++;
	/* the children, then this object's next sibling */
	if (!tree_add(header->datum->object.first_child_object_index))
		return 0;
	if (header->datum->object.parent_object_index != NONE && !tree_add(header->datum->object.next_object_index))
		return 0;
	return 1;
}

static int snapshot_take(long object_index)
{
	run.count = 0;
	run.used = 0;
	if (!snapshot)
		snapshot = (unsigned char *)malloc(PTICK_SNAPSHOT_BYTES);
	if (!snapshot)
		return 0;
	return tree_add(object_index);
}

static void snapshot_restore(void)
{
	int k;

	for (k = 0; k < run.count; k++)
	{
		struct tree_object *entry = &run.objects[k];
		struct object_header_datum *header = object_header_get(entry->object_index);

		if (!header || !header->datum)
			continue;
		/* the datum pointer is the header's; everything else of the header
		is put back, then the datum's bytes */
		header->identifier = entry->header.identifier;
		header->flags = entry->header.flags;
		header->type = entry->header.type;
		header->cluster_index = entry->header.cluster_index;
		header->data_size = entry->header.data_size;
		memcpy(header->datum, snapshot + entry->offset, entry->size);
	}
}

/* ---------- HALO_PTICK_CHECK: the whole game state before and after */

#define CHECK_ALLOCATIONS 1024
static unsigned long long check_before[CHECK_ALLOCATIONS], check_after[CHECK_ALLOCATIONS];
static int check_count;

static void check_report(long object_index)
{
	int index, reported = 0;
	static int reports;

	for (index = 0; index < check_count; index++)
	{
		if (check_before[index] != check_after[index])
		{
			const char *name = NULL;
			void *base;
			unsigned long size;

			halo_game_state_allocation(index, &name, &base, &size);
			if (reports < 40)
				platform_log("ptick-check: tick %ld root %lx (%s): allocation '%s' (%lu bytes) differs after the speculative run and restore%s",
					game_time_get(), (unsigned long)object_index, abort_names[run.aborted ? run.abort_reason : 0],
					name ? name : "?", size, run.aborted ? " (aborted item)" : "");
			reported = 1;
			reports++;
		}
	}
	census.check_items++;
	if (reported)
		census.check_differences++;
}

/* ---------- the DRY run */

void halo_ptick_dry_run(long object_index, short type, int (*update)(long object_index))
{
	unsigned long long started = vita_host_time_us();
	int outcome;
	short collision_user_depth;

	census.roots++;
	census.by_type_roots[type & (CENSUS_TYPES - 1)]++;
	census.last_type = type;
	run.aborted = 0;
	run.abort_reason = _ptick_abort_none;
	run.abort_name = NULL;
	memset(run.deferred, 0, sizeof(run.deferred));
	run.soft_hits = 0;
	memset(run.soft_counts, 0, sizeof(run.soft_counts));
	{
		/* the stand-in seeds start where the real ones are: a soft run
		draws the values the serial run will */
		unsigned long get_random_seed(void);
		unsigned long *get_global_local_random_seed_address(void);

		run.seeds[0] = get_random_seed();
		run.seeds[1] = *get_global_local_random_seed_address();
	}
	census.last_hits = 0;
	if (!snapshot_take(object_index))
	{
		census.trees_too_big++;
		census.aborts[_ptick_abort_tree_too_big]++;
		census.last_outcome = _ptick_abort_tree_too_big;
		census.dry_us += vita_host_time_us() - started;
		return;
	}
	census.snapshot_bytes += run.used;
	if (check_enabled())
		check_count = halo_tick_hash_allocations_now(check_before, CHECK_ALLOCATIONS);
	run.phases_mark = halo_objects_phases_mark();
	collision_user_depth = global_current_collision_user_depth;
	if (setjmp(run.escape) == 0)
	{
		halo_ptick_speculating = 1;
		update(object_index);
		halo_ptick_speculating = 0;
		outcome = _ptick_abort_none;
	}
	else
	{
		/* the guard's longjmp: whatever the run left open (the phase stack,
		the collision users' stack - a vehicle's update pushes one around
		its physics -, a marker session) */
		halo_ptick_speculating = 0;
		global_current_collision_user_depth = collision_user_depth;
		halo_objects_phases_unwind(run.phases_mark);
		halo_ptick_object_marker_cleanup();
		halo_ptick_cluster_marker_cleanup();
		outcome = run.abort_reason;
		if (outcome == _ptick_abort_datum_new || outcome == _ptick_abort_datum_delete)
			census_name(run.abort_name);
	}
	snapshot_restore();
	if (check_enabled())
	{
		halo_tick_hash_allocations_now(check_after, CHECK_ALLOCATIONS);
		check_report(object_index);
	}
	census.last_outcome = outcome;
	census.last_hits = run.soft_hits | (outcome == _ptick_abort_none ? 0 : 1u << outcome);
	{
		int k;

		for (k = 0; k < NUMBER_OF_PTICK_ABORTS; k++)
			census.soft_events[k] += run.soft_counts[k];
		if (run.soft_counts[_ptick_abort_random] || run.soft_counts[_ptick_abort_local_random])
		{
			census.drawing_roots++;
			census.random_draws += run.soft_counts[_ptick_abort_random] + run.soft_counts[_ptick_abort_local_random];
		}
	}
	/* "clean" = valid as designed: no side effect at all (soft ones count) */
	if (census.last_hits == 0)
	{
		int k;

		census.clean++;
		census.by_type_clean[type & (CENSUS_TYPES - 1)]++;
		for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
			census.deferred[k] += run.deferred[k];
	}
	else if (outcome != _ptick_abort_none)
		census.aborts[outcome]++;
	census.bins[census.last_hits]++;
	census.dry_us += vita_host_time_us() - started;
}

void halo_ptick_dry_note_time(long object_index, unsigned long long us)
{
	int slot = census.last_type & (CENSUS_TYPES - 1);

	(void)object_index;
	census.roots_us += us;
	census.by_type_us[slot] += us;
	census.bins_us[census.last_hits] += us;
	if (census.last_hits == 0)
	{
		census.clean_us += us;
		census.by_type_clean_us[slot] += us;
	}
	else if (census.last_outcome != _ptick_abort_none)
		census.abort_us[census.last_outcome] += us;
}

/* (objects.c, as objects_update ends) */
void halo_ptick_objects_update_end(void)
{
	if (halo_ptick_mode() == 1)
		census_report();
}
