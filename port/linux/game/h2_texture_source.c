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
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

void platform_log(const char *format, ...);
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
	unsigned long reference, bytes;   /* (a textures.dat copy) the entry in textures.dat */
	unsigned long skip;               /* (the same) the bytes of it passed over */
};

static struct
{
	FILE *file;                       /* textures.dat */
	struct dat_entry *entries;
	long count;
	unsigned long reads, read_bytes, chunks_inflated, failures;
	unsigned long long read_us;
	pthread_mutex_t lock;
} h2_texture_source = { NULL, NULL, 0, 0, 0, 0, 0, 0, PTHREAD_MUTEX_INITIALIZER };

static int entry_compare(void const *a, void const *b);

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

void h2_texture_source_unloaded(void)
{
	pthread_mutex_lock(&h2_texture_source.lock);
	if (h2_texture_source.file)
		fclose(h2_texture_source.file);
	h2_texture_source.file = NULL;
	/* (the engine's free, debug_memory.c: not of NULL) */
	if (h2_texture_source.entries)
		free(h2_texture_source.entries);
	h2_texture_source.entries = NULL;
	h2_texture_source.count = 0;
	h2_texture_source.reads = h2_texture_source.read_bytes = h2_texture_source.chunks_inflated = h2_texture_source.failures = 0;
	h2_texture_source.read_us = 0;
	pthread_mutex_unlock(&h2_texture_source.lock);
}

void h2_texture_source_map_loaded(char const *map_name)
{
	char level_path[512], file_name[96], dat_path[512];
	unsigned char header[0x800];
	unsigned char *table = NULL;
	FILE *level;
	unsigned long offset, count, bytes, i, pixel_bytes = 0, dat_count = 0;

	h2_texture_source_unloaded();
	if (!map_name)
		return;
	snprintf(file_name, sizeof(file_name), "%s.map", map_name);
	h2_level_folder_file(file_name, level_path, (long)sizeof(level_path));
	level = fopen(level_path, "rb");
	if (!level)
		return;
	if (fread(header, 1, sizeof(header), level) != sizeof(header) || read_u32(header + 0x700) != 0x68326C76UL /* 'h2lv' */ ||
		read_u32(header + H2_TEXTURE_SOURCE_HEADER) != H2_TEXTURE_SOURCE_SIGNATURE)
	{
		fclose(level);
		return;
	}
	offset = read_u32(header + H2_TEXTURE_SOURCE_HEADER_OFFSET);
	count = read_u32(header + H2_TEXTURE_SOURCE_HEADER_COUNT);
	bytes = read_u32(header + H2_TEXTURE_SOURCE_HEADER_BYTES);
	if (!count || count > 65535 || bytes < count * H2_TEXTURE_SOURCE_ENTRY_SIZE || (table = malloc(bytes)) == NULL ||
		!level_read_at(level, offset, table, bytes))
	{
		platform_log("h2 textures: %s: its textures.dat record (%lu entries at %lu) cannot be read", map_name, count, offset);
		if (table)
			free(table);
		fclose(level);
		return;
	}
	fclose(level);
	pthread_mutex_lock(&h2_texture_source.lock);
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
		pthread_mutex_unlock(&h2_texture_source.lock);
		h2_texture_source_unloaded();
		return;
	}
	pthread_mutex_unlock(&h2_texture_source.lock);
	platform_log("h2 textures: %s: %lu bitmaps (%lu KB of pixels) not in the level: %lu read from textures.dat as they are drawn",
		map_name, count, pixel_bytes / 1024, dat_count);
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
	unsigned char head[4 + 4 * MAXIMUM_CHUNKS];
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

int h2_texture_source_read(long tag_index, long offset, long size, void *buffer)
{
	int ok = FALSE;
	unsigned long long started = vita_host_time_us();

	pthread_mutex_lock(&h2_texture_source.lock);
	struct dat_entry const *e = h2_texture_source.count && size > 0 ? entry_at((unsigned long)offset) : NULL;

	if (e)
	{
		unsigned long chain = (unsigned long)offset - e->offset;

		/* (the read's sector rounding past the pixels: zero) */
		if (chain >= e->kept)
			memset(buffer, 0, (size_t)size), ok = TRUE;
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
	pthread_mutex_unlock(&h2_texture_source.lock);
	return ok;
}

void h2_texture_source_report(void)
{
	if (h2_texture_source.count)
		platform_log("h2 textures: textures.dat: %lu reads, %lu KB, %lu chunks inflated, %lu ms", h2_texture_source.reads,
			h2_texture_source.read_bytes / 1024, h2_texture_source.chunks_inflated, (unsigned long)(h2_texture_source.read_us / 1000));
}
