/*
H2_MENU_TEXT.INC

The menus' words at the screen's own size (h2_menu.c, which includes this).

A menu font's page holds its glyphs as the font file has them: the Xbox's a
640x480 screen's, drawn two units a pixel, which is 2.25 of a 1080 screen's
pixels and 3 of a 1440 one's. Stretched that far by the texture filter, at
places between pixels, the words came out soft and stepped, their letters'
gaps uneven.

Here a font's glyphs are made again from the player's font file at the size
they are drawn at, one page for each size in use: each glyph resampled
(bicubic; a box as wide as the step where it shrinks) on the grid of the
screen's pixels through its own pen point and baseline - every letter of a
line sits on the same baseline to the pixel -, its edge then steepened to
about a pixel, as an outline drawn at that size has it. A line is laid on whole
pixels: its pen steps by each glyph's advance rounded, so a pair of letters
is the same distance apart wherever it stands, and the rounding's sum is
shared out by the line's justification (a centred line stays centred, a
right-justified one keeps its right end). The texture is read a texel a
pixel.

A size that lasts (the screen's, the main menu's smaller one) gets its page
once it has been drawn a few frames running; one that passes (a screen
flying in) is drawn from the nearest page made, filtered. Without the font
file, or where no page fits, the words are drawn from the menu file's page
as before. HALO_H2_MENU_TEXT=0 turns all of this off.
*/

#ifndef HALO_VITA

enum
{
	H2MT_ENTRIES = 24,
	/* (a size drawn this many frames running is made a page) */
	H2MT_STABLE_FRAMES = 3,
	H2MT_GUTTER = 2,
	H2MT_FONT_INDEX = 0x400,
	H2MT_FONT_GLYPHS = 0x40400,
};

struct h2mt_glyph
{
	unsigned short x, y, width, height;   /* in the page (width 0: not made) */
	short left, top;                      /* its top-left from the pen on the baseline, pixels (down positive) */
};

struct h2mt_entry
{
	char name[32];
	short units;
	real scale;                           /* pixels a unit */
	struct bitmap_data *bitmap;           /* (NULL: not made - yet, or it could not be) */
	boolean failed;
	unsigned short page_width, page_height;
	unsigned long seen, frames;           /* the frame last asked for; how many running */
	struct h2mt_glyph glyphs[H2_MENU_GLYPHS];
};

static struct h2mt_entry h2mt_entries[H2MT_ENTRIES];
/* (a line's justification, set around h2_menu_draw_line: 0 the pen its left end, 1 its middle kept, 2 its right end) */
static short h2_menu_line_anchor;

static boolean h2mt_enabled(void)
{
	static short enabled = NONE;

	if (enabled == NONE)
	{
		char const *value = getenv("HALO_H2_MENU_TEXT");

		enabled = !(value && !strcmp(value, "0"));
	}
	return enabled != 0;
}

static real h2mt_cubic(real x)
{
	/* (Catmull-Rom) */
	x = x < 0.0f ? -x : x;
	if (x < 1.0f)
		return (1.5f * x - 2.5f) * x * x + 1.0f;
	if (x < 2.0f)
		return ((-0.5f * x + 2.5f) * x - 4.0f) * x + 2.0f;
	return 0.0f;
}

/* one axis of a glyph resampled: count_in texels a row of 4 channels, `stride_in` floats from one to the next, to
count_out pixels, the first's left edge at `first` pixels from the origin, the texels' at `origin` texels; `size`
pixels a texel */
static void h2mt_resample(real const *in, long count_in, long stride_in, real *out, long count_out, long stride_out, long first,
	long origin, real size)
{
	real stretch = size < 1.0f ? 1.0f / size : 1.0f, support = 2.0f * stretch;
	long i, j, c;

	for (i = 0; i < count_out; i++)
	{
		real centre = ((real)(first + i) + 0.5f) / size - (real)origin;
		long j0 = (long)floor(centre - support - 0.5f), j1 = (long)ceil(centre + support - 0.5f);
		real sum = 0.0f, value[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

		for (j = j0; j <= j1; j++)
		{
			real weight = h2mt_cubic(((real)j + 0.5f - centre) / stretch);

			sum += weight;
			if (j >= 0 && j < count_in && weight != 0.0f)
			{
				for (c = 0; c < 4; c++)
					value[c] += weight * in[j * stride_in + c];
			}
		}
		for (c = 0; c < 4; c++)
			out[i * stride_out + c] = sum != 0.0f ? value[c] / sum : 0.0f;
	}
}

/* a glyph slot's character (as h2_menu_make.c's pages: 32..127, then the button icons) */
static unsigned long h2mt_character(long slot)
{
	return slot < 96 ? (unsigned long)(H2_MENU_FIRST_GLYPH + slot) : 0xE100UL + (unsigned long)(slot - 96);
}

static unsigned long h2mt_read32(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static unsigned long h2mt_read16(unsigned char const *p)
{
	return (unsigned long)p[0] | ((unsigned long)p[1] << 8);
}

static void h2mt_release(struct h2mt_entry *entry)
{
	if (entry->bitmap)
	{
		rasterizer_bitmap_delete(entry->bitmap);
		free(entry->bitmap);
		entry->bitmap = NULL;
	}
}

/* an entry's page made from the font's file: FALSE if it could not be */
static boolean h2mt_make(struct h2mt_entry *entry, struct h2_menu_file_font const *font)
{
	long size = 0, slot, k;
	unsigned char *data = h2_font_file_read(font->name, &size);
	real texel = (real)MAX(entry->units, 1) * entry->scale;
	/* (the edge's slope: a texel's step, `texel` pixels wide resampled, made about a pixel's) */
	real gain = MAX(1.0f, MIN(4.0f, 1.0f + (texel - 1.0f) * 1.2f));
	long pad = texel > 1.0f ? (long)ceil(texel * 0.75f) + 1 : 2;
	unsigned char *made[H2_MENU_GLYPHS];
	unsigned char *page = NULL;
	long page_width, page_height = 0;
	boolean ok = FALSE, any = FALSE;

	memset(made, 0, sizeof(made));
	memset(entry->glyphs, 0, sizeof(entry->glyphs));
	if (!data)
		return FALSE;
	for (slot = 0; slot < H2_MENU_GLYPHS; slot++)
	{
		struct h2_menu_file_glyph const *g = &font->glyphs[slot];
		struct h2mt_glyph *out = &entry->glyphs[slot];
		unsigned long character = h2mt_character(slot), index, offset, coded;
		unsigned char const *record;
		long w, h, ox, oy, left, right, top, bottom, sw, sh, x, y;
		unsigned short *texels;
		real *source, *across, *both;

		if (!g->width || !g->height || H2MT_FONT_INDEX + 4 * character + 4 > H2MT_FONT_GLYPHS)
			continue;
		index = h2mt_read32(data + H2MT_FONT_INDEX + 4 * character);
		if (index >= (unsigned long)(size - H2MT_FONT_GLYPHS) / 16)
			continue;
		record = data + H2MT_FONT_GLYPHS + 16 * index;
		coded = h2mt_read16(record + 2);
		w = (long)h2mt_read16(record + 4);
		h = (long)h2mt_read16(record + 6);
		ox = (short)h2mt_read16(record + 8);
		oy = (short)h2mt_read16(record + 10);
		offset = h2mt_read32(record + 12);
		/* (the glyph the menu file's page has: another file's is left to the page) */
		if (w != (long)g->width || h != (long)g->height || w > 256 || h > 256 || offset > (unsigned long)size ||
			coded > (unsigned long)size - offset)
		{
			continue;
		}
		left = (long)floor((real)ox * texel) - pad;
		right = (long)ceil((real)(ox + w) * texel) + pad;
		top = (long)floor((real)-oy * texel) - pad;
		bottom = (long)ceil((real)(h - oy) * texel) + pad;
		sw = right - left;
		sh = bottom - top;
		if (sw < 1 || sh < 1 || sw > 1024 || sh > 1024)
			continue;
		texels = malloc((size_t)(w * h) * 2);
		source = malloc((size_t)(w * h) * 4 * sizeof(real));
		across = malloc((size_t)(sw * h) * 4 * sizeof(real));
		both = malloc((size_t)(sw * sh) * 4 * sizeof(real));
		made[slot] = malloc((size_t)(sw * sh) * 4);
		if (texels && source && across && both && made[slot])
		{
			memset(texels, 0, (size_t)(w * h) * 2);
			h2_font_glyph_decode(data + offset, (long)coded, texels, w * h);
			/* (alpha, then blue, green and red times it) */
			for (k = 0; k < w * h; k++)
			{
				real alpha = (real)((texels[k] >> 12) & 0xF) / 15.0f;

				source[4 * k] = alpha;
				source[4 * k + 1] = alpha * (real)(texels[k] & 0xF) / 15.0f;
				source[4 * k + 2] = alpha * (real)((texels[k] >> 4) & 0xF) / 15.0f;
				source[4 * k + 3] = alpha * (real)((texels[k] >> 8) & 0xF) / 15.0f;
			}
			for (y = 0; y < h; y++)
				h2mt_resample(source + 4 * y * w, w, 4, across + 4 * y * sw, sw, 4, left, ox, texel);
			for (x = 0; x < sw; x++)
				h2mt_resample(across + 4 * x, h, 4 * sw, both + 4 * x, sh, 4 * sw, top, -oy, texel);
			for (k = 0; k < sw * sh; k++)
			{
				real alpha = both[4 * k];
				unsigned char *p = made[slot] + 4 * k;
				long c;

				for (c = 0; c < 3; c++)
				{
					real value = alpha > 1.0f / 512.0f ? both[4 * k + 1 + c] / alpha : 1.0f;

					p[c] = (unsigned char)(MAX(0.0f, MIN(1.0f, value)) * 255.0f + 0.5f);
				}
				alpha = (alpha - 0.5f) * gain + 0.5f;
				p[3] = (unsigned char)(MAX(0.0f, MIN(1.0f, alpha)) * 255.0f + 0.5f);
			}
			out->width = (unsigned short)sw;
			out->height = (unsigned short)sh;
			out->left = (short)left;
			out->top = (short)top;
			any = TRUE;
		}
		else if (made[slot])
		{
			free(made[slot]);
			made[slot] = NULL;
		}
		if (texels)
			free(texels);
		if (source)
			free(source);
		if (across)
			free(across);
		if (both)
			free(both);
	}
	h2_font_file_free(data);
	/* (placed in rows: the narrowest page they fit that is no taller than wide, else the widest) */
	for (page_width = 256; any && page_width <= 2048; page_width *= 2)
	{
		long x = H2MT_GUTTER, y = H2MT_GUTTER, row = 0;
		boolean fits = TRUE;

		for (slot = 0; slot < H2_MENU_GLYPHS; slot++)
		{
			struct h2mt_glyph *out = &entry->glyphs[slot];

			if (!out->width)
				continue;
			if ((long)out->width + 2 * H2MT_GUTTER > page_width)
			{
				fits = FALSE;
				break;
			}
			if (x + (long)out->width + H2MT_GUTTER > page_width)
			{
				x = H2MT_GUTTER;
				y += row + H2MT_GUTTER;
				row = 0;
			}
			out->x = (unsigned short)x;
			out->y = (unsigned short)y;
			x += (long)out->width + H2MT_GUTTER;
			row = MAX(row, (long)out->height);
		}
		for (page_height = 1; page_height < y + row + H2MT_GUTTER; page_height *= 2)
			;
		if (fits && (page_height <= page_width || (page_width == 2048 && page_height <= 2048)))
		{
			ok = TRUE;
			break;
		}
	}
	if (ok && (page = malloc((size_t)page_width * page_height * 4)) != NULL)
	{
		/* (white all over, clear: what a filtered read takes in past a glyph's edge) */
		for (k = 0; k < page_width * page_height; k++)
		{
			page[4 * k] = page[4 * k + 1] = page[4 * k + 2] = 0xFF;
			page[4 * k + 3] = 0;
		}
		for (slot = 0; slot < H2_MENU_GLYPHS; slot++)
		{
			struct h2mt_glyph const *out = &entry->glyphs[slot];
			long y;

			for (y = 0; out->width && y < (long)out->height; y++)
				memcpy(page + 4 * ((out->y + y) * page_width + out->x), made[slot] + 4 * y * out->width, (size_t)out->width * 4);
		}
		entry->bitmap = h2_menu_texture_new(font->name, (unsigned short)page_width, (unsigned short)page_height, page, FALSE);
		entry->page_width = (unsigned short)page_width;
		entry->page_height = (unsigned short)page_height;
		free(page);
	}
	for (slot = 0; slot < H2_MENU_GLYPHS; slot++)
	{
		if (made[slot])
			free(made[slot]);
	}
	if (entry->bitmap)
		platform_log("h2 menu: %s's words at %.3f pixels a texel: page %ldx%ld", font->name, texel, page_width, page_height);
	return entry->bitmap != NULL;
}

static short h2mt_units(struct h2_menu_file_font const *font)
{
	return (short)MAX(font->glyphs['A' - H2_MENU_FIRST_GLYPH].scale, 1);
}

/* the page a font's words are drawn from at `scale` pixels a unit: its own once made (*exact), else the nearest made
(NULL: none near enough) */
static struct h2mt_entry *h2mt_entry_find(struct h2_menu_file_font const *font, real scale, boolean *exact)
{
	struct h2mt_entry *entry = NULL, *nearest = NULL, *oldest = NULL;
	short units = h2mt_units(font);
	boolean any_made = FALSE;
	long k;

	*exact = FALSE;
	for (k = 0; k < H2MT_ENTRIES; k++)
	{
		struct h2mt_entry *e = &h2mt_entries[k];

		if (e->name[0] && e->units == units && !strcmp(e->name, font->name))
		{
			if (fabs((double)(e->scale - scale)) <= 0.0005 * (double)scale)
			{
				entry = e;
			}
			if (e->bitmap)
			{
				any_made = TRUE;
				if (!nearest || fabs((double)(e->scale - scale)) < fabs((double)(nearest->scale - scale)))
					nearest = e;
			}
		}
		/* (the one to give up for a new size: the longest not asked for, one not made before one made) */
		if (!oldest || e->seen < oldest->seen || (e->seen == oldest->seen && !e->bitmap && oldest->bitmap))
			oldest = e;
	}
	if (!entry && oldest && (!oldest->name[0] || oldest->seen != h2_menu_frame))
	{
		entry = oldest;
		h2mt_release(entry);
		memset(entry, 0, sizeof(*entry));
		snprintf(entry->name, sizeof(entry->name), "%s", font->name);
		entry->units = units;
		entry->scale = scale;
		entry->seen = h2_menu_frame - 1;
	}
	if (entry)
	{
		if (entry->seen != h2_menu_frame)
		{
			entry->frames = entry->seen + 1 == h2_menu_frame ? entry->frames + 1 : 1;
			entry->seen = h2_menu_frame;
		}
		/* (made when its size has lasted, or at once for a font that has no page yet) */
		if (!entry->bitmap && !entry->failed && (entry->frames >= H2MT_STABLE_FRAMES || !any_made))
			entry->failed = !h2mt_make(entry, font);
		if (entry->bitmap)
		{
			*exact = TRUE;
			return entry;
		}
	}
	if (nearest)
	{
		real ratio = scale / nearest->scale;

		if (ratio < 0.7f || ratio > 2.0f)
			return NULL;
		nearest->seen = h2_menu_frame;
	}
	return nearest;
}

static void h2mt_quad(struct bitmap_data *bitmap, real x0, real y0, real x1, real y1, real u0, real v0, real u1, real v1,
	pixel32 color, boolean point_sampled)
{
	struct dynamic_screen_vertex vertices[4];
	struct rasterizer_dynamic_screen_geometry_parameters parameters;
	short k;

	for (k = 0; k < 4; k++)
	{
		boolean right = ((k + 1) & 2) != 0, bottom = k > 1;

		vertices[k].position.x = right ? x1 : x0;
		vertices[k].position.y = bottom ? y1 : y0;
		vertices[k].texture_coordinates.x = right ? u1 : u0;
		vertices[k].texture_coordinates.y = bottom ? v1 : v0;
		vertices[k].color = color;
	}
	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	parameters.framebuffer_blend_function = H2_MENU_FRAMEBUFFER_ALPHA_BLEND;
	parameters.point_sampled = point_sampled;
	parameters.map[0] = bitmap;
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
}

/* a line drawn from the font's page of this size (h2_menu_draw_line's line): FALSE if there is none, nothing drawn */
static boolean h2mt_draw_line(struct h2_menu_frame const *frame, struct h2_menu_file_font const *font, struct bitmap_data *page,
	char const *text, long length, real pen, real baseline, pixel32 color)
{
	struct h2mt_entry *entry;
	boolean exact;
	real ratio, x, y;
	long k;

	if (!h2mt_enabled() || frame->scale <= 0.0f || !font->name[0])
		return FALSE;
	if (!(entry = h2mt_entry_find(font, frame->scale, &exact)))
		return FALSE;
	ratio = frame->scale / entry->scale;
	x = frame->x + pen * frame->scale;
	y = frame->y - baseline * frame->scale;
	if (exact)
	{
		real exact_width = 0.0f, whole_width = 0.0f;

		/* (the shadow: whole pixels from where its line goes) */
		if (h2_menu_line_shadow)
		{
			x -= H2_MENU_SHADOW_UNITS * frame->scale;
			y -= H2_MENU_SHADOW_UNITS * frame->scale;
		}
		for (k = 0; k < length && text[k]; k++)
		{
			int c = (unsigned char)text[k] - H2_MENU_FIRST_GLYPH;

			if (c >= 0 && c < H2_MENU_GLYPHS)
			{
				exact_width += (real)font->glyphs[c].advance * frame->scale;
				whole_width += (real)floor((real)font->glyphs[c].advance * frame->scale + 0.5f);
			}
		}
		if (h2_menu_line_anchor == 1)
			x += 0.5f * (exact_width - whole_width);
		else if (h2_menu_line_anchor == 2)
			x += exact_width - whole_width;
		x = (real)floor(x + 0.5f);
		y = (real)floor(y + 0.5f);
		if (h2_menu_line_shadow)
		{
			real step = MAX(1.0f, (real)floor(H2_MENU_SHADOW_UNITS * frame->scale + 0.5f));

			x += step;
			y += step;
		}
	}
	for (k = 0; k < length && text[k]; k++)
	{
		int c = (unsigned char)text[k] - H2_MENU_FIRST_GLYPH;
		struct h2_menu_file_glyph const *g;
		struct h2mt_glyph const *made;
		boolean icon;

		if (c < 0 || c >= H2_MENU_GLYPHS)
			continue;
		g = &font->glyphs[c];
		made = &entry->glyphs[c];
		icon = c >= H2_MENU_FIRST_ICON - H2_MENU_FIRST_GLYPH;
		if (g->width && g->height && !(h2_menu_line_shadow && icon))
		{
			/* (a button icon: its own colours, the text's alpha) */
			pixel32 glyph_color = icon ? ((color & 0xFF000000) | 0x00FFFFFF) : color;

			if (made->width)
			{
				/* (a quarter pixel up and left: each pixel's centre well inside its texel, wherever the
				rasterizer puts a pixel's centre) */
				real nudge = exact ? -0.25f : 0.0f;
				real gx = x + (real)made->left * ratio + nudge, gy = y + (real)made->top * ratio + nudge;

				h2mt_quad(entry->bitmap, gx, gy, gx + (real)made->width * ratio, gy + (real)made->height * ratio,
					(real)made->x / (real)entry->page_width, (real)made->y / (real)entry->page_height,
					(real)(made->x + made->width) / (real)entry->page_width, (real)(made->y + made->height) / (real)entry->page_height,
					glyph_color, exact);
			}
			else if (page)
			{
				/* (a glyph the font file does not give as the menu file has it: the page's) */
				real gs = g->scale > 0 ? (real)g->scale : 1.0f;
				real gx = x + (real)g->origin_x * frame->scale, gy = y - (real)g->origin_y * frame->scale;

				h2_menu_quad(page, gx, gy, gx + (real)g->width * gs * frame->scale, gy + (real)g->height * gs * frame->scale,
					(real)g->x / (real)font->page_width, (real)g->y / (real)font->page_height,
					(real)(g->x + g->width) / (real)font->page_width, (real)(g->y + g->height) / (real)font->page_height, glyph_color,
					H2_MENU_FRAMEBUFFER_ALPHA_BLEND);
			}
		}
		x += exact ? (real)floor((real)g->advance * frame->scale + 0.5f) : (real)g->advance * frame->scale;
	}
	return TRUE;
}

#else /* HALO_VITA */

static short h2_menu_line_anchor;

static boolean h2mt_draw_line(struct h2_menu_frame const *frame, struct h2_menu_file_font const *font, struct bitmap_data *page,
	char const *text, long length, real pen, real baseline, pixel32 color)
{
	(void)frame, (void)font, (void)page, (void)text, (void)length, (void)pen, (void)baseline, (void)color;
	return FALSE;
}

#endif
