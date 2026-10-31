/*
H3_SPARTAN_BOUNDS_TEST.C

h3_spartan.c's reader against tampered bitmaps, its cache file stood in for
(h3_cache.h's calls below answer what each case says), under AddressSanitizer:
every case is a modified map on a player's own disk. No Halo 3 data.
*/

#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (what the reader takes of cseries.h, which is the game's headers') */
#define __CSERIES_H
typedef unsigned char boolean;
#define TRUE 1
#define FALSE 0
#define NONE -1

#include "h3_cache.h"
#include "h2_animation.h"

boolean h2_animation_blocks_decode(struct h2_animation_pose *poses, unsigned char *sets, short node_count, short frame_count, unsigned char const *data,
	unsigned long static_size, unsigned long animated_size, unsigned long static_flags_size, unsigned long animated_flags_size)
{
	(void)poses, (void)sets, (void)node_count, (void)frame_count, (void)data, (void)static_size, (void)animated_size, (void)static_flags_size,
		(void)animated_flags_size;
	return 0;
}


static struct
{
	unsigned short width, height, format;
	unsigned char levels;
	long fail_after_kept;
	unsigned long required_size, optional_size;
	unsigned long page_size[2];
	long page[2];
	long resource_gets;
} fake;

unsigned long long vita_host_time_us(void) { return 0; }
void platform_log(char const *format, ...)
{
	(void)format;
}

int platform_mcc_root(char *out, unsigned long out_size)
{
	(void)out, (void)out_size;
	return 0;
}

boolean h3_cache_tag_get(struct h3_cache const *cache, long index, struct h3_cache_tag *tag)
{
	(void)cache, (void)index;
	tag->group_tag = 'bitm';
	tag->address = 0x100;
	return TRUE;
}

boolean h3_cache_block(struct h3_cache *cache, unsigned long address, unsigned long element_size, long *count, unsigned long *elements)
{
	(void)cache, (void)address, (void)element_size;
	*count = 1;
	*elements = 0x200;
	return TRUE;
}

boolean h3_cache_read(struct h3_cache *cache, unsigned long address, unsigned long size, void *out)
{
	unsigned char *data = out;

	(void)cache, (void)address;
	memset(out, 0, size);
	data[4] = (unsigned char)fake.width, data[5] = (unsigned char)(fake.width >> 8);
	data[6] = (unsigned char)fake.height, data[7] = (unsigned char)(fake.height >> 8);
	data[0xC] = (unsigned char)fake.format, data[0xD] = (unsigned char)(fake.format >> 8);
	data[0x14] = fake.levels;
	return TRUE;
}

unsigned long h3_cache_read32(struct h3_cache *cache, unsigned long address)
{
	(void)cache, (void)address;
	return 0;
}

boolean h3_cache_resource_get(struct h3_cache *cache, long index, struct h3_resource *resource)
{
	(void)cache, (void)index;
	fake.resource_gets++;
	memset(resource, 0, sizeof(*resource));
	resource->control = malloc(4);
	resource->page[0] = fake.page[0];
	resource->page[1] = fake.page[1];
	resource->size[0] = fake.page_size[0];
	resource->size[1] = fake.page_size[1];
	return TRUE;
}

void h3_resource_free(struct h3_resource *resource)
{
	free(resource->control);
	resource->control = NULL;
}

unsigned long h3_resource_read32(struct h3_resource const *resource, unsigned long offset)
{
	(void)resource;
	return offset == 0 ? fake.required_size : fake.optional_size;
}

/* (the rest of h3_cache.h: nothing here reaches them) */
struct h3_cache *h3_cache_open(char const *directory, char const *name, char *why, long why_size)
{
	(void)directory, (void)name, (void)why, (void)why_size;
	return NULL;
}
void h3_cache_close(struct h3_cache *cache) { (void)cache; }
char const *h3_cache_name(struct h3_cache const *cache) { (void)cache; return ""; }
char const *h3_cache_tag_name(struct h3_cache const *cache, long index) { (void)cache, (void)index; return ""; }
long h3_cache_find_tag(struct h3_cache const *cache, unsigned long group, char const *name) { (void)cache, (void)group, (void)name; return NONE; }
long h3_cache_tag_from_datum(struct h3_cache const *cache, unsigned long datum) { (void)cache, (void)datum; return NONE; }
void const *h3_cache_at(struct h3_cache *cache, unsigned long address, unsigned long size) { (void)cache, (void)address, (void)size; return NULL; }
long h3_cache_reference(struct h3_cache *cache, unsigned long address) { (void)cache, (void)address; return NONE; }
char const *h3_cache_string(struct h3_cache const *cache, unsigned long id) { (void)cache, (void)id; return ""; }
boolean h3_resource_pointer(struct h3_resource const *resource, unsigned long offset, unsigned long *kind, unsigned long *at)
{
	(void)resource, (void)offset, (void)kind, (void)at;
	return FALSE;
}
boolean h3_cache_pages_read(struct h3_cache *cache, struct h3_page_request *requests, long count, char *why, long why_size,
	struct h3_cache_read_control const *control)
{
	(void)cache, (void)requests, (void)count, (void)why, (void)why_size, (void)control;
	return FALSE;
}

#include "h3_spartan.c"

static void fake_reset(void)
{
	memset(&fake, 0, sizeof(fake));
	fake.width = fake.height = 256;
	fake.format = 14;
	fake.levels = 9;
	fake.page[0] = 1;
	fake.page[1] = NONE;
	fake.required_size = fake.page_size[0] = 1 << 20;
}

/* more images fail the plan than the resources' array holds: never written past */
static void test_resources_held(void)
{
	struct h3_page_request *requests = calloc(H3_SPARTAN_MAXIMUM_BITMAPS * 3, sizeof(*requests));
	struct h3_resource *resources = malloc(H3_SPARTAN_MAXIMUM_BITMAPS * sizeof(*resources));
	long request_count = 0, kept = 0, call;

	fake_reset();
	/* (no page to read from: each plan fails after its resource is kept) */
	fake.page[0] = NONE;
	for (call = 0; call < H3_SPARTAN_MAXIMUM_BITMAPS + 8; call++)
	{
		struct image_wanted image;

		assert(!image_plan(NULL, 1, 1024, &image, requests, &request_count, &kept, resources, H3_SPARTAN_MAXIMUM_BITMAPS));
		assert(!image.top && !image.chain);
	}
	assert(kept == H3_SPARTAN_MAXIMUM_BITMAPS);
	assert(request_count == 0);
	assert(fake.resource_gets == H3_SPARTAN_MAXIMUM_BITMAPS);
	while (kept > 0)
		h3_resource_free(&resources[--kept]);
	free(resources);
	free(requests);
}

/* a plan that fails leaves no buffer and no request behind */
static void test_failed_plan_rewinds(void)
{
	struct h3_page_request requests[8];
	struct h3_resource resources[2];
	struct image_wanted image;
	long request_count = 3, kept = 0;

	fake_reset();
	assert(image_plan(NULL, 1, 1024, &image, requests, &request_count, &kept, resources, 2));
	assert(request_count == 4 && image.chain);
	image_free(&image);
	fake.width = 3;
	fake.height = 4096;
	fake.levels = 12;
	request_count = 3;
	assert(!image_plan(NULL, 1, 1024, &image, requests, &request_count, &kept, resources, 2));
	assert(request_count == 3 && !image.top && !image.chain);
	/* (no more resources than maximum) */
	fake_reset();
	assert(!image_plan(NULL, 1, 1024, &image, requests, &request_count, &kept, resources, 2));
	while (kept > 0)
		h3_resource_free(&resources[--kept]);
}

/* more mip levels than a side has bits */
static void test_levels_bounded(void)
{
	struct h3_page_request requests[4];
	struct h3_resource resources[1];
	struct image_wanted image;
	long request_count = 0, kept = 0;

	fake_reset();
	fake.levels = 255;
	assert(!image_plan(NULL, 1, 1024, &image, requests, &request_count, &kept, resources, 1));
	assert(kept == 0);
}

/* a V8U8 level is two bytes a texel, a block format's reader takes sixteen */
static void test_block_formats_only(void)
{
	unsigned char *one = malloc(2), *dxt1 = malloc(8), *dxn = malloc(16), *rgba;

	memset(one, 0, 2);
	assert(!dxt_rgba(one, 2, 1, 1, H3_FORMAT_V8U8));
	memset(dxt1, 0, 8);
	rgba = dxt_rgba(dxt1, 8, 1, 1, 14);
	assert(rgba);
	free(rgba);
	memset(dxn, 0, 16);
	rgba = dxt_rgba(dxn, 16, 1, 1, H3_FORMAT_DXN);
	assert(rgba);
	free(rgba);
	assert(!dxt_rgba(dxn, 15, 1, 1, H3_FORMAT_DXN));
	free(one);
	free(dxt1);
	free(dxn);
}

/* a bump map of a smaller format is refused, not read at sixteen bytes a block */
static void test_bump_formats(void)
{
	struct h3_spartan *spartan = calloc(1, sizeof(*spartan));
	struct image_wanted image;
	unsigned long size = 8 * 256 * 256 / 16;

	memset(&image, 0, sizeof(image));
	image.width = image.height = 256;
	image.format = 14;
	image.chain = malloc(size);
	image.chain_size = size;
	memset(image.chain, 0x55, size);
	assert(bump_make(spartan, "a", &image) == NONE);
	free(image.chain);
	/* (the real ones still made) */
	size = 256 * 256;
	image.format = H3_FORMAT_DXN;
	image.chain = malloc(size);
	image.chain_size = size;
	memset(image.chain, 0x55, size);
	assert(bump_make(spartan, "a", &image) == 0);
	free(image.chain);
	h3_spartan_free(spartan);
}

/* a part of no triangles is gone before a triangle count is made of it */
static void test_empty_parts(void)
{
	struct h3_spartan *spartan = calloc(1, sizeof(*spartan));

	spartan->part_count = 3;
	spartan->parts[0].material = 7;
	spartan->parts[0].vertices = malloc(sizeof(struct h3_spartan_vertex));
	spartan->parts[0].triangles = malloc(6);
	spartan->parts[1].vertices = malloc(sizeof(struct h3_spartan_vertex));
	spartan->parts[1].vertex_count = 1;
	spartan->parts[2].material = 9;
	spartan->parts[2].vertices = malloc(sizeof(struct h3_spartan_vertex));
	spartan->parts[2].triangles = malloc(6);
	spartan->parts[2].vertex_count = 3;
	spartan->parts[2].triangle_count = 1;
	empty_parts_drop(spartan);
	assert(spartan->part_count == 1);
	assert(spartan->parts[0].material == 9);
	h3_spartan_free(spartan);
}

/* a catalog's names go into a recipe's lines and a look's "a=b,c=d" */
static void test_catalog_names(void)
{
	assert(catalog_name_valid("mp_eva"));
	assert(catalog_name_valid("el_air_assault2"));
	assert(!catalog_name_valid(""));
	assert(!catalog_name_valid("mp_eva\nstrip bipd"));
	assert(!catalog_name_valid("mp,helmet=x"));
	assert(!catalog_name_valid("a=b"));
	assert(!catalog_name_valid("..\\x"));
	assert(!catalog_name_valid("MP_EVA"));
	assert(!catalog_name_valid("mp eva"));
}

int main(void)
{
	test_resources_held();
	test_failed_plan_rewinds();
	test_levels_bounded();
	test_block_formats_only();
	test_bump_formats();
	test_empty_parts();
	test_catalog_names();
	printf("h3 spartan bounds: passed\n");
	return 0;
}
