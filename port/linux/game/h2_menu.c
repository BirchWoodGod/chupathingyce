/*
H2_MENU.C

Halo 2's main menu (h2_menu.h): with the dev switch on (HALO_H2_MENU=1)
this engine's main menu asks once for the main menu's level (the player's
mainmenu.map, made by h2_level.c), whose scripts fly the camera through
its scene (h2_scripts.c gives them camera_control and camera_set there);
over it, in place of the HUD, the main menu screen the level's menu file
keeps (h2_menu_make.c) is drawn: its bitmaps (the scrolling tracks, the
title), its list of items in the list skin's bitmaps and font, the focused
one lit as the skin's item animations light it. The controller (or the
arrow keys, Enter and Escape) moves the focus and chooses; an item chosen
is only logged for now, B (Escape) goes back to this engine's main menu.

Halo 2's units: the screen's centre the origin, y up, 960 units the
screen's height (MCC's two to an Xbox pixel) - the width as wide as the
screen's shape makes it; a bitmap's or a font's texel one unit. A screen's
bitmap hangs down from its top-left (the settings screen's upper-left
ornament ul_06 at y 350, its bottom-right br_03 at -50); a list skin's
stands up from its point (the default skin's item background at -4, its
words' bounds -8 to 38 over it); a text's bounds are top, left, bottom,
right; a list's items go down from its point, the first's there, each the
skin's words' height below the one before.
*/

/* ---------- headers */

#include "cseries.h"
#include "h2_menu.h"
#include "game/game.h"
#include "input/input.h"
#include "interface/ui_widget.h"
#include "main/main.h"
#include "rasterizer/rasterizer.h"
#include "render/render.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "bitmaps/bitmap_group.h"
#include "tag_files/tag_files.h"
#include "cseries_windows.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);

/* ---------- constants */

enum
{
	/* (the stick: past this a push, repeated while held) */
	H2_MENU_STICK_PUSH = 20000,
	H2_MENU_REPEAT_FIRST_MS = 400,
	H2_MENU_REPEAT_MS = 150,
	/* (the blend functions: this engine's alpha blend and multiply) */
	H2_MENU_FRAMEBUFFER_ALPHA_BLEND = 0,
	H2_MENU_FRAMEBUFFER_MULTIPLY = 1,
};

enum
{
	_h2_menu_up = 0,
	_h2_menu_down,
	_h2_menu_accept,
	_h2_menu_back,
	NUMBER_OF_H2_MENU_INPUTS
};

/* ---------- globals */

static struct
{
	long scenario_index;        /* the level the file was read for (NONE none) */
	boolean loaded;
	struct h2_menu_file *file;
	long bitmap_tags[H2_MENU_MAXIMUM_BITMAPS];
	long bitmap_other_tags[H2_MENU_MAXIMUM_BITMAPS];
	long font_tags[H2_MENU_MAXIMUM_FONTS];
	long arrows_tag;
	long focus;
	unsigned long focus_time;   /* (when the focus came to it: its animation) */
	unsigned long start_time;
	boolean held[NUMBER_OF_H2_MENU_INPUTS];
	unsigned long next_repeat[NUMBER_OF_H2_MENU_INPUTS];
	boolean asked;              /* (the main menu asked for the level once) */
	boolean leaving;
} h2_menu = { NONE };

/* ---------- private code */

boolean h2_menu_wanted(void)
{
	static int wanted = -1;

	if (wanted < 0)
	{
		char const *value = getenv("HALO_H2_MENU");

		wanted = value && *value && strcmp(value, "0") != 0;
	}
	return wanted != 0;
}

boolean h2_menu_scene(void)
{
	char const *name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;

	return name && !strcmp(name, "h2\\mainmenu");
}

/* the level's menu file read (once a level) */
static void h2_menu_load(void)
{
	char path[256];
	FILE *file;
	long k;

	if (h2_menu.scenario_index == global_scenario_index)
		return;
	h2_menu.scenario_index = global_scenario_index;
	h2_menu.loaded = FALSE;
	h2_menu.focus = 0;
	h2_menu.start_time = h2_menu.focus_time = system_milliseconds();
	h2_menu.leaving = FALSE;
	memset(h2_menu.held, 0, sizeof(h2_menu.held));
	if (!h2_menu.file && !(h2_menu.file = malloc(sizeof(*h2_menu.file))))
		return;
	snprintf(path, sizeof(path), "t:\\h2\\%s.h2menu", tag_get_name(global_scenario_index) + 3);
	if (!(file = fopen(path, "rb")))
	{
		platform_log("h2 menu: no %s", path);
		return;
	}
	if (fread(h2_menu.file, sizeof(*h2_menu.file), 1, file) == 1 && h2_menu.file->signature == H2_MENU_FILE_SIGNATURE &&
		h2_menu.file->version == H2_MENU_FILE_VERSION && h2_menu.file->bitmap_count >= 0 &&
		h2_menu.file->bitmap_count <= H2_MENU_MAXIMUM_BITMAPS && h2_menu.file->text_count >= 0 &&
		h2_menu.file->text_count <= H2_MENU_MAXIMUM_TEXTS && h2_menu.file->item_count >= 0 &&
		h2_menu.file->item_count <= H2_MENU_MAXIMUM_ITEMS && h2_menu.file->font_count >= 0 &&
		h2_menu.file->font_count <= H2_MENU_MAXIMUM_FONTS && h2_menu.file->animation_count >= 0 &&
		h2_menu.file->animation_count <= H2_MENU_MAXIMUM_ANIMATIONS)
	{
		struct h2_menu_file *f = h2_menu.file;

		for (k = 0; k < f->bitmap_count; k++)
		{
			f->bitmaps[k].tag[sizeof(f->bitmaps[k].tag) - 1] = 0;
			f->bitmaps[k].tag_other[sizeof(f->bitmaps[k].tag_other) - 1] = 0;
			h2_menu.bitmap_tags[k] = f->bitmaps[k].tag[0] ? tag_loaded('bitm', f->bitmaps[k].tag) : NONE;
			h2_menu.bitmap_other_tags[k] = f->bitmaps[k].tag_other[0] ? tag_loaded('bitm', f->bitmaps[k].tag_other) : NONE;
		}
		for (k = 0; k < f->font_count; k++)
		{
			f->fonts[k].tag[sizeof(f->fonts[k].tag) - 1] = 0;
			h2_menu.font_tags[k] = tag_loaded('bitm', f->fonts[k].tag);
		}
		for (k = 0; k < f->text_count; k++)
			f->texts[k].words[H2_MENU_WORDS - 1] = 0;
		for (k = 0; k < f->item_count; k++)
		{
			f->items[k][H2_MENU_WORDS - 1] = 0;
			f->item_ids[k][31] = 0;
		}
		f->arrows_tag[sizeof(f->arrows_tag) - 1] = 0;
		h2_menu.arrows_tag = f->arrows_tag[0] ? tag_loaded('bitm', f->arrows_tag) : NONE;
		h2_menu.loaded = TRUE;
		platform_log("h2 menu: %s: %ld bitmaps, %ld texts, %ld items, %ld fonts", f->screen, f->bitmap_count, f->text_count,
			f->item_count, f->font_count);
	}
	fclose(file);
}

/* ---- drawing */

/* the screen's frame: its origin (the centre) and pixels a unit */
struct h2_menu_frame
{
	real x, y, scale;
	real left, right;           /* (the screen's edges, in pixels) */
};

static void h2_menu_frame_get(struct h2_menu_frame *frame)
{
	real width = (real)(render.camera.viewport_bounds.x1 - render.camera.viewport_bounds.x0);
	real height = (real)(render.camera.viewport_bounds.y1 - render.camera.viewport_bounds.y0);

	frame->scale = height / 960.0f;
	frame->x = (real)render.camera.viewport_bounds.x0 + 0.5f * width;
	frame->y = (real)render.camera.viewport_bounds.y0 + 0.5f * height;
	frame->left = (real)render.camera.viewport_bounds.x0;
	frame->right = (real)render.camera.viewport_bounds.x1;
}

static pixel32 h2_menu_color(real alpha, real red, real green, real blue)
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

/* a rectangle of a bitmap (u0..u1, v0..v1) over the screen's x0..x1,
y0..y1 (h2_hud.c's quad) */
static void h2_menu_quad(struct bitmap_data *bitmap, real x0, real y0, real x1, real y1, real u0, real v0, real u1, real v1,
	pixel32 color, short blend)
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
	parameters.framebuffer_blend_function = blend;
	parameters.map[0] = bitmap;
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
}

static struct bitmap_data *h2_menu_bitmap(long tag)
{
	return tag != NONE ? bitmap_group_get_bitmap_from_sequence(tag, 0, 0) : NULL;
}

/* a bitmap widget, its top-left at (x, y) units, alpha its; one that
scrolls (texture wraps a second) drawn in two pieces where it wraps */
static void h2_menu_draw_bitmap(struct h2_menu_frame const *frame, struct h2_menu_file_bitmap const *b, long tag, real x, real y,
	real alpha, real seconds)
{
	struct bitmap_data *bitmap = h2_menu_bitmap(tag);
	real sx = b->scale[0] > 0.0f ? b->scale[0] : 1.0f, sy = b->scale[1] > 0.0f ? b->scale[1] : 1.0f;
	real u1 = b->canvas_width ? (real)b->width / (real)b->canvas_width : 1.0f;
	real v1 = b->canvas_height ? (real)b->height / (real)b->canvas_height : 1.0f;
	real x0 = frame->x + x * frame->scale, y0 = frame->y - y * frame->scale;
	real x1 = x0 + (real)b->width * sx * frame->scale, y1 = y0 + (real)b->height * sy * frame->scale;
	short blend = b->blend == H2_MENU_BLEND_MULTIPLY ? H2_MENU_FRAMEBUFFER_MULTIPLY : H2_MENU_FRAMEBUFFER_ALPHA_BLEND;
	pixel32 color = h2_menu_color(alpha, 1.0f, 1.0f, 1.0f);
	real shift;

	if (!bitmap || alpha <= 0.0f)
		return;
	shift = b->wraps[0] * seconds;
	shift -= (real)floor(shift);
	if (shift <= 0.0f || u1 < 1.0f)
	{
		h2_menu_quad(bitmap, x0, y0, x1, y1, 0.0f, 0.0f, u1, v1, color, blend);
		return;
	}
	/* (scrolling left: the texture's part from shift to its end, then its
	start to shift) */
	{
		real split = x0 + (x1 - x0) * (1.0f - shift);

		h2_menu_quad(bitmap, x0, y0, split, y1, shift, 0.0f, 1.0f, v1, color, blend);
		h2_menu_quad(bitmap, split, y0, x1, y1, 0.0f, 0.0f, shift, v1, color, blend);
	}
}

/* a text's width in units */
static real h2_menu_text_width(struct h2_menu_file_font const *font, char const *text)
{
	real width = 0.0f;

	for (; *text; text++)
	{
		int c = (unsigned char)*text - H2_MENU_FIRST_GLYPH;

		if (c >= 0 && c < H2_MENU_GLYPHS)
			width += (real)font->glyphs[c].advance;
	}
	return width;
}

/* a text drawn in its bounds (units, the item's origin added), justified
as its flags say (bit 0 left, bit 1 right, else centred), its top the
bounds' */
static void h2_menu_draw_text(struct h2_menu_frame const *frame, struct h2_menu_file_text const *t, char const *text, real x, real y,
	real alpha)
{
	struct h2_menu_file_font const *font;
	struct bitmap_data *page;
	real left, right, top, pen, baseline;
	pixel32 color;

	if (!text || !text[0] || t->font >= h2_menu.file->font_count)
		return;
	font = &h2_menu.file->fonts[t->font];
	if (!(page = h2_menu_bitmap(h2_menu.font_tags[t->font])) || !font->page_width || !font->page_height)
		return;
	left = (real)(t->bounds[1] < t->bounds[3] ? t->bounds[1] : t->bounds[3]);
	right = (real)(t->bounds[1] < t->bounds[3] ? t->bounds[3] : t->bounds[1]);
	top = (real)(t->bounds[0] > t->bounds[2] ? t->bounds[0] : t->bounds[2]);
	if (t->flags & 1)
		pen = left;
	else if (t->flags & 2)
		pen = right - h2_menu_text_width(font, text);
	else
		pen = 0.5f * (left + right - h2_menu_text_width(font, text));
	pen += x;
	baseline = y + top - (real)font->ascent;
	color = h2_menu_color(alpha * t->color[0], t->color[1], t->color[2], t->color[3]);
	for (; *text; text++)
	{
		int c = (unsigned char)*text - H2_MENU_FIRST_GLYPH;
		struct h2_menu_file_glyph const *g;

		if (c < 0 || c >= H2_MENU_GLYPHS)
			continue;
		g = &font->glyphs[c];
		if (g->width && g->height)
		{
			real gx = frame->x + (pen - (real)g->origin_x) * frame->scale;
			real gy = frame->y - (baseline + (real)g->origin_y) * frame->scale;

			h2_menu_quad(page, gx, gy, gx + (real)g->width * frame->scale, gy + (real)g->height * frame->scale,
				(real)g->x / (real)font->page_width, (real)g->y / (real)font->page_height,
				(real)(g->x + g->width) / (real)font->page_width, (real)(g->y + g->height) / (real)font->page_height, color,
				H2_MENU_FRAMEBUFFER_ALPHA_BLEND);
		}
		pen += (real)g->advance;
	}
}

/* an item's alpha: the skin's item animations - the focused item's fade in
(the first), then its glow; the others' the third's */
static real h2_menu_item_alpha(boolean focused, unsigned long now)
{
	struct h2_menu_file const *f = h2_menu.file;

	if (f->animation_count < 3)
		return focused ? 1.0f : 0.5f;
	if (focused)
	{
		struct h2_menu_file_animation const *in = &f->animations[0];
		real t = in->period > 0 ? (real)(now - h2_menu.focus_time) / (real)in->period : 1.0f;

		return t >= 1.0f ? in->alpha[1] : in->alpha[0] + (in->alpha[1] - in->alpha[0]) * t;
	}
	return f->animations[2].alpha[1];
}

/* the widgets of a layer, in their depth bias' order (the lowest first) */
static void h2_menu_draw_layer(struct h2_menu_frame const *frame, unsigned char layer, real seconds)
{
	struct h2_menu_file const *f = h2_menu.file;
	short bias, lowest = 32767, highest = -32768;
	long k;

	for (k = 0; k < f->bitmap_count; k++)
	{
		if (f->bitmaps[k].layer == layer)
		{
			lowest = f->bitmaps[k].bias < lowest ? f->bitmaps[k].bias : lowest;
			highest = f->bitmaps[k].bias > highest ? f->bitmaps[k].bias : highest;
		}
	}
	for (bias = lowest; bias <= highest && highest - lowest < 64; bias++)
	{
		for (k = 0; k < f->bitmap_count; k++)
		{
			if (f->bitmaps[k].layer == layer && f->bitmaps[k].bias == bias)
				h2_menu_draw_bitmap(frame, &f->bitmaps[k], h2_menu.bitmap_tags[k], f->bitmaps[k].x, f->bitmaps[k].y, 1.0f, seconds);
		}
	}
	for (k = 0; k < f->text_count; k++)
	{
		if (f->texts[k].layer == layer)
			h2_menu_draw_text(frame, &f->texts[k], f->texts[k].words, 0.0f, 0.0f, 1.0f);
	}
}

/* the list: each item its skin's bitmaps (the focused one's image, the
others' their own) and texts at its place, the first item's the list's */
static void h2_menu_draw_list(struct h2_menu_frame const *frame, unsigned long now, real seconds)
{
	struct h2_menu_file const *f = h2_menu.file;
	long count = f->item_count, visible = f->list_visible > 0 ? f->list_visible : count, first = 0, i, k;
	real height = f->item_height > 0 ? (real)f->item_height : 50.0f;

	if (count > visible)
	{
		first = h2_menu.focus - visible + 1;
		first = first < 0 ? 0 : first > count - visible ? count - visible : first;
		count = visible;
	}
	for (i = 0; i < count; i++)
	{
		long item = first + i;
		boolean focused = item == h2_menu.focus;
		real alpha = h2_menu_item_alpha(focused, now);
		real x = (real)f->list_x, y = (real)f->list_y - (real)i * height;
		short bias, lowest = 32767, highest = -32768;

		for (k = 0; k < f->bitmap_count; k++)
		{
			if (f->bitmaps[k].layer == H2_MENU_LAYER_ITEM)
			{
				lowest = f->bitmaps[k].bias < lowest ? f->bitmaps[k].bias : lowest;
				highest = f->bitmaps[k].bias > highest ? f->bitmaps[k].bias : highest;
			}
		}
		for (bias = lowest; bias <= highest && highest - lowest < 64; bias++)
		{
			for (k = 0; k < f->bitmap_count; k++)
			{
				struct h2_menu_file_bitmap const *b = &f->bitmaps[k];
				long tag = focused || !(b->flags & 2) ? h2_menu.bitmap_tags[k] : h2_menu.bitmap_other_tags[k];

				if (b->layer == H2_MENU_LAYER_ITEM && b->bias == bias && tag != NONE)
				{
					real tall = (real)b->height * (b->scale[1] > 0.0f ? b->scale[1] : 1.0f);

					h2_menu_draw_bitmap(frame, b, tag, x + (real)b->x, y + (real)b->y + tall, alpha, seconds);
				}
			}
		}
		/* (its texts: the second - dark - under the first, its shadow) */
		for (k = f->text_count - 1; k >= 0; k--)
		{
			if (f->texts[k].layer == H2_MENU_LAYER_ITEM)
				h2_menu_draw_text(frame, &f->texts[k], f->items[item], x, y, alpha);
		}
	}
}

/* ---- the controller */

static boolean h2_menu_input_down(short input)
{
	struct gamepad_state const *pad = input_has_gamepad(0) ? input_get_gamepad_state(0) : NULL;
	boolean down = FALSE;

	switch (input)
	{
		case _h2_menu_up:
			down = (pad && (pad->buttons[_gamepad_binary_button_dpad_up] || pad->sticks[_gamepad_stick_left].y > H2_MENU_STICK_PUSH)) ||
				input_key_is_down(_key_up_arrow);
			break;
		case _h2_menu_down:
			down = (pad && (pad->buttons[_gamepad_binary_button_dpad_down] || pad->sticks[_gamepad_stick_left].y < -H2_MENU_STICK_PUSH)) ||
				input_key_is_down(_key_down_arrow);
			break;
		case _h2_menu_accept:
			down = (pad && (pad->buttons[_gamepad_analog_button_a] || pad->buttons[_gamepad_binary_button_start])) ||
				input_key_is_down(_key_return);
			break;
		case _h2_menu_back:
			down = (pad && (pad->buttons[_gamepad_analog_button_b] || pad->buttons[_gamepad_binary_button_back])) ||
				input_key_is_down(_key_escape);
			break;
	}
	return down;
}

/* a press (its first frame down, then repeated while held: up and down) */
static boolean h2_menu_pressed(short input, unsigned long now)
{
	boolean down = h2_menu_input_down(input), pressed = FALSE;

	if (down && !h2_menu.held[input])
	{
		pressed = TRUE;
		h2_menu.next_repeat[input] = now + H2_MENU_REPEAT_FIRST_MS;
	}
	else if (down && (input == _h2_menu_up || input == _h2_menu_down) && (long)(now - h2_menu.next_repeat[input]) >= 0)
	{
		pressed = TRUE;
		h2_menu.next_repeat[input] = now + H2_MENU_REPEAT_MS;
	}
	h2_menu.held[input] = down;
	return pressed;
}

static void h2_menu_update(unsigned long now)
{
	struct h2_menu_file const *f = h2_menu.file;
	long count = f->item_count;
	boolean wraps = (f->list_flags & 2) != 0;

	if (count < 1 || h2_menu.leaving)
		return;
	if (h2_menu_pressed(_h2_menu_up, now))
	{
		long focus = h2_menu.focus > 0 ? h2_menu.focus - 1 : wraps ? count - 1 : 0;

		if (focus != h2_menu.focus)
		{
			h2_menu.focus = focus;
			h2_menu.focus_time = now;
			platform_log("h2 menu: focus %s", f->item_ids[focus]);
		}
	}
	if (h2_menu_pressed(_h2_menu_down, now))
	{
		long focus = h2_menu.focus < count - 1 ? h2_menu.focus + 1 : wraps ? 0 : count - 1;

		if (focus != h2_menu.focus)
		{
			h2_menu.focus = focus;
			h2_menu.focus_time = now;
			platform_log("h2 menu: focus %s", f->item_ids[focus]);
		}
	}
	if (h2_menu_pressed(_h2_menu_accept, now))
	{
		/* (no screen behind any item yet: each one's choice logged) */
		platform_log("h2 menu: %s chosen (\"%s\"): nothing behind it yet", f->item_ids[h2_menu.focus], f->items[h2_menu.focus]);
	}
	if (h2_menu_pressed(_h2_menu_back, now))
	{
		platform_log("h2 menu: back: this engine's main menu");
		h2_menu.leaving = TRUE;
		main_goto_main_menu();
	}
}

/* ---------- public code */

int h2_menu_draw(void)
{
	struct h2_menu_frame frame;
	unsigned long now = system_milliseconds();
	real seconds;

	if (!h2_menu_scene())
		return FALSE;
	h2_menu_load();
	if (!h2_menu.loaded)
		return TRUE;
	seconds = (real)(now - h2_menu.start_time) / 1000.0f;
	h2_menu_update(now);
	h2_menu_frame_get(&frame);
	h2_menu_draw_layer(&frame, H2_MENU_LAYER_BACKGROUND, seconds);
	h2_menu_draw_layer(&frame, H2_MENU_LAYER_SCREEN, seconds);
	h2_menu_draw_list(&frame, now, seconds);
	return TRUE;
}

void h2_menu_main_menu_update(void)
{
	static unsigned long main_menu_since;

	if (h2_menu.asked || !h2_menu_wanted() || !main_menu_is_active())
	{
		main_menu_since = 0;
		return;
	}
	/* (once this engine's main menu has been up a moment: its own start,
	and the scripted tests' presses, which begin from it, done first) */
	if (!main_menu_since)
		main_menu_since = system_milliseconds() | 1;
	if (system_milliseconds() - main_menu_since < 2500)
		return;
	h2_menu.asked = TRUE;
	platform_log("h2 menu: Halo 2's main menu asked for (HALO_H2_MENU)");
	main_set_map_name("scenarios\\ui\\mainmenu\\mainmenu");
}

