/*
H2_MENU_MAKE.C

Halo 2's main menu screen, made with its level (a part of h2_level.c, built
alone it is empty): when the map is the main menu's (mainmenu.map), its
main menu screen widget (wgit ui\screens\game_shell\main_menu_screen\
main_menu) and the game shell background's, the list skin its list names
(the shared UI globals' skins, wigl 0x138), the words of its string list
(MCC: kept in the globals' language pack, h2_cache_localized_string), its
bitmaps (each image a bitmap tag of the level, "h2\menu\<bitmap>#<image>",
A8R8G8B8) and its fonts (the player's MCC h2_fonts files, as font_table.txt
lists them: their glyphs a page each, "h2\menu\font <name>") written to the
level's menu file (t:\h2\<map>.h2menu, h2_menu.h), which h2_menu.c draws.

The layouts (MCC's cache, checked against the H2EK's field names for the
same tags):
- wgit: flags 0, screen ID 4, text colour 8 (argb), string list 0x18,
  panes 0x20 (0x4C each: list blocks 0xC, text blocks 0x1C, bitmap blocks
  0x24);
- a list block (0x18): flags, skin index 4, visible items 6, bottom-left 8;
- a text block (0x2C): flags, animation 4, font 0xA, colour 0xC (argb),
  bounds 0x1C (top, left, bottom, right), string id 0x24, depth bias 0x28;
- a bitmap block (0x38): flags, animation 4, blend method 8, initial frame
  0xA, top-left 0xC, texture wraps a second 0x10, bitmap 0x18, depth bias
  0x20, render scale 0x30;
- skin: arrows 4, up and down arrows' offsets 0xC and 0x10, item
  animations 0x14 (0x14 each: flags, period 4, keyframes 8 - 0x14 each, the
  alpha at 4), text blocks 0x1C, bitmap blocks 0x24;
- unic (MCC): each language's first string and count at 0x10 (4 bytes a
  language, English first);
- a font file (h2_fonts): its header at 0x200 (version, ascent, descent,
  leading), each character's glyph's index at 0x400 (4 bytes, 65536 of
  them), the glyphs at 0x40400 (16 bytes: advance, its pixels' size, width,
  height, origin x and y, the pixels' file offset), the pixels run-length
  coded 16-bit A4R4G4B4 (halo2-upstream-work src/font_loading.cpp, the
  decoder function_122610, and src/unknown_1406b0.cpp).
*/

#ifdef H2_LEVEL_INTERNAL

#include "h2_menu.h"

enum
{
	H2M_WGIT_TEXT_COLOR = 0x08,
	H2M_WGIT_STRINGS = 0x18,
	H2M_WGIT_PANES = 0x20,
	H2M_PANE_SIZE = 0x4C,
	H2M_PANE_LISTS = 0x0C,
	H2M_PANE_TEXTS = 0x1C,
	H2M_PANE_BITMAPS = 0x24,
	H2M_LIST_SIZE = 0x18,
	H2M_TEXT_SIZE = 0x2C,
	H2M_BITMAP_SIZE = 0x38,
	H2M_SKIN_ARROWS = 0x04,
	H2M_SKIN_ANIMATIONS = 0x14,
	H2M_SKIN_TEXTS = 0x1C,
	H2M_SKIN_BITMAPS = 0x24,
	H2M_ANIMATION_SIZE = 0x14,
	H2M_WIGL_SKINS = 0x138,
	H2M_UNIC_LANGUAGES = 0x10,
	/* (a font file's) */
	H2M_FONT_HEADER = 0x200,
	H2M_FONT_INDEX = 0x400,
	H2M_FONT_GLYPHS = 0x40400,
	H2M_FONT_PAGE_WIDTH = 512,
	H2M_MAXIMUM_IMAGE = 2048,
};

/* (the made bitmaps, once each) */
static struct
{
	long count;
	struct h2m_image { long bitmap_tag; short image; long made; unsigned short width, height, canvas_width, canvas_height; } images[64];
} h2m;

/* an image of a Halo 2 bitmap made a bitmap tag of the level (A8R8G8B8 on
a power-of-two canvas, swizzled; its own size the corner of it): its index
among the build's bitmaps (NONE: not), its tag's name in path */
H2_ALIGN static long h2m_image(struct build *build, long bitmap_tag, short image, char *path, long path_size,
	unsigned short *width, unsigned short *height, unsigned short *canvas_width, unsigned short *canvas_height)
{
	struct h2_cache *cache = build->cache;
	struct h2_cache_tag t;
	long count, i, made;
	unsigned long images, reference, size, got = 0, w, h, cw, ch, y;
	unsigned char const *header;
	unsigned short format;
	unsigned char *pixels, *canvas, *out;

	snprintf(path, (size_t)path_size, "h2\\menu\\%s#%d", bitmap_tag != NONE ? tag_short_name(h2_cache_tag_name(cache, bitmap_tag)) : "",
		image);
	for (i = 0; i < h2m.count; i++)
	{
		if (h2m.images[i].bitmap_tag == bitmap_tag && h2m.images[i].image == image)
		{
			*width = h2m.images[i].width, *height = h2m.images[i].height;
			*canvas_width = h2m.images[i].canvas_width, *canvas_height = h2m.images[i].canvas_height;
			return h2m.images[i].made;
		}
	}
	if (bitmap_tag == NONE || h2m.count >= (long)NUMBEROF(h2m.images) || !h2_cache_tag_get(cache, bitmap_tag, &t) ||
		!h2_cache_block(cache, t.address + 0x44, IMAGE_SIZE(build), &count, &images) || image < 0 || image >= count ||
		!(header = h2_cache_at(cache, images + IMAGE_SIZE(build) * image, IMAGE_SIZE(build))))
	{
		return NONE;
	}
	w = (unsigned short)read16(header + 4);
	h = (unsigned short)read16(header + 6);
	format = (unsigned short)read16(header + 0xC);
	reference = read32(header + IMAGE_REFERENCE(build));
	size = read32(header + IMAGE_BYTES(build));
	if (!w || !h || w > H2M_MAXIMUM_IMAGE || h > H2M_MAXIMUM_IMAGE || !(format == 10 || format == 11))
	{
		platform_log("h2 menu: %s: image %d %lux%lu format %d not made", h2_cache_tag_name(cache, bitmap_tag), image, w, h, format);
		return NONE;
	}
	if (!(pixels = h2_cache_texture_read(cache, reference, size, &got)) || got < w * h * 4)
	{
		free(pixels);
		return NONE;
	}
	for (cw = 1; cw < w; cw *= 2)
		;
	for (ch = 1; ch < h; ch *= 2)
		;
	canvas = calloc(cw * ch * 4, 1);
	out = malloc(cw * ch * 4);
	if (!canvas || !out)
	{
		free(pixels);
		free(canvas);
		free(out);
		return NONE;
	}
	for (y = 0; y < h; y++)
		memcpy(canvas + 4 * (y * cw), pixels + 4 * (y * w), 4 * w);
	free(pixels);
	/* (X8R8G8B8: opaque) */
	if (format == 10)
	{
		unsigned long k;

		for (k = 0; k < cw * ch; k++)
			canvas[4 * k + 3] = 255;
	}
	swizzle_into(out, canvas, cw, ch, 4);
	free(canvas);
	made = bitmap_made(build, path, (unsigned short)cw, (unsigned short)ch, 11, 0, 0, out, cw * ch * 4);
	if (made == NONE)
		return NONE;
	h2m.images[h2m.count].bitmap_tag = bitmap_tag;
	h2m.images[h2m.count].image = image;
	h2m.images[h2m.count].made = made;
	*width = h2m.images[h2m.count].width = (unsigned short)w;
	*height = h2m.images[h2m.count].height = (unsigned short)h;
	*canvas_width = h2m.images[h2m.count].canvas_width = (unsigned short)cw;
	*canvas_height = h2m.images[h2m.count].canvas_height = (unsigned short)ch;
	h2m.count++;
	return made;
}

/* ---- fonts */

/* (the collection's files are the host's) */
#pragma push_macro("fopen")
#undef fopen
#ifdef __linux__
char *realpath(char const *path, char *resolved);
#endif
void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);

/* the player's h2_fonts folder (HALO_H2_FONTS, else beside the maps folder
the main menu's map is in - the file it links to, a test's maps folder's
links): FALSE if not found */
H2_ALIGN static boolean h2m_fonts_directory(struct build *build, char *out, long out_size)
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
	snprintf(guest, sizeof(guest), "%s%s.map", h2_level_maps_directory(), h2_cache_name(build->cache));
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

/* the font file font_table.txt names for a font (its line, the first 0) */
H2_ALIGN static boolean h2m_font_file(char const *directory, short custom_font, char *name, long name_size)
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

/* a glyph's run-length coded pixels to A4R4G4B4 (count of them; out NULL:
counted only) - halo2-upstream-work's function_122610 */
static unsigned short h2m_font_pixel(long alpha, long color)
{
	return (unsigned short)((((alpha << 1) | (alpha & 1)) << 12) | color);
}

H2_ALIGN static long h2m_font_decode(unsigned char const *source, long size, unsigned short *out, long out_count)
{
	long count = 0, color = 0xFFF;

#define H2M_PUT(v) do { if (count < out_count) out[count] = (unsigned short)(v); count++; } while (0)
	while (size > 0)
	{
		unsigned long code = source[0], type = code >> 6;
		long length = 1, i;

		if (type > 1)
		{
			if (type != 2)
			{
				H2M_PUT(h2m_font_pixel((code >> 3) & 7, color));
				H2M_PUT(h2m_font_pixel(code & 7, color));
			}
			else
			{
				static signed char const runs[8] = { 0, 4, 3, 2, 5, 4, 3, 2 };
				static unsigned char const opaque[8] = { 0, 1, 1, 1, 0, 0, 0, 0 };
				long run = runs[code & 7], pixel = opaque[code & 7] ? (color | 0xF000) : color;

				H2M_PUT(h2m_font_pixel((code >> 3) & 7, color));
				for (i = 0; i < run; i++)
					H2M_PUT(pixel);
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
				H2M_PUT(value);
				length = 3;
			}
			else
			{
				long pixel = h2m_font_pixel(type == 0 ? 0 : 7, color);

				for (i = 0; i < run; i++)
					H2M_PUT(pixel);
			}
		}
		size -= length;
		source += length;
	}
#undef H2M_PUT
	return count;
}

/* a font's glyphs (characters 32..127) made a page (a bitmap tag of the
level) and kept in font: FALSE if not */
H2_ALIGN static boolean h2m_font_make(struct build *build, char const *directory, short custom_font,
	struct h2_menu_file_font *font)
{
	char name[64], path[1200];
	FILE *file;
	unsigned char *data = NULL;
	long size = 0, c, x = 1, y = 1, row = 0, page_height;
	unsigned char *page, *out;

	memset(font, 0, sizeof(*font));
	if (!h2m_font_file(directory, custom_font, name, sizeof(name)))
		return FALSE;
	snprintf(path, sizeof(path), "%s/%s", directory, name);
	if (!(file = fopen(path, "rb")))
		return FALSE;
	if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) > H2M_FONT_GLYPHS && size < 64L * 1024 * 1024 &&
		fseek(file, 0, SEEK_SET) == 0 && (data = malloc((size_t)size)) != NULL &&
		fread(data, 1, (size_t)size, file) != (size_t)size)
	{
		free(data);
		data = NULL;
	}
	fclose(file);
	if (!data)
		return FALSE;
	snprintf(font->name, sizeof(font->name), "%s", name);
	font->custom_font = custom_font;
	font->ascent = read16(data + H2M_FONT_HEADER + 4);
	font->descent = read16(data + H2M_FONT_HEADER + 6);
	font->leading = read16(data + H2M_FONT_HEADER + 8);
	/* (placed on the page in rows: where each goes, then the page's height) */
	for (c = 0; c < H2_MENU_GLYPHS; c++)
	{
		unsigned long index = read32(data + H2M_FONT_INDEX + 4 * (H2_MENU_FIRST_GLYPH + c));
		unsigned char const *g = index < (unsigned long)(size - H2M_FONT_GLYPHS) / 16 ? data + H2M_FONT_GLYPHS + 16 * index : NULL;
		long w = g ? read16(g + 4) : 0, h = g ? read16(g + 6) : 0;

		if (!g || w < 0 || h < 0 || w > 256 || h > 256)
			continue;
		font->glyphs[c].advance = read16(g);
		font->glyphs[c].origin_x = (signed char)g[8];
		font->glyphs[c].origin_y = (signed char)g[10];
		font->glyphs[c].width = (unsigned short)w;
		font->glyphs[c].height = (unsigned short)h;
		if (x + w + 1 > H2M_FONT_PAGE_WIDTH)
		{
			x = 1;
			y += row + 1;
			row = 0;
		}
		font->glyphs[c].x = (unsigned short)x;
		font->glyphs[c].y = (unsigned short)y;
		x += w + 1;
		row = h > row ? h : row;
	}
	for (page_height = 1; page_height < y + row + 1; page_height *= 2)
		;
	page = calloc((size_t)H2M_FONT_PAGE_WIDTH * page_height * 4, 1);
	out = malloc((size_t)H2M_FONT_PAGE_WIDTH * page_height * 4);
	if (!page || !out || page_height > 2048)
	{
		free(page);
		free(out);
		free(data);
		return FALSE;
	}
	for (c = 0; c < H2_MENU_GLYPHS; c++)
	{
		struct h2_menu_file_glyph const *glyph = &font->glyphs[c];
		unsigned long index = read32(data + H2M_FONT_INDEX + 4 * (H2_MENU_FIRST_GLYPH + c));
		unsigned char const *g;
		unsigned long pixels_size, offset;
		long count = (long)glyph->width * glyph->height, k;
		unsigned short *texels;

		if (!count || index >= (unsigned long)(size - H2M_FONT_GLYPHS) / 16)
			continue;
		g = data + H2M_FONT_GLYPHS + 16 * index;
		pixels_size = (unsigned short)read16(g + 2);
		offset = read32(g + 12);
		if (offset > (unsigned long)size || pixels_size > (unsigned long)size - offset || !(texels = calloc((size_t)count, 2)))
			continue;
		h2m_font_decode(data + offset, (long)pixels_size, texels, count);
		for (k = 0; k < count; k++)
		{
			unsigned char *p = page + 4 * ((glyph->y + k / glyph->width) * H2M_FONT_PAGE_WIDTH + glyph->x + k % glyph->width);
			unsigned short v = texels[k];

			p[0] = (unsigned char)((v & 0xF) * 17);
			p[1] = (unsigned char)(((v >> 4) & 0xF) * 17);
			p[2] = (unsigned char)(((v >> 8) & 0xF) * 17);
			p[3] = (unsigned char)(((v >> 12) & 0xF) * 17);
		}
		free(texels);
	}
	free(data);
	swizzle_into(out, page, H2M_FONT_PAGE_WIDTH, (unsigned long)page_height, 4);
	free(page);
	snprintf(font->tag, sizeof(font->tag), "h2\\menu\\font %s", name);
	font->page_width = H2M_FONT_PAGE_WIDTH;
	font->page_height = (unsigned short)page_height;
	return bitmap_made(build, font->tag, H2M_FONT_PAGE_WIDTH, (unsigned short)page_height, 11, 0, 0, out,
		(unsigned long)H2M_FONT_PAGE_WIDTH * page_height * 4) != NONE;
}

#pragma pop_macro("fopen")

/* the menu file's font for a Halo 2 font (made the first time): its index,
0xFF none */
H2_ALIGN static unsigned char h2m_font(struct build *build, struct h2_menu_file *menu, char const *directory, short custom_font)
{
	long i;

	for (i = 0; i < menu->font_count; i++)
	{
		if (menu->fonts[i].custom_font == custom_font)
			return (unsigned char)i;
	}
	if (!directory || menu->font_count >= H2_MENU_MAXIMUM_FONTS ||
		!h2m_font_make(build, directory, custom_font, &menu->fonts[menu->font_count]))
	{
		return 0xFF;
	}
	platform_log("h2 menu: font %d: %s (ascent %d, descent %d, page %dx%d)", custom_font, menu->fonts[menu->font_count].name,
		menu->fonts[menu->font_count].ascent, menu->fonts[menu->font_count].descent, menu->fonts[menu->font_count].page_width,
		menu->fonts[menu->font_count].page_height);
	return (unsigned char)menu->font_count++;
}

/* ---- widgets */

H2_ALIGN static void h2m_bitmaps(struct build *build, struct h2_menu_file *menu, unsigned long blocks, long count, unsigned char layer)
{
	struct h2_cache *cache = build->cache;
	long k;

	for (k = 0; k < count && menu->bitmap_count < H2_MENU_MAXIMUM_BITMAPS; k++)
	{
		unsigned char const *b = h2_cache_at(cache, blocks + H2M_BITMAP_SIZE * k, H2M_BITMAP_SIZE);
		struct h2_menu_file_bitmap *bitmap = &menu->bitmaps[menu->bitmap_count];
		long tag;

		if (!b)
			continue;
		memset(bitmap, 0, sizeof(*bitmap));
		tag = h2_cache_reference(cache, blocks + H2M_BITMAP_SIZE * k + 0x18);
		bitmap->layer = layer;
		bitmap->flags = read32(b);
		bitmap->blend = (unsigned char)read16(b + 8);
		bitmap->frame = read16(b + 0xA);
		bitmap->x = read16(b + 0xC);
		bitmap->y = read16(b + 0xE);
		bitmap->wraps[0] = readf(b + 0x10);
		bitmap->wraps[1] = readf(b + 0x14);
		bitmap->bias = read16(b + 0x20);
		bitmap->scale[0] = readf(b + 0x30);
		bitmap->scale[1] = readf(b + 0x34);
		if (tag == NONE || h2m_image(build, tag, bitmap->frame, bitmap->tag, sizeof(bitmap->tag), &bitmap->width, &bitmap->height,
				&bitmap->canvas_width, &bitmap->canvas_height) == NONE)
		{
			bitmap->tag[0] = 0;
		}
		/* (an item's image for the items not focused: its next one - the
		"swap on relative list position" flag, bit 1) */
		if (layer == H2_MENU_LAYER_ITEM && (bitmap->flags & 2) && tag != NONE)
		{
			unsigned short w, h, cw, ch;

			if (h2m_image(build, tag, (short)(bitmap->frame + 1), bitmap->tag_other, sizeof(bitmap->tag_other), &w, &h, &cw, &ch) == NONE)
				bitmap->tag_other[0] = 0;
		}
		if (bitmap->tag[0])
			menu->bitmap_count++;
	}
}

H2_ALIGN static void h2m_texts(struct build *build, struct h2_menu_file *menu, char const *fonts, unsigned long blocks, long count,
	unsigned char layer)
{
	struct h2_cache *cache = build->cache;
	long k, j;

	for (k = 0; k < count && menu->text_count < H2_MENU_MAXIMUM_TEXTS; k++)
	{
		unsigned char const *b = h2_cache_at(cache, blocks + H2M_TEXT_SIZE * k, H2M_TEXT_SIZE);
		struct h2_menu_file_text *text = &menu->texts[menu->text_count];
		unsigned long string_id;

		if (!b)
			continue;
		memset(text, 0, sizeof(*text));
		text->layer = layer;
		text->flags = read32(b);
		text->custom_font = read16(b + 0xA);
		for (j = 0; j < 4; j++)
		{
			text->color[j] = readf(b + 0xC + 4 * j);
			text->bounds[j] = read16(b + 0x1C + 2 * j);
		}
		string_id = read32(b + 0x24);
		text->bias = read16(b + 0x28);
		if (string_id)
			h2_cache_string(cache, string_id, text->words, sizeof(text->words));
		/* (a screen's text with no words: nothing to draw) */
		if (layer != H2_MENU_LAYER_ITEM && !text->words[0])
			continue;
		text->font = h2m_font(build, menu, fonts, text->custom_font);
		menu->text_count++;
	}
}

/* a screen widget's first pane's bitmaps and texts (and, list wanted, its
list, its skin and its string list's words) into the menu */
H2_ALIGN static boolean h2m_screen(struct build *build, struct h2_menu_file *menu, char const *fonts, char const *name,
	unsigned char layer, boolean list_wanted)
{
	struct h2_cache *cache = build->cache;
	long wgit = h2_cache_tag_find(cache, 'wgit', name), count, k;
	struct h2_cache_tag t;
	unsigned long panes, blocks;
	unsigned char const *p;

	if (wgit == NONE || !h2_cache_tag_get(cache, wgit, &t) ||
		!h2_cache_block(cache, t.address + H2M_WGIT_PANES, H2M_PANE_SIZE, &count, &panes) || count < 1)
	{
		platform_log("h2 menu: no screen %s", name);
		return FALSE;
	}
	if (h2_cache_block(cache, panes + H2M_PANE_BITMAPS, H2M_BITMAP_SIZE, &count, &blocks))
		h2m_bitmaps(build, menu, blocks, count, layer);
	if (h2_cache_block(cache, panes + H2M_PANE_TEXTS, H2M_TEXT_SIZE, &count, &blocks))
		h2m_texts(build, menu, fonts, blocks, count, layer);
	if (!list_wanted)
		return TRUE;
	snprintf(menu->screen, sizeof(menu->screen), "%s", name);
	if ((p = h2_cache_at(cache, t.address + H2M_WGIT_TEXT_COLOR, 16)) != NULL)
	{
		for (k = 0; k < 4; k++)
			menu->text_color[k] = readf(p + 4 * k);
	}
	/* its list and the list's skin (the shared globals' skins, by index) */
	if (h2_cache_block(cache, panes + H2M_PANE_LISTS, H2M_LIST_SIZE, &count, &blocks) && count > 0 &&
		(p = h2_cache_at(cache, blocks, H2M_LIST_SIZE)) != NULL)
	{
		long wigl = NONE, skin = NONE;
		struct h2_cache_tag globals, skin_tag;
		unsigned long skins;
		long skin_count;

		menu->list_flags = read32(p);
		menu->list_skin = read16(p + 4);
		menu->list_visible = read16(p + 6);
		menu->list_x = read16(p + 8);
		menu->list_y = read16(p + 0xA);
		for (k = 0; k < h2_cache_tag_count(cache) && wigl == NONE; k++)
		{
			struct h2_cache_tag c;

			if (h2_cache_tag_get(cache, k, &c) && c.group_tag == 'wigl')
				wigl = k;
		}
		if (wigl != NONE && h2_cache_tag_get(cache, wigl, &globals) &&
			h2_cache_block(cache, globals.address + H2M_WIGL_SKINS, 8, &skin_count, &skins) && menu->list_skin >= 0 &&
			menu->list_skin < skin_count)
		{
			skin = h2_cache_reference(cache, skins + 8 * menu->list_skin);
		}
		if (skin != NONE && h2_cache_tag_get(cache, skin, &skin_tag) && skin_tag.group_tag == 'skin')
		{
			long arrows = h2_cache_reference(cache, skin_tag.address + H2M_SKIN_ARROWS), first_text = menu->text_count;
			unsigned long animations;

			if ((p = h2_cache_at(cache, skin_tag.address + 0xC, 8)) != NULL)
			{
				menu->arrows_up[0] = read16(p), menu->arrows_up[1] = read16(p + 2);
				menu->arrows_down[0] = read16(p + 4), menu->arrows_down[1] = read16(p + 6);
			}
			if (arrows != NONE && h2m_image(build, arrows, 0, menu->arrows_tag, sizeof(menu->arrows_tag), &menu->arrows_width,
					&menu->arrows_height, &menu->arrows_canvas_width, &menu->arrows_canvas_height) == NONE)
			{
				menu->arrows_tag[0] = 0;
			}
			if (h2_cache_block(cache, skin_tag.address + H2M_SKIN_BITMAPS, H2M_BITMAP_SIZE, &count, &blocks))
				h2m_bitmaps(build, menu, blocks, count, H2_MENU_LAYER_ITEM);
			if (h2_cache_block(cache, skin_tag.address + H2M_SKIN_TEXTS, H2M_TEXT_SIZE, &count, &blocks))
				h2m_texts(build, menu, fonts, blocks, count, H2_MENU_LAYER_ITEM);
			/* (an item's height: its texts' bounds') */
			for (k = first_text; k < menu->text_count; k++)
			{
				short height = (short)abs(menu->texts[k].bounds[0] - menu->texts[k].bounds[2]);

				menu->item_height = height > menu->item_height ? height : menu->item_height;
			}
			if (h2_cache_block(cache, skin_tag.address + H2M_SKIN_ANIMATIONS, H2M_ANIMATION_SIZE, &count, &animations))
			{
				for (k = 0; k < count && menu->animation_count < H2_MENU_MAXIMUM_ANIMATIONS; k++)
				{
					unsigned char const *a = h2_cache_at(cache, animations + H2M_ANIMATION_SIZE * k, H2M_ANIMATION_SIZE);
					long frames;
					unsigned long keyframes;
					struct h2_menu_file_animation *animation = &menu->animations[menu->animation_count++];

					animation->alpha[0] = animation->alpha[1] = 1.0f;
					if (!a)
						continue;
					animation->period = (long)read32(a + 4);
					if (h2_cache_block(cache, animations + H2M_ANIMATION_SIZE * k + 8, 0x14, &frames, &keyframes) && frames > 0)
					{
						unsigned char const *f0 = h2_cache_at(cache, keyframes + 4, 4);
						unsigned char const *f1 = h2_cache_at(cache, keyframes + 0x14 * (unsigned long)(frames - 1) + 4, 4);

						if (f0)
							animation->alpha[0] = readf(f0);
						if (f1)
							animation->alpha[1] = readf(f1);
					}
				}
			}
			platform_log("h2 menu: list skin %s: item height %d, %ld animations", h2_cache_tag_name(cache, skin), menu->item_height,
				menu->animation_count);
		}
	}
	/* the list's words: the screen's string list's (MCC: its English
	strings in the globals' language pack), in the order Halo 2's main menu
	lists them (the PC's: no sign out, a quit) */
	{
		static char const *const order[] = { "campaign", "xbox_live", "splitscreen", "systemlink", "settings", "quit" };
		long unic = h2_cache_reference(cache, t.address + H2M_WGIT_STRINGS), first = 0, strings = 0, o;
		struct h2_cache_tag list;

		if (unic != NONE && h2_cache_tag_get(cache, unic, &list) && (p = h2_cache_at(cache, list.address + H2M_UNIC_LANGUAGES, 4)) != NULL)
		{
			first = (unsigned short)read16(p);
			strings = (unsigned short)read16(p + 2);
		}
		for (o = 0; o < (long)NUMBEROF(order) && menu->item_count < H2_MENU_MAXIMUM_ITEMS; o++)
		{
			for (k = 0; k < strings; k++)
			{
				char words[H2_MENU_WORDS], id[32];
				unsigned long string_id = 0;

				if (h2_cache_localized_string(cache, 0, first + k, &string_id, words, sizeof(words)) &&
					h2_cache_string(cache, string_id, id, sizeof(id)) && !strcmp(id, order[o]))
				{
					snprintf(menu->items[menu->item_count], H2_MENU_WORDS, "%s", words);
					snprintf(menu->item_ids[menu->item_count], 32, "%s", id);
					menu->item_count++;
					break;
				}
			}
		}
	}
	return TRUE;
}

/* the menu file made: the main menu's map only */
H2_ALIGN static void h2_menu_make(struct build *build)
{
	struct h2_cache *cache = build->cache;
	struct h2_menu_file *menu;
	char fonts[1024], path[256];
	boolean have_fonts;
	FILE *file;
	long k;

	if (strcmp(h2_cache_scenario_path(cache), "scenarios\\ui\\mainmenu\\mainmenu"))
		return;
	memset(&h2m, 0, sizeof(h2m));
	if (!(menu = calloc(1, sizeof(*menu))))
		return;
	menu->signature = H2_MENU_FILE_SIGNATURE;
	menu->version = H2_MENU_FILE_VERSION;
	have_fonts = h2m_fonts_directory(build, fonts, sizeof(fonts));
	if (!have_fonts)
		platform_log("h2 menu: no h2_fonts folder beside the maps (HALO_H2_FONTS names one): no words drawn");
	/* (the game shell background's behind, when asked for: HALO_H2_MENU_BACKGROUND=1) */
	if (getenv("HALO_H2_MENU_BACKGROUND") && atoi(getenv("HALO_H2_MENU_BACKGROUND")))
	{
		h2m_screen(build, menu, have_fonts ? fonts : NULL, "ui\\screens\\game_shell\\main_menu_screen\\game_shell_background",
			H2_MENU_LAYER_BACKGROUND, FALSE);
	}
	h2m_screen(build, menu, have_fonts ? fonts : NULL, "ui\\screens\\game_shell\\main_menu_screen\\main_menu", H2_MENU_LAYER_SCREEN, TRUE);
	/* (its music: the main menu's looping sound) */
	for (k = 0; k < h2_cache_tag_count(cache); k++)
	{
		struct h2_cache_tag c;

		if (h2_cache_tag_get(cache, k, &c) && c.group_tag == 'lsnd' && strstr(h2_cache_tag_name(cache, k), "main_menu_music"))
		{
			snprintf(menu->music, sizeof(menu->music), "%s", h2_cache_tag_name(cache, k));
			break;
		}
	}
	CreateDirectoryA(H2_LEVEL_FOLDER, NULL);
	snprintf(path, sizeof(path), "%s\\%s.h2menu", H2_LEVEL_FOLDER, h2_cache_name(cache));
	if ((file = fopen(path, "wb")) != NULL)
	{
		fwrite(menu, sizeof(*menu), 1, file);
		fclose(file);
	}
	platform_log("h2 menu: %s: %ld bitmaps (%ld images), %ld texts, %ld items, %ld fonts, list at %d %d (%d visible), music %s (%s)",
		menu->screen, menu->bitmap_count, h2m.count, menu->text_count, menu->item_count, menu->font_count, menu->list_x,
		menu->list_y, menu->list_visible, menu->music[0] ? menu->music : "none", file ? path : "not written");
	free(menu);
}

#else

/* (built alone: nothing - h2_level.c compiles it) */
typedef int h2_menu_make_compiled_in_h2_level;

#endif
