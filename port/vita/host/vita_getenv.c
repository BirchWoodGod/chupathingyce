/*
VITA_GETENV.C

(port) getenv with a cache of its answers, on the Vita (the link wraps
getenv, setenv, unsetenv and putenv: tools/vita_build.py).

newlib's getenv takes the environment's lock and compares the name with
each of the environment's ~150 variables in turn (env.txt's and the
settings' rows): microseconds a call on the Vita. The game asks it in its
inner loops - a Halo 2 level's make and a structure BSP's world read from
its map ask for HALO_H2_INCIDENT_NORMAL, HALO_H2_LIGHTING... once a vertex,
a biped's build HALO_H2_BIPED_NODE_LIMIT once a vertex: 577,000 calls in
Cairo's load on the PC harness, again at each of its BSP switches. Here
each name's answer is kept with the environment's generation it was found
in; setenv, unsetenv and putenv end a generation, so the next getenv of
any name asks newlib again. The answer is newlib's own pointer, the same
one getenv would give, valid as long as it would be (until the variable
changes). Nothing else in the process writes the environment (no environ
writes outside libc; checked Nov 8 2026).
*/

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *__real_getenv(const char *name);
int __real_setenv(const char *name, const char *value, int overwrite);
int __real_unsetenv(const char *name);
int __real_putenv(char *string);

enum
{
	GETENV_SLOTS = 2048,
	GETENV_NAME_MAXIMUM = 64
};

struct getenv_slot
{
	unsigned long hash;
	unsigned long generation;
	char *value;
	char name[GETENV_NAME_MAXIMUM];
};

static struct getenv_slot getenv_slots[GETENV_SLOTS];
static unsigned long getenv_generation = 1;
static unsigned long getenv_used;
static pthread_mutex_t getenv_lock = PTHREAD_MUTEX_INITIALIZER;
/* (vita_getenv_report) answers given from the cache, and asked of newlib */
static unsigned long getenv_hits, getenv_misses;

char *__wrap_getenv(const char *name)
{
	unsigned long hash = 5381, length = 0, slot, tries;
	const char *at;
	char *value;

	if (!name)
		return __real_getenv(name);
	for (at = name; *at; at++, length++)
		hash = hash * 33 + (unsigned char)*at;
	/* (a name too long to keep: asked of newlib each time) */
	if (length >= GETENV_NAME_MAXIMUM || !length)
		return __real_getenv(name);
	pthread_mutex_lock(&getenv_lock);
	slot = hash & (GETENV_SLOTS - 1);
	for (tries = 0; tries < GETENV_SLOTS; tries++, slot = (slot + 1) & (GETENV_SLOTS - 1))
	{
		struct getenv_slot *entry = &getenv_slots[slot];

		if (!entry->name[0])
		{
			/* (a name not asked for before: kept, if the table has room) */
			if (getenv_used >= GETENV_SLOTS * 3 / 4)
				break;
			memcpy(entry->name, name, length + 1);
			entry->hash = hash;
			entry->value = __real_getenv(name);
			entry->generation = getenv_generation;
			getenv_used++;
			getenv_misses++;
			value = entry->value;
			pthread_mutex_unlock(&getenv_lock);
			return value;
		}
		if (entry->hash == hash && !strcmp(entry->name, name))
		{
			if (entry->generation != getenv_generation)
			{
				entry->value = __real_getenv(name);
				entry->generation = getenv_generation;
				getenv_misses++;
			}
			else
				getenv_hits++;
			value = entry->value;
			pthread_mutex_unlock(&getenv_lock);
			return value;
		}
	}
	value = __real_getenv(name);
	getenv_misses++;
	pthread_mutex_unlock(&getenv_lock);
	return value;
}

int __wrap_setenv(const char *name, const char *value, int overwrite)
{
	int result;

	pthread_mutex_lock(&getenv_lock);
	result = __real_setenv(name, value, overwrite);
	getenv_generation++;
	pthread_mutex_unlock(&getenv_lock);
	return result;
}

int __wrap_unsetenv(const char *name)
{
	int result;

	pthread_mutex_lock(&getenv_lock);
	result = __real_unsetenv(name);
	getenv_generation++;
	pthread_mutex_unlock(&getenv_lock);
	return result;
}

int __wrap_putenv(char *string)
{
	int result;

	pthread_mutex_lock(&getenv_lock);
	result = __real_putenv(string);
	getenv_generation++;
	pthread_mutex_unlock(&getenv_lock);
	return result;
}

/* (halo.log, once the settings are in) what a getenv costs newlib and the
cache: a missing name asked 1000 times each way */
void vita_getenv_report(void (*log)(const char *line), unsigned long long (*now_us)(void))
{
	extern char **environ;
	unsigned long long started, newlib_us, cached_us;
	unsigned long variables = 0, k;
	char line[256];

	for (k = 0; environ && environ[k]; k++)
		variables++;
	started = now_us();
	for (k = 0; k < 1000; k++)
		(void)__real_getenv("HALO_GETENV_TIMING_PROBE");
	newlib_us = now_us() - started;
	started = now_us();
	for (k = 0; k < 1000; k++)
		(void)__wrap_getenv("HALO_GETENV_TIMING_PROBE");
	cached_us = now_us() - started;
	snprintf(line, sizeof(line), "getenv: %lu variables in the environment; a missing name %.2f us asked of newlib, "
		"%.2f us from the cache (%lu names kept, %lu answers cached, %lu asked of newlib so far)", variables,
		newlib_us / 1000.0, cached_us / 1000.0, getenv_used, getenv_hits, getenv_misses);
	log(line);
}
