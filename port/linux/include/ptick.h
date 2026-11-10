/* ptick.h

The parallel game tick (perf/parallel-tick, ~/halo-test-out/ptick-runs/NOTES.md):
speculative root-object updates, validated and committed in the serial
loop's order, so the simulation stays byte for byte what the serial loop
computes. This header is the SPECULATION side: a run of object_update(root)
under a thread-local flag, with GUARDS where the run would touch anything
but its own tree (a datum made or deleted, a memory pool block, damage, a
sound, the AI, the network) - the guard aborts the run (longjmp to the
item's start), the tree's snapshot is put back, and the serial run does
the item as before - and DEFERRALS where it would relink shared lists (the
cluster partitions, the lights), which are recorded and replayed at the
commit. The random seeds and the units'/objects' globals are CHAINS across
roots: a speculation works on private copies started at the real values,
and the commit keeps them only if the real ones are still where it started.

HALO_PTICK=0 (default): the old loop, nothing of this runs.
HALO_PTICK=1 DRY: on the tick thread, before every root's normal update:
  snapshot, speculative run, restore - then the normal update. Nothing the
  speculative run did survives, so the tick hash must be IDENTICAL to =0;
  the census ("ptick-dry" every 300 ticks) says how many roots, and how much
  of the update time, a speculation would have kept, and why the rest abort.
HALO_PTICK=2 KEEP: on the tick thread, at each root's serial point: snapshot,
  speculative run; aborted -> restore and the normal update; else the
  deferred list halves are replayed in order, the chains applied, and the
  speculative result IS the update. The tick hash must be IDENTICAL to =0:
  that proves the deferrals and the chains (no reordering yet).
HALO_PTICK_CHECK=1 (with =1): every game-state allocation hashed before the
  speculative run and after the restore, each difference logged by name:
  finds a write the guards and the snapshot miss. _CHECK_FROM/_TO: the ticks;
  _CHECK_EVERY=n: every nth root.
HALO_PTICK_SOFT=<bits> (DRY): a guarded side effect recorded and skipped
  instead of aborting (the census's "what would a deferral buy").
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

/* nonzero on a thread while it runs a speculative item */
extern __thread int halo_ptick_speculating;

/* a guard, called while a speculative run is under way on this thread:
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
/* (random_math.c) the thread's stand-in seed: the real seed's value as the
run began, drawn from since */
unsigned long *halo_ptick_soft_random_seed(int local);

/* a deferral: the shared-list half of a relink is NOT run now; recorded
with its object or light for the commit. Returns nonzero when speculating
(the caller skips the list half) */
int halo_ptick_defer(int what);
int halo_ptick_defer_object(int what, long index);
/* (objects.c) a reconnect's list half with the bounding sphere and location the
update had at that moment (the node matrices change them later in the update) */
int halo_ptick_defer_reconnect(long object_index, const void *center, float radius, const void *location);

/* (objects.c) the DRY run of one root: snapshot, speculative update (the
loop's own update function), restore, census; the caller then runs the
normal update. type: the header's type, for the census */
void halo_ptick_dry_run(long object_index, short type, int (*update)(long object_index));
/* (objects.c) the normal update's time for the census (DRY) */
void halo_ptick_dry_note_time(long object_index, unsigned long long us);
/* (objects.c) HALO_PTICK=2: the root speculated at its serial point and
kept when valid - returns nonzero then, with the update's result; zero when
the caller must run the normal update */
int halo_ptick_speculate_commit(long object_index, short type, int (*update)(long object_index), int *result);
/* (objects.c) a garbage object met by a speculative run: counted by the run (nonzero), added
at its commit; zero when the caller counts as before */
int halo_ptick_garbage_counted(void);
/* (objects.c) a dropped speculation's serial rerun finished (the root trace) */
void halo_ptick_rerun_done(long object_index, short type);
/* (objects.c) objects_update's end: the census */
void halo_ptick_objects_update_end(void);

#endif
