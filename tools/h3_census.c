/*
H3_CENSUS.C

What an MCC Halo 3 map would cost the Vita, read from the map itself
(port/linux/game/h3_cache.c, the game's reader; read only, no level made):
for each map named, a line of its sizes and a block of detail, and with
--timing the time to reach the deepest byte of the largest page it touches
from the page's start, and a page index (inflate checkpoints every
--span MB, zran's method) built and used on it.

Built by ninja linux as build/linux/h3_census (with the game's flags: it
calls h3_cache.c as the game does).

usage: h3_census [--timing] [--span MB] [--cap side] [--samples n] maps_folder/ name...

What it measures, per map:
- the tag section: each tag's bytes (the gap to the next tag's address; the
  tag index past the last), summed by group: the groups a direct level reads
  (scnr sbsp Lbsp mode coll phmo jmad weap proj vehi bipd eqip effe prt3 bitm
  snd! rm**), the resource gestalt (zone, play), the PC's shader programs
  (pixl vtsh glps glvs rmt2 rmop ...: none of them read by this engine), the
  rest; and the bytes of the tags the level's zone set marks as wanted;
- the zone tag's zone sets: their blocks at 0x7C (the global one: always
  loaded) to 0xE8 (the level's: the union of the others), each element's
  resource bit vectors at 0 (required) and 0x24 (optional: on the 360,
  loaded as streaming allows) and tag vectors at 0x54 and 0x60 (the layout
  read from the data: the 0xE8 element's vectors hold every other's);
- the resources of the level's zone set: their owner tag's group, their
  type (the zone tag's types at 4, 0x1C each, the name a string id at
  0x18), their segments (play's at 0x3C: required and optional page and
  offset) and each segment's bytes (the gap to the next segment's offset in
  its page; a bitmap's sizes from its control at 0 and 0x14, a geometry's
  vertex and index buffers from its control's root at 0x18 and 0x24, as
  h3_level.c reads them);
- the pages: those it touches, in this map or in shared.map, compressed or
  stored, their bytes, the largest, and how deep into each the level's
  segments go (what one pass at load inflates).
*/

#include "h3_cache.h"
#include "zlib_prefixed.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

#undef malloc
#undef free
#undef realloc
#undef calloc

/* ---------- constants */

enum
{
	PAGE_SIZE_PLAY = 0x58,
	SEGMENT_SIZE = 0x10,
	RESOURCE_SIZE = 0x40,
	WINDOW = 32768,
	CHUNK = 65536,
	MAXIMUM_GROUPS = 256,
	MAXIMUM_FILES = 8,
	BITMAP_CAPS = 7,
	BITMAP_FROM = 4,
	TOP_COUNT = 8,
};

static unsigned long const bitmap_caps[BITMAP_CAPS] = { 0x10000, 1024, 512, 256, 128, 64, 32 };
static char const *bitmap_from_names[BITMAP_FROM] = { "levels", "characters", "objects", "rest" };

enum
{
	KIND_BITMAP_REQUIRED,
	KIND_BITMAP_OPTIONAL,
	KIND_GEOMETRY_BSP,       /* Lbsp's render geometry */
	KIND_GEOMETRY_MODEL,     /* mode's */
	KIND_GEOMETRY_OTHER,     /* pmdf, decorators' ... */
	KIND_ANIMATION,
	KIND_SOUND,
	KIND_BSP_TAG,            /* sbsp's: collision, pathfinding */
	KIND_OTHER,              /* rm**, prt3 ...: type 2 (the PC's shader data) and the rest */
	KIND_COUNT
};

static char const *kind_names[KIND_COUNT] =
{
	"bitmap required", "bitmap optional", "geometry Lbsp", "geometry mode", "geometry other",
	"animation", "sound", "sbsp resources", "other",
};

/* ---------- structures */

struct file_info
{
	FILE *file;
	unsigned long resource_offset;
	unsigned long resource_size;
	char name[64];
};

struct page_info
{
	short shared;              /* NONE: this map */
	unsigned long offset;      /* in its file's resource section */
	unsigned long compressed;
	unsigned long size;
	boolean touched;
	unsigned long deepest;     /* the end of the deepest segment wanted */
	unsigned long deepest_required; /* of a required page's segment */
	unsigned long vita_deepest;   /* of a segment the Vita's selection wants */
	unsigned long long vita_wanted;
	unsigned long long wanted; /* the bytes of segments wanted */
	unsigned long long streamed; /* of them, optional ones */
	long segments;
};

struct segment
{
	long page;
	unsigned long offset;
	unsigned long size;        /* gap */
	long resource;
	int optional;
	boolean vita;              /* the Vita's selection wants it */
	unsigned long bytes;       /* exact where the control says */
};

struct group_sum
{
	unsigned long group;
	unsigned long long bytes;
	unsigned long long wanted;
	long count;
};

struct map_census
{
	char name[64];
	unsigned long file_size, tag_section, resource_section;
	long tag_count, resource_count, resources_level, resources_required, resources_optional;
	long zone_set_counts[10];
	unsigned long long tag_bytes, tag_wanted_bytes, tag_level_groups, tag_shader_groups, tag_gestalt, tag_other;
	unsigned long long kind_bytes[KIND_COUNT], kind_required[KIND_COUNT];
	long kind_count[KIND_COUNT];
	unsigned long long global_required_bytes;
	long pages_touched, pages_shared, pages_stored;
	unsigned long long page_compressed, page_inflated, page_deepest, page_wanted;
	unsigned long long shared_inflated, shared_deepest;
	long largest_page;
	unsigned long largest_size, largest_deepest, largest_compressed;
	int largest_shared;
	unsigned long long bitmap_pixels_top;
	long bitmaps, bitmaps_optional;
	unsigned long long geometry_vertex, geometry_index;
	unsigned long long streamed_stored, streamed_compressed;
	long checkpoints_targeted;
	unsigned long long page_deepest_required;
	/* the bitmaps at each cap (full, 1024, 512, 256, 64 a side) by where
	they are from (levels\, objects\characters\, objects\ else, the rest) */
	unsigned long long bitmap_cap[BITMAP_CAPS][BITMAP_FROM];
	long bitmap_images, bitmap_images_over_1024;
	/* the largest geometry resources */
	struct top_resource { unsigned long bytes; long tag; } top[TOP_COUNT];
	unsigned long long tag_index_bytes, tag_unattributed;
	unsigned long long armour_geometry[3], armour_bitmaps[3][BITMAP_CAPS];
	/* the Vita's selection (classic armour, bitmaps to vita_cap a side, no
	sounds: they are in the FSB banks): its pages, the bytes it inflates in
	one pass at load to each page's deepest byte it wants (and the
	compressed bytes read for that, in proportion), with a page index the
	bytes from the checkpoints before its segments, its wanted bytes */
	long vita_pages, vita_pages_shared;
	unsigned long long vita_deepest, vita_read, vita_indexed, vita_wanted;
	unsigned long long vita_deepest_map, vita_read_map, vita_wanted_map;
	long vita_largest_page;
	unsigned long long bsp_declaration[32];   /* the Lbsp's vertex bytes by declaration */
	double vita_pass_seconds[2];   /* the map's pages, shared.map's */
	unsigned long vita_largest_deepest, vita_largest_size;
	long armour_permutations[3];
	struct group_sum groups[MAXIMUM_GROUPS];
	long group_count;
};

/* ---------- globals */

/* the Vita's segments in shared.map, of every map (by their page's
offset in its resource section and theirs in the page), to find what the
maps share */
struct shared_note
{
	unsigned long page;
	unsigned long offset;
	unsigned long bytes;
	unsigned long end;
	long map;
	unsigned long group;
};

static struct shared_note *shared_notes;
static long shared_note_count, shared_note_room, map_number;

static void shared_note(unsigned long page, unsigned long offset, unsigned long bytes, unsigned long end, unsigned long group)
{
	if (shared_note_count == shared_note_room)
	{
		long room = shared_note_room ? 2 * shared_note_room : 65536;
		struct shared_note *grown = realloc(shared_notes, room * sizeof(*grown));

		if (!grown)
			return;
		shared_notes = grown;
		shared_note_room = room;
	}
	shared_notes[shared_note_count].page = page;
	shared_notes[shared_note_count].offset = offset;
	shared_notes[shared_note_count].bytes = bytes;
	shared_notes[shared_note_count].end = end;
	shared_notes[shared_note_count].map = map_number;
	shared_notes[shared_note_count].group = group;
	shared_note_count++;
}

static int shared_note_compare(void const *a, void const *b)
{
	struct shared_note const *x = a, *y = b;

	if (x->page != y->page)
		return x->page < y->page ? -1 : 1;
	if (x->offset != y->offset)
		return x->offset < y->offset ? -1 : 1;
	return x->map < y->map ? -1 : x->map > y->map;
}

static char const *maps_folder;
static unsigned long timed_shared_page = 0xFFFFFFFFUL;
static unsigned long vita_cap = 512;
static double span_mb = 4.0;
static long samples = 16;

/* ---------- private code */

static unsigned long le32(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

/* (the game's flags hide POSIX's clock: declared as glibc has it on i686) */
struct census_time
{
	long tv_sec;
	long tv_nsec;
};
extern int clock_gettime(int clock, struct census_time *t);

static double now(void)
{
	struct census_time t;

	clock_gettime(1 /* CLOCK_MONOTONIC */, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}

static double mb(unsigned long long bytes)
{
	return bytes / 1048576.0;
}

static void group_text(unsigned long group, char *text)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		char c = (char)(group >> (24 - 8 * i));
		text[i] = c >= 32 && c < 127 ? c : '?';
	}
	text[4] = 0;
}

/* the groups a direct level reads (STATE.md, h3_level.c) */
static boolean group_is_level(unsigned long group)
{
	static unsigned long const groups[] = { 'scnr', 'sbsp', 'Lbsp', 'mode', 'coll', 'phmo', 'jmad', 'weap', 'proj',
		'vehi', 'bipd', 'eqip', 'effe', 'prt3', 'bitm', 'snd!' };
	unsigned int i;

	for (i = 0; i < sizeof(groups) / sizeof(*groups); i++)
	{
		if (groups[i] == group)
			return TRUE;
	}
	return (group >> 16) == ('r' << 8 | 'm') && group != 'rmt2' && group != 'rmop';
}

/* the PC's shader programs and their templates (this engine draws with its own) */
static boolean group_is_shader(unsigned long group)
{
	return group == 'pixl' || group == 'vtsh' || group == 'glps' || group == 'glvs' || group == 'rmt2' ||
		group == 'rmop';
}

/* a map's file and its resource section */
static boolean file_info_open(struct file_info *f, char const *name)
{
	char path[512];
	unsigned char header[0x600];

	memset(f, 0, sizeof(*f));
	snprintf(f->name, sizeof(f->name), "%s", name);
	snprintf(path, sizeof(path), "%s%s", maps_folder, name);
	f->file = fopen(path, "rb");
	if (!f->file || fread(header, 1, sizeof(header), f->file) != sizeof(header))
		return FALSE;
	f->resource_offset = (le32(header + 0x4DC + 8) + le32(header + 0x4CC + 4)) & 0xFFFFFFFFUL;
	f->resource_size = le32(header + 0x4E0 + 8);
	return TRUE;
}

static int segment_compare(void const *a, void const *b)
{
	struct segment const *x = a, *y = b;

	if (x->page != y->page)
		return x->page < y->page ? -1 : 1;
	if (x->offset != y->offset)
		return x->offset < y->offset ? -1 : 1;
	return 0;
}

static int address_compare(void const *a, void const *b)
{
	unsigned long x = ((unsigned long const *)a)[0], y = ((unsigned long const *)b)[0];

	return x < y ? -1 : x > y;
}

/* a bit vector (a block of words) at address: its bits in out (count bits) */
static long bits_read(struct h3_cache *cache, unsigned long address, unsigned char *out, long count)
{
	long words, i, set = 0;
	unsigned long at;

	memset(out, 0, (size_t)count);
	if (!h3_cache_block(cache, address, 4, &words, &at))
		return 0;
	for (i = 0; i < words && 32 * i < count; i++)
	{
		unsigned long w = h3_cache_read32(cache, at + 4 * i);
		long b;

		for (b = 0; b < 32 && 32 * i + b < count; b++)
		{
			if (w >> b & 1)
			{
				out[32 * i + b] = 1;
				set++;
			}
		}
	}
	return set;
}

/* a mip level's bytes (h3_level.c's mip_bytes, V8U8 beside; any other
format a byte a texel: only ratios of these are used) */
static unsigned long mip_bytes(unsigned short format, unsigned long w, unsigned long h)
{
	if (w < 1)
		w = 1;
	if (h < 1)
		h = 1;
	switch (format)
	{
		case 14: case 31: case 35: case 36: case 37: case 38:
			return ((w + 3) / 4) * ((h + 3) / 4) * 8;
		case 15: case 16: case 33:
			return ((w + 3) / 4) * ((h + 3) / 4) * 16;
		case 10: case 11: return w * h * 4;
		case 3: case 6: case 8: case 9: case 22: return w * h * 2;
	}
	return w * h;
}

/* a mip chain's bytes from the first level not more than cap a side */
static unsigned long long chain_bytes(unsigned short format, unsigned long w, unsigned long h, long levels, unsigned long cap)
{
	unsigned long long sum = 0;
	long level;

	for (level = 0; level < levels; level++)
	{
		unsigned long lw = w >> level, lh = h >> level;

		if ((lw > cap || lh > cap) && level + 1 < levels)
			continue;
		sum += mip_bytes(format, lw, lh);
	}
	return sum;
}

static int prefix_is(char const *name, char const *prefix)
{
	while (*prefix)
	{
		char a = *name++, b = *prefix++;

		if (a >= 'A' && a <= 'Z')
			a = (char)(a - 'A' + 'a');
		if (a != b)
			return 0;
	}
	return 1;
}

/* a bitmap tag's bytes at each cap (all its images): FALSE if none */
static boolean bitmap_tag_bytes(struct h3_cache *cache, long t, unsigned long long *out, long *images_out, long *over_1024)
{
	struct h3_cache_tag tag;
	long images, resources, k, cap;
	unsigned long image_at, resource_at;
	boolean any = FALSE;

	for (cap = 0; cap < BITMAP_CAPS; cap++)
		out[cap] = 0;
	if (!h3_cache_tag_get(cache, t, &tag) || tag.group_tag != 'bitm' ||
		!h3_cache_block(cache, tag.address + 0x60, 0x30, &images, &image_at) ||
		!h3_cache_block(cache, tag.address + 0x8C, 8, &resources, &resource_at))
	{
		return FALSE;
	}
	for (k = 0; k < images && k < resources; k++)
	{
		unsigned char image[0x30];
		long index = (long)(h3_cache_read32(cache, resource_at + 8 * k) & 0xFFFF);
		struct h3_resource r;
		unsigned long long exact, full;
		unsigned long w, h;
		long levels;
		unsigned short format;

		if (!h3_cache_read(cache, image_at + 0x30 * k, 0x30, image) || !h3_cache_resource_get(cache, index, &r))
			continue;
		exact = (unsigned long long)h3_resource_read32(&r, 0) + h3_resource_read32(&r, 0x14);
		h3_resource_free(&r);
		w = (unsigned long)(image[4] | image[5] << 8);
		h = (unsigned long)(image[6] | image[7] << 8);
		format = (unsigned short)(image[0xC] | image[0xD] << 8);
		levels = 1 + image[0x14];
		full = chain_bytes(format, w, h, levels, 0x10000);
		if (!full || !exact)
			continue;
		any = TRUE;
		if (images_out)
			(*images_out)++;
		if (over_1024 && (w > 1024 || h > 1024))
			(*over_1024)++;
		for (cap = 0; cap < BITMAP_CAPS; cap++)
			out[cap] += (unsigned long long)((double)exact * chain_bytes(format, w, h, levels, bitmap_caps[cap]) / full);
	}
	return any;
}

/* a bitmap's resource's page's (its optional page's or its required
page's) bytes of levels not more than cap a side: the optional page holds
the top levels, as many as its bytes make (h3_level.c's count), the
required one the rest; scaled to the page's exact bytes. (No image of the
tag with that resource: the segment's bytes) */
static unsigned long bitmap_segment_capped(struct h3_cache *cache, long t, long resource, int optional_page, unsigned long cap,
	unsigned long segment_bytes)
{
	struct h3_cache_tag tag;
	long images, resources, k;
	unsigned long image_at, resource_at;

	if (!h3_cache_tag_get(cache, t, &tag) || !h3_cache_block(cache, tag.address + 0x60, 0x30, &images, &image_at) ||
		!h3_cache_block(cache, tag.address + 0x8C, 8, &resources, &resource_at))
	{
		return segment_bytes;
	}
	for (k = 0; k < images && k < resources; k++)
	{
		unsigned char image[0x30];
		struct h3_resource r;
		unsigned long w, h, sizes[2], bytes = 0;
		unsigned long long all = 0, kept = 0;
		long levels, level, optional_levels;
		unsigned short format;

		if ((long)(h3_cache_read32(cache, resource_at + 8 * k) & 0xFFFF) != resource ||
			!h3_cache_read(cache, image_at + 0x30 * k, 0x30, image) || !h3_cache_resource_get(cache, resource, &r))
		{
			continue;
		}
		sizes[0] = h3_resource_read32(&r, 0);
		sizes[1] = h3_resource_read32(&r, 0x14);
		h3_resource_free(&r);
		w = (unsigned long)(image[4] | image[5] << 8);
		h = (unsigned long)(image[6] | image[7] << 8);
		format = (unsigned short)(image[0xC] | image[0xD] << 8);
		levels = 1 + image[0x14];
		for (optional_levels = 0; optional_levels < levels && bytes < sizes[1]; optional_levels++)
			bytes += mip_bytes(format, w >> optional_levels, h >> optional_levels);
		for (level = optional_page ? 0 : optional_levels; level < (optional_page ? optional_levels : levels); level++)
		{
			unsigned long n = mip_bytes(format, w >> level, h >> level);

			all += n;
			if ((w >> level) <= cap && (h >> level) <= cap)
				kept += n;
		}
		if (!all)
			return 0;
		return (unsigned long)((double)sizes[optional_page ? 1 : 0] * kept / all);
	}
	return segment_bytes;
}

/* the level's bitmaps at each cap: each image of each bitmap tag whose
resource is the level's, its bytes (the control's required and optional
sizes) scaled by its chain's from the cap over its whole chain */
static void bitmaps_capped(struct h3_cache *cache, struct map_census *c, unsigned char const *required,
	unsigned char const *optional)
{
	long t;

	for (t = 0; t < c->tag_count; t++)
	{
		struct h3_cache_tag tag;
		long resources, cap;
		unsigned long resource_at;
		unsigned long long bytes[BITMAP_CAPS];
		char const *name;
		int from;
		long index;

		if (!h3_cache_tag_get(cache, t, &tag) || tag.group_tag != 'bitm' ||
			!h3_cache_block(cache, tag.address + 0x8C, 8, &resources, &resource_at) || resources < 1)
		{
			continue;
		}
		/* (the level's: its first image's resource in the level's zone set) */
		index = (long)(h3_cache_read32(cache, resource_at) & 0xFFFF);
		if (index >= c->resource_count || (!required[index] && !optional[index]) ||
			!bitmap_tag_bytes(cache, t, bytes, &c->bitmap_images, &c->bitmap_images_over_1024))
		{
			continue;
		}
		name = h3_cache_tag_name(cache, t);
		from = prefix_is(name, "levels\\") ? 0 : prefix_is(name, "objects\\characters\\") ? 1 :
			prefix_is(name, "objects\\") ? 2 : 3;
		for (cap = 0; cap < BITMAP_CAPS; cap++)
			c->bitmap_cap[cap][from] += bytes[cap];
		if (getenv("H3_CENSUS_BITMAPS"))
			printf("  bitmap %s %s full %llu 1024 %llu 512 %llu 256 %llu 128 %llu 64 %llu 32 %llu\n", bitmap_from_names[from], name,
				bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6]);
	}
}

/* ---------- the armour: what the multiplayer characters' models cost by
the permutations worn (h3_spartan.c's layout: regions at 0xC, 0x10 each,
permutations at 4, 0x18 each: name, first mesh at 4, count at 6; materials
at 0x48, 0x24 each, the render method's datum at 0xC; meshes at 0x68, 0x4C
each: parts at 0 - 0x10 each, the material at 0 -, vertex buffers at 0x18
- eight -, the index buffer at 0x28; the resource at 0xE0) */

enum
{
	ARMOUR_BASE,      /* each region's "base" */
	ARMOUR_CLASSIC,   /* and classic Halo 3's choices (h3_spartan.c's list) */
	ARMOUR_ALL,       /* every permutation with a mesh */
	ARMOUR_SETS
};

struct armour_cost
{
	unsigned long long geometry[ARMOUR_SETS];
	unsigned long long bitmaps[ARMOUR_SETS][BITMAP_CAPS];
	long permutations[ARMOUR_SETS];
};

static boolean armour_classic(char const *name)
{
	static char const *const classic[] =
	{
		"mp_cqb", "mp_eod", "mp_eva", "mp_hayabusa", "mp_mark_v", "mp_odst", "mp_recon", "mp_rogue", "mp_scout", "mp_security",
		"mp_katana", "mp_bungie", "mp_blades", "mp_predator", "mp_raptor", "mp_scythe",
	};
	unsigned int i;

	for (i = 0; i < sizeof(classic) / sizeof(*classic); i++)
	{
		if (!strcmp(classic[i], name))
			return TRUE;
	}
	return FALSE;
}

/* a render method's bitmaps (its postprocess's textures: 0x28, 0x8C each,
textures at 0x10, 0x1C each, the bitmap's reference at 0) marked */
static void method_bitmaps_mark(struct h3_cache *cache, long method, unsigned char *marks, long tag_count)
{
	struct h3_cache_tag tag;
	long count, textures, k;
	unsigned long post, at;

	if (method == NONE || !h3_cache_tag_get(cache, method, &tag) ||
		!h3_cache_block(cache, tag.address + 0x28, 0x8C, &count, &post) || count < 1 ||
		!h3_cache_block(cache, post + 0x10, 0x1C, &textures, &at))
	{
		return;
	}
	for (k = 0; k < textures; k++)
	{
		long b = h3_cache_reference(cache, at + 0x1C * k);

		if (b != NONE && b < tag_count)
			marks[b] = 1;
	}
}

/* a model's armour's geometry counted, its bitmaps marked (in marks[set],
each tag_count bytes: summed once for every model) */
static void armour_cost_of(struct h3_cache *cache, long model, struct armour_cost *cost, unsigned char **marks)
{
	struct h3_cache_tag tag;
	struct h3_resource r;
	long region_count, mesh_count, material_count, i, j, set, tag_count = h3_cache_tag_count(cache);
	unsigned long regions, meshes, materials;
	unsigned char *bitmap_marks;
	unsigned char *buffer_marks = calloc(0x20000, 1);

	if (!buffer_marks || !h3_cache_tag_get(cache, model, &tag) ||
		!h3_cache_block(cache, tag.address + 0x0C, 0x10, &region_count, &regions) ||
		!h3_cache_block(cache, tag.address + 0x68, 0x4C, &mesh_count, &meshes) ||
		!h3_cache_block(cache, tag.address + 0x48, 0x24, &material_count, &materials) ||
		!h3_cache_resource_get(cache, (long)(h3_cache_read32(cache, tag.address + 0xE0) & 0xFFFF), &r))
	{
		free(buffer_marks);
		return;
	}
	for (set = 0; set < ARMOUR_SETS; set++)
	{
		bitmap_marks = marks[set];
		memset(buffer_marks, 0, 0x20000);
		for (i = 0; i < region_count; i++)
		{
			long permutation_count;
			unsigned long permutations;

			if (!h3_cache_block(cache, regions + 0x10 * i + 4, 0x18, &permutation_count, &permutations))
				continue;
			for (j = 0; j < permutation_count; j++)
			{
				unsigned char p[0x18];
				char const *name;
				short first, count, m;

				if (!h3_cache_read(cache, permutations + 0x18 * j, 0x18, p))
					continue;
				name = h3_cache_string(cache, le32(p));
				first = (short)(p[4] | p[5] << 8);
				count = (short)(p[6] | p[7] << 8);
				if (first < 0 || !strcmp(name, "empty") || !strncmp(name, "legacy", 6))
					continue;
				if (!(set == ARMOUR_ALL || !strcmp(name, "base") || (set == ARMOUR_CLASSIC && armour_classic(name))))
					continue;
				cost->permutations[set]++;
				for (m = first; m < first + count && m < mesh_count; m++)
				{
					unsigned char mesh[0x4C];
					long part_count, k;
					unsigned long parts;

					if (!h3_cache_read(cache, meshes + 0x4C * m, 0x4C, mesh))
						continue;
					/* (its buffers: eight vertex buffers' indices, then the index buffer's) */
					for (k = 0; k < 9; k++)
					{
						short b = (short)(k < 8 ? mesh[0x18 + 2 * k] | mesh[0x19 + 2 * k] << 8 : mesh[0x28] | mesh[0x29] << 8);
						unsigned long kind, at, d;
						unsigned long list = k < 8 ? 0x18 : 0x24;

						if (b < 0 || buffer_marks[(k < 8 ? 0 : 0x10000) + (unsigned short)b])
							continue;
						buffer_marks[(k < 8 ? 0 : 0x10000) + (unsigned short)b] = 1;
						if ((unsigned long)b < h3_resource_read32(&r, r.root + list) &&
							h3_resource_pointer(&r, r.root + list + 4, &kind, &at) && kind == 2 &&
							h3_resource_pointer(&r, at + 12 * (unsigned long)b, &kind, &d) && kind == 2)
						{
							cost->geometry[set] += h3_resource_read32(&r, d + (k < 8 ? 8 : 4));
						}
					}
					if (!h3_cache_block(cache, meshes + 0x4C * m, 0x10, &part_count, &parts))
						continue;
					for (k = 0; k < part_count; k++)
					{
						short material = h3_cache_read16(cache, parts + 0x10 * k);

						if (material >= 0 && material < material_count)
							method_bitmaps_mark(cache, h3_cache_tag_from_datum(cache,
								h3_cache_read32(cache, materials + 0x24 * material + 0xC)), bitmap_marks, tag_count);
					}
				}
			}
		}
	}
	h3_resource_free(&r);
	free(buffer_marks);
}

/* the armour of every model of objects\\characters\\ (the third- and
first-person bodies, their gear) counted by the permutations worn; the
bitmaps of MCC's armour alone (worn by none of classic Halo 3's
permutations) marked in mcc_only */
static void armour_census(struct h3_cache *cache, struct map_census *c, unsigned char *mcc_only)
{
	struct h3_cache_tag tag;
	struct armour_cost armour;
	int set, cap;
	long model, t;
	unsigned char *marks[ARMOUR_SETS];

	memset(&armour, 0, sizeof(armour));
	for (set = 0; set < ARMOUR_SETS; set++)
		marks[set] = calloc(c->tag_count + 1, 1);
	for (model = 0; marks[0] && marks[1] && marks[2] && model < c->tag_count; model++)
	{
		if (h3_cache_tag_get(cache, model, &tag) && tag.group_tag == 'mode' &&
			prefix_is(h3_cache_tag_name(cache, model), "objects\\characters\\"))
		{
			armour_cost_of(cache, model, &armour, marks);
		}
	}
	for (t = 0; marks[1] && marks[2] && t < c->tag_count; t++)
		mcc_only[t] = marks[2][t] && !marks[1][t];
	for (set = 0; set < ARMOUR_SETS; set++)
	{
		for (t = 0; marks[set] && t < c->tag_count; t++)
		{
			unsigned long long bytes[BITMAP_CAPS];

			if (marks[set][t] && bitmap_tag_bytes(cache, t, bytes, NULL, NULL))
			{
				for (cap = 0; cap < BITMAP_CAPS; cap++)
					armour.bitmaps[set][cap] += bytes[cap];
			}
		}
		free(marks[set]);
	}
	for (set = 0; set < ARMOUR_SETS; set++)
	{
		c->armour_geometry[set] = armour.geometry[set];
		for (cap = 0; cap < BITMAP_CAPS; cap++)
			c->armour_bitmaps[set][cap] = armour.bitmaps[set][cap];
		c->armour_permutations[set] = armour.permutations[set];
	}
}

/* ---------- the page index (inflate checkpoints, zran's method) */

struct checkpoint
{
	unsigned long out;          /* the uncompressed offset */
	unsigned long in;           /* the compressed offset of the first whole byte */
	int bits;                   /* the bits of the byte before it still to read */
	unsigned char *window;      /* the 32 KB before out */
};

struct page_index
{
	long count;
	struct checkpoint *points;
	unsigned long long bytes;
};

/* the page at offset (compressed bytes compressed, size inflated) of file
indexed: a checkpoint at the first block boundary past each span bytes;
the deepest byte reached is to (the whole page if 0) */
static boolean page_index_build(FILE *file, unsigned long offset, unsigned long compressed, unsigned long to,
	unsigned long span, struct page_index *index)
{
	z_stream stream;
	unsigned char *in = malloc(CHUNK), *window = malloc(WINDOW);
	unsigned long read = 0, total_out = 0, last = 0;
	int status = Z_OK;
	boolean ok = TRUE;

	memset(index, 0, sizeof(*index));
	memset(&stream, 0, sizeof(stream));
	if (!in || !window || inflateInit2(&stream, -15) != Z_OK || fseek(file, (long)offset, SEEK_SET))
		ok = FALSE;
	stream.avail_out = 0;
	while (ok && status != Z_STREAM_END && (!to || total_out < to))
	{
		if (!stream.avail_in)
		{
			unsigned long n = compressed - read < CHUNK ? compressed - read : CHUNK;

			if (!n || fread(in, 1, n, file) != n)
			{
				ok = FALSE;
				break;
			}
			read += n;
			stream.next_in = in;
			stream.avail_in = (uInt)n;
		}
		if (!stream.avail_out)
		{
			stream.next_out = window;
			stream.avail_out = WINDOW;
		}
		{
			unsigned long before = stream.avail_out;

			status = inflate(&stream, Z_BLOCK);
			total_out += before - stream.avail_out;
		}
		if (status != Z_OK && status != Z_STREAM_END && status != Z_BUF_ERROR)
		{
			ok = FALSE;
			break;
		}
		/* at the end of a block (not the last), past the span: a checkpoint */
		if ((stream.data_type & 128) && !(stream.data_type & 64) && (total_out == 0 || total_out - last >= span))
		{
			struct checkpoint *grown = realloc(index->points, (index->count + 1) * sizeof(*grown));
			struct checkpoint *p;
			unsigned long have = WINDOW - stream.avail_out;

			if (!grown)
			{
				ok = FALSE;
				break;
			}
			index->points = grown;
			p = &index->points[index->count++];
			p->out = total_out;
			p->in = read - stream.avail_in;
			p->bits = stream.data_type & 7;
			p->window = malloc(WINDOW);
			if (!p->window)
			{
				ok = FALSE;
				break;
			}
			/* the window ring: the oldest bytes after the newest */
			if (have < WINDOW)
				memcpy(p->window, window + have, WINDOW - have);
			memcpy(p->window + (WINDOW - have), window, have);
			index->bytes += WINDOW + sizeof(*p);
			last = total_out;
		}
	}
	inflateEnd(&stream);
	free(in);
	free(window);
	return ok;
}

static void page_index_free(struct page_index *index)
{
	long i;

	for (i = 0; i < index->count; i++)
		free(index->points[i].window);
	free(index->points);
	memset(index, 0, sizeof(*index));
}

/* size bytes at at (uncompressed) of the indexed page read to out from the
nearest checkpoint before it (none: the start); the bytes inflated to *work */
static boolean page_index_read(FILE *file, unsigned long offset, unsigned long compressed, struct page_index const *index,
	unsigned long at, unsigned long size, unsigned char *out, unsigned long *work)
{
	z_stream stream;
	unsigned char *in = malloc(CHUNK), *discard = malloc(CHUNK);
	struct checkpoint const *p = NULL;
	unsigned long read, position, skip;
	long lo = 0, hi = index->count - 1;
	int status = Z_OK;
	boolean ok = TRUE;

	while (lo <= hi)
	{
		long mid = (lo + hi) / 2;

		if (index->points[mid].out <= at)
		{
			p = &index->points[mid];
			lo = mid + 1;
		}
		else
			hi = mid - 1;
	}
	memset(&stream, 0, sizeof(stream));
	if (!in || !discard || inflateInit2(&stream, -15) != Z_OK)
	{
		free(in);
		free(discard);
		return FALSE;
	}
	read = p ? p->in : 0;
	position = p ? p->out : 0;
	if (p && p->bits)
	{
		unsigned char byte;

		if (fseek(file, (long)(offset + read - 1), SEEK_SET) || fread(&byte, 1, 1, file) != 1)
			ok = FALSE;
		else
			inflatePrime(&stream, p->bits, byte >> (8 - p->bits));
	}
	else if (fseek(file, (long)(offset + read), SEEK_SET))
		ok = FALSE;
	if (ok && p)
		inflateSetDictionary(&stream, p->window, position < WINDOW ? position : WINDOW);
	skip = at - position;
	*work = 0;
	while (ok && size && status != Z_STREAM_END)
	{
		if (!stream.avail_in)
		{
			unsigned long n = compressed - read < CHUNK ? compressed - read : CHUNK;

			if (!n || fread(in, 1, n, file) != n)
			{
				ok = FALSE;
				break;
			}
			read += n;
			stream.next_in = in;
			stream.avail_in = (uInt)n;
		}
		if (skip)
		{
			unsigned long n = skip < CHUNK ? skip : CHUNK;

			stream.next_out = discard;
			stream.avail_out = (uInt)n;
			status = inflate(&stream, Z_NO_FLUSH);
			skip -= n - stream.avail_out;
			*work += n - stream.avail_out;
		}
		else
		{
			unsigned long n = size < CHUNK ? size : CHUNK;

			stream.next_out = out;
			stream.avail_out = (uInt)n;
			status = inflate(&stream, Z_NO_FLUSH);
			out += n - stream.avail_out;
			size -= n - stream.avail_out;
			*work += n - stream.avail_out;
		}
		if (status != Z_OK && status != Z_STREAM_END && status != Z_BUF_ERROR)
			ok = FALSE;
	}
	inflateEnd(&stream);
	free(in);
	free(discard);
	return ok && !size;
}

/* ---------- the census */

static struct group_sum *group_find(struct map_census *c, unsigned long group)
{
	long i;

	for (i = 0; i < c->group_count; i++)
	{
		if (c->groups[i].group == group)
			return &c->groups[i];
	}
	if (c->group_count >= MAXIMUM_GROUPS)
		return NULL;
	c->groups[c->group_count].group = group;
	return &c->groups[c->group_count++];
}

static int group_compare(void const *a, void const *b)
{
	struct group_sum const *x = a, *y = b;

	return x->bytes < y->bytes ? 1 : x->bytes > y->bytes ? -1 : 0;
}

/* the resource type's name (the zone tag's types: 0x1C each, the name's
string id at 0x18) */
static char const *type_name(struct h3_cache *cache, unsigned long zone, long type)
{
	long count;
	unsigned long types;

	if (!h3_cache_block(cache, zone + 4, 0x1C, &count, &types) || type < 0 || type >= count)
		return "?";
	return h3_cache_string(cache, h3_cache_read32(cache, types + 0x1C * type + 0x18));
}

static boolean census_map(char const *name, struct map_census *c, boolean timing, FILE *detail)
{
	char why[256];
	struct h3_cache *cache = h3_cache_open(maps_folder, name, why, sizeof(why));
	struct h3_cache_tag tag;
	long i, zone, play, page_count, segment_count = 0, location_count, shared_count;
	unsigned long pages, locations, resources, shared, zone_address, play_address, level_set;
	unsigned long *addresses = NULL;
	struct page_info *page = NULL;
	struct segment *segments = NULL;
	unsigned char *required = NULL, *optional = NULL, *tags_wanted = NULL, *global = NULL, *mcc_only = NULL;
	struct file_info files[MAXIMUM_FILES + 1];
	char path[512];
	unsigned long long virtual_base = 0;
	unsigned long index_address = 0;

	memset(c, 0, sizeof(*c));
	memset(files, 0, sizeof(files));
	snprintf(c->name, sizeof(c->name), "%s", name);
	if (!cache)
	{
		fprintf(stderr, "%s: %s\n", name, why);
		return FALSE;
	}
	snprintf(path, sizeof(path), "%s.map", name);
	if (!file_info_open(&files[0], path))
	{
		fprintf(stderr, "%s: its file\n", name);
		h3_cache_close(cache);
		return FALSE;
	}
	fseek(files[0].file, 0, SEEK_END);
	c->file_size = (unsigned long)ftell(files[0].file);
	{
		unsigned char header[0x600];

		fseek(files[0].file, 0, SEEK_SET);
		if (fread(header, 1, sizeof(header), files[0].file) == sizeof(header))
		{
			c->tag_section = le32(header + 0x4E0 + 16);
			c->resource_section = le32(header + 0x4E0 + 8);
			virtual_base = (unsigned long long)le32(header + 0x2E0) | (unsigned long long)le32(header + 0x2E4) << 32;
			index_address = (unsigned long)(((unsigned long long)le32(header + 0x2E8) |
				(unsigned long long)le32(header + 0x2EC) << 32) - virtual_base);
		}
	}
	c->tag_count = h3_cache_tag_count(cache);
	zone = h3_cache_find_tag(cache, 'zone', NULL);
	play = h3_cache_find_tag(cache, 'play', NULL);
	if (zone == NONE || play == NONE || !h3_cache_tag_get(cache, zone, &tag))
		goto failed;
	zone_address = tag.address;
	h3_cache_tag_get(cache, play, &tag);
	play_address = tag.address;

	/* the zone sets: the blocks at 0x7C to 0xE8 (12 bytes each) */
	for (i = 0; i < 10; i++)
	{
		unsigned long at;

		h3_cache_block(cache, zone_address + 0x7C + 12 * i, 4, &c->zone_set_counts[i], &at);
	}
	if (!h3_cache_block(cache, zone_address + 0x64, RESOURCE_SIZE, &c->resource_count, &resources) ||
		!h3_cache_block(cache, zone_address + 0xE8, 4, &i, &level_set) || i < 1)
	{
		goto failed;
	}
	required = calloc(c->resource_count + 1, 1);
	optional = calloc(c->resource_count + 1, 1);
	global = calloc(c->resource_count + 1, 1);
	tags_wanted = calloc(c->tag_count + 1, 1);
	if (!required || !optional || !global || !tags_wanted)
		goto failed;
	c->resources_required = bits_read(cache, level_set + 0, required, c->resource_count);
	c->resources_optional = bits_read(cache, level_set + 0x24, optional, c->resource_count);
	{
		unsigned long g;
		long n;

		if (h3_cache_block(cache, zone_address + 0x7C, 4, &n, &g) && n > 0)
			bits_read(cache, g, global, c->resource_count);
	}
	{
		unsigned char *optional_tags = calloc(c->tag_count + 1, 1);
		long k;

		bits_read(cache, level_set + 0x54, tags_wanted, c->tag_count);
		if (optional_tags)
		{
			bits_read(cache, level_set + 0x60, optional_tags, c->tag_count);
			for (k = 0; k < c->tag_count; k++)
				tags_wanted[k] |= optional_tags[k];
			free(optional_tags);
		}
	}

	/* the tags' bytes: the gap to the next address or to the next of the
	section's other things (the tag index - its header, groups and tags -,
	the zone tag's resource controls), whose bytes are no tag's */
	addresses = malloc((c->tag_count + 8) * 2 * sizeof(unsigned long));
	if (!addresses)
		goto failed;
	{
		long n = 0, k;
		unsigned long marks[6];
		unsigned char const *ih = h3_cache_at(cache, index_address, 0x20);

		marks[0] = index_address;
		marks[1] = index_address + 0x20;
		marks[2] = ih ? (unsigned long)((((unsigned long long)le32(ih + 8)) | (unsigned long long)le32(ih + 12) << 32) - virtual_base) : 0;
		marks[3] = ih ? (unsigned long)((((unsigned long long)le32(ih + 0x18)) | (unsigned long long)le32(ih + 0x1C) << 32) - virtual_base) : 0;
		marks[4] = (unsigned long)(((unsigned long long)h3_cache_read32(cache, zone_address + 0x154) << 2) - virtual_base);
		marks[5] = marks[4] + h3_cache_read32(cache, zone_address + 0x148);
		for (k = 0; k < 6; k++)
		{
			if (marks[k] && marks[k] < c->tag_section)
			{
				addresses[2 * n] = marks[k];
				addresses[2 * n + 1] = 0xFFFFFFFFUL;
				n++;
			}
		}

		for (i = 0; i < c->tag_count; i++)
		{
			if (h3_cache_tag_get(cache, i, &tag))
			{
				addresses[2 * n] = tag.address;
				addresses[2 * n + 1] = (unsigned long)i;
				n++;
			}
		}
		qsort(addresses, (size_t)n, 2 * sizeof(unsigned long), address_compare);
		for (i = 0; i < n; i++)
		{
			unsigned long end = i + 1 < n ? addresses[2 * (i + 1)] : c->tag_section;
			unsigned long bytes = end - addresses[2 * i];
			long index = (long)addresses[2 * i + 1];
			struct group_sum *g;

			if (addresses[2 * i + 1] == 0xFFFFFFFFUL)
			{
				c->tag_index_bytes += bytes;
				continue;
			}
			h3_cache_tag_get(cache, index, &tag);
			g = group_find(c, tag.group_tag);
			if (g)
			{
				g->bytes += bytes;
				g->count++;
				if (tags_wanted[index])
					g->wanted += bytes;
			}
			c->tag_bytes += bytes;
			if (tags_wanted[index])
				c->tag_wanted_bytes += bytes;
			if (group_is_level(tag.group_tag))
				c->tag_level_groups += bytes;
			else if (group_is_shader(tag.group_tag))
				c->tag_shader_groups += bytes;
			else if (tag.group_tag == 'zone' || tag.group_tag == 'play')
				c->tag_gestalt += bytes;
			else
				c->tag_other += bytes;
		}
	}

	/* the pages and the files they are in */
	if (!h3_cache_block(cache, play_address + 0x18, PAGE_SIZE_PLAY, &page_count, &pages) ||
		!h3_cache_block(cache, play_address + 0x3C, SEGMENT_SIZE, &location_count, &locations) ||
		!h3_cache_block(cache, play_address + 0x0C, 0x108, &shared_count, &shared))
	{
		goto failed;
	}
	page = calloc(page_count + 1, sizeof(*page));
	segments = calloc(2 * c->resource_count + 1, sizeof(*segments));
	if (!page || !segments)
		goto failed;
	for (i = 0; i < page_count; i++)
	{
		unsigned char const *p = h3_cache_at(cache, pages + PAGE_SIZE_PLAY * i, PAGE_SIZE_PLAY);

		if (!p)
			goto failed;
		page[i].shared = (short)(p[4] | p[5] << 8);
		page[i].offset = le32(p + 8);
		page[i].compressed = le32(p + 0xC);
		page[i].size = le32(p + 0x10);
	}
	for (i = 0; i < shared_count && i < MAXIMUM_FILES; i++)
	{
		char const *p = h3_cache_at(cache, shared + 0x108 * i, 0x100);
		char text[0x101];
		char const *base;

		if (!p)
			continue;
		memcpy(text, p, 0x100);
		text[0x100] = 0;
		base = strrchr(text, '\\');
		base = base ? base + 1 : text;
		if (!strstr(base, ".."))
			file_info_open(&files[1 + i], base);
	}

	/* the level's resources: their segments */
	for (i = 0; i < c->resource_count; i++)
	{
		unsigned char e[RESOURCE_SIZE];
		short location;
		int k;

		if (!required[i] && !optional[i])
			continue;
		c->resources_level++;
		if (!h3_cache_read(cache, resources + RESOURCE_SIZE * i, RESOURCE_SIZE, e))
			continue;
		location = (short)(e[0x22] | e[0x23] << 8);
		if (location < 0 || location >= location_count)
			continue;
		for (k = 0; k < 2; k++)
		{
			unsigned char const *l = h3_cache_at(cache, locations + SEGMENT_SIZE * location, SEGMENT_SIZE);
			short pg = l ? (short)(l[2 * k] | l[2 * k + 1] << 8) : NONE;

			if (pg < 0 || pg >= page_count)
				continue;
			segments[segment_count].page = pg;
			segments[segment_count].offset = le32(l + 4 + 4 * k);
			segments[segment_count].resource = i;
			segments[segment_count].optional = k;
			segment_count++;
		}
	}
	/* (each segment's bytes: the gap to the next of every resource's in
	its page, not only the level's: so every segment of every resource) */
	{
		struct segment *all = calloc(2 * c->resource_count + 1, sizeof(*all));
		long all_count = 0, k;

		if (!all)
			goto failed;
		for (i = 0; i < location_count; i++)
		{
			unsigned char const *l = h3_cache_at(cache, locations + SEGMENT_SIZE * i, SEGMENT_SIZE);

			for (k = 0; l && k < 2; k++)
			{
				short pg = (short)(l[2 * k] | l[2 * k + 1] << 8);

				if (pg < 0 || pg >= page_count || all_count >= 2 * c->resource_count)
					continue;
				all[all_count].page = pg;
				all[all_count].offset = le32(l + 4 + 4 * k);
				all_count++;
			}
		}
		qsort(all, (size_t)all_count, sizeof(*all), segment_compare);
		for (i = 0; i < segment_count; i++)
		{
			struct segment *s = &segments[i];
			long lo = 0, hi = all_count;
			unsigned long end = page[s->page].size;

			/* the first of all past s's offset in its page */
			while (lo < hi)
			{
				long mid = (lo + hi) / 2;

				if (all[mid].page < s->page || (all[mid].page == s->page && all[mid].offset <= s->offset))
					lo = mid + 1;
				else
					hi = mid;
			}
			if (lo < all_count && all[lo].page == s->page)
				end = all[lo].offset;
			s->size = end > s->offset ? end - s->offset : 0;
		}
		free(all);
	}

	mcc_only = calloc(c->tag_count + 1, 1);
	if (!mcc_only)
		goto failed;
	armour_census(cache, c, mcc_only);

	/* each segment counted: its kind, its page */
	for (i = 0; i < segment_count; i++)
	{
		struct segment *s = &segments[i];
		unsigned char e[RESOURCE_SIZE];
		long owner;
		unsigned long group = 0, bytes = s->size;
		int kind;
		struct page_info *p = &page[s->page];

		h3_cache_read(cache, resources + RESOURCE_SIZE * s->resource, RESOURCE_SIZE, e);
		owner = h3_cache_tag_from_datum(cache, le32(e + 0xC));
		if (owner != NONE && h3_cache_tag_get(cache, owner, &tag))
			group = tag.group_tag;
		switch (group)
		{
		case 'bitm':
			kind = s->optional ? KIND_BITMAP_OPTIONAL : KIND_BITMAP_REQUIRED;
			break;
		case 'Lbsp':
			kind = KIND_GEOMETRY_BSP;
			break;
		case 'mode':
			kind = KIND_GEOMETRY_MODEL;
			break;
		case 'jmad':
			kind = KIND_ANIMATION;
			break;
		case 'snd!':
			kind = KIND_SOUND;
			break;
		case 'sbsp':
			kind = KIND_BSP_TAG;
			break;
		default:
			kind = KIND_OTHER;
			if (!strcmp(type_name(cache, zone_address, e[0x12]), "render_geometry_api_resource_definition"))
				kind = KIND_GEOMETRY_OTHER;
			break;
		}
		/* the exact sizes the controls give */
		if (group == 'bitm' || kind == KIND_GEOMETRY_BSP || kind == KIND_GEOMETRY_MODEL || kind == KIND_GEOMETRY_OTHER)
		{
			struct h3_resource r;

			if (h3_cache_resource_get(cache, s->resource, &r))
			{
				if (group == 'bitm')
				{
					unsigned long exact = h3_resource_read32(&r, s->optional ? 0x14 : 0);

					if (exact && exact <= bytes)
						bytes = exact;
					if (!s->optional)
						c->bitmaps++;
					else
						c->bitmaps_optional++;
				}
				else if (!s->optional)
				{
					unsigned long kind_at, at, sum_v = 0, sum_i = 0;
					long n, j;

					n = (long)h3_resource_read32(&r, r.root + 0x18);
					if (n > 0 && n < 0x10000 && h3_resource_pointer(&r, r.root + 0x1C, &kind_at, &at) && kind_at == 2)
					{
						for (j = 0; j < n; j++)
						{
							unsigned long d;

							if (h3_resource_pointer(&r, at + 12 * j, &kind_at, &d) && kind_at == 2)
							{
								unsigned long declaration = h3_resource_read32(&r, d + 4) & 0xFFFF;

								sum_v += h3_resource_read32(&r, d + 8);
								if (kind == KIND_GEOMETRY_BSP)
									c->bsp_declaration[declaration < 32 ? declaration : 31] += h3_resource_read32(&r, d + 8);
							}
						}
					}
					n = (long)h3_resource_read32(&r, r.root + 0x24);
					if (n > 0 && n < 0x10000 && h3_resource_pointer(&r, r.root + 0x28, &kind_at, &at) && kind_at == 2)
					{
						for (j = 0; j < n; j++)
						{
							unsigned long d;

							if (h3_resource_pointer(&r, at + 12 * j, &kind_at, &d) && kind_at == 2)
								sum_i += h3_resource_read32(&r, d + 4);
						}
					}
					if (sum_v + sum_i && sum_v + sum_i <= bytes)
						bytes = sum_v + sum_i;
					c->geometry_vertex += sum_v;
					c->geometry_index += sum_i;
				}
				h3_resource_free(&r);
			}
		}
		s->bytes = group == 'bitm' ? bitmap_segment_capped(cache, owner, s->resource, s->optional, vita_cap, bytes) : bytes;
		s->vita = kind != KIND_SOUND && !(group == 'bitm' && mcc_only[owner]) && s->bytes;
		if (s->vita)
		{
			p->vita_wanted += s->bytes;
			if (p->shared >= 0)
				shared_note(p->offset, s->offset, s->bytes, s->offset + s->size, group);
			if (s->offset + s->size > p->vita_deepest)
				p->vita_deepest = s->offset + s->size;
		}
		c->kind_bytes[kind] += bytes;
		c->kind_count[kind]++;
		if (required[s->resource])
			c->kind_required[kind] += bytes;
		if (global[s->resource] && required[s->resource])
			c->global_required_bytes += bytes;
		p->touched = TRUE;
		p->segments++;
		p->wanted += bytes;
		if (optional[s->resource] || s->optional)
			p->streamed += bytes;
		if (s->offset + s->size > p->deepest)
			p->deepest = s->offset + s->size;
		if (!s->optional && s->offset + s->size > p->deepest_required)
			p->deepest_required = s->offset + s->size;
		if (kind == KIND_GEOMETRY_BSP || kind == KIND_GEOMETRY_MODEL || kind == KIND_GEOMETRY_OTHER || kind == KIND_ANIMATION)
		{
			int k, least = 0;

			for (k = 1; k < TOP_COUNT; k++)
			{
				if (c->top[k].bytes < c->top[least].bytes)
					least = k;
			}
			if (bytes > c->top[least].bytes)
			{
				c->top[least].bytes = bytes;
				c->top[least].tag = owner;
			}
		}
		if (detail && getenv("H3_CENSUS_SEGMENTS"))
		{
			char g[5];

			group_text(group, g);
			fprintf(detail, "  segment %s page %ld +%lu %lu gap %lu %s %s %s %s\n", g, s->page, s->offset, bytes, s->size,
				s->vita ? "vita" : "-",
				s->optional ? "optional-page" : "required-page", optional[s->resource] ? "optional-set" : "required-set",
				h3_cache_tag_name(cache, owner));
		}
	}

	bitmaps_capped(cache, c, required, optional);

	/* the pages touched */
	c->largest_page = NONE;
	for (i = 0; i < page_count; i++)
	{
		struct page_info *p = &page[i];

		if (!p->touched)
			continue;
		c->pages_touched++;
		if (p->shared >= 0)
		{
			c->pages_shared++;
			c->shared_inflated += p->size;
			c->shared_deepest += p->deepest;
		}
		if (p->compressed == p->size)
		{
			c->pages_stored++;
			c->streamed_stored += p->streamed;
		}
		else
			c->streamed_compressed += p->streamed;
		c->page_compressed += p->compressed;
		c->page_inflated += p->size;
		c->page_deepest += p->compressed == p->size ? 0 : p->deepest;
		c->page_deepest_required += p->compressed == p->size ? 0 : p->deepest_required;
		if (p->vita_deepest)
		{
			c->vita_pages++;
			if (p->shared >= 0)
				c->vita_pages_shared++;
			c->vita_wanted += p->vita_wanted;
			c->vita_deepest += p->compressed == p->size ? p->vita_wanted : p->vita_deepest;
			c->vita_read += p->compressed == p->size ? p->vita_wanted :
				(unsigned long long)((double)p->compressed * p->vita_deepest / p->size);
			if (p->shared < 0)
			{
				c->vita_wanted_map += p->vita_wanted;
				c->vita_deepest_map += p->compressed == p->size ? p->vita_wanted : p->vita_deepest;
				c->vita_read_map += p->compressed == p->size ? p->vita_wanted :
					(unsigned long long)((double)p->compressed * p->vita_deepest / p->size);
			}
			if (!c->vita_largest_deepest || p->vita_deepest > c->vita_largest_deepest)
			{
				c->vita_largest_page = i;
				c->vita_largest_deepest = p->vita_deepest;
				c->vita_largest_size = p->size;
			}
		}
		c->page_wanted += p->wanted;
		if (c->largest_page == NONE || p->size > c->largest_size)
		{
			c->largest_page = i;
			c->largest_size = p->size;
			c->largest_deepest = p->deepest;
			c->largest_compressed = p->compressed;
			c->largest_shared = p->shared;
		}
	}
	/* with a page index (a checkpoint every span): what the Vita's segments
	inflate, each from the checkpoint before it or from where the last
	stopped, whichever is nearer */
	{
		unsigned long span = (unsigned long)(span_mb * 1048576.0);

		qsort(segments, (size_t)segment_count, sizeof(*segments), segment_compare);
		for (i = 0; i < segment_count; )
		{
			long pg = segments[i].page;
			unsigned long position = 0;
			boolean started = FALSE;

			for (; i < segment_count && segments[i].page == pg; i++)
			{
				struct segment *s = &segments[i];
				unsigned long checkpoint = s->offset / span * span, end = s->offset + s->size;

				if (!s->vita)
					continue;
				if (page[pg].compressed == page[pg].size)
				{
					c->vita_indexed += s->bytes;
					continue;
				}
				if (started && position >= end)
					continue;  /* (inflated already) */
				c->vita_indexed += end - (started && position >= checkpoint ? position : checkpoint);
				position = end;
				started = TRUE;
			}
		}
	}

	/* the checkpoints a targeted index wants: one at most every span before
	the streamed (optional) segments of compressed pages */
	{
		unsigned long span = (unsigned long)(span_mb * 1048576.0);

		qsort(segments, (size_t)segment_count, sizeof(*segments), segment_compare);
		for (i = 0; i < segment_count; )
		{
			long pg = segments[i].page;
			unsigned long covered_to = 0;
			boolean any = FALSE;

			for (; i < segment_count && segments[i].page == pg; i++)
			{
				struct segment *s = &segments[i];

				if (page[pg].compressed == page[pg].size || !(s->optional || optional[s->resource]))
					continue;
				if (!any || s->offset >= covered_to)
				{
					c->checkpoints_targeted++;
					covered_to = s->offset + span;
					any = TRUE;
				}
			}
		}
	}

	if (detail)
	{
		long k;

		fprintf(detail, "map %s: file %.1f MB, tags %.1f MB (%ld), resources %.1f MB\n", name, mb(c->file_size),
			mb(c->tag_section), c->tag_count, mb(c->resource_section));
		fprintf(detail, "  zone sets (blocks 0x7C..0xE8):");
		for (k = 0; k < 10; k++)
			fprintf(detail, " %ld", c->zone_set_counts[k]);
		fprintf(detail, "; resources %ld, the level's %ld (required %ld, optional %ld)\n", c->resource_count,
			c->resources_level, c->resources_required, c->resources_optional);
		qsort(c->groups, (size_t)c->group_count, sizeof(*c->groups), group_compare);
		fprintf(detail, "  tag groups:");
		for (k = 0; k < c->group_count && k < 24; k++)
		{
			char g[5];

			group_text(c->groups[k].group, g);
			fprintf(detail, " %s %.2f(%ld)", g, mb(c->groups[k].bytes), c->groups[k].count);
		}
		fprintf(detail, "\n  kinds:");
		for (k = 0; k < KIND_COUNT; k++)
			fprintf(detail, " [%s %.1f MB, %ld, required %.1f]", kind_names[k], mb(c->kind_bytes[k]), c->kind_count[k],
				mb(c->kind_required[k]));
		fprintf(detail, "\n  pages: %ld touched (%ld in shared.map, %ld stored), %.1f MB compressed, %.1f MB inflated, "
			"%.1f MB wanted, %.1f MB to inflate to the deepest; largest %ld (%s) %.1f MB, deepest %.1f MB\n",
			c->pages_touched, c->pages_shared, c->pages_stored, mb(c->page_compressed), mb(c->page_inflated),
			mb(c->page_wanted), mb(c->page_deepest), c->largest_page, c->largest_shared >= 0 ? "shared" : "map",
			mb(c->largest_size), mb(c->largest_deepest));
		fprintf(detail, "  bitmaps: %ld images (%ld over 1024 a side); MB at full / 1024 / 512 / 256 / 128 / 64 / 32 a side:",
			c->bitmap_images, c->bitmap_images_over_1024);
		for (k = 0; k < BITMAP_FROM; k++)
		{
			int cap;

			fprintf(detail, " [%s", bitmap_from_names[k]);
			for (cap = 0; cap < BITMAP_CAPS; cap++)
				fprintf(detail, " %.1f", mb(c->bitmap_cap[cap][k]));
			fprintf(detail, "]");
		}
		{
			fprintf(detail, "\n  armour (objects\\characters\\ models): base %ld permutations geometry %.1f MB bitmaps %.1f/%.1f/%.1f MB "
				"(full/512/256); classic %ld: %.1f MB, %.1f/%.1f/%.1f; all %ld: %.1f MB, %.1f/%.1f/%.1f",
				c->armour_permutations[0], mb(c->armour_geometry[0]), mb(c->armour_bitmaps[0][0]), mb(c->armour_bitmaps[0][2]),
				mb(c->armour_bitmaps[0][3]), c->armour_permutations[1], mb(c->armour_geometry[1]), mb(c->armour_bitmaps[1][0]),
				mb(c->armour_bitmaps[1][2]), mb(c->armour_bitmaps[1][3]), c->armour_permutations[2], mb(c->armour_geometry[2]),
				mb(c->armour_bitmaps[2][0]), mb(c->armour_bitmaps[2][2]), mb(c->armour_bitmaps[2][3]));
		}
		fprintf(detail, "\n  BSP vertices by declaration:");
		for (k = 0; k < 32; k++)
		{
			if (c->bsp_declaration[k])
				fprintf(detail, " [%ld: %.2f MB]", k, mb(c->bsp_declaration[k]));
		}
		fprintf(detail, "\n  tag section: %.1f MB the index, the resource controls and between\n  largest geometry/animation resources:",
			mb(c->tag_index_bytes));
		for (k = 0; k < TOP_COUNT; k++)
		{
			if (c->top[k].bytes)
				fprintf(detail, " [%s %.1f MB]", h3_cache_tag_name(cache, c->top[k].tag), mb(c->top[k].bytes));
		}
		fprintf(detail, "\n");
		if (getenv("H3_CENSUS_PAGES"))
		{
			for (k = 0; k < page_count; k++)
			{
				if (page[k].touched)
					fprintf(detail, "  page %ld %s +%lu comp %lu size %lu deepest %lu wanted %llu streamed %llu segs %ld\n", k,
						page[k].shared >= 0 ? "shared" : "map", page[k].offset, page[k].compressed, page[k].size,
						page[k].deepest, page[k].wanted, page[k].streamed, page[k].segments);
			}
		}
	}

	/* the Vita's load pass timed: the reader (h3_cache_pages_read) given
	the deepest byte the selection wants of each page, in this map and in
	shared.map (each page inflated from its start to there, once) */
	if (timing)
	{
		struct h3_page_request *requests = calloc(page_count + 1, sizeof(*requests));
		unsigned char *bytes = calloc(2 * (page_count + 1), 1);
		long n = 0, pass;

		for (pass = 0; requests && bytes && pass < 2; pass++)
		{
			double t0;

			/* (the map's pages, then shared.map's) */
			n = 0;
			for (i = 0; i < page_count; i++)
			{
				if (page[i].vita_deepest && (page[i].shared >= 0) == (pass == 1))
				{
					requests[n].page = i;
					requests[n].offset = page[i].vita_deepest - 1;
					requests[n].size = 1;
					requests[n].out = bytes + 2 * n;
					n++;
				}
			}
			t0 = now();
			if (!h3_cache_pages_read(cache, requests, n, why, sizeof(why), NULL))
				fprintf(stderr, "%s: the load pass failed: %s\n", name, why);
			c->vita_pass_seconds[pass] = now() - t0;
		}
		free(requests);
		free(bytes);
	}

	/* the timing on the largest page (once for a page already timed) */
	if (timing && c->largest_page != NONE && page[c->largest_page].compressed != page[c->largest_page].size &&
		!(page[c->largest_page].shared >= 0 && page[c->largest_page].offset == timed_shared_page))
	{
		if (page[c->largest_page].shared >= 0)
			timed_shared_page = page[c->largest_page].offset;
		struct page_info *p = &page[c->largest_page];
		struct file_info *f = p->shared >= 0 ? &files[1 + p->shared] : &files[0];
		struct page_index index;
		unsigned char *buffer = malloc(CHUNK), *check = malloc(CHUNK);
		long checked = 0, mismatches = 0;
		double t0, t1, t2, reads = 0, from_start = 0;
		unsigned long work_sum = 0, work_most = 0, work;
		long k;

		if (f->file && buffer)
		{
			t0 = now();
			/* from the start to the deepest byte */
			page_index_read(f->file, f->resource_offset + p->offset, p->compressed, &(struct page_index){ 0 }, p->deepest - 1,
				1, buffer, &work);
			t1 = now();
			from_start = t1 - t0;
			page_index_build(f->file, f->resource_offset + p->offset, p->compressed, 0,
				(unsigned long)(span_mb * 1048576.0), &index);
			t2 = now();
			srand(12345);
			for (k = 0; k < samples; k++)
			{
				unsigned long at = (unsigned long)(((unsigned long long)rand() * 65536 + rand()) % (p->deepest - CHUNK));
				double s = now();

				page_index_read(f->file, f->resource_offset + p->offset, p->compressed, &index, at, CHUNK, buffer, &work);
				reads += now() - s;
				/* (the first few checked against the same bytes read from the start) */
				if (k < 3 && check)
				{
					unsigned long ignored;

					if (!page_index_read(f->file, f->resource_offset + p->offset, p->compressed, &(struct page_index){ 0 }, at,
						CHUNK, check, &ignored) || memcmp(check, buffer, CHUNK))
					{
						mismatches++;
					}
					checked++;
				}
				work_sum += work;
				if (work > work_most)
					work_most = work;
			}
			fprintf(detail ? detail : stdout,
				"  timing %s page %ld (%s, %.1f MB compressed, %.1f MB inflated, deepest %.1f MB): from the start to the deepest "
				"byte %.2f s; index every %.0f MB: built in %.2f s, %ld checkpoints, %.2f MB; %ld reads of 64 KB at random: "
				"%.1f ms each, %.2f MB inflated each (most %.2f); %ld checked against a read from the start, %ld differ\n",
				name, c->largest_page, f->name, mb(p->compressed), mb(p->size), mb(p->deepest), from_start, span_mb, t2 - t1,
				index.count, mb(index.bytes), samples, 1000.0 * reads / samples, mb(work_sum / samples), mb(work_most), checked,
				mismatches);
			page_index_free(&index);
		}
		free(buffer);
		free(check);
	}

	free(addresses);
	free(page);
	free(segments);
	free(required);
	free(optional);
	free(global);
	free(tags_wanted);
	free(mcc_only);
	for (i = 0; i <= MAXIMUM_FILES; i++)
	{
		if (files[i].file)
			fclose(files[i].file);
	}
	h3_cache_close(cache);
	return TRUE;

failed:
	fprintf(stderr, "%s: its resource tags are not as this reads them\n", name);
	free(addresses);
	free(page);
	free(segments);
	free(required);
	free(optional);
	free(global);
	free(tags_wanted);
	free(mcc_only);
	for (i = 0; i <= MAXIMUM_FILES; i++)
	{
		if (files[i].file)
			fclose(files[i].file);
	}
	h3_cache_close(cache);
	return FALSE;
}

/* ---------- public code */

int main(int argc, char **argv)
{
	boolean timing = FALSE;
	int i, failed = 0;
	static struct map_census c;

	for (i = 1; i < argc && argv[i][0] == '-'; i++)
	{
		if (!strcmp(argv[i], "--timing"))
			timing = TRUE;
		else if (!strcmp(argv[i], "--span") && i + 1 < argc)
			span_mb = atof(argv[++i]);
		else if (!strcmp(argv[i], "--cap") && i + 1 < argc)
			vita_cap = (unsigned long)atol(argv[++i]);
		else if (!strcmp(argv[i], "--samples") && i + 1 < argc)
			samples = atol(argv[++i]);
		else
			break;
	}
	if (i + 1 >= argc || span_mb <= 0)
	{
		fprintf(stderr, "usage: h3_census [--timing] [--span MB] [--cap side] [--samples n] maps_folder/ name...\n");
		return 2;
	}
	maps_folder = argv[i++];
	printf("| map | file | tag section | tags read | PC shader tags | BSP geometry | models (classic armour) | animation | "
		"sbsp resources | bitmaps, all | MCC-only armour bitmaps | classic: full | at 1024 | at 512 | at 256 | at 128 | at 64 | "
		"at 32 | "
		"pages (shared.map) | inflated to the deepest required byte | largest page (deepest) |\n");
	printf("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|\n");
	for (; i < argc; i++)
	{
		unsigned long long bitmaps[BITMAP_CAPS], extra[BITMAP_CAPS], models, extra_geometry;
		int k, cap;

		if (!census_map(argv[i], &c, timing, stdout))
		{
			failed++;
			continue;
		}
		for (cap = 0; cap < BITMAP_CAPS; cap++)
		{
			bitmaps[cap] = 0;
			for (k = 0; k < BITMAP_FROM; k++)
				bitmaps[cap] += c.bitmap_cap[cap][k];
			/* (MCC's armour past classic Halo 3's: worn only by choice) */
			extra[cap] = c.armour_bitmaps[2][cap] > c.armour_bitmaps[1][cap] ? c.armour_bitmaps[2][cap] - c.armour_bitmaps[1][cap] : 0;
		}
		extra_geometry = c.armour_geometry[2] > c.armour_geometry[1] ? c.armour_geometry[2] - c.armour_geometry[1] : 0;
		models = c.kind_bytes[KIND_GEOMETRY_MODEL] + c.kind_bytes[KIND_GEOMETRY_OTHER];
		models = models > extra_geometry ? models - extra_geometry : 0;
		printf("ROW | %s | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | %.1f | "
			"%.1f | %.1f | "
			"%ld (%ld) | %.0f | %.0f %s (%.0f) |\n",
			c.name, mb(c.file_size), mb(c.tag_section), mb(c.tag_level_groups), mb(c.tag_shader_groups),
			mb(c.kind_bytes[KIND_GEOMETRY_BSP]), mb(models), mb(c.kind_bytes[KIND_ANIMATION]), mb(c.kind_bytes[KIND_BSP_TAG]),
			mb(bitmaps[0]), mb(extra[0]), mb(bitmaps[0] - extra[0]), mb(bitmaps[1] - extra[1]), mb(bitmaps[2] - extra[2]),
			mb(bitmaps[3] - extra[3]), mb(bitmaps[4] - extra[4]), mb(bitmaps[5] - extra[5]), mb(bitmaps[6] - extra[6]), c.pages_touched, c.pages_shared, mb(c.page_deepest_required),
			mb(c.largest_size), c.largest_shared >= 0 ? "shared" : "map", mb(c.largest_deepest));
		printf("MORE %s: tags wanted by the zone set %.1f MB, the gestalt %.1f MB, other groups %.1f MB, structure %.1f MB; "
			"geometry vertex %.2f MB index %.2f MB; bitmap pages: required %.1f MB, optional %.1f MB; sound in pages %.1f MB; "
			"other resources %.1f MB; pages %.0f MB compressed, %.0f MB inflated, %.0f MB to the deepest byte; "
			"targeted checkpoints %ld\n", c.name, mb(c.tag_wanted_bytes), mb(c.tag_gestalt), mb(c.tag_other),
			mb(c.tag_index_bytes), mb(c.geometry_vertex), mb(c.geometry_index), mb(c.kind_bytes[KIND_BITMAP_REQUIRED]),
			mb(c.kind_bytes[KIND_BITMAP_OPTIONAL]), mb(c.kind_bytes[KIND_SOUND]), mb(c.kind_bytes[KIND_OTHER]),
			mb(c.page_compressed), mb(c.page_inflated), mb(c.page_deepest), c.checkpoints_targeted);
		printf("VITA | %s | %ld (%ld) | %.1f | %.0f | %.0f | %.0f | %.1f | %.0f | %.0f | %.0f MB of %.0f (page %ld) |\n", c.name,
			c.vita_pages, c.vita_pages_shared, mb(c.vita_wanted), mb(c.vita_deepest), mb(c.vita_read), mb(c.vita_indexed),
			mb(c.vita_wanted_map), mb(c.vita_deepest_map), mb(c.vita_read_map), mb(c.vita_largest_deepest),
			mb(c.vita_largest_size), c.vita_largest_page);
		if (timing)
			printf("PASS %s: the Vita's load pass on this PC: the map's pages %.2f s, shared.map's %.2f s\n", c.name,
				c.vita_pass_seconds[0], c.vita_pass_seconds[1]);
		map_number++;
		fflush(stdout);
	}
	/* what the maps share in shared.map: each segment by how many maps want it */
	if (shared_note_count)
	{
		long k, maps = map_number, distinct = 0;
		unsigned long long every = 0, some = 0, every_deepest = 0, any_deepest = 0;
		unsigned long page = 0xFFFFFFFFUL, page_every = 0, page_any = 0, every_groups[8] = { 0 };
		unsigned long long every_group_bytes[8] = { 0 };
		int g;

		qsort(shared_notes, (size_t)shared_note_count, sizeof(*shared_notes), shared_note_compare);
		for (k = 0; k < shared_note_count; )
		{
			long j = k, users = 0, last = -1;

			for (; j < shared_note_count && shared_notes[j].page == shared_notes[k].page &&
				shared_notes[j].offset == shared_notes[k].offset; j++)
			{
				if (shared_notes[j].map != last)
					users++, last = shared_notes[j].map;
			}
			if (shared_notes[k].page != page)
			{
				every_deepest += page_every;
				any_deepest += page_any;
				page = shared_notes[k].page;
				page_every = page_any = 0;
			}
			if (shared_notes[k].end > page_any)
				page_any = shared_notes[k].end;
			if (users == maps && shared_notes[k].end > page_every)
				page_every = shared_notes[k].end;
			distinct++;
			some += shared_notes[k].bytes;
			if (users == maps)
			{
				int g;

				every += shared_notes[k].bytes;
				for (g = 0; g < 8 && every_groups[g] && every_groups[g] != shared_notes[k].group; g++)
					;
				if (g < 8)
				{
					every_groups[g] = shared_notes[k].group;
					every_group_bytes[g] += shared_notes[k].bytes;
				}
			}
			k = j;
		}
		every_deepest += page_every;
		any_deepest += page_any;
		printf("SHARED: %ld maps; %ld segments of shared.map wanted, %.1f MB; wanted by every map %.1f MB (its pages inflated to "
			"%.0f MB); by any %.0f MB inflated; every map's by group:", maps, distinct, mb(some), mb(every), mb(every_deepest),
			mb(any_deepest));
		for (g = 0; g < 8 && every_groups[g]; g++)
		{
			char text[5];

			group_text(every_groups[g], text);
			printf(" %s %.1f MB", text, mb(every_group_bytes[g]));
		}
		printf("\n");
	}
	return failed ? 1 : 0;
}

/* ---------- the game's library names (cseries.h, port/linux/include/stdio.h),
which the game's flags give h3_cache.c and this: here the C library's */

#undef memcpy
#undef memset
#undef memcmp
#undef strcmp
#undef strncpy
#undef strncmp
#undef snprintf
#undef vsnprintf
#undef fprintf
#undef vfprintf
#undef printf
#undef vprintf
#undef fopen
#undef fclose

void *csmemcpy(void *destination, const void *source, unsigned long size)
{
	return memcpy(destination, source, size);
}

void *csmemset(void *buffer, long c, unsigned long size)
{
	return memset(buffer, (int)c, size);
}

long csmemcmp(const void *s1, const void *s2, unsigned long size)
{
	return memcmp(s1, s2, size);
}

long csstrcmp(const char *s1, const char *s2)
{
	return strcmp(s1, s2);
}

long csstrncmp(const char *s1, const char *s2, unsigned long size)
{
	return strncmp(s1, s2, size);
}

char *csstrncpy(char *s1, const char *s2, unsigned long size)
{
	return strncpy(s1, s2, size);
}

int halo_linux_snprintf(char *buffer, size_t count, const char *format, ...)
{
	va_list arguments;
	int result;

	va_start(arguments, format);
	result = vsnprintf(buffer, count, format, arguments);
	va_end(arguments);
	return result;
}

int halo_linux_fprintf(FILE *stream, const char *format, ...)
{
	va_list arguments;
	int result;

	va_start(arguments, format);
	result = vfprintf(stream, format, arguments);
	va_end(arguments);
	return result;
}

int halo_linux_printf(const char *format, ...)
{
	va_list arguments;
	int result;

	va_start(arguments, format);
	result = vprintf(format, arguments);
	va_end(arguments);
	return result;
}

FILE *halo_linux_fopen(const char *path, const char *mode)
{
	return fopen(path, mode);
}

int halo_linux_fclose(FILE *stream)
{
	return fclose(stream);
}
