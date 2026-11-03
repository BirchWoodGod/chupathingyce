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
	}
	return pool.count;
}

void halo_mt_run(long count, void (*function)(void *context, long index), void *context)
{
	if (count <= 0)
		return;
	if (count == 1 || !halo_mt_workers())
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
}

/* a batch begun on the workers alone, the caller going on (one at a time:
halo_mt_wait before the next, and before anything changes what it reads) */
static int started_batch;

void halo_mt_start(long count, void (*function)(void *context, long index), void *context)
{
	if (count <= 0)
		return;
	if (!halo_mt_workers())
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
	pthread_cond_broadcast(&pool.wake);
	pthread_mutex_unlock(&pool.lock);
}

void halo_mt_wait(void)
{
	if (!started_batch)
		return;
	/* (what no worker has taken yet, the caller's) */
	run_items(pool.function, pool.context, pool.count_items);
	pthread_mutex_lock(&pool.lock);
	while (__atomic_load_n(&pool.done, __ATOMIC_ACQUIRE) < pool.count_items || pool.workers_in)
		pthread_cond_wait(&pool.finished, &pool.lock);
	started_batch = 0;
	pthread_mutex_unlock(&pool.lock);
	__atomic_store_n(&halo_mt_parallel, 0, __ATOMIC_SEQ_CST);
}
