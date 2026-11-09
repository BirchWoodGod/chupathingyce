/* mt_pool.c

The multi-core steps' workers (mt_pool.h): a few threads that take part in
fork-join work the game thread or the tick thread hands them - each item of
a batch run by whichever thread takes it next, the caller among them, and
the call returning once every item is done. A step uses them only while the
state it reads stands still (its own switch, and HALO_TICK_HASH proving the
game's ticks unchanged: tools/tick_hash_ab.sh). HALO_MT_WORKERS: how many (2
by default; 0 none - every batch then runs on its caller). On the Vita they
are pinned to the fourth core (the helpers') and the second (the render
worker's), whose spare time they take. */

#include <pthread.h>
#include <stdlib.h>

#include "mt_pool.h"
#include "render_epoch.h"

/* (render_epoch.h) */
volatile int halo_mt_parallel;

void platform_log(const char *format, ...);
void vita_host_pin_current_thread(int core) __attribute__((weak));

#define MT_POOL_MAXIMUM_WORKERS 3

static struct
{
	int checked;
	int count;
	pthread_t threads[MT_POOL_MAXIMUM_WORKERS];
	pthread_mutex_t lock;
	pthread_cond_t wake, finished;
	/* the batch: its generation (a worker takes part once each), function,
	context and items, the next item to take and the items done */
	unsigned long generation;
	void (*function)(void *context, long index);
	void *context;
	long count_items;
	volatile long next;
	volatile long done;
	long workers_in;
} pool = { 0, 0, { 0 }, PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER };

/* (any thread) the batch's items until none is left */
static void run_items(void (*function)(void *context, long index), void *context, long count)
{
	long index;

	while ((index = __atomic_fetch_add(&pool.next, 1, __ATOMIC_ACQ_REL)) < count)
	{
		function(context, index);
		__atomic_add_fetch(&pool.done, 1, __ATOMIC_ACQ_REL);
	}
}

static void *worker(void *argument)
{
	unsigned long seen = 0;
	int core = (int)(long)argument;

	if (vita_host_pin_current_thread && core >= 0)
		vita_host_pin_current_thread(core);
	for (;;)
	{
		void (*function)(void *context, long index);
		void *context;
		long count;

		pthread_mutex_lock(&pool.lock);
		while (pool.generation == seen)
			pthread_cond_wait(&pool.wake, &pool.lock);
		seen = pool.generation;
		/* (perf/cairo-30fps) a batch already finished - its caller gone,
		which it may be once every item is done and no worker is in - is
		not joined: its items counter is the next batch's once that begins,
		and a worker that joined late ran the next batch's items with this
		one's count (the firing positions' lines of sight: an item past the
		batch's end) */
		if (__atomic_load_n(&pool.done, __ATOMIC_ACQUIRE) >= pool.count_items)
		{
			pthread_mutex_unlock(&pool.lock);
			continue;
		}
		function = pool.function;
		context = pool.context;
		count = pool.count_items;
		pool.workers_in++;
		pthread_mutex_unlock(&pool.lock);
		run_items(function, context, count);
		pthread_mutex_lock(&pool.lock);
		pool.workers_in--;
		pthread_cond_broadcast(&pool.finished);
		pthread_mutex_unlock(&pool.lock);
	}
	return NULL;
}

/* HALO_MT_BENCH=<batches>: what a fork-join costs on this machine - that
many batches of as many empty items as there are threads, timed, and of
items of about 20 us each (the per-biped node work's size on the Vita),
against the same work on the caller alone; logged once at the pool's start */
unsigned long long vita_host_time_us(void) __attribute__((weak));
static void mt_pool_bench(int batches);

static volatile unsigned long bench_sink;

static void bench_empty(void *context, long index)
{
	(void)context;
	(void)index;
}

static void bench_work(void *context, long index)
{
	unsigned long x = (unsigned long)index + 1, k, rounds = (unsigned long)(long)context;

	for (k = 0; k < rounds; k++)
		x = x * 1103515245UL + 12345UL;
	__atomic_add_fetch(&bench_sink, x, __ATOMIC_RELAXED);
}

int halo_mt_workers(void)
{
	if (!pool.checked)
	{
		char const *setting = getenv("HALO_MT_WORKERS");
		int wanted = setting ? atoi(setting) : 2, k;

		pool.checked = 1;
		if (wanted > MT_POOL_MAXIMUM_WORKERS)
			wanted = MT_POOL_MAXIMUM_WORKERS;
		for (k = 0; k < wanted; k++)
		{
			pthread_attr_t attributes;

			pthread_attr_init(&attributes);
			pthread_attr_setstacksize(&attributes, 1024 * 1024);
			/* (the Vita: the fourth core, then the second) */
			if (pthread_create(&pool.threads[k], &attributes, worker, (void *)(long)(k == 0 ? 3 : 1)) != 0)
			{
				pthread_attr_destroy(&attributes);
				break;
			}
			pthread_attr_destroy(&attributes);
			pool.count++;
		}
		platform_log("multi-core: %d worker threads (HALO_MT_WORKERS)", pool.count);
		if (getenv("HALO_MT_BENCH") && atoi(getenv("HALO_MT_BENCH")) > 0)
			mt_pool_bench(atoi(getenv("HALO_MT_BENCH")));
	}
	return pool.count;
}

/* (one batch at a time: a batch asked for by another thread while one is
under way - the Halo 2 level's make runs on a thread of its own while the
game thread draws the loading screen - runs on its caller alone) */
static int pool_busy;
static pthread_t pool_owner;

void halo_mt_run(long count, void (*function)(void *context, long index), void *context)
{
	if (count <= 0)
		return;
	if (count == 1 || !halo_mt_workers() || __atomic_exchange_n(&pool_busy, 1, __ATOMIC_ACQ_REL))
	{
		long index;

		for (index = 0; index < count; index++)
			function(context, index);
		return;
	}
	/* (the markers locked and the tick's caches the caller's alone from
here: render_epoch.h) */
	__atomic_store_n(&halo_mt_parallel, 1, __ATOMIC_SEQ_CST);
	pthread_mutex_lock(&pool.lock);
	pool.function = function;
	pool.context = context;
	pool.count_items = count;
	pool.next = 0;
	pool.done = 0;
	pool.generation++;
	pthread_cond_broadcast(&pool.wake);
	pthread_mutex_unlock(&pool.lock);
	run_items(function, context, count);
	/* (every item done, and every worker out of the batch: the next batch
	may change what this one's function reads) */
	pthread_mutex_lock(&pool.lock);
	while (__atomic_load_n(&pool.done, __ATOMIC_ACQUIRE) < count || pool.workers_in)
		pthread_cond_wait(&pool.finished, &pool.lock);
	pthread_mutex_unlock(&pool.lock);
	__atomic_store_n(&halo_mt_parallel, 0, __ATOMIC_SEQ_CST);
	__atomic_store_n(&pool_busy, 0, __ATOMIC_RELEASE);
}

/* (perf/cairo-30fps) a batch of the tick's own items: each run with the
tick's view of the game state (render_epoch.h halo_epoch_tick_view) */
struct tick_items
{
	void (*function)(void *context, long index);
	void *context;
};

static void tick_item(void *context, long index)
{
	struct tick_items const *items = (struct tick_items const *)context;
	int was = halo_epoch_tick_view;

	halo_epoch_tick_view = 1;
	items->function(items->context, index);
	halo_epoch_tick_view = was;
}

void halo_mt_run_tick(long count, void (*function)(void *context, long index), void *context)
{
	struct tick_items items;

	items.function = function;
	items.context = context;
	halo_mt_run(count, tick_item, &items);
}

/* a batch begun on the workers alone, the caller going on (one at a time:
halo_mt_wait before the next, and before anything changes what it reads) */
static int started_batch;

void halo_mt_start(long count, void (*function)(void *context, long index), void *context)
{
	if (count <= 0)
		return;
	if (!halo_mt_workers() || __atomic_exchange_n(&pool_busy, 1, __ATOMIC_ACQ_REL))
	{
		long index;

		for (index = 0; index < count; index++)
			function(context, index);
		return;
	}
	__atomic_store_n(&halo_mt_parallel, 1, __ATOMIC_SEQ_CST);
	pthread_mutex_lock(&pool.lock);
	pool.function = function;
	pool.context = context;
	pool.count_items = count;
	pool.next = 0;
	pool.done = 0;
	pool.generation++;
	started_batch = 1;
	pool_owner = pthread_self();
	pthread_cond_broadcast(&pool.wake);
	pthread_mutex_unlock(&pool.lock);
}

void halo_mt_wait(void)
{
	/* (none begun, or begun by another thread: not this one's to finish) */
	if (!started_batch || !pthread_equal(pool_owner, pthread_self()))
		return;
	/* (what no worker has taken yet, the caller's) */
	run_items(pool.function, pool.context, pool.count_items);
	pthread_mutex_lock(&pool.lock);
	while (__atomic_load_n(&pool.done, __ATOMIC_ACQUIRE) < pool.count_items || pool.workers_in)
		pthread_cond_wait(&pool.finished, &pool.lock);
	started_batch = 0;
	pthread_mutex_unlock(&pool.lock);
	__atomic_store_n(&halo_mt_parallel, 0, __ATOMIC_SEQ_CST);
	__atomic_store_n(&pool_busy, 0, __ATOMIC_RELEASE);
}

static void mt_pool_bench(int batches)
{
	unsigned long long started, empty_us, alone_us, parallel_us, calibrate_us;
	long items = pool.count + 1, rounds = 2000000, k;

	if (!vita_host_time_us || batches <= 0)
		return;
	/* (rounds for an item of about 20 us) */
	started = vita_host_time_us();
	bench_work((void *)rounds, 0);
	calibrate_us = vita_host_time_us() - started;
	if (calibrate_us > 0)
		rounds = (long)((double)rounds * 20.0 / (double)calibrate_us);
	if (rounds < 1)
		rounds = 1;
	started = vita_host_time_us();
	for (k = 0; k < batches; k++)
		halo_mt_run(items, bench_empty, NULL);
	empty_us = vita_host_time_us() - started;
	started = vita_host_time_us();
	for (k = 0; k < batches; k++)
	{
		long index;

		for (index = 0; index < items; index++)
			bench_work((void *)rounds, index);
	}
	alone_us = vita_host_time_us() - started;
	started = vita_host_time_us();
	for (k = 0; k < batches; k++)
		halo_mt_run(items, bench_work, (void *)rounds);
	parallel_us = vita_host_time_us() - started;
	platform_log("multi-core bench: a fork-join of %ld empty items %.1f us; %ld items of ~20 us: %.1f us alone, %.1f us "
		"on the workers and the caller (%d batches)", items, (double)empty_us / batches, items, (double)alone_us / batches,
		(double)parallel_us / batches, batches);
}
