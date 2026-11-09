/* ptick.h

The parallel game tick (perf/parallel-tick, ~/halo-test-out/ptick-runs/NOTES.md):
speculative root-object updates, validated and committed in the serial
loop's order, so the simulation stays byte for byte what the serial loop
computes. This header is the SPECULATION side: a run of object_update(root)
under a thread-local flag, with GUARDS where the run would touch anything
but its own tree (a datum made or deleted, a memory pool block, a random
draw, damage, a sound, the network) - the guard aborts the run (longjmp to
the item's start), the tree's snapshot is put back, and the serial run does
the item as before - and DEFERRALS where it would relink shared lists (the
cluster partitions, the lights), which are recorded for the commit instead.

HALO_PTICK=0 (default): the old loop, nothing of this runs.
HALO_PTICK=1 DRY: on the tick thread, before every root's normal update:
  snapshot, speculative run, restore - then the normal update. Nothing the
  speculative run did survives, so the tick hash must be IDENTICAL to =0;
  the census ("ptick-dry" every 300 ticks) says how many roots, and how much
  of the update time, a speculation would have kept, and why the rest abort.
HALO_PTICK_CHECK=1 (with =1): every game-state allocation hashed before the
  speculative run and after the restore, each difference logged by name:
  finds a write the guards and the snapshot miss.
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
/* (random_math.c, soft random) the thread's stand-in seed: the real seed's
value as the run began, drawn from since */
unsigned long *halo_ptick_soft_random_seed(int local);
/* (objects.c) objects_update's end: the census */
void halo_ptick_objects_update_end(void);

/* a deferral: the shared-list half of a relink is NOT run now; recorded.
Returns nonzero when speculating (the caller skips the list half) */
int halo_ptick_defer(int what);

/* (objects.c) the DRY run of one root: snapshot, speculative update (the
loop's own update function), restore, census; the caller then runs the
normal update. type: the header's type, for the census */
void halo_ptick_dry_run(long object_index, short type, int (*update)(long object_index));

/* (objects.c) the normal update's time for the census (DRY) */
void halo_ptick_dry_note_time(long object_index, unsigned long long us);

#endif
