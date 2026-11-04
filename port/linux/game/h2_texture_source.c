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
	void *buffer, *request;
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
	struct h2_cache *map;
	boolean map_tried;
	unsigned long long map_used_us;   /* (when it last made one: let go once idle, map_idle) */
	struct derived_slot slots[DERIVED_SLOTS];
	unsigned long kept_bytes, kept_limit, kept_peak;
	unsigned long derived_made, derived_hits, derived_failed, map_closes;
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

static int entry_compare(void const *a, void const *b);
static void map_idle(boolean now);
void h2_texture_source_pump_some(long maximum);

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
	/* (parked reads the game thread never made: failed) */
	{
		long k;

		pthread_mutex_lock(source_lock());
		for (k = 0; k < h2_texture_source.parked_count; k++)
			cache_file_request_finish(h2_texture_source.parked[k].request, FALSE);
		h2_texture_source.parked_count = 0;
		pthread_mutex_unlock(source_lock());
	}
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
	if (h2_texture_source.map)
		h2_cache_close(h2_texture_source.map);
	h2_texture_source.map = NULL;
	h2_texture_source.map_tried = FALSE;
	h2_texture_source.kept_bytes = h2_texture_source.kept_peak = 0;
	h2_texture_source.derived_made = h2_texture_source.derived_hits = h2_texture_source.derived_failed = 0;
	h2_texture_source.map_closes = 0;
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
	platform_log("h2 textures: %s: %lu bitmaps (%lu KB of pixels) not in the level: %lu read from textures.dat as they are drawn, "
		"%lu (%lu KB) made again from the map on demand (%lu KB kept at most)", map_name, count, pixel_bytes / 1024, dat_count,
		derived_count, derived_bytes / 1024, h2_texture_source.kept_limit / 1024);
	/* (a test, HALO_H2_DAT_VERIFY=1: every entry's kept bytes read now and
	summed against the builder's sum of what it would have written) */
	if (getenv("HALO_H2_DAT_VERIFY") && atoi(getenv("HALO_H2_DAT_VERIFY")) != 0)
	{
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
		pthread_mutex_lock(source_lock());
		map_idle(TRUE);
		pthread_mutex_unlock(source_lock());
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

/* (the source's lock held) the map's open let go when no derived bitmap
has been made for a while (HALO_H2_DERIVED_IDLE_MS, 0 by default: at
once, after each read that made one): an
open of an MCC map holds a few MB of the C heap the play has little of -
the level's world read at a BSP switch needs it (a Vita3K load ran out
with it held). Opened again at the next one wanted */
static void map_idle(boolean now)
{
	static long idle_ms = -1;

	if (!h2_texture_source.map)
		return;
	if (idle_ms < 0)
		idle_ms = getenv("HALO_H2_DERIVED_IDLE_MS") ? atol(getenv("HALO_H2_DERIVED_IDLE_MS")) : 0;
	if (now || vita_host_time_us() - h2_texture_source.map_used_us >= (unsigned long long)idle_ms * 1000ULL)
	{
		h2_cache_close(h2_texture_source.map);
		h2_texture_source.map = NULL;
		h2_texture_source.map_tried = FALSE;
		h2_texture_source.map_closes++;
	}
}

/* a derived entry's pixels: kept, or made again now (the source's lock
held); NULL if not made */
static unsigned char const *derived_pixels(struct dat_entry const *e)
{
	struct derived_slot *slot = NULL;
	unsigned char *pixels = NULL;
	unsigned long size = 0;
	unsigned long long started;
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
	/* (the map opened for the one wanted, let go once idle: map_idle) */
	if (!h2_texture_source.map && !h2_texture_source.map_tried)
	{
		/* (tried again once let go idle) */
		char name[H2_TEXTURE_SOURCE_DERIVED_PATH - H2_TEXTURE_SOURCE_DERIVED_MAP + 8], file[96], why[256];

		h2_texture_source.map_tried = TRUE;
		snprintf(name, sizeof(name), "%.*s", (int)(H2_TEXTURE_SOURCE_DERIVED_PATH - H2_TEXTURE_SOURCE_DERIVED_MAP),
			(char const *)h2_texture_source.params + e->reference + H2_TEXTURE_SOURCE_DERIVED_MAP);
		snprintf(file, sizeof(file), "%s.map", name);
		why[0] = 0;
		/* (on the game thread - the load's - the load's own open, kept and
		shared: no more memory; on another, one of its own - every segment
		it inflates kept while it is open: the builder's code holds
		h2_cache_at's pointers across reads. An MCC map's open holds MBs of
		the C heap - 5 MB more on Old Mombasa's load in Vita3K, where the
		world's read then ran out: let go as soon as it is idle, map_idle) */
		if (halo_thread_index() == halo_game_thread_index() && !getenv("HALO_H2_DERIVED_OWN_MAP"))
			h2_texture_source.map = h2_cache_open(h2_resource_directory(H2_MAPS_FOLDER, file), name, why, (long)sizeof(why));
		else
			h2_texture_source.map = h2_cache_open_own(h2_resource_directory(H2_MAPS_FOLDER, file), name, why, (long)sizeof(why));
		if (!h2_texture_source.map)
			platform_log("h2 textures: %s.map cannot be read for its derived bitmaps: %s", name, why);
	}
	if (!h2_texture_source.map)
		return NULL;
	started = vita_host_time_us();
	/* (made, and summed: the builder's very bytes or none - a source
	misread for want of memory gives none, not others) */
	if (!h2_level_derived_pixels(h2_texture_source.map, h2_texture_source.params + e->reference, e->bytes, &pixels, &size) ||
		size != e->kept || pixels_sum(pixels, size) != e->sum)
	{
		h2_texture_source.derived_failed++;
		if (h2_texture_source.derived_failed <= 20)
			platform_log("h2 textures: derived %s not made (%lu bytes of %lu%s; the map %s)",
				(char const *)h2_texture_source.params + e->reference + H2_TEXTURE_SOURCE_DERIVED_PATH, size, e->kept,
				pixels && size == e->kept ? ", their sum not the builder's" : "",
				h2_cache_memory_failed(h2_texture_source.map) ? "short of memory" : "read");
		if (pixels)
			free(pixels);
		return NULL;
	}
	if (getenv("HALO_H2_DERIVED_DEBUG"))
		platform_log("h2 textures: derived %s made on thread %d (the game's %d) in %lu us",
			(char const *)h2_texture_source.params + e->reference + H2_TEXTURE_SOURCE_DERIVED_PATH, halo_thread_index(),
			halo_game_thread_index(), (unsigned long)(vita_host_time_us() - started));
	h2_texture_source.map_used_us = vita_host_time_us();
	h2_texture_source.derived_us += h2_texture_source.map_used_us - started;
	h2_texture_source.derived_made++;
	/* (room for it: the least recently read let go) */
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
		if (empty && h2_texture_source.kept_bytes + size <= h2_texture_source.kept_limit)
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
	/* (too big to keep with the limit: made for this read alone - the
	caller frees it, derived_read) */
	if (!slot)
		return pixels;
	slot->entry = e;
	slot->pixels = pixels;
	slot->used = h2_texture_source.reads;
	h2_texture_source.kept_bytes += size;
	if (h2_texture_source.kept_bytes > h2_texture_source.kept_peak)
		h2_texture_source.kept_peak = h2_texture_source.kept_bytes;
	return pixels;
}

static boolean derived_kept(unsigned char const *pixels)
{
	long k;

	for (k = 0; k < DERIVED_SLOTS; k++)
		if (h2_texture_source.slots[k].pixels == pixels)
			return TRUE;
	return FALSE;
}

/* size bytes of a derived entry's pixels from chain on (those past its end
zero) */
static boolean derived_read(struct dat_entry const *e, unsigned long chain, unsigned long size, void *buffer)
{
	unsigned char const *pixels = derived_pixels(e);
	unsigned long n = size < e->kept - chain ? size : e->kept - chain;

	if (!pixels)
	{
		memset(buffer, 0, size);
		return FALSE;
	}
	memcpy(buffer, pixels + chain, n);
	if (n < size)
		memset((unsigned char *)buffer + n, 0, size - n);
	if (!derived_kept(pixels))
		free((void *)pixels);
	return TRUE;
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
			ok = derived_read(e, chain, (unsigned long)size, buffer);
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
	map_idle(FALSE);
	pthread_mutex_unlock(source_lock());
	return ok;
}

/* (the cache file thread) a read of a derived bitmap not kept: parked for
the game thread, whose open of the map is the load's own, kept through the
play (h2_cache.c) - on another thread an open of its own takes MBs of the
C heap, and on Vita3K Old Mombasa's play its segments were not to be had
(four maps not made). TRUE if parked: h2_texture_source_pump finishes it.
HALO_H2_DERIVED_PARK=0: made where asked */
int h2_texture_source_park(long tag_index, long offset, long size, void *buffer, void *request)
{
	static int park = -1;
	struct dat_entry const *e;
	int parked = FALSE;
	long k;

	if (park < 0)
		park = !getenv("HALO_H2_DERIVED_PARK") || atoi(getenv("HALO_H2_DERIVED_PARK")) != 0;
	if (!park || size <= 0 || halo_thread_index() == halo_game_thread_index())
		return FALSE;
	pthread_mutex_lock(source_lock());
	e = h2_texture_source.count ? entry_at((unsigned long)offset) : NULL;
	if (e && e->kind == _h2_texture_source_derived && (unsigned long)offset - e->offset < e->kept &&
		h2_texture_source.parked_count < PARKED_MAXIMUM)
	{
		for (k = 0; k < DERIVED_SLOTS && h2_texture_source.slots[k].entry != e; k++)
			;
		if (k == DERIVED_SLOTS)
		{
			struct parked_read *p = &h2_texture_source.parked[h2_texture_source.parked_count++];

			p->tag_index = tag_index;
			p->offset = offset;
			p->size = size;
			p->buffer = buffer;
			p->request = request;
			h2_texture_source.parked_total++;
			parked = TRUE;
		}
	}
	pthread_mutex_unlock(source_lock());
	return parked;
}

/* (the game thread: each frame - one, HALO_H2_DERIVED_TICK_MAKES - and
while it waits on the cache file's reads - all) the parked reads made and
finished */
void h2_texture_source_pump(void)
{
	h2_texture_source_pump_some(0x7FFFFFFF);
}

void h2_texture_source_pump_tick(void)
{
	static long makes = -1;

	if (makes < 0)
		makes = getenv("HALO_H2_DERIVED_TICK_MAKES") ? atol(getenv("HALO_H2_DERIVED_TICK_MAKES")) : 1;
	h2_texture_source_pump_some(makes > 0 ? makes : 1);
	/* (every 300 frames, if any was made or kept: the turnover) */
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
}

void h2_texture_source_pump_some(long maximum)
{
	struct parked_read p;

	if (!h2_texture_source.parked_count || halo_thread_index() != halo_game_thread_index())
		return;
	while (maximum-- > 0)
	{
		int ok;

		pthread_mutex_lock(source_lock());
		if (!h2_texture_source.parked_count)
		{
			pthread_mutex_unlock(source_lock());
			break;
		}
		p = h2_texture_source.parked[--h2_texture_source.parked_count];
		pthread_mutex_unlock(source_lock());
		ok = h2_texture_source_read(p.tag_index, p.offset, p.size, p.buffer);
		cache_file_request_finish(p.request, ok);
	}
}

void h2_texture_source_report(void)
{
	if (h2_texture_source.count)
	{
		platform_log("h2 textures: textures.dat: %lu reads, %lu KB, %lu chunks inflated, %lu ms", h2_texture_source.reads,
			h2_texture_source.read_bytes / 1024, h2_texture_source.chunks_inflated, (unsigned long)(h2_texture_source.read_us / 1000));
		if (h2_texture_source.derived_made || h2_texture_source.derived_failed)
			platform_log("h2 textures: derived: %lu made in %lu ms, %lu read kept, %lu not made; %lu KB kept (%lu KB at most); "
				"the map opened %lu times; %lu reads parked for the game thread", h2_texture_source.derived_made, (unsigned long)(h2_texture_source.derived_us / 1000),
				h2_texture_source.derived_hits, h2_texture_source.derived_failed, h2_texture_source.kept_bytes / 1024,
				h2_texture_source.kept_peak / 1024, h2_texture_source.map_closes + (h2_texture_source.map != NULL),
				h2_texture_source.parked_total);
	}
}
