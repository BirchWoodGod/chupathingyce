/* mt_spin.h

(perf/parallel-tick-2) The tick's helpers (mt_spin.c): threads that SPIN
while a tick runs, pinned to the cores with idle time (the render worker's
core 1, the game thread's core 0 while it waits at the tick's join), below
the game's threads' priority so they only take what those leave. A phase of
the tick hands them work with no wake-up: a helper takes its first item
within a few microseconds of the phase's begin where the sleeping pool's
workers (mt_pool.c) woke 40+ us later. HALO_MT_SPIN=1 makes them (OFF by
default); every user of them has a switch of its own. */

#ifndef __HALO_MT_SPIN_H
#define __HALO_MT_SPIN_H

/* the helpers (made at the first call, from the tick thread: HALO_MT_SPIN=1,
HALO_MT_SPIN_WORKERS how many, 2 by default; HALO_MT_SPIN_CORES "1,0" their
cores; HALO_MT_SPIN_PRIORITY_DELTA how far below the tick's priority, 8;
HALO_MT_SPIN_BUDGET_US how long one spins per wake-up, 60000); their count,
0 when none */
int halo_mt_spin_workers(void);

/* (tick_thread.c, around the update) the tick's window: the helpers spin
while it is open and sleep outside it */
void halo_mt_spin_tick_begin(void);
void halo_mt_spin_tick_end(void);

/* ---------- a phase (the interface agreed with perf/parallel-tick): the
helpers call take(context, thread) until it returns 1 (nothing left; 0: an
item ran, 2: nothing now - the helper keeps spinning),
each with the tick's view of the game state (render_epoch.h); begin returns
0 when there are no helpers or another phase is open (the caller then does
everything itself); end returns once no helper is inside take. One phase at
a time, begun and ended by the same thread (the tick's). */
int halo_ptick_workers_begin(int (*take)(void *context, int thread), void *context);
void halo_ptick_workers_end(void);
/* the calling thread's index: 0 the phase's owner (the tick), 1.. the
helpers */
int halo_ptick_thread_index(void);
/* nonzero while a phase is open */
int halo_ptick_workers_open(void);

/* ---------- a batch: function(context, index) for each index 0..count-1
on the helpers and the caller, returning once every item is done (the
caller waits for the helpers' items under way, bounded by one item); the
caller alone when there are no helpers */
void halo_mt_spin_run(long count, void (*function)(void *context, long index), void *context);

/* (tick_thread.c, at the join before the epoch's sweep) the helpers' items
still under way finished - HALO_MT_SPIN_END_WAIT=0 lets a phase end without
waiting for a preempted helper */
void halo_mt_spin_join_wait(void);
/* (the join) the helpers kept out of a phase while the epoch's sweep runs */
void halo_mt_spin_pause(void);
void halo_mt_spin_resume(void);

/* (ptick.c) a helper the phase's owner waits for, raised to the owner's
priority (on) and put back (off); nothing on a host without the primitive */
void halo_mt_spin_helper_boost(int thread_index, int on);

/* HALO_MT_SPIN_LOG=1: the phases' counts logged every 300 ticks */
void halo_mt_spin_stats_tick(void);

#endif
