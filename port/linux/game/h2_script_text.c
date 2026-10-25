/*
H2_SCRIPT_TEXT.C

port: the text a Halo 2 level's scripts show (h2_scripts.c): the training
prompts (hud_set_training_text, hud_show_training_text), the objectives
(objectives_show_up_to, objectives_finish_up_to) and the cinematics'
subtitles (cinematic_subtitle), read from the player's own map as the
level loads and drawn on the HUD (hud.c, after the messages).

Where MCC's Halo 2 keeps its text (read from the owner's 01a_tutorial.map):
the globals tag (matg) holds a language pack a language, 0x1C each from
0x188 - the strings' count at +8, their data's size +0xC, the file offsets
of their index (+0x10: a string id and the string's offset in the data, 8
bytes each) and of their data (+0x14: UTF-8, each ending with a 0); English
is the first. A multilingual unicode string list (unic, the scenario's
objectives at 0x3B8) names a run of the pack's strings for each language
(at 0x10, 4 bytes a language: its first and how many). Button glyphs are
the font's private characters (U+E000 on): left out here (this engine's
fonts have none), the words around them kept.

Nothing of Halo 2's text is kept in the code: it is read at run time.
*/

/* ---------- headers */

#include "cseries.h"
#include "h2_scripts.h"
#include "h2_cache.h"
#include "game/game.h"
#include "render/render.h"
#include "text/draw_string.h"
#include "interface/interface.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#undef malloc
#undef free
#undef realloc
#undef calloc

#define H2_ALIGN __attribute__((force_align_arg_pointer))

void platform_log(char const *format, ...);
long game_time_get(void);
long hud_get_font_index(void);
void rasterizer_draw_unicode_string(rectangle2d const *bounds, rectangle2d const *clip, point2d *cursor_reference, short height_adjust,
	wchar_t const *string);
boolean cinematic_in_progress(void);

/* ---------- constants */

enum
{
	MATG_LANGUAGE_PACKS = 0x188,
	LANGUAGE_PACK_COUNT = 8,
	LANGUAGE_PACK_SIZE = 0x1C,
	SCENARIO_OBJECTIVES = 0x3B8,
	UNIC_RUNS = 0x10,
	MAXIMUM_STRINGS = 8192,
	MAXIMUM_DATA = 4 * 1024 * 1024,
	TEXT_CHARACTERS = 512,
	OBJECTIVE_TICKS = 6 * 30,
	FADE_TICKS = 15,
};

/* ---------- globals */

static struct
{
	boolean loaded;
	long count;
	unsigned long *index;     /* string id, offset: 2 a string */
	char *data;
	unsigned long data_size;
	char *names;              /* each string's string id's name, 0-ended, one after another */
	unsigned long *name_offsets;
	long objectives_first, objectives_count;

	wchar_t training[TEXT_CHARACTERS];
	boolean training_shown;
	wchar_t subtitle[TEXT_CHARACTERS];
	long subtitle_until;
	wchar_t objective[TEXT_CHARACTERS];
	long objective_until;
	long objectives_shown;
} h2_text;

/* ---------- private code */

/* a string's UTF-8 as this engine's text (16-bit), its glyphs left out and
the spaces around them made one */
static void text_from_utf8(char const *utf8, wchar_t *out, long out_size)
{
	unsigned char const *p = (unsigned char const *)utf8;
	long n = 0;

	while (*p && n < out_size - 1)
	{
		unsigned long c;

		if (*p < 0x80)
			c = *p++;
		else if ((*p & 0xE0) == 0xC0 && p[1])
			c = ((unsigned long)(p[0] & 0x1F) << 6) | (p[1] & 0x3F), p += 2;
		else if ((*p & 0xF0) == 0xE0 && p[1] && p[2])
			c = ((unsigned long)(p[0] & 0x0F) << 12) | ((unsigned long)(p[1] & 0x3F) << 6) | (p[2] & 0x3F), p += 3;
		else
		{
			p++;
			continue;
		}
		if (c >= 0xE000 && c <= 0xF8FF)
			continue;
		if (c == '\r')
			continue;
		if (c == ' ' && (n == 0 || out[n - 1] == ' ' || out[n - 1] == '\n'))
			continue;
		out[n++] = (wchar_t)(c > 0xFFFF ? '?' : c);
	}
	while (n > 0 && (out[n - 1] == ' ' || out[n - 1] == '\n'))
		n--;
	out[n] = 0;
}

static char const *string_text(long i)
{
	unsigned long offset = h2_text.index[2 * i + 1];

	return offset < h2_text.data_size && memchr(h2_text.data + offset, 0, h2_text.data_size - offset) ? h2_text.data + offset : NULL;
}

/* the English string named name (its string id's name), NULL if none */
static char const *string_named(char const *name)
{
	long i;

	if (!h2_text.loaded || !name)
		return NULL;
	for (i = 0; i < h2_text.count; i++)
	{
		if (!strcmp(h2_text.names + h2_text.name_offsets[i], name))
			return string_text(i);
	}
	return NULL;
}

/* ---------- public code */

H2_ALIGN void h2_script_text_load(struct h2_cache *cache)
{
	long matg, scenario, objectives, i;
	struct h2_cache_tag tag;
	unsigned char const *pack;
	unsigned long index_offset, data_offset, names_size = 0, names_used = 0;
	void const *bytes;

	h2_script_text_unload();
	if (!cache || !h2_cache_is_mcc(cache))
		return;
	matg = h2_cache_tag_find(cache, 'matg', "globals\\globals");
	if (matg == NONE || !h2_cache_tag_get(cache, matg, &tag) ||
		!(pack = h2_cache_at(cache, tag.address + MATG_LANGUAGE_PACKS, LANGUAGE_PACK_SIZE)))
	{
		platform_log("h2 text: no globals' language pack");
		return;
	}
	memcpy(&h2_text.count, pack + 8, 4);
	memcpy(&h2_text.data_size, pack + 0xC, 4);
	memcpy(&index_offset, pack + 0x10, 4);
	memcpy(&data_offset, pack + 0x14, 4);
	if (h2_text.count <= 0 || h2_text.count > MAXIMUM_STRINGS || !h2_text.data_size || h2_text.data_size > MAXIMUM_DATA)
	{
		platform_log("h2 text: the language pack has %ld strings, %lu bytes: not read", h2_text.count, h2_text.data_size);
		h2_text.count = 0;
		return;
	}
	h2_text.index = malloc(8 * (size_t)h2_text.count);
	h2_text.data = malloc(h2_text.data_size + 1);
	h2_text.name_offsets = malloc(sizeof(unsigned long) * (size_t)h2_text.count);
	names_size = 48 * (unsigned long)h2_text.count;
	h2_text.names = malloc(names_size);
	if (!h2_text.index || !h2_text.data || !h2_text.name_offsets || !h2_text.names ||
		!(bytes = h2_cache_file_bytes(cache, index_offset, 8 * (unsigned long)h2_text.count)))
	{
		h2_script_text_unload();
		return;
	}
	memcpy(h2_text.index, bytes, 8 * (size_t)h2_text.count);
	/* (the data a piece at a time: the file is inflated in pieces) */
	for (i = 0; i < (long)h2_text.data_size;)
	{
		unsigned long piece = h2_text.data_size - (unsigned long)i > 0x8000 ? 0x8000 : h2_text.data_size - (unsigned long)i;

		if (!(bytes = h2_cache_file_bytes(cache, data_offset + (unsigned long)i, piece)))
		{
			h2_script_text_unload();
			return;
		}
		memcpy(h2_text.data + i, bytes, piece);
		i += (long)piece;
	}
	h2_text.data[h2_text.data_size] = 0;
	for (i = 0; i < h2_text.count; i++)
	{
		char name[256];
		unsigned long length;

		if (!h2_cache_string(cache, h2_text.index[2 * i], name, sizeof(name)))
			name[0] = 0;
		length = (unsigned long)strlen(name) + 1;
		if (names_used + length > names_size)
		{
			char *grown = realloc(h2_text.names, 2 * names_size + length);

			if (!grown)
				break;
			h2_text.names = grown;
			names_size = 2 * names_size + length;
		}
		memcpy(h2_text.names + names_used, name, length);
		h2_text.name_offsets[i] = names_used;
		names_used += length;
	}
	for (; i < h2_text.count; i++)
		h2_text.name_offsets[i] = 0;
	/* the objectives: the scenario's list's English run */
	scenario = h2_cache_scenario_tag(cache);
	if (h2_cache_tag_get(cache, scenario, &tag) && (objectives = h2_cache_reference(cache, tag.address + SCENARIO_OBJECTIVES)) != NONE &&
		h2_cache_tag_get(cache, objectives, &tag))
	{
		unsigned char const *run = h2_cache_at(cache, tag.address + UNIC_RUNS, 4);

		if (run)
		{
			unsigned short first, count;

			memcpy(&first, run, 2);
			memcpy(&count, run + 2, 2);
			if ((long)first + count <= h2_text.count)
				h2_text.objectives_first = first, h2_text.objectives_count = count;
		}
	}
	h2_text.loaded = TRUE;
	platform_log("h2 text: %ld strings (%lu KB), %ld objectives", h2_text.count, h2_text.data_size / 1024, h2_text.objectives_count);
}

void h2_script_text_unload(void)
{
	free(h2_text.index);
	free(h2_text.data);
	free(h2_text.names);
	free(h2_text.name_offsets);
	memset(&h2_text, 0, sizeof(h2_text));
}

/* hud_set_training_text: the string named; FALSE if none */
boolean h2_script_text_training(char const *name)
{
	char const *text = string_named(name);

	if (!text)
	{
		h2_text.training[0] = 0;
		return FALSE;
	}
	text_from_utf8(text, h2_text.training, TEXT_CHARACTERS);
	return TRUE;
}

void h2_script_text_training_show(boolean shown)
{
	h2_text.training_shown = shown;
}

/* objectives_show_up_to / objectives_finish_up_to n: the newest shown for
a while; FALSE if the list has no such objective */
boolean h2_script_text_objective(long n, boolean finished)
{
	char const *text;
	char line[TEXT_CHARACTERS * 3];

	if (!h2_text.loaded || n < 0 || n >= h2_text.objectives_count || !(text = string_text(h2_text.objectives_first + n)))
		return FALSE;
	if (!finished && n < h2_text.objectives_shown)
		return TRUE;
	if (!finished)
		h2_text.objectives_shown = n + 1;
	snprintf(line, sizeof(line), "%s%s", finished ? "Completed: " : "", text);
	text_from_utf8(line, h2_text.objective, TEXT_CHARACTERS);
	h2_text.objective_until = game_time_get() + OBJECTIVE_TICKS;
	return TRUE;
}

/* cinematic_subtitle name seconds */
boolean h2_script_text_subtitle(char const *name, real seconds)
{
	char const *text = string_named(name);

	if (!text)
		return FALSE;
	text_from_utf8(text, h2_text.subtitle, TEXT_CHARACTERS);
	h2_text.subtitle_until = game_time_get() + (long)(seconds * 30.0f + 0.5f);
	return TRUE;
}

/* a line of text centred (justification 2) or left at x, its top y, faded
by alpha: white with a dark shadow, as Halo 2's */
static void text_line_draw(wchar_t const *text, short x0, short x1, short y, short height, short justification, real alpha)
{
	rectangle2d bounds;
	real_argb_color color;

	if (!text[0] || alpha <= 0.0f)
		return;
	color.alpha = alpha * 0.8f, color.red = 0.0f, color.green = 0.0f, color.blue = 0.0f;
	bounds.x0 = (short)(x0 + 1), bounds.x1 = (short)(x1 + 1), bounds.y0 = (short)(y + 1), bounds.y1 = (short)(y + height + 1);
	draw_string_set_draw_mode(hud_get_font_index(), NONE, justification, 0, &color);
	rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, text);
	color.alpha = alpha, color.red = 1.0f, color.green = 1.0f, color.blue = 1.0f;
	bounds.x0 = x0, bounds.x1 = x1, bounds.y0 = y, bounds.y1 = (short)(y + height);
	draw_string_set_draw_mode(hud_get_font_index(), NONE, justification, 0, &color);
	rasterizer_draw_unicode_string(&bounds, NULL, NULL, 0, text);
}

/* text_line_draw a line at a time: broken at spaces to the bounds'
width (this engine's string drawing does not wrap), the lines a
twenty-eighth of the screen apart */
static void text_draw(wchar_t const *text, short x0, short x1, short y, short screen_height, short justification, real alpha)
{
	long per_line = (x1 - x0) / 9, line_height = screen_height / 28, start = 0, length = (long)wcslen(text), line = 0;

	if (per_line < 16)
		per_line = 16;
	while (start < length && line < 4)
	{
		wchar_t piece[TEXT_CHARACTERS];
		long end = start + per_line, k;

		if (end >= length)
			end = length;
		else
		{
			for (k = end; k > start && text[k] != ' '; k--)
				;
			if (k > start)
				end = k;
		}
		for (k = start; k < end && text[k] != '\n'; k++)
			piece[k - start] = text[k];
		piece[k - start] = 0;
		end = k;
		text_line_draw(piece, x0, x1, (short)(y + line * line_height), (short)(line_height + 4), justification, alpha);
		start = end;
		while (start < length && (text[start] == ' ' || text[start] == '\n'))
			start++;
		line++;
	}
}

static real fade(long until, long now)
{
	long left = until - now;

	return left <= 0 ? 0.0f : left >= FADE_TICKS ? 1.0f : (real)left / (real)FADE_TICKS;
}

/* (hud.c, after the messages) the scripts' text on the HUD */
void h2_script_text_draw(short local_player_index)
{
	short x0 = render.camera.viewport_bounds.x0, x1 = render.camera.viewport_bounds.x1;
	short y0 = render.camera.viewport_bounds.y0, y1 = render.camera.viewport_bounds.y1;
	short height = (short)(y1 - y0), width = (short)(x1 - x0);
	long now = game_time_get();

	(void)local_player_index;
	if (!h2_text.loaded)
		return;
	/* (the subtitles: under the letterbox's middle, a fifth up from the
	bottom) */
	if (h2_text.subtitle[0] && now < h2_text.subtitle_until)
		text_draw(h2_text.subtitle, (short)(x0 + width / 8), (short)(x1 - width / 8), (short)(y1 - height / 5), height, 2,
			fade(h2_text.subtitle_until, now));
	if (cinematic_in_progress())
		return;
	/* (the training prompt: centred, a third down) */
	if (h2_text.training_shown && h2_text.training[0])
		text_draw(h2_text.training, (short)(x0 + width / 6), (short)(x1 - width / 6), (short)(y0 + height / 3), height, 2, 1.0f);
	/* (a new objective: left, under the HUD's top) */
	if (h2_text.objective[0] && now < h2_text.objective_until)
		text_draw(h2_text.objective, (short)(x0 + width / 24), (short)(x0 + width / 2), (short)(y0 + height / 5), height, 0,
			fade(h2_text.objective_until, now));
}
