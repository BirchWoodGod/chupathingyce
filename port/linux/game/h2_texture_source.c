/*
H2_TEXTURE_SOURCE.C

(port) A Halo 2 level's bitmaps read from MCC's textures.dat at load
(h2_texture_source.h).

A textures.dat entry is a chunk count, each chunk's compressed size (a
negative size: stored as it is), then the chunks, a zlib stream each; every
chunk inflates to H2_TEXTURE_SOURCE_CHUNK_BYTES but the last. So the bytes a
read wants lie in chunks found by arithmetic, and those alone are read from
the file and inflated: a level of a texture costs its own chunks, whatever
the levels above it. The level's record (h2_level.c) says, for each bitmap
tag so read, the entry, how many bytes of it the level passes over (the
levels bigger than its size limit) and how many it keeps, and the pixels
offset its bitmap_data carries: a range of its own above any level file's
length, by which the cache file's reads name it.
*/

#include "cseries.h"
#include "h2_texture_source.h"
#include "h2_level.h"
#include "h2_cache.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include <time.h>
#include <unistd.h>

/* (the C library's allocator, as h2_level.c's and h2_cache.c's: a derived
bitmap's pixels are made there and freed here) */
#undef malloc
#undef free
#undef realloc

void platform_log(const char *format, ...);
int halo_thread_index(void);
int halo_game_thread_index(void);
boolean h2_level_derived_pixels(struct h2_cache *cache, unsigned char const *params, unsigned long bytes,
	unsigned char **pixels, unsigned long *size);
unsigned long long vita_host_time_us(void);

enum
{
	MAXIMUM_CHUNKS = 4096
};

struct dat_entry
{
	long tag_index;
	long kind;                        /* _h2_texture_source_dat, ... */
	unsigned long offset;             /* the pixels offset the bitmap's record carries */
	unsigned long kept;               /* the pixels' bytes */
	unsigned long sum;                /* their FNV-1a sum, as the builder saw them */
	unsigned long reference, bytes;   /* (a textures.dat copy) the entry in textures.dat; (a derived one)
	                                  its parameters' offset in params and their bytes */
	unsigned long skip;               /* (a textures.dat copy) the bytes of it passed over */
};

/* (a derived bitmap made: kept while there is room, the least recently
read let go first) */
enum
{
	DERIVED_SLOTS = 32
};

/* (a derived bitmap's read from the cache file thread, parked for the game
thread: h2_texture_source_park, h2_texture_source_pump) */
enum
{
	PARKED_MAXIMUM = 512   /* (every request slot: a derived read is never made on the cache file thread, whose stack is 16 KB) */
};

struct parked_read
{
	long tag_index, offset, size;
	void *buffer, *request;           /* (request: the cache file's, finished; NULL a blocking read's) */
	volatile int *done;               /* (a blocking read's: 1 read, -1 not) */
	long tries;                       /* (made and not: tried again, the memory let go first) */
	unsigned long long not_before_us; /* (tried again no sooner) */
};

struct derived_slot
{
	struct dat_entry const *entry;
	unsigned char *pixels;
	unsigned long used;               /* (the read count when last read) */
};

static struct
{
	FILE *file;                       /* textures.dat */
	struct dat_entry *entries;
	long count;
	unsigned long reads, read_bytes, chunks_inflated, failures;
	unsigned long long read_us;
	/* (the derived ones) their parameters; an open of the map of this
	source's own (h2_cache_open_own: made on the cache file thread);
	those made, kept to kept_limit bytes */
	unsigned char *params;
	unsigned long params_bytes;
	struct h2_cache *base;            /* (the load's open of the map, held through the play: the game thread's) */
	struct h2_cache *view;            /* (the worker's view of it: h2_cache_open_view) */
	unsigned long long view_used_us;
	pthread_t worker;
	boolean worker_started, stopping;
	unsigned long view_opens, view_peak;
	unsigned long long worst_make_us;
	unsigned long retries;
	struct derived_slot slots[DERIVED_SLOTS];
	unsigned long kept_bytes, kept_limit, kept_peak;
	unsigned long derived_made, derived_hits, derived_failed;
	unsigned long long derived_us;
	struct parked_read parked[PARKED_MAXIMUM];
	long parked_count;
	unsigned long parked_total;
} h2_texture_source = { NULL, NULL, 0, 0, 0, 0, 0, 0, 0 };

static pthread_mutex_t *source_lock(void)
{
	static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

	return &lock;
}

/* (the worker's: a job parked, a blocking read's done) */
static pthread_cond_t source_wake = PTHREAD_COND_INITIALIZER, source_done = PTHREAD_COND_INITIALIZER;
static boolean verify_on_worker;

static int entry_compare(void const *a, void const *b);
static void worker_stop(void);
static void worker_start(void);

static unsigned long read_u32(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static boolean file_read_at(FILE *file, unsigned long offset, void *out, unsigned long size)
{
	return fseek(file, (long)offset, SEEK_SET) == 0 && fread(out, 1, size, file) == size;
}

/* the level file's bytes at a cache file offset: past its 0x800 header the
builder writes the file as a zlib stream of stored blocks, 0xFFFF bytes each
behind a 5-byte block header, 2 bytes of zlib header first (h2_level.c
stream_flush) - what the header's offsets count is the stored bytes */
static boolean level_read_at(FILE *file, unsigned long offset, unsigned char *out, unsigned long size)
{
	enum { HEADER = 0x800, BLOCK = 0xFFFF };

	while (size)
	{
		unsigned long block = (offset - HEADER) / BLOCK, in_block = (offset - HEADER) % BLOCK;
		unsigned long n = BLOCK - in_block < size ? BLOCK - in_block : size;
		unsigned long at = HEADER + 2 + 5 * (block + 1) + (offset - HEADER);

		if (offset < HEADER || !file_read_at(file, at, out, n))
			return FALSE;
		out += n;
		offset += n;
		size -= n;
	}
	return TRUE;
}

void h2_texture_source_report(void);
void cache_file_request_finish(void *request, int ok);

void h2_texture_source_unloaded(void)
{
	/* (the worker stopped, the reads it never made failed) */
	worker_stop();
	/* (the level's reads, at its end: the derived ones' turnover) */
	h2_texture_source_report();
	pthread_mutex_lock(source_lock());
	if (h2_texture_source.file)
		fclose(h2_texture_source.file);
	h2_texture_source.file = NULL;
	/* (the engine's free, debug_memory.c: not of NULL) */
	if (h2_texture_source.entries)
		free(h2_texture_source.entries);
	h2_texture_source.entries = NULL;
	h2_texture_source.count = 0;
	{
		long k;

		for (k = 0; k < DERIVED_SLOTS; k++)
			if (h2_texture_source.slots[k].pixels)
				free(h2_texture_source.slots[k].pixels);
		memset(h2_texture_source.slots, 0, sizeof(h2_texture_source.slots));
	}
	if (h2_texture_source.params)
		free(h2_texture_source.params);
	h2_texture_source.params = NULL;
	h2_texture_source.params_bytes = 0;
	if (h2_texture_source.base)
		h2_cache_close(h2_texture_source.base);
	h2_texture_source.base = NULL;
	h2_texture_source.view_opens = h2_texture_source.view_peak = 0;
	h2_texture_source.retries = 0;
	h2_texture_source.worst_make_us = 0;
	h2_texture_source.kept_bytes = h2_texture_source.kept_peak = 0;
	h2_texture_source.derived_made = h2_texture_source.derived_hits = h2_texture_source.derived_failed = 0;
	h2_texture_source.parked_total = 0;
	h2_texture_source.derived_us = 0;
	h2_texture_source.reads = h2_texture_source.read_bytes = h2_texture_source.chunks_inflated = h2_texture_source.failures = 0;
	h2_texture_source.read_us = 0;
	pthread_mutex_unlock(source_lock());
}

void h2_texture_source_map_loaded(char const *map_name)
{
	char level_path[512], file_name[96], dat_path[512];
	unsigned char header[0x800];
	unsigned char *table = NULL;
	FILE *level;
	boolean direct;
	unsigned long offset, count, bytes, i, pixel_bytes = 0, dat_count = 0, derived_count = 0, derived_bytes = 0;

	h2_texture_source_unloaded();
	if (!map_name)
		return;
	/* (a direct level - no file, HALO_H2_DIRECT: its header and record in
	memory, h2_level.h) */
	direct = h2_level_direct_loaded() && h2_level_direct_header(map_name, header);
	level = NULL;
	if (!direct)
	{
		snprintf(file_name, sizeof(file_name), "%s.map", map_name);
		h2_level_folder_file(file_name, level_path, (long)sizeof(level_path));
		level = fopen(level_path, "rb");
		if (!level)
			return;
		if (fread(header, 1, sizeof(header), level) != sizeof(header))
		{
			fclose(level);
			return;
		}
	}
	if (read_u32(header + 0x700) != 0x68326C76UL /* 'h2lv' */ || read_u32(header + H2_TEXTURE_SOURCE_HEADER) != H2_TEXTURE_SOURCE_SIGNATURE)
	{
		if (level)
			fclose(level);
		return;
	}
	offset = read_u32(header + H2_TEXTURE_SOURCE_HEADER_OFFSET);
	count = read_u32(header + H2_TEXTURE_SOURCE_HEADER_COUNT);
	bytes = read_u32(header + H2_TEXTURE_SOURCE_HEADER_BYTES);
	if (!count || count > 65535 || bytes < count * H2_TEXTURE_SOURCE_ENTRY_SIZE || (table = malloc(bytes)) == NULL ||
		!(direct ? h2_level_direct_read(offset, bytes, table) : level_read_at(level, offset, table, bytes)))
	{
		platform_log("h2 textures: %s: its textures.dat record (%lu entries at %lu) cannot be read", map_name, count, offset);
		if (table)
			free(table);
		if (level)
			fclose(level);
		return;
	}
	if (level)
		fclose(level);
	pthread_mutex_lock(source_lock());
	h2_texture_source.entries = calloc(count, sizeof(*h2_texture_source.entries));
	if (h2_texture_source.entries)
	{
		for (i = 0; i < count; i++)
		{
			struct dat_entry *e = &h2_texture_source.entries[i];
			unsigned char const *p = table + i * H2_TEXTURE_SOURCE_ENTRY_SIZE;

			e->tag_index = (long)read_u32(p);
			e->kind = (long)read_u32(p + 4);
			e->offset = read_u32(p + 8);
			e->kept = read_u32(p + 12);
			e->sum = read_u32(p + 16);
			e->reference = read_u32(p + 20);
			e->bytes = read_u32(p + 24);
			e->skip = read_u32(p + 28);
			pixel_bytes += e->kept;
			if (e->kind == _h2_texture_source_dat)
				dat_count++;
			/* (its parameters: from the table's offset to the parameters') */
			else if (e->kind == _h2_texture_source_derived)
			{
				derived_count++;
				derived_bytes += e->kept;
				e->reference -= count * H2_TEXTURE_SOURCE_ENTRY_SIZE;
				if (e->reference + e->bytes > bytes - count * H2_TEXTURE_SOURCE_ENTRY_SIZE ||
					e->bytes <= H2_TEXTURE_SOURCE_DERIVED_PATH)
				{
					e->kind = NUMBER_OF_H2_TEXTURE_SOURCE_KINDS;   /* (not read: a damaged record) */
				}
			}
		}
		/* (the derived ones' parameters, after the entries) */
		h2_texture_source.params_bytes = bytes - count * H2_TEXTURE_SOURCE_ENTRY_SIZE;
		if (h2_texture_source.params_bytes && (h2_texture_source.params = malloc(h2_texture_source.params_bytes)) != NULL)
			memcpy(h2_texture_source.params, table + count * H2_TEXTURE_SOURCE_ENTRY_SIZE, h2_texture_source.params_bytes);
		else
			h2_texture_source.params_bytes = 0;
		{
			char const *setting = getenv("HALO_H2_DERIVED_KEPT_KB");
			long kb = setting ? atol(setting) : 1024;

			h2_texture_source.kept_limit = (unsigned long)(kb > 0 ? kb : 0) * 1024UL;
		}
		/* (by their pixels offsets: a read names its bitmap by offset alone -
		a tag of several bitmaps, an effect's frames, has one entry each) */
		qsort(h2_texture_source.entries, count, sizeof(*h2_texture_source.entries), entry_compare);
		h2_texture_source.count = (long)count;
	}
	free(table);
	snprintf(dat_path, sizeof(dat_path), "%stextures.dat", h2_resource_directory(H2_MAPS_FOLDER, "textures.dat"));
	h2_texture_source.file = dat_count ? fopen(dat_path, "rb") : NULL;
	if ((dat_count && !h2_texture_source.file) || !h2_texture_source.count)
	{
		platform_log("h2 textures: %s: %lu bitmaps are textures.dat's, which %s", map_name, dat_count,
			h2_texture_source.count ? "cannot be opened: they will not be drawn" : "has no record of them here");
		pthread_mutex_unlock(source_lock());
		h2_texture_source_unloaded();
		return;
	}
	pthread_mutex_unlock(source_lock());
	/* (the derived ones: the load's open of the map held through the play -
	served the load's own, on the game thread now - and the worker begun) */
	if (derived_count)
	{
		struct dat_entry const *first = NULL;

		for (i = 0; i < count && !first; i++)
			if (h2_texture_source.entries[i].kind == _h2_texture_source_derived)
				first = &h2_texture_source.entries[i];
		if (first)
		{
			char name[H2_TEXTURE_SOURCE_DERIVED_PATH - H2_TEXTURE_SOURCE_DERIVED_MAP + 8], file[96], why[256];

			snprintf(name, sizeof(name), "%.*s", (int)(H2_TEXTURE_SOURCE_DERIVED_PATH - H2_TEXTURE_SOURCE_DERIVED_MAP),
				(char const *)h2_texture_source.params + first->reference + H2_TEXTURE_SOURCE_DERIVED_MAP);
			snprintf(file, sizeof(file), "%s.map", name);
			why[0] = 0;
			h2_texture_source.base = h2_cache_open(h2_resource_directory(H2_MAPS_FOLDER, file), name, why, (long)sizeof(why));
			if (!h2_texture_source.base)
				platform_log("h2 textures: %s.map cannot be read for its derived bitmaps: %s", name, why);
			else
				worker_start();
		}
	}
	platform_log("h2 textures: %s: %lu bitmaps (%lu KB of pixels) not in the level: %lu read from textures.dat as they are drawn, "
		"%lu (%lu KB) made again from the map on demand (%lu KB kept at most)", map_name, count, pixel_bytes / 1024, dat_count,
		derived_count, derived_bytes / 1024, h2_texture_source.kept_limit / 1024);
	/* (a test, HALO_H2_DAT_VERIFY=1: every entry's kept bytes read now and
	summed against the builder's sum of what it would have written) */
	if (getenv("HALO_H2_DAT_VERIFY") && atoi(getenv("HALO_H2_DAT_VERIFY")) != 0)
	{
		/* (=2: the derived ones made by the worker, over its view, as in the play) */
		verify_on_worker = atoi(getenv("HALO_H2_DAT_VERIFY")) == 2;
		unsigned long long started = vita_host_time_us();
		long mismatches = 0, unread = 0, k;
		unsigned long total = 0;

		for (k = 0; k < h2_texture_source.count; k++)
		{
			struct dat_entry const *e = &h2_texture_source.entries[k];
			unsigned char *buffer = malloc(e->kept ? e->kept : 1);
			unsigned long j, sum = 2166136261UL;

			if (!buffer || !h2_texture_source_read(e->tag_index, (long)e->offset, (long)e->kept, buffer))
			{
				unread++;
				if (buffer)
					free(buffer);
				continue;
			}
			for (j = 0; j < e->kept; j++)
				sum = (sum ^ buffer[j]) * 16777619UL;
			if (sum != e->sum)
			{
				mismatches++;
				if (mismatches <= 5)
					platform_log("h2 textures: tag %08lx: its %lu bytes read sum to %08lx, the builder's %08lx", (unsigned long)e->tag_index,
						e->kept, sum, e->sum);
			}
			total += e->kept;
			free(buffer);
		}
		platform_log("h2 textures: verified: %ld entries (%lu KB) read whole in %lu ms, %ld sums differ, %ld unread",
			h2_texture_source.count, total / 1024, (unsigned long)((vita_host_time_us() - started) / 1000), mismatches, unread);
		verify_on_worker = FALSE;
	}
}

static int entry_compare(void const *a, void const *b)
{
	unsigned long x = ((struct dat_entry const *)a)->offset, y = ((struct dat_entry const *)b)->offset;

	return x < y ? -1 : x > y;
}

static int dat_debug(void)
{
	static int on = -1;

	if (on < 0)
		on = getenv("HALO_H2_DAT_DEBUG") != NULL;
	return on;
}

int h2_texture_source_owns(long tag_index, long offset)
{
	(void)tag_index;
	return h2_texture_source.count && (unsigned long)offset >= H2_TEXTURE_SOURCE_OFFSET_BASE &&
		(unsigned long)offset - H2_TEXTURE_SOURCE_OFFSET_BASE < H2_TEXTURE_SOURCE_OFFSET_RANGE;
}

/* the entry whose pixels (to their 512-byte end) hold a pixels offset; NULL none */
static struct dat_entry const *entry_at(unsigned long offset)
{
	long low = 0, high = h2_texture_source.count - 1;
	struct dat_entry const *e;

	while (low < high)
	{
		long middle = (low + high + 1) / 2;

		if (h2_texture_source.entries[middle].offset <= offset)
			low = middle;
		else
			high = middle - 1;
	}
	if (high < 0)
		return NULL;
	e = &h2_texture_source.entries[low];
	return offset >= e->offset && offset - e->offset < ((e->kept + 511) & ~511UL) ? e : NULL;
}

/* the entry's chunks from first to last (inclusive) inflated, the bytes
from `from` (an offset in the inflated entry) for `size` into out */
static boolean entry_read(struct dat_entry const *e, unsigned long from, unsigned long size, unsigned char *out)
{
	/* (the source's lock held: one read at a time - not on the stack, the
	cache file thread's is 16 KB, CACHE_FILE_THREAD_STACK_SIZE) */
	static unsigned char head[4 + 4 * MAXIMUM_CHUNKS];
	unsigned long chunks, first, last, c, at, done = 0;
	unsigned char *scratch, *compressed = NULL;
	unsigned long compressed_capacity = 0;
	boolean ok = TRUE;

	if (!file_read_at(h2_texture_source.file, e->reference, head, 4))
		return FALSE;
	chunks = read_u32(head);
	if (!chunks || chunks > MAXIMUM_CHUNKS || 4 + 4 * chunks > e->bytes ||
		!file_read_at(h2_texture_source.file, e->reference + 4, head + 4, 4 * chunks))
	{
		return FALSE;
	}
	first = from / H2_TEXTURE_SOURCE_CHUNK_BYTES;
	last = (from + size - 1) / H2_TEXTURE_SOURCE_CHUNK_BYTES;
	if (first >= chunks)
		return FALSE;
	if (last >= chunks)
		last = chunks - 1;
	scratch = malloc(H2_TEXTURE_SOURCE_CHUNK_BYTES);
	if (!scratch)
		return FALSE;
	at = e->reference + 4 + 4 * chunks;
	for (c = 0; c < first; c++)
	{
		long csize = (long)read_u32(head + 4 + 4 * c);

		at += (unsigned long)(csize < 0 ? -csize : csize);
	}
	for (c = first; c <= last && ok; c++)
	{
		long csize = (long)read_u32(head + 4 + 4 * c);
		unsigned long csize_abs = (unsigned long)(csize < 0 ? -csize : csize);
		unsigned long chunk_start = c * H2_TEXTURE_SOURCE_CHUNK_BYTES, got = 0;
		unsigned long take_from, take;

		if (csize_abs > compressed_capacity)
		{
			unsigned char *grown = compressed ? realloc(compressed, csize_abs) : malloc(csize_abs);

			if (!grown)
			{
				ok = FALSE;
				break;
			}
			compressed = grown;
			compressed_capacity = csize_abs;
		}
		if (!file_read_at(h2_texture_source.file, at, compressed, csize_abs))
		{
			ok = FALSE;
			break;
		}
		at += csize_abs;
		if (csize < 0)
		{
			got = csize_abs < H2_TEXTURE_SOURCE_CHUNK_BYTES ? csize_abs : H2_TEXTURE_SOURCE_CHUNK_BYTES;
			memcpy(scratch, compressed, got);
		}
		else
		{
			z_stream stream;
			int status;

			memset(&stream, 0, sizeof(stream));
			if (inflateInit(&stream) != Z_OK)
			{
				ok = FALSE;
				break;
			}
			stream.next_in = compressed;
			stream.avail_in = (uInt)csize_abs;
			stream.next_out = scratch;
			stream.avail_out = H2_TEXTURE_SOURCE_CHUNK_BYTES;
			status = inflate(&stream, Z_FINISH);
			got = stream.total_out;
			inflateEnd(&stream);
			if (status != Z_STREAM_END && status != Z_BUF_ERROR)
			{
				ok = FALSE;
				break;
			}
		}
		h2_texture_source.chunks_inflated++;
		/* the part of this chunk the read wants */
		take_from = from + done > chunk_start ? from + done - chunk_start : 0;
		if (take_from >= got)
			break;
		take = got - take_from < size - done ? got - take_from : size - done;
		memcpy(out + done, scratch + take_from, take);
		done += take;
		if (done >= size)
			break;
	}
	if (compressed)
		free(compressed);
	free(scratch);
	/* (past the entry's end - the read's sector rounding: zero) */
	if (ok && done < size)
		memset(out + done, 0, size - done);
	return ok;
}

static unsigned long pixels_sum(unsigned char const *p, unsigned long size)
{
	unsigned long sum = 2166136261UL, k;

	for (k = 0; k < size; k++)
		sum = (sum ^ p[k]) * 16777619UL;
	return sum;
}

/* ---------- the derived bitmaps: made on demand

A derived bitmap is made again from the map by the builder's own code
(h2_level_derived_pixels) and summed against the builder's sum: its very
bytes or none. The made ones are kept in a small LRU (kept_limit). The
map: the load's own open, held through the play (h2_cache.c keeps it): on
the game thread (the load's reads, HALO_H2_DAT_VERIFY) it is used as it
is; any other read is made by a worker thread of this source's (a big
stack: the cache file thread's is 16 KB) over a view of it
(h2_cache_open_view: the open's names and tables shared, read only; its
own files and segments, let go when idle) - a view costs the segments it
inflates, not an open's MBs, and nothing is made on the game thread
during the play (Vita3K Old Mombasa: 8-14 ms a bitmap there). A read from
the cache file thread is parked for the worker, which finishes the
request; the texture cache draws the stream stand-in meanwhile, as for a
streamed level not in yet. A blocking read from another thread waits. */

static char const *derived_path(struct dat_entry const *e)
{
	return (char const *)h2_texture_source.params + e->reference + H2_TEXTURE_SOURCE_DERIVED_PATH;
}

/* made over cache (no lock: the entry and its parameters stay while the
level is loaded, the worker stopped before they go); NULL not made */
static unsigned char *derived_make(struct dat_entry const *e, struct h2_cache *cache, unsigned long long *us)
{
	unsigned char *pixels = NULL;
	unsigned long size = 0;
	unsigned long long started = vita_host_time_us();

	if (!cache)
		return NULL;
	if (!h2_level_derived_pixels(cache, h2_texture_source.params + e->reference, e->bytes, &pixels, &size) ||
		size != e->kept || pixels_sum(pixels, size) != e->sum)
	{
		if (h2_texture_source.derived_failed < 20)
			platform_log("h2 textures: derived %s not made (%lu bytes of %lu%s; the map %s)", derived_path(e), size, e->kept,
				pixels && size == e->kept ? ", their sum not the builder's" : "",
				h2_cache_memory_failed(cache) ? "short of memory" : "read");
		if (pixels)
			free(pixels);
		pixels = NULL;
	}
	*us = vita_host_time_us() - started;
	if (pixels && getenv("HALO_H2_DERIVED_DEBUG"))
		platform_log("h2 textures: derived %s made on thread %d (the game's %d) in %lu us", derived_path(e), halo_thread_index(),
			halo_game_thread_index(), (unsigned long)*us);
	return pixels;
}

/* (the lock held) a kept one's pixels, NULL none */
static unsigned char const *derived_kept_pixels(struct dat_entry const *e)
{
	long k;

	for (k = 0; k < DERIVED_SLOTS; k++)
	{
		if (h2_texture_source.slots[k].entry == e)
		{
			h2_texture_source.slots[k].used = h2_texture_source.reads;
			h2_texture_source.derived_hits++;
			return h2_texture_source.slots[k].pixels;
		}
	}
	return NULL;
}

/* (the lock held) one made: counted, kept if there is room (the least
recently read let go); FALSE not kept - the caller frees it */
static boolean derived_keep(struct dat_entry const *e, unsigned char *pixels, unsigned long long us)
{
	struct derived_slot *slot = NULL;
	long k;

	h2_texture_source.derived_made++;
	h2_texture_source.derived_us += us;
	if (us > h2_texture_source.worst_make_us)
		h2_texture_source.worst_make_us = us;
	for (k = 0; k < DERIVED_SLOTS; k++)
		if (h2_texture_source.slots[k].entry == e)
			return FALSE;
	for (;;)
	{
		struct derived_slot *oldest = NULL, *empty = NULL;

		for (k = 0; k < DERIVED_SLOTS; k++)
		{
			struct derived_slot *candidate = &h2_texture_source.slots[k];

			if (!candidate->entry)
			{
				if (!empty)
					empty = candidate;
			}
			else if (!oldest || candidate->used < oldest->used)
				oldest = candidate;
		}
		if (empty && h2_texture_source.kept_bytes + e->kept <= h2_texture_source.kept_limit)
		{
			slot = empty;
			break;
		}
		if (!oldest)
			break;
		h2_texture_source.kept_bytes -= oldest->entry->kept;
		free(oldest->pixels);
		memset(oldest, 0, sizeof(*oldest));
	}
	if (!slot)
		return FALSE;
	slot->entry = e;
	slot->pixels = pixels;
	slot->used = h2_texture_source.reads;
	h2_texture_source.kept_bytes += e->kept;
	if (h2_texture_source.kept_bytes > h2_texture_source.kept_peak)
		h2_texture_source.kept_peak = h2_texture_source.kept_bytes;
	return TRUE;
}

static void derived_copy(struct dat_entry const *e, unsigned char const *pixels, unsigned long chain, unsigned long size,
	void *buffer)
{
	unsigned long n = size < e->kept - chain ? size : e->kept - chain;

	memcpy(buffer, pixels + chain, n);
	if (n < size)
		memset((unsigned char *)buffer + n, 0, size - n);
}

/* (the lock held) a job for the worker; FALSE no room */
static boolean derived_park(long tag_index, long offset, long size, void *buffer, void *request, volatile int *done)
{
	struct parked_read *p;

	if (!h2_texture_source.worker_started || h2_texture_source.stopping || h2_texture_source.parked_count >= PARKED_MAXIMUM)
		return FALSE;
	p = &h2_texture_source.parked[h2_texture_source.parked_count++];
	p->tag_index = tag_index;
	p->offset = offset;
	p->size = size;
	p->buffer = buffer;
	p->request = request;
	p->done = done;
	p->tries = 0;
	p->not_before_us = 0;
	h2_texture_source.parked_total++;
	pthread_cond_signal(&source_wake);
	return TRUE;
}

/* (the lock held) size bytes of a derived entry's pixels from chain on:
kept; else made here on the game thread over the load's open; else made
by the worker, waited for */
static boolean derived_read(struct dat_entry const *e, long tag_index, long offset, unsigned long chain, unsigned long size,
	void *buffer)
{
	unsigned char const *kept = derived_kept_pixels(e);
	unsigned char *made;
	unsigned long long us = 0;

	if (kept)
	{
		derived_copy(e, kept, chain, size, buffer);
		return TRUE;
	}
	/* (made by the worker, over its view, waited for - on the game thread
too: the load's open is the game thread's own, and a make over it left its
"memory failed" flag for the world's read, which then refused the BSP on
Vita3K; the worker's view takes the C heap, never the memory window) */
	if (!h2_texture_source.worker_started)
	{
		made = derived_make(e, h2_texture_source.base, &us);
		if (!made)
		{
			h2_texture_source.derived_failed++;
			memset(buffer, 0, size);
			return FALSE;
		}
		derived_copy(e, made, chain, size, buffer);
		if (!derived_keep(e, made, us))
			free(made);
		return TRUE;
	}
	{
		volatile int done = 0;

		if (!derived_park(tag_index, offset, (long)size, buffer, NULL, &done))
		{
			memset(buffer, 0, size);
			return FALSE;
		}
		while (!done)
			pthread_cond_wait(&source_done, source_lock());
		return done > 0;
	}
}

static void *worker_main(void *unused)
{
	static long idle_ms = -1, view_limit_kb = -1;
	void h2_level_window_refuse_this_thread(void);

	(void)unused;
	if (idle_ms < 0)
		idle_ms = getenv("HALO_H2_DERIVED_IDLE_MS") ? atol(getenv("HALO_H2_DERIVED_IDLE_MS")) : 0;
	if (view_limit_kb < 0)
		view_limit_kb = getenv("HALO_H2_DERIVED_VIEW_KB") ? atol(getenv("HALO_H2_DERIVED_VIEW_KB")) : 2048;
	h2_level_window_refuse_this_thread();
	pthread_mutex_lock(source_lock());
	for (;;)
	{
		struct parked_read p;
		struct dat_entry const *e;
		unsigned char const *pixels;
		unsigned char *made = NULL;
		unsigned long long us = 0;
		boolean ok = FALSE, kept = FALSE;

		/* (nothing waiting: the view let go now - HALO_H2_DERIVED_IDLE_MS, 0
		by default: an open's segments held through the level's world read
		left Vita3K's Old Mombasa short of memory for its BSP) */
		if (!h2_texture_source.parked_count && h2_texture_source.view && idle_ms == 0)
		{
			h2_cache_close(h2_texture_source.view);
			h2_texture_source.view = NULL;
		}
		while (!h2_texture_source.parked_count && !h2_texture_source.stopping)
		{
			struct timespec until;

			until.tv_sec = time(NULL) + 1;
			until.tv_nsec = 0;
			pthread_cond_timedwait(&source_wake, source_lock(), &until);
			/* (idle: the view's segments let go) */
			if (h2_texture_source.view && vita_host_time_us() - h2_texture_source.view_used_us >= (unsigned long long)idle_ms * 1000ULL)
			{
				h2_cache_close(h2_texture_source.view);
				h2_texture_source.view = NULL;
			}
		}
		if (h2_texture_source.stopping)
			break;
		{
			unsigned long long now = vita_host_time_us();
			long ready;

			for (ready = 0; ready < h2_texture_source.parked_count && h2_texture_source.parked[ready].not_before_us > now; ready++)
				;
			if (ready == h2_texture_source.parked_count)
			{
				struct timespec until;

				/* (all waiting to be tried again: a short sleep) */
				until.tv_sec = time(NULL);
				until.tv_nsec = 0;
				pthread_mutex_unlock(source_lock());
				usleep(50000);
				pthread_mutex_lock(source_lock());
				(void)until;
				continue;
			}
			p = h2_texture_source.parked[ready];
			memmove(h2_texture_source.parked + ready, h2_texture_source.parked + ready + 1,
				(size_t)(--h2_texture_source.parked_count - ready) * sizeof(*h2_texture_source.parked));
		}
		e = entry_at((unsigned long)p.offset);
		if (e && e->kind == _h2_texture_source_derived)
		{
			pixels = derived_kept_pixels(e);
			if (!pixels)
			{
				pthread_mutex_unlock(source_lock());
				if (!h2_texture_source.view && h2_texture_source.base)
				{
					h2_texture_source.view = h2_cache_open_view(h2_texture_source.base, 0);
					h2_texture_source.view_opens++;
				}
				made = derived_make(e, h2_texture_source.view, &us);
				pthread_mutex_lock(source_lock());
				h2_texture_source.view_used_us = vita_host_time_us();
				{
					unsigned long bytes = h2_cache_segment_bytes(h2_texture_source.view);

					if (bytes > h2_texture_source.view_peak)
						h2_texture_source.view_peak = bytes;
					/* (its segments past a limit: let go now, made again at the next) */
					if (bytes > (unsigned long)view_limit_kb * 1024UL)
					{
						h2_cache_close(h2_texture_source.view);
						h2_texture_source.view = NULL;
					}
				}
				if (made)
				{
					kept = derived_keep(e, made, us);
					pixels = made;
				}
				else
				{
					/* (not made - for want of memory, at the play's peaks: the
					view and the kept ones let go, and tried again later; a
					read from the cache file thread stays not ready - its
					texture the stream's stand-in - until made, a blocking one
					fails after a few tries) */
					long k;

					h2_texture_source.derived_failed++;
					if (h2_texture_source.view)
						h2_cache_close(h2_texture_source.view);
					h2_texture_source.view = NULL;
					for (k = 0; k < DERIVED_SLOTS; k++)
						if (h2_texture_source.slots[k].pixels)
							free(h2_texture_source.slots[k].pixels);
					memset(h2_texture_source.slots, 0, sizeof(h2_texture_source.slots));
					h2_texture_source.kept_bytes = 0;
					p.tries++;
					if ((p.request && p.tries < 600) || (p.done && p.tries < 5))
					{
						p.not_before_us = vita_host_time_us() + (p.done ? 100000ULL : 500000ULL);
						h2_texture_source.parked[h2_texture_source.parked_count++] = p;
						h2_texture_source.retries++;
						continue;
					}
				}
			}
			if (pixels && (unsigned long)p.offset - e->offset < e->kept)
			{
				derived_copy(e, pixels, (unsigned long)p.offset - e->offset, (unsigned long)p.size, p.buffer);
				ok = TRUE;
			}
			if (made && !kept)
				free(made);
		}
		if (p.request)
			cache_file_request_finish(p.request, ok);
		if (p.done)
		{
			*p.done = ok ? 1 : -1;
			pthread_cond_broadcast(&source_done);
		}
	}
	if (h2_texture_source.view)
		h2_cache_close(h2_texture_source.view);
	h2_texture_source.view = NULL;
	pthread_mutex_unlock(source_lock());
	return NULL;
}

/* (the game thread, the level's load: the map held, the worker begun) */
static void worker_start(void)
{
	pthread_attr_t attributes;

	if (h2_texture_source.worker_started)
		return;
	h2_texture_source.stopping = FALSE;
	pthread_attr_init(&attributes);
	pthread_attr_setstacksize(&attributes, 512 * 1024);
	h2_texture_source.worker_started = pthread_create(&h2_texture_source.worker, &attributes, worker_main, NULL) == 0;
	pthread_attr_destroy(&attributes);
	if (!h2_texture_source.worker_started)
		platform_log("h2 textures: the derived bitmaps' worker not begun: made where asked");
}

static void worker_stop(void)
{
	long k;

	pthread_mutex_lock(source_lock());
	if (!h2_texture_source.worker_started)
	{
		pthread_mutex_unlock(source_lock());
		return;
	}
	h2_texture_source.stopping = TRUE;
	pthread_cond_broadcast(&source_wake);
	pthread_mutex_unlock(source_lock());
	pthread_join(h2_texture_source.worker, NULL);
	pthread_mutex_lock(source_lock());
	for (k = 0; k < h2_texture_source.parked_count; k++)
	{
		if (h2_texture_source.parked[k].request)
			cache_file_request_finish(h2_texture_source.parked[k].request, FALSE);
		if (h2_texture_source.parked[k].done)
			*h2_texture_source.parked[k].done = -1;
	}
	h2_texture_source.parked_count = 0;
	pthread_cond_broadcast(&source_done);
	h2_texture_source.worker_started = FALSE;
	pthread_mutex_unlock(source_lock());
}

int h2_texture_source_read(long tag_index, long offset, long size, void *buffer)
{
	int ok = FALSE;
	unsigned long long started = vita_host_time_us();

	pthread_mutex_lock(source_lock());
	struct dat_entry const *e = h2_texture_source.count && size > 0 ? entry_at((unsigned long)offset) : NULL;

	if (e)
	{
		unsigned long chain = (unsigned long)offset - e->offset;

		/* (the read's sector rounding past the pixels: zero) */
		if (chain >= e->kept)
			memset(buffer, 0, (size_t)size), ok = TRUE;
		else if (e->kind == _h2_texture_source_derived)
			ok = derived_read(e, tag_index, offset, chain, (unsigned long)size, buffer);
		else if (e->kind != _h2_texture_source_dat || !h2_texture_source.file)
			memset(buffer, 0, (size_t)size), ok = FALSE;
		else
		{
			unsigned long n = (unsigned long)size < e->kept - chain ? (unsigned long)size : e->kept - chain;

			ok = entry_read(e, e->skip + chain, n, buffer);
			if (ok && n < (unsigned long)size)
				memset((unsigned char *)buffer + n, 0, (size_t)size - n);
		}
		h2_texture_source.reads++;
		h2_texture_source.read_bytes += (unsigned long)size;
		if ((dat_debug() && h2_texture_source.reads <= 40) || (!ok && ++h2_texture_source.failures <= 20))
			platform_log("h2 textures: read tag %08lx at %08lx, %ld bytes (entry: offset %08lx, %lu kept, %lu skipped): %s",
				(unsigned long)tag_index, (unsigned long)offset, size, e->offset, e->kept, e->skip, ok ? "read" : "FAILED");
	}
	else if (dat_debug())
		platform_log("h2 textures: read tag %08lx at %08lx, %ld bytes: no entry there (file %d, %ld entries)", (unsigned long)tag_index,
			(unsigned long)offset, size, h2_texture_source.file != NULL, h2_texture_source.count);
	h2_texture_source.read_us += vita_host_time_us() - started;
	pthread_mutex_unlock(source_lock());
	return ok;
}

/* (the cache file thread) a read of a derived bitmap not kept: parked for
the worker, which finishes the request (cache_file_request_finish); TRUE
if parked. HALO_H2_DERIVED_PARK=0: made where asked */
int h2_texture_source_park(long tag_index, long offset, long size, void *buffer, void *request)
{
	static int park = -1;
	struct dat_entry const *e;
	int parked = FALSE;

	if (park < 0)
		park = !getenv("HALO_H2_DERIVED_PARK") || atoi(getenv("HALO_H2_DERIVED_PARK")) != 0;
	if (!park || size <= 0 || halo_thread_index() == halo_game_thread_index())
		return FALSE;
	pthread_mutex_lock(source_lock());
	e = h2_texture_source.count ? entry_at((unsigned long)offset) : NULL;
	if (e && e->kind == _h2_texture_source_derived && (unsigned long)offset - e->offset < e->kept && !derived_kept_pixels(e))
		parked = derived_park(tag_index, offset, size, buffer, request, NULL);
	pthread_mutex_unlock(source_lock());
	return parked;
}

/* (kept for the frame's end and the cache file's waits, main.c and
cache_files_windows.c: the worker makes them now) the turnover logged
every 300 frames when it changed */
void h2_texture_source_pump(void)
{
}

void h2_texture_source_pump_tick(void)
{
	static unsigned long ticks, last_made = 0, last_hits = 0;

	if (++ticks % 300 == 0 && h2_texture_source.count &&
		(h2_texture_source.derived_made != last_made || h2_texture_source.derived_hits != last_hits))
	{
		last_made = h2_texture_source.derived_made;
		last_hits = h2_texture_source.derived_hits;
		h2_texture_source_report();
	}
}

void h2_texture_source_report(void)
{
	if (h2_texture_source.count)
	{
		platform_log("h2 textures: textures.dat: %lu reads, %lu KB, %lu chunks inflated, %lu ms", h2_texture_source.reads,
			h2_texture_source.read_bytes / 1024, h2_texture_source.chunks_inflated, (unsigned long)(h2_texture_source.read_us / 1000));
		if (h2_texture_source.derived_made || h2_texture_source.derived_failed)
			platform_log("h2 textures: derived: %lu made in %lu ms (the slowest %lu ms), %lu read kept, %lu not made; %lu KB kept "
				"(%lu KB at most); %lu reads parked for the worker (%lu tried again), its view of the map opened %lu times "
				"(%lu KB of segments at most)",
				h2_texture_source.derived_made, (unsigned long)(h2_texture_source.derived_us / 1000),
				(unsigned long)(h2_texture_source.worst_make_us / 1000), h2_texture_source.derived_hits, h2_texture_source.derived_failed,
				h2_texture_source.kept_bytes / 1024, h2_texture_source.kept_peak / 1024, h2_texture_source.parked_total,
				h2_texture_source.retries,
				h2_texture_source.view_opens, h2_texture_source.view_peak / 1024);
	}
}
