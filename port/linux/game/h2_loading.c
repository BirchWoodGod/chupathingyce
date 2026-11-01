/*
H2_LOADING.C

Halo 2's loading screen for a Halo 2 level (h2_loading.h).

The look (Xbox footage of Halo 2 starting a mission, and the kit's tags for
globals\loading_screen): black, the circuit plate (globals\loading_screen,
1024x512) from the screen's left edge, the HALO 2 logo (loading_screen_logos,
512x64) across the middle with the ticker lines (loading_screen_tickers) above
and below it, and the two spinner rings (loading_screen_spinners, 512x512,
white on black). The widget ui\screens\misc\loading_screen draws "LOADING..."
in the super large font (custom font 3, handel_gothic-24) in 0.39 0.58 0.76.
The Xbox's screen names no level: MCC's does, over a picture of it - its name,
CAMPAIGN or MULTIPLAYER and its description - so those follow MCC's and sit
below the logo, with the level's picture, and the rings turn about the
percentage. The layout is Halo 2's 640x480 units (a font's pixels, a bitmap's
texels one unit each) scaled to the screen's height, the plate at the screen's
left edge and the rest centred.

Everything is read from the player's maps (mainmenu.map's bitmaps through
textures.dat, h2_cache.c) and fonts (h2_fonts, as h2_menu_make.c reads them:
the glyph index at 0x400, the glyphs at 0x40400, run-length coded pixels -
halo2-upstream-work's function_122610) when the screen comes up, made
textures, and let go when the level is in.

It draws with the screen quad the menus and the HUD draw with
(rasterizer_psuedo_dynamic_screen_quad_draw: alpha blend and add, as
hud_draw.c uses them), so it needs no shader the Vita's shaders.pak lacks.
*/

#include "cseries.h"
#include "h2_loading.h"
#include "h2_level.h"
#include "h2_cache.h"
#include "math/real_math.h"
#include "h2_campaign.h"
#include "h2_map_picture.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmaps_internal.h"
#include "bitmaps/bitmap_group.h"
#include "cache/cache_files.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/xbox/rasterizer_xbox_hardware_bitmaps.h"
#include "render/render.h"
#include "cseries_windows.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (this file's pixels are the C library's, as h2_map_picture.c's are) */
#undef malloc
#undef free
#undef calloc

#pragma push_macro("fopen")
#undef fopen
#ifdef __linux__
char *realpath(char const *path, char *resolved);
#endif
void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
void platform_log(const char *format, ...);

/* ---------- constants */

enum
{
#ifdef HALO_VITA
	/* (a quarter of the plate's and rings' texels: 128 KB with the rings) */
	H2L_PLATE_REDUCE = 2,
	H2L_RING_REDUCE = 4,
	H2L_LOGO_REDUCE = 2,
#else
	H2L_PLATE_REDUCE = 1,
	H2L_RING_REDUCE = 2,
	H2L_LOGO_REDUCE = 1,
#endif
	H2L_STRIPS = 5,
	H2L_STRIP_WIDTH = 1024,
	H2L_STRIP_CANVAS_HEIGHT = 64,
	H2L_FIRST_GLYPH = 32,
	H2L_GLYPHS = 95,
	H2L_PAGE_WIDTH = 512,
	H2L_NAME_SIZE = 64,
	H2L_TEXT_SIZE = 512,
	H2L_LINES = 7,
	/* (the font table's: 3 super large, handel_gothic-24; 4 conduit-13) */
	H2L_FONT_TITLE = 3,
	H2L_FONT_BODY = 4,
	H2L_FONT_HEADER = 0x200,
	H2L_FONT_INDEX = 0x400,
	H2L_FONT_GLYPHS = 0x40400,
	H2L_BLEND_ALPHA = 0,
	H2L_BLEND_ADD = 3,   /* _shader_framebuffer_blend_function_add */
	H2L_FADE_MS = 500,
};

/* (MCC's fonts are made for a 960 unit high screen: half a unit of this screen's 480 a pixel) */
#define H2L_FS 0.5f

/* ---------- structures */

struct h2l_font
{
	struct bitmap_data *page;
	short ascent, descent;
	unsigned short page_width, page_height;
	struct h2l_glyph
	{
		unsigned short x, y, width, height;
		short advance, origin_x, origin_y;
	} glyphs[H2L_GLYPHS];
};

struct h2l_frame
{
	real x, y, scale, left;
};

/* ---------- globals */

static struct h2l_screen
{
	boolean campaign, menu;
	unsigned long started;
	char title[128], kind[24], description[H2L_TEXT_SIZE];
	struct bitmap_data *plate, *logo, *rings[2], *strips, *white;
	long plate_w, plate_h, logo_w, logo_h, ring_w;
	struct h2l_font title_font, body_font;
	struct bitmap_data *picture;
	real picture_u1, picture_v1;
	boolean shot_taken[3];
} h2l;

static struct
{
	/* what the next loading screen is (h2_loading_prepare) */
	boolean prepared, wanted;
	char name[H2L_NAME_SIZE];
	/* the screen up */
	boolean active;
} h2c;

/* ---------- private code: pixels */

static struct bitmap_data *h2l_texture(unsigned char *pixels, long width, long height)
{
	struct bitmap_data *bitmap = calloc(1, sizeof(*bitmap));

	if (!bitmap)
		return NULL;
	bitmap->signature = BITMAP_GROUP_TAG;
	bitmap->width = (short)width;
	bitmap->height = (short)height;
	bitmap->depth = 1;
	bitmap->type = 0;
	bitmap->format = 11;   /* (A8R8G8B8) */
	bitmap->flags = FLAG(0);
	bitmap->tag_index = NONE;
	bitmap->cache_block_index = NONE;
	bitmap->base_address = pixels;
	if (!rasterizer_bitmap_new(bitmap) || !bitmap->hardware_format)
	{
		bitmap->base_address = NULL;
		free(bitmap);
		return NULL;
	}
	rasterizer_bitmap_changed(bitmap);
	bitmap->base_address = NULL;
	return bitmap;
}

static void h2l_texture_free(struct bitmap_data **bitmap)
{
	if (*bitmap)
	{
		rasterizer_bitmap_delete(*bitmap);
		free(*bitmap);
		*bitmap = NULL;
	}
}

static unsigned long h2l_read32(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned long h2l_read16(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8);
}

static void h2l_565(unsigned long c, unsigned char *out)
{
	/* (B, G, R) */
	out[2] = (unsigned char)(((c >> 11) & 31) * 255 / 31);
	out[1] = (unsigned char)(((c >> 5) & 63) * 255 / 63);
	out[0] = (unsigned char)((c & 31) * 255 / 31);
}

/* a DXT1 (kind 1) or DXT3 (kind 3) image decoded to B G R A, `reduce` times
smaller a side (box filtered): the caller frees */
static unsigned char *h2l_dxt(unsigned char const *data, unsigned long size, long w, long h, int kind, long reduce)
{
	long block = kind == 1 ? 8 : 16, bx, by, x, y, c, ow = w / reduce, oh = h / reduce;
	unsigned char *full, *out;

	if (w < 4 || h < 4 || (w & 3) || (h & 3) || size < (unsigned long)((w / 4) * (h / 4) * block))
		return NULL;
	full = malloc((size_t)(w * h * 4));
	if (!full)
		return NULL;
	for (by = 0; by < h / 4; by++)
	{
		for (bx = 0; bx < w / 4; bx++)
		{
			unsigned char const *b = data + (by * (w / 4) + bx) * block;
			unsigned char const *cb = b + (kind == 1 ? 0 : 8);
			unsigned long c0 = h2l_read16(cb), c1 = h2l_read16(cb + 2), bits = h2l_read32(cb + 4);
			unsigned char col[4][4];
			long i;

			h2l_565(c0, col[0]);
			h2l_565(c1, col[1]);
			for (c = 0; c < 3; c++)
			{
				if (c0 > c1 || kind == 3)
				{
					col[2][c] = (unsigned char)((2 * col[0][c] + col[1][c]) / 3);
					col[3][c] = (unsigned char)((col[0][c] + 2 * col[1][c]) / 3);
				}
				else
				{
					col[2][c] = (unsigned char)((col[0][c] + col[1][c]) / 2);
					col[3][c] = 0;
				}
			}
			for (i = 0; i < 16; i++)
			{
				unsigned char *p = full + 4 * ((by * 4 + i / 4) * w + bx * 4 + i % 4);
				unsigned char const *pick = col[(bits >> (2 * i)) & 3];
				unsigned alpha = 255;

				if (kind == 3)
					alpha = ((b[i / 2] >> (4 * (i & 1))) & 15) * 17;
				p[0] = pick[0];
				p[1] = pick[1];
				p[2] = pick[2];
				p[3] = (unsigned char)alpha;
			}
		}
	}
	if (reduce <= 1)
		return full;
	out = malloc((size_t)(ow * oh * 4));
	if (!out)
	{
		free(full);
		return NULL;
	}
	for (y = 0; y < oh; y++)
	{
		for (x = 0; x < ow; x++)
		{
			for (c = 0; c < 4; c++)
			{
				long sum = 0, i, j;

				for (j = 0; j < reduce; j++)
					for (i = 0; i < reduce; i++)
						sum += full[4 * ((y * reduce + j) * w + x * reduce + i) + c];
				out[4 * (y * ow + x) + c] = (unsigned char)(sum / (reduce * reduce));
			}
		}
	}
	free(full);
	return out;
}

/* a bitmap tag's image of the cache, decoded (DXT1 or DXT3): its size in
*w, *h (before the reduction); NULL if it is not there */
static unsigned char *h2l_image(struct h2_cache *cache, char const *name, long image, long reduce, long *w, long *h)
{
	long tag = h2_cache_tag_find(cache, 'bitm', name), count;
	struct h2_cache_tag t;
	unsigned long images, reference, size, got = 0, format;
	unsigned char const *header;
	unsigned char *pixels, *decoded;

	if (tag == NONE || !h2_cache_is_mcc(cache) || !h2_cache_tag_get(cache, tag, &t) ||
		!h2_cache_block(cache, t.address + 0x44, 0xA8, &count, &images) || image >= count ||
		!(header = h2_cache_at(cache, images + 0xA8 * (unsigned long)image, 0xA8)))
	{
		return NULL;
	}
	*w = (long)h2l_read16(header + 4);
	*h = (long)h2l_read16(header + 6);
	format = h2l_read16(header + 0xC);
	reference = h2l_read32(header + 0x38);
	size = h2l_read32(header + 0x50);
	if (format != 14 && format != 15)
		return NULL;
	pixels = h2_cache_texture_read(cache, reference, size, &got);
	if (!pixels)
		return NULL;
	decoded = h2l_dxt(pixels, got, *w, *h, format == 14 ? 1 : 3, reduce);
	free(pixels);
	return decoded;
}

/* ---------- private code: fonts (as h2_menu_make.c's) */

static unsigned short h2l_font_pixel(long alpha, long color)
{
	return (unsigned short)((((alpha << 1) | (alpha & 1)) << 12) | color);
}

/* a glyph's run-length coded pixels to A4R4G4B4 (halo2-upstream-work's
function_122610, as h2m_font_decode) */
static long h2l_font_decode(unsigned char const *source, long size, unsigned short *out, long out_count)
{
	long count = 0, color = 0xFFF;

#define H2L_PUT(v) do { if (count < out_count) out[count] = (unsigned short)(v); count++; } while (0)
	while (size > 0)
	{
		unsigned long code = source[0], type = code >> 6;
		long length = 1, i;

		if (type > 1)
		{
			if (type != 2)
			{
				H2L_PUT(h2l_font_pixel((code >> 3) & 7, color));
				H2L_PUT(h2l_font_pixel(code & 7, color));
			}
			else
			{
				static signed char const runs[8] = { 0, 4, 3, 2, 5, 4, 3, 2 };
				static unsigned char const opaque[8] = { 0, 1, 1, 1, 0, 0, 0, 0 };
				long run = runs[code & 7], pixel = opaque[code & 7] ? (color | 0xF000) : color;

				H2L_PUT(h2l_font_pixel((code >> 3) & 7, color));
				for (i = 0; i < run; i++)
					H2L_PUT(pixel);
			}
		}
		else
		{
			long run = (long)(code & 0x3F);

			if (run == 0 && type == 0)
			{
				unsigned short value;

				if (size < 3)
					break;
				value = (unsigned short)((source[1] << 8) | source[2]);
				color = value & 0xFFF;
				H2L_PUT(value);
				length = 3;
			}
			else
			{
				long pixel = h2l_font_pixel(type == 0 ? 0 : 7, color);

				for (i = 0; i < run; i++)
					H2L_PUT(pixel);
			}
		}
		size -= length;
		source += length;
	}
#undef H2L_PUT
	return count;
}

/* the player's h2_fonts folder, beside the folder of the maps (as
h2_menu_make.c finds it): FALSE if not there */
static boolean h2l_fonts_directory(char *out, long out_size)
{
	char const *override = getenv("HALO_H2_FONTS");
	char guest[600], host[1024], resolved[1024];
	char *slash;
	FILE *file;

	if (override && *override)
	{
		snprintf(out, (size_t)out_size, "%s", override);
		return TRUE;
	}
	snprintf(guest, sizeof(guest), "%smainmenu.map", h2_level_maps_directory());
	host[0] = 0;
	platform_translate_path(guest, host, sizeof(host));
	if (!host[0])
		return FALSE;
	snprintf(resolved, sizeof(resolved), "%s", host);
#ifdef __linux__
	{
		char real[1024];

		if (realpath(host, real))
			snprintf(resolved, sizeof(resolved), "%s", real);
	}
#endif
	if (!(slash = strrchr(resolved, '/')) && !(slash = strrchr(resolved, '\\')))
		return FALSE;
	*slash = 0;
	if (!(slash = strrchr(resolved, '/')) && !(slash = strrchr(resolved, '\\')))
		return FALSE;
	*slash = 0;
	snprintf(out, (size_t)out_size, "%s/h2_fonts", resolved);
	snprintf(host, sizeof(host), "%s/font_table.txt", out);
	file = fopen(host, "rb");
	if (!file)
		return FALSE;
	fclose(file);
	return TRUE;
}

/* the font file the table names for a font index */
static boolean h2l_font_file(char const *directory, long custom_font, char *name, long name_size)
{
	char path[1100], line[128];
	FILE *file;
	long k = 0;
	boolean found = FALSE;

	snprintf(path, sizeof(path), "%s/font_table.txt", directory);
	if (!(file = fopen(path, "rb")))
		return FALSE;
	while (fgets(line, sizeof(line), file))
	{
		size_t n = strlen(line);

		while (n && (line[n - 1] == '\n' || line[n - 1] == '\r' || line[n - 1] == ' '))
			line[--n] = 0;
		if (k++ == custom_font && n)
		{
			snprintf(name, (size_t)name_size, "%s", line);
			found = strchr(line, '/') == NULL && strchr(line, '\\') == NULL && strstr(line, "..") == NULL;
			break;
		}
	}
	fclose(file);
	return found;
}

/* a font's glyphs for the characters 32..126, read from its file a glyph
at a time (not the whole file) onto one page, a texture */
static boolean h2l_font_make(char const *directory, long custom_font, struct h2l_font *font)
{
	char name[64], path[1200];
	FILE *file;
	unsigned char header[12], record[16];
	long c, x = 1, y = 1, row = 0, page_height;
	unsigned char *page;
	unsigned char indices[4 * H2L_GLYPHS];
	unsigned long file_size;
	unsigned long offsets[H2L_GLYPHS], sizes[H2L_GLYPHS];

	memset(font, 0, sizeof(*font));
	if (!h2l_font_file(directory, custom_font, name, sizeof(name)))
		return FALSE;
	snprintf(path, sizeof(path), "%s/%s", directory, name);
	if (!(file = fopen(path, "rb")))
		return FALSE;
	fseek(file, 0, SEEK_END);
	file_size = (unsigned long)ftell(file);
	if (file_size <= H2L_FONT_GLYPHS || fseek(file, H2L_FONT_HEADER, SEEK_SET) != 0 || fread(header, 1, sizeof(header), file) != sizeof(header))
	{
		fclose(file);
		return FALSE;
	}
	font->ascent = (short)h2l_read16(header + 4);
	font->descent = (short)h2l_read16(header + 6);
	if (fseek(file, H2L_FONT_INDEX + 4 * H2L_FIRST_GLYPH, SEEK_SET) != 0 || fread(indices, 4, H2L_GLYPHS, file) != H2L_GLYPHS)
	{
		fclose(file);
		return FALSE;
	}
	for (c = 0; c < H2L_GLYPHS; c++)
	{
		struct h2l_glyph *glyph = &font->glyphs[c];
		unsigned long index = h2l_read32(indices + 4 * c);
		long w, h;

		offsets[c] = sizes[c] = 0;
		if (H2L_FONT_GLYPHS + 16UL * index + 16 > file_size ||
			fseek(file, (long)(H2L_FONT_GLYPHS + 16UL * index), SEEK_SET) != 0 || fread(record, 1, 16, file) != 16)
		{
			continue;
		}
		w = (long)h2l_read16(record + 4);
		h = (long)h2l_read16(record + 6);
		if (w > 128 || h > 128)
			continue;
		glyph->advance = (short)h2l_read16(record);
		glyph->origin_x = (short)h2l_read16(record + 8);
		glyph->origin_y = (short)h2l_read16(record + 10);
		glyph->width = (unsigned short)w;
		glyph->height = (unsigned short)h;
		sizes[c] = h2l_read16(record + 2);
		offsets[c] = h2l_read32(record + 12);
		if (x + w + 1 > H2L_PAGE_WIDTH)
		{
			x = 1;
			y += row + 1;
			row = 0;
		}
		glyph->x = (unsigned short)x;
		glyph->y = (unsigned short)y;
		x += w + 1;
		row = h > row ? h : row;
	}
	for (page_height = 16; page_height < y + row + 1; page_height *= 2)
		;
	page = calloc((size_t)H2L_PAGE_WIDTH * (size_t)page_height * 4, 1);
	if (!page || page_height > 1024)
	{
		free(page);
		fclose(file);
		return FALSE;
	}
	for (c = 0; c < H2L_GLYPHS; c++)
	{
		struct h2l_glyph const *glyph = &font->glyphs[c];
		long count = (long)glyph->width * glyph->height, k;
		unsigned char *pixels;
		unsigned short *texels;

		if (!count || !sizes[c] || offsets[c] + sizes[c] > file_size)
			continue;
		pixels = malloc(sizes[c]);
		texels = calloc((size_t)count, 2);
		if (pixels && texels && fseek(file, (long)offsets[c], SEEK_SET) == 0 && fread(pixels, 1, sizes[c], file) == sizes[c])
		{
			h2l_font_decode(pixels, (long)sizes[c], texels, count);
			for (k = 0; k < count; k++)
			{
				unsigned char *p = page + 4 * ((glyph->y + k / glyph->width) * H2L_PAGE_WIDTH + glyph->x + k % glyph->width);
				unsigned short v = texels[k];

				p[0] = (unsigned char)((v & 0xF) * 17);
				p[1] = (unsigned char)(((v >> 4) & 0xF) * 17);
				p[2] = (unsigned char)(((v >> 8) & 0xF) * 17);
				p[3] = (unsigned char)(((v >> 12) & 0xF) * 17);
			}
		}
		free(pixels);
		free(texels);
	}
	fclose(file);
	font->page_width = H2L_PAGE_WIDTH;
	font->page_height = (unsigned short)page_height;
	font->page = h2l_texture(page, H2L_PAGE_WIDTH, page_height);
	free(page);
	return font->page != NULL;
}

/* ---------- private code: drawing */

static pixel32 h2l_color(real alpha, real red, real green, real blue)
{
	real const channels[4] = { alpha, red, green, blue };
	unsigned long value = 0;
	int k;

	for (k = 0; k < 4; k++)
	{
		real c = channels[k] < 0.0f ? 0.0f : channels[k] > 1.0f ? 1.0f : channels[k];

		value = (value << 8) | (unsigned long)(c * 255.0f + 0.5f);
	}
	return (pixel32)value;
}

static void h2l_frame_get(struct h2l_frame *frame)
{
	real width = (real)(render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0);
	real height = (real)(render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0);

	frame->scale = height / 480.0f;
	frame->left = (real)render.camera.viewport_bounds.x0;
	frame->x = frame->left + 0.5f * (width - 640.0f * frame->scale);
	frame->y = (real)render.camera.viewport_bounds.y0;
}

/* a bitmap's rectangle (texture u0..u1, v0..v1) over the corners p[0..3]
(top left, top right, bottom right, bottom left) */
static void h2l_quad(struct bitmap_data *bitmap, real const p[4][2], real u0, real v0, real u1, real v1, pixel32 color, short blend)
{
	struct dynamic_screen_vertex vertices[4];
	struct rasterizer_dynamic_screen_geometry_parameters parameters;
	short k;

	if (!bitmap)
		return;
	for (k = 0; k < 4; k++)
	{
		vertices[k].position.x = p[k][0];
		vertices[k].position.y = p[k][1];
		vertices[k].texture_coordinates.x = (k == 0 || k == 3) ? u0 : u1;
		vertices[k].texture_coordinates.y = k < 2 ? v0 : v1;
		vertices[k].color = color;
	}
	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	parameters.framebuffer_blend_function = blend;
	parameters.map[0] = bitmap;
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
}

/* an upright rectangle in screen pixels */
static void h2l_rect(struct bitmap_data *bitmap, real x0, real y0, real x1, real y1, real u0, real v0, real u1, real v1, pixel32 color,
	short blend)
{
	real p[4][2] = { { x0, y0 }, { x1, y0 }, { x1, y1 }, { x0, y1 } };

	h2l_quad(bitmap, p, u0, v0, u1, v1, color, blend);
}

/* a rectangle in the 640x480 units (top left, width, height) */
static void h2l_units(struct h2l_frame const *f, struct bitmap_data *bitmap, real x, real y, real w, real h, real u0, real v0, real u1,
	real v1, pixel32 color, short blend)
{
	h2l_rect(bitmap, f->x + x * f->scale, f->y + y * f->scale, f->x + (x + w) * f->scale, f->y + (y + h) * f->scale, u0, v0, u1, v1,
		color, blend);
}

static real h2l_text_width(struct h2l_font const *font, char const *text, long length)
{
	real width = 0.0f;
	long k;

	for (k = 0; k < length && text[k]; k++)
	{
		int c = (unsigned char)text[k] - H2L_FIRST_GLYPH;

		if (c >= 0 && c < H2L_GLYPHS)
			width += (real)font->glyphs[c].advance * H2L_FS;
	}
	return width;
}

/* a line of text from pen (units) on the baseline y (units, the line's
glyphs' origins down from it) */
static void h2l_text_line(struct h2l_frame const *f, struct h2l_font const *font, char const *text, long length, real pen, real baseline,
	pixel32 color)
{
	long k;

	if (!font->page)
		return;
	for (k = 0; k < length && text[k]; k++)
	{
		int c = (unsigned char)text[k] - H2L_FIRST_GLYPH;
		struct h2l_glyph const *g;

		if (c < 0 || c >= H2L_GLYPHS)
			continue;
		g = &font->glyphs[c];
		if (g->width && g->height)
		{
			h2l_units(f, font->page, pen + (real)g->origin_x * H2L_FS, baseline - (real)g->origin_y * H2L_FS, (real)g->width * H2L_FS, (real)g->height * H2L_FS,
				(real)g->x / (real)font->page_width, (real)g->y / (real)font->page_height,
				(real)(g->x + g->width) / (real)font->page_width, (real)(g->y + g->height) / (real)font->page_height, color,
				H2L_BLEND_ALPHA);
		}
		pen += (real)g->advance * H2L_FS;
	}
}

/* a text wrapped at `width` units from (x, top): at most `lines` lines;
align 0 left, 1 centre, 2 right. The baseline of line n is top + ascent +
n * (ascent + descent) * 0.85 - the menus' spacing. Returns the lines drawn */
static long h2l_text(struct h2l_frame const *f, struct h2l_font const *font, char const *text, real x, real top, real width, long lines,
	int align, pixel32 color)
{
	long drawn = 0;
	real baseline = top + (real)font->ascent * H2L_FS;
	real step = (real)(font->ascent + font->descent) * 0.85f * H2L_FS;

	if (!text || !text[0] || !font->page)
		return 0;
	while (*text && drawn < lines)
	{
		long length = 0, fits = 0, next;
		real w;

		while (text[length] && text[length] != '\n')
		{
			length++;
			if ((text[length] == ' ' || !text[length] || text[length] == '\n') && h2l_text_width(font, text, length) <= width)
				fits = length;
			if (h2l_text_width(font, text, length) > width && fits)
				break;
		}
		if (!fits || !text[length] || text[length] == '\n')
			fits = length;
		w = h2l_text_width(font, text, fits);
		h2l_text_line(f, font, text, fits, align == 0 ? x : align == 2 ? x + width - w : x + 0.5f * (width - w), baseline, color);
		next = fits;
		while (text[next] == ' ' || text[next] == '\n')
			next++;
		if (next == 0)
			break;
		text += next;
		baseline += step;
		drawn++;
	}
	return drawn;
}

/* ---------- private code: the art */

static void h2l_let_go(void)
{
	h2l_texture_free(&h2l.plate);
	h2l_texture_free(&h2l.logo);
	h2l_texture_free(&h2l.rings[0]);
	h2l_texture_free(&h2l.rings[1]);
	h2l_texture_free(&h2l.strips);
	h2l_texture_free(&h2l.white);
	h2l_texture_free(&h2l.title_font.page);
	h2l_texture_free(&h2l.body_font.page);
	/* (the picture is h2_map_picture's, kept by it) */
	h2l.picture = NULL;
}

/* mainmenu.map's loading screen art made textures: FALSE if not all there */
static boolean h2l_art(void)
{
	char why[H2_CACHE_WHY_SIZE];
	struct h2_cache *menu = h2_cache_open(h2_level_maps_directory(), "mainmenu", why, sizeof(why));
	long w, h, k;
	unsigned char *pixels;
	boolean ok = FALSE;
	/* (the ticker lines' heights: 1024x8, 4, 8, 8, 8) */
	static long const strip_heights[H2L_STRIPS] = { 8, 4, 8, 8, 8 };

	if (!menu)
	{
		platform_log("h2 loading: mainmenu.map: %s", why);
		return FALSE;
	}
	if (!(pixels = h2l_image(menu, "globals\\loading_screen\\loading_screen", 0, H2L_PLATE_REDUCE, &w, &h)))
		goto done;
	h2l.plate_w = w / H2L_PLATE_REDUCE;
	h2l.plate_h = h / H2L_PLATE_REDUCE;
	h2l.plate = h2l_texture(pixels, h2l.plate_w, h2l.plate_h);
	free(pixels);
	if (!h2l.plate || !(pixels = h2l_image(menu, "globals\\loading_screen\\loading_screen_logos", 0, H2L_LOGO_REDUCE, &w, &h)))
		goto done;
	h2l.logo_w = w / H2L_LOGO_REDUCE;
	h2l.logo_h = h / H2L_LOGO_REDUCE;
	h2l.logo = h2l_texture(pixels, h2l.logo_w, h2l.logo_h);
	free(pixels);
	for (k = 0; k < 2; k++)
	{
		if (!(pixels = h2l_image(menu, "globals\\loading_screen\\loading_screen_spinners", k, H2L_RING_REDUCE, &w, &h)))
			goto done;
		h2l.ring_w = w / H2L_RING_REDUCE;
		h2l.rings[k] = h2l_texture(pixels, h2l.ring_w, h / H2L_RING_REDUCE);
		free(pixels);
		if (!h2l.rings[k])
			goto done;
	}
	/* (the ticker lines stacked on one canvas) */
	{
		unsigned char *canvas = calloc((size_t)H2L_STRIP_WIDTH * H2L_STRIP_CANVAS_HEIGHT * 4, 1);
		long y = 0;

		if (!canvas)
			goto done;
		for (k = 0; k < H2L_STRIPS; k++)
		{
			long sw, sh;

			pixels = h2l_image(menu, "globals\\loading_screen\\loading_screen_tickers", k, 1, &sw, &sh);
			if (pixels && sw == H2L_STRIP_WIDTH && sh == strip_heights[k])
				memcpy(canvas + 4 * y * H2L_STRIP_WIDTH, pixels, (size_t)(4 * sw * sh));
			free(pixels);
			y += 8;
		}
		h2l.strips = h2l_texture(canvas, H2L_STRIP_WIDTH, H2L_STRIP_CANVAS_HEIGHT);
		free(canvas);
		if (!h2l.strips)
			goto done;
	}
	{
		unsigned char white[4 * 4 * 4];

		memset(white, 255, sizeof(white));
		if (!(h2l.white = h2l_texture(white, 4, 4)))
			goto done;
	}
	ok = TRUE;
done:
	h2_cache_close(menu);
	if (!ok)
		platform_log("h2 loading: the loading screen's art is not in mainmenu.map (the plate, logo, rings or tickers)");
	return ok;
}

static void h2l_uppercase(char *text)
{
	for (; *text; text++)
	{
		if (*text >= 'a' && *text <= 'z')
			*text = (char)(*text - 'a' + 'A');
	}
}

/* ---------- public code */

void h2_loading_prepare(char const *map_name)
{
	char const *base, *p;
	size_t length;

	h2c.prepared = TRUE;
	h2c.wanted = FALSE;
	h2c.name[0] = 0;
	if (getenv("HALO_H2_LOADING_LOG"))
		platform_log("h2 loading: map '%s'", map_name ? map_name : "(none)");
	if (!map_name || !map_name[0] || (getenv("HALO_H2_LOADING") && !strcmp(getenv("HALO_H2_LOADING"), "0")))
		return;
	/* (a Halo 2 level reaches the engine as levels\test\<name>\<name>, the
	scenario of the level built from the maps folder's <name>.map: a Halo 2
	map there, rather than a Halo CE map of that name) */
	base = map_name;
	for (p = map_name; *p; p++)
	{
		if (*p == '\\' || *p == '/')
			base = p + 1;
	}
	length = strlen(base);
	if (length > 4 && !strcmp(base + length - 4, ".map"))
		length -= 4;
	if (!length || length >= sizeof(h2c.name) || !h2_level_maps_directory()[0])
		return;
	memcpy(h2c.name, base, length);
	h2c.name[length] = 0;
	if (!h2_level_is_halo2_map(h2_level_maps_directory(), h2c.name))
	{
		h2c.name[0] = 0;
		return;
	}
	h2c.wanted = TRUE;
}

boolean h2_loading_begin(void)
{
	unsigned long began = system_milliseconds();
	char fonts[1024];
	char const *title;
	boolean has_fonts;

	if (!h2c.prepared || !h2c.wanted || !h2_level_maps_directory()[0])
		return FALSE;
	h2c.wanted = FALSE;
	memset(&h2l, 0, sizeof(h2l));
	h2l.campaign = h2_campaign_level_index(h2c.name) != NONE;
	h2l.menu = !strcmp(h2c.name, "mainmenu");
	if (!h2l_art())
	{
		h2l_let_go();
		return FALSE;
	}
	has_fonts = h2l_fonts_directory(fonts, sizeof(fonts));
	if (has_fonts)
	{
		h2l_font_make(fonts, H2L_FONT_TITLE, &h2l.title_font);
		h2l_font_make(fonts, H2L_FONT_BODY, &h2l.body_font);
	}
	h2l.title[0] = h2l.kind[0] = h2l.description[0] = 0;
	if (!h2l.menu)
	{
		title = h2_level_title(h2_level_maps_directory(), h2c.name);
		snprintf(h2l.title, sizeof(h2l.title), "%s", title ? title : h2c.name);
		h2l_uppercase(h2l.title);
		snprintf(h2l.kind, sizeof(h2l.kind), "%s", h2l.campaign ? "CAMPAIGN" : "MULTIPLAYER");
		if (h2l.campaign)
			h2_level_description(h2_level_maps_directory(), h2c.name, h2l.description, sizeof(h2l.description));
		else
			h2_level_multiplayer_description(h2_level_maps_directory(), h2c.name, h2l.description, sizeof(h2l.description));
		h2l.picture = h2_map_picture_get(h2c.name, h2l.campaign, &h2l.picture_u1, &h2l.picture_v1);
	}
	h2c.active = TRUE;
	h2l.started = system_milliseconds();
	platform_log("h2 loading: %s '%s' (%s): art in %lu ms, fonts %s, picture %s, %lu chars of description", h2c.name, h2l.title,
		h2l.menu ? "menu" : h2l.campaign ? "campaign" : "multiplayer", h2l.started - began, has_fonts ? "read" : "missing",
		h2l.picture ? "yes" : "no", (unsigned long)strlen(h2l.description));
	return TRUE;
}

boolean h2_loading_active(void)
{
	return h2c.active;
}

void h2_loading_draw(real progress)
{
	extern char halo_screenshot_name[64];
	struct h2l_frame f;
	unsigned long now = system_milliseconds(), since = now - h2l.started;
	real fade = since >= H2L_FADE_MS ? 1.0f : (real)since / (real)H2L_FADE_MS;
	real seconds = (real)since / 1000.0f;
	real vx0 = (real)render.camera.viewport_bounds.x0, vx1 = (real)render.camera.viewport_bounds.x1;
	real vy0 = (real)render.camera.viewport_bounds.y0, vy1 = (real)render.camera.viewport_bounds.y1;
	long k, percent = (long)(PIN(progress, 0.0f, 1.0f) * 100.0f + 0.5f);
	char percent_text[16];
	pixel32 blue = h2l_color(fade, 0.39f, 0.58f, 0.76f);
	pixel32 white = h2l_color(fade, 0.92f, 0.94f, 0.97f);
	/* (the ticker lines: the canvas rows of each strip, and where each sits
	about the logo - their registration points: -3, 11, 29, 10, 6 from the logo's
	centre line, in units) */
	static long const strip_rows[H2L_STRIPS] = { 0, 8, 16, 24, 32 };
	static long const strip_heights[H2L_STRIPS] = { 8, 4, 8, 8, 8 };
	static real const strip_y[H2L_STRIPS] = { -10.0f, -4.0f, 66.0f, 73.0f, 80.0f };

	if (!h2c.active)
		return;
	h2l_frame_get(&f);
	/* the black ground (the window's clear is not what this draws over) */
	h2l_rect(h2l.white, vx0, vy0, vx1, vy1, 0.0f, 0.0f, 1.0f, 1.0f, h2l_color(1.0f, 0.0f, 0.0f, 0.0f), H2L_BLEND_ALPHA);
	/* the circuit plate from the screen's left edge, its 640x480 */
	{
		real plate_scale = f.scale * (real)H2L_PLATE_REDUCE;
		real right = f.left + (real)h2l.plate_w * plate_scale;

		h2l_rect(h2l.plate, f.left, f.y, right, f.y + (real)h2l.plate_h * plate_scale, 0.0f, 0.0f, 1.0f, 1.0f,
			h2l_color(fade * 0.6f, 1.0f, 1.0f, 1.0f), H2L_BLEND_ADD);
	}
	/* the logo across the middle, the ticker lines over and under it (across
	the whole screen) */
	for (k = 0; k < H2L_STRIPS; k++)
	{
		real alpha = 0.55f + 0.25f * (real)sin(seconds * 1.7f + (real)k);
		real y = f.y + (188.0f + strip_y[k]) * f.scale;

		h2l_rect(h2l.strips, vx0, y, vx1, y + (real)strip_heights[k] * f.scale, 0.0f, (real)strip_rows[k] / (real)H2L_STRIP_CANVAS_HEIGHT,
			1.0f, (real)(strip_rows[k] + strip_heights[k]) / (real)H2L_STRIP_CANVAS_HEIGHT,
			h2l_color(fade * alpha, 1.0f, 1.0f, 1.0f), H2L_BLEND_ALPHA);
	}
	h2l_units(&f, h2l.logo, 64.0f, 188.0f, (real)(h2l.logo_w * H2L_LOGO_REDUCE), (real)(h2l.logo_h * H2L_LOGO_REDUCE), 0.0f, 0.0f, 1.0f,
		1.0f, h2l_color(fade, 1.0f, 1.0f, 1.0f), H2L_BLEND_ALPHA);
	/* the rings about the percentage: they turn against each other, the
	progress brightening them */
	{
		real cx = 118.0f, cy = 360.0f, half = 62.0f;
		real glow = 0.55f + 0.45f * PIN(progress, 0.0f, 1.0f);

		for (k = 0; k < 2; k++)
		{
			real angle = (k == 0 ? 1.0f : -1.35f) * seconds * 0.9f;
			real c = (real)cos(angle), s = (real)sin(angle), p[4][2];
			int i;

			for (i = 0; i < 4; i++)
			{
				real dx = (i == 0 || i == 3) ? -half : half, dy = i < 2 ? -half : half;

				p[i][0] = f.x + (cx + dx * c - dy * s) * f.scale;
				p[i][1] = f.y + (cy + dx * s + dy * c) * f.scale;
			}
			h2l_quad(h2l.rings[k], p, 0.0f, 0.0f, 1.0f, 1.0f, h2l_color(fade * glow * (k ? 0.7f : 1.0f), 0.45f, 0.66f, 0.95f),
				H2L_BLEND_ADD);
		}
		snprintf(percent_text, sizeof(percent_text), "%ld%%", percent);
		h2l_text(&f, &h2l.title_font, percent_text, cx - 40.0f, cy - 0.5f * (real)(h2l.title_font.ascent + h2l.title_font.descent) * 0.85f * H2L_FS,
			80.0f, 1, 1, blue);
	}
	/* the level: CAMPAIGN or MULTIPLAYER, its name, its description, its picture */
	if (!h2l.menu)
	{
		real text_x = 200.0f, text_w = 190.0f;
		long used;

		h2l_text(&f, &h2l.body_font, h2l.kind, text_x, 292.0f, text_w, 1, 0, blue);
		used = h2l_text(&f, &h2l.title_font, h2l.title, text_x, 306.0f, text_w, 2, 0, white);
		h2l_text(&f, &h2l.body_font, h2l.description,
			text_x, 306.0f + (real)used * (real)(h2l.title_font.ascent + h2l.title_font.descent) * 0.85f * H2L_FS + 8.0f,
			text_w, H2L_LINES, 0, h2l_color(fade * 0.85f, 0.75f, 0.8f, 0.85f));
		if (h2l.picture)
		{
			real px = 432.0f, py = 292.0f, pw = 148.0f, ph = 138.0f;
			pixel32 line = h2l_color(fade * 0.8f, 0.39f, 0.58f, 0.76f);

			h2l_units(&f, h2l.picture, px, py, pw, ph, 0.0f, 0.0f, h2l.picture_u1, h2l.picture_v1, h2l_color(fade, 1.0f, 1.0f, 1.0f),
				H2L_BLEND_ALPHA);
			h2l_units(&f, h2l.white, px - 2.0f, py - 2.0f, pw + 4.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, line, H2L_BLEND_ALPHA);
			h2l_units(&f, h2l.white, px - 2.0f, py + ph + 1.0f, pw + 4.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, line, H2L_BLEND_ALPHA);
			h2l_units(&f, h2l.white, px - 2.0f, py - 2.0f, 1.0f, ph + 4.0f, 0.0f, 0.0f, 1.0f, 1.0f, line, H2L_BLEND_ALPHA);
			h2l_units(&f, h2l.white, px + pw + 1.0f, py - 2.0f, 1.0f, ph + 4.0f, 0.0f, 0.0f, 1.0f, 1.0f, line, H2L_BLEND_ALPHA);
		}
	}
	/* the bar along the foot, and LOADING at its right */
	{
		real bx = 64.0f, bw = 512.0f, by = 452.0f;

		h2l_units(&f, h2l.white, bx, by, bw, 2.0f, 0.0f, 0.0f, 1.0f, 1.0f, h2l_color(fade * 0.25f, 0.39f, 0.58f, 0.76f), H2L_BLEND_ALPHA);
		h2l_units(&f, h2l.white, bx, by - 1.0f, bw * PIN(progress, 0.0f, 1.0f), 4.0f, 0.0f, 0.0f, 1.0f, 1.0f,
			h2l_color(fade, 0.55f, 0.75f, 1.0f), H2L_BLEND_ALPHA);
		h2l_text(&f, &h2l.body_font, "LOADING", bx, by - 20.0f, bw, 1, 2, blue);
	}
	/* (tests: HALO_H2_LOADING_SHOTS=name saves frames about a third and two
	thirds of the way through and the last, name_0 .. name_2) */
	{
		char const *shots = getenv("HALO_H2_LOADING_SHOTS");

		if (shots && shots[0])
		{
			for (k = 0; k < 3; k++)
			{
				if (!h2l.shot_taken[k] && since >= 900 * (unsigned long)k + 600)
				{
					h2l.shot_taken[k] = TRUE;
					snprintf(halo_screenshot_name, 64, "%s_%ld", shots, k);
					break;
				}
			}
		}
	}
}

void h2_loading_end(void)
{
	if (!h2c.active)
		return;
	h2c.active = FALSE;
	h2l_let_go();
	platform_log("h2 loading: up %lu ms, art let go", system_milliseconds() - h2l.started);
}

#pragma pop_macro("fopen")
