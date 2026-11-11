/* mt_spin.c

(perf/parallel-tick-2) The tick's helpers (mt_spin.h).

Why spinning: on the Vita a sleeping worker woken by a semaphore or a
condition variable gets going 40+ us after its caller (c30/c31 lanes'
bench: a fork-join of 3 empty items 17.9 us, 3 items of ~20 us 60.6 us alone
vs 64.0 us with the workers), so a tick phase made of 20-100 us items could
not win. A helper that already runs, spinning on the phase word, takes its
first item within a few microseconds.

Where they run: the game thread's core 0 and the render worker's core 1 are
busy only part of the frame (b30 beach peak: core0 63-74%, core1 37-49%,
core2 94-95% = the tick), and the kernel schedules each core by priority:
a helper pinned to such a core BELOW the game's threads' priority runs only
in the time they leave, and is preempted the moment they are runnable - the
owner's latency is untouched. Spinning costs power only on a core that was
idle, and only while a tick runs (the tick's window) and within a budget per
wake-up (HALO_MT_SPIN_BUDGET_US), after which a helper sleeps until the next
window or phase begins.

What they may do: items that READ the game state as the tick sees it
(halo_epoch_tick_view) and write only their own result; the phase's caller
is the tick, which waits (halo_ptick_workers_end) before anything an item
reads changes. The exactness of the game is the phase's business: an item's
answer must be the one the serial tick would have computed at the point it
uses it (tools/tick_hash_compare.py decides).

HALO_MT_BENCH_SPIN=1: the grain bench at the helpers' start (the menu,
quiet cores) and HALO_MT_BENCH_TICK=<n>: the same every n ticks from inside
the tick (the render drawing on core 0 and 1 meanwhile - the honest number):
items of 10..1000 us of ALU work and of dependent loads, alone on the caller,
on the helpers + the caller, and on the sleeping pool (mt_pool.c), timed,
with the first helper's latency and the end's wait. */

#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "mt_spin.h"
#include "mt_pool.h"
#include "render_epoch.h"

void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void) __attribute__((weak));
void vita_host_pin_current_thread(int core) __attribute__((weak));
void vita_host_thread_priority_set(int priority) __attribute__((weak));
int vita_host_thread_priority_get(void) __attribute__((weak));
int vita_host_wake_create(const char *name) __attribute__((weak));
int vita_host_wake_wait(int id, unsigned long timeout_us) __attribute__((weak));
void vita_host_wake_signal(int id) __attribute__((weak));
void vita_host_sleep_us(unsigned long microseconds) __attribute__((weak));
long vita_host_thread_self_id(void) __attribute__((weak));
void vita_host_thread_priority_set_other(long id, int priority) __attribute__((weak));
/* (vita_fourth_core.c) the calling thread onto core 3 whatever the setting: 3 when it moved */
int vita_host_fourth_core_move(const char *role) __attribute__((weak));

#define SPIN_MAXIMUM_HELPERS 3

static __inline void spin_relax(void)
{
#if defined(__arm__) || defined(__aarch64__)
	__asm__ __volatile__("yield" ::: "memory");
#elif defined(__i386__) || defined(__x86_64__)
	__asm__ __volatile__("pause" ::: "memory");
#else
	__asm__ __volatile__("" ::: "memory");
#endif
}

static __inline unsigned long long now_us(void)
{
	return vita_host_time_us ? vita_host_time_us() : 0;
}

static struct
{
	int checked;
	int count;
	int cores[SPIN_MAXIMUM_HELPERS];
	int priority_delta;
	unsigned long budget_us;
	int log;
	/* HALO_MT_SPIN_END_WAIT (1 by default): a phase's end waits for the
	helpers' items under way; 0: it does not - a helper preempted mid-item
	(the render worker's or the game thread's core taken back) kept the
	tick waiting ~2 ms a phase on the dev Vita (max 40 ms). The straggler's
	answer lands in its slot unused; the next phase's begin and the tick's
	join (halo_mt_spin_join_wait) wait for it, before any slot is reused
	and before the epoch's sweep frees what it may read */
	int end_wait;
	/* HALO_MT_SPIN_PHASE_ONLY=1: a helper spins only while a phase is open
	(woken by its begin: one semaphore wake-up, 40+ us on the Vita) and
	sleeps the rest of the tick's window - for helpers at the game threads'
	own priority (HALO_MT_SPIN_PRIORITY_DELTA=0), which must not hold a core
	the render needs while there is nothing to do */
	int phase_only;
	/* the tick's window */
	volatile int tick_open;
	/* each helper's semaphore (its sleep outside the window or past its
	budget) and whether it sleeps */
	int wake[SPIN_MAXIMUM_HELPERS];
	volatile int sleeping[SPIN_MAXIMUM_HELPERS];
	/* the phase: its generation (0: none), take and context, the helpers
	inside take, the owner */
	volatile unsigned long phase;
	unsigned long generation;
	int (*take)(void *context, int thread);
	void *context;
	volatile int inside;
	/* (halo_mt_spin_pause) nonzero while the helpers must take nothing */
	volatile int paused;
	pthread_t owner;
	unsigned long long began_us;
	volatile int first_taken;
} spin;

static __thread int spin_thread_index;
/* (the boost, below) the helpers' thread ids and base priorities, and the owner's */
static long helper_ids[4];
static int helper_priorities[4], owner_priority;
static unsigned long boosts;
/* HALO_PTICK_HELPER_PRIO=render|above|<delta>: inside a phase the helpers run
at the owner's priority + delta (render = 0: the render worker's and the game
threads' level; above = -1: one above it), back to their base (+8) at the
phase's end; raised, a helper never spins on "nothing now" (it sleeps 20 us:
no starving of an equal-priority holder on its core). Off when unset. */
static int phase_delta = 0x7fff, phase_raised;
static unsigned long phases_raised;

static int helper_level(int index)
{
	int priority = phase_raised ? owner_priority + phase_delta : helper_priorities[index];

	if (priority > 191)
		priority = 191;
	if (priority < 64)
		priority = 64;
	return priority;
}

/* (ptick.c) the phase's owner waits for a helper's item: that helper raised
to the owner's priority (it then preempts the render worker and finishes
its item, ~0.2-0.4 ms) and put back after. No-op on a host without the
primitive. The helpers hold no pure spin lock, so a boosted one cannot
starve a holder it waits for (the marker lock sleeps in its spin). */
/* A boosted helper puts ITSELF back as its item ends (helper_phase): the
owner may be busy with an item of its own by then, and a helper left at the
game threads' level spinning on "nothing now" starves the thread whose core
it is pinned to - equal priorities do not preempt each other on the Vita -
which froze the game when that thread held the marker lock the tick waited
for (the dev Vita, Nov 10). */
static volatile int helper_boosted[4];
/* (a boost was given in this phase: every helper is put back at its end, whatever the flags say) */
static volatile int boosts_in_phase;

/* (ptick.c) a helper's wait for the owner rests now and then for the same reason */
void halo_mt_spin_helper_rest(void)
{
	if (vita_host_sleep_us)
		vita_host_sleep_us(20);
}

void halo_mt_spin_helper_boost(int thread_index, int on)
{
	int index = thread_index - 1;

	if (!vita_host_thread_priority_set_other || index < 0 || index >= 4 || !helper_ids[index] || !owner_priority ||
		!helper_priorities[index] || owner_priority >= helper_priorities[index])
		return;
	{
		/* HALO_PTICK_BOOST_DELTA (0): the boosted level against the owner's.
		At the owner's own level (the render worker's and the game thread's
		too) the Vita queues the helper behind the thread that has its core
		- equal priorities do not preempt -; -1 puts it ahead of them */
		const char *setting = HALO_ENV_ONCE("HALO_PTICK_BOOST_DELTA");
		int level = owner_priority + (setting ? atoi(setting) : 0);

		if (level < 64)
			level = 64;
		/* (the level first, the flag after: the helper puts itself back
		when it sees the flag - seen before the level was raised, it lowered
		itself, cleared the flag, and then got the raise with nobody left to
		undo it: the dev Vita's second freeze, Nov 10) */
		if (on)
		{
			vita_host_thread_priority_set_other(helper_ids[index], level);
			__atomic_store_n(&helper_boosted[index], 1, __ATOMIC_SEQ_CST);
			__atomic_store_n(&boosts_in_phase, 1, __ATOMIC_RELAXED);
		}
		else if (__atomic_exchange_n(&helper_boosted[index], 0, __ATOMIC_SEQ_CST))
			vita_host_thread_priority_set_other(helper_ids[index], helper_level(index));
	}
	if (on)
		boosts++;
}

/* the counts (HALO_MT_SPIN_LOG=1: logged every 300 ticks) */
/* (ptick.c's adaptive switch) the last tick's time, window to window */
static unsigned long long tick_began_us;
static unsigned long last_tick_us;

unsigned long halo_mt_spin_last_tick_us(void)
{
	return last_tick_us;
}

static struct
{
	unsigned long phases, items_helpers, items_owner, helped_phases, ticks, woken_sleeping, stragglers;
	unsigned long long join_wait_us, join_wait_max_us;
	unsigned long long first_us, first_max_us, end_wait_us, end_wait_max_us;
	unsigned long long helper_spin_us, helper_sleeps, helper_budget_outs;
} stats;

int halo_ptick_thread_index(void)
{
	return spin_thread_index;
}

int halo_ptick_workers_open(void)
{
	return __atomic_load_n(&spin.phase, __ATOMIC_ACQUIRE) != 0;
}

/* (a helper) the open phase's items until none is left or the phase ends */
static void helper_phase(int index)
{
	unsigned long generation = __atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST);
	int (*take)(void *context, int thread);
	void *context;
	unsigned long taken = 0;

	if (!generation || __atomic_load_n(&spin.paused, __ATOMIC_SEQ_CST))
		return;
	__atomic_add_fetch(&spin.inside, 1, __ATOMIC_SEQ_CST);
	/* (ended meanwhile, or another begun, or paused: not this helper's) */
	if (__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST) != generation || __atomic_load_n(&spin.paused, __ATOMIC_SEQ_CST))
	{
		__atomic_sub_fetch(&spin.inside, 1, __ATOMIC_SEQ_CST);
		return;
	}
	take = spin.take;
	context = spin.context;
	halo_epoch_tick_view_set(1);
	while (__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST) == generation && !__atomic_load_n(&spin.paused, __ATOMIC_SEQ_CST))
	{
		if (taken == 0 && !__atomic_exchange_n(&spin.first_taken, 1, __ATOMIC_ACQ_REL) && spin.began_us)
		{
			unsigned long long latency = now_us() - spin.began_us;

			stats.first_us += latency;
			if (latency > stats.first_max_us)
				stats.first_max_us = latency;
		}
		{
			int result = take(context, index + 1);

			if (index < 4 && __atomic_load_n(&helper_boosted[index], __ATOMIC_RELAXED) &&
				__atomic_exchange_n(&helper_boosted[index], 0, __ATOMIC_SEQ_CST) && vita_host_thread_priority_set)
				vita_host_thread_priority_set(helper_level(index));
			if (result == 1)
				break;
			if (result == 0)
				taken++;
			else if (phase_raised && vita_host_sleep_us)
				vita_host_sleep_us(20);
			else
				spin_relax();
		}
	}
	halo_epoch_tick_view_set(0);
	__atomic_add_fetch(&stats.items_helpers, taken, __ATOMIC_RELAXED);
	__atomic_sub_fetch(&spin.inside, 1, __ATOMIC_SEQ_CST);
}

static void helper_sleep(int index)
{
	__atomic_store_n(&spin.sleeping[index], 1, __ATOMIC_SEQ_CST);
	__atomic_thread_fence(__ATOMIC_SEQ_CST);
	/* (the flag set, then the phase word read once more: either this read
	sees a phase begun meanwhile or its begin sees the flag and signals;
	asleep inside the window - past the budget - a phase's begin wakes it;
	the waits are timed all the same) */
	if (vita_host_wake_wait && spin.wake[index] >= 0)
	{
		if (!__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST))
			vita_host_wake_wait(spin.wake[index], 100000);
	}
	else if (vita_host_sleep_us)
		vita_host_sleep_us(200);
	else
	{
		struct timespec rest = { 0, 200000 };

		nanosleep(&rest, NULL);
	}
	__atomic_store_n(&spin.sleeping[index], 0, __ATOMIC_SEQ_CST);
	__atomic_add_fetch(&stats.helper_sleeps, 1, __ATOMIC_RELAXED);
}

/* a sleeping helper woken (a window or a phase begun) */
static void helpers_wake(void)
{
	int index;

	__atomic_thread_fence(__ATOMIC_SEQ_CST);
	for (index = 0; index < spin.count; index++)
	{
		if (__atomic_load_n(&spin.sleeping[index], __ATOMIC_SEQ_CST))
		{
			stats.woken_sleeping++;
			if (vita_host_wake_signal)
				vita_host_wake_signal(spin.wake[index]);
		}
	}
}

static void *helper(void *argument)
{
	int index = (int)(long)argument;

	spin_thread_index = index + 1;
	if (vita_host_thread_self_id && index >= 0 && index < 4)
		helper_ids[index] = vita_host_thread_self_id();
	if (spin.cores[index] == 3)
	{
		/* (the Vita's fourth core, where a kernel plugin allows it: the
		dev Vita has CapUnlocker; else the render worker's core) */
		if (!(vita_host_fourth_core_move && vita_host_fourth_core_move("spin helper") == 3))
		{
			spin.cores[index] = 1;
			if (vita_host_pin_current_thread)
				vita_host_pin_current_thread(1);
		}
	}
	else if (vita_host_pin_current_thread && spin.cores[index] >= 0)
		vita_host_pin_current_thread(spin.cores[index]);
	if (vita_host_thread_priority_set && vita_host_thread_priority_get && spin.priority_delta)
	{
		int priority = vita_host_thread_priority_get() + spin.priority_delta;

		if (priority > 191)
			priority = 191;
		if (priority < 64)
			priority = 64;
		vita_host_thread_priority_set(priority);
		if (index >= 0 && index < 4)
			helper_priorities[index] = priority;
	}
	for (;;)
	{
		unsigned long long woke = now_us();
		unsigned long spins = 0;

		/* outside the window: asleep (phases only: asleep until a phase) */
		while (!__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST) &&
			(spin.phase_only || !__atomic_load_n(&spin.tick_open, __ATOMIC_SEQ_CST)))
			helper_sleep(index);
		/* inside: spinning on the phase word, within the budget */
		while (__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST) ||
			(!spin.phase_only && __atomic_load_n(&spin.tick_open, __ATOMIC_SEQ_CST)))
		{
			if (__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST))
			{
				helper_phase(index);
				woke = now_us();
				continue;
			}
			spin_relax();
			if ((++spins & 255) == 0 && woke)
			{
				unsigned long long now = now_us();

				if (now - woke > spin.budget_us)
				{
					__atomic_add_fetch(&stats.helper_spin_us, now - woke, __ATOMIC_RELAXED);
					__atomic_add_fetch(&stats.helper_budget_outs, 1, __ATOMIC_RELAXED);
					helper_sleep(index);
					woke = now_us();
				}
			}
		}
		if (woke)
			__atomic_add_fetch(&stats.helper_spin_us, now_us() - woke, __ATOMIC_RELAXED);
	}
	return NULL;
}

static void spin_bench(const char *when);
static int bench_start, bench_tick;

int halo_mt_spin_workers(void)
{
	if (!spin.checked)
	{
		const char *setting = getenv("HALO_MT_SPIN");
		int wanted = setting && atoi(setting) != 0 ? 2 : 0, k;

		spin.checked = 1;
		if (wanted && getenv("HALO_MT_SPIN_WORKERS"))
			wanted = atoi(getenv("HALO_MT_SPIN_WORKERS"));
		if (wanted > SPIN_MAXIMUM_HELPERS)
			wanted = SPIN_MAXIMUM_HELPERS;
		if (wanted < 0)
			wanted = 0;
		/* the cores: "1,0" by default (the render worker's, then the game
		thread's; -1 any) */
		{
			const char *cores = getenv("HALO_MT_SPIN_CORES");
			int defaults[SPIN_MAXIMUM_HELPERS] = { 1, 0, -1 };

			for (k = 0; k < SPIN_MAXIMUM_HELPERS; k++)
				spin.cores[k] = defaults[k];
			if (cores)
			{
				for (k = 0; k < SPIN_MAXIMUM_HELPERS && *cores; k++)
				{
					spin.cores[k] = atoi(cores);
					while (*cores && *cores != ',')
						cores++;
					if (*cores == ',')
						cores++;
				}
			}
		}
		spin.priority_delta = getenv("HALO_MT_SPIN_PRIORITY_DELTA") ? atoi(getenv("HALO_MT_SPIN_PRIORITY_DELTA")) : 8;
		spin.budget_us = getenv("HALO_MT_SPIN_BUDGET_US") ? (unsigned long)atol(getenv("HALO_MT_SPIN_BUDGET_US")) : 60000UL;
		spin.log = getenv("HALO_MT_SPIN_LOG") && atoi(getenv("HALO_MT_SPIN_LOG"));
		spin.end_wait = !(getenv("HALO_MT_SPIN_END_WAIT") && atoi(getenv("HALO_MT_SPIN_END_WAIT")) == 0);
		spin.phase_only = getenv("HALO_MT_SPIN_PHASE_ONLY") && atoi(getenv("HALO_MT_SPIN_PHASE_ONLY"));
		{
			const char *prio = getenv("HALO_PTICK_HELPER_PRIO");

			if (prio && !strcmp(prio, "render"))
				phase_delta = 0;
			else if (prio && !strcmp(prio, "above"))
				phase_delta = -1;
			else if (prio && *prio)
				phase_delta = atoi(prio);
		}
		bench_start = getenv("HALO_MT_BENCH_SPIN") && atoi(getenv("HALO_MT_BENCH_SPIN"));
		bench_tick = getenv("HALO_MT_BENCH_TICK") ? atoi(getenv("HALO_MT_BENCH_TICK")) : 0;
		for (k = 0; k < wanted; k++)
		{
			pthread_attr_t attributes;
			pthread_t thread;

			spin.wake[k] = vita_host_wake_create ? vita_host_wake_create("halo spin helper") : -1;
			pthread_attr_init(&attributes);
			pthread_attr_setstacksize(&attributes, 1024 * 1024);
			if (pthread_create(&thread, &attributes, helper, (void *)(long)k) != 0)
			{
				pthread_attr_destroy(&attributes);
				break;
			}
			pthread_attr_destroy(&attributes);
			spin.count++;
		}
		if (wanted || spin.count)
			platform_log("spin helpers: %d (HALO_MT_SPIN_WORKERS; cores %d,%d,%d; priority +%d; budget %lu us a wake-up; "
				"end %s%s)", spin.count, spin.cores[0], spin.cores[1], spin.cores[2], spin.priority_delta, spin.budget_us,
				spin.end_wait ? "waits" : "does not wait", spin.phase_only ? "; spinning in phases only" : "");
		if (spin.count && bench_start)
			spin_bench("at the start");
	}
	return spin.count;
}

/* (the game's thread as it starts the tick, then the tick itself as its
update begins: the second call finds the window open) */
void halo_mt_spin_tick_begin(void)
{
	if (!spin.count)
		return;
	if (!__atomic_load_n(&spin.tick_open, __ATOMIC_SEQ_CST))
	{
		tick_began_us = now_us();
		__atomic_store_n(&spin.tick_open, 1, __ATOMIC_SEQ_CST);
		helpers_wake();
	}
	/* (the bench from the tick's own call, with the tick's view) */
	if (bench_tick > 0 && halo_epoch_on_mutator_inline() && (stats.ticks + 1) % (unsigned long)bench_tick == 0)
		spin_bench("in the tick");
}

void halo_mt_spin_tick_end(void)
{
	if (!spin.count)
		return;
	stats.ticks++;
	if (tick_began_us)
		last_tick_us = (unsigned long)(now_us() - tick_began_us);
	__atomic_store_n(&spin.tick_open, 0, __ATOMIC_SEQ_CST);
	halo_mt_spin_stats_tick();
}

void halo_mt_spin_stats_tick(void)
{
	if (spin.log && stats.ticks % 300 == 0 && stats.phases)
	{
		platform_log("spin helpers: %lu ticks, %lu phases (%lu helped): items %lu on the helpers, %lu on the owner; "
			"first item %.1f us after begin (max %.1f), end wait %.1f us a phase (max %.1f); helpers spun %.1f ms a tick, "
			"%llu sleeps (%llu budget), %lu wake-ups; %lu stragglers, join/begin waits %.1f us a tick (max %.1f)",
			stats.ticks, stats.phases, stats.helped_phases, stats.items_helpers, stats.items_owner,
			stats.helped_phases ? (double)stats.first_us / stats.helped_phases : 0.0, (double)stats.first_max_us,
			(double)stats.end_wait_us / stats.phases, (double)stats.end_wait_max_us,
			(double)stats.helper_spin_us / 1000.0 / stats.ticks, stats.helper_sleeps, stats.helper_budget_outs,
			stats.woken_sleeping, stats.stragglers, (double)stats.join_wait_us / stats.ticks, (double)stats.join_wait_max_us);
	}
}

/* ---------- the phase */

/* ---------- (tick_thread.c, the join) the helpers kept out while the epoch's
sweep frees what a tick deleted: a phase open across the frame (ai_rays.c's
cast-ahead of the next tick's rays) goes on afterwards */
void halo_mt_spin_pause(void)
{
	if (!spin.count)
		return;
	__atomic_store_n(&spin.paused, 1, __ATOMIC_SEQ_CST);
	halo_mt_spin_join_wait();
}

void halo_mt_spin_resume(void)
{
	if (!spin.count)
		return;
	__atomic_store_n(&spin.paused, 0, __ATOMIC_SEQ_CST);
	if (__atomic_load_n(&spin.phase, __ATOMIC_SEQ_CST))
		helpers_wake();
}

int halo_ptick_workers_begin(int (*take)(void *context, int thread), void *context)
{
	if (!spin.count || spin.phase || __atomic_load_n(&spin.paused, __ATOMIC_SEQ_CST))
		return 0;
	/* (the last phase's stragglers out before its slots are reused) */
	halo_mt_spin_join_wait();
	spin.take = take;
	spin.context = context;
	spin.inside = 0;
	spin.first_taken = 0;
	spin.owner = pthread_self();
	spin.began_us = now_us();
	if (!owner_priority && vita_host_thread_priority_get)
		owner_priority = vita_host_thread_priority_get();
	if (phase_delta != 0x7fff && owner_priority && vita_host_thread_priority_set_other)
	{
		int index;

		phase_raised = 1;
		for (index = 0; index < spin.count && index < 4; index++)
			if (helper_ids[index] && helper_priorities[index])
				vita_host_thread_priority_set_other(helper_ids[index], helper_level(index));
		phases_raised++;
	}
	/* (the markers locked and the tick's caches the caller's alone from
	here: render_epoch.h) */
	__atomic_add_fetch(&halo_mt_parallel, 1, __ATOMIC_SEQ_CST);
	if (++spin.generation == 0)
		spin.generation = 1;
	__atomic_store_n(&spin.phase, spin.generation, __ATOMIC_SEQ_CST);
	helpers_wake();
	stats.phases++;
	return 1;
}

void halo_ptick_workers_end(void)
{
	unsigned long long from;

	if (!spin.phase)
		return;
	from = now_us();
	__atomic_store_n(&spin.phase, 0, __ATOMIC_SEQ_CST);
	/* (the items under way finished: they read what the tick changes next -
	unless HALO_MT_SPIN_END_WAIT=0, above) */
	if (spin.end_wait)
		halo_mt_spin_join_wait();
	else if (__atomic_load_n(&spin.inside, __ATOMIC_SEQ_CST))
		stats.stragglers++;
	if (phase_raised || __atomic_exchange_n(&boosts_in_phase, 0, __ATOMIC_SEQ_CST))
	{
		int index;

		phase_raised = 0;
		for (index = 0; index < spin.count && index < 4; index++)
			if (helper_ids[index] && helper_priorities[index] && vita_host_thread_priority_set_other)
			{
				__atomic_store_n(&helper_boosted[index], 0, __ATOMIC_SEQ_CST);
				vita_host_thread_priority_set_other(helper_ids[index], helper_priorities[index]);
			}
	}
	if (spin.first_taken)
		stats.helped_phases++;
	if (from)
	{
		unsigned long long waited = now_us() - from;

		stats.end_wait_us += waited;
		if (waited > stats.end_wait_max_us)
			stats.end_wait_max_us = waited;
	}
	__atomic_sub_fetch(&halo_mt_parallel, 1, __ATOMIC_SEQ_CST);
}

/* (the tick's join, tick_thread.c, and a phase's begin) the helpers' items
still under way finished */
void halo_mt_spin_join_wait(void)
{
	unsigned long long from;
	unsigned long spins = 0;

	if (!spin.count || !__atomic_load_n(&spin.inside, __ATOMIC_SEQ_CST))
		return;
	from = now_us();
	/* (NOT a pure spin: the waiter may be on a helper's core - the game
	thread at the join on core 0 waited for the helper pinned to core 0, which
	runs below it and so never did: the dev Vita hung at 20:25 - a sleep
	every few hundred tests lets the helper finish its item) */
	while (__atomic_load_n(&spin.inside, __ATOMIC_SEQ_CST))
	{
		if (++spins > 200)
		{
			if (vita_host_sleep_us)
				vita_host_sleep_us(50);
			else
			{
				struct timespec rest = { 0, 50000 };

				nanosleep(&rest, NULL);
			}
		}
		else
			spin_relax();
	}
	if (from)
	{
		unsigned long long waited = now_us() - from;

		stats.join_wait_us += waited;
		if (waited > stats.join_wait_max_us)
			stats.join_wait_max_us = waited;
	}
}

/* ---------- a batch on the phase */

struct spin_batch
{
	void (*function)(void *context, long index);
	void *context;
	long count;
	volatile long next;
	volatile long done;
};

static int spin_batch_take(void *context, int thread)
{
	struct spin_batch *batch = (struct spin_batch *)context;
	long index = __atomic_fetch_add(&batch->next, 1, __ATOMIC_ACQ_REL);

	(void)thread;
	if (index >= batch->count)
		return 1;
	batch->function(batch->context, index);
	__atomic_add_fetch(&batch->done, 1, __ATOMIC_ACQ_REL);
	return 0;
}

void halo_mt_spin_run(long count, void (*function)(void *context, long index), void *context)
{
	struct spin_batch batch;
	long index;

	if (count <= 0)
		return;
	batch.function = function;
	batch.context = context;
	batch.count = count;
	batch.next = 0;
	batch.done = 0;
	if (count == 1 || !halo_ptick_workers_begin(spin_batch_take, &batch))
	{
		for (index = 0; index < count; index++)
			function(context, index);
		return;
	}
	/* the caller's share */
	{
		long taken = 0;

		while (!spin_batch_take(&batch, 0))
			taken++;
		stats.items_owner += taken;
	}
	/* (every item done: the helpers' under way finished - the phase's end
	waits for those inside take; with HALO_MT_SPIN_END_WAIT=0 the batch's
	own wait here, sleeping now and then as halo_mt_spin_join_wait) */
	halo_ptick_workers_end();
	{
		unsigned long spins = 0;

		while (__atomic_load_n(&batch.done, __ATOMIC_ACQUIRE) < count)
		{
			if (++spins > 200 && vita_host_sleep_us)
				vita_host_sleep_us(50);
			else
				spin_relax();
		}
	}
}

/* ---------- the grain bench */

static volatile unsigned long bench_sink;
static unsigned long *bench_table;
#define BENCH_TABLE_WORDS (1024 * 1024)

/* an item of `rounds` ALU steps */
static void bench_alu(void *context, long index)
{
	unsigned long x = (unsigned long)index + 1, k, rounds = (unsigned long)(long)context;

	for (k = 0; k < rounds; k++)
		x = x * 1103515245UL + 12345UL;
	__atomic_add_fetch(&bench_sink, x, __ATOMIC_RELAXED);
}

/* an item of `rounds` dependent loads over a 4 MB table (a bsp walk's
kind of work: every step waits for memory) */
static void bench_memory(void *context, long index)
{
	unsigned long k, rounds = (unsigned long)(long)context;
	unsigned long at = ((unsigned long)index * 2654435761UL) & (BENCH_TABLE_WORDS - 1);

	for (k = 0; k < rounds; k++)
		at = bench_table[at] & (BENCH_TABLE_WORDS - 1);
	__atomic_add_fetch(&bench_sink, at, __ATOMIC_RELAXED);
}

static unsigned long bench_calibrate(void (*function)(void *context, long index), unsigned long target_us)
{
	unsigned long rounds = 20000;
	unsigned long long from, took;

	for (;;)
	{
		from = now_us();
		function((void *)rounds, 0);
		took = now_us() - from;
		if (took >= 2000 || rounds >= 100000000UL)
			break;
		rounds *= 4;
	}
	if (took == 0)
		took = 1;
	return (unsigned long)((double)rounds * (double)target_us / (double)took) + 1;
}

static void spin_bench(const char *when)
{
	static const unsigned long sizes[] = { 10, 20, 50, 100, 200, 400, 1000 };
	static unsigned long alu_per_us, memory_per_us;
	unsigned long size_index, kind;

	if (!vita_host_time_us)
		return;
	if (!bench_table)
	{
		unsigned long k, at = 1;

		bench_table = (unsigned long *)malloc(BENCH_TABLE_WORDS * sizeof(unsigned long));
		if (!bench_table)
			return;
		/* (zeroed first: the entries the scramble below never writes are
		filled by the second loop, which looks for zeros - malloc's memory
		held garbage indexes on the Vita, a data abort in the first run) */
		memset(bench_table, 0, BENCH_TABLE_WORDS * sizeof(unsigned long));
		/* a single cycle through the table in a scrambled order */
		for (k = 0; k < BENCH_TABLE_WORDS; k++)
		{
			unsigned long next = (at * 1103515245UL + 12345UL) & (BENCH_TABLE_WORDS - 1);

			bench_table[at] = next ? next : 1;
			at = next ? next : 1;
		}
		for (k = 0; k < BENCH_TABLE_WORDS; k++)
			if (!bench_table[k])
				bench_table[k] = (k * 7 + 1) & (BENCH_TABLE_WORDS - 1);
	}
	if (!alu_per_us)
	{
		alu_per_us = bench_calibrate(bench_alu, 1000) / 1000 + 1;
		memory_per_us = bench_calibrate(bench_memory, 1000) / 1000 + 1;
		platform_log("spin bench: %lu ALU steps and %lu dependent loads per us", alu_per_us, memory_per_us);
	}
	for (kind = 0; kind < 2; kind++)
	{
		void (*function)(void *context, long index) = kind ? bench_memory : bench_alu;
		unsigned long per_us = kind ? memory_per_us : alu_per_us;

		for (size_index = 0; size_index < sizeof(sizes) / sizeof(sizes[0]); size_index++)
		{
			unsigned long size = sizes[size_index];
			long items = (long)(2000 / size), index;
			unsigned long long from, alone_us, spin_us, pool_us, first_before, first_max_before, end_before;
			unsigned long helped_before;
			void *rounds = (void *)(long)(size * per_us);

			if (items < 3)
				items = 3;
			from = now_us();
			for (index = 0; index < items; index++)
				function(rounds, index);
			alone_us = now_us() - from;
			first_before = stats.first_us;
			first_max_before = stats.first_max_us;
			end_before = stats.end_wait_us;
			helped_before = stats.helped_phases;
			from = now_us();
			halo_mt_spin_run(items, function, rounds);
			spin_us = now_us() - from;
			from = now_us();
			halo_mt_run(items, function, rounds);
			pool_us = now_us() - from;
			platform_log("spin bench %s: %s %4lu us x %3ld: alone %6.0f us, helpers %6.0f (x%.2f; first item %.1f us after "
				"begin, end wait %.1f us), pool %6.0f (x%.2f)", when, kind ? "memory" : "alu   ", size, items,
				(double)alone_us, (double)spin_us, spin_us ? (double)alone_us / (double)spin_us : 0.0,
				stats.helped_phases > helped_before ? (double)(stats.first_us - first_before) : -1.0,
				(double)(stats.end_wait_us - end_before), (double)pool_us,
				pool_us ? (double)alone_us / (double)pool_us : 0.0);
			(void)first_max_before;
		}
	}
}
