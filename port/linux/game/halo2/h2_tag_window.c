/*
H2_TAG_WINDOW.C

port: the tag window (h2_tag_window.h says what it is). Built only with
libh2d (HALO_H2_DECOMP: Halo 2 mode's 32-bit Linux build).

The addresses: an MCC multiplayer map's own tags are at 0x0325b000 and up
(its mask), the ~5700 shared.map tags it names at 0x0005b000-0x014ac640
(shared.map's mask is 0); a campaign map's and mainmenu's at 0x0001b000 and
up to 0x04d5260c (07a, 77 MB). All of them are below a 32-bit non-PIE
executable's 0x08048000, so each file's span of tags is mapped where its
addresses say, copied from the map's decompressed tag data (h2_cache_at),
then made read only. The tag table libh2d gets (h2d_attach) is this map's
index as the decompilation's g_4e3b44 holds it (group, handle, address,
size), the shared map's address for each tag it keeps there.
*/

/* (plain mmap and malloc: memory of the process's own, not the game's) */
#define HALO_LINUX_PLATFORM_LAYER 1

#include "cseries.h"

#if defined(HALO_H2_DECOMP)

#include "h2_cache.h"
#include "h2_tag_window.h"
#include "h2d_api.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

/* (the game's units open files by Xbox path, port/linux/include/stdio.h: this
unit's are the host's) */
#undef fopen
#undef malloc
#undef free
#undef calloc

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif

void platform_log(char const *format, ...);
unsigned long system_milliseconds(void);

/* ---------- constants */

enum
{
	/* a file's span: the map's own, shared.map's, single_player_shared.map's
	(h2_cache_address_source: 0, 2, 3) */
	H2TW_MAXIMUM_SPANS = 4,
	H2TW_PAGE = 0x1000,
	H2TW_COPY = 0x100000,
	H2TW_MAXIMUM_TAGS = 0x10000,
};

/* the lowest address an executable's own image takes (a 32-bit non-PIE
one's); the window stays below it */
#define H2TW_TOP 0x08000000UL
/* the largest span (a campaign map's tags: 07a's 77 MB) */
#define H2TW_MAXIMUM_SPAN 0x06000000UL

/* ---------- globals */

static struct
{
	boolean open;
	struct
	{
		unsigned long start, end;       /* the tags' span */
		unsigned long map_start, map_length;
		boolean used;
	} spans[H2TW_MAXIMUM_SPANS];
	struct h2d_tag_instance *instances;
	long count;
} h2tw;

/* ---------- private code */

static void why_set(char *why, long why_size, char const *format, unsigned long a, unsigned long b)
{
	if (why && why_size > 0)
		snprintf(why, (size_t)why_size, format, a, b);
}

static unsigned long lowest_mappable(void)
{
	unsigned long lowest = 0x10000;
	FILE *file = fopen("/proc/sys/vm/mmap_min_addr", "r");

	if (file)
	{
		if (fscanf(file, "%lu", &lowest) != 1)
			lowest = 0x10000;
		fclose(file);
	}
	return lowest < H2TW_PAGE ? H2TW_PAGE : lowest;
}

static void spans_unmap(void)
{
	short s;

	for (s = 0; s < H2TW_MAXIMUM_SPANS; s++)
	{
		if (h2tw.spans[s].map_length)
			munmap((void *)h2tw.spans[s].map_start, h2tw.spans[s].map_length);
		h2tw.spans[s].map_length = 0;
		h2tw.spans[s].used = FALSE;
	}
}

/* the span's bytes copied from the map, in pieces (each piece's chunks
inflated as wanted, the cache trimmed as it goes); FALSE if a piece is not
there */
static boolean span_copy(struct h2_cache *cache, unsigned long start, unsigned long end)
{
	unsigned long at;

	for (at = start; at < end; at += H2TW_COPY)
	{
		unsigned long size = end - at < H2TW_COPY ? end - at : H2TW_COPY;
		void const *bytes = h2_cache_at(cache, at, size);

		if (!bytes)
			return FALSE;
		memcpy((void *)at, bytes, size);
		h2_cache_trim_past(cache, 64UL << 20);
	}
	return TRUE;
}

/* ---------- public code */

boolean h2_tag_window_is_open(
	void)
{
	return h2tw.open;
}

void h2_tag_window_close(
	void)
{
	h2d_detach();
	spans_unmap();
	free(h2tw.instances);
	h2tw.instances = NULL;
	h2tw.count = 0;
	h2tw.open = FALSE;
}

unsigned long h2_tag_window_tag_address(
	long tag_index)
{
	long i = tag_index & 0xFFFF;

	if (!h2tw.open || tag_index == NONE || i >= h2tw.count)
		return 0;
	return h2tw.instances[i].address;
}

boolean h2_tag_window_open(
	struct h2_cache *cache,
	struct h2_tag_window_stats *stats,
	char *why,
	long why_size)
{
	struct h2_tag_window_stats local;
	unsigned long started = system_milliseconds(), lowest = lowest_mappable();
	long count, i;
	short s;
	long globals, scenario;

	if (!stats)
		stats = &local;
	memset(stats, 0, sizeof(*stats));
	h2_tag_window_close();
	if (!cache || !h2_cache_is_mcc(cache))
	{
		why_set(why, why_size, "not an MCC map", 0, 0);
		return FALSE;
	}
	count = h2_cache_tag_count(cache);
	if (count <= 0 || count > H2TW_MAXIMUM_TAGS)
	{
		why_set(why, why_size, "its index has %lu tags", (unsigned long)count, 0);
		return FALSE;
	}
	if (!(h2tw.instances = calloc((size_t)count, sizeof(*h2tw.instances))))
	{
		why_set(why, why_size, "out of memory", 0, 0);
		return FALSE;
	}
	h2tw.count = count;
	stats->tags = count;
	stats->lowest = ~0UL;
	/* every entry checked; each file's span of tags */
	for (i = 0; i < count; i++)
	{
		struct h2_cache_tag tag;
		short source;

		if (!h2_cache_tag_get(cache, i, &tag))
		{
			why_set(why, why_size, "index entry %lu cannot be read", (unsigned long)i, 0);
			goto refused;
		}
		if (tag.handle == 0xFFFFFFFFUL || !tag.group_tag)
			continue;   /* (an empty slot) */
		if ((tag.handle & 0xFFFF) != (unsigned long)i)
		{
			why_set(why, why_size, "index entry %lu has the handle %08lX", (unsigned long)i, tag.handle);
			goto refused;
		}
		h2tw.instances[i].group_tag = tag.group_tag;
		h2tw.instances[i].handle = tag.handle;
		if (!tag.address || !tag.size)
		{
			stats->absent++;
			continue;
		}
		if (tag.address < lowest || tag.size > H2TW_MAXIMUM_SPAN || tag.address + tag.size < tag.address ||
			tag.address + tag.size > H2TW_TOP)
		{
			why_set(why, why_size, "a tag at %08lX (%lu bytes) is outside the addresses this process can give it",
				tag.address, tag.size);
			goto refused;
		}
		source = h2_cache_address_source(cache, tag.address);
		if (source < 0 || source >= H2TW_MAXIMUM_SPANS)
		{
			why_set(why, why_size, "a tag at %08lX is in no file this map reads (source %lu)", tag.address,
				(unsigned long)(long)source);
			goto refused;
		}
		if (!h2tw.spans[source].used)
		{
			h2tw.spans[source].used = TRUE;
			h2tw.spans[source].start = tag.address;
			h2tw.spans[source].end = tag.address + tag.size;
		}
		if (tag.address < h2tw.spans[source].start)
			h2tw.spans[source].start = tag.address;
		if (tag.address + tag.size > h2tw.spans[source].end)
			h2tw.spans[source].end = tag.address + tag.size;
		h2tw.instances[i].address = tag.address;
		h2tw.instances[i].size = tag.size;
		stats->placed++;
	}
	/* the spans: inside the addresses allowed, apart, mapped where they say */
	for (s = 0; s < H2TW_MAXIMUM_SPANS; s++)
	{
		short t;
		void *mapped;

		if (!h2tw.spans[s].used)
			continue;
		h2tw.spans[s].map_start = h2tw.spans[s].start & ~(unsigned long)(H2TW_PAGE - 1);
		h2tw.spans[s].map_length = ((h2tw.spans[s].end + H2TW_PAGE - 1) & ~(unsigned long)(H2TW_PAGE - 1)) -
			h2tw.spans[s].map_start;
		if (h2tw.spans[s].map_length > H2TW_MAXIMUM_SPAN)
		{
			h2tw.spans[s].map_length = 0;
			why_set(why, why_size, "its tags span %lu bytes from %08lX", h2tw.spans[s].end - h2tw.spans[s].start,
				h2tw.spans[s].start);
			goto refused;
		}
		for (t = 0; t < s; t++)
		{
			if (h2tw.spans[t].used && h2tw.spans[s].map_start < h2tw.spans[t].map_start + h2tw.spans[t].map_length &&
				h2tw.spans[t].map_start < h2tw.spans[s].map_start + h2tw.spans[s].map_length)
			{
				unsigned long a = h2tw.spans[s].map_start, b = h2tw.spans[t].map_start;

				h2tw.spans[s].map_length = 0;
				why_set(why, why_size, "two files' tags overlap (at %08lX and %08lX)", a, b);
				goto refused;
			}
		}
		mapped = mmap((void *)h2tw.spans[s].map_start, h2tw.spans[s].map_length, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
		if (mapped == MAP_FAILED || (unsigned long)mapped != h2tw.spans[s].map_start)
		{
			unsigned long at = h2tw.spans[s].map_start, length = h2tw.spans[s].map_length;

			if (mapped != MAP_FAILED)
				munmap(mapped, length);
			h2tw.spans[s].map_length = 0;
			why_set(why, why_size, "the addresses %08lX (%lu bytes) are in use in this process", at, length);
			goto refused;
		}
		if (!span_copy(cache, h2tw.spans[s].start, h2tw.spans[s].end))
		{
			why_set(why, why_size, "its tag data from %08lX to %08lX cannot be read", h2tw.spans[s].start,
				h2tw.spans[s].end);
			goto refused;
		}
		mprotect(mapped, h2tw.spans[s].map_length, PROT_READ);
		stats->bytes += h2tw.spans[s].map_length;
		if (h2tw.spans[s].start < stats->lowest)
			stats->lowest = h2tw.spans[s].start;
		if (h2tw.spans[s].end > stats->highest)
			stats->highest = h2tw.spans[s].end;
	}
	globals = h2_cache_tag_find(cache, 'matg', "globals\\globals");
	scenario = h2_cache_scenario_tag(cache);
	if (h2d_attach(h2tw.instances, count, globals != NONE ? h2tw.instances[globals & 0xFFFF].address : 0,
		scenario != NONE ? h2tw.instances[scenario & 0xFFFF].address : 0) != H2D_OK)
	{
		why_set(why, why_size, "libh2d refused its tag table", 0, 0);
		goto refused;
	}
	h2tw.open = TRUE;
	stats->milliseconds = system_milliseconds() - started;
	platform_log("h2 tag window: %s: %ld of %ld tags placed (%ld listed without data), %lu KB at %08lX-%08lX in %lu ms",
		h2_cache_name(cache), stats->placed, stats->tags, stats->absent, stats->bytes >> 10, stats->lowest, stats->highest,
		stats->milliseconds);
	return TRUE;

refused:
	platform_log("h2 tag window: %s refused: %s", h2_cache_name(cache), why ? why : "");
	h2_tag_window_close();
	return FALSE;
}

#endif
