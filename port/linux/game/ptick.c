/* ptick.c

The parallel game tick's speculation side (ptick.h; the design in
~/halo-test-out/ptick-runs/NOTES.md). This file: the mode switch, the
speculative run of one root's update tree with its snapshot and restore,
the guards' abort (longjmp), the deferrals' record and replay, the chains
(random seeds, the units' globals), the look-ahead window of pending
items with their validation (the read log and the per-object generations,
the query volumes and the relink events, the tree hash), and the census.

A tree = the root object and every descendant (first_child_object_index,
next_object_index): what object_update(root) updates - and the lights
attached to them, whose position half light_reconnect_to_map writes during
the update, and the other attachments (looping sounds, effects, contrails,
particle systems) whose datums the update writes. Its snapshot is each
object's header datum and the whole datum block the header points to
(data_size bytes: the object datum and its header blocks - node matrices,
orientations - which object_header_block_allocate places inside it), each
object's packed bounding sphere (object_bounds_cache.c: the collision walks
read it in the datum's place), and each attachment's datum.

ITEMS: a speculation's state is an item; HALO_PTICK=2 without look-ahead
makes one at the root's serial point and commits it at once (P2a); with
HALO_PTICK_LOOKAHEAD=k the roots after the serial point are speculated into
a FIFO of up to k pending items, each committed when the loop reaches it.
The items' snapshots live in one ring buffer, allocated and freed in the
same order.

GENERATIONS (a side table by absolute object index, not game state): gen[]
moves with the object's own tree's speculative activity (odd while a
speculation of its tree runs), foreign[] with the serial side's writes to
it (its tree's serial update, odd while it runs; a write into it by another
root's serial update - damage, an attach; its creation or deletion), and
final_at[] holds the tick its tree's update was committed in. A read logged
as (object, gen, foreign, gen-touched, saw-final) is valid at the reader's
serial point when foreign is where it was and: the bytes seen were a
speculation's (gen-touched) and that tree is final now with gen unchanged
(the result was kept, in order) - or the tree is final now exactly if it was
final as read (its update did not come between the read and this point: the
serial reader sees the same before or after). */

#include <setjmp.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "cseries.h"
#include "objects/objects.h"
#include "render_epoch.h"
#include "object_bounds_cache.h"
#include "ptick.h"

/* host paths, not the game's (port/linux/include/stdio.h; tick_hash.c does the same) */
#undef fopen

void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void);
/* (game_time.h) the tick */
long game_time_get(void);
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
void halo_ptick_garbage_add(short count);
void *halo_ptick_unit_globals(long *size);
void halo_ptick_unit_globals_set(void *block);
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
unsigned long *get_global_random_seed_address(void);
unsigned long *get_global_local_random_seed_address(void);

int halo_ptick_speculating;
int halo_ptick_logging;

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

/* the random draws are a chain: in KEEP a speculation draws from the
stand-in seeds and the commit applies them (below) */
#define RANDOM_BITS ((1 << _ptick_abort_random) | (1 << _ptick_abort_local_random))

/* ---------- the items */

#define PTICK_TREE_MAXIMUM 48
#define PTICK_RING_BYTES (1024 * 1024)
#define PTICK_DEFERRED_MAXIMUM 128
#define PTICK_READS_MAXIMUM 384
#define PTICK_QUERIES_MAXIMUM 64
#define PTICK_ITEMS_MAXIMUM 64
#define PTICK_EVENTS_MAXIMUM 4096
#define PTICK_CREATED_MAXIMUM 256
#define PTICK_GLOBALS_MAXIMUM 64

enum
{
	_snapshot_object,
	_snapshot_light,
	_snapshot_array_datum
};

struct snapshot_entry
{
	long index;
	int kind;
	struct data_array *array;
	struct object_header_datum header;
	struct object_bounds bounds;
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

struct sphere
{
	real_point3d center;
	real radius;
};

struct read_entry
{
	unsigned short absolute_index;
	/* as read: its tree's speculation had run this tick (the bytes seen are
	a speculation's), and its tree was final already */
	unsigned char gen_touched, saw_final;
	unsigned gen, foreign;
};

enum
{
	_item_free,
	_item_speculated,
	_item_aborted
};

enum
{
	_invalid_none,
	_invalid_aborted,
	_invalid_compacted,
	_invalid_read_overflow,
	_invalid_query_overflow,
	_invalid_event_overflow,
	_invalid_chain_seed,
	_invalid_chain_globals,
	_invalid_tree_hash,
	_invalid_read,
	_invalid_space,
	_invalid_identity,
	_invalid_skipped,
	_invalid_serial_touch,
	NUMBER_OF_INVALID_REASONS
};

static const char *const invalid_names[NUMBER_OF_INVALID_REASONS] = {
	"valid", "aborted", "compacted", "reads_full", "queries_full", "events_full", "seed_chain", "globals_chain",
	"tree_hash", "read", "space", "identity", "skipped", "serial_touch"
};

struct ptick_item
{
	int state;
	long object_index;
	short absolute_index, type;
	int result;
	int outcome;
	const char *abort_name;
	unsigned id;
	unsigned long long started_us, us;
	/* the tree's snapshot, in the ring */
	int count;
	struct snapshot_entry entries[PTICK_TREE_MAXIMUM];
	unsigned long ring_offset, used;
	/* the deferrals this item recorded, in order */
	struct deferred_entry deferred[PTICK_DEFERRED_MAXIMUM];
	int deferred_count;
	unsigned long deferred_counts[NUMBER_OF_PTICK_DEFERRALS];
	/* the chains: the seeds and the units' globals the run started from
	and left */
	unsigned long seeds_start[2], seeds_end[2];
	unsigned char globals_start[PTICK_GLOBALS_MAXIMUM], globals_end[PTICK_GLOBALS_MAXIMUM];
	long globals_size;
	/* the run drew from the seed chain / changed the units' globals: only then
	does its validity depend on the chain's value at its serial point, and only
	then does the commit move the chain */
	int drew, globals_changed;
	short garbage;
	/* the validation's logs */
	struct read_entry reads[PTICK_READS_MAXIMUM];
	int read_count, read_overflow;
	struct sphere queries[PTICK_QUERIES_MAXIMUM];
	int query_count, query_overflow;
	unsigned long event_start;
	unsigned long long tree_hash;
	int compacted;
};

/* the thread's run state (one speculating thread for now) */
static struct
{
	jmp_buf escape;
	int aborted;
	int abort_reason;
	const char *abort_name;
	int phases_mark;
	short collision_user_depth;
	struct ptick_item *item;
	/* HALO_PTICK_SOFT / the chains: the side effects passed over (a bit
	per reason) and the stand-in random seeds (global, local) */
	unsigned soft_hits;
	unsigned long soft_counts[NUMBER_OF_PTICK_ABORTS];
	unsigned long seeds[2];
	unsigned char globals_copy[PTICK_GLOBALS_MAXIMUM];
	void *globals_real;
	long globals_size;
} run;

static unsigned char *ring;
static unsigned long ring_head, ring_tail;
static struct ptick_item *items;
static int item_head, item_count;
static struct ptick_item dry_item;
static unsigned next_item_id;
static int lookahead;
static long scan_absolute_index;
static unsigned long update_serial;

/* the side tables by absolute object index */
static unsigned *gen, *foreign, *own_stamp, *logged_stamp;
static unsigned long *gen_touched_at, *final_at;
static unsigned long table_count;

/* the relink events of this tick */
static struct sphere events[PTICK_EVENTS_MAXIMUM];
static unsigned long event_count, event_overflow_at;

/* the serial run under way on the committer: its tree before, and the
objects made during it */
static struct
{
	int open;
	int logging;
	long object_index;
	int count;
	unsigned short absolute_indices[PTICK_TREE_MAXIMUM];
	int created_count;
	long created[PTICK_CREATED_MAXIMUM];
} serial;

/* (DRY + CHECK) the tree's bytes as the speculative run left them, compared with
the serial run's afterwards: a kept result that would differ */
static unsigned char *spec_copy;
static int spec_saved;
static unsigned long spec_seeds_end[2];
static int spec_drew;
/* (the root trace) why the last speculation was dropped */
static const char *last_drop = "";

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
	/* KEEP: kept, rerun (by reason), replays; the look-ahead's items and
	why they were not kept */
	unsigned long kept, rerun, replayed;
	unsigned long long kept_us, rerun_us, spec_us;
	unsigned long ahead, at_point, invalid[NUMBER_OF_INVALID_REASONS];
	unsigned long reads, queries, events, pending_max, ring_full;
	unsigned long check_verified, check_mismatches, check_tree, check_seeds, check_globals, check_result;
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
	char line[1536];
	int n = 0, k;

	if (++census.ticks % 300 || !log_enabled())
		return;
	if (mode == 2)
	{
		APPEND("ptick-keep (300 ticks): roots %.1f/tick, kept %.1f (%.0f%% of roots, %.0f%% of time: kept %.2f ms, rerun %.2f ms, speculation %.2f ms); rerun by:",
			census.roots / 300.0, census.kept / 300.0, census.roots ? 100.0 * census.kept / census.roots : 0.0,
			census.kept_us + census.rerun_us ? 100.0 * (double)census.kept_us / (double)(census.kept_us + census.rerun_us) : 0.0,
			census.kept_us / 300000.0, census.rerun_us / 300000.0, census.spec_us / 300000.0);
		for (k = 1; k < NUMBER_OF_PTICK_ABORTS; k++)
			if (census.aborts[k])
				APPEND(" %s %.1f", abort_names[k], census.aborts[k] / 300.0);
		APPEND("; replayed/tick %.1f (", census.replayed / 300.0);
		for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
			APPEND("%s%s %.1f", k ? " " : "", deferral_names[k], census.deferred[k] / 300.0);
		APPEND("); snapshot %.1f KB/tick", census.snapshot_bytes / 300.0 / 1024.0);
		if (census.trees_too_big)
			APPEND(", trees too big %lu", census.trees_too_big);
		platform_log("%s", line);
		n = 0;
		APPEND("ptick-keep look-ahead %d: ahead %.1f/tick, at point %.1f, pending max %lu, ring full %lu; invalid/tick:", lookahead,
			census.ahead / 300.0, census.at_point / 300.0, census.pending_max, census.ring_full);
		for (k = 1; k < NUMBER_OF_INVALID_REASONS; k++)
			if (census.invalid[k])
				APPEND(" %s %.2f", invalid_names[k], census.invalid[k] / 300.0);
		APPEND("; reads %.0f/tick, queries %.1f, relink events %.1f", census.reads / 300.0, census.queries / 300.0, census.events / 300.0);
		if (census.check_verified)
			APPEND("; check: %lu kept results verified, %lu would have differed (tree %lu, seeds %lu, globals %lu, result %lu)",
				census.check_verified, census.check_mismatches, census.check_tree, census.check_seeds, census.check_globals, census.check_result);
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

/* ---------- the side tables */

static int tables_ensure(void)
{
	/* (the array's maximum count is a short: a Halo 2 level's array is made
	with more than SHORT_MAX slots and reads negative - taken as the 16 bits
	it is; the absolute indices are 16 bits too) */
	unsigned long count = object_header_data ? (unsigned long)(unsigned short)object_header_data->maximum_count : 0;

	if (!count)
	{
		static int said;

		if (!said++)
			platform_log("ptick: the object header array has no maximum count (%p): the serial loop", (void *)object_header_data);
		return 0;
	}
	if (count != table_count)
	{
		/* (the port's free asserts on NULL: the first call has nothing to free) */
		if (gen) free(gen);
		if (foreign) free(foreign);
		if (own_stamp) free(own_stamp);
		if (logged_stamp) free(logged_stamp);
		if (gen_touched_at) free(gen_touched_at);
		if (final_at) free(final_at);
		gen = (unsigned *)calloc(count, sizeof(*gen));
		foreign = (unsigned *)calloc(count, sizeof(*foreign));
		own_stamp = (unsigned *)calloc(count, sizeof(*own_stamp));
		logged_stamp = (unsigned *)calloc(count, sizeof(*logged_stamp));
		gen_touched_at = (unsigned long *)calloc(count, sizeof(*gen_touched_at));
		final_at = (unsigned long *)calloc(count, sizeof(*final_at));
		if (!gen || !foreign || !own_stamp || !logged_stamp || !gen_touched_at || !final_at)
		{
			static int said;

			if (!said++)
				platform_log("ptick: no memory for the side tables (%lu objects): the serial loop", count);
			table_count = 0;
			return 0;
		}
		table_count = count;
	}
	return 1;
}

static __inline unsigned long absolute_of(long object_index)
{
	return (unsigned long)(object_index & 0xFFFF);
}

static void gen_move(unsigned long absolute_index, unsigned delta)
{
	if (absolute_index < table_count)
	{
		gen[absolute_index] += delta;
		gen_touched_at[absolute_index] = update_serial;
	}
}

static void foreign_move(unsigned long absolute_index, unsigned delta)
{
	if (absolute_index < table_count)
		foreign[absolute_index] += delta;
}

static void final_mark(unsigned long absolute_index)
{
	if (absolute_index < table_count)
		final_at[absolute_index] = update_serial;
}

/* the item's tree (its object entries), each generation moved */
static void tree_gen_move(struct ptick_item *item, unsigned delta)
{
	int k;

	for (k = 0; k < item->count; k++)
		if (item->entries[k].kind == _snapshot_object)
			gen_move(absolute_of(item->entries[k].index), delta);
}

static void tree_final(struct ptick_item *item)
{
	int k;

	for (k = 0; k < item->count; k++)
		if (item->entries[k].kind == _snapshot_object)
			final_mark(absolute_of(item->entries[k].index));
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

int halo_ptick_in_tree(long object_index)
{
	unsigned long absolute_index = absolute_of(object_index);

	if (!run.item || !halo_ptick_speculating)
		return 1;
	return absolute_index < table_count && own_stamp[absolute_index] == run.item->id;
}

int halo_ptick_garbage_counted(void)
{
	if (!halo_ptick_speculating || !run.item)
		return 0;
	run.item->garbage++;
	return 1;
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
		struct deferred_entry *entry = &run.item->deferred[run.item->deferred_count - 1];

		entry->center = *(const real_point3d *)center;
		entry->radius = radius;
		entry->location = *(const struct location *)location;
	}
	return 1;
}

int halo_ptick_defer_object(int what, long index)
{
	struct ptick_item *item = run.item;

	if (!halo_ptick_speculating || !item)
		return 0;
	if (what >= 0 && what < NUMBER_OF_PTICK_DEFERRALS)
		item->deferred_counts[what]++;
	if (item->deferred_count >= PTICK_DEFERRED_MAXIMUM)
		halo_ptick_guard(_ptick_abort_other, "deferred log full");
	item->deferred[item->deferred_count].what = (short)what;
	item->deferred[item->deferred_count].index = index;
	item->deferred_count++;
	return 1;
}

/* ---------- the validation's logs */

static void serial_touches(unsigned long absolute_index);

void halo_ptick_read_note(long object_index)
{
	struct ptick_item *item = run.item;
	unsigned long absolute_index = absolute_of(object_index);

	if (absolute_index >= table_count)
		return;
	if (!item || !halo_ptick_speculating)
	{
		/* a SERIAL run on the committer reads live memory: an object of a
		pending speculation (a higher root, speculated ahead) would be read
		after its update where the serial order has it before - that item is
		dropped here, its tree put back, before the read goes on (the same for
		a write into it: every writer reads first) */
		if (serial.logging && own_stamp[absolute_index])
			serial_touches(absolute_index);
		return;
	}
	if (own_stamp[absolute_index] == item->id || logged_stamp[absolute_index] == item->id)
		return;
	logged_stamp[absolute_index] = item->id;
	if (item->read_count < PTICK_READS_MAXIMUM)
	{
		struct read_entry *entry = &item->reads[item->read_count++];

		entry->absolute_index = (unsigned short)absolute_index;
		entry->gen_touched = gen_touched_at[absolute_index] == update_serial;
		entry->saw_final = final_at[absolute_index] == update_serial;
		entry->gen = gen[absolute_index];
		entry->foreign = foreign[absolute_index];
	}
	else
		item->read_overflow = 1;
}

static void query_add(const real_point3d *center, real radius)
{
	struct ptick_item *item = run.item;

	if (!item || !halo_ptick_speculating)
		return;
	if (item->query_count < PTICK_QUERIES_MAXIMUM)
	{
		item->queries[item->query_count].center = *center;
		item->queries[item->query_count].radius = radius;
		item->query_count++;
	}
	else
		item->query_overflow = 1;
}

void halo_ptick_query_sphere(const void *center, float radius)
{
	query_add((const real_point3d *)center, radius);
}

void halo_ptick_query_segment(const void *point, const void *vector)
{
	const real_point3d *p = (const real_point3d *)point;
	const real_vector3d *v = (const real_vector3d *)vector;
	real_point3d center;
	real radius;

	if (!run.item || !halo_ptick_speculating)
		return;
	center.x = p->x + 0.5f * v->i;
	center.y = p->y + 0.5f * v->j;
	center.z = p->z + 0.5f * v->k;
	radius = 0.5f * (real)sqrt((double)(v->i * v->i + v->j * v->j + v->k * v->k));
	query_add(&center, radius);
}

void halo_ptick_relink_event(const void *center, float radius)
{
	if (halo_ptick_speculating || !lookahead)
		return;
	if (event_count < PTICK_EVENTS_MAXIMUM)
	{
		events[event_count].center = *(const real_point3d *)center;
		events[event_count].radius = radius;
	}
	else if (!event_overflow_at)
		event_overflow_at = event_count;
	event_count++;
}

void halo_ptick_touch(long object_index)
{
	if (halo_ptick_speculating || !lookahead)
		return;
	foreign_move(absolute_of(object_index), 2);
}

void halo_ptick_object_created(long object_index)
{
	unsigned long absolute_index = absolute_of(object_index);

	if (halo_ptick_speculating || !lookahead || absolute_index >= table_count)
		return;
	if (serial.open && serial.created_count < PTICK_CREATED_MAXIMUM)
	{
		/* in flight with the serial run that makes it; final at its end */
		foreign_move(absolute_index, 1);
		serial.created[serial.created_count++] = object_index;
	}
	else
	{
		foreign_move(absolute_index, 2);
		final_mark(absolute_index);
	}
}

void halo_ptick_object_deleted(long object_index)
{
	if (halo_ptick_speculating || !lookahead)
		return;
	foreign_move(absolute_of(object_index), 2);
}

void halo_ptick_pool_compacted(void)
{
	int k;

	if (!items)
		return;
	for (k = 0; k < item_count; k++)
		items[(item_head + k) % PTICK_ITEMS_MAXIMUM].compacted = 1;
}

/* ---------- the tree's snapshot (in the ring) */

static int snapshot_add(struct ptick_item *item, long index, int kind, struct data_array *array, void *base, unsigned long size,
	const struct object_header_datum *header, unsigned long limit)
{
	struct snapshot_entry *entry;

	if (item->count >= PTICK_TREE_MAXIMUM || item->used + size > limit)
		return 0;
	entry = &item->entries[item->count++];
	entry->index = index;
	entry->kind = kind;
	entry->array = array;
	if (header)
		entry->header = *header;
	if (kind == _snapshot_object && absolute_of(index) < OBJECT_BOUNDS_CACHE_ENTRIES)
		entry->bounds = object_bounds_cache[absolute_of(index)];
	entry->offset = item->ring_offset + item->used;
	entry->size = size;
	memcpy(ring + entry->offset, base, size);
	item->used += size;
	return 1;
}

static int tree_add(struct ptick_item *item, long object_index, unsigned long limit)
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
	if (!snapshot_add(item, object_index, _snapshot_object, NULL, object, (unsigned long)header->data_size, header, limit))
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
		int kind = _snapshot_array_datum;

		/* (an unused slot: NONE, or an index with no identifier - datum_try_and_get
		does not refuse an asked identifier of 0, so "light 0" would read as the
		live light #0 and join every tree: restored later, its old cluster
		reference head pointed to freed references) */
		if (index == NONE || (index & 0xFFFF0000L) == 0)
			continue;
		switch (object->object.attachment_types[k])
		{
		case _object_attachment_type_light: datum = halo_ptick_light_datum(index, &size); kind = _snapshot_light; break;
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
		if (datum && !snapshot_add(item, index, kind, array, datum, (unsigned long)size, NULL, limit))
			return 0;
	}
	/* the children, then this object's next sibling */
	if (!tree_add(item, object->object.first_child_object_index, limit))
		return 0;
	if (object->object.parent_object_index != NONE && !tree_add(item, object->object.next_object_index, limit))
		return 0;
	return 1;
}

/* the ring: the items free their snapshots in the order they took them */
static int snapshot_take(struct ptick_item *item, long object_index)
{
	unsigned long start, limit, other_start = 0, other_limit = 0;

	if (!ring)
		ring = (unsigned char *)malloc(PTICK_RING_BYTES);
	if (!ring)
		return 0;
	if (item_count == 0)
		ring_head = ring_tail = 0;
	start = ring_tail;
	if (ring_tail >= ring_head)
	{
		limit = PTICK_RING_BYTES - ring_tail;
		other_limit = ring_head;
	}
	else
		limit = ring_head - ring_tail;
	item->count = 0;
	item->used = 0;
	item->ring_offset = start;
	if (!tree_add(item, object_index, limit))
	{
		static int reports;
		int entries_full = item->count >= PTICK_TREE_MAXIMUM;

		if (!entries_full && other_limit > limit)
		{
			item->count = 0;
			item->used = 0;
			item->ring_offset = other_start;
			if (tree_add(item, object_index, other_limit))
			{
				ring_tail = item->ring_offset + item->used;
				return 1;
			}
			entries_full = item->count >= PTICK_TREE_MAXIMUM;
		}
		if (!entries_full)
			census.ring_full++;
		if (log_enabled() && reports++ < 10)
			platform_log("ptick-ring: tick %ld root %lx: snapshot %s (entries %d, %lu bytes so far; ring head %lu tail %lu, %d pending, limits %lu/%lu)",
				game_time_get(), (unsigned long)object_index, entries_full ? "has too many entries" : "does not fit the ring",
				item->count, item->used, ring_head, ring_tail, item_count, limit, other_limit);
		return 0;
	}
	ring_tail = item->ring_offset + item->used;
	return 1;
}

/* an entry's datum now: NULL when the object or attachment is gone (its
slot freed, or another's - the identifier says) */
static void *entry_base(struct snapshot_entry *entry, struct object_header_datum **header_out)
{
	if (entry->kind == _snapshot_object)
	{
		struct object_header_datum *header = object_header_try_and_get(entry->index);

		if (header_out)
			*header_out = header;
		if (!header || !header->datum || (unsigned long)header->data_size != entry->size)
			return NULL;
		return header->datum;
	}
	if (header_out)
		*header_out = NULL;
	if (entry->kind == _snapshot_light)
	{
		long size;

		return halo_ptick_light_datum(entry->index, &size);
	}
	return datum_try_and_get(entry->array, entry->index);
}

static void snapshot_restore(struct ptick_item *item)
{
	int k;

	for (k = 0; k < item->count; k++)
	{
		struct snapshot_entry *entry = &item->entries[k];
		struct object_header_datum *header;
		void *base = entry_base(entry, &header);

		if (!base)
			continue;
		if (entry->kind == _snapshot_object)
		{
			/* the datum pointer is the header's; everything else of the
			header is put back, then the datum's bytes, then the packed sphere */
			header->identifier = entry->header.identifier;
			header->flags = entry->header.flags;
			header->type = entry->header.type;
			header->cluster_index = entry->header.cluster_index;
			header->data_size = entry->header.data_size;
			if (absolute_of(entry->index) < OBJECT_BOUNDS_CACHE_ENTRIES)
				object_bounds_cache[absolute_of(entry->index)] = entry->bounds;
		}
		memcpy(base, ring + entry->offset, entry->size);
	}
}

/* the tree's bytes as they are: the objects' datums (less the marker stamp
and the render's cached state index, scratch the tick hash masks too) and
their headers' fields, the attachments' datums; a gone entry hashes as such */
static unsigned long long tree_hash(struct ptick_item *item)
{
	unsigned long long hash = 14695981039346656037ULL;
	int k;

	for (k = 0; k < item->count; k++)
	{
		struct snapshot_entry *entry = &item->entries[k];
		struct object_header_datum *header;
		const unsigned char *base = (const unsigned char *)entry_base(entry, &header);
		unsigned long o, skip_from = ~0UL, skip_to = 0, skip2_from = ~0UL, skip2_to = 0;

		hash ^= (unsigned long long)(unsigned long)entry->index;
		hash *= 0x100000001B3ULL;
		if (!base)
		{
			hash ^= 0xDEADULL;
			hash *= 0x100000001B3ULL;
			continue;
		}
		if (entry->kind == _snapshot_object)
		{
			hash ^= (unsigned long long)(unsigned short)header->flags | ((unsigned long long)(unsigned short)header->cluster_index << 16) |
				((unsigned long long)(unsigned short)header->type << 32);
			hash *= 0x100000001B3ULL;
			skip_from = offsetof(struct object_datum, object.magic_number);
			skip_to = skip_from + sizeof(long);
			skip2_from = offsetof(struct object_datum, object.cached_render_state_index);
			skip2_to = skip2_from + sizeof(long);
		}
		for (o = 0; o + 4 <= entry->size; o += 4)
		{
			unsigned word;

			if ((o >= skip_from && o < skip_to) || (o >= skip2_from && o < skip2_to))
				continue;
			memcpy(&word, base + o, 4);
			hash ^= word;
			hash *= 0x100000001B3ULL;
		}
		for (; o < entry->size; o++)
		{
			hash ^= base[o];
			hash *= 0x100000001B3ULL;
		}
	}
	return hash;
}

/* ---------- the items' FIFO */

/* an item's fields for a root (the ring's or the stand-alone one) */
static void item_init(struct ptick_item *item, long object_index, long absolute_index, short type)
{
	memset(item, 0, offsetof(struct ptick_item, entries));
	item->object_index = object_index;
	item->absolute_index = (short)absolute_index;
	item->type = type;
	item->deferred_count = 0;
	item->read_count = item->read_overflow = 0;
	item->query_count = item->query_overflow = 0;
	item->compacted = 0;
	item->garbage = 0;
	memset(item->deferred_counts, 0, sizeof(item->deferred_counts));
}

static struct ptick_item *item_at(int position)
{
	return &items[(item_head + position) % PTICK_ITEMS_MAXIMUM];
}

static struct ptick_item *item_push(void)
{
	struct ptick_item *item;

	if (!items)
		items = (struct ptick_item *)calloc(PTICK_ITEMS_MAXIMUM, sizeof(*items));
	if (!items || item_count >= PTICK_ITEMS_MAXIMUM - 1)
		return NULL;
	item = item_at(item_count);
	item_count++;
	if (item_count > (int)census.pending_max)
		census.pending_max = item_count;
	return item;
}

/* an item's objects no longer stamped as its own (a nonzero stamp means
"in a pending speculation's tree") */
static void item_unstamp(struct ptick_item *item)
{
	int k;

	for (k = 0; k < item->count; k++)
		if (item->entries[k].kind == _snapshot_object && absolute_of(item->entries[k].index) < table_count &&
			own_stamp[absolute_of(item->entries[k].index)] == item->id)
			own_stamp[absolute_of(item->entries[k].index)] = 0;
}

/* the oldest item freed (the ring's head moves to the next one) */
static void item_pop_head(void)
{
	if (!item_count)
		return;
	item_unstamp(item_at(0));
	item_at(0)->state = _item_free;
	item_head = (item_head + 1) % PTICK_ITEMS_MAXIMUM;
	item_count--;
	if (!item_count)
		ring_head = ring_tail = 0;
	else
		ring_head = item_at(0)->ring_offset;
}

/* the newest item freed (its speculation never completed) */
static void item_pop_tail(void)
{
	struct ptick_item *item;

	if (!item_count)
		return;
	item = item_at(item_count - 1);
	item_unstamp(item);
	item->state = _item_free;
	ring_tail = item->ring_offset;
	item_count--;
	if (!item_count)
		ring_head = ring_tail = 0;
}

/* ---------- the chains: the units' globals and the seeds */

/* the run's starting values: the chain's value at this item's serial point
as predicted - the newest pending speculation's end, or the real values */
static void chains_begin(struct ptick_item *item)
{
	struct ptick_item *seed_source = NULL, *globals_source = NULL;
	long size;
	int k;

	/* the chain's value at this item's serial point, as predicted: the real
	value moved by the pending items before it that will move it - the
	newest one's end (a pending item that drew nothing leaves the chain as
	it found it; an aborted one is rerun serially, its draws unknown: the
	prediction then stands on what came before it) */
	if (item_count >= 1 && item_at(item_count - 1) == item)
		for (k = item_count - 2; k >= 0 && (!seed_source || !globals_source); k--)
		{
			struct ptick_item *pending = item_at(k);

			if (pending->state != _item_speculated)
				continue;
			if (!seed_source && pending->drew)
				seed_source = pending;
			if (!globals_source && pending->globals_changed)
				globals_source = pending;
		}
	run.globals_real = halo_ptick_unit_globals(&size);
	run.globals_size = size <= PTICK_GLOBALS_MAXIMUM ? size : 0;
	item->globals_size = run.globals_size;
	item->garbage = 0;
	item->drew = item->globals_changed = 0;
	if (seed_source)
	{
		item->seeds_start[0] = seed_source->seeds_end[0];
		item->seeds_start[1] = seed_source->seeds_end[1];
	}
	else
	{
		item->seeds_start[0] = get_random_seed();
		item->seeds_start[1] = *get_global_local_random_seed_address();
	}
	if (globals_source)
		memcpy(item->globals_start, globals_source->globals_end, PTICK_GLOBALS_MAXIMUM);
	else if (run.globals_size)
		memcpy(item->globals_start, run.globals_real, run.globals_size);
	run.seeds[0] = item->seeds_start[0];
	run.seeds[1] = item->seeds_start[1];
	if (run.globals_size)
	{
		memcpy(run.globals_copy, item->globals_start, run.globals_size);
		/* the run works on the private copy */
		halo_ptick_unit_globals_set(run.globals_copy);
	}
}

/* the real pointers back (always, after the run) */
static void chains_end(struct ptick_item *item)
{
	if (run.globals_size)
	{
		halo_ptick_unit_globals_set(run.globals_real);
		memcpy(item->globals_end, run.globals_copy, run.globals_size);
		item->globals_changed = memcmp(item->globals_start, item->globals_end, run.globals_size) != 0;
	}
	item->seeds_end[0] = run.seeds[0];
	item->seeds_end[1] = run.seeds[1];
	item->drew = run.soft_counts[_ptick_abort_random] || run.soft_counts[_ptick_abort_local_random];
}

/* at the commit: are the real values where the run started from? */
/* (a run that drew nothing is the same whatever the seeds; a unit's run
reads the units' globals - the time budget - whether or not it changes them,
so every unit is checked against them; the others never read them) */
static int chains_valid(struct ptick_item *item)
{
	static int reports;

	if (item->drew && (get_random_seed() != item->seeds_start[0] || *get_global_local_random_seed_address() != item->seeds_start[1]))
	{
		if (log_enabled() && reports++ < 10)
			platform_log("ptick-chain: tick %ld root %lx: seeds %08lx/%08lx at the point, the run started from %08lx/%08lx",
				game_time_get(), (unsigned long)item->object_index, get_random_seed(), *get_global_local_random_seed_address(),
				item->seeds_start[0], item->seeds_start[1]);
		return _invalid_chain_seed;
	}
	if (item->globals_size && (item->globals_changed || item->type == 0 || item->type == 1) &&
		memcmp(item->globals_start, run.globals_real, item->globals_size) != 0)
		return _invalid_chain_globals;
	return _invalid_none;
}

static void chains_apply(struct ptick_item *item)
{
	if (item->drew)
	{
		*get_global_random_seed_address() = item->seeds_end[0];
		*get_global_local_random_seed_address() = item->seeds_end[1];
	}
	if (item->globals_size && item->globals_changed)
		memcpy(run.globals_real, item->globals_end, item->globals_size);
	if (item->garbage)
		halo_ptick_garbage_add(item->garbage);
}

/* the deferred list halves, in the order the run recorded them; a
disconnect's old place in the lists was the object's sphere before the
update (the snapshot's), an event for the pending readers */
static void deferred_replay(struct ptick_item *item)
{
	int k;

	for (k = 0; k < item->deferred_count; k++)
	{
		struct deferred_entry *entry = &item->deferred[k];

		census.replayed++;
		switch (entry->what)
		{
		case _ptick_deferred_reconnect:
			if (entry->index != NONE && object_header_try_and_get(entry->index))
				object_reconnect_to_map_list_half(entry->index, &entry->center, entry->radius, &entry->location);
			break;
		case _ptick_deferred_disconnect:
			if (entry->index != NONE && object_header_try_and_get(entry->index))
			{
				int e;

				for (e = 0; e < item->count; e++)
					if (item->entries[e].kind == _snapshot_object && item->entries[e].index == entry->index)
					{
						const struct object_datum *before = (const struct object_datum *)(ring + item->entries[e].offset);

						halo_ptick_relink_event(&before->object.bounding_sphere_center, before->object.bounding_sphere_radius);
						break;
					}
				object_disconnect_from_map_list_half(entry->index);
			}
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

/* ---------- HALO_PTICK_CHECK: the whole game state before and after (DRY) */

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

/* snapshot + run; returns the abort reason (none = completed). On an abort
the tree IS restored; the chains' real pointers are back either way */
static int speculate(struct ptick_item *item, int (*update)(long object_index), int soft)
{
	int k;

	run.aborted = 0;
	run.abort_reason = _ptick_abort_none;
	run.abort_name = NULL;
	run.soft_hits = 0;
	memset(run.soft_counts, 0, sizeof(run.soft_counts));
	soft_now = soft;
	run.item = item;
	item->id = ++next_item_id;
	item->outcome = _ptick_abort_none;
	item->abort_name = NULL;
	item->started_us = vita_host_time_us();
	if (!snapshot_take(item, item->object_index))
	{
		run.item = NULL;
		return _ptick_abort_tree_too_big;
	}
	census.snapshot_bytes += item->used;
	for (k = 0; k < item->count; k++)
		if (item->entries[k].kind == _snapshot_object && absolute_of(item->entries[k].index) < table_count)
			own_stamp[absolute_of(item->entries[k].index)] = item->id;
	tree_gen_move(item, 1);
	item->event_start = event_count;
	chains_begin(item);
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
		halo_ptick_logging = lookahead > 0;
		item->result = skip ? 0 : update(item->object_index);
		halo_ptick_speculating = 0;
		halo_ptick_logging = 0;
		chains_end(item);
		if (lookahead > 0)
			item->tree_hash = tree_hash(item);
		tree_gen_move(item, 1);
		item->state = _item_speculated;
		item->us = vita_host_time_us() - item->started_us;
		census.spec_us += item->us;
		run.item = NULL;
		return _ptick_abort_none;
	}
	/* the guard's longjmp: whatever the run left open (the phase stack,
	the collision users' stack - a vehicle's update pushes one around its
	physics -, a marker session) */
	halo_ptick_speculating = 0;
	halo_ptick_logging = 0;
	chains_end(item);
	global_current_collision_user_depth = run.collision_user_depth;
	halo_objects_phases_unwind(run.phases_mark);
	halo_ptick_object_marker_cleanup();
	halo_ptick_cluster_marker_cleanup();
	if (run.abort_reason == _ptick_abort_datum_new || run.abort_reason == _ptick_abort_datum_delete)
		census_name(run.abort_name);
	snapshot_restore(item);
	tree_gen_move(item, 1);
	item->outcome = run.abort_reason;
	item->abort_name = run.abort_name;
	item->state = _item_aborted;
	item->us = vita_host_time_us() - item->started_us;
	census.spec_us += item->us;
	run.item = NULL;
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
	struct ptick_item *item = &dry_item;
	int outcome, k;

	if (!tables_ensure())
		return;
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
	item_count = 0;
	item_init(item, object_index, (long)absolute_of(object_index), type);
	outcome = speculate(item, update, soft_mask());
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
			spec_copy = (unsigned char *)malloc(PTICK_RING_BYTES);
		if (spec_copy)
		{
			for (k = 0; k < item->count; k++)
			{
				void *base = entry_base(&item->entries[k], NULL);

				if (base)
					memcpy(spec_copy + item->entries[k].offset, base, item->entries[k].size);
			}
			spec_saved = 1;
			/* (soft random: the stand-ins' ends, to compare with the real seeds
			after the serial run - the same draws in the same order leave them equal) */
			spec_seeds_end[0] = item->seeds_end[0];
			spec_seeds_end[1] = item->seeds_end[1];
			spec_drew = (soft_mask() & RANDOM_BITS) != 0;
		}
	}
	if (outcome == _ptick_abort_none)
		snapshot_restore(item);
	ring_head = ring_tail = 0;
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
			census.deferred[k] += item->deferred_counts[k];
	}
	else if (outcome != _ptick_abort_none)
		census.aborts[outcome]++;
	census.bins[census.last_hits]++;
	census.dry_us += vita_host_time_us() - started;
}

/* the speculative tree against the serial run's, byte for byte, except
the cluster reference head the deferred list half would have set, the
marker stamp and the cached render state index (scratch the tick hash masks
too). Returns the number of differing entries; what: for the log */
static int spec_compare(struct ptick_item *item, const unsigned char *copy, long object_index, short type, const char *what)
{
	static int reports;
	int k, differ = 0;

	for (k = 0; k < item->count; k++)
	{
		struct snapshot_entry *entry = &item->entries[k];
		unsigned long o, skip = (unsigned long)offsetof(struct object_datum, object.first_cluster_reference_index);
		const unsigned char *now = (const unsigned char *)entry_base(entry, NULL), *spec = copy + entry->offset;

		if (entry->kind != _snapshot_object || !now)
			continue;
		for (o = 0; o < entry->size; o++)
		{
			if ((o >= skip && o < skip + 4) ||
				(o >= (unsigned long)offsetof(struct object_datum, object.magic_number) && o < (unsigned long)offsetof(struct object_datum, object.magic_number) + 4) ||
				(o >= (unsigned long)offsetof(struct object_datum, object.cached_render_state_index) && o < (unsigned long)offsetof(struct object_datum, object.cached_render_state_index) + 4))
				continue;
			if (now[o] != spec[o])
			{
				differ++;
				if (reports++ < 40)
					platform_log("ptick-check: tick %ld root %lx %s: object %lx (tree entry %d) differs between the %s run at datum offset %lu: spec %02x%02x%02x%02x serial %02x%02x%02x%02x",
						game_time_get(), (unsigned long)object_index, type_names[type & (CENSUS_TYPES - 1)], (unsigned long)entry->index, k, what, o & ~3UL,
						spec[o & ~3UL], spec[(o & ~3UL) + 1], spec[(o & ~3UL) + 2], spec[(o & ~3UL) + 3], now[o & ~3UL], now[(o & ~3UL) + 1], now[(o & ~3UL) + 2], now[(o & ~3UL) + 3]);
				break;
			}
		}
	}
	return differ;
}

void halo_ptick_dry_note_time(long object_index, unsigned long long us)
{
	int slot = census.last_type & (CENSUS_TYPES - 1);

	root_trace(object_index, census.last_type, "serial");
	/* (CHECK) the serial run has just finished: its tree against the speculative result */
	if (spec_saved)
	{
		static int reports;

		spec_saved = 0;
		if (spec_drew && (get_random_seed() != spec_seeds_end[0] || *get_global_local_random_seed_address() != spec_seeds_end[1]))
		{
			census.spec_mismatches++;
			if (reports++ < 40)
				platform_log("ptick-check: tick %ld root %lx %s: the serial run's random draws differ from the speculative run's (global %08lx vs %08lx, local %08lx vs %08lx)",
					game_time_get(), (unsigned long)object_index, type_names[slot], get_random_seed(), spec_seeds_end[0], *get_global_local_random_seed_address(), spec_seeds_end[1]);
		}
		census.spec_mismatches += spec_compare(&dry_item, spec_copy, object_index, census.last_type, "speculative and the serial");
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

/* ---------- KEEP (HALO_PTICK=2): the serial side of the loop */

void halo_ptick_objects_update_begin(int allow_lookahead)
{
	const char *setting;

	if (halo_ptick_mode() != 2)
	{
		lookahead = 0;
		return;
	}
	update_serial++;
	setting = HALO_ENV_ONCE("HALO_PTICK_LOOKAHEAD");
	lookahead = setting ? atoi(setting) : 0;
	if (lookahead < 0)
		lookahead = 0;
	if (lookahead > PTICK_ITEMS_MAXIMUM - 2)
		lookahead = PTICK_ITEMS_MAXIMUM - 2;
	if (!allow_lookahead && lookahead)
	{
		static int said;

		if (!said++)
			platform_log("ptick: look-ahead off on this level (the roots are bracketed by Halo 2's object sleep)");
		lookahead = 0;
	}
	if (!tables_ensure())
		lookahead = 0;
	event_count = 0;
	event_overflow_at = 0;
	scan_absolute_index = 0;
	serial.open = 0;
	item_head = 0;
	item_count = 0;
	ring_head = ring_tail = 0;
}

/* the objects of a tree as it is now (for the serial side's bookkeeping) */
static int tree_list(long object_index, unsigned short *out, int count, int maximum)
{
	struct object_header_datum *header;
	struct object_datum *object;

	while (object_index != NONE && count < maximum)
	{
		header = object_header_try_and_get(object_index);
		if (!header || !header->datum)
			break;
		object = header->datum;
		out[count++] = (unsigned short)absolute_of(object_index);
		count = tree_list(object->object.first_child_object_index, out, count, maximum);
		if (object->object.parent_object_index == NONE)
			break;
		object_index = object->object.next_object_index;
	}
	return count;
}

/* a serial update of a root is about to run on the committer */
static void serial_begin(long object_index)
{
	int k;

	if (!lookahead)
		return;
	serial.open = 1;
	serial.object_index = object_index;
	serial.created_count = 0;
	serial.count = tree_list(object_index, serial.absolute_indices, 0, PTICK_TREE_MAXIMUM);
	for (k = 0; k < serial.count; k++)
		foreign_move(serial.absolute_indices[k], 1);
	serial.logging = item_count > 0;
	halo_ptick_logging = serial.logging;
}

/* (the read hook, during a serial run) the pending item whose tree holds the
object is dropped in place: restored, marked for its own serial run */
static void serial_touches(unsigned long absolute_index)
{
	unsigned id = own_stamp[absolute_index];
	static int inside;
	int k;

	/* (the restore below looks headers up through the same hook) */
	if (inside)
		return;
	inside = 1;
	for (k = 0; k < item_count; k++)
	{
		struct ptick_item *item = item_at(k);

		if (item->id != id)
			continue;
		item_unstamp(item);
		if (item->state == _item_speculated)
		{
			snapshot_restore(item);
			tree_gen_move(item, 2);
			item->state = _item_aborted;
			item->outcome = _ptick_abort_other;
			item->abort_name = "serial touch";
		}
		inside = 0;
		return;
	}
	/* (no pending item has it: a stale stamp) */
	own_stamp[absolute_index] = 0;
	inside = 0;
}

static void serial_end(long object_index)
{
	unsigned short after[PTICK_TREE_MAXIMUM];
	int k, j, after_count;

	if (!lookahead || !serial.open)
		return;
	serial.open = 0;
	serial.logging = 0;
	halo_ptick_logging = 0;
	for (k = 0; k < serial.count; k++)
	{
		foreign_move(serial.absolute_indices[k], 1);
		final_mark(serial.absolute_indices[k]);
	}
	/* the objects the update brought into the tree (an attach) */
	after_count = tree_list(object_index, after, 0, PTICK_TREE_MAXIMUM);
	for (k = 0; k < after_count; k++)
	{
		for (j = 0; j < serial.count; j++)
			if (serial.absolute_indices[j] == after[k])
				break;
		if (j == serial.count)
		{
			foreign_move(after[k], 2);
			final_mark(after[k]);
		}
	}
	for (k = 0; k < serial.created_count; k++)
	{
		foreign_move(absolute_of(serial.created[k]), 1);
		final_mark(absolute_of(serial.created[k]));
	}
}

/* an item's validity at its serial point (V1-V4 and the chains) */
static int item_validate(struct ptick_item *item, long object_index)
{
	int k, e, reason;

	if (item->state != _item_speculated)
		return item->abort_name && !strcmp(item->abort_name, "serial touch") ? _invalid_serial_touch : _invalid_aborted;
	if (item->object_index != object_index)
		return _invalid_identity;
	if (item->compacted)
		return _invalid_compacted;
	if (item->read_overflow)
		return _invalid_read_overflow;
	if (item->query_overflow)
		return _invalid_query_overflow;
	reason = chains_valid(item);
	if (reason)
		return reason;
	if (!lookahead)
		return _invalid_none;
	/* V4: nothing wrote into the tree since the run */
	if (tree_hash(item) != item->tree_hash)
		return _invalid_tree_hash;
	/* V2: every object read outside the tree is in the serial order's state:
	no serial write into it since (foreign); the bytes of a speculation seen
	were kept, in order (its tree final now, gen unchanged); otherwise its
	tree's update did not come between the read and this point (final as it
	was when read: before it = the serial reader's "before", after it = its
	update came later or never) */
	for (k = 0; k < item->read_count; k++)
	{
		struct read_entry *read = &item->reads[k];
		unsigned long a = read->absolute_index;
		int final = final_at[a] == update_serial;

		if (foreign[a] != read->foreign || (read->foreign & 1))
			return _invalid_read;
		if (read->gen_touched)
		{
			if (!final || gen[a] != read->gen || (read->gen & 1))
				return _invalid_read;
		}
		else if (final != read->saw_final)
			return _invalid_read;
	}
	/* V3: no relink since the run within reach of a query */
	if (event_overflow_at && item->event_start < event_count && (item->query_count || item->read_count))
		return _invalid_event_overflow;
	for (e = (int)item->event_start; e < (int)event_count && e < PTICK_EVENTS_MAXIMUM; e++)
	{
		for (k = 0; k < item->query_count; k++)
		{
			real dx = events[e].center.x - item->queries[k].center.x;
			real dy = events[e].center.y - item->queries[k].center.y;
			real dz = events[e].center.z - item->queries[k].center.z;
			real reach = events[e].radius + item->queries[k].radius + 0.01f;

			if (dx * dx + dy * dy + dz * dz <= reach * reach)
				return _invalid_space;
		}
	}
	return _invalid_none;
}

/* a pending item not kept: its tree put back as before the speculation */
static void item_drop(struct ptick_item *item, int reason)
{
	if (item->state == _item_speculated)
	{
		snapshot_restore(item);
		tree_gen_move(item, 2);
	}
	census.invalid[reason]++;
	if (item->state == _item_aborted && item->abort_name != NULL && !strcmp(item->abort_name, "serial touch"))
		last_drop = "serial_touch";
	else if (item->state == _item_aborted)
	{
		census.aborts[item->outcome]++;
		last_drop = abort_names[item->outcome];
		if (item->outcome == _ptick_abort_datum_new || item->outcome == _ptick_abort_datum_delete || item->outcome == _ptick_abort_other)
			last_drop = item->abort_name ? item->abort_name : last_drop;
	}
	else
		last_drop = invalid_names[reason];
}

/* a valid item kept: the deferred list halves replayed, the chains
applied, the tree final */
static void item_commit(struct ptick_item *item, short type)
{
	int k;

	deferred_replay(item);
	chains_apply(item);
	tree_final(item);
	for (k = 0; k < NUMBER_OF_PTICK_DEFERRALS; k++)
		census.deferred[k] += item->deferred_counts[k];
	census.reads += item->read_count;
	census.queries += item->query_count;
	census.kept++;
	census.kept_us += item->us;
	root_trace(item->object_index, type, "kept");
}

/* (HALO_PTICK_CHECK with KEEP) a valid item verified: its speculative result
kept aside, the tree restored, the serial update run, the two compared; the
serial result stands. Returns the serial update's result */
static int item_verify(struct ptick_item *item, short type, int (*update)(long object_index))
{
	int k, result, differ = 0;
	static int reports_seeds, reports_globals, reports_result;
	unsigned long seeds_before[2];
	unsigned char globals_before[PTICK_GLOBALS_MAXIMUM];

	if (!spec_copy)
		spec_copy = (unsigned char *)malloc(PTICK_RING_BYTES);
	if (spec_copy)
		for (k = 0; k < item->count; k++)
		{
			void *base = entry_base(&item->entries[k], NULL);

			if (base)
				memcpy(spec_copy + item->entries[k].offset, base, item->entries[k].size);
		}
	snapshot_restore(item);
	tree_gen_move(item, 2);
	seeds_before[0] = get_random_seed();
	seeds_before[1] = *get_global_local_random_seed_address();
	if (item->globals_size)
		memcpy(globals_before, run.globals_real, item->globals_size);
	serial_begin(item->object_index);
	result = update(item->object_index);
	serial_end(item->object_index);
	if (spec_copy)
	{
		k = spec_compare(item, spec_copy, item->object_index, type, "kept and the serial");
		differ += k;
		census.check_tree += k > 0;
	}
	/* the seeds: a run that drew must leave them where the speculation did
	(the chain was valid: it started where the real ones were); one that did
	not must leave them alone */
	if (item->drew ? (get_random_seed() != item->seeds_end[0] || *get_global_local_random_seed_address() != item->seeds_end[1]) :
		(get_random_seed() != seeds_before[0] || *get_global_local_random_seed_address() != seeds_before[1]))
	{
		differ++;
		census.check_seeds++;
		if (reports_seeds++ < 40)
			platform_log("ptick-check: tick %ld root %lx %s: the serial run's random draws differ from the kept speculation's (%s; global %08lx vs %08lx, local %08lx vs %08lx)",
				game_time_get(), (unsigned long)item->object_index, type_names[type & (CENSUS_TYPES - 1)], item->drew ? "it drew" : "it drew nothing",
				get_random_seed(), item->drew ? item->seeds_end[0] : seeds_before[0],
				*get_global_local_random_seed_address(), item->drew ? item->seeds_end[1] : seeds_before[1]);
	}
	if (item->globals_size && (item->globals_changed ? memcmp(run.globals_real, item->globals_end, item->globals_size) != 0 :
		memcmp(run.globals_real, globals_before, item->globals_size) != 0))
	{
		differ++;
		census.check_globals++;
		if (reports_globals++ < 40)
			platform_log("ptick-check: tick %ld root %lx %s: the units' globals differ after the serial run from the kept speculation's (%s)",
				game_time_get(), (unsigned long)item->object_index, type_names[type & (CENSUS_TYPES - 1)], item->globals_changed ? "it changed them" : "it left them");
	}
	if (result != item->result)
	{
		differ++;
		census.check_result++;
		if (reports_result++ < 40)
			platform_log("ptick-check: tick %ld root %lx %s: the update's result differs (kept %d, serial %d)",
				game_time_get(), (unsigned long)item->object_index, type_names[type & (CENSUS_TYPES - 1)], item->result, result);
	}
	census.check_verified++;
	if (differ)
		census.check_mismatches++;
	census.reads += item->read_count;
	census.queries += item->query_count;
	census.kept++;
	census.kept_us += item->us;
	root_trace(item->object_index, type, differ ? "verified-DIFFERS" : "verified");
	return result;
}

/* (the root at its serial point with no pending speculation: speculated now
in a stand-alone item whose snapshot borrows the ring's tail and gives it back) */
static struct ptick_item point_item;

int halo_ptick_speculate_commit(long object_index, short type, int (*update)(long object_index), int *result)
{
	unsigned long long started = vita_host_time_us();
	unsigned long absolute_index = absolute_of(object_index);
	struct ptick_item *item = NULL;
	unsigned long tail_before = ring_tail, head_before = ring_head;
	int from_ring = 0, reason;

	if (!tables_ensure())
		return 0;
	census.roots++;
	census.by_type_roots[type & (CENSUS_TYPES - 1)]++;
	/* the pending items the loop passed over (their roots not updated this
	tick after all) are dropped; the one at this root is the candidate */
	while (item_count && (unsigned long)(unsigned short)item_at(0)->absolute_index < absolute_index)
	{
		item_drop(item_at(0), _invalid_skipped);
		item_pop_head();
	}
	if (item_count && (unsigned long)(unsigned short)item_at(0)->absolute_index == absolute_index)
	{
		item = item_at(0);
		from_ring = 1;
	}
	else
	{
		/* at the serial point (P2a): speculate now */
		item = &point_item;
		item_init(item, object_index, (long)absolute_index, type);
		tail_before = ring_tail;
		head_before = ring_head;
		census.at_point++;
		if (speculate(item, update, RANDOM_BITS) == _ptick_abort_tree_too_big)
		{
			census.trees_too_big++;
			census.aborts[_ptick_abort_tree_too_big]++;
			ring_tail = tail_before;
			ring_head = head_before;
			census.rerun++;
			last_drop = "tree_too_big";
			serial_begin(object_index);
			return 0;
		}
	}
	reason = item_validate(item, object_index);
	if (reason != _invalid_none)
	{
		item_drop(item, reason);
		if (from_ring)
			item_pop_head();
		else
		{
			item_unstamp(item);
			ring_tail = tail_before;
			ring_head = head_before;
		}
		census.rerun++;
		census.rerun_us += vita_host_time_us() - started;
		serial_begin(object_index);
		return 0;
	}
	if (check_enabled())
		*result = item_verify(item, type, update);
	else
	{
		item_commit(item, type);
		*result = item->result;
		census.kept_us += vita_host_time_us() - started;
	}
	if (from_ring)
		item_pop_head();
	else
	{
		item_unstamp(item);
		ring_tail = tail_before;
		ring_head = head_before;
	}
	return 1;
}

void halo_ptick_lookahead(long object_index, int (*wanted)(long absolute_index, long *object_index, short *type), int (*update)(long object_index))
{
	long absolute_index = (long)absolute_of(object_index);

	if (!lookahead || !object_header_data)
		return;
	if (!items)
		items = (struct ptick_item *)calloc(PTICK_ITEMS_MAXIMUM, sizeof(*items));
	if (!items)
		return;
	if (scan_absolute_index <= absolute_index)
		scan_absolute_index = absolute_index + 1;
	while (item_count < lookahead && scan_absolute_index < object_header_data->count)
	{
		long index;
		short type;

		if (wanted(scan_absolute_index, &index, &type))
		{
			struct ptick_item *item = item_push();
			int outcome;

			if (!item)
				break;
			item_init(item, index, scan_absolute_index, type);
			outcome = speculate(item, update, RANDOM_BITS);
			if (outcome == _ptick_abort_tree_too_big)
			{
				census.trees_too_big++;
				item_pop_tail();
				/* (no room in the ring for this one: the window ends here) */
				if (item_count)
					break;
			}
			else
				census.ahead++;
		}
		scan_absolute_index++;
	}
}

int halo_ptick_pending_root(long absolute_index, long *object_index, short *type)
{
	int k;

	if (!lookahead || !item_count)
		return 0;
	for (k = 0; k < item_count; k++)
	{
		struct ptick_item *item = item_at(k);

		if ((long)(unsigned short)item->absolute_index == absolute_index)
		{
			if (item->state != _item_speculated)
				return 0;
			*object_index = item->object_index;
			*type = item->type;
			return 1;
		}
		if ((long)(unsigned short)item->absolute_index > absolute_index)
			return 0;
	}
	return 0;
}

/* (objects.c) a root run serially (its speculation dropped, or none), once the run is done */
void halo_ptick_rerun_done(long object_index, short type)
{
	char what[64];

	serial_end(object_index);
	snprintf(what, sizeof(what), "rerun:%s", last_drop);
	root_trace(object_index, type, what);
	last_drop = "";
}

/* (objects.c, as objects_update ends) */
void halo_ptick_objects_update_end(void)
{
	int mode = halo_ptick_mode();

	/* the items the loop never reached */
	while (item_count)
	{
		item_drop(item_at(0), _invalid_skipped);
		item_pop_head();
	}
	census.events += event_count;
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
