/* mt_pool.h

The multi-core steps' fork-join workers (mt_pool.c). */

#ifndef __HALO_MT_POOL_H
#define __HALO_MT_POOL_H

/* the worker threads (made at the first call; HALO_MT_WORKERS, 2 by
default; 0: none) */
int halo_mt_workers(void);

/* function(context, index) for each index 0..count-1, on the workers and
the caller; returns once all are done */
void halo_mt_run(long count, void (*function)(void *context, long index), void *context);

/* the same for the tick's own items, from the tick: each item sees the game
state as the tick does (render_epoch.h halo_epoch_tick_view) - for reads
only, while the tick waits for the batch */
void halo_mt_run_tick(long count, void (*function)(void *context, long index), void *context);

/* the same begun on the workers alone, the caller going on; halo_mt_wait
finishes it (any items left run on the waiter) - before the next batch, and
before anything the batch reads changes */
void halo_mt_start(long count, void (*function)(void *context, long index), void *context);
void halo_mt_wait(void);

#endif
