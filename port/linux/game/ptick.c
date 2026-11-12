/* ptick.c

The parallel game tick's speculation side (ptick.h; the design in
~/halo-test-out/ptick-runs/NOTES.md). This file: the mode switch, the
speculative run of one root's update tree with its snapshot and restore,
the guards' abort (longjmp), the deferrals' record and replay, the chains
(random seeds, the units' globals), the look-ahead window of pending
items with their validation (the read log and the per-object generations,
the query volumes and the relink events, the tree hash), the helpers that
take the look-ahead items (P3), and the census.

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
Each speculating thread keeps its items' snapshots in a ring of its own,
allocated and freed in the same order (the committer frees as it pops).

THREADS (P3): the tick thread is the COMMITTER (slot 0); the tick's spinning
helpers (mt_spin.h) are SPECULATORS (slots 1..). A thread is known by its
stack range (no thread-local storage). A helper CLAIMS the next wanted root
under the items' lock (the item is in the FIFO, nothing touched), stamps the
tree's objects as its own, waits out a serial run on the committer that had
already looked one of them up (it may be writing it), then marks the item
STARTED, snapshots and runs. The committer at its serial point STEALS a
claimed item (the helper backs off) and WAITS for a started one; its serial
runs' read hook drops a pending item whose tree they read (restored; a
helper's item under way is waited for first). The committer alone relinks
(the list halves); a helper's list walk that overlaps a relink is torn and
its item invalid.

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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "cseries.h"
#include "objects/objects.h"
#include "render_epoch.h"
#include "object_bounds_cache.h"
#include "structures/cluster_partitions.h"
#include "mt_spin.h"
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
/* (object_lights.c) an attached light's datum; its bounding sphere (the one
the lists place it by; its radius is the definition's, constant) and the
datum offset of its position */
void *halo_ptick_light_datum(long light_index, long *size);
int halo_ptick_light_sphere(long light_index, void *center, float *radius);
unsigned long halo_ptick_light_position_offset(void);
/* the other attachments' arrays (game_sound.c, effects.c, contrails.c, particle_systems.c): the update writes
their datums too (a looping sound's volume, an effect's scale), so they are the tree's */
extern struct data_array *game_looping_sound_data, *effect_data, *contrail_data, *particle_systems;
/* the deferred list halves (objects.c, object_lights.c) */
void object_reconnect_to_map_list_half(long object_index, real_point3d const *center, real radius, struct location const *location);
void object_disconnect_from_map_list_half(long object_index);
void light_reconnect_to_map_list_half(long light_index);
void light_disconnect_from_map_list_half(long light_index);
/* (h2_object_sleep.c) a root's sleep slot (tree state on a Halo 2 level) and the loop's bracket before its update */
void *halo_ptick_sleep_slot(long object_index, long *size);
void *halo_ptick_unit_overlays_slot(long object_index, long *size);
void halo_ptick_sleep_begin(long object_index);
/* (random_math.c) the real seeds */
unsigned long get_random_seed(void);
unsigned long *get_global_random_seed_address(void);
unsigned long *get_global_local_random_seed_address(void);
/* (render_epoch.c) a thread's stack range from the kernel */
void halo_thread_stack_bounds(uintptr_t here, uintptr_t *low, uintptr_t *high);
unsigned long halo_mt_spin_last_tick_us(void);
void halo_mt_spin_helper_rest(void);

int halo_ptick_speculating;
int halo_ptick_logging;

#define FENCE() __atomic_thread_fence(__ATOMIC_SEQ_CST)

static __inline void spin_relax(void)
{
#if defined(__i386__) || defined(__x86_64__)
	__asm__ __volatile__("pause");
#elif defined(__arm__) || defined(__aarch64__)
	__asm__ __volatile__("yield");
#endif
}

static int type_speculated(short type);
static int slot_speculated(long absolute_index);

/* ---------- the switch */

static int base_mode(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK");

	return setting ? atoi(setting) : 0;
}

/* HALO_PTICK_ADAPT=1 (with HALO_PTICK=2 and helpers): the loop runs with the
helpers only while the tick is what holds the frame back. On the Vita the
helpers get the time the render leaves on cores 1 and 0; in a frame the
render fills (the tick well inside it) there is none, and the speculation's
bookkeeping and its boosts only cost. So: a tick that took more than
HALO_PTICK_ADAPT_ON_US (24000) switches the next ones to the helpers; with
them on, a tick under HALO_PTICK_ADAPT_OFF_US (14000) switches back to the
plain serial loop. Either loop gives the same game state (the hash proofs),
so the choice per tick is free. HALO_PTICK_ADAPT_TEST=n (the proof's
switch): n ticks with, n ticks without, by the game's time. */
static int adapt_serial_now;

static int adapt_setting(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_ADAPT");

	return setting ? atoi(setting) : 0;
}

static void adapt_decide(void)
{
	static int on;
	const char *on_setting = HALO_ENV_ONCE("HALO_PTICK_ADAPT_ON_US"), *off_setting = HALO_ENV_ONCE("HALO_PTICK_ADAPT_OFF_US");
	const char *test_setting = HALO_ENV_ONCE("HALO_PTICK_ADAPT_TEST");
	long on_us = on_setting ? atol(on_setting) : 24000, off_us = off_setting ? atol(off_setting) : 14000;
	long test = test_setting ? atol(test_setting) : 0;

	adapt_serial_now = 0;
	if (base_mode() != 2)
		return;
	if (test > 0)
	{
		adapt_serial_now = (game_time_get() / test) & 1;
		return;
	}
	if (!adapt_setting())
		return;
	{
		unsigned long last = halo_mt_spin_last_tick_us();

		if (on ? last < (unsigned long)off_us : last > (unsigned long)on_us)
			on = !on;
		adapt_serial_now = !on;
	}
}

int halo_ptick_mode(void)
{
	int mode = base_mode();

	return mode == 2 && adapt_serial_now ? 0 : mode;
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

static unsigned long ring_bytes_setting(void)
{
	static long kb = -1;

	if (kb < 0)
	{
		const char *setting = getenv("HALO_PTICK_RING_KB");

		kb = setting ? atol(setting) : 1024;
		if (kb < 64)
			kb = 64;
	}
	return (unsigned long)kb * 1024;
}

/* the random draws are a chain: in KEEP a speculation draws from the
stand-in seeds and the commit applies them (below) */
#define RANDOM_BITS ((1 << _ptick_abort_random) | (1 << _ptick_abort_local_random))

/* ---------- the items */

#define PTICK_TREE_MAXIMUM 48
#define PTICK_DEFERRED_MAXIMUM 128
#define PTICK_READS_MAXIMUM 384
#define PTICK_QUERIES_MAXIMUM 64
#define PTICK_ITEMS_MAXIMUM 64
#define PTICK_EVENTS_MAXIMUM 4096
#define PTICK_CREATED_MAXIMUM 256
#define PTICK_GLOBALS_MAXIMUM 64
#define PTICK_THREADS_MAXIMUM 4

enum
{
	_snapshot_object,
	_snapshot_light,
	_snapshot_array_datum,
	/* a plain block of the tree's state outside the arrays (a root's Halo 2
	sleep slot): base + size */
	_snapshot_bytes
};

struct snapshot_entry
{
	long index;
	int kind;
	void *base;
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
	/* parked as read (its bytes were its tree's state BEFORE its pending
	speculation), and the parks of it this tick so far */
	unsigned char parked;
	/* a collision walk's candidate passed over so far (its type, its packed
	sphere): nothing else of it read */
	unsigned char weak;
	unsigned gen, foreign, park_count;
};

/* an item's states: claimed (in the FIFO, nothing touched - the committer may
steal it), started (snapshot under way or the run: waited for), then
speculated or aborted; stolen = the committer took the root */
enum
{
	_item_free,
	_item_claimed,
	_item_started,
	_item_speculated,
	_item_aborted,
	_item_stolen,
	/* (the ready gate) in the FIFO at its place, nobody's yet: started by the
	first thread that finds its root ready, or stolen by the committer at its point */
	_item_reserved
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
	_invalid_torn_walk,
	_invalid_stolen,
	NUMBER_OF_INVALID_REASONS
};

static const char *const invalid_names[NUMBER_OF_INVALID_REASONS] = {
	"valid", "aborted", "compacted", "reads_full", "queries_full", "events_full", "seed_chain", "globals_chain",
	"tree_hash", "read", "space", "identity", "skipped", "serial_touch", "torn_walk", "stolen"
};

struct ptick_item
{
	int state;
	int thread;
	long object_index;
	short absolute_index, type;
	int result;
	int outcome;
	const char *abort_name;
	unsigned id;
	unsigned long long started_us, us;
	/* the tree's snapshot, in the thread's ring: positions (monotonic), the
	entries' offsets into the ring's bytes */
	unsigned char *ring;
	unsigned long ring_size;
	int count;
	struct snapshot_entry entries[PTICK_TREE_MAXIMUM];
	unsigned long ring_start, ring_end, used;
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
	/* (helpers) a list walk of the run overlapped a relink on the committer */
	int torn;
	/* the park sequence as the run ended (a park begun after that changed
	no byte the run read) */
	unsigned long park_seq_end;
	/* (diagnostics) the relink and serial sequences as the run began and ended */
	unsigned long relink_at_start, relink_at_end, serial_at_start, serial_at_end;
};

/* a thread's run state */
struct run_state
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
};

/* a speculating thread: the committer (slot 0) or a helper (its mt_spin
thread index) - known by its stack range */
struct ptick_thread
{
	uintptr_t stack_low, stack_high;
	int index;
	int speculating;
	int soft_now;
	struct run_state run;
	/* its snapshot ring: positions grow for ever; a snapshot is contiguous
	in the ring's bytes (the end of the ring is skipped when it does not fit) */
	unsigned char *ring;
	unsigned long ring_size;
	unsigned long ring_head, ring_tail;
	unsigned long gate_seen;
	/* the per-item dedupe of logged reads */
	unsigned *logged_stamp;
	unsigned short *logged_slot;
	unsigned long logged_count;
	/* the relink sequence as its current list walk began */
	unsigned long walk_seq;
	/* its share of the census, merged by the committer at the loop's end */
	struct
	{
		unsigned long items, ahead, ring_full, trees_too_big, snapshot_bytes, torn;
		unsigned long long spec_us;
	} tally;
};

static struct ptick_thread threads[PTICK_THREADS_MAXIMUM];
static int thread_count;

static struct ptick_item *items;
static int item_head, item_count;
static volatile int items_lock;
static struct ptick_item dry_item;
static unsigned next_item_id;
static int lookahead;
/* (ptick.h) lookahead as the object loop sees it: its per-slot test inline, no call */
int halo_ptick_lookahead_on;
static long scan_absolute_index;
static unsigned long update_serial;

/* (cluster_object_types.c) the object loop runs with speculation (DRY or
KEEP): the clusters' cached type tables are not used meanwhile - a table
holds each object's "child" header bit as it was when the table was made,
valid until the partition lists change; a speculation attaches or detaches
its objects in the header at once and in the lists only at its commit, so a
table made while it ran (or while its tree was parked) outlives a restore
unnoticed. Zanzibar's spawning bots (a weapon attached in the update) were
passed over as candidates by the serial run after a dropped speculation. */
int halo_ptick_loop_open;

/* the helpers' phase */
static int helpers_on;
static unsigned long long loop_started_us, serial_started_us;
/* the loop's thread registered as the epoch's mutator for this loop (cleared at its end) */
static int mutator_registered;
static volatile int phase_stop;
static int (*helper_wanted)(long absolute_index, long *object_index, short *type);
/* HALO_PTICK_FAR=m: the helpers claim no root within m header slots after the
committer's serial point (those it takes at the point; a caught-up committer
then rarely meets an item under way) */
static int far_window;
static long committer_abs;
static int (*helper_update)(long object_index);
/* the serial side's list halves: odd while one runs */
static volatile unsigned long relink_seq;
/* the committer's serial runs: odd while one runs; the objects it looked up
in the current one */
static volatile unsigned long serial_seq;
static unsigned long *serial_seen;

/* the side tables by absolute object index */
static unsigned *gen, *foreign, *own_stamp;
static unsigned long *gen_touched_at, *final_at;
static unsigned long table_count;
/* (the parks, below) by object: parked now; the tick its count is of, the
parks of it this tick, the park sequence at the first of them; and the last
tick a speculation of the root in this slot aborted (the claims' back-off) */
static unsigned char *parked_now;
static unsigned long *park_tick, *park_first_seq, *abort_at;
static unsigned *park_count_of;
static volatile unsigned long park_seq;
/* by object: the sequence (park_seq's) at its tree's first speculation of the
tick, and its bounding sphere as its tree's latest speculation began */
static unsigned long *first_touch_seq;
static struct sphere *pre_sphere;
/* THE READY GATE (HALO_PTICK_GATE=0: off - every claimed root starts at once,
as before). A root speculated ahead is worth its time only if what it reads
of other roots is what the serial order shows it: every root it reads with a
LOWER index done (final, or its own speculation complete - kept in order),
none with a HIGHER index begun. What a root reads is predicted from what it
read the tick before (its strong reads - lookups, not candidates passed
over - mapped to their roots, both directions: who it read and who read it),
kept per header slot with the object's identifier. A root without a history
is not started ahead: the committer runs it at its point. A wrong prediction
costs a rerun (the validation is what it was), never a result.
On the dev Vita without the gate a third of b30's roots were rerun: a helper
speculated a biped whose neighbour the committer was about to run. */
#define PTICK_NEIGHBOURS 8
struct neighbours
{
	unsigned long tick;
	unsigned short identifier;
	unsigned char count, known, many;
	unsigned short roots[PTICK_NEIGHBOURS];
};
static struct neighbours *nb_now, *nb_next;
/* moved whenever a root may have become ready (the committer's point, a
speculation's end, an item freed): a helper that found nothing asks again
only then - not through the items' lock at every turn of its loop */
static volatile unsigned long gate_epoch;
static unsigned long nb_now_serial;
/* by root slot: the tick its pending speculation completed in (0 again when it is dropped), and began in */
static unsigned long *spec_done_at, *started_at;
/* a serial run's strong reads (the read hook), for the neighbours */
static unsigned long *serial_strong;
static unsigned short serial_reads[64];
static int serial_read_count, serial_read_many;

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

/* ---------- the threads */

static __inline struct ptick_thread *thread_here(void)
{
	uintptr_t here = (uintptr_t)__builtin_frame_address(0);
	int k, count = __atomic_load_n(&thread_count, __ATOMIC_ACQUIRE);

	for (k = 0; k < count; k++)
		if (here >= threads[k].stack_low && here < threads[k].stack_high)
			return &threads[k];
	return NULL;
}

static __inline struct ptick_thread *committer(void)
{
	return &threads[0];
}

static __inline int on_committer(void)
{
	uintptr_t here = (uintptr_t)__builtin_frame_address(0);

	return here >= threads[0].stack_low && here < threads[0].stack_high;
}

/* the calling thread registered in a slot by its stack range: the
committer's from the epoch's record of the tick thread when it has one,
else the kernel's; a helper's clamped to its 1 MB stack (mt_spin.c) */
static void thread_register(int index)
{
	struct ptick_thread *t = &threads[index];
	uintptr_t here = (uintptr_t)__builtin_frame_address(0), low = 0, high = 0;

	if (here >= t->stack_low && here < t->stack_high)
		return;
	if (index == 0 && halo_mutator_stack_low && here >= halo_mutator_stack_low && here < halo_mutator_stack_high)
	{
		low = halo_mutator_stack_low;
		high = halo_mutator_stack_high;
	}
	else
		halo_thread_stack_bounds(here, &low, &high);
	if (index > 0)
	{
		uintptr_t floor_at = here > (1UL << 20) - (32UL << 10) ? here - ((1UL << 20) - (32UL << 10)) : 0;
		uintptr_t ceiling = here + (64UL << 10);

		if (!low || low < floor_at)
			low = floor_at;
		if (!high || high > ceiling)
			high = ceiling;
	}
	t->stack_low = low;
	t->stack_high = high;
	t->index = index;
	if (log_enabled())
		platform_log("ptick: thread slot %d registered: stack %lx..%lx (frame %lx)", index, (unsigned long)low, (unsigned long)high, (unsigned long)here);
	if (index >= thread_count)
		__atomic_store_n(&thread_count, index + 1, __ATOMIC_RELEASE);
	else
		FENCE();
}

static void thread_tables_ensure(struct ptick_thread *t)
{
	if (t->logged_count != table_count)
	{
		if (t->logged_stamp)
			free(t->logged_stamp);
		if (t->logged_slot)
			free(t->logged_slot);
		t->logged_stamp = table_count ? (unsigned *)calloc(table_count, sizeof(*t->logged_stamp)) : NULL;
		t->logged_slot = table_count ? (unsigned short *)calloc(table_count, sizeof(*t->logged_slot)) : NULL;
		if (!t->logged_slot && t->logged_stamp)
		{
			free(t->logged_stamp);
			t->logged_stamp = NULL;
		}
		t->logged_count = t->logged_stamp ? table_count : 0;
	}
	if (!t->ring)
	{
		t->ring_size = ring_bytes_setting();
		t->ring = (unsigned char *)malloc(t->ring_size);
		if (!t->ring)
			t->ring_size = 0;
		t->ring_head = t->ring_tail = 0;
	}
}

int halo_ptick_speculating_here(void)
{
	struct ptick_thread *t = thread_here();

	return t && t->speculating;
}

/* ---------- the census (the committer's) */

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
	/* (P3) the helpers' items, the committer's steals and waits */
	unsigned long helper_items, stolen, waits, torn, phases, phases_refused, boosts, point_serial;
	unsigned long long wait_us, wait_max_us;
	/* the committer's own time by part (the Vita's question: where the loop's
	wall time goes once the helpers speculate) */
	unsigned long long validate_us, replay_us, point_us, drop_us, pending_us;
	/* (ptick3) the committer's own look-ahead items while a helper's item is
	under way at its point, its waits for the items' lock, its serial runs'
	time, the loop's wall time, the ticks the loop ran serially (adaptive) */
	unsigned long own_ahead, lock_waits, adapt_serial_ticks, adapt_ticks;
	/* the parks: trees parked for a serial run, put back, void (written), and the plain drops; claims passed over (back-off) */
	unsigned long parked, park_written, park_dropped, backed_off, weak_saved, gate_held;
	/* the reads that failed a speculation: why (0 a serial write since, 1 parked at the read, 2 parked since, 3 under way
	at the read, 4 a speculation seen that is not final, 5 one seen that was redone, 6 updated since an untouched read,
	7 its speculation begun during the run), how weak the entry was, and reader type x read type */
	unsigned long read_why[8], read_weak[3], read_pairs[16][16];
	unsigned long long own_ahead_us, lock_wait_us, lock_wait_max_us, serial_us, loop_us;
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
		if (census.phases || census.phases_refused)
		{
			APPEND("ptick-keep helpers: phases %lu (refused %lu), helper items %.1f/tick, stolen %.2f, committer waits %.2f/tick (%.1f us each, max %llu us, %.3f ms/tick; boosted %.2f), torn walks %.2f, far %d; committer ms/tick: validate %.2f replay %.2f at-point %.2f drops %.2f pending-scan %.2f; serial at point %.1f/tick, v4 %d",
				census.phases, census.phases_refused, census.helper_items / 300.0, census.stolen / 300.0, census.waits / 300.0,
				census.waits ? (double)census.wait_us / (double)census.waits : 0.0, census.wait_max_us, census.wait_us / 300000.0,
				census.boosts / 300.0, census.torn / 300.0, far_window,
				census.validate_us / 300000.0, census.replay_us / 300000.0, census.point_us / 300000.0, census.drop_us / 300000.0, census.pending_us / 300000.0,
				census.point_serial / 300.0, v4_wanted());
			platform_log("%s", line);
			n = 0;
			APPEND("ptick-keep loop: %.2f ms/tick (serial runs %.2f, own look-ahead %.2f for %.1f items/tick, lock waits %.2f for %.2f/tick, max %llu us); adaptive: %lu of %lu ticks serial",
				census.loop_us / 300000.0, census.serial_us / 300000.0, census.own_ahead_us / 300000.0, census.own_ahead / 300.0,
				census.lock_wait_us / 300000.0, census.lock_waits / 300.0, census.lock_wait_max_us, census.adapt_serial_ticks, census.adapt_ticks);
			APPEND("; parked %.2f/tick (void %.2f, dropped unparked %.2f), claims backed off %.1f/tick, kept by passed-over reads %.2f/tick, held by the gate to their point %.1f/tick",
				census.parked / 300.0, census.park_written / 300.0, census.park_dropped / 300.0, census.backed_off / 300.0, census.weak_saved / 300.0, census.gate_held / 300.0);
			platform_log("%s", line);
			n = 0;
			APPEND("ptick-keep failed reads/tick: serial write %.2f, parked at read %.2f, parked since %.2f, under way %.2f, seen not final %.2f, seen redone %.2f, updated since %.2f, begun during %.2f; strong %.2f sphere %.2f type %.2f; reader>read:",
				census.read_why[0] / 300.0, census.read_why[1] / 300.0, census.read_why[2] / 300.0, census.read_why[3] / 300.0, census.read_why[4] / 300.0,
				census.read_why[5] / 300.0, census.read_why[6] / 300.0, census.read_why[7] / 300.0, census.read_weak[0] / 300.0, census.read_weak[1] / 300.0, census.read_weak[2] / 300.0);
			{
				int r, o;

				for (r = 0; r < 12; r++)
					for (o = 0; o < 12; o++)
						if (census.read_pairs[r][o] >= 15)
							APPEND(" %s>%s %.2f", type_names[r], type_names[o], census.read_pairs[r][o] / 300.0);
			}
			platform_log("%s", line);
			n = 0;
		}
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

/* the threads' shares folded into the census (at the loop's end: no helper runs) */
static void census_merge(void)
{
	int k;

	for (k = 0; k < thread_count; k++)
	{
		struct ptick_thread *t = &threads[k];

		if (k)
			census.helper_items += t->tally.items;
		census.ahead += t->tally.ahead;
		census.ring_full += t->tally.ring_full;
		census.trees_too_big += t->tally.trees_too_big;
		census.snapshot_bytes += t->tally.snapshot_bytes;
		census.spec_us += t->tally.spec_us;
		census.torn += t->tally.torn;
		memset(&t->tally, 0, sizeof(t->tally));
	}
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
		if (gen_touched_at) free(gen_touched_at);
		if (final_at) free(final_at);
		if (serial_seen) free(serial_seen);
		if (parked_now) free(parked_now);
		if (park_tick) free(park_tick);
		if (park_first_seq) free(park_first_seq);
		if (abort_at) free(abort_at);
		if (park_count_of) free(park_count_of);
		if (first_touch_seq) free(first_touch_seq);
		if (pre_sphere) free(pre_sphere);
		if (nb_now) free(nb_now);
		if (nb_next) free(nb_next);
		if (spec_done_at) free(spec_done_at);
		if (started_at) free(started_at);
		if (serial_strong) free(serial_strong);
		nb_now = (struct neighbours *)calloc(count, sizeof(*nb_now));
		nb_next = (struct neighbours *)calloc(count, sizeof(*nb_next));
		spec_done_at = (unsigned long *)calloc(count, sizeof(*spec_done_at));
		started_at = (unsigned long *)calloc(count, sizeof(*started_at));
		serial_strong = (unsigned long *)calloc(count, sizeof(*serial_strong));
		first_touch_seq = (unsigned long *)calloc(count, sizeof(*first_touch_seq));
		pre_sphere = (struct sphere *)calloc(count, sizeof(*pre_sphere));
		parked_now = (unsigned char *)calloc(count, sizeof(*parked_now));
		park_tick = (unsigned long *)calloc(count, sizeof(*park_tick));
		park_first_seq = (unsigned long *)calloc(count, sizeof(*park_first_seq));
		abort_at = (unsigned long *)calloc(count, sizeof(*abort_at));
		park_count_of = (unsigned *)calloc(count, sizeof(*park_count_of));
		gen = (unsigned *)calloc(count, sizeof(*gen));
		foreign = (unsigned *)calloc(count, sizeof(*foreign));
		own_stamp = (unsigned *)calloc(count, sizeof(*own_stamp));
		gen_touched_at = (unsigned long *)calloc(count, sizeof(*gen_touched_at));
		final_at = (unsigned long *)calloc(count, sizeof(*final_at));
		serial_seen = (unsigned long *)calloc(count, sizeof(*serial_seen));
		if (!gen || !foreign || !own_stamp || !gen_touched_at || !final_at || !serial_seen ||
			!parked_now || !park_tick || !park_first_seq || !abort_at || !park_count_of || !first_touch_seq || !pre_sphere ||
			!nb_now || !nb_next || !spec_done_at || !started_at || !serial_strong)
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
		/* (its tree's first speculation of the tick: numbered before its
		generation says so and before a byte of it moves) */
		if (gen_touched_at[absolute_index] != update_serial)
			first_touch_seq[absolute_index] = __atomic_add_fetch(&park_seq, 1, __ATOMIC_SEQ_CST);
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

/* ---------- the items' states and lock */

static __inline int item_state(const struct ptick_item *item)
{
	return __atomic_load_n(&item->state, __ATOMIC_ACQUIRE);
}

static __inline void item_set_state(struct ptick_item *item, int state)
{
	__atomic_store_n(&item->state, state, __ATOMIC_RELEASE);
}

static __inline int item_state_cas(struct ptick_item *item, int from, int to)
{
	return __atomic_compare_exchange_n(&item->state, &from, to, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}

static int boost_wanted(void);

/* the committer's boosts of a helper, counted: a helper waited for at its
item and holding the items' lock at once is put back only when both are over */
static int boost_depth[PTICK_THREADS_MAXIMUM];

static void helper_boost(int thread, int on)
{
	if (thread <= 0 || thread >= PTICK_THREADS_MAXIMUM)
		return;
	if (on)
	{
		if (boost_depth[thread]++ == 0)
			halo_mt_spin_helper_boost(thread, 1);
	}
	else if (boost_depth[thread] > 0 && --boost_depth[thread] == 0)
		halo_mt_spin_helper_boost(thread, 0);
}

/* (test, then test and set: a waiting core spins on its own copy of the
line.) The lock's word names its holder (thread slot + 1). A helper holds it
over its scan for the next wanted root, and below the game's threads'
priority it can lose its core there (the Vita): the COMMITTER waiting for it
then lends it the tick's priority until it lets go (the same boost as for
an item under way), and the wait is counted */
static void items_lock_take_as(int slot)
{
	unsigned long spins = 0;
	unsigned long long from = 0;
	int boosted = 0, free_word;

	for (;;)
	{
		free_word = 0;
		if (!__atomic_load_n(&items_lock, __ATOMIC_RELAXED) &&
			__atomic_compare_exchange_n(&items_lock, &free_word, slot + 1, 0, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
			break;
		spin_relax();
		if (slot != 0 && (++spins & 127) == 0)
			halo_mt_spin_helper_rest();
		if (slot == 0 && ++spins == 64)
		{
			int holder = __atomic_load_n(&items_lock, __ATOMIC_RELAXED);

			from = vita_host_time_us();
			if (holder > 1 && boost_wanted())
			{
				boosted = holder - 1;
				helper_boost(boosted, 1);
			}
		}
	}
	if (boosted)
		helper_boost(boosted, 0);
	if (from)
	{
		unsigned long long waited = vita_host_time_us() - from;

		census.lock_waits++;
		census.lock_wait_us += waited;
		if (waited > census.lock_wait_max_us)
			census.lock_wait_max_us = waited;
	}
}

static void items_lock_take(void)
{
	items_lock_take_as(0);
}

static void items_lock_give(void)
{
	__atomic_store_n(&items_lock, 0, __ATOMIC_RELEASE);
}

static __inline int items_pending(void)
{
	return __atomic_load_n(&item_count, __ATOMIC_ACQUIRE);
}

/* ---------- the guards' side */

int halo_ptick_guard(int reason, const char *name)
{
	struct ptick_thread *t = thread_here();

	if (!t || !t->speculating)
		return 0;
	if (t->soft_now & (1 << reason))
	{
		t->run.soft_hits |= 1u << reason;
		t->run.soft_counts[reason]++;
		if ((reason == _ptick_abort_datum_new || reason == _ptick_abort_datum_delete) && t == committer())
			census_name(name);
		return 1;
	}
	t->run.aborted = 1;
	t->run.abort_reason = reason;
	t->run.abort_name = name;
	longjmp(t->run.escape, 1);
	return 1;
}

int halo_ptick_guard_on_helper(int reason, const char *name)
{
	struct ptick_thread *t = thread_here();

	if (!t || !t->speculating || t == committer())
		return 0;
	return halo_ptick_guard(reason, name);
}

int halo_ptick_guard_datum(int reason, const struct data_array *data)
{
	void *base;
	unsigned long size;

	if (!halo_ptick_speculating_here())
		return 0;
	halo_game_state_range(&base, &size);
	if ((const char *)data < (const char *)base || (const char *)data >= (const char *)base + size)
		return 0;
	return halo_ptick_guard(reason, data->name);
}

unsigned long *halo_ptick_soft_random_seed(int local)
{
	static unsigned long orphan[2];
	struct ptick_thread *t = thread_here();

	if (!t)
		return &orphan[local ? 1 : 0];
	return &t->run.seeds[local ? 1 : 0];
}

int halo_ptick_in_tree(long object_index)
{
	unsigned long absolute_index = absolute_of(object_index);
	struct ptick_thread *t = thread_here();

	if (!t || !t->run.item || !t->speculating)
		return 1;
	return absolute_index < table_count && own_stamp[absolute_index] == t->run.item->id;
}

void *halo_ptick_unit_globals_pick(void *real)
{
	struct ptick_thread *t;

	if (!halo_ptick_speculating)
		return real;
	t = thread_here();
	if (!t || !t->speculating || !t->run.globals_size)
		return real;
	return t->run.globals_copy;
}

int halo_ptick_garbage_counted(void)
{
	struct ptick_thread *t = thread_here();

	if (!t || !t->speculating || !t->run.item)
		return 0;
	t->run.item->garbage++;
	return 1;
}

int halo_ptick_defer(int what)
{
	return halo_ptick_defer_object(what, NONE);
}

int halo_ptick_defer_reconnect(long object_index, const void *center, float radius, const void *location)
{
	struct ptick_thread *t = thread_here();

	if (!t || !t->speculating || !t->run.item)
		return 0;
	halo_ptick_defer_object(_ptick_deferred_reconnect, object_index);
	{
		struct deferred_entry *entry = &t->run.item->deferred[t->run.item->deferred_count - 1];

		entry->center = *(const real_point3d *)center;
		entry->radius = radius;
		entry->location = *(const struct location *)location;
	}
	return 1;
}

int halo_ptick_defer_object(int what, long index)
{
	struct ptick_thread *t = thread_here();
	struct ptick_item *item;

	if (!t || !t->speculating || !t->run.item)
		return 0;
	item = t->run.item;
	if (what >= 0 && what < NUMBER_OF_PTICK_DEFERRALS)
		item->deferred_counts[what]++;
	{
		static int reports;

		if (game_time_get() <= 2 && reports++ < 12 && (what == _ptick_deferred_disconnect || what == _ptick_deferred_reconnect))
		{
			struct object_datum *o = index != NONE ? object_try_and_get(index) : NULL;

			platform_log("ptick-defer: tick %ld root %lx (slot %d): %s of %lx, head now %lx", game_time_get(), (unsigned long)item->object_index,
				t->index, what == _ptick_deferred_disconnect ? "disconnect" : "reconnect", (unsigned long)index,
				o ? (unsigned long)o->object.first_cluster_reference_index : 0xbadUL);
		}
	}
	if (item->deferred_count >= PTICK_DEFERRED_MAXIMUM)
		halo_ptick_guard(_ptick_abort_other, "deferred log full");
	item->deferred[item->deferred_count].what = (short)what;
	item->deferred[item->deferred_count].index = index;
	item->deferred_count++;
	return 1;
}

/* ---------- the validation's logs */

static void serial_touches(unsigned long absolute_index);

static void read_note(long object_index, int weak);

void halo_ptick_read_note(long object_index)
{
	read_note(object_index, 0);
}

/* (collisions.c) a walk's candidate: 2 before its type is tested (passed over
by its type: nothing of it used that can change), 1 before its packed sphere
is (passed over by where it is); a lookup of it afterwards makes it a read */
void halo_ptick_read_candidate(long object_index, int level)
{
	read_note(object_index, level);
}

static void read_note(long object_index, int weak)
{
	struct ptick_thread *t = thread_here();
	struct ptick_item *item;
	unsigned long absolute_index = absolute_of(object_index);

	if (!t || absolute_index >= table_count)
		return;
	item = t->run.item;
	if (!item || !t->speculating)
	{
		/* a SERIAL run on the committer reads live memory: an object of a
		pending speculation (a higher root, speculated ahead) would be read
		after its update where the serial order has it before - that item is
		dropped here, its tree put back, before the read goes on (the same for
		a write into it: every writer reads first). With helpers the lookup is
		noted first (serial_seen) and the stamp read after it: a helper that
		stamps the object meanwhile sees the note and waits this run out */
		if (t == committer() && serial.logging)
		{
			unsigned long seq = serial_seq;

			if (serial_seen[absolute_index] != seq)
			{
				serial_seen[absolute_index] = seq;
				if (helpers_on)
					FENCE();
			}
			if (!weak && serial_strong[absolute_index] != seq)
			{
				serial_strong[absolute_index] = seq;
				if (serial_read_count < (int)(sizeof(serial_reads) / sizeof(serial_reads[0])))
					serial_reads[serial_read_count++] = (unsigned short)absolute_index;
				else
					serial_read_many = 1;
			}
			if (own_stamp[absolute_index] && !parked_now[absolute_index])
				serial_touches(absolute_index);
		}
		return;
	}
	if (own_stamp[absolute_index] == item->id)
		return;
	if (t->logged_stamp[absolute_index] == item->id)
	{
		if (t->logged_slot[absolute_index] < item->read_count && item->reads[t->logged_slot[absolute_index]].weak > weak)
			item->reads[t->logged_slot[absolute_index]].weak = (unsigned char)weak;
		return;
	}
	t->logged_stamp[absolute_index] = item->id;
	t->logged_slot[absolute_index] = (unsigned short)item->read_count;
	if (item->read_count < PTICK_READS_MAXIMUM)
	{
		struct read_entry *entry = &item->reads[item->read_count++];

		entry->weak = (unsigned char)weak;
		entry->absolute_index = (unsigned short)absolute_index;
		entry->gen_touched = gen_touched_at[absolute_index] == update_serial;
		entry->saw_final = final_at[absolute_index] == update_serial;
		entry->gen = gen[absolute_index];
		entry->foreign = foreign[absolute_index];
		entry->park_count = park_tick[absolute_index] == update_serial ? park_count_of[absolute_index] : 0;
		entry->parked = parked_now[absolute_index];
		/* (helpers: the generations read before the bytes they vouch for) */
		if (helpers_on)
			FENCE();
	}
	else
		item->read_overflow = 1;
}

static void query_add(struct ptick_thread *t, const real_point3d *center, real radius)
{
	struct ptick_item *item;

	if (!t || !t->speculating || !(item = t->run.item))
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
	if (!halo_ptick_speculating)
		return;
	query_add(thread_here(), (const real_point3d *)center, radius);
}

void halo_ptick_query_segment(const void *point, const void *vector)
{
	const real_point3d *p = (const real_point3d *)point;
	const real_vector3d *v = (const real_vector3d *)vector;
	struct ptick_thread *t;
	real_point3d center;
	real radius;

	if (!halo_ptick_speculating)
		return;
	t = thread_here();
	if (!t || !t->speculating || !t->run.item)
		return;
	center.x = p->x + 0.5f * v->i;
	center.y = p->y + 0.5f * v->j;
	center.z = p->z + 0.5f * v->k;
	radius = 0.5f * (real)sqrt((double)(v->i * v->i + v->j * v->j + v->k * v->k));
	query_add(t, &center, radius);
}

void halo_ptick_relink_event(const void *center, float radius)
{
	if (!lookahead || halo_ptick_speculating_here())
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

void halo_ptick_relink_begin(void)
{
	struct ptick_thread *t;
	static int reports;

	if (!halo_ptick_speculating)
		return;
	t = thread_here();
	/* (diagnostics) a list half run while a speculation may be on: by whom? */
	if ((!t || t->index != 0 || t->speculating) && reports++ < 20)
		platform_log("ptick-relink: tick %ld: a list half runs on %s (slot %d, speculating %d, item %lx, frame %lx)",
			game_time_get(), t ? (t->index ? "a HELPER" : "the committer") : "an UNREGISTERED thread", t ? t->index : -1,
			t ? t->speculating : -1, t && t->run.item ? (unsigned long)t->run.item->object_index : 0UL,
			(unsigned long)(uintptr_t)__builtin_frame_address(0));
	if (!helpers_on)
		return;
	__atomic_add_fetch(&relink_seq, 1, __ATOMIC_SEQ_CST);
}

void halo_ptick_relink_end(void)
{
	if (!helpers_on)
		return;
	__atomic_add_fetch(&relink_seq, 1, __ATOMIC_SEQ_CST);
}

void halo_ptick_walk_begin(void)
{
	struct ptick_thread *t;
	unsigned long seq, spins = 0;

	if (!helpers_on || !halo_ptick_speculating)
		return;
	t = thread_here();
	if (!t || !t->speculating || !t->run.item)
		return;
	/* (a relink under way as the walk begins: waited out - the committer
	never waits inside one, so it is microseconds) */
	while (((seq = __atomic_load_n(&relink_seq, __ATOMIC_SEQ_CST)) & 1) && ++spins < 200000)
		spin_relax();
	t->walk_seq = seq;
	FENCE();
}

void halo_ptick_walk_end(void)
{
	struct ptick_thread *t;

	if (!helpers_on || !halo_ptick_speculating)
		return;
	t = thread_here();
	if (!t || !t->speculating || !t->run.item)
		return;
	FENCE();
	if (__atomic_load_n(&relink_seq, __ATOMIC_SEQ_CST) != t->walk_seq || (t->walk_seq & 1))
		t->run.item->torn++;
}

void halo_ptick_touch(long object_index)
{
	if (!lookahead || halo_ptick_speculating_here())
		return;
	foreign_move(absolute_of(object_index), 2);
}

void halo_ptick_object_created(long object_index)
{
	unsigned long absolute_index = absolute_of(object_index);

	if (!lookahead || absolute_index >= table_count || halo_ptick_speculating_here())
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
	if (!lookahead || halo_ptick_speculating_here())
		return;
	foreign_move(absolute_of(object_index), 2);
}

/* ---------- the tree's snapshot (in the thread's ring) */

static int snapshot_add(struct ptick_item *item, long index, int kind, struct data_array *array, void *base, unsigned long size,
	const struct object_header_datum *header, unsigned long limit)
{
	struct snapshot_entry *entry;

	if (item->count >= PTICK_TREE_MAXIMUM || item->used + size > limit)
		return 0;
	entry = &item->entries[item->count++];
	entry->index = index;
	entry->kind = kind;
	entry->base = kind == _snapshot_bytes ? base : NULL;
	entry->array = array;
	if (header)
		entry->header = *header;
	if (kind == _snapshot_object && absolute_of(index) < OBJECT_BOUNDS_CACHE_ENTRIES)
		entry->bounds = object_bounds_cache[absolute_of(index)];
	entry->offset = (item->ring_start + item->used) % item->ring_size;
	entry->size = size;
	memcpy(item->ring + entry->offset, base, size);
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
	/* (a unit's Halo 2 overlays: animation state kept outside the game state, units.c) */
	{
		long size;
		void *overlays = halo_ptick_unit_overlays_slot(object_index, &size);

		if (overlays && size && !snapshot_add(item, object_index, _snapshot_bytes, NULL, overlays, (unsigned long)size, NULL, limit))
			return 0;
	}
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

/* (Halo 2 levels) the root's sleep slot as the last entry of the tree */
static int slot_add(struct ptick_item *item, long object_index, unsigned long limit)
{
	long size;
	void *slot = halo_ptick_sleep_slot(object_index, &size);

	if (!slot || !size)
		return 1;
	return snapshot_add(item, object_index, _snapshot_bytes, NULL, slot, (unsigned long)size, NULL, limit);
}

/* the ring: positions grow for ever (head = the oldest live snapshot's
start, moved by the committer as it frees; tail = the thread's own); a
snapshot is contiguous in the bytes, so the end of the ring is skipped when
the tree does not fit there */
static int snapshot_take(struct ptick_thread *t, struct ptick_item *item, long object_index)
{
	unsigned long head, tail, offset, room, in_use, limit;

	if (!t->ring)
		return 0;
	head = __atomic_load_n(&t->ring_head, __ATOMIC_ACQUIRE);
	tail = t->ring_tail;
	in_use = tail - head;
	item->ring = t->ring;
	item->ring_size = t->ring_size;
	item->count = 0;
	item->used = 0;
	offset = tail % t->ring_size;
	room = t->ring_size - offset;
	limit = t->ring_size - in_use;
	if (limit > room)
		limit = room;
	item->ring_start = tail;
	if (!tree_add(item, object_index, limit) || !slot_add(item, object_index, limit))
	{
		static int reports;
		int entries_full = item->count >= PTICK_TREE_MAXIMUM;
		unsigned long after_wrap = t->ring_size - in_use > room ? t->ring_size - in_use - room : 0;

		/* the end of the ring skipped: the bytes before the head */
		if (!entries_full && after_wrap > limit)
		{
			item->count = 0;
			item->used = 0;
			item->ring_start = tail + room;
			if (tree_add(item, object_index, after_wrap) && slot_add(item, object_index, after_wrap))
			{
				item->ring_end = item->ring_start + item->used;
				t->ring_tail = item->ring_end;
				return 1;
			}
			entries_full = item->count >= PTICK_TREE_MAXIMUM;
		}
		if (!entries_full)
			t->tally.ring_full++;
		if (log_enabled() && reports++ < 10)
			platform_log("ptick-ring: tick %ld root %lx thread %d: snapshot %s (entries %d, %lu bytes so far; ring in use %lu of %lu, %d pending)",
				game_time_get(), (unsigned long)object_index, t->index, entries_full ? "has too many entries" : "does not fit the ring",
				item->count, item->used, in_use, t->ring_size, items_pending());
		item->count = 0;
		item->used = 0;
		item->ring_end = item->ring_start;
		return 0;
	}
	item->ring_end = item->ring_start + item->used;
	t->ring_tail = item->ring_end;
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
	if (entry->kind == _snapshot_bytes)
		return entry->base;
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
		memcpy(base, item->ring + entry->offset, entry->size);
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

/* ---------- the items' FIFO (the lock held by the callers where it says so) */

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
	item->torn = 0;
	memset(item->deferred_counts, 0, sizeof(item->deferred_counts));
}

static struct ptick_item *item_at(int position)
{
	return &items[(item_head + position) % PTICK_ITEMS_MAXIMUM];
}

/* (lock held) the next slot at the tail, not yet counted */
static struct ptick_item *item_slot(void)
{
	if (!items || item_count >= PTICK_ITEMS_MAXIMUM - 1)
		return NULL;
	return item_at(item_count);
}

/* (lock held) the slot counted in */
static void item_counted(void)
{
	__atomic_store_n(&item_count, item_count + 1, __ATOMIC_RELEASE);
	if (item_count > (int)census.pending_max)
		census.pending_max = item_count;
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

/* the ring head of the item's thread moved past it: to its next live item's
start, else to its own end (the committer frees in FIFO order per thread) */
static void ring_free(struct ptick_item *item)
{
	struct ptick_thread *t = &threads[item->thread];
	unsigned long head = ~0UL;
	int k;

	/* (an item never started holds nothing; the gate starts a thread's
	items out of index order, so the head goes to the OLDEST snapshot the
	thread still has in the FIFO - not the next item's -, and never back) */
	if (item->ring_end == item->ring_start)
		return;
	for (k = 1; k < item_count; k++)
	{
		struct ptick_item *other = item_at(k);

		if (other->thread == item->thread && other->ring_end != other->ring_start && item_state(other) != _item_free &&
			item_state(other) != _item_reserved && other->ring_start < head)
			head = other->ring_start;
	}
	if (head == ~0UL)
		head = item->ring_end;
	if (head > __atomic_load_n(&t->ring_head, __ATOMIC_ACQUIRE))
		__atomic_store_n(&t->ring_head, head, __ATOMIC_RELEASE);
}

/* the oldest item freed (the committer's) */
static void item_pop_head(void)
{
	struct ptick_item *item;

	items_lock_take();
	if (!item_count)
	{
		items_lock_give();
		return;
	}
	item = item_at(0);
	item_unstamp(item);
	ring_free(item);
	item_set_state(item, _item_free);
	__atomic_add_fetch(&gate_epoch, 1, __ATOMIC_RELEASE);
	item_head = (item_head + 1) % PTICK_ITEMS_MAXIMUM;
	__atomic_store_n(&item_count, item_count - 1, __ATOMIC_RELEASE);
	items_lock_give();
}

/* ---------- the committer meeting a helper's item */

/* a claimed item (nothing touched) is stolen: the helper backs off; a
started one is waited for (bounded by one item's run - and a preemption) */
/* HALO_PTICK_V4=0: no own-tree hash (V4) - the serial side's lazy flush
drops a pending item at the first read of any of its objects, and every
writer reads first; V4 was the belt to that brace (4.7 ms/tick of FNV on the
Vita). HALO_PTICK_POINT=0: a root no helper claimed runs serially at its point
instead of being speculated there (with helpers on, the at-point speculation
is overhead: snapshot, validate, no reordering gained) */
static int v4_wanted(void)
{
	static int wanted = -1;

	if (wanted < 0)
		wanted = !(getenv("HALO_PTICK_V4") && atoi(getenv("HALO_PTICK_V4")) == 0);
	return wanted;
}

static int point_wanted(void)
{
	static int wanted = -1;

	if (wanted < 0)
		wanted = !(getenv("HALO_PTICK_POINT") && atoi(getenv("HALO_PTICK_POINT")) == 0);
	return wanted;
}

static int boost_wanted(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_BOOST");

	return setting ? atoi(setting) : 1;
}

static void item_settle(struct ptick_item *item)
{
	unsigned long long from = 0;
	unsigned long spins = 0;
	int state, boosted = 0;

	for (;;)
	{
		state = item_state(item);
		if (state == _item_claimed)
		{
			if (item_state_cas(item, _item_claimed, _item_stolen))
			{
				census.stolen++;
				break;
			}
			continue;
		}
		if (state == _item_reserved)
		{
			if (item_state_cas(item, _item_reserved, _item_stolen))
			{
				census.gate_held++;
				break;
			}
			continue;
		}
		if (state != _item_started)
			break;
		if (!from)
		{
			from = vita_host_time_us();
			/* (the Vita: the helper may have lost its core to the render
			worker; at the tick's priority it finishes its item) */
			if (boost_wanted() && item->thread > 0)
			{
				helper_boost(item->thread, 1);
				boosted = 1;
				census.boosts++;
			}
		}
		spin_relax();
		/* (the helper drops a boost itself as its item ends, mt_spin.c: one
		given as it finished the item before is gone - given again) */
		if (boosted && (++spins & 1023) == 0)
			halo_mt_spin_helper_boost(item->thread, 1);
	}
	if (boosted)
		helper_boost(item->thread, 0);
	if (from)
	{
		unsigned long long waited = vita_host_time_us() - from;

		census.waits++;
		census.wait_us += waited;
		if (waited > census.wait_max_us)
			census.wait_max_us = waited;
	}
}

/* HALO_PTICK_OWN_AHEAD=0 turns this off. The committer at a root whose item
a helper has under way: instead of only waiting it takes the next wanted
root itself as a look-ahead item (as a helper would: claimed in index order
under the lock, speculated on the committer's ring, validated at its own
point), until the head item is done or the window is full. Without it the
committer - the one thread sure of its core - idled behind every item the
helpers had started: once it caught up the loop ran at the helpers' pace
(the dev Vita, b30: 47 waits a tick, 12.9 ms). The helper is lent the tick's
priority meanwhile as for a plain wait (HALO_PTICK_BOOST=2: only once the
committer has run one item of its own and the head is still under way). */
static int committer_ahead(void);

static int own_ahead_wanted(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_OWN_AHEAD");

	return !(setting && atoi(setting) == 0);
}

static void item_settle_at_point(struct ptick_item *item)
{
	if (helpers_on && item->thread > 0 && item_state(item) == _item_started && own_ahead_wanted())
	{
		int boosted = 0, lazy = boost_wanted() == 2;

		if (boost_wanted() && !lazy)
		{
			helper_boost(item->thread, 1);
			boosted = 1;
			census.boosts++;
		}
		while (item_state(item) == _item_started && committer_ahead())
		{
			if (!boosted && boost_wanted() && item_state(item) == _item_started)
			{
				helper_boost(item->thread, 1);
				boosted = 1;
				census.boosts++;
			}
		}
		if (boosted)
			helper_boost(item->thread, 0);
	}
	item_settle(item);
}

/* ---------- the chains: the units' globals and the seeds */

/* the run's starting values: the chain's value at this item's serial point
as predicted - the newest completed pending speculation's end before it, or
the real values */
static void chains_begin(struct ptick_thread *t, struct ptick_item *item, int in_fifo)
{
	struct ptick_item *seed_source = NULL, *globals_source = NULL;
	long size;
	int k, count;

	/* the chain's value at this item's serial point, as predicted: the real
	value moved by the pending items before it that will move it - the
	newest one's end (a pending item that drew nothing leaves the chain as
	it found it; an aborted one is rerun serially, its draws unknown, and
	one still under way on another helper has no end yet: the prediction
	then stands on what came before it) */
	if (in_fifo)
	{
		items_lock_take_as(t->index);
		count = item_count;
		for (k = count - 1; k >= 0 && item_at(k) != item; k--)
			;
		for (k--; k >= 0 && (!seed_source || !globals_source); k--)
		{
			struct ptick_item *pending = item_at(k);

			if (item_state(pending) != _item_speculated)
				continue;
			if (!seed_source && pending->drew)
				seed_source = pending;
			if (!globals_source && pending->globals_changed)
				globals_source = pending;
		}
		if (seed_source)
		{
			item->seeds_start[0] = seed_source->seeds_end[0];
			item->seeds_start[1] = seed_source->seeds_end[1];
		}
		if (globals_source)
			memcpy(item->globals_start, globals_source->globals_end, PTICK_GLOBALS_MAXIMUM);
		items_lock_give();
	}
	t->run.globals_real = halo_ptick_unit_globals(&size);
	t->run.globals_size = size <= PTICK_GLOBALS_MAXIMUM ? size : 0;
	item->globals_size = t->run.globals_size;
	item->garbage = 0;
	item->drew = item->globals_changed = 0;
	if (!seed_source)
	{
		item->seeds_start[0] = get_random_seed();
		item->seeds_start[1] = *get_global_local_random_seed_address();
	}
	if (!globals_source && t->run.globals_size)
		memcpy(item->globals_start, t->run.globals_real, t->run.globals_size);
	t->run.seeds[0] = item->seeds_start[0];
	t->run.seeds[1] = item->seeds_start[1];
	/* the run works on the private copy (units.c picks it by thread) */
	if (t->run.globals_size)
		memcpy(t->run.globals_copy, item->globals_start, t->run.globals_size);
}

static void chains_end(struct ptick_thread *t, struct ptick_item *item)
{
	if (t->run.globals_size)
	{
		memcpy(item->globals_end, t->run.globals_copy, t->run.globals_size);
		item->globals_changed = memcmp(item->globals_start, item->globals_end, t->run.globals_size) != 0;
	}
	item->seeds_end[0] = t->run.seeds[0];
	item->seeds_end[1] = t->run.seeds[1];
	item->drew = t->run.soft_counts[_ptick_abort_random] || t->run.soft_counts[_ptick_abort_local_random];
}

/* at the commit: are the real values where the run started from? */
/* (a run that drew nothing is the same whatever the seeds; a unit's run
reads the units' globals - the time budget - whether or not it changes them,
so every unit is checked against them; the others never read them) */
static int chains_valid(struct ptick_item *item)
{
	static int reports;
	long size;
	void *real = halo_ptick_unit_globals(&size);

	if (item->drew && (get_random_seed() != item->seeds_start[0] || *get_global_local_random_seed_address() != item->seeds_start[1]))
	{
		if (log_enabled() && reports++ < 10)
			platform_log("ptick-chain: tick %ld root %lx: seeds %08lx/%08lx at the point, the run started from %08lx/%08lx",
				game_time_get(), (unsigned long)item->object_index, get_random_seed(), *get_global_local_random_seed_address(),
				item->seeds_start[0], item->seeds_start[1]);
		return _invalid_chain_seed;
	}
	if (item->globals_size && (item->globals_changed || item->type == 0 || item->type == 1) &&
		memcmp(item->globals_start, real, item->globals_size) != 0)
		return _invalid_chain_globals;
	return _invalid_none;
}

static void chains_apply(struct ptick_item *item)
{
	long size;
	void *real = halo_ptick_unit_globals(&size);

	if (item->drew)
	{
		*get_global_random_seed_address() = item->seeds_end[0];
		*get_global_local_random_seed_address() = item->seeds_end[1];
	}
	if (item->globals_size && item->globals_changed)
		memcpy(real, item->globals_end, item->globals_size);
	if (item->garbage)
		halo_ptick_garbage_add(item->garbage);
}

/* the deferred list halves, in the order the run recorded them; a
disconnect's old place in the lists was the object's (light's) sphere before
the update (the snapshot's), an event for the pending readers */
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
				struct object_datum *object = object_get(entry->index);
				extern struct cluster_partition collideable_object_cluster_partition, noncollideable_object_cluster_partition;
				struct cluster_partition *partition = TEST_FLAG(object->object.flags, _object_has_collision_model_bit) ?
					&collideable_object_cluster_partition : &noncollideable_object_cluster_partition;

				/* (diagnostics) a head pointing at a reference already freed: the
				replay would assert in the walk; named and passed over */
				if (object->object.first_cluster_reference_index != NONE &&
					!datum_try_and_get(partition->cluster_reference_data, object->object.first_cluster_reference_index))
				{
					static int reports;

					if (reports++ < 20)
						platform_log("ptick-replay: tick %ld item root %lx (abs %d, thread %d, state %d, id %u): object %lx's cluster reference head %lx is stale at the deferred disconnect (entry %d of %d): skipped",
							game_time_get(), (unsigned long)item->object_index, (int)item->absolute_index, item->thread, item_state(item), item->id,
							(unsigned long)entry->index, (unsigned long)object->object.first_cluster_reference_index, k, item->deferred_count);
					object->object.first_cluster_reference_index = NONE;
					break;
				}

				for (e = 0; e < item->count; e++)
					if (item->entries[e].kind == _snapshot_object && item->entries[e].index == entry->index)
					{
						const struct object_datum *before = (const struct object_datum *)(item->ring + item->entries[e].offset);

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
			{
				real_point3d center;
				float radius;
				int e;

				/* the light's sphere before the update: the snapshot's position,
				the radius (the definition's) as now */
				if (halo_ptick_light_sphere(entry->index, &center, &radius))
					for (e = 0; e < item->count; e++)
						if (item->entries[e].kind == _snapshot_light && item->entries[e].index == entry->index &&
							halo_ptick_light_position_offset() + sizeof(real_point3d) <= item->entries[e].size)
						{
							memcpy(&center, item->ring + item->entries[e].offset + halo_ptick_light_position_offset(), sizeof(center));
							halo_ptick_relink_event(&center, radius);
							break;
						}
				light_disconnect_from_map_list_half(entry->index);
			}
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
	struct run_state *run = &committer()->run;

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
					game_time_get(), (unsigned long)object_index, abort_names[run->aborted ? run->abort_reason : 0],
					name ? name : "?", size, run->aborted ? " (aborted item)" : "");
			reported = 1;
			reports++;
		}
	}
	census.check_items++;
	if (reported)
		census.check_differences++;
}

/* ---------- the speculative run itself (DRY and KEEP share it) */

/* snapshot + run on this thread; returns the abort reason (none = completed).
On an abort the tree IS restored; the chains' real pointers are back either
way. in_fifo: the item is a pending one (its chains predicted from the
pending items before it) */
static int speculate(struct ptick_thread *t, struct ptick_item *item, int (*update)(long object_index), int soft, int in_fifo)
{
	struct run_state *run = &t->run;
	int k, was_speculating = halo_ptick_speculating;

	run->aborted = 0;
	run->abort_reason = _ptick_abort_none;
	run->abort_name = NULL;
	run->soft_hits = 0;
	memset(run->soft_counts, 0, sizeof(run->soft_counts));
	t->soft_now = soft;
	run->item = item;
	item->outcome = _ptick_abort_none;
	item->abort_name = NULL;
	item->started_us = vita_host_time_us();
	if (in_fifo && (unsigned long)(unsigned short)item->absolute_index < table_count)
		started_at[(unsigned short)item->absolute_index] = update_serial;
	if (!snapshot_take(t, item, item->object_index))
	{
		run->item = NULL;
		item->outcome = _ptick_abort_tree_too_big;
		item_set_state(item, _item_aborted);
		return _ptick_abort_tree_too_big;
	}
	t->tally.snapshot_bytes += item->used;
	for (k = 0; k < item->count; k++)
		if (item->entries[k].kind == _snapshot_object && absolute_of(item->entries[k].index) < table_count)
		{
			/* (the object's sphere before this speculation, from the snapshot:
			item_validate's passed-over candidates) */
			const struct object_datum *before = (const struct object_datum *)(item->ring + item->entries[k].offset);

			pre_sphere[absolute_of(item->entries[k].index)].center = before->object.bounding_sphere_center;
			pre_sphere[absolute_of(item->entries[k].index)].radius = before->object.bounding_sphere_radius;
			own_stamp[absolute_of(item->entries[k].index)] = item->id;
		}
	FENCE();
	tree_gen_move(item, 1);
	FENCE();
	/* (Halo 2) the loop's bracket before a root's update: woken cleared (the
	slot is in the snapshot: a restore undoes it; the rerun does it again) */
	halo_ptick_sleep_begin(item->object_index);
	item->event_start = event_count;
	item->relink_at_start = relink_seq;
	item->serial_at_start = serial_seq;
	chains_begin(t, item, in_fifo);
	run->phases_mark = halo_objects_phases_mark();
	if (t == committer())
		run->collision_user_depth = global_current_collision_user_depth;
	if (setjmp(run->escape) == 0)
	{
		/* HALO_PTICK_SKIP_RUN=1 (DRY): the A side of a speed-matched A/B -
		the snapshot and restore's cost without the run */
		static int skip = -1;

		if (skip < 0)
			skip = getenv("HALO_PTICK_SKIP_RUN") && atoi(getenv("HALO_PTICK_SKIP_RUN"));
		halo_ptick_speculating = 1;
		t->speculating = 1;
		item->result = skip ? 0 : update(item->object_index);
		t->speculating = 0;
		halo_ptick_speculating = was_speculating;
		chains_end(t, item);
		FENCE();
		item->park_seq_end = __atomic_load_n(&park_seq, __ATOMIC_SEQ_CST);
		item->relink_at_end = relink_seq;
		item->serial_at_end = serial_seq;
		if (lookahead > 0 && v4_wanted())
			item->tree_hash = tree_hash(item);
		FENCE();
		tree_gen_move(item, 1);
		item->us = vita_host_time_us() - item->started_us;
		t->tally.spec_us += item->us;
		run->item = NULL;
		if (in_fifo && (unsigned long)(unsigned short)item->absolute_index < table_count)
			spec_done_at[(unsigned short)item->absolute_index] = update_serial;
		item_set_state(item, _item_speculated);
		__atomic_add_fetch(&gate_epoch, 1, __ATOMIC_RELEASE);
		return _ptick_abort_none;
	}
	/* the guard's longjmp: whatever the run left open (the phase stack,
	the collision users' stack - a vehicle's update pushes one around its
	physics -, a marker session) */
	t->speculating = 0;
	halo_ptick_speculating = was_speculating;
	chains_end(t, item);
	if (t == committer())
		global_current_collision_user_depth = run->collision_user_depth;
	halo_objects_phases_unwind(run->phases_mark);
	halo_ptick_object_marker_cleanup();
	halo_ptick_cluster_marker_cleanup();
	if (t == committer() && (run->abort_reason == _ptick_abort_datum_new || run->abort_reason == _ptick_abort_datum_delete))
		census_name(run->abort_name);
	snapshot_restore(item);
	FENCE();
	tree_gen_move(item, 1);
	if ((unsigned long)(unsigned short)item->absolute_index < table_count)
		abort_at[(unsigned short)item->absolute_index] = update_serial;
	item->outcome = run->abort_reason;
	item->abort_name = run->abort_name;
	item->us = vita_host_time_us() - item->started_us;
	t->tally.spec_us += item->us;
	run->item = NULL;
	item_set_state(item, _item_aborted);
	return run->abort_reason;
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

/* HALO_PTICK_CHECK_STATICS=1 (DRY + CHECK, a Linux debug build's tool): the
program's own data and bss copied before a root's speculative run and
compared after it - what a speculation changes OUTSIDE the game state (a
static, a memo, a counter: nothing the tree's snapshot puts back, and
nothing the arena compare sees). Each address is named once
("ptick-statics"; nm on the binary gives the symbol); this file's own
bookkeeping and the profilers' counters show up too. */
#if defined(__linux__) && !defined(__vita__)
extern char __data_start[], _end[];
static unsigned char *statics_copy;
static uintptr_t statics_seen[512];
static int statics_seen_count;

static int statics_wanted(void)
{
	static int wanted = -1;

	if (wanted < 0)
		wanted = getenv("HALO_PTICK_CHECK_STATICS") && atoi(getenv("HALO_PTICK_CHECK_STATICS"));
	return wanted;
}

static void statics_before(void)
{
	unsigned long size = (unsigned long)(_end - __data_start);

	if (!statics_copy)
		statics_copy = (unsigned char *)malloc(size);
	if (statics_copy)
		memcpy(statics_copy, __data_start, size);
}

static void statics_after(long object_index, short type)
{
	unsigned long size = (unsigned long)(_end - __data_start), o;
	const unsigned char *now = (const unsigned char *)__data_start;

	if (!statics_copy || !memcmp(statics_copy, now, size))
		return;
	for (o = 0; o + 4 <= size; o += 4)
	{
		uintptr_t address = (uintptr_t)(now + o);
		int k;

		if (!memcmp(statics_copy + o, now + o, 4))
			continue;
		/* (this file's copy pointer itself, and what was named already - by 16 bytes) */
		for (k = 0; k < statics_seen_count; k++)
			if (statics_seen[k] == (address & ~(uintptr_t)15))
				break;
		if (k < statics_seen_count || statics_seen_count >= 512)
			continue;
		statics_seen[statics_seen_count++] = address & ~(uintptr_t)15;
		platform_log("ptick-statics: tick %ld root %lx %s: %p was %02x%02x%02x%02x now %02x%02x%02x%02x",
			game_time_get(), (unsigned long)object_index, type_names[type & (CENSUS_TYPES - 1)], (void *)address,
			statics_copy[o + 3], statics_copy[o + 2], statics_copy[o + 1], statics_copy[o], now[o + 3], now[o + 2], now[o + 1], now[o]);
	}
}
#else
static int statics_wanted(void) { return 0; }
static void statics_before(void) {}
static void statics_after(long object_index, short type) { (void)object_index; (void)type; }
#endif

void halo_ptick_dry_run(long object_index, short type, int (*update)(long object_index))
{
	unsigned long long started = vita_host_time_us();
	struct ptick_thread *t = committer();
	struct ptick_item *item = &dry_item;
	int outcome, k;

	if (!tables_ensure())
		return;
	thread_register(0);
	thread_tables_ensure(t);
	census.roots++;
	census.by_type_roots[type & (CENSUS_TYPES - 1)]++;
	census.last_type = type;
	census.last_hits = 0;
	census.last_outcome = _ptick_abort_none;
	if (!type_speculated(type) || !slot_speculated((long)absolute_of(object_index)))
		return;
	if (check_enabled())
	{
		check_count = halo_tick_hash_allocations_now(check_before, CHECK_ALLOCATIONS - 2);
		check_before[check_count] = get_random_seed();
		check_before[check_count + 1] = *get_global_local_random_seed_address();
	}
	item_init(item, object_index, (long)absolute_of(object_index), type);
	item->thread = 0;
	item->id = ++next_item_id;
	t->ring_head = t->ring_tail = 0;
	if (statics_wanted() && check_enabled())
		statics_before();
	outcome = speculate(t, item, update, soft_mask(), 0);
	if (statics_wanted() && check_enabled())
	{
		/* (compared with the tree put back, as the serial run will find things) */
		if (outcome == _ptick_abort_none)
			snapshot_restore(item);
		statics_after(object_index, type);
	}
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
			spec_copy = (unsigned char *)malloc(t->ring_size);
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
	item_unstamp(item);
	t->ring_head = t->ring_tail = 0;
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
	census.last_hits = t->run.soft_hits | (outcome == _ptick_abort_none ? 0 : 1u << outcome);
	for (k = 0; k < NUMBER_OF_PTICK_ABORTS; k++)
		census.soft_events[k] += t->run.soft_counts[k];
	if (t->run.soft_counts[_ptick_abort_random] || t->run.soft_counts[_ptick_abort_local_random])
	{
		census.drawing_roots++;
		census.random_draws += t->run.soft_counts[_ptick_abort_random] + t->run.soft_counts[_ptick_abort_local_random];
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
	census_merge();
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

/* ---------- the ready gate */

static int gate_wanted(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_GATE");

	return !(setting && atoi(setting) == 0);
}

/* an object's root slot (its tree's update is that root's) */
static unsigned long root_slot_of(unsigned long absolute_index)
{
	int guard = 0;

	while (absolute_index < table_count && guard++ < 8)
	{
		struct object_header_datum *header = (struct object_header_datum *)((char *)object_header_data->data + object_header_data->size * absolute_index);
		struct object_datum *object = header->identifier ? header->datum : NULL;

		if (!object || object->object.parent_object_index == NONE)
			break;
		absolute_index = (unsigned long)(object->object.parent_object_index & 0xFFFF);
	}
	return absolute_index;
}

static struct neighbours *nb_entry(unsigned long slot)
{
	struct neighbours *entry = &nb_next[slot];

	if (entry->tick != update_serial)
	{
		entry->tick = update_serial;
		entry->count = entry->known = entry->many = 0;
	}
	return entry;
}

static void nb_put(unsigned long slot, unsigned long other)
{
	struct neighbours *entry = nb_entry(slot);
	int k;

	for (k = 0; k < entry->count; k++)
		if (entry->roots[k] == (unsigned short)other)
			return;
	if (entry->count < PTICK_NEIGHBOURS)
		entry->roots[entry->count++] = (unsigned short)other;
	else
		entry->many = 1;
}

/* (the committer) a root's update is known: its entry for the next tick */
static void nb_known(unsigned long slot)
{
	struct neighbours *entry;

	if (slot >= table_count)
		return;
	entry = nb_entry(slot);
	entry->known = 1;
	entry->identifier = (unsigned short)((struct object_header_datum *)((char *)object_header_data->data + object_header_data->size * slot))->identifier;
}

/* (the committer) the root in `slot` read the object in `read` */
static void nb_read(unsigned long slot, unsigned long read)
{
	unsigned long other;

	if (slot >= table_count || read >= table_count)
		return;
	other = root_slot_of(read);
	if (other == slot || other >= table_count)
		return;
	nb_put(slot, other);
	nb_put(other, slot);
}

/* whether the root in `slot` may be speculated now (any thread; the tables it
reads are last tick's and the states' stamps: a stale answer costs a rerun) */
static int root_ready(long slot, long object_index)
{
	const struct neighbours *entry;
	long point = committer_abs;
	int k;

	if (!gate_wanted())
		return 1;
	if ((unsigned long)slot >= table_count)
		return 0;
	entry = &nb_now[slot];
	if (entry->tick != nb_now_serial || !entry->known || entry->many ||
		entry->identifier != (unsigned short)((unsigned long)object_index >> 16))
		return 0;
	for (k = 0; k < entry->count; k++)
	{
		long other = entry->roots[k];

		if (other < slot)
		{
			if (other < point || spec_done_at[other] == update_serial)
				continue;
			return 0;
		}
		if (started_at[other] == update_serial)
			return 0;
	}
	return 1;
}

static void item_undone(struct ptick_item *item)
{
	if ((unsigned long)(unsigned short)item->absolute_index < table_count)
		spec_done_at[(unsigned short)item->absolute_index] = 0;
}

/* HALO_PTICK_TYPES=<mask of object types> (all by default): only roots of
these types are speculated, the others run serially at their point (a
bisecting switch: which kind of root's speculation leaves something behind) */
static int type_speculated(short type)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_TYPES");

	return !setting || ((strtoul(setting, NULL, 0) >> (type & 31)) & 1);
}

/* HALO_PTICK_SLOTS=from-to (the same switch by header slot; "!from-to": all but) */
static int slot_speculated(long absolute_index)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_SLOTS");
	long from, to;
	int inverted;

	if (!setting || !*setting)
		setting = "0-65535";
	inverted = *setting == '!';
	if (sscanf(setting + inverted, "%ld-%ld", &from, &to) != 2)
		return 1;
	if ((absolute_index >= from && absolute_index <= to) == inverted)
		return 0;
	/* HALO_PTICK_TICKS=from-to: and only in these ticks */
	{
		const char *ticks = HALO_ENV_ONCE("HALO_PTICK_TICKS");

		if (ticks && sscanf(ticks, "%ld-%ld", &from, &to) == 2 && (game_time_get() < from || game_time_get() > to))
			return 0;
	}
	return 1;
}

/* ---------- the helpers (P3): the look-ahead items taken by the tick's spinning helpers */

/* HALO_PTICK_ABORT_BACKOFF=n (16; 0 off): a root whose speculation ABORTED
(a guard: a grouped device, a firing weapon's sound, a creation) is not
claimed again for n ticks - it runs serially at its point meanwhile, as it
would have after the abort, without the snapshot, the restore and a window
slot (Cairo: 32-39 of 55 roots a tick aborted every tick, the machines).
Which roots are speculated never changes a result. */
static int claim_backed_off(long absolute_index)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_ABORT_BACKOFF");
	unsigned long ticks = setting ? (unsigned long)atol(setting) : 16;

	if (!ticks || (unsigned long)absolute_index >= table_count || !abort_at[absolute_index] ||
		update_serial - abort_at[absolute_index] > ticks)
		return 0;
	__atomic_add_fetch(&census.backed_off, 1, __ATOMIC_RELAXED);
	return 1;
}

static int helper_take(void *context, int thread);

/* a helper's thread slot, registered at its first item */
static struct ptick_thread *helper_thread(int thread)
{
	struct ptick_thread *t;

	if (thread <= 0 || thread >= PTICK_THREADS_MAXIMUM)
		return NULL;
	t = &threads[thread];
	thread_register(thread);
	thread_tables_ensure(t);
	return t->ring && t->logged_stamp ? t : NULL;
}

/* the item claimed: its tree's objects stamped as its own (nothing else
touched), a serial run on the committer that already looked one of them up
waited out (it may be writing it: the Dekker pair of halo_ptick_read_note),
then STARTED - unless the committer stole it meanwhile */
static void helper_speculate(struct ptick_thread *t, struct ptick_item *item)
{
	unsigned short list[PTICK_TREE_MAXIMUM];
	int count, k;
	unsigned long seq;
	struct object_header_datum *header;
	struct object_datum *object;
	long object_index = item->object_index;

	count = 0;
	/* (tree_list, inline: the root, its children, their siblings) */
	{
		long stack[PTICK_TREE_MAXIMUM];
		int depth = 0;

		stack[depth++] = object_index;
		while (depth > 0 && count < PTICK_TREE_MAXIMUM)
		{
			long index = stack[--depth];

			while (index != NONE && count < PTICK_TREE_MAXIMUM)
			{
				header = object_header_try_and_get(index);
				if (!header || !header->datum)
					break;
				object = header->datum;
				list[count++] = (unsigned short)absolute_of(index);
				if (object->object.first_child_object_index != NONE && depth < PTICK_TREE_MAXIMUM)
					stack[depth++] = object->object.first_child_object_index;
				if (object->object.parent_object_index == NONE)
					break;
				index = object->object.next_object_index;
			}
		}
	}
	for (k = 0; k < count; k++)
		if (list[k] < table_count)
			own_stamp[list[k]] = item->id;
	FENCE();
	seq = __atomic_load_n(&serial_seq, __ATOMIC_SEQ_CST);
	if (seq & 1)
	{
		for (k = 0; k < count; k++)
			if (list[k] < table_count && serial_seen[list[k]] == seq)
			{
				{
					/* (a wait for the committer: never a pure spin - this
					helper may sit, boosted, on the core of a thread the
					committer's run itself waits for: the marker lock's holder) */
					unsigned long spins = 0;

					while (__atomic_load_n(&serial_seq, __ATOMIC_SEQ_CST) == seq && item_state(item) == _item_claimed)
					{
						spin_relax();
						if ((++spins & 127) == 0)
							halo_mt_spin_helper_rest();
					}
				}
				break;
			}
	}
	if (!item_state_cas(item, _item_claimed, _item_started))
	{
		/* stolen: the stamps back */
		for (k = 0; k < count; k++)
			if (list[k] < table_count && own_stamp[list[k]] == item->id)
				own_stamp[list[k]] = 0;
		return;
	}
	t->tally.items++;
	if (speculate(t, item, helper_update, RANDOM_BITS, 1) == _ptick_abort_tree_too_big)
		t->tally.trees_too_big++;
	else
		t->tally.ahead++;
}

/* mt_spin.h's take: the next wanted root claimed under the lock (the scan
index is the committer's too: it moves it past its serial point) */
/* the next root for thread t (helpers and the committer's own look-ahead):
the lowest reserved item whose root is ready, else new slots reserved - in
index order: the FIFO stays sorted - until one is ready or the window is
full. The item comes back CLAIMED for t (its ring, nothing touched yet). */
static struct ptick_item *claim_ready(struct ptick_thread *t)
{
	struct ptick_item *item = NULL;
	long object_index = NONE, absolute_index;
	short type = 0;
	int k;

	items_lock_take_as(t->index);
	if (phase_stop || !items || !object_header_data)
	{
		items_lock_give();
		return NULL;
	}
	for (k = 0; k < item_count; k++)
	{
		struct ptick_item *pending = item_at(k);

		if (item_state(pending) == _item_reserved && root_ready((long)(unsigned short)pending->absolute_index, pending->object_index))
		{
			item = pending;
			break;
		}
	}
	while (!item && item_count < lookahead)
	{
		struct ptick_item *slot;

		for (;;)
		{
			{
				long point = __atomic_load_n(&committer_abs, __ATOMIC_SEQ_CST);

				if (scan_absolute_index <= point)
					scan_absolute_index = point + 1;
			}
			if (scan_absolute_index >= object_header_data->count)
			{
				absolute_index = NONE;
				break;
			}
			/* (the far window: the helpers start m slots past the committer's
			point; the roots between are the committer's, at the point) */
			if (far_window > 0 && scan_absolute_index < committer_abs + far_window)
				scan_absolute_index = committer_abs + far_window;
			absolute_index = scan_absolute_index++;
			/* (a root that is in a pending item's tree already - a weapon a unit's
			speculation dropped - is left to its serial point: one item per object) */
			if ((unsigned long)absolute_index < table_count && own_stamp[absolute_index])
				continue;
			if (claim_backed_off(absolute_index))
				continue;
			if (helper_wanted(absolute_index, &object_index, &type) && type_speculated(type) && slot_speculated(absolute_index))
				break;
		}
		if (absolute_index == NONE)
			break;
		slot = item_slot();
		if (!slot)
		{
			/* (the FIFO full: the window closes until the committer pops) */
			scan_absolute_index = absolute_index;
			break;
		}
		item_init(slot, object_index, absolute_index, type);
		slot->thread = 0;
		slot->ring = threads[0].ring;
		slot->ring_size = threads[0].ring_size;
		slot->ring_start = slot->ring_end = 0;
		slot->id = ++next_item_id;
		item_set_state(slot, _item_reserved);
		item_counted();
		if (root_ready(absolute_index, object_index))
			item = slot;
	}
	if (item)
	{
		item->thread = t->index;
		item->ring = t->ring;
		item->ring_size = t->ring_size;
		item->ring_start = item->ring_end = t->ring_tail;
		/* (the committer may have stolen it at its point meanwhile; or passed
		its slot as this claim was made - its point moves without the lock -:
		the item is given up, the loop drops it) */
		if (!item_state_cas(item, _item_reserved, _item_claimed))
		{
			item->ring_start = item->ring_end = 0;
			item = NULL;
		}
		else if ((long)(unsigned short)item->absolute_index <= __atomic_load_n(&committer_abs, __ATOMIC_SEQ_CST) &&
			item_state_cas(item, _item_claimed, _item_stolen))
		{
			item->ring_start = item->ring_end = 0;
			item = NULL;
		}
	}
	items_lock_give();
	return item;
}

/* mt_spin.h's take: 0 ran an item, 1 the phase is over, 2 nothing now */
static int helper_take(void *context, int thread)
{
	struct ptick_thread *t = helper_thread(thread);
	struct ptick_item *item;

	(void)context;
	if (!t || phase_stop)
		return 1;
	{
		unsigned long epoch = __atomic_load_n(&gate_epoch, __ATOMIC_ACQUIRE);

		if (epoch == t->gate_seen)
			return 2;
		item = claim_ready(t);
		if (!item)
		{
			t->gate_seen = epoch;
			return phase_stop ? 1 : 2;
		}
	}
	helper_speculate(t, item);
	return 0;
}

/* (item_settle_at_point) the committer's own look-ahead item: 1 when it ran one */
static int committer_ahead(void)
{
	struct ptick_thread *t = committer();
	struct ptick_item *item;
	unsigned long long from;

	if (!helpers_on || phase_stop || !t->ring || !items || !object_header_data)
		return 0;
	item = claim_ready(t);
	if (!item)
		return 0;
	item_set_state(item, _item_started);
	from = vita_host_time_us();
	if (speculate(t, item, helper_update, RANDOM_BITS, 1) == _ptick_abort_tree_too_big)
		t->tally.trees_too_big++;
	else
		t->tally.ahead++;
	census.own_ahead++;
	census.own_ahead_us += vita_host_time_us() - from;
	return 1;
}

/* ---------- KEEP (HALO_PTICK=2): the serial side of the loop */

void halo_ptick_objects_update_begin(int allow_lookahead,
	int (*wanted)(long absolute_index, long *object_index, short *type), int (*update)(long object_index))
{
	const char *setting;
	int k;

	/* (no tick thread: the loop's thread is the epoch's MUTATOR for the
	loop - in both modes, so a DRY side and a KEEP side of a pair agree: while
	a helpers' phase is open (halo_mt_parallel) a thread that is neither the
	mutator nor a helper with the tick view reads the render's view of the
	game state and none of the tick's caches, so the committer's serial
	reruns must count as the tick; and the tick's own render-coupled tests
	(object_drawn_within, the sleep rule) must answer as they do with a tick
	thread, where the tick is the mutator throughout. Cleared at the loop's
	end: the render that follows on this thread keeps its own view) */
	adapt_decide();
	loop_started_us = vita_host_time_us();
	halo_ptick_loop_open = halo_ptick_mode() != 0;
	if (base_mode() != 0 && !halo_epoch_threaded && !halo_mutator_stack_low)
	{
		thread_register(0);
		if (threads[0].stack_high)
		{
			static int said;

			halo_mutator_stack_low = threads[0].stack_low;
			halo_mutator_stack_high = threads[0].stack_high;
			mutator_registered = 1;
			if (!said++)
				platform_log("ptick: the object loop's thread is the epoch's mutator for the loop (no tick thread): stack %lx..%lx",
					(unsigned long)halo_mutator_stack_low, (unsigned long)halo_mutator_stack_high);
		}
	}
	if (halo_ptick_mode() != 2)
	{
		lookahead = 0;
		halo_ptick_lookahead_on = 0;
		helpers_on = 0;
		halo_ptick_speculating = 0;
		halo_ptick_logging = 0;
		return;
	}
	/* (the ready gate: what the roots read in the last loop predicts this one) */
	{
		struct neighbours *swap = nb_now;

		nb_now = nb_next;
		nb_next = swap;
		nb_now_serial = update_serial;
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
			platform_log("ptick: look-ahead with Halo 2's object sleep: the root's slot is tree state, begin at the speculation, end at the serial point");
	}
	if (!tables_ensure())
		lookahead = 0;
	halo_ptick_lookahead_on = lookahead;
	thread_register(0);
	thread_tables_ensure(committer());
	for (k = 0; k < thread_count; k++)
		if (threads[k].ring)
			threads[k].ring_head = threads[k].ring_tail = 0;
	event_count = 0;
	event_overflow_at = 0;
	scan_absolute_index = 0;
	serial.open = 0;
	serial.logging = 0;
	item_head = 0;
	item_count = 0;
	phase_stop = 0;
	helpers_on = 0;
	committer_abs = 0;
	__atomic_add_fetch(&gate_epoch, 1, __ATOMIC_RELEASE);
	{
		static int far = -1;

		if (far < 0)
			far = getenv("HALO_PTICK_FAR") ? atoi(getenv("HALO_PTICK_FAR")) : 0;
		far_window = far;
	}
	halo_ptick_speculating = 1;
	halo_ptick_logging = lookahead > 0;
	if (lookahead > 0)
	{
		if (!items)
			items = (struct ptick_item *)calloc(PTICK_ITEMS_MAXIMUM, sizeof(*items));
		if (items && halo_mt_spin_workers() > 0)
		{
			for (k = 0; k < PTICK_ITEMS_MAXIMUM; k++)
				items[k].state = _item_free;
			helper_wanted = wanted;
			helper_update = update;
			FENCE();
			helpers_on = halo_ptick_workers_begin(helper_take, NULL);
			if (helpers_on)
				census.phases++;
			else
				census.phases_refused++;
		}
	}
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

/* ---------- the parks (HALO_PTICK_PARK=0: off, the drop as before)

A serial run on the committer that READS an object of a pending speculation
must see that tree as it was before the speculation (the serial order: the
pending root is a later one). The tree's snapshot is put back for the run -
and that used to be the end of the item (dropped, rerun at its point; on the
dev Vita 24 of b30's 108 roots a tick, each rerun touching more). But the
speculation's result is as good as it was: so its bytes are PARKED aside
(the committer's buffer), and when the serial run ends they go back - unless
the run WROTE into the tree (its bytes then differ from the snapshot: the
old drop, the bytes staying as the run left them). The item's validity at
its own point is what it was: its reads (V2), its queries (V3) and the
chains say whether the serial run changed anything it had used.

Another thread's speculation may read the parked objects meanwhile: bytes
of the tree BEFORE its speculation where that reader's serial point has it
after. So: a read of an object parked at that moment is invalid; and a read
logged before a park is valid only if the reader's whole run had ended
before the object's first park of the tick (park_seq, taken at each run's
end after its last read; a park takes its number before it moves a byte). */
struct park_record
{
	struct ptick_item *item;
	unsigned long offset;
	struct object_header_datum headers[PTICK_TREE_MAXIMUM];
	struct object_bounds bounds[PTICK_TREE_MAXIMUM];
	unsigned char gone[PTICK_TREE_MAXIMUM];
};
static struct park_record *parks;
static int parks_open;
static unsigned char *park_buffer;
static unsigned long park_size, park_used;

static int park_wanted(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_PARK");

	return !(setting && atoi(setting) == 0);
}

/* (a serial run's read hook; the item speculated and at rest) 1 when parked */
static int item_park(struct ptick_item *item)
{
	struct park_record *record;
	unsigned long sequence, first;
	int k;

	if (item->compacted || !item->count || parks_open >= PTICK_ITEMS_MAXIMUM)
		return 0;
	if (!parks)
		parks = (struct park_record *)malloc(PTICK_ITEMS_MAXIMUM * sizeof(*parks));
	if (!park_buffer)
	{
		park_size = ring_bytes_setting();
		park_buffer = (unsigned char *)malloc(park_size);
	}
	if (!parks || !park_buffer || park_used + item->used > park_size)
		return 0;
	record = &parks[parks_open];
	record->item = item;
	record->offset = park_used;
	first = item->entries[0].offset;
	sequence = __atomic_add_fetch(&park_seq, 1, __ATOMIC_SEQ_CST);
	for (k = 0; k < item->count; k++)
	{
		unsigned long a;

		if (item->entries[k].kind != _snapshot_object || (a = absolute_of(item->entries[k].index)) >= table_count)
			continue;
		if (park_tick[a] != update_serial)
		{
			park_count_of[a] = 0;
			park_first_seq[a] = sequence;
			park_tick[a] = update_serial;
		}
		park_count_of[a]++;
		parked_now[a] = 1;
	}
	FENCE();
	for (k = 0; k < item->count; k++)
	{
		struct snapshot_entry *entry = &item->entries[k];
		struct object_header_datum *header;
		void *base = entry_base(entry, &header);

		record->gone[k] = base == NULL;
		if (!base)
			continue;
		memcpy(park_buffer + record->offset + (entry->offset - first), base, entry->size);
		if (entry->kind == _snapshot_object)
		{
			record->headers[k] = *header;
			if (absolute_of(entry->index) < OBJECT_BOUNDS_CACHE_ENTRIES)
				record->bounds[k] = object_bounds_cache[absolute_of(entry->index)];
		}
	}
	snapshot_restore(item);
	FENCE();
	park_used += item->used;
	parks_open++;
	census.parked++;
	return 1;
}

/* (the serial run over) the parked trees back as their speculations left
them; one the run wrote into is void */
static void parks_end(void)
{
	int p, k;

	for (p = 0; p < parks_open; p++)
	{
		struct park_record *record = &parks[p];
		struct ptick_item *item = record->item;
		unsigned long first = item->entries[0].offset;
		unsigned long marker_at = offsetof(struct object_datum, object.magic_number);
		unsigned long cached_at = offsetof(struct object_datum, object.cached_render_state_index);
		int written = item->compacted;

		for (k = 0; k < item->count; k++)
		{
			struct snapshot_entry *entry = &item->entries[k];
			struct object_header_datum *header;
			const unsigned char *base = (const unsigned char *)entry_base(entry, &header);
			const unsigned char *before = item->ring + entry->offset;

			if (!base || record->gone[k])
			{
				written = 1;
				break;
			}
			if (entry->kind == _snapshot_object)
			{
				/* (the marker stamp and the render's cached state index are
				scratch: the run's own walks stamp what they pass) */
				unsigned long from = marker_at < cached_at ? marker_at : cached_at, to = marker_at < cached_at ? cached_at : marker_at;

				if (header->identifier != entry->header.identifier || header->flags != entry->header.flags ||
					header->type != entry->header.type || header->cluster_index != entry->header.cluster_index ||
					header->data_size != entry->header.data_size)
					written = 1;
				else if (to + sizeof(long) > entry->size)
					written = memcmp(base, before, entry->size) != 0;
				else
					written = memcmp(base, before, from) != 0 ||
						memcmp(base + from + sizeof(long), before + from + sizeof(long), to - from - sizeof(long)) != 0 ||
						memcmp(base + to + sizeof(long), before + to + sizeof(long), entry->size - to - sizeof(long)) != 0;
			}
			else
				written = memcmp(base, before, entry->size) != 0;
			if (written)
				break;
		}
		if (written)
		{
			static int reports;

			if (log_enabled() && reports < 30 && !item->compacted && k < item->count)
			{
				struct snapshot_entry *entry = &item->entries[k];
				struct object_header_datum *header;
				const unsigned char *base = (const unsigned char *)entry_base(entry, &header);
				const unsigned char *before = item->ring + entry->offset;
				unsigned long o = 0;

				if (base)
					for (o = 0; o < entry->size && (base[o] == before[o] || (entry->kind == _snapshot_object &&
						((o >= marker_at && o < marker_at + sizeof(long)) || (o >= cached_at && o < cached_at + sizeof(long))))); o++)
						;
				reports++;
				platform_log("ptick-park: tick %ld serial root %lx wrote into the parked tree of root %lx: entry %d kind %d index %lx %s offset %lu of %lu (header flags %x/%x cluster %d/%d)",
					game_time_get(), (unsigned long)serial.object_index, (unsigned long)item->object_index, k, entry->kind, (unsigned long)entry->index,
					!base ? "gone" : record->gone[k] ? "was gone" : "bytes", o, entry->size,
					base && header ? header->flags : 0, entry->header.flags, base && header ? header->cluster_index : 0, entry->header.cluster_index);
			}
			item_unstamp(item);
			FENCE();
			tree_gen_move(item, 2);
			item->outcome = _ptick_abort_other;
			item->abort_name = "serial touch";
			item_undone(item);
			item_set_state(item, _item_aborted);
			census.park_written++;
		}
		else
		{
			for (k = 0; k < item->count; k++)
			{
				struct snapshot_entry *entry = &item->entries[k];
				struct object_header_datum *header;
				unsigned char *base = (unsigned char *)entry_base(entry, &header);
				unsigned char *after = park_buffer + record->offset + (entry->offset - first);

				if (!base)
					continue;
				if (entry->kind == _snapshot_object)
				{
					header->identifier = record->headers[k].identifier;
					header->flags = record->headers[k].flags;
					header->type = record->headers[k].type;
					header->cluster_index = record->headers[k].cluster_index;
					header->data_size = record->headers[k].data_size;
					if (absolute_of(entry->index) < OBJECT_BOUNDS_CACHE_ENTRIES)
						object_bounds_cache[absolute_of(entry->index)] = record->bounds[k];
					if (marker_at + sizeof(long) <= entry->size)
						memcpy(after + marker_at, base + marker_at, sizeof(long));
					if (cached_at + sizeof(long) <= entry->size)
						memcpy(after + cached_at, base + cached_at, sizeof(long));
				}
				memcpy(base, after, entry->size);
			}
		}
		FENCE();
		for (k = 0; k < item->count; k++)
		{
			unsigned long a;

			if (item->entries[k].kind == _snapshot_object && (a = absolute_of(item->entries[k].index)) < table_count)
				parked_now[a] = 0;
		}
	}
	parks_open = 0;
	park_used = 0;
}

/* (the serial side, the hook off) an event for every object of the tree with
the bounding sphere it has now */
static void tree_sphere_events(long object_index)
{
	struct object_header_datum *header;
	struct object_datum *object;
	int guard = 0;

	while (object_index != NONE && guard++ < PTICK_TREE_MAXIMUM)
	{
		header = (struct object_header_datum *)datum_try_and_get(object_header_data, object_index);
		if (!header || !header->datum)
			return;
		object = header->datum;
		halo_ptick_relink_event(&object->object.bounding_sphere_center, object->object.bounding_sphere_radius);
		if (object->object.first_child_object_index != NONE)
			tree_sphere_events(object->object.first_child_object_index);
		if (object->object.parent_object_index == NONE)
			return;
		object_index = object->object.next_object_index;
	}
}

/* a serial update of a root is about to run on the committer */
static void serial_begin(long object_index)
{
	int k;

	serial_started_us = vita_host_time_us();
	if (!lookahead)
		return;
	serial.open = 1;
	serial.object_index = object_index;
	serial.created_count = 0;
	serial_read_count = 0;
	serial_read_many = 0;
	serial.count = tree_list(object_index, serial.absolute_indices, 0, PTICK_TREE_MAXIMUM);
	for (k = 0; k < serial.count; k++)
		foreign_move(serial.absolute_indices[k], 1);
	serial.logging = items_pending() > 0 || helpers_on;
	__atomic_add_fetch(&serial_seq, 1, __ATOMIC_SEQ_CST);
	FENCE();
}

/* (the read hook, during a serial run) the pending item whose tree holds the
object is dropped in place: restored, marked for its own serial run; a
helper's item under way on it is waited for first, a claimed one stolen */
static void serial_touches(unsigned long absolute_index)
{
	unsigned id = own_stamp[absolute_index];
	static int inside;
	int k, count;

	/* (the restore below looks headers up through the same hook) */
	if (inside)
		return;
	inside = 1;
	count = items_pending();
	for (k = 0; k < count; k++)
	{
		struct ptick_item *item = item_at(k);

		if (item->id != id)
			continue;
		item_settle(item);
		if (item_state(item) == _item_stolen)
		{
			/* (never started: the helper's stamps come off as it backs off;
			this one now, the read goes on live) */
			own_stamp[absolute_index] = 0;
			inside = 0;
			return;
		}
		/* (a serial run's read: the speculation parked for the run, above) */
		if (item_state(item) == _item_speculated && serial.open && park_wanted() && item_park(item))
		{
			inside = 0;
			return;
		}
		item_unstamp(item);
		if (item_state(item) == _item_speculated)
		{
			snapshot_restore(item);
			FENCE();
			tree_gen_move(item, 2);
			item->outcome = _ptick_abort_other;
			item->abort_name = "serial touch";
			item_undone(item);
			item_set_state(item, _item_aborted);
		}
		census.park_dropped++;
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
	/* (the hook off first: putting the parked trees back looks headers up) */
	serial.logging = 0;
	if (parks_open)
		parks_end();
	FENCE();
	__atomic_add_fetch(&serial_seq, 1, __ATOMIC_SEQ_CST);
	serial.open = 0;
	for (k = 0; k < serial.count; k++)
	{
		foreign_move(serial.absolute_indices[k], 1);
		final_mark(serial.absolute_indices[k]);
	}
	/* where the update left the tree's objects: an event each (the passed-over
	candidates of the pending speculations: item_validate) */
	tree_sphere_events(object_index);
	/* (the ready gate) what this root read: its neighbours next tick */
	{
		unsigned long slot = absolute_of(object_index);

		nb_known(slot);
		for (k = 0; k < serial_read_count; k++)
			nb_read(slot, serial_reads[k]);
		if (serial_read_many && slot < table_count)
			nb_entry(slot)->many = 1;
		serial_read_count = 0;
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
	FENCE();
}

/* an item's validity at its serial point (V1-V4 and the chains) */
/* HALO_PTICK_WEAK=0: a passed-over candidate is validated as a full read (as before) */
static int weak_wanted(void)
{
	const char *setting = HALO_ENV_ONCE("HALO_PTICK_WEAK");

	return !(setting && atoi(setting) == 0);
}

static int item_validate(struct ptick_item *item, long object_index)
{
	int k, e, reason, state = item_state(item), weak_saved = 0;

	if (state == _item_stolen)
		return _invalid_stolen;
	if (state != _item_speculated)
		return item->abort_name && !strcmp(item->abort_name, "serial touch") ? _invalid_serial_touch : _invalid_aborted;
	if (item->object_index != object_index)
		return _invalid_identity;
	if (item->compacted)
		return _invalid_compacted;
	if (item->torn)
		return _invalid_torn_walk;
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
	if (v4_wanted() && tree_hash(item) != item->tree_hash)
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

		int bad = 0, why = 0;

		if (foreign[a] != read->foreign || (read->foreign & 1))
			bad = 1;
		/* (the parks) read while parked: its tree's state before its
		speculation, where this root's serial run sees it after; parked
		since the read: only harmless when this run had ended before the
		first park of the object (it then read the speculation's bytes
		throughout, and those are back) */
		else if (read->parked)
			bad = 1, why = 1;
		else
		{
			unsigned parks_now = park_tick[a] == update_serial ? park_count_of[a] : 0;

			if (parks_now != read->park_count && !(read->park_count == 0 && item->park_seq_end < park_first_seq[a]))
				bad = 1, why = 2;
			else if (read->gen_touched)
				bad = !final || gen[a] != read->gen || (read->gen & 1), why = (read->gen & 1) ? 3 : !final ? 4 : 5;
			else if (final != read->saw_final)
				bad = 1, why = 6;
			/* (untouched when first read and not final now: its update comes
			after this root, which sees it as the tick began - so no
			speculation of its tree may have begun while this run was still
			reading: begun at all this tick, it must have begun after the run
			ended. A helper's run can last milliseconds on the Vita.) */
			else if (!final && gen_touched_at[a] == update_serial && !(item->park_seq_end < first_touch_seq[a]))
				bad = 1, why = 7;
		}
		if (!bad)
			continue;
		/* A PASSED-OVER CANDIDATE (weak; HALO_PTICK_WEAK=0: a read like any
		other). The run only ever decided that its queries do not reach the
		object - by its type (2: nothing of it that can change was used) or by
		its packed sphere (1). The serial order's run makes the same decisions
		when the object, AS THAT RUN SEES IT, is out of every query's reach:
		- its tree FINAL now (its update is before this root): where it ended
		  up is a relink event (every sphere a serial run or a commit leaves
		  an object with is one; V3 below: none since this run began may touch
		  a query) - or was in place before the run began;
		- not final (its update comes after this root, which sees it as the
		  tick began): its sphere before its tree's speculation (pre_sphere)
		  and its sphere now - one of the two is that state whatever a helper
		  is doing to it - must both miss every query of this run. */
		if (read->weak && weak_wanted())
		{
			if (read->weak == 2 || final)
			{
				weak_saved = 1;
				continue;
			}
			{
				struct object_header_datum *header = (struct object_header_datum *)((char *)object_header_data->data + object_header_data->size * a);
				struct object_datum *object = header->identifier ? header->datum : NULL;
				struct sphere now, before;
				int q, touched, reached = 0;

				if (object)
				{
					now.center = object->object.bounding_sphere_center;
					now.radius = object->object.bounding_sphere_radius;
					FENCE();
					touched = gen_touched_at[a] == update_serial;
					before = pre_sphere[a];
					for (q = 0; q < item->query_count && !reached; q++)
					{
						real reach = now.radius + item->queries[q].radius + 0.01f;
						real dx = now.center.x - item->queries[q].center.x, dy = now.center.y - item->queries[q].center.y, dz = now.center.z - item->queries[q].center.z;

						if (dx * dx + dy * dy + dz * dz <= reach * reach)
							reached = 1;
						if (touched && !reached)
						{
							reach = before.radius + item->queries[q].radius + 0.01f;
							dx = before.center.x - item->queries[q].center.x, dy = before.center.y - item->queries[q].center.y, dz = before.center.z - item->queries[q].center.z;
							if (dx * dx + dy * dy + dz * dz <= reach * reach)
								reached = 1;
						}
					}
					if (!reached)
					{
						weak_saved = 1;
						continue;
					}
				}
			}
		}
		census.read_why[why]++;
		census.read_weak[read->weak]++;
		{
			struct object_header_datum *read_header = (struct object_header_datum *)((char *)object_header_data->data + object_header_data->size * a);

			census.read_pairs[item->type & 15][read_header->type & 15]++;
		}
		return _invalid_read;
	}
	if (weak_saved)
		census.weak_saved++;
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

/* a pending item not kept: its tree put back as before the speculation
(the item is at rest: settled by the caller) */
static void item_drop(struct ptick_item *item, int reason)
{
	int state = item_state(item);

	if (state == _item_speculated)
	{
		snapshot_restore(item);
		FENCE();
		tree_gen_move(item, 2);
		item_undone(item);
	}
	census.invalid[reason]++;
	if (state == _item_aborted && item->abort_name != NULL && !strcmp(item->abort_name, "serial touch"))
		last_drop = "serial_touch";
	else if (state == _item_aborted)
	{
		census.aborts[item->outcome]++;
		last_drop = abort_names[item->outcome];
		if (item->outcome == _ptick_abort_datum_new || item->outcome == _ptick_abort_datum_delete || item->outcome == _ptick_abort_other)
			last_drop = item->abort_name ? item->abort_name : last_drop;
		if (item->thread != 0 && (item->outcome == _ptick_abort_datum_new || item->outcome == _ptick_abort_datum_delete))
			census_name(item->abort_name);
	}
	else if (state == _item_stolen)
		last_drop = "stolen";
	else
		last_drop = invalid_names[reason];
}

/* a valid item kept: the deferred list halves replayed, the chains
applied, the tree final */
static void item_commit(struct ptick_item *item, short type)
{
	int k;
	unsigned long long t0 = vita_host_time_us();

	deferred_replay(item);
	/* (where the kept update left the tree's objects: item_validate's passed-over candidates) */
	for (k = 0; k < item->count; k++)
		if (item->entries[k].kind == _snapshot_object)
		{
			struct object_datum *object = (struct object_datum *)entry_base(&item->entries[k], NULL);

			if (object)
				halo_ptick_relink_event(&object->object.bounding_sphere_center, object->object.bounding_sphere_radius);
		}
	census.replay_us += vita_host_time_us() - t0;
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
	long size;
	void *real = halo_ptick_unit_globals(&size);

	if (!spec_copy)
		spec_copy = (unsigned char *)malloc(item->ring_size);
	if (spec_copy)
		for (k = 0; k < item->count; k++)
		{
			void *base = entry_base(&item->entries[k], NULL);

			if (base)
				memcpy(spec_copy + item->entries[k].offset, base, item->entries[k].size);
		}
	snapshot_restore(item);
	FENCE();
	tree_gen_move(item, 2);
	seeds_before[0] = get_random_seed();
	seeds_before[1] = *get_global_local_random_seed_address();
	if (item->globals_size)
		memcpy(globals_before, real, item->globals_size);
	/* (Halo 2: the loop's bracket before the update, as the speculation had it) */
	halo_ptick_sleep_begin(item->object_index);
	serial_begin(item->object_index);
	result = update(item->object_index);
	serial_end(item->object_index);
	if (spec_copy)
	{
		static int reports_tree;

		k = spec_compare(item, spec_copy, item->object_index, type, "kept and the serial");
		differ += k;
		census.check_tree += k > 0;
		if (k > 0 && reports_tree++ < 40)
			platform_log("ptick-check: tick %ld root %lx: the item ran on thread %d for %llu us; torn %d, reads %d, queries %d, deferred %d; relinks during its run %lu (seq %lu..%lu), serial runs %lu..%lu; abs %d",
				game_time_get(), (unsigned long)item->object_index, item->thread, item->us, item->torn, item->read_count, item->query_count, item->deferred_count,
				(item->relink_at_end - item->relink_at_start) / 2, item->relink_at_start, item->relink_at_end, item->serial_at_start, item->serial_at_end, (int)item->absolute_index);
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
	if (item->globals_size && (item->globals_changed ? memcmp(real, item->globals_end, item->globals_size) != 0 :
		memcmp(real, globals_before, item->globals_size) != 0))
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
in a stand-alone item whose snapshot borrows the committer's ring tail and
gives it back) */
static struct ptick_item point_item;

int halo_ptick_speculate_commit(long object_index, short type, int (*update)(long object_index), int *result)
{
	unsigned long long started = vita_host_time_us();
	unsigned long absolute_index = absolute_of(object_index);
	struct ptick_thread *t = committer();
	struct ptick_item *item = NULL;
	unsigned long tail_before = t->ring_tail;
	int from_ring = 0, reason;

	if (!tables_ensure())
		return 0;
	census.roots++;
	census.by_type_roots[type & (CENSUS_TYPES - 1)]++;
	/* the pending items the loop passed over (their roots not updated this
	tick after all) are dropped; the one at this root is the candidate */
	while (items_pending() && (unsigned long)(unsigned short)item_at(0)->absolute_index < absolute_index)
	{
		item_settle(item_at(0));
		item_drop(item_at(0), item_state(item_at(0)) == _item_stolen ? _invalid_stolen : _invalid_skipped);
		item_pop_head();
	}
	/* (the helpers' scan moved past this root: none claims it from here) */
	if (helpers_on)
	{
		/* (no lock: the claims move their scan past the point themselves,
		claim_ready. On the dev Vita the committer waited 2.4 ms a tick for the
		items' lock, taken here at every root while a helper scanned under it.
		A slot claimed just as the committer passes it is safe as it was: its
		tree stamped, the serial run that looks its objects up steals the item) */
		__atomic_store_n(&committer_abs, (long)absolute_index, __ATOMIC_SEQ_CST);
		__atomic_add_fetch(&gate_epoch, 1, __ATOMIC_RELEASE);
	}
	if (items_pending() && (unsigned long)(unsigned short)item_at(0)->absolute_index == absolute_index)
	{
		item = item_at(0);
		from_ring = 1;
		item_settle_at_point(item);
		if (item_state(item) == _item_stolen)
		{
			/* claimed, never started: taken at the point */
			census.invalid[_invalid_stolen]++;
			item_pop_head();
			item = NULL;
			from_ring = 0;
		}
	}
	if (!item && ((helpers_on && !point_wanted()) || !type_speculated(type) || !slot_speculated((long)absolute_index)))
	{
		/* (helpers on, HALO_PTICK_POINT=0) no speculation at the point: the
		root runs serially, as the loop would */
		census.point_serial++;
		last_drop = "point";
		halo_ptick_sleep_begin(object_index);
		serial_begin(object_index);
		return 0;
	}
	if (!item)
	{
		/* at the serial point (P2a): speculate now */
		item = &point_item;
		item_init(item, object_index, (long)absolute_index, type);
		item->thread = 0;
		item->id = ++next_item_id;
		tail_before = t->ring_tail;
		census.at_point++;
		{
			unsigned long long t0 = vita_host_time_us();
			int outcome = speculate(t, item, update, RANDOM_BITS, 0);

			census.point_us += vita_host_time_us() - t0;
			if (outcome == _ptick_abort_tree_too_big)
			{
			t->tally.trees_too_big++;
			t->ring_tail = tail_before;
			census.rerun++;
			last_drop = "tree_too_big";
			halo_ptick_sleep_begin(object_index);
			serial_begin(object_index);
			return 0;
			}
		}
	}
	{
		unsigned long long t0 = vita_host_time_us();

		reason = item_validate(item, object_index);
		census.validate_us += vita_host_time_us() - t0;
	}
	/* (the ready gate) what this root's speculation read: its neighbours next
	tick (a root rerun serially adds what the rerun reads) */
	if (lookahead && (unsigned long)absolute_index < table_count)
	{
		int r;

		nb_known(absolute_index);
		for (r = 0; r < item->read_count; r++)
			if (!item->reads[r].weak)
				nb_read(absolute_index, item->reads[r].absolute_index);
		if (item->read_overflow)
			nb_entry(absolute_index)->many = 1;
	}
	/* HALO_PTICK_DEPS=<file>: every speculated root with its time and the
	objects it read (a study's input: which roots depend on which) */
	{
		static FILE *deps;
		static int state = -1;

		if (state < 0)
		{
			const char *path = getenv("HALO_PTICK_DEPS");

			deps = path && *path ? fopen(path, "w") : NULL;
			state = deps != NULL;
		}
		if (deps)
		{
			int r;

			fprintf(deps, "%ld %d %d %llu %d %d %d :", game_time_get(), (int)(unsigned short)item->absolute_index, (int)item->type, item->us,
				item_state(item) == _item_speculated, reason, item->query_count);
			for (r = 0; r < item->read_count; r++)
			{
				struct object_header_datum *read_header = (struct object_header_datum *)((char *)object_header_data->data +
					object_header_data->size * item->reads[r].absolute_index);
				struct object_datum *read_object = read_header->identifier ? read_header->datum : NULL;
				long root = item->reads[r].absolute_index;
				int guard = 0;

				/* (the read object's root: where its tree's update is in the loop) */
				while (read_object && read_object->object.parent_object_index != NONE && guard++ < 8)
				{
					root = read_object->object.parent_object_index & 0xFFFF;
					read_header = (struct object_header_datum *)((char *)object_header_data->data + object_header_data->size * root);
					read_object = read_header->identifier ? read_header->datum : NULL;
				}
				fprintf(deps, " %ld%s", root, item->reads[r].weak == 2 ? "t" : item->reads[r].weak == 1 ? "s" : "");
			}
			fprintf(deps, "\n");
		}
	}
	if (reason != _invalid_none)
	{
		unsigned long long t0 = vita_host_time_us();

		item_drop(item, reason);
		census.drop_us += vita_host_time_us() - t0;
		if (from_ring)
			item_pop_head();
		else
		{
			item_unstamp(item);
			t->ring_tail = tail_before;
		}
		census.rerun++;
		census.rerun_us += vita_host_time_us() - started;
		halo_ptick_sleep_begin(object_index);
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
		t->ring_tail = tail_before;
	}
	return 1;
}

/* (no helpers) the window filled on this thread, as P2b */
void halo_ptick_lookahead(long object_index, int (*wanted)(long absolute_index, long *object_index, short *type), int (*update)(long object_index))
{
	long absolute_index = (long)absolute_of(object_index);
	struct ptick_thread *t = committer();

	if (!lookahead || !object_header_data || helpers_on)
		return;
	if (!items)
		items = (struct ptick_item *)calloc(PTICK_ITEMS_MAXIMUM, sizeof(*items));
	if (!items || !t->ring)
		return;
	if (scan_absolute_index <= absolute_index)
		scan_absolute_index = absolute_index + 1;
	while (item_count < lookahead && scan_absolute_index < object_header_data->count)
	{
		long index;
		short type;

		if ((unsigned long)scan_absolute_index < table_count && own_stamp[scan_absolute_index])
		{
			scan_absolute_index++;
			continue;
		}
		if (wanted(scan_absolute_index, &index, &type))
		{
			struct ptick_item *item = item_slot();
			int outcome;

			if (!item)
				break;
			item_init(item, index, scan_absolute_index, type);
			item->thread = 0;
			item->ring = t->ring;
			item->ring_size = t->ring_size;
			item->ring_start = item->ring_end = t->ring_tail;
			item->id = ++next_item_id;
			item_set_state(item, _item_started);
			item_counted();
			outcome = speculate(t, item, update, RANDOM_BITS, 1);
			if (outcome == _ptick_abort_tree_too_big)
			{
				t->tally.trees_too_big++;
				/* (no room in the ring for this one: the window ends here;
				the item stays, dropped at its root as tree_too_big) */
				if (item_count > 1)
					break;
			}
			else
				t->tally.ahead++;
		}
		scan_absolute_index++;
	}
}

int halo_ptick_pending_root(long absolute_index, long *object_index, short *type)
{
	int k, count;

	if (!lookahead || !(count = items_pending()))
		return 0;
	census.pending_us += 0; /* (the scan below is short: counted by its callers' timing elsewhere) */
	for (k = 0; k < count; k++)
	{
		struct ptick_item *item = item_at(k);

		if ((long)(unsigned short)item->absolute_index == absolute_index)
		{
			item_settle_at_point(item);
			if (item_state(item) != _item_speculated)
				return 0;
			*object_index = item->object_index;
			*type = item->type;
			return 1;
		}
		if ((long)(unsigned short)item->absolute_index > absolute_index)
			break;
	}
	/* no pending item has this slot as its root, but one holds it in its TREE
	(a child its speculation detached - a dropped weapon - which the loop would
	now see as a root): that item is dropped in place, its tree put back, so
	the loop tests the slot as the serial order has it (still a child) */
	if ((unsigned long)absolute_index < table_count && own_stamp[absolute_index])
	{
		census.invalid[_invalid_serial_touch]++;
		serial_touches((unsigned long)absolute_index);
	}
	return 0;
}

void halo_ptick_pool_compacted(void)
{
	int k, count;

	if (!items)
		return;
	/* the helpers out of the objects before they move (the stop under the
	lock: a claim under way completes before it, and is settled below) */
	items_lock_take();
	phase_stop = 1;
	items_lock_give();
	count = items_pending();
	for (k = 0; k < count; k++)
	{
		item_settle(item_at(k));
		item_at(k)->compacted = 1;
	}
}

/* (objects.c) a root run serially (its speculation dropped, or none), once the run is done */
void halo_ptick_rerun_done(long object_index, short type)
{
	char what[64];

	serial_end(object_index);
	census.serial_us += vita_host_time_us() - serial_started_us;
	snprintf(what, sizeof(what), "rerun:%s", last_drop);
	root_trace(object_index, type, what);
	last_drop = "";
}

/* (objects.c, as objects_update ends) */
static void mutator_release(void)
{
	if (mutator_registered)
	{
		halo_mutator_stack_low = halo_mutator_stack_high = 0;
		mutator_registered = 0;
	}
}

void halo_ptick_objects_update_end(void)
{
	int mode = halo_ptick_mode();

	halo_ptick_loop_open = 0;

	/* no more claims (the stop under the lock: a claim under way completes
	before it and is settled below); the items the loop never reached
	settled and dropped */
	if (lookahead)
	{
		items_lock_take();
		phase_stop = 1;
		items_lock_give();
	}
	while (items_pending())
	{
		item_settle(item_at(0));
		item_drop(item_at(0), item_state(item_at(0)) == _item_stolen ? _invalid_stolen : _invalid_skipped);
		item_pop_head();
	}
	if (helpers_on)
	{
		halo_ptick_workers_end();
		helpers_on = 0;
	}
	halo_ptick_speculating = 0;
	halo_ptick_logging = 0;
	mutator_release();
	census.events += event_count;
	census_merge();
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
	if (base_mode() == 2)
	{
		census.loop_us += vita_host_time_us() - loop_started_us;
		census.adapt_ticks++;
		if (adapt_serial_now)
			census.adapt_serial_ticks++;
	}
	if (mode == 1 || base_mode() == 2)
		census_report(base_mode());
}
