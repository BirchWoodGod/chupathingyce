/* ptick.h

The parallel game tick (perf/parallel-tick, ~/halo-test-out/ptick-runs/NOTES.md):
speculative root-object updates, validated and committed in the serial
loop's order, so the simulation stays byte for byte what the serial loop
computes. This header is the SPECULATION side: a run of object_update(root)
under a flag, with GUARDS where the run would touch anything but its own
tree (a datum made or deleted, a memory pool block, damage, a sound, the AI,
the network, another object attached) - the guard aborts the run (longjmp to
the item's start), the tree's snapshot is put back, and the serial run does
the item as before - and DEFERRALS where it would relink shared lists (the
cluster partitions, the lights), which are recorded and replayed at the
commit. The random seeds and the units' globals are CHAINS across roots: a
speculation works on private copies started at the values the chain will
have at its serial point, and the commit keeps them only if the real ones
are there.

HALO_PTICK=0 (default): the old loop, nothing of this runs.
HALO_PTICK=1 DRY: on the tick thread, before every root's normal update:
  snapshot, speculative run, restore - then the normal update. Nothing the
  speculative run did survives, so the tick hash must be IDENTICAL to =0;
  the census ("ptick-dry" every 300 ticks) says how many roots, and how much
  of the update time, a speculation would have kept, and why the rest abort.
HALO_PTICK=2 KEEP: at each root's serial point: snapshot, speculative run;
  aborted -> restore and the normal update; else the deferred list halves
  are replayed in order, the chains applied, and the speculative result IS
  the update. The tick hash must be IDENTICAL to =0: that proves the
  deferrals and the chains (no reordering yet).
HALO_PTICK_LOOKAHEAD=k (with =2): the roots AHEAD of the serial point are
  speculated too, up to k pending (P2b: on the same thread; P3: by the
  tick's spinning helpers, mt_spin.h, when HALO_MT_SPIN=1 made them - the
  tick thread is the COMMITTER), and each is VALIDATED at its serial point:
  V1 it completed; V2 every object it read outside its tree is in the state
  the serial order gives it (the read log against the per-object
  generations); V3 no root committed since its run relinked an object or a
  light within reach of any collision or illumination query it made (the
  relink events against its query volumes); V4 its own tree's bytes are
  those it left (nothing wrote into it since); and the chains are where it
  started them. With helpers also: no relink ran while one of its list walks
  was under way (a torn walk). An invalid item is restored and run serially.
  The tick hash must stay IDENTICAL for every k, helpers or not.
HALO_PTICK_CHECK=1 (with =1): every game-state allocation hashed before the
  speculative run and after the restore, each difference logged by name:
  finds a write the guards and the snapshot miss. _CHECK_FROM/_TO: the ticks;
  _CHECK_EVERY=n: every nth root. (with =2): a VALID item is verified by the
  serial run before it is kept (the serial result stands): "ptick-check"
  names each root whose kept result would have differed - a hole in V1-V4.
HALO_PTICK_SOFT=<bits> (DRY): a guarded side effect recorded and skipped
  instead of aborting (the census's "what would a deferral buy").
HALO_PTICK_RING_KB=n: each speculating thread's snapshot ring (1024).
HALO_PTICK_LOG=1: the census every 300 ticks (on with CHECK too). */

#ifndef __HALO_PTICK_H
#define __HALO_PTICK_H

enum
{
	_ptick_abort_none,
	_ptick_abort_datum_new,
	_ptick_abort_datum_delete,
	_ptick_abort_pool,
	_ptick_abort_random,
	_ptick_abort_local_random,
	_ptick_abort_damage,
	_ptick_abort_sound,
	_ptick_abort_network,
	_ptick_abort_other,
	_ptick_abort_tree_too_big,
	NUMBER_OF_PTICK_ABORTS
};

enum
{
	_ptick_deferred_reconnect,
	_ptick_deferred_disconnect,
	_ptick_deferred_lights,
	_ptick_deferred_light_disconnect,
	NUMBER_OF_PTICK_DEFERRALS
};

/* HALO_PTICK (read again when the settings change) */
int halo_ptick_mode(void);

/* nonzero while ANY thread may be running a speculative item (the whole
object loop in KEEP mode; a DRY run); the cheap first test of every guard.
Whether THIS thread speculates is halo_ptick_speculating_here(), resolved
by the stack (no thread-local storage: the Vita's __thread is emulated, a
call for every read) */
extern int halo_ptick_speculating;
int halo_ptick_speculating_here(void);
#define HALO_PTICK_SPECULATING() (halo_ptick_speculating && halo_ptick_speculating_here())

/* a guard, called while a speculative run may be under way: on a thread
that is not speculating it returns 0 and nothing happens; on one that is it
either ABORTS the run (longjmp; never returns) or, for a side effect
HALO_PTICK_SOFT names (a bit per reason: the census's "what if this were
deferred" question, DRY only), records it and returns nonzero - the caller
then skips the operation and returns a neutral result (NONE, FALSE, a
stand-in seed). name: what was about to happen (an array's), for the
census; may be NULL */
int halo_ptick_guard(int reason, const char *name);
#define HALO_PTICK_GUARDED(reason, name) (halo_ptick_speculating && halo_ptick_guard(reason, name))
/* the same for a data array: one outside the game state (the terminal's
lines, a debug array) is no simulation state and passes */
struct data_array;
int halo_ptick_guard_datum(int reason, const struct data_array *data);
#define HALO_PTICK_GUARDED_DATUM(reason, data) (halo_ptick_speculating && halo_ptick_guard_datum(reason, data))
/* a guard for code with scratch of its own that only one thread may use at
a time (a body's limp relaxation): aborts a speculation on a HELPER thread
only; the committer, speculating or not, is that one thread */
int halo_ptick_guard_on_helper(int reason, const char *name);
/* (random_math.c) the thread's stand-in seed: the chain's value as the
run began, drawn from since */
unsigned long *halo_ptick_soft_random_seed(int local);
/* whether the object is in the tree the speculative run under way updates
(a write into any other object is a guard: object_attach_to_node, object_delete) */
int halo_ptick_in_tree(long object_index);
/* (units.c) the units' globals block this thread works on: a speculating
thread's private copy, else the real block given */
void *halo_ptick_unit_globals_pick(void *real);

/* a deferral: the shared-list half of a relink is NOT run now; recorded
with its object or light for the commit. Returns nonzero when speculating
(the caller skips the list half) */
int halo_ptick_defer(int what);
int halo_ptick_defer_object(int what, long index);
/* (objects.c) a reconnect's list half with the bounding sphere and location the
update had at that moment (the node matrices change them later in the update) */
int halo_ptick_defer_reconnect(long object_index, const void *center, float radius, const void *location);

/* ---------- the look-ahead's validation (P2b): what the serial side records */

/* the READ LOG: every lookup of an object header (objects.h's inline lookups,
the collision walks' candidates) while a speculative run is on - noted for
the objects outside the run's tree, with the object's generations */
extern int halo_ptick_logging;
void halo_ptick_read_note(long object_index);
#define HALO_PTICK_READ(index) do { if (__builtin_expect(halo_ptick_logging, 0)) halo_ptick_read_note(index); } while (0)
void halo_ptick_read_candidate(long object_index, int level);
#define HALO_PTICK_READ_CANDIDATE(index, level) do { if (__builtin_expect(halo_ptick_logging, 0)) halo_ptick_read_candidate(index, level); } while (0)
/* the QUERY LOG: a collision query's volume (collisions.c, objects.c), an
illumination query's point (object_lights.c) */
void halo_ptick_query_sphere(const void *center, float radius);
void halo_ptick_query_segment(const void *point, const void *vector);
/* the RELINK EVENTS: an object's or a light's partition list half run by the
serial side (a serial update, a commit's replay, a creation, a deletion), with
the sphere it went in or out with (objects.c's and object_lights.c's list halves) */
void halo_ptick_relink_event(const void *center, float radius);
/* (P3) the serial side's list halves bracketed: a helper's list walk that
overlaps one is torn - its item invalid */
void halo_ptick_relink_begin(void);
void halo_ptick_relink_end(void);
/* (P3, objects.c's thread-local marker session, object_lights.c's
illumination walk) a helper's walk over the partition lists begins / ends */
void halo_ptick_walk_begin(void);
void halo_ptick_walk_end(void);
/* an object written by the serial side outside its own tree's update (the
damage's victim, an attach's parent and child, a deletion): its generation
moves so a pending speculation that read it is invalid */
void halo_ptick_touch(long object_index);
/* (objects.c) an object made or freed in the datum */
void halo_ptick_object_created(long object_index);
void halo_ptick_object_deleted(long object_index);
/* (memory_pool.c) the object pool is about to be compacted: every pending
snapshot's addresses are stale; the helpers' items under way are waited out */
void halo_ptick_pool_compacted(void);

/* ---------- the loop's side (objects.c) */

/* objects_update's loop begins (after the activation prologue): the
look-ahead's tables for this tick, the helpers' phase; allow_lookahead 0 keeps
the roots at their serial points (Halo 2's object sleep brackets the update:
not reordered yet). wanted: the loop's own test of a header slot (nonzero with
the root's index and type when the loop would update it); update: the loop's
update of a root */
void halo_ptick_objects_update_begin(int allow_lookahead,
	int (*wanted)(long absolute_index, long *object_index, short *type), int (*update)(long object_index));
/* (objects.c) the DRY run of one root: snapshot, speculative update (the
loop's own update function), restore, census; the caller then runs the
normal update. type: the header's type, for the census */
void halo_ptick_dry_run(long object_index, short type, int (*update)(long object_index));
/* (objects.c) the normal update's time for the census (DRY) */
void halo_ptick_dry_note_time(long object_index, unsigned long long us);
/* (objects.c) HALO_PTICK=2: the root at its serial point - its pending
speculation validated and kept, or made now and kept - returns nonzero
then, with the update's result; zero when the caller must run the normal
update (then halo_ptick_rerun_done after it) */
int halo_ptick_speculate_commit(long object_index, short type, int (*update)(long object_index), int *result);
/* (objects.c) after the root at its serial point: the roots ahead of it
speculated, up to HALO_PTICK_LOOKAHEAD pending - on this thread when no
helpers run (the helpers fill the window themselves) */
void halo_ptick_lookahead(long object_index, int (*wanted)(long absolute_index, long *object_index, short *type), int (*update)(long object_index));
/* (objects.c, the loop) a header slot whose root has a pending speculation: the
loop takes it as it would have found it at that root's speculation (the run may
have deactivated it; a lower root's serial change to it dropped the item) -
nonzero with the root's index and type. A helper's item under way on it is
waited for first */
/* nonzero while the look-ahead may hold pending roots (halo_ptick_pending_root answers 0 otherwise) */
extern int halo_ptick_lookahead_on;
int halo_ptick_pending_root(long absolute_index, long *object_index, short *type);
/* (objects.c) a garbage object met by a speculative run: counted by the run (nonzero), added
at its commit; zero when the caller counts as before */
int halo_ptick_garbage_counted(void);
/* (objects.c) a root's serial update finished (one the speculation did not keep) */
void halo_ptick_rerun_done(long object_index, short type);
/* (objects.c) objects_update's loop ends: pending items dropped, the helpers'
phase closed, the census */
void halo_ptick_objects_update_end(void);

#endif
