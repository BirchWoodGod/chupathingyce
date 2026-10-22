/*
H2_CACHE.C

A retail Xbox Halo 2 cache file read for the game (h2_cache.h).

The header (0x800 bytes, little endian): 'head' (stored "daeh"), version 8,
the file's length, the tag index's offset and size at 0x10/0x14, the tag
data's size and the resident size at 0x18/0x1C, the build at 0x120, the
cache's role at 0x140, the name at 0x198, the scenario's path at 0x1BC, the
tag names' count, data and offsets at 0x2C0/0x2C4/0x2CC, 'foot' at 0x7FC.
The index is read to H2_CACHE_BASE_ADDRESS; the tag data to the top of the
resident span (base + resident - tag data size), the bytes between being the
structure BSP's room. The index's first words: the groups, their count, the
tag entries, the scenario's and globals' handles, the tag count and 'tags'.
A tag entry is 16 bytes: group, salted handle, address, size. A structure
descriptor (the scenario's block at 0x210, 0x44 bytes each) gives the BSP
block's file offset, size and load address and the structure BSP and
lightmap tags; the block's own header has the structure BSP's address at +4,
the lightmap's at +8 and 'sbsp' at +0xC. A resource reference's top two
bits pick the file: 0 this map, 1 mainmenu.map, 2 shared.map,
3 single_player_shared.map; its low 30 bits are the offset.
(halo2-decomp: include/halo2/cache_layout.h, docs/CACHE-MAPS.md,
docs/TAGS-OBJECTS.md.)
*/

/* ---------- headers */

#include "h2_cache.h"
#include "../../third_party/zlib/zlib_prefixed.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the C library's allocator, not cseries.h's debug one, whose free takes
no NULL and which calloc is not: this file's memory is all its own) */
#undef malloc
#undef free
#undef realloc

/* (the game's callers' stacks are aligned to 4 bytes, as the Xbox's were;
this file's SSE moves want 16: every function realigns its own) */
#define H2_ALIGN __attribute__((force_align_arg_pointer))

/* ---------- constants */

enum
{
	H2_HEADER_SIGNATURE = 0x68656164, /* 'head' */
	H2_FOOTER_SIGNATURE = 0x666f6f74, /* 'foot' */
	H2_TAGS_SIGNATURE = 0x74616773,   /* 'tags' */
	H2_SBSP_SIGNATURE = 0x73627370,   /* 'sbsp' */
	H2_SCENARIO_STRUCTURES_OFFSET = 0x210,
	H2_SCENARIO_STRUCTURE_SIZE = 0x44,
	/* the most a map's index, tag data, names or BSP block may be (the
	largest retail map's are a fraction of these) */
	H2_MAXIMUM_INDEX_BYTES = 4 * 1024 * 1024,
	H2_MAXIMUM_TAG_DATA_BYTES = 64 * 1024 * 1024,
	H2_MAXIMUM_NAME_BYTES = 8 * 1024 * 1024,
	H2_MAXIMUM_BSP_BYTES = 64 * 1024 * 1024,
	H2_MAXIMUM_TAGS = 0x10000,
	H2_RESOURCE_FILES = 4,
	H2_MCC_CACHE_VERSION = 13,
	H2_MCC_HEADER_SIZE = 0x380,
	H2_MCC_CHUNK_SIZE = 0x40000,
	H2_MCC_MAXIMUM_BYTES = 256 * 1024 * 1024,
};

/* ---------- structures */

struct h2_cache
{
	char directory[H2_CACHE_NAME_SIZE];
	char name[32];
	char scenario[H2_CACHE_NAME_SIZE];
	FILE *files[H2_RESOURCE_FILES];
	unsigned long file_sizes[H2_RESOURCE_FILES];
	boolean file_tried[H2_RESOURCE_FILES];

	unsigned char *index;
	unsigned long index_size;
	unsigned char *tag_data;
	unsigned long tag_data_size;
	unsigned long tag_data_address;

	unsigned char *names;
	unsigned long names_size;
	unsigned long *name_offsets;

	long tag_count;
	unsigned long tags_address;
	unsigned long scenario_handle;

	unsigned char *bsp;
	unsigned long bsp_size;
	unsigned long bsp_address;

	/* (MCC's Halo 2: the map decompressed whole, its index and tags in it;
	the shared maps' tags, which this map's table lists without data;
	textures.dat, where the bitmaps' pixels are) */
	boolean mcc;
	unsigned char *whole;
	unsigned long whole_size;
	struct h2_cache *shared[H2_RESOURCE_FILES];
	boolean shared_tried[H2_RESOURCE_FILES];
	FILE *textures;
};

/* ---------- private code */

H2_ALIGN static unsigned long read_le32(
	unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

H2_ALIGN static boolean file_read_at(
	FILE *file,
	unsigned long offset,
	void *out,
	unsigned long size)
{
	return fseek(file, (long)offset, SEEK_SET) == 0 && fread(out, 1, size, file) == size;
}

H2_ALIGN static void why_set(
	char *why,
	long why_size,
	char const *text)
{
	if (why && why_size > 0)
	{
		strncpy(why, text, why_size - 1);
		why[why_size - 1] = 0;
	}
}

H2_ALIGN static FILE *resource_file(
	struct h2_cache *cache,
	unsigned long selector)
{
	static char const *const names[H2_RESOURCE_FILES] = { NULL, "mainmenu", "shared", "single_player_shared" };

	if (selector >= H2_RESOURCE_FILES)
		return NULL;
	if (!cache->files[selector] && !cache->file_tried[selector] && names[selector])
	{
		char path[H2_CACHE_NAME_SIZE + 64];

		cache->file_tried[selector] = TRUE;
		snprintf(path, sizeof(path), "%s%s.map", cache->directory, names[selector]);
		/* (a shared map is used only if it is one) */
		if (h2_cache_file_is_halo2(path))
		{
			cache->files[selector] = fopen(path, "rb");
			if (cache->files[selector] && fseek(cache->files[selector], 0, SEEK_END) == 0)
				cache->file_sizes[selector] = (unsigned long)ftell(cache->files[selector]);
		}
	}

	return cache->files[selector];
}

/* ---------- public code */

H2_ALIGN boolean h2_cache_file_is_halo2(
	char const *path)
{
	unsigned char header[8];
	FILE *file = fopen(path, "rb");
	boolean result = FALSE;

	if (file)
	{
		unsigned char more[0x100];

		result = fread(header, 1, sizeof(header), file) == sizeof(header) &&
			read_le32(header) == H2_HEADER_SIGNATURE &&
			(read_le32(header + 4) == H2_CACHE_VERSION ||
				/* (MCC's Halo 2, version 13: its scenario's path at 0xD0, as
				Halo 3's version 13 maps have theirs elsewhere) */
				(read_le32(header + 4) == H2_MCC_CACHE_VERSION &&
					fseek(file, 0xD0, SEEK_SET) == 0 && fread(more, 1, 10, file) == 10 &&
					!memcmp(more, "scenarios\\", 10)));
		fclose(file);
	}

	return result;
}

/* MCC's Halo 2 map (version 13): its header (0x380 bytes) as it is, then
its chunks - each a 2-byte zlib header and a raw deflate stream of 0x40000
bytes - listed (compressed size, offset) by the chunk table at +0x310,
their count at +0x314; decompressed, the index at +0x10, a tag at its
address less the mask at +0x2D0 plus the index's offset, the tag names'
count, data, size and offsets at +0x20..+0x2C, the name at +0xB0, the
scenario's path at +0xD0. (Read from the owner's MCC files; Assembly's
Blamite description of the format as a guide, no code of it.) */
H2_ALIGN static unsigned char *mcc_decompress(FILE *file, unsigned long file_size, unsigned long *size)
{
	unsigned char header[H2_MCC_HEADER_SIZE];
	unsigned long table, count, total, done, i;
	unsigned char *out = NULL, *chunk = NULL;

	*size = 0;
	if (!file_read_at(file, 0, header, sizeof(header)))
		return NULL;
	total = read_le32(header + 8);
	table = read_le32(header + 0x310);
	count = read_le32(header + 0x314);
	if (total < H2_MCC_HEADER_SIZE || total > H2_MCC_MAXIMUM_BYTES || table > file_size || count > file_size / 8 ||
		count * 8 > file_size - table)
	{
		return NULL;
	}
	out = malloc(total);
	chunk = malloc(H2_MCC_CHUNK_SIZE * 2);
	if (!out || !chunk)
		goto failed;
	memcpy(out, header, sizeof(header));
	done = H2_MCC_HEADER_SIZE;
	for (i = 0; i < count; i++)
	{
		unsigned char entry[8];
		unsigned long csize, offset;
		z_stream stream;
		int status;

		if (!file_read_at(file, table + 8 * i, entry, 8))
			goto failed;
		csize = read_le32(entry);
		offset = read_le32(entry + 4);
		if (csize < 2 || csize > H2_MCC_CHUNK_SIZE * 2 || offset > file_size || csize > file_size - offset ||
			!file_read_at(file, offset, chunk, csize))
		{
			goto failed;
		}
		memset(&stream, 0, sizeof(stream));
		if (inflateInit2(&stream, -15) != Z_OK)
			goto failed;
		stream.next_in = chunk + 2;
		stream.avail_in = (uInt)(csize - 2);
		stream.next_out = out + done;
		stream.avail_out = (uInt)(total - done);
		status = inflate(&stream, Z_FINISH);
		done += stream.total_out;
		inflateEnd(&stream);
		if (status != Z_STREAM_END && status != Z_BUF_ERROR)
			goto failed;
	}
	free(chunk);
	if (done != total)
	{
		free(out);
		return NULL;
	}
	*size = total;
	return out;

failed:
	free(chunk);
	free(out);
	return NULL;
}

H2_ALIGN static struct h2_cache *mcc_open(char const *maps_directory, char const *name, boolean shared_maps,
	char *why, long why_size);

H2_ALIGN static boolean mcc_load(struct h2_cache *cache, boolean shared_maps, char *why, long why_size)
{
	unsigned char *d;
	unsigned long n, index_offset, mask, name_count, name_data, name_bytes, name_offsets, tags, count, i;

	cache->mcc = TRUE;
	cache->whole = mcc_decompress(cache->files[0], cache->file_sizes[0], &cache->whole_size);
	if (!cache->whole)
	{
		why_set(why, why_size, "its compressed data cannot be read");
		return FALSE;
	}
	d = cache->whole;
	n = cache->whole_size;
	memcpy(cache->name, d + 0xB0, sizeof(cache->name) - 1);
	memcpy(cache->scenario, d + 0xD0, sizeof(cache->scenario) - 1);
	index_offset = read_le32(d + 0x10);
	mask = read_le32(d + 0x2D0);
	name_count = read_le32(d + 0x20);
	name_data = read_le32(d + 0x24);
	name_bytes = read_le32(d + 0x28);
	name_offsets = read_le32(d + 0x2C);
	if (index_offset > n || n - index_offset < 32 || name_count > H2_MAXIMUM_TAGS || name_data > n ||
		name_bytes > n - name_data || name_offsets > n || name_count * 4 > n - name_offsets)
	{
		why_set(why, why_size, "its header's sizes are not the file's");
		return FALSE;
	}
	cache->index = d + index_offset;
	cache->index_size = n - index_offset;
	cache->tag_data = d;
	cache->tag_data_size = n;
	cache->tag_data_address = mask - index_offset;
	cache->names = malloc(name_bytes + 1);
	cache->name_offsets = malloc((name_count ? name_count : 1) * sizeof(unsigned long));
	if (!cache->names || !cache->name_offsets)
	{
		why_set(why, why_size, "out of memory");
		return FALSE;
	}
	memcpy(cache->names, d + name_data, name_bytes);
	cache->names[name_bytes] = 0;
	cache->names_size = name_bytes;
	for (i = 0; i < name_count; i++)
		cache->name_offsets[i] = read_le32(d + name_offsets + 4 * i);
	tags = read_le32(cache->index + 8);
	cache->scenario_handle = read_le32(cache->index + 12);
	count = read_le32(cache->index + 0x18);
	if (read_le32(cache->index + 0x1C) != H2_TAGS_SIGNATURE || count > H2_MAXIMUM_TAGS || count != name_count ||
		tags > cache->index_size || count * 16 > cache->index_size - tags)
	{
		why_set(why, why_size, "its tag index is damaged");
		return FALSE;
	}
	cache->tag_count = (long)count;
	cache->tags_address = H2_CACHE_BASE_ADDRESS + tags;
	/* the shared map's tags (those this one lists without data) */
	if (shared_maps)
	{
		cache->shared[2] = mcc_open(cache->directory, "shared", FALSE, NULL, 0);
		cache->shared_tried[2] = TRUE;
	}
	{
		char path[H2_CACHE_NAME_SIZE + 64];

		snprintf(path, sizeof(path), "%stextures.dat", cache->directory);
		cache->textures = fopen(path, "rb");
	}

	return TRUE;
}

H2_ALIGN static struct h2_cache *mcc_open(char const *maps_directory, char const *name, boolean shared_maps,
	char *why, long why_size)
{
	struct h2_cache *cache = calloc(1, sizeof(*cache));
	char path[H2_CACHE_NAME_SIZE + 64];

	if (!cache)
		return NULL;
	snprintf(cache->directory, sizeof(cache->directory), "%s", maps_directory);
	snprintf(path, sizeof(path), "%s%s.map", maps_directory, name);
	cache->files[0] = fopen(path, "rb");
	cache->file_tried[0] = TRUE;
	if (!cache->files[0] || fseek(cache->files[0], 0, SEEK_END) != 0)
	{
		h2_cache_close(cache);
		return NULL;
	}
	cache->file_sizes[0] = (unsigned long)ftell(cache->files[0]);
	if (!mcc_load(cache, shared_maps, why, why_size))
	{
		h2_cache_close(cache);
		return NULL;
	}

	return cache;
}

H2_ALIGN struct h2_cache *h2_cache_open(
	char const *maps_directory,
	char const *name,
	char *why,
	long why_size)
{
	struct h2_cache *cache = calloc(1, sizeof(*cache));
	unsigned char header[H2_CACHE_HEADER_SIZE];
	char path[H2_CACHE_NAME_SIZE + 64];
	unsigned long index_offset, tag_data_size, resident, name_count, name_data, name_bytes, name_offsets;
	unsigned long groups, tags, count;
	long i;

	if (!cache)
	{
		why_set(why, why_size, "out of memory");
		return NULL;
	}
	snprintf(cache->directory, sizeof(cache->directory), "%s", maps_directory);
	snprintf(path, sizeof(path), "%s%s.map", maps_directory, name);
	cache->files[0] = fopen(path, "rb");
	cache->file_tried[0] = TRUE;
	if (!cache->files[0] || fseek(cache->files[0], 0, SEEK_END) != 0)
	{
		why_set(why, why_size, "the map file cannot be opened");
		goto failed;
	}
	cache->file_sizes[0] = (unsigned long)ftell(cache->files[0]);
	if (file_read_at(cache->files[0], 0, header, 8) && read_le32(header) == H2_HEADER_SIGNATURE &&
		read_le32(header + 4) == H2_MCC_CACHE_VERSION)
	{
		if (!mcc_load(cache, TRUE, why, why_size))
			goto failed;
		if (h2_cache_scenario_tag(cache) == NONE)
		{
			why_set(why, why_size, "it names no scenario");
			goto failed;
		}
		return cache;
	}
	if (!file_read_at(cache->files[0], 0, header, sizeof(header)) ||
		read_le32(header) != H2_HEADER_SIGNATURE || read_le32(header + 4) != H2_CACHE_VERSION ||
		read_le32(header + 0x7FC) != H2_FOOTER_SIGNATURE)
	{
		why_set(why, why_size, "not a Halo 2 Xbox map");
		goto failed;
	}
	memcpy(cache->name, header + 0x198, sizeof(cache->name) - 1);
	memcpy(cache->scenario, header + 0x1BC, sizeof(cache->scenario) - 1);
	index_offset = read_le32(header + 0x10);
	cache->index_size = read_le32(header + 0x14);
	tag_data_size = read_le32(header + 0x18);
	resident = read_le32(header + 0x1C);
	name_count = read_le32(header + 0x2C0);
	name_data = read_le32(header + 0x2C4);
	name_bytes = read_le32(header + 0x2C8);
	name_offsets = read_le32(header + 0x2CC);
	if (cache->index_size < 32 || cache->index_size > H2_MAXIMUM_INDEX_BYTES ||
		tag_data_size > H2_MAXIMUM_TAG_DATA_BYTES || resident < cache->index_size + tag_data_size ||
		index_offset > cache->file_sizes[0] ||
		cache->index_size + tag_data_size > cache->file_sizes[0] - index_offset ||
		name_bytes > H2_MAXIMUM_NAME_BYTES || name_count > H2_MAXIMUM_TAGS ||
		name_data > cache->file_sizes[0] || name_bytes > cache->file_sizes[0] - name_data ||
		name_offsets > cache->file_sizes[0] || name_count * 4 > cache->file_sizes[0] - name_offsets)
	{
		why_set(why, why_size, "its header's sizes are not the file's");
		goto failed;
	}

	/* the index and the tag data, where their addresses say */
	cache->index = malloc(cache->index_size);
	cache->tag_data_size = tag_data_size;
	cache->tag_data = malloc(tag_data_size ? tag_data_size : 1);
	cache->tag_data_address = H2_CACHE_BASE_ADDRESS + resident - tag_data_size;
	cache->names_size = name_bytes;
	cache->names = malloc(name_bytes + 1);
	cache->name_offsets = malloc((name_count ? name_count : 1) * sizeof(unsigned long));
	if (!cache->index || !cache->tag_data || !cache->names || !cache->name_offsets)
	{
		why_set(why, why_size, "out of memory");
		goto failed;
	}
	if (!file_read_at(cache->files[0], index_offset, cache->index, cache->index_size) ||
		!file_read_at(cache->files[0], index_offset + cache->index_size, cache->tag_data, tag_data_size) ||
		!file_read_at(cache->files[0], name_data, cache->names, name_bytes))
	{
		why_set(why, why_size, "the map file could not be read");
		goto failed;
	}
	cache->names[name_bytes] = 0;
	for (i = 0; i < (long)name_count; i++)
	{
		unsigned char word[4];

		if (!file_read_at(cache->files[0], name_offsets + 4 * i, word, 4))
		{
			why_set(why, why_size, "the map file could not be read");
			goto failed;
		}
		cache->name_offsets[i] = read_le32(word);
	}

	groups = read_le32(cache->index);
	(void)groups;
	tags = read_le32(cache->index + 8);
	cache->scenario_handle = read_le32(cache->index + 12);
	count = read_le32(cache->index + 0x18);
	if (read_le32(cache->index + 0x1C) != H2_TAGS_SIGNATURE || count > H2_MAXIMUM_TAGS || count != name_count ||
		tags < H2_CACHE_BASE_ADDRESS || tags - H2_CACHE_BASE_ADDRESS > cache->index_size ||
		count * 16 > cache->index_size - (tags - H2_CACHE_BASE_ADDRESS))
	{
		why_set(why, why_size, "its tag index is damaged");
		goto failed;
	}
	cache->tag_count = (long)count;
	cache->tags_address = tags;
	if (h2_cache_scenario_tag(cache) == NONE)
	{
		why_set(why, why_size, "it names no scenario");
		goto failed;
	}

	return cache;

failed:
	h2_cache_close(cache);
	return NULL;
}

H2_ALIGN void h2_cache_close(
	struct h2_cache *cache)
{
	short i;

	if (!cache)
		return;
	for (i = 0; i < H2_RESOURCE_FILES; i++)
	{
		if (cache->files[i])
			fclose(cache->files[i]);
	}
	if (cache->whole)
		free(cache->whole);
	else
	{
		free(cache->index);
		free(cache->tag_data);
	}
	for (i = 0; i < H2_RESOURCE_FILES; i++)
	{
		if (cache->shared[i])
			h2_cache_close(cache->shared[i]);
	}
	if (cache->textures)
		fclose(cache->textures);
	free(cache->names);
	free(cache->name_offsets);
	free(cache->bsp);
	free(cache);
}

H2_ALIGN char const *h2_cache_name(
	struct h2_cache const *cache)
{
	return cache->name;
}

H2_ALIGN char const *h2_cache_scenario_path(
	struct h2_cache const *cache)
{
	return cache->scenario;
}

H2_ALIGN long h2_cache_tag_count(
	struct h2_cache const *cache)
{
	return cache->tag_count;
}

H2_ALIGN boolean h2_cache_tag_get(
	struct h2_cache const *cache,
	long index,
	struct h2_cache_tag *tag)
{
	unsigned char const *entry;

	if (index < 0 || index >= cache->tag_count)
		return FALSE;
	entry = cache->index + (cache->tags_address - H2_CACHE_BASE_ADDRESS) + 16 * index;
	tag->group_tag = read_le32(entry);
	tag->handle = read_le32(entry + 4);
	tag->address = read_le32(entry + 8);
	tag->size = read_le32(entry + 12);
	/* (MCC: a tag listed here and kept in a shared map: the shared map's
	entry for it, the same index and handle) */
	if (cache->mcc && !tag->address)
	{
		short k;

		for (k = 0; k < H2_RESOURCE_FILES; k++)
		{
			struct h2_cache_tag shared;

			if (cache->shared[k] && h2_cache_tag_get(cache->shared[k], index, &shared) &&
				shared.handle == tag->handle && shared.address)
			{
				*tag = shared;
				break;
			}
		}
	}

	return TRUE;
}

H2_ALIGN char const *h2_cache_tag_name(
	struct h2_cache const *cache,
	long index)
{
	if (index < 0 || index >= cache->tag_count || cache->name_offsets[index] >= cache->names_size)
		return "";

	return (char const *)cache->names + cache->name_offsets[index];
}

H2_ALIGN long h2_cache_tag_from_handle(
	struct h2_cache const *cache,
	unsigned long handle)
{
	struct h2_cache_tag tag;
	long index = (long)(handle & 0xFFFF);

	if (handle == 0xFFFFFFFFUL || !h2_cache_tag_get(cache, index, &tag) || tag.handle != handle)
		return NONE;

	return index;
}

H2_ALIGN long h2_cache_scenario_tag(
	struct h2_cache const *cache)
{
	return h2_cache_tag_from_handle(cache, cache->scenario_handle);
}

H2_ALIGN void const *h2_cache_at(
	struct h2_cache const *cache,
	unsigned long address,
	unsigned long size)
{
	if (cache->bsp && address >= cache->bsp_address && address - cache->bsp_address <= cache->bsp_size &&
		size <= cache->bsp_size - (address - cache->bsp_address))
	{
		return cache->bsp + (address - cache->bsp_address);
	}
	/* (MCC's base, its mask less the index's offset, may be below zero -
the shared map's mask is 0: the difference taken modulo 2^32) */
	if ((cache->mcc || address >= cache->tag_data_address) && address - cache->tag_data_address <= cache->tag_data_size &&
		size <= cache->tag_data_size - (address - cache->tag_data_address))
	{
		return cache->tag_data + (address - cache->tag_data_address);
	}
	if (address >= H2_CACHE_BASE_ADDRESS && address - H2_CACHE_BASE_ADDRESS <= cache->index_size &&
		size <= cache->index_size - (address - H2_CACHE_BASE_ADDRESS))
	{
		return cache->index + (address - H2_CACHE_BASE_ADDRESS);
	}
	/* (MCC: a shared map's tag, at its addresses) */
	if (cache->mcc)
	{
		short i;

		for (i = 0; i < H2_RESOURCE_FILES; i++)
		{
			if (cache->shared[i])
			{
				void const *p = h2_cache_at(cache->shared[i], address, size);

				if (p)
					return p;
			}
		}
	}

	return NULL;
}

H2_ALIGN unsigned long h2_cache_read32(
	struct h2_cache const *cache,
	unsigned long address)
{
	unsigned char const *p = h2_cache_at(cache, address, 4);

	return p ? read_le32(p) : 0;
}

H2_ALIGN boolean h2_cache_block(
	struct h2_cache const *cache,
	unsigned long address,
	unsigned long element_size,
	long *count,
	unsigned long *elements)
{
	unsigned char const *p = h2_cache_at(cache, address, 8);
	long n;

	*count = 0;
	*elements = 0;
	if (!p)
		return FALSE;
	n = (long)read_le32(p);
	*elements = read_le32(p + 4);
	if (n < 0 || n > 0x1000000 || (n && !h2_cache_at(cache, *elements, (unsigned long)n * element_size)))
	{
		*elements = 0;
		return FALSE;
	}
	*count = n;

	return TRUE;
}

H2_ALIGN long h2_cache_reference(
	struct h2_cache const *cache,
	unsigned long address)
{
	unsigned char const *p = h2_cache_at(cache, address, 8);

	return p ? h2_cache_tag_from_handle(cache, read_le32(p + 4)) : NONE;
}

H2_ALIGN long h2_cache_structure_count(
	struct h2_cache const *cache)
{
	struct h2_cache_tag scenario;
	long count;
	unsigned long elements;

	if (!h2_cache_tag_get(cache, h2_cache_scenario_tag(cache), &scenario) ||
		!h2_cache_block(cache, scenario.address + H2_SCENARIO_STRUCTURES_OFFSET, H2_SCENARIO_STRUCTURE_SIZE,
			&count, &elements))
	{
		return 0;
	}

	return count;
}

H2_ALIGN boolean h2_cache_structure_load(
	struct h2_cache *cache,
	long index,
	unsigned long *structure_bsp,
	unsigned long *lightmap,
	char *why,
	long why_size)
{
	struct h2_cache_tag scenario;
	long count;
	unsigned long elements;
	unsigned char const *descriptor;
	unsigned long offset, size, address;

	free(cache->bsp);
	cache->bsp = NULL;
	cache->bsp_size = 0;
	if (!h2_cache_tag_get(cache, h2_cache_scenario_tag(cache), &scenario) ||
		!h2_cache_block(cache, scenario.address + H2_SCENARIO_STRUCTURES_OFFSET, H2_SCENARIO_STRUCTURE_SIZE,
			&count, &elements) ||
		index < 0 || index >= count)
	{
		why_set(why, why_size, "the scenario has no such structure BSP");
		return FALSE;
	}
	descriptor = h2_cache_at(cache, elements + H2_SCENARIO_STRUCTURE_SIZE * index, H2_SCENARIO_STRUCTURE_SIZE);
	/* (MCC: the structure BSP and its lightmap are tags as any, where their
	references say) */
	if (cache->mcc)
	{
		struct h2_cache_tag bsp, lightmap_tag;

		if (!h2_cache_tag_get(cache, h2_cache_reference(cache, elements + H2_SCENARIO_STRUCTURE_SIZE * index + 0x10), &bsp) ||
			!h2_cache_at(cache, bsp.address, 0x23C))
		{
			why_set(why, why_size, "its structure BSP is not there");
			return FALSE;
		}
		*structure_bsp = bsp.address;
		*lightmap = h2_cache_tag_get(cache, h2_cache_reference(cache, elements + H2_SCENARIO_STRUCTURE_SIZE * index + 0x18),
			&lightmap_tag) && h2_cache_at(cache, lightmap_tag.address, 0x104) ? lightmap_tag.address : 0;
		return TRUE;
	}
	offset = read_le32(descriptor);
	size = read_le32(descriptor + 4);
	address = read_le32(descriptor + 8);
	if (size < 16 || size > H2_MAXIMUM_BSP_BYTES || offset > cache->file_sizes[0] ||
		size > cache->file_sizes[0] - offset)
	{
		why_set(why, why_size, "its structure BSP's range is not in the file");
		return FALSE;
	}
	cache->bsp = malloc(size);
	if (!cache->bsp)
	{
		why_set(why, why_size, "out of memory");
		return FALSE;
	}
	if (!file_read_at(cache->files[0], offset, cache->bsp, size) ||
		read_le32(cache->bsp + 12) != H2_SBSP_SIGNATURE)
	{
		free(cache->bsp);
		cache->bsp = NULL;
		why_set(why, why_size, "its structure BSP could not be read");
		return FALSE;
	}
	cache->bsp_size = size;
	cache->bsp_address = address;
	*structure_bsp = read_le32(cache->bsp + 4);
	*lightmap = read_le32(cache->bsp + 8);
	if (!h2_cache_at(cache, *structure_bsp, 0x23C))
	{
		why_set(why, why_size, "its structure BSP's header is damaged");
		return FALSE;
	}
	if (*lightmap && !h2_cache_at(cache, *lightmap, 0x104))
		*lightmap = 0;

	return TRUE;
}

H2_ALIGN boolean h2_cache_resource_read(
	struct h2_cache *cache,
	unsigned long reference,
	void *out,
	unsigned long size)
{
	unsigned long selector = (reference >> 30) & 3;
	unsigned long offset = reference & 0x3FFFFFFFUL;
	FILE *file;

	if (reference == 0xFFFFFFFFUL)
		return FALSE;
	/* (MCC: in the map decompressed, or a shared map's) */
	if (cache->mcc)
	{
		struct h2_cache *source = selector == 0 ? cache : cache->shared[selector];

		if (selector && !source && !cache->shared_tried[selector] && selector >= 2)
		{
			cache->shared_tried[selector] = TRUE;
			source = cache->shared[selector] = mcc_open(cache->directory,
				selector == 2 ? "shared" : "single_player_shared", FALSE, NULL, 0);
		}
		if (!source || !source->whole || offset > source->whole_size || size > source->whole_size - offset)
			return FALSE;
		memcpy(out, source->whole + offset, size);
		return TRUE;
	}
	file = resource_file(cache, selector);
	if (!file || offset > cache->file_sizes[selector] || size > cache->file_sizes[selector] - offset)
		return FALSE;

	return file_read_at(file, offset, out, size);
}

H2_ALIGN boolean h2_cache_is_mcc(
	struct h2_cache const *cache)
{
	return cache->mcc;
}

H2_ALIGN void *h2_cache_texture_read(
	struct h2_cache *cache,
	unsigned long reference,
	unsigned long size,
	unsigned long *out_size)
{
	unsigned char *out;

	*out_size = 0;
	if (!cache->mcc)
	{
		out = malloc(size ? size : 1);
		if (!out || !h2_cache_resource_read(cache, reference, out, size))
		{
			free(out);
			return NULL;
		}
		*out_size = size;
		return out;
	}
	/* (MCC: textures.dat, an entry of size bytes at the reference: its
	chunk count, each chunk's size, then the chunks: a zlib stream each, or
	- its size negative - that many bytes stored as they are) */
	{
		unsigned char *entry;
		unsigned long chunks, i, at, done = 0, sum = 0, capacity = 0;
		int status = Z_OK;

		if (!cache->textures || reference == 0xFFFFFFFFUL || size < 8 || size > 64 * 1024 * 1024)
			return NULL;
		entry = malloc(size);
		if (!entry || !file_read_at(cache->textures, reference, entry, size))
		{
			free(entry);
			return NULL;
		}
		chunks = read_le32(entry);
		for (i = 0; chunks && chunks < 4096 && 4 + 4 * chunks <= size && i < chunks; i++)
		{
			long csize = (long)read_le32(entry + 4 + 4 * i);

			sum += (unsigned long)(csize < 0 ? -csize : csize);
		}
		if (!chunks || chunks >= 4096 || 4 + 4 * chunks > size || sum != size - 4 * (chunks + 1))
		{
			free(entry);
			return NULL;
		}
		out = NULL;
		at = 4 + 4 * chunks;
		for (i = 0; i < chunks; i++)
		{
			long csize = (long)read_le32(entry + 4 + 4 * i);
			z_stream stream;

			if (csize < 0)
			{
				unsigned long n = (unsigned long)-csize;
				unsigned char *grown = realloc(out, done + n);

				if (!grown)
					break;
				out = grown;
				capacity = done + n;
				memcpy(out + done, entry + at, n);
				done += n;
				at += n;
				continue;
			}
			memset(&stream, 0, sizeof(stream));
			if (inflateInit(&stream) != Z_OK)
				break;
			stream.next_in = entry + at;
			stream.avail_in = (uInt)csize;
			do
			{
				if (done == capacity)
				{
					unsigned long grown_capacity = capacity ? capacity * 2 : 0x10000;
					unsigned char *grown = realloc(out, grown_capacity);

					if (!grown)
					{
						status = Z_MEM_ERROR;
						break;
					}
					out = grown;
					capacity = grown_capacity;
				}
				stream.next_out = out + done;
				stream.avail_out = (uInt)(capacity - done);
				status = inflate(&stream, Z_NO_FLUSH);
				done = capacity - stream.avail_out;
			} while (status == Z_OK);
			inflateEnd(&stream);
			if (status != Z_STREAM_END)
				break;
			at += (unsigned long)csize;
		}
		free(entry);
		if (i < chunks || !done)
		{
			free(out);
			return NULL;
		}
		*out_size = done;
		return out;
	}
}

H2_ALIGN short h2_cache_address_source(
	struct h2_cache const *cache,
	unsigned long address)
{
	short i;

	if (!cache->mcc || address - cache->tag_data_address < cache->tag_data_size)
		return 0;
	for (i = 1; i < H2_RESOURCE_FILES; i++)
	{
		if (cache->shared[i] && address - cache->shared[i]->tag_data_address < cache->shared[i]->tag_data_size)
			return i;
	}
	return 0;
}
