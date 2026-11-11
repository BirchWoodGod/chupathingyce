/* render_epoch.h

The render epoch: the window in which a game tick (on its own thread,
tick_thread.c) runs alongside the render of the frame before it. The render
walks game state the tick relinks (cluster reference lists, object headers,
effects, decals, lights), and Halo's accessors assume nothing is torn from
under them. Rather than guarding each structure, the epoch makes the tick's
reclamation lazy:

  - a datum the tick deletes is tombstoned: its memory and identifier stay
    intact until the join, the tick's own accessors and iterators treat it as
    gone, the render's still see it (and draw it one frame late at worst);
  - a datum the tick creates is hidden from the render's iterators, whose
    scans would otherwise meet it half-initialised;
  - a memory pool block the tick frees stays allocated until the join;
  - a reference-list insert publishes its node with a release fence.

Stale links then always lead to intact nodes: an unlinked node keeps its
next pointer, no slot is reused, and relinks only ever skip forward, so a
walker mixing old and new links terminates.

The tick thread is the mutator; the game thread (the render) the reader.
The epoch ends at the join, which sweeps the tombstones and frees the
deferred blocks on the game thread, alone. */

#ifndef __HALO_RENDER_EPOCH_H
#define __HALO_RENDER_EPOCH_H

struct data_array;
struct memory_pool;

/* nonzero while a tick overlaps a render */
extern volatile int halo_epoch_active;
/* nonzero once the tick has a thread of its own (HALO_TICK_THREAD=1) */
extern int halo_epoch_threaded;
/* (ptick.c, P3) the collision users' stack (collision_usage.c: a profiling
stack, no simulation state) is left alone whenever more than one thread
runs game code: the tick beside the render, or the tick's helpers inside a
phase (halo_mt_parallel, below) */
extern volatile int halo_mt_parallel;
#define HALO_COLLISION_USERS_SHARED (halo_epoch_threaded || halo_mt_parallel)

/* the tick thread, on itself, before its first tick */
void halo_epoch_register_mutator(void);
/* the tick thread, as the tick starts */
void halo_epoch_begin(void);
/* the game thread, once the tick has been joined: sweeps */
void halo_epoch_end(void);
/* the game state was replaced under the epoch's marks (a checkpoint
revert, a saved game loaded, a new map): they and the deferred frees
refer to memory that no longer holds what they marked, so they are
dropped without touching it */
void halo_epoch_discard(void);

/* nonzero while the multi-core workers (mt_pool.c) run a batch beside
their caller: the tick's own caches and scratch are then the mutator's
alone, as when the tick has a thread of its own */
extern volatile int halo_mt_parallel;

/* is the calling thread the tick thread? */
int halo_epoch_on_mutator(void);
/* the same, inline (data.h's lookups) */
extern unsigned long halo_mutator_stack_low, halo_mutator_stack_high;
static __inline int halo_epoch_on_mutator_inline(void)
{
	unsigned long here = (unsigned long)(__SIZE_TYPE__)__builtin_frame_address(0);

	return here >= halo_mutator_stack_low && here < halo_mutator_stack_high;
}
/* whether the calling thread may use the tick's caches and scratch: the
only thread, or the tick's own */
static __inline int halo_epoch_mutator_alone_inline(void)
{
	return (!halo_epoch_threaded && !halo_mt_parallel) || halo_epoch_on_mutator_inline();
}
/* (perf/cairo-30fps) set by a multi-core worker while it runs one of the
tick's own items (halo_mt_run_tick): the worker then sees the game state as
the tick does - the datums the tick made or deleted this epoch, the live
poses and cluster lists, the tick's elapsed time - where any other reader
sees the render's view. The tick's caches and scratch stay the tick's alone
(halo_epoch_mutator_alone_inline). Read only while halo_mt_parallel. */
/* (perf/cairo-tick) The flag is thread-local, and on the Vita every
__thread access is a call (emulated TLS: __emutls_get_address), which the
compilers made even where the && before it was false (a TLS address is a
"pure" value to them: halo_epoch_sees_tick called it on every call off the
tick thread). So: a plain count of the threads whose flag is set, read
first, and the flag itself read through a call the compiler cannot move
(halo_epoch_tick_view_read, not inlined) - only when some thread has it
set. A thread sets and clears its own flag (halo_epoch_tick_view_set),
counting itself in before setting it and out after clearing it, so a count
of 0 seen by any thread means its own flag is clear: the same answers. */
extern volatile int halo_epoch_tick_view_threads;
int halo_epoch_tick_view_read(void);
void halo_epoch_tick_view_set(int value);
#define halo_epoch_tick_view (halo_epoch_tick_view_threads && halo_epoch_tick_view_read())
/* does the calling thread see the game state as the tick does? */
static __inline int halo_epoch_sees_tick_inline(void)
{
	if (halo_epoch_on_mutator_inline())
		return 1;
	return halo_mt_parallel && halo_epoch_tick_view;
}
int halo_epoch_sees_tick(void);
/* changes with every game state / map replacement (halo_epoch_discard) */
extern unsigned long halo_map_generation;
/* a small number naming the calling thread, by its stack (no system call
after the thread's first call) */
int halo_thread_index(void);

/* the tick deletes a datum during an epoch: tombstones it; 0 when the
delete must proceed as usual */
int halo_epoch_datum_delete(struct data_array *data, long absolute_index);
/* the tick created a datum during an epoch: it is under construction,
hidden from the render, until its constructor says it is ready (or the
join) */
void halo_epoch_datum_created(struct data_array *data, long absolute_index);
void halo_epoch_datum_ready(struct data_array *data, long absolute_index);
/* a constructor's scope: every datum the tick creates between begin and
ready (the object, its widgets, lights, attachments) is ready together */
unsigned long halo_epoch_scope_begin(void);
void halo_epoch_scope_ready(unsigned long scope);

enum
{
	_halo_epoch_datum_live,
	_halo_epoch_datum_tombstoned,
	_halo_epoch_datum_created
};
int halo_epoch_datum_state(const struct data_array *data, long absolute_index);
/* the accessors' test: a tombstone is hidden from the tick, a datum created
this epoch from the render; live otherwise. One byte load when the array
has no marks. */
int halo_epoch_datum_hidden_from_caller(const struct data_array *data, long absolute_index);
/* the lookups' test (datum_get): a tombstone is hidden from the tick; a
datum under construction is hidden from the render only in the arrays
with a constructor long enough to matter (objects: the render reaches
them through links the constructor publishes), any other new datum is
visible at once, a link to it being written after it is filled in */
void halo_epoch_guard_constructions(struct data_array *data);
int halo_epoch_datum_hidden_from_get(const struct data_array *data, long absolute_index);

/* datum_new / datum_delete: logs (the first times per array) a game-state
datum created or deleted by a thread other than the tick while a tick runs,
which the epoch does not protect */
void halo_epoch_check_reader_mutation(const struct data_array *data, long absolute_index, const char *what);
/* an array in the game state that only the render uses (the cached object
render states): exempt from the check */
void halo_epoch_reader_owned(const struct data_array *data);

/* the marks' table (render_epoch.c), read by data.h's inline lookups: an
array with marks has its entry's index plus one in its two padding bytes
at 38, and a byte per slot, 0 for a live datum */
#define HALO_EPOCH_ARRAY_TABLE_SIZE 256
struct halo_epoch_marked_array
{
	struct data_array *data;
	unsigned char *marks;
	unsigned long marked;
	/* the array's size when the marks were made: a new map builds its
	arrays at the same addresses with other sizes */
	long maximum_count;
};
extern struct halo_epoch_marked_array halo_epoch_marked_arrays[HALO_EPOCH_ARRAY_TABLE_SIZE];

/* the tick frees a memory pool block during an epoch: defers it; 0 when the
free must proceed as usual */
int halo_epoch_pool_free(struct memory_pool *pool, void *block);

/* lruv_cache.c: the one recursive lock over the caches the tick and the
render share (the LRUV caches, the texture cache) */
/* (the site and caller are named in the report of a long wait) */
void halo_cache_lock_acquire_at(const char *site, void *caller);
#define halo_cache_lock_acquire() halo_cache_lock_acquire_at(__func__, __builtin_return_address(0))
void halo_cache_lock_release(void);
/* around a wait for the IO thread: lets the lock go if held, and takes it back */
int halo_cache_lock_suspend(void);
void halo_cache_lock_resume(int depth);

/* the game's marker passes (structure clusters, objects, lights: a global
counter and "visited" fields) are used by both the render and the tick;
each kind is held by one thread at a time when the tick has a thread (the
render's visibility walk and the tick's collision tests otherwise tripped
the "marker already begun" assertion, whose fatal path drew from the tick
thread and wedged the Vita) */
enum { _halo_marker_cluster, _halo_marker_object, _halo_marker_light, _halo_marker_count };
void halo_marker_lock(int which);
void halo_marker_unlock(int which);

/* memory_pool.c: releases a block by its header, no validation */
void memory_pool_block_release(struct memory_pool *pool, void *block);


/* (perf/cairo-30fps-2) getenv of a literal switch read again only when the
settings change ("@set", the settings panel: halo_settings_generation) - for
the switches the frame's and the tick's hot paths test, which getenv found by
walking the whole environment each time */
#define HALO_ENV_ONCE(name) (__extension__ ({ \
	extern volatile unsigned long halo_settings_generation; \
	static unsigned long halo_env_seen_ = ~0UL; \
	static char const *halo_env_value_; \
	if (halo_env_seen_ != halo_settings_generation) \
	{ \
		halo_env_value_ = getenv(name); \
		halo_env_seen_ = halo_settings_generation; \
	} \
	halo_env_value_; }))

#endif
