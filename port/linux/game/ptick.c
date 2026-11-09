/* ptick.c

The parallel game tick's speculation side (ptick.h; the design in
~/halo-test-out/ptick-runs/NOTES.md). This file: the mode switch, the
speculative run of one root's update tree with its snapshot and restore,
the guards' abort (longjmp), the deferrals' record and replay, the chains
(random seeds, the objects' and units' globals) and the census.

A tree = the root object and every descendant (first_child_object_index,
next_object_index): what object_update(root) updates - and the lights
attached to them, whose position half light_reconnect_to_map writes during
the update. Its snapshot is each object's header datum and the whole datum
block the header points to (data_size bytes: the object datum and its
header blocks - node matrices, orientations - which object_header_block
_allocate places inside it), and each attached light's datum. */

#include <setjmp.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cseries.h"
#include "objects/objects.h"
#include "render_epoch.h"
#include "ptick.h"

/* host paths, not the game's (port/linux/include/stdio.h; tick_hash.c does the same) */
#undef fopen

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
void halo_game_state_range(void **base, unsigned long *size);
/* (collision_usage.c) the collision users' stack a longjmp may leave pushed */
extern short global_current_collision_user_depth;
/* (objects.c, units.c) the global blocks every root's update reads and
writes, their private copies while speculating, and the merge at commit */
void *halo_ptick_object_globals(long *size);
void halo_ptick_object_globals_set(void *block);
int halo_ptick_object_globals_merge(const void *start, const void *end);
void *halo_ptick_unit_globals(long *size);
void halo_ptick_unit_globals_set(void *block);
int halo_ptick_unit_globals_merge(const void *start, const void *end);
/* (object_lights.c) an attached light's datum */
void *halo_ptick_light_datum(long light_index, long *size);
/* the other attachments' arrays (game_sound.c, effects.c, contrails.c, particle_systems.c): the update writes
their datums too (a looping sound's volume, an effect's scale), so they are the tree's */
extern struct data_array *game_looping_sound_data, *effect_data, *contrail_data, *particle_systems;
/* the deferred list halves (objects.c, object_lights.c) */
void object_reconnect_to_map_list_half(long object_index, real_point3d const *center, real radius, struct location const *location);
void object_disconnect_from_map_list_half(long object_index);
void light_reconnect_to_map_list_half(long light_index);
void light_disconnect_from_map_list_half(long light_index);
/* (random_math.c) the real seeds */
unsigned long get_random_seed(void);
unsigned long *get_global_local_random_seed_address(void);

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

/* (HALO_PTICK_CHECK_FROM / _TO: the ticks the check runs in - it hashes the
whole game state twice per root; _EVERY=n: every nth root) */
static int check_enabled(void)
{
	static int enabled = -1;
	static long from, to, every;
	static unsigned long counter;

	if (enabled < 0)
	{
		const char *setting = getenv("HALO_PTICK_CHECK");

		enabled = setting && atoi(setting) != 0;
		from = getenv("HALO_PTICK_CHECK_FROM") ? atol(getenv("HALO_PTICK_CHECK_FROM")) : 0;
		to = getenv("HALO_PTICK_CHECK_TO") ? atol(getenv("HALO_PTICK_CHECK_TO")) : 0x7FFFFFFFL;
		every = getenv("HALO_PTICK_CHECK_EVERY") ? atol(getenv("HALO_PTICK_CHECK_EVERY")) : 1;
		if (enabled)
			platform_log("ptick-check: on, ticks %ld..%ld, every %ld root", from, to, every);
	}
	if (!enabled || game_time_get() < from || game_time_get() > to)
		return 0;
	if (every > 1 && (counter++ % (unsigned long)every) != 0)
		return 0;
	return 1;
}

static int soft_mask(void)
{
	static int mask = -1;

	if (mask < 0)
	{
		const char *setting = getenv("HALO_PTICK_SOFT");

		mask = setting ? (int)strtol(setting, NULL, 0) : 0;
		/* never soft: a pool block refused makes object_new compact the
		pool (every object moved: no snapshot survives that, and it takes
		100+ ms); a datum refused in the objects array has the same callers.
		"+creation" is then an upper bound: the roots clean under the other
		deferrals plus those that stopped at a creation */
		mask &= ~((1 << _ptick_abort_pool) | (1 << _ptick_abort_datum_new) | (1 << _ptick_abort_tree_too_big));
	}
	return mask;
}

/* the random draws are a chain: in KEEP (and later modes) a speculation
draws from the stand-in seeds and the commit applies them (below) */
#define RANDOM_BITS ((1 << _ptick_abort_random) | (1 << _ptick_abort_local_random))

/* ---------- the speculative run's state (the thread's own) */

#define PTICK_TREE_MAXIMUM 48
#define PTICK_SNAPSHOT_BYTES (512 * 1024)
#define PTICK_DEFERRED_MAXIMUM 128

struct snapshot_entry
{
	/* an object (header kept too) or an attached light */
	long index;
	int is_light;
	struct object_header_datum header;
	void *base;
	unsigned long offset;
	unsigned long size;
};

struct deferred_entry
{
	short what;
	long index;
	/* a reconnect's sphere and location at the moment it was recorded */
	real_point3d center;
	real radius;
	struct location location;
};

static __thread struct
{
	jmp_buf escape;
	int aborted;
	int abort_reason;
	const char *abort_name;
	int phases_mark;
	short collision_user_depth;
	/* the tree's snapshot */
	int count;
	struct snapshot_entry entries[PTICK_TREE_MAXIMUM];
	unsigned long used;
	/* the deferrals this item recorded, in order */
	struct deferred_entry deferred[PTICK_DEFERRED_MAXIMUM];
	int deferred_count;
	unsigned long deferred_counts[NUMBER_OF_PTICK_DEFERRALS];
	/* HALO_PTICK_SOFT / the chains: the side effects passed over (a bit
	per reason) and the stand-in random seeds (global, local), started at
	the real values */
	unsigned soft_hits;
	unsigned long soft_counts[NUMBER_OF_PTICK_ABORTS];
	unsigned long seeds_start[2], seeds[2];
	/* the global blocks: the real pointers, the start copies and the
	private copies the run works on */
	struct { void *real; long size; unsigned char *start, *copy; } globals[2];
} run;
static __thread unsigned char *snapshot;
static __thread unsigned char *globals_storage;
/* (DRY + CHECK) the tree's bytes as the speculative run left them, compared with
the serial run's afterwards: a kept result that would differ */
static __thread unsigned char *spec_copy;
static __thread int spec_saved;
static __thread unsigned long spec_seeds_end[2];
static __thread int spec_drew;
/* (the root trace) why the last speculation was dropped */
static __thread const char *last_drop = "";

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
	unsigned long check_items, check_differences, spec_mismatches;
	/* (HALO_PTICK_SOFT) roots and their time by the set of side effects
	they hit: the share that stays valid under a set of deferrals */
	unsigned long bins[1 << NUMBER_OF_PTICK_ABORTS];
	unsigned long long bins_us[1 << NUMBER_OF_PTICK_ABORTS];
	unsigned long soft_events[NUMBER_OF_PTICK_ABORTS];
	unsigned long drawing_roots, random_draws;
	/* KEEP: kept, rerun (by reason), chain conflicts, replays */
	unsigned long kept, rerun, chain_conflicts[3], replayed;
	unsigned long long kept_us, rerun_us;
} census;

static const char *const abort_names[NUMBER_OF_PTICK_ABORTS] = {
	"none", "datum_new", "datum_delete", "pool", "random", "local_random", "damage", "sound", "network", "other",
	"tree_too_big"
};
static const char *const deferral_names[NUMBER_OF_PTICK_DEFERRALS] = { "reconnect", "disconnect", "lights", "light_disconnect" };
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

#define APPEND(...) do { if (n < (int)sizeof(line) - 1) { int w = snprintf(line + n, sizeof(line) - n, __VA_ARGS__); \
	n += w > 0 ? w : 0; if (n > (int)sizeof(line) - 1) n = (int)sizeof(line) - 1; } } while (0)

static void census_report(int mode)
{
	char line[1024];
	int n = 0, k;

	if (++census.ticks % 300 || !log_enabled())
		return;
	if (mode == 2)
	{
		APPEND("ptick-keep (300 ticks): roots %.1f/tick, kept %.1f (%.0f%% of roots, %.0f%% of time: kept %.2f ms, rerun %.2f ms); rerun by:",
			census.roots / 300.0, census.kept / 300.0, census.roots ? 100.0 * census.kept / census.roots : 0.0,
			census.kept_us + census.rerun_us ? 100.0 * (double)census.kept_us / (double)(census.kept_us + census.rerun_us) : 0.0,
			census.kept_us / 300000.0, census.rerun_us / 300000.0);
		for (k = 1; k < NUMBER_OF_PTICK_ABORTS; k++)
			if (census.aborts[k])
				APPEND(" %s %.1f", abort_names[k], census.aborts[k] / 300.0);
		APPEND("; chain conflicts seeds %lu objects %lu units %lu; replayed/tick %.1f (", census.chain_conflicts[0],
			census.chain_conflicts[1], census.chain_conflicts[2], census.replayed / 300.0);
		for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
			APPEND("%s%s %.1f", k ? " " : "", deferral_names[k], census.deferred[k] / 300.0);
		APPEND("); snapshot %.1f KB/tick", census.snapshot_bytes / 300.0 / 1024.0);
		if (census.trees_too_big)
			APPEND(", trees too big %lu", census.trees_too_big);
		platform_log("%s", line);
		n = 0;
		APPEND("ptick-keep datum_new arrays:");
		for (k = 0; k < CENSUS_NAMES && census.name_counts[k]; k++)
			APPEND(" %s %.1f", census.names[k], census.name_counts[k] / 300.0);
		platform_log("%s", line);
		memset(&census, 0, sizeof(census));
		return;
	}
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
		APPEND("; check %lu items, %lu differ, %lu spec/serial mismatches", census.check_items, census.check_differences, census.spec_mismatches);
	platform_log("%s", line);
	if (soft_mask())
	{
		/* the deferral sets: what each would raise the valid share to */
		static const struct { const char *name; unsigned set; } sets[] = {
			{ "as designed", 0 },
			{ "+sound", 1u << _ptick_abort_sound },
			{ "+creation", (1u << _ptick_abort_datum_new) | (1u << _ptick_abort_datum_delete) | (1u << _ptick_abort_pool) },
			{ "+damage", 1u << _ptick_abort_damage },
			{ "+random", RANDOM_BITS },
			{ "+sound+creation", (1u << _ptick_abort_sound) | (1u << _ptick_abort_datum_new) | (1u << _ptick_abort_datum_delete) | (1u << _ptick_abort_pool) },
			{ "+sound+creation+damage", (1u << _ptick_abort_sound) | (1u << _ptick_abort_datum_new) | (1u << _ptick_abort_datum_delete) | (1u << _ptick_abort_pool) | (1u << _ptick_abort_damage) },
			{ "+all but random", ~(RANDOM_BITS | (1u << _ptick_abort_tree_too_big)) },
			{ "+everything", ~(1u << _ptick_abort_tree_too_big) },
		};
		unsigned k;

		n = 0;
		APPEND("ptick-dry deferrals (valid roots %% / time %%; creation = upper bound):");
		for (k = 0; k < sizeof(sets) / sizeof(sets[0]); k++)
		{
			unsigned long roots;
			unsigned long long us;

			/* (a set with creation in it counts the roots that stopped at
			a creation as if nothing else followed: an upper bound) */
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
	memset(&census, 0, sizeof(census));
}

/* ---------- the guards' side */

static int soft_now;

int halo_ptick_guard(int reason, const char *name)
{
	if (!halo_ptick_speculating)
		return 0;
	if (soft_now & (1 << reason))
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
	return halo_ptick_defer_object(what, NONE);
}

int halo_ptick_defer_reconnect(long object_index, const void *center, float radius, const void *location)
{
	if (!halo_ptick_speculating)
		return 0;
	halo_ptick_defer_object(_ptick_deferred_reconnect, object_index);
	{
		struct deferred_entry *entry = &run.deferred[run.deferred_count - 1];

		entry->center = *(const real_point3d *)center;
		entry->radius = radius;
		entry->location = *(const struct location *)location;
	}
	return 1;
}

int halo_ptick_defer_object(int what, long index)
{
	if (!halo_ptick_speculating)
		return 0;
	if (what >= 0 && what < NUMBER_OF_PTICK_DEFERRALS)
		run.deferred_counts[what]++;
	if (run.deferred_count >= PTICK_DEFERRED_MAXIMUM)
		halo_ptick_guard(_ptick_abort_other, "deferred log full");
	run.deferred[run.deferred_count].what = (short)what;
	run.deferred[run.deferred_count].index = index;
	run.deferred_count++;
	return 1;
}

/* ---------- the tree's snapshot */

static int snapshot_add(long index, int is_light, void *base, unsigned long size, const struct object_header_datum *header)
{
	struct snapshot_entry *entry;

	if (run.count >= PTICK_TREE_MAXIMUM || run.used + size > PTICK_SNAPSHOT_BYTES)
		return 0;
	entry = &run.entries[run.count++];
	entry->index = index;
	entry->is_light = is_light;
	if (header)
		entry->header = *header;
	entry->base = base;
	entry->offset = run.used;
	entry->size = size;
	memcpy(snapshot + run.used, base, size);
	run.used += size;
	return 1;
}

static int tree_add(long object_index)
{
	struct object_header_datum *header;
	struct object_datum *object;
	int k;

	if (object_index == NONE)
		return 1;
	header = object_header_get(object_index);
	if (!header || !header->datum)
		return 1;
	object = header->datum;
	if (!snapshot_add(object_index, 0, object, (unsigned long)header->data_size, header))
		return 0;
	/* the attachments: the lights (their position half is written in the
	update), the looping sounds, effects, contrails and particle systems
	(their function values); an unused slot reads as light 0, which the
	lookups refuse */
	for (k = 0; k < MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT; k++)
	{
		long index = object->object.attachment_indices[k];
		struct data_array *array = NULL;
		void *datum = NULL;
		long size = 0;

		if (index == NONE)
			continue;
		switch (object->object.attachment_types[k])
		{
		case _object_attachment_type_light: datum = halo_ptick_light_datum(index, &size); break;
		case _object_attachment_type_looping_sound: array = game_looping_sound_data; break;
		case _object_attachment_type_effect: array = effect_data; break;
		case _object_attachment_type_contrail: array = contrail_data; break;
		case _object_attachment_type_particle_system: array = particle_systems; break;
		}
		if (array)
		{
			datum = datum_try_and_get(array, index);
			size = array->size;
		}
		if (datum && !snapshot_add(index, 1, datum, (unsigned long)size, NULL))
			return 0;
	}
	/* the children, then this object's next sibling */
	if (!tree_add(object->object.first_child_object_index))
		return 0;
	if (object->object.parent_object_index != NONE && !tree_add(object->object.next_object_index))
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
		struct snapshot_entry *entry = &run.entries[k];

		if (!entry->is_light)
		{
			struct object_header_datum *header = object_header_get(entry->index);

			if (!header || header->datum != entry->base)
				continue;
			/* the datum pointer is the header's; everything else of the
			header is put back, then the datum's bytes */
			header->identifier = entry->header.identifier;
			header->flags = entry->header.flags;
			header->type = entry->header.type;
			header->cluster_index = entry->header.cluster_index;
			header->data_size = entry->header.data_size;
		}
		memcpy(entry->base, snapshot + entry->offset, entry->size);
	}
}

/* ---------- the chains: the global blocks and the seeds */

static void globals_begin(void)
{
	int k;
	long size;
	unsigned long offset = 0;

	run.globals[0].real = halo_ptick_object_globals(&size);
	run.globals[0].size = size;
	run.globals[1].real = halo_ptick_unit_globals(&size);
	run.globals[1].size = size;
	if (!globals_storage)
		globals_storage = (unsigned char *)malloc(4096);
	for (k = 0; k < 2; k++)
	{
		run.globals[k].start = globals_storage + offset;
		offset += (unsigned long)run.globals[k].size;
		run.globals[k].copy = globals_storage + offset;
		offset += (unsigned long)run.globals[k].size;
		if (!run.globals[k].real || offset > 4096)
		{
			run.globals[k].real = NULL;
			continue;
		}
		memcpy(run.globals[k].start, run.globals[k].real, run.globals[k].size);
		memcpy(run.globals[k].copy, run.globals[k].real, run.globals[k].size);
	}
	/* the run works on the private copies */
	if (run.globals[0].real)
		halo_ptick_object_globals_set(run.globals[0].copy);
	if (run.globals[1].real)
		halo_ptick_unit_globals_set(run.globals[1].copy);
	run.seeds_start[0] = run.seeds[0] = get_random_seed();
	run.seeds_start[1] = run.seeds[1] = *get_global_local_random_seed_address();
}

/* the real pointers back (always, after the run) */
static void globals_end(void)
{
	if (run.globals[0].real)
		halo_ptick_object_globals_set(run.globals[0].real);
	if (run.globals[1].real)
		halo_ptick_unit_globals_set(run.globals[1].real);
}

/* the commit's part: the seeds and the blocks folded into the real ones;
0 when a chain moved under the speculation (the item is rerun) */
static int chains_commit(void)
{
	/* (the guards are off here: these are the real seeds) */
	unsigned long *get_global_random_seed_address(void);
	unsigned long *local_seed = get_global_local_random_seed_address();

	if (get_random_seed() != run.seeds_start[0] || *local_seed != run.seeds_start[1])
	{
		census.chain_conflicts[0]++;
		return 0;
	}
	if (run.globals[0].real && !halo_ptick_object_globals_merge(run.globals[0].start, run.globals[0].copy))
	{
		census.chain_conflicts[1]++;
		return 0;
	}
	if (run.globals[1].real && !halo_ptick_unit_globals_merge(run.globals[1].start, run.globals[1].copy))
	{
		census.chain_conflicts[2]++;
		return 0;
	}
	*get_global_random_seed_address() = run.seeds[0];
	*local_seed = run.seeds[1];
	return 1;
}

/* the deferred list halves, in the order the run recorded them */
static void deferred_replay(void)
{
	int k;

	for (k = 0; k < run.deferred_count; k++)
	{
		struct deferred_entry *entry = &run.deferred[k];

		census.replayed++;
		switch (entry->what)
		{
		case _ptick_deferred_reconnect:
			if (entry->index != NONE && object_header_try_and_get(entry->index))
				object_reconnect_to_map_list_half(entry->index, &entry->center, entry->radius, &entry->location);
			break;
		case _ptick_deferred_disconnect:
			if (entry->index != NONE && object_header_try_and_get(entry->index))
				object_disconnect_from_map_list_half(entry->index);
			break;
		case _ptick_deferred_lights:
			if (entry->index != NONE)
				light_reconnect_to_map_list_half(entry->index);
			break;
		case _ptick_deferred_light_disconnect:
			if (entry->index != NONE)
				light_disconnect_from_map_list_half(entry->index);
			break;
		}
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

			if (index >= check_count - 2)
			{
				name = index == check_count - 2 ? "(global random seed)" : "(local random seed)";
				size = 4;
			}
			else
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

/* ---------- the speculative run itself (DRY and KEEP share it) */

/* snapshot + run; returns the abort reason (none = completed). The tree is
NOT restored and the chains' real pointers ARE back: the caller decides */
static int speculate(long object_index, int (*update)(long object_index), int *result, int soft)
{
	run.aborted = 0;
	run.abort_reason = _ptick_abort_none;
	run.abort_name = NULL;
	run.deferred_count = 0;
	memset(run.deferred_counts, 0, sizeof(run.deferred_counts));
	run.soft_hits = 0;
	memset(run.soft_counts, 0, sizeof(run.soft_counts));
	soft_now = soft;
	if (!snapshot_take(object_index))
		return _ptick_abort_tree_too_big;
	census.snapshot_bytes += run.used;
	globals_begin();
	run.phases_mark = halo_objects_phases_mark();
	run.collision_user_depth = global_current_collision_user_depth;
	if (setjmp(run.escape) == 0)
	{
		/* HALO_PTICK_SKIP_RUN=1 (DRY): the A side of a speed-matched A/B -
		the snapshot and restore's cost without the run */
		static int skip = -1;

		if (skip < 0)
			skip = getenv("HALO_PTICK_SKIP_RUN") && atoi(getenv("HALO_PTICK_SKIP_RUN"));
		halo_ptick_speculating = 1;
		*result = skip ? 0 : update(object_index);
		halo_ptick_speculating = 0;
		globals_end();
		return _ptick_abort_none;
	}
	/* the guard's longjmp: whatever the run left open (the phase stack,
	the collision users' stack - a vehicle's update pushes one around its
	physics -, a marker session) */
	halo_ptick_speculating = 0;
	globals_end();
	global_current_collision_user_depth = run.collision_user_depth;
	halo_objects_phases_unwind(run.phases_mark);
	halo_ptick_object_marker_cleanup();
	halo_ptick_cluster_marker_cleanup();
	if (run.abort_reason == _ptick_abort_datum_new || run.abort_reason == _ptick_abort_datum_delete)
		census_name(run.abort_name);
	return run.abort_reason;
}

/* HALO_PTICK_ROOT_TRACE=<file>: the seeds after every root, with the root and what
became of it (both modes: two runs' traces diffed name the root the chains part at) */
static void root_trace(long object_index, short type, const char *what)
{
	static FILE *trace;
	static int state = -1;

	if (state < 0)
	{
		const char *path = getenv("HALO_PTICK_ROOT_TRACE");

		trace = path && *path ? fopen(path, "w") : NULL;
		state = trace != NULL;
	}
	if (trace)
		fprintf(trace, "%ld %lx %s %s %08lx %08lx\n", game_time_get(), (unsigned long)object_index, type_names[type & (CENSUS_TYPES - 1)], what,
			get_random_seed(), *get_global_local_random_seed_address());
}

/* ---------- the DRY run (HALO_PTICK=1) */

void halo_ptick_dry_run(long object_index, short type, int (*update)(long object_index))
{
	unsigned long long started = vita_host_time_us();
	int outcome, result, k;

	census.roots++;
	census.by_type_roots[type & (CENSUS_TYPES - 1)]++;
	census.last_type = type;
	census.last_hits = 0;
	if (check_enabled())
	{
		check_count = halo_tick_hash_allocations_now(check_before, CHECK_ALLOCATIONS - 2);
		check_before[check_count] = get_random_seed();
		check_before[check_count + 1] = *get_global_local_random_seed_address();
	}
	outcome = speculate(object_index, update, &result, soft_mask());
	if (outcome == _ptick_abort_tree_too_big)
	{
		census.trees_too_big++;
		census.aborts[_ptick_abort_tree_too_big]++;
		census.last_outcome = _ptick_abort_tree_too_big;
		census.last_hits = 1u << _ptick_abort_tree_too_big;
		census.bins[census.last_hits]++;
		census.dry_us += vita_host_time_us() - started;
		return;
	}
	/* (CHECK) the speculative result kept aside for the compare with the serial run */
	spec_saved = 0;
	if (check_enabled() && outcome == _ptick_abort_none)
	{
		if (!spec_copy)
			spec_copy = (unsigned char *)malloc(PTICK_SNAPSHOT_BYTES);
		if (spec_copy)
		{
			for (k = 0; k < run.count; k++)
				memcpy(spec_copy + run.entries[k].offset, run.entries[k].base, run.entries[k].size);
			spec_saved = 1;
			/* (soft random: the stand-ins' ends, to compare with the real seeds
			after the serial run - the same draws in the same order leave them equal) */
			spec_seeds_end[0] = run.seeds[0];
			spec_seeds_end[1] = run.seeds[1];
			spec_drew = (soft_mask() & RANDOM_BITS) != 0;
		}
	}
	snapshot_restore();
	for (k = 0; k < 2; k++)
		if (run.globals[k].real)
			memcpy(run.globals[k].real, run.globals[k].start, run.globals[k].size);
	if (check_enabled())
	{
		halo_tick_hash_allocations_now(check_after, CHECK_ALLOCATIONS - 2);
		check_after[check_count] = get_random_seed();
		check_after[check_count + 1] = *get_global_local_random_seed_address();
		check_count += 2;
		check_report(object_index);
		check_count -= 2;
	}
	census.last_outcome = outcome;
	census.last_hits = run.soft_hits | (outcome == _ptick_abort_none ? 0 : 1u << outcome);
	for (k = 0; k < NUMBER_OF_PTICK_ABORTS; k++)
		census.soft_events[k] += run.soft_counts[k];
	if (run.soft_counts[_ptick_abort_random] || run.soft_counts[_ptick_abort_local_random])
	{
		census.drawing_roots++;
		census.random_draws += run.soft_counts[_ptick_abort_random] + run.soft_counts[_ptick_abort_local_random];
	}
	/* "clean" = valid as designed: no side effect at all (soft ones count) */
	if (census.last_hits == 0)
	{
		census.clean++;
		census.by_type_clean[type & (CENSUS_TYPES - 1)]++;
		for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
			census.deferred[k] += run.deferred_counts[k];
	}
	else if (outcome != _ptick_abort_none)
		census.aborts[outcome]++;
	census.bins[census.last_hits]++;
	census.dry_us += vita_host_time_us() - started;
}

void halo_ptick_dry_note_time(long object_index, unsigned long long us)
{
	int slot = census.last_type & (CENSUS_TYPES - 1);

	root_trace(object_index, census.last_type, "serial");
	/* (CHECK) the serial run has just finished: its tree against the speculative
	result, byte for byte, except the cluster reference head the deferred list
	half would have set */
	if (spec_saved)
	{
		static int reports;
		int k;

		spec_saved = 0;
		if (spec_drew && (get_random_seed() != spec_seeds_end[0] || *get_global_local_random_seed_address() != spec_seeds_end[1]))
		{
			census.spec_mismatches++;
			if (reports++ < 40)
				platform_log("ptick-check: tick %ld root %lx %s: the serial run's random draws differ from the speculative run's (global %08lx vs %08lx, local %08lx vs %08lx)",
					game_time_get(), (unsigned long)object_index, type_names[slot], get_random_seed(), spec_seeds_end[0], *get_global_local_random_seed_address(), spec_seeds_end[1]);
		}
		for (k = 0; k < run.count; k++)
		{
			struct snapshot_entry *entry = &run.entries[k];
			unsigned long o, skip = entry->is_light ? ~0UL : (unsigned long)offsetof(struct object_datum, object.first_cluster_reference_index);
			const unsigned char *now = (const unsigned char *)entry->base, *spec = spec_copy + entry->offset;

			if (entry->is_light)
				continue;
			for (o = 0; o < entry->size; o++)
			{
				/* (the cluster reference head the deferred list half sets; the
				marker stamp at 8 and the cached render state index: scratch
				the tick hash masks too) */
				if ((o >= skip && o < skip + 4) || (o >= 8 && o < 12) ||
					(o >= 4 + (unsigned long)offsetof(struct _object_datum, cached_render_state_index) && o < 8 + (unsigned long)offsetof(struct _object_datum, cached_render_state_index)))
					continue;
				if (now[o] != spec[o])
				{
					census.spec_mismatches++;
					if (reports++ < 40)
						platform_log("ptick-check: tick %ld root %lx %s: object %lx (tree entry %d) differs between the speculative and the serial run at datum offset %lu: spec %02x%02x%02x%02x serial %02x%02x%02x%02x",
							game_time_get(), (unsigned long)object_index, type_names[slot], (unsigned long)entry->index, k, o & ~3UL,
							spec[o & ~3UL], spec[(o & ~3UL) + 1], spec[(o & ~3UL) + 2], spec[(o & ~3UL) + 3], now[o & ~3UL], now[(o & ~3UL) + 1], now[(o & ~3UL) + 2], now[(o & ~3UL) + 3]);
					break;
				}
			}
		}
	}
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

/* ---------- KEEP (HALO_PTICK=2): speculate at the serial point, keep when valid */

int halo_ptick_speculate_commit(long object_index, short type, int (*update)(long object_index), int *result)
{
	unsigned long long started = vita_host_time_us();
	int outcome, k;

	census.roots++;
	census.by_type_roots[type & (CENSUS_TYPES - 1)]++;
	/* the random draws are a chain here: drawn from the stand-ins, applied
	at the commit */
	outcome = speculate(object_index, update, result, RANDOM_BITS);
	if (outcome == _ptick_abort_tree_too_big)
	{
		census.trees_too_big++;
		census.aborts[outcome]++;
		census.rerun++;
		return 0;
	}
	if (outcome != _ptick_abort_none || !chains_commit())
	{
		/* restored: the serial update follows on the caller */
		snapshot_restore();
		for (k = 0; k < 2; k++)
			if (run.globals[k].real)
				memcpy(run.globals[k].real, run.globals[k].start, run.globals[k].size);
		if (outcome != _ptick_abort_none)
			census.aborts[outcome]++;
		census.rerun++;
		census.rerun_us += vita_host_time_us() - started;
		last_drop = outcome != _ptick_abort_none ? abort_names[outcome] : "chain";
		if (outcome == _ptick_abort_datum_new || outcome == _ptick_abort_datum_delete || outcome == _ptick_abort_other)
			last_drop = run.abort_name ? run.abort_name : last_drop;
		return 0;
	}
	deferred_replay();
	for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
		census.deferred[k] += run.deferred_counts[k];
	census.kept++;
	root_trace(object_index, type, "kept");
	census.kept_us += vita_host_time_us() - started;
	return 1;
}

/* (objects.c) a root rerun serially after its speculation was dropped, once the rerun is done */
void halo_ptick_rerun_done(long object_index, short type)
{
	char what[64];

	snprintf(what, sizeof(what), "rerun:%s", last_drop);
	root_trace(object_index, type, what);
}

/* (objects.c, as objects_update ends) */
void halo_ptick_objects_update_end(void)
{
	int mode = halo_ptick_mode();

	/* HALO_PTICK_SEED_TRACE=<file>: the two random seeds after every objects_update
	(they are outside the game state the tick hash covers; two runs' traces diffed
	name the first tick the chains part) */
	{
		static FILE *trace;
		static int state = -1;

		if (state < 0)
		{
			const char *path = getenv("HALO_PTICK_SEED_TRACE");

			trace = path && *path ? fopen(path, "w") : NULL;
			state = trace != NULL;
		}
		if (trace)
		{
			fprintf(trace, "%ld %08lx %08lx\n", game_time_get(), get_random_seed(), *get_global_local_random_seed_address());
			if ((game_time_get() & 63) == 0)
				fflush(trace);
		}
	}
	if (mode == 1 || mode == 2)
		census_report(mode);
}
