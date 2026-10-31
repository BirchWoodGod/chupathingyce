/*
H2_MAP_PICTURE.C

The pictures of the player's own Halo 2 maps for this engine's menus: see
h2_map_picture.h.
*/

#include "cseries.h"
#include "h2_map_picture.h"
#include "h2_level.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmaps_internal.h"
#include "bitmaps/bitmap_group.h"
#include "cache/cache_files.h"
#include "rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the pixels and canvases are the C library's, as h2_level.c's and
h2_cache.c's are - h2_level_map_picture_read's buffer is freed here) */
#undef malloc
#undef free

/* ---------- constants */

enum
{
	/* each picture resampled to one square texture (MCC's are 440x414:
	the widgets draw them whole, scaled): 256x256 B8G8R8A8, 256 KB, on the
	PC; 128x128, 64 KB, on the Vita; and the textures kept at once - the
	ElDewrito picker's rows scrolled past and the lobby's card -: the PC's
	24 (6 MB), the Vita's 12 (768 KB), the least recently shown let go */
#ifdef HALO_VITA
	H2_MAP_PICTURE_KEPT = 12,
	H2_MAP_PICTURE_SIZE = 128,
#else
	H2_MAP_PICTURE_KEPT = 24,
	H2_MAP_PICTURE_SIZE = 256,
#endif
	H2_MAP_PICTURE_NAME = 64,
	/* (the bitmap fields' values, as menu_tags.c names them) */
	H2_MAP_PICTURE_TYPE_2D = 0,
	H2_MAP_PICTURE_FORMAT_A8R8G8B8 = 11,
	H2_MAP_PICTURE_POWER_OF_TWO_BIT = 0,
};

/* ---------- globals */

static struct
{
	long count;
	unsigned long clock;
	struct h2_map_picture_slot
	{
		char name[H2_MAP_PICTURE_NAME];
		boolean campaign;
		boolean tried;              /* (read once: a map with no picture is not read again) */
		struct bitmap_data *bitmap; /* (NULL: none, or let go) */
		real u1, v1;
		long bytes;
		unsigned long used;         /* (the clock when last asked for) */
	} slots[H2_MAP_PICTURE_SLOTS];
} h2_map_picture;

/* ---------- private code */

static struct h2_map_picture_slot *h2_map_picture_slot(char const *name, boolean campaign)
{
	long k;

	for (k = 0; k < h2_map_picture.count; k++)
	{
		if (h2_map_picture.slots[k].campaign == campaign && !strcmp(h2_map_picture.slots[k].name, name))
			return &h2_map_picture.slots[k];
	}
	if (h2_map_picture.count >= H2_MAP_PICTURE_SLOTS)
		return NULL;
	memset(&h2_map_picture.slots[h2_map_picture.count], 0, sizeof(h2_map_picture.slots[0]));
	snprintf(h2_map_picture.slots[h2_map_picture.count].name, H2_MAP_PICTURE_NAME, "%s", name);
	h2_map_picture.slots[h2_map_picture.count].campaign = campaign;
	return &h2_map_picture.slots[h2_map_picture.count++];
}

static void h2_map_picture_let_go(struct h2_map_picture_slot *slot)
{
	if (!slot->bitmap)
		return;
	rasterizer_bitmap_delete(slot->bitmap);
	free(slot->bitmap);
	slot->bitmap = NULL;
	slot->bytes = 0;
	/* (read again when asked for) */
	slot->tried = FALSE;
}

/* the textures kept down to the bound: the least recently shown let go */
static void h2_map_picture_bound(void)
{
	for (;;)
	{
		struct h2_map_picture_slot *oldest = NULL;
		long k, kept = 0;

		for (k = 0; k < h2_map_picture.count; k++)
		{
			if (!h2_map_picture.slots[k].bitmap)
				continue;
			kept++;
			if (!oldest || h2_map_picture.slots[k].used < oldest->used)
				oldest = &h2_map_picture.slots[k];
		}
		if (kept <= H2_MAP_PICTURE_KEPT || !oldest)
			return;
		platform_log("h2 map picture: %s let go (%ld kept)", oldest->name, kept - 1);
		h2_map_picture_let_go(oldest);
	}
}

/* the picture read from the map and made a texture: its pixels on a canvas
of powers of two (the rasterizer's), halved first on the Vita when wide */
static void h2_map_picture_read(struct h2_map_picture_slot *slot)
{
	char why[256];
	long width = 0, height = 0, cw, ch, y;
	unsigned char *pixels = h2_level_map_picture_read(cache_files_map_directory(), slot->name, slot->campaign, &width, &height,
		why, sizeof(why));
	unsigned char *canvas;
	struct bitmap_data *bitmap;

	slot->tried = TRUE;
	if (!pixels)
	{
		platform_log("h2 map picture: %s: none (%s)", slot->name, why);
		return;
	}
	/* (resampled to the square, bilinear) */
	cw = ch = H2_MAP_PICTURE_SIZE;
	canvas = malloc((size_t)(cw * ch * 4));
	bitmap = calloc(1, sizeof(*bitmap));
	if (!canvas || !bitmap)
	{
		free(canvas);
		free(pixels);
		free(bitmap);
		platform_log("h2 map picture: %s: out of memory", slot->name);
		return;
	}
	for (y = 0; y < ch; y++)
	{
		real sy = ((real)y + 0.5f) * (real)height / (real)ch - 0.5f;
		long y0 = sy < 0.0f ? 0 : (long)sy, y1 = y0 + 1 < height ? y0 + 1 : y0, x;
		real fy = sy < 0.0f ? 0.0f : sy - (real)y0;

		for (x = 0; x < cw; x++)
		{
			real sx = ((real)x + 0.5f) * (real)width / (real)cw - 0.5f;
			long x0 = sx < 0.0f ? 0 : (long)sx, x1 = x0 + 1 < width ? x0 + 1 : x0, c;
			real fx = sx < 0.0f ? 0.0f : sx - (real)x0;

			for (c = 0; c < 4; c++)
			{
				real top = (real)pixels[4 * (y0 * width + x0) + c] * (1.0f - fx) + (real)pixels[4 * (y0 * width + x1) + c] * fx;
				real bottom = (real)pixels[4 * (y1 * width + x0) + c] * (1.0f - fx) + (real)pixels[4 * (y1 * width + x1) + c] * fx;

				canvas[4 * (y * cw + x) + c] = (unsigned char)(top * (1.0f - fy) + bottom * fy + 0.5f);
			}
		}
	}
	bitmap->signature = BITMAP_GROUP_TAG;
	bitmap->width = (short)cw;
	bitmap->height = (short)ch;
	bitmap->depth = 1;
	bitmap->type = H2_MAP_PICTURE_TYPE_2D;
	bitmap->format = H2_MAP_PICTURE_FORMAT_A8R8G8B8;
	bitmap->flags = FLAG(H2_MAP_PICTURE_POWER_OF_TWO_BIT);
	bitmap->tag_index = NONE;
	bitmap->cache_block_index = NONE;
	bitmap->base_address = canvas;
	if (!rasterizer_bitmap_new(bitmap) || !bitmap->hardware_format)
	{
		bitmap->base_address = NULL;
		free(canvas);
		free(pixels);
		free(bitmap);
		platform_log("h2 map picture: %s: no texture made", slot->name);
		return;
	}
	rasterizer_bitmap_changed(bitmap);
	bitmap->base_address = NULL;
	free(canvas);
	free(pixels);
	slot->bitmap = bitmap;
	slot->u1 = 1.0f;
	slot->v1 = 1.0f;
	slot->bytes = cw * ch * 4;
	platform_log("h2 map picture: %s: %ldx%ld made %ldx%ld, %ld KB", slot->name, width, height, cw, ch, slot->bytes / 1024);
	h2_map_picture_bound();
}

/* ---------- public code */

struct bitmap_data *h2_map_picture_get(char const *name, boolean campaign, real *u1, real *v1)
{
	struct h2_map_picture_slot *slot = name && name[0] ? h2_map_picture_slot(name, campaign) : NULL;

	if (u1)
		*u1 = 1.0f;
	if (v1)
		*v1 = 1.0f;
	/* (debug: HALO_H2_MAP_PICTURES=0 shows none - the plain unknown-map frame) */
	if (!slot || (getenv("HALO_H2_MAP_PICTURES") && !strcmp(getenv("HALO_H2_MAP_PICTURES"), "0")))
		return NULL;
	slot->used = ++h2_map_picture.clock;
	if (!slot->tried)
		h2_map_picture_read(slot);
	if (slot->bitmap)
	{
		if (u1)
			*u1 = slot->u1;
		if (v1)
			*v1 = slot->v1;
	}
	return slot->bitmap;
}

short h2_map_picture_frame(char const *name, boolean campaign)
{
	struct h2_map_picture_slot *slot = name && name[0] ? h2_map_picture_slot(name, campaign) : NULL;

	return slot ? (short)(H2_MAP_PICTURE_FIRST_FRAME + (slot - h2_map_picture.slots)) : NONE;
}

boolean h2_map_picture_for_frame(short frame, struct bitmap_data **picture)
{
	long index = frame - H2_MAP_PICTURE_FIRST_FRAME;

	*picture = NULL;
	if (index < 0 || index >= h2_map_picture.count)
		return FALSE;
	*picture = h2_map_picture_get(h2_map_picture.slots[index].name, h2_map_picture.slots[index].campaign, NULL, NULL);
	return TRUE;
}

void h2_map_picture_usage(long *count, long *bytes)
{
	long k;

	*count = *bytes = 0;
	for (k = 0; k < h2_map_picture.count; k++)
	{
		if (h2_map_picture.slots[k].bitmap)
		{
			(*count)++;
			*bytes += h2_map_picture.slots[k].bytes;
		}
	}
}
