/*
STALL_TRACE.C

(port, debug) the frame-stall trace (stall_trace.h).
*/

#include <stdlib.h>
#include <string.h>
#include "stall_trace.h"

void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void);
int halo_thread_index(void);

enum
{
	STALL_TRACE_EVENTS = 1024
};

static struct
{
	unsigned long long us;
	const char *what;
	unsigned long a, b;
	int thread;
} stall_events[STALL_TRACE_EVENTS];

static unsigned long stall_next;
static unsigned long long stall_after_us = 500000ULL;
int halo_stall_trace_enabled = -1;

int halo_stall_trace_on(void)
{
	if (halo_stall_trace_enabled < 0)
	{
		const char *setting = getenv("HALO_STALL_TRACE");
		const char *ms = getenv("HALO_STALL_TRACE_MS");

		if (ms && atol(ms) > 0)
			stall_after_us = (unsigned long long)atol(ms) * 1000ULL;
		halo_stall_trace_enabled = setting && atoi(setting) != 0;
	}
	return halo_stall_trace_enabled;
}

void halo_stall_note(const char *what, unsigned long a, unsigned long b)
{
	unsigned long slot;

	if (!HALO_STALL_ON())
		return;
	slot = __atomic_fetch_add(&stall_next, 1, __ATOMIC_RELAXED) % STALL_TRACE_EVENTS;
	stall_events[slot].us = vita_host_time_us();
	stall_events[slot].what = what;
	stall_events[slot].a = a;
	stall_events[slot].b = b;
	stall_events[slot].thread = halo_thread_index();
}

void halo_stall_frame(unsigned long long waited_us, unsigned long frame)
{
	unsigned long long now, from;
	unsigned long last, count, k;

	if (!HALO_STALL_ON() || waited_us < stall_after_us)
		return;
	now = vita_host_time_us();
	from = now - waited_us - 1000000ULL;
	last = __atomic_load_n(&stall_next, __ATOMIC_RELAXED);
	count = last < STALL_TRACE_EVENTS ? last : STALL_TRACE_EVENTS;
	platform_log("stall trace: frame %lu's present waited %llu ms - the events of the second before it and during it (thread: the game %d):",
		frame, waited_us / 1000ULL, halo_thread_index());
	for (k = last - count; k < last; k++)
	{
		unsigned long slot = k % STALL_TRACE_EVENTS;

		if (!stall_events[slot].what || stall_events[slot].us < from)
			continue;
		platform_log("stall trace: %+8.1f ms thread %d %s %lu %lu", ((double)stall_events[slot].us - (double)(now - waited_us)) / 1000.0,
			stall_events[slot].thread, stall_events[slot].what, stall_events[slot].a, stall_events[slot].b);
	}
	platform_log("stall trace: end");
}
