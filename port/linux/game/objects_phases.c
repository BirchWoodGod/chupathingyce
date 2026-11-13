/* objects_phases.c

(HALO_TICK_PROFILE=2) objects_update by object type and phase:
objects_phases.h. A stack of (object type, phase) entries; each clock read
charges the time since the last one to the entry on top, so a phase nested
in another is taken out of it and the parts add up to objects_update. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fine_profile.h"
#include "objects_phases.h"
#include "render_epoch.h"

void platform_log(const char *format, ...);
unsigned long long halo_tick_hitch_us(void); /* (game.c) */

#define TYPES 16
/* (objects_update's own walks, outside any object) */
#define TYPE_LOOP TYPES
#define STACK_DEPTH 64

unsigned char halo_objects_phases_on;

static int enabled = -1;
static unsigned long runs;

static struct
{
	unsigned char type, phase, object;
} stack[STACK_DEPTH];
static int depth;
/* pushes past the stack's depth, popped without effect */
static int overflow;
/* the objects on the stack (a child's update runs inside its parent's) */
static int object_depth;
static unsigned long long last;

static unsigned long long phase_us[TYPES + 1][NUMBER_OF_OBJECTS_PHASES];
static unsigned long phase_calls[TYPES + 1][NUMBER_OF_OBJECTS_PHASES];
static unsigned long objects[TYPES];
static unsigned long long child_us;
static unsigned long children;
/* (a slow tick named alone: the phases' times at its start, "objects-phases-hitch") */
static unsigned long long tick_start_us[TYPES + 1][NUMBER_OF_OBJECTS_PHASES];
static unsigned long tick_start_calls[TYPES + 1][NUMBER_OF_OBJECTS_PHASES];
static unsigned long hitch_ticks;

/* snprintf at the line's end, never past it */
#define APPEND(...) do { if (n < (int)sizeof(line) - 1) { int written = snprintf(line + n, sizeof(line) - n, __VA_ARGS__); \
	n += written > 0 ? written : 0; if (n > (int)sizeof(line) - 1) n = (int)sizeof(line) - 1; } } while (0)

static const char *const type_names[TYPES + 1] = {
	"biped", "vehicle", "weapon", "equipment", "garbage", "projectile", "scenery", "machine", "control",
	"light_fixture", "placeholder", "sound_scenery", "corpse", "corpse_rest", "t14", "t15", "loop"
};
static const char *const phase_names[NUMBER_OF_OBJECTS_PHASES] = {
	"object", "type", "collision", "physics", "map", "nodes", "lights", "damage", "functions", "create",
	"anim", "prep", "tree", "rnodes"
};

/* the time since the last read, to the entry on top */
static void charge(void)
{
	unsigned long long now = halo_fine_tick_now();

	if (depth > 0)
	{
		unsigned long long elapsed = now - last;

		phase_us[stack[depth - 1].type][stack[depth - 1].phase] += elapsed;
		if (object_depth > 1)
			child_us += elapsed;
	}
	last = now;
}

/* (the tick thread's calls only: the render may reach a hooked function
while the tick runs) */
static int ours(void)
{
	return halo_epoch_mutator_alone_inline();
}

static void push(unsigned char type, unsigned char phase, unsigned char object)
{
	if (depth >= STACK_DEPTH)
	{
		overflow++;
		return;
	}
	charge();
	stack[depth].type = type;
	stack[depth].phase = phase;
	stack[depth].object = object;
	depth++;
	if (object)
		object_depth++;
}

static void pop(void)
{
	if (overflow)
	{
		overflow--;
		return;
	}
	if (depth <= 0)
		return;
	charge();
	depth--;
	if (stack[depth].object)
		object_depth--;
}

/* (ptick.c) the stack's depth before a speculative run, and the stack cut back to it after the run's longjmp */
int halo_objects_phases_mark(void)
{
	return halo_objects_phases_on && ours() ? depth : -1;
}

void halo_objects_phases_unwind(int mark)
{
	if (mark < 0 || !halo_objects_phases_on || !ours())
		return;
	overflow = 0;
	while (depth > mark)
		pop();
}


/* (perf/vita-data-layout, HALO_PB_LATENCY=1) once, at the first objects
update: the tick thread's dependent-load latency over tables of 8 KB..4 MB
(one pointer a 32-byte line, a random cycle), "memory latency" lines: the
L1 / L2 / DRAM costs the planB stall model is calibrated with. Nothing of
the game is read or written; the table is freed at once. */
static void latency_probe(void)
{
	static const unsigned long sizes[] = { 8192, 16384, 65536, 262144, 524288, 1048576, 4194304 };
	char line[512];
	int n = 0;
	unsigned i;
	unsigned char *table = (unsigned char *)malloc(4194304 + 64);

	line[0] = 0;
	if (!table)
		return;
	for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
	{
		unsigned long lines = sizes[i] / 32, k, loads = 400000;
		unsigned long *order = (unsigned long *)malloc(lines * sizeof(unsigned long));
		unsigned long seed = 12345;
		void **p;
		unsigned long long start, took;

		if (!order)
			break;
		for (k = 0; k < lines; k++)
			order[k] = k;
		for (k = lines - 1; k > 0; k--)
		{
			unsigned long j, t;

			seed = seed * 1103515245UL + 12345UL;
			j = (seed >> 8) % (k + 1);
			t = order[k]; order[k] = order[j]; order[j] = t;
		}
		for (k = 0; k < lines; k++)
			*(void **)(table + order[k] * 32) = table + order[(k + 1) % lines] * 32;
		free(order);
		p = (void **)(table + 0);
		for (k = 0; k < lines; k++)
			p = (void **)*p;
		start = halo_fine_tick_now();
		for (k = 0; k < loads; k++)
			p = (void **)*p;
		took = halo_fine_tick_now() - start;
		APPEND(" %luK %.1f", sizes[i] / 1024, p ? 1000.0 * (double)took / (double)loads : 0.0);
	}
	free(table);
	platform_log("memory latency (ns a dependent load, table size): %s", line);
}

void halo_objects_phases_begin(void)
{
	{
		static int latency_done;

		if (!latency_done)
		{
			const char *setting = getenv("HALO_PB_LATENCY");

			latency_done = 1;
			if (setting && atoi(setting))
				latency_probe();
		}
	}
	if (enabled < 0)
	{
		const char *setting = getenv("HALO_TICK_PROFILE");

		enabled = setting && atoi(setting) >= 2 ? atoi(setting) : 0;
	}
	/* (perf/ce-floor) 2: the splits inside nodes too - Halo 2 levels, or
	HALO_TICK_PROFILE=3 (objects_phases.h) */
	{
		extern unsigned char h2_rules_level(void); /* (boolean) */

		halo_objects_phases_on = enabled > 0 && halo_fine_tick_on ? (enabled >= 3 || h2_rules_level() ? 2 : 1) : 0;
	}
	if (!halo_objects_phases_on)
		return;
	depth = 0;
	overflow = 0;
	object_depth = 0;
	memcpy(tick_start_us, phase_us, sizeof(tick_start_us));
	memcpy(tick_start_calls, phase_calls, sizeof(tick_start_calls));
	last = halo_fine_tick_now();
	push(TYPE_LOOP, _objects_phase_object, 0);
}

/* (a tick of over 100 ms) its six costliest type/phase entries, "objects-phases-hitch":
the 300-tick averages hide a few slow ticks among fast ones */
static void hitch_report(void)
{
	char line[512];
	int n = 0, type, phase, k;
	unsigned long long total = 0;
	unsigned char taken[TYPES + 1][NUMBER_OF_OBJECTS_PHASES];

	for (type = 0; type <= TYPES; type++)
		for (phase = 0; phase < NUMBER_OF_OBJECTS_PHASES; phase++)
			total += phase_us[type][phase] - tick_start_us[type][phase];
	if (total < halo_tick_hitch_us() || hitch_ticks++ >= 256)
		return;
	memset(taken, 0, sizeof(taken));
	APPEND("objects-phases-hitch: %.1f ms:", total / 1000.0);
	for (k = 0; k < 6; k++)
	{
		unsigned long long best = 0;
		int best_type = -1, best_phase = -1;

		for (type = 0; type <= TYPES; type++)
			for (phase = 0; phase < NUMBER_OF_OBJECTS_PHASES; phase++)
				if (!taken[type][phase] && phase_us[type][phase] - tick_start_us[type][phase] > best)
				{
					best = phase_us[type][phase] - tick_start_us[type][phase];
					best_type = type;
					best_phase = phase;
				}
		if (best_type < 0)
			break;
		taken[best_type][best_phase] = 1;
		APPEND(" %s:%s %.1f(%lu)", type_names[best_type], phase_names[best_phase], best / 1000.0,
			phase_calls[best_type][best_phase] - tick_start_calls[best_type][best_phase]);
	}
	platform_log("%s", line);
}

void halo_objects_phases_object_push(short type)
{
	unsigned char slot = (unsigned char)(type & (TYPES - 1));

	if (!ours())
		return;
	push(slot, _objects_phase_object, 1);
	objects[slot]++;
	if (object_depth > 1)
		children++;
}

void halo_objects_phases_object_pop(void)
{
	if (ours())
		pop();
}

void halo_objects_phase_push(int phase)
{
	unsigned char type;

	if (!ours())
		return;
	type = depth > 0 ? stack[depth - 1].type : TYPE_LOOP;
	push(type, (unsigned char)phase, 0);
	phase_calls[type][phase]++;
}

void halo_objects_phase_pop(void)
{
	if (ours())
		pop();
}

void halo_objects_phases_end(void)
{
	char line[1536];
	int n = 0, type, phase;
	/* (per timed tick: fine_profile.h) */
	static struct halo_fine_mark mark;
	unsigned long timed;
	double per;
	unsigned long long type_us[TYPES + 1], total_us = 0, phase_total_us[NUMBER_OF_OBJECTS_PHASES] = { 0 };

	if (halo_objects_phases_on)
	{
		pop();
		halo_objects_phases_on = 0;
		hitch_report();
	}
	if (enabled <= 0 || ++runs % 300)
		return;
	timed = halo_fine_tick_since(&mark);
	per = timed ? 1.0 / (timed * 1000.0) : 0.0;
	for (type = 0; type <= TYPES; type++)
	{
		type_us[type] = 0;
		for (phase = 0; phase < NUMBER_OF_OBJECTS_PHASES; phase++)
		{
			type_us[type] += phase_us[type][phase];
			phase_total_us[phase] += phase_us[type][phase];
		}
		total_us += type_us[type];
	}

	/* each type's own time (children as their own type) and objects, the phases' totals */
	APPEND(" total %.2f |", total_us * per);
	for (type = 0; type < TYPES; type++)
		if (objects[type])
			APPEND(" %s %.2f(%.1f)", type_names[type], type_us[type] * per,
				timed ? (double)objects[type] / timed : 0.0);
	APPEND(" loop %.2f |", type_us[TYPE_LOOP] * per);
	for (phase = 0; phase < NUMBER_OF_OBJECTS_PHASES; phase++)
		APPEND(" %s %.2f", phase_names[phase], phase_total_us[phase] * per);
	APPEND(" | children %.2f(%.1f) | %s", child_us * per,
			timed ? (double)children / timed : 0.0, mark.note);
	platform_log("objects-update (ms/tick, objects/tick):%s", line);

	/* each type by phase, with the phase's calls (an object's own "object" has its updates) */
	n = 0;
	for (type = 0; type <= TYPES; type++)
	{
		if (!type_us[type])
			continue;
		APPEND(" %s:", type_names[type]);
		for (phase = 0; phase < NUMBER_OF_OBJECTS_PHASES; phase++)
		{
			if (!phase_us[type][phase] && !phase_calls[type][phase])
				continue;
			if (phase == _objects_phase_object)
				APPEND(" %s %.2f", phase_names[phase], phase_us[type][phase] * per);
			else
				APPEND(" %s %.2f(%.1f)", phase_names[phase], phase_us[type][phase] * per,
					timed ? (double)phase_calls[type][phase] / timed : 0.0);
		}
		APPEND(" |");
	}
	platform_log("objects-phases (ms/tick, calls/tick):%s", line);

	for (type = 0; type <= TYPES; type++)
		for (phase = 0; phase < NUMBER_OF_OBJECTS_PHASES; phase++)
		{
			phase_us[type][phase] = 0;
			phase_calls[type][phase] = 0;
		}
	for (type = 0; type < TYPES; type++)
		objects[type] = 0;
	child_us = 0;
	children = 0;
}
