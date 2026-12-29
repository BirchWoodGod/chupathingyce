/*
H3_MENU_RANKS.INC

Halo 3's skill, experience and rank in its own menus (part of h3_menu.c, the
Xbox 360's mainmenu.map): what the map's widgets show of a player's rating
(h3_ratings.h).

- The roster's row: its "experience" picture is the rank's icon (the frame
  of the row's rank sheet), left out for a player with no rating; its
  "skill_level" picture is the skill number's sprite - the playlist's skill
  once matchmaking has found a game, the sheet's first sprite before.
  "rank_tray" is the tray behind both.
- The service record (start_menu_hq_service_record, a pane in the start
  menu's frame): the player's name, "species - service tag", the rank's
  icon and its name and grade, the highest skill's sprite, the experience,
  the next promotion's line and the four insignia. Halo 3 opens it from a
  player's card, itself opened from the roster; here A on a roster row opens
  it (right from the lobby's rows reaches the roster) - the card between
  them is not drawn.
- The promotion dialog (spartan_rank_dialog): the rank before and the new
  one, over whatever screen is up for the map's own time, when the rank's
  icon is higher than at the menu's first look this run and higher than the
  one last announced (kept with the profile, so it is said once).

Every name is the map's: a rank's and a grade's are the elements of its
global datasource player_rank (the element's number is the icon), put
together by its string player_rank_and_grade; the experience by xp_format;
the next promotion by next_rating_xp, _skill, _both or _neither.

Stated: the service record's player model and message of the day are not
drawn; its line naming Halo 3's own site is left out; an insignia not earned
is drawn dim (a STAND-IN for its skin's unearned animation); the campaign
shield shows no progress (this engine keeps no record of campaigns
finished); the promotion's dialog shows the rank before for two seconds and
then the new one (a STAND-IN for its delayed animation), and its sound is not
played.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* ---------- constants */

enum
{
	H3R_INSIGNIA = 4,
	H3R_INSIGNIA_ELEMENTS = 10,
	H3R_INSIGNIA_BITMAPS = 8,
	/* (a campaign with nothing finished, as Halo 3 counts its progress) */
	H3R_CAMPAIGN_NO_PROGRESS = 4,
	/* (a widget left out) */
	H3R_HIDDEN = -2,
	/* (a few seconds into the postgame the ratings are asked for again, as Halo 3 did) */
	H3R_POSTGAME_REFRESH_MS = 5000,
	H3R_DEFAULT_DIALOG_MS = 8000,
	/* (a STAND-IN for the dialog's own delayed animation: the rank before is shown this long, then the new one) */
	H3R_DIALOG_BEFORE_MS = 2000,
};

/* the next promotion's lines */
enum
{
	_h3r_next_experience,
	_h3r_next_skill,
	_h3r_next_both,
	_h3r_next_neither,
	NUMBER_OF_H3R_NEXT_LINES
};

/* ---------- definitions */

/* an insignia's state (an element of its datasource): the value that picks it, its sprite (NONE: not earned), its texts */
struct h3r_insignia_element
{
	long value;
	short image;
	wchar_t title[48];
	wchar_t message[96];
};

/* what the map has for ranks */
static struct
{
	/* each icon's rank and grade names (player_rank's elements) */
	wchar_t rank_names[H3_RATINGS_ICONS][48];
	wchar_t grade_names[H3_RATINGS_ICONS][32];
	/* how a rank and its grade are put together, how the experience is written */
	char rank_and_grade[32];
	char experience_format[16];
	char next[NUMBER_OF_H3R_NEXT_LINES][96];
	wchar_t species[2][24];
	struct
	{
		short count;
		struct h3r_insignia_element elements[H3R_INSIGNIA_ELEMENTS];
	} insignia[H3R_INSIGNIA];
	/* the insignia list's skin: every bitmap of it */
	short insignia_bitmap_count;
	struct h3m_bitmap insignia_bitmaps[H3R_INSIGNIA_BITMAPS];
	long dialog_ms;
} h3r;

/* a player as the service record shows them */
struct h3r_record
{
	boolean rated;
	struct h3_rating rating;
	struct h3_rank rank;
	wchar_t name[32];
	char service_tag[8];
	boolean elite;
};

/* what is shown this run (kept while the front end's level is loaded again) */
static struct
{
	/* the roster's focused row (NONE: the lobby's own rows are), and how many rows it drew */
	short roster_focus;
	short roster_rows;
	/* the service record's player */
	struct h3r_record record;
	/* the rank's icon at the first look this run, and the promotion dialog: on, since when, from and to */
	boolean icon_known;
	short icon_before;
	char icon_handle[H3_RATINGS_HANDLE];
	boolean dialog;
	unsigned long dialog_at;
	short dialog_from;
	short dialog_to;
	/* the postgame: when it began, whether its refresh was asked */
	unsigned long postgame_at;
	boolean postgame_asked;
} h3r_shown = { NONE, 0 };

static char const *const h3r_insignia_names[H3R_INSIGNIA] = { "insignia_training", "insignia_spartan", "insignia_officer", "insignia_campaign" };

/* ---------- the map's rank data */

/* a string of any of the map's by its string id's name, as stored (UTF-8); NULL */
static char const *h3r_string_raw(struct h3_cache *cache, char const *name)
{
	long i;

	for (i = 0; h3m.strings && i < h3m.string_count; i++)
	{
		char const *id = h3_cache_string(cache, h3m.strings[i].id);

		if (id && !strcmp(id, name))
			return h3m.string_data + h3m.strings[i].offset;
	}
	return NULL;
}

/* a string id's text as stored (any of the map's); NULL */
static char const *h3r_id_raw(unsigned long id)
{
	long i;

	for (i = 0; id && h3m.strings && i < h3m.string_count; i++)
		if (h3m.strings[i].id == id)
			return h3m.string_data + h3m.strings[i].offset;
	return NULL;
}

/* a datasource's elements (dsrc 0x10, 0x28 each: whole number values 0x0 and string id values 0x18, 8 each - a name, a value) */
static boolean h3r_elements(struct h3_cache *cache, char const *path, long *count, unsigned long *elements)
{
	long tag = h3_cache_find_tag(cache, 'dsrc', path);
	struct h3_cache_tag t;

	*count = 0;
	return tag != NONE && h3_cache_tag_get(cache, tag, &t) && h3_cache_block(cache, t.address + 0x10, 0x28, count, elements) && *count > 0;
}

/* an element's value by its name: a whole number (at 0x0) or a string id (at 0x18); FALSE none */
static boolean h3r_element_value(struct h3_cache *cache, unsigned long element, unsigned long block, char const *name, unsigned long *value)
{
	long count, j;
	unsigned long pairs;
	char pair_name[48];

	if (!h3_cache_block(cache, element + block, 8, &count, &pairs))
		return FALSE;
	for (j = 0; j < count; j++)
	{
		name_of(cache, h3_cache_read32(cache, pairs + 8 * (unsigned long)j), pair_name, sizeof(pair_name));
		if (!strcmp(pair_name, name))
		{
			*value = h3_cache_read32(cache, pairs + 8 * (unsigned long)j + 4);
			return TRUE;
		}
	}
	return FALSE;
}

static void h3r_text_keep(char *out, size_t size, char const *text)
{
	snprintf(out, size, "%s", text ? text : "");
}

/* everything the map has for ranks, read while its cache is open (h3m_load); the insignia's pictures asked for */
static void h3r_read(struct h3_cache *cache)
{
	static char const *const next_names[NUMBER_OF_H3R_NEXT_LINES] = { "next_rating_xp", "next_rating_skill", "next_rating_both", "next_rating_neither" };
	static char const *const species_names[2] = { "masterchief", "dervish" };
	long count, k, named = 0;
	unsigned long elements, value;
	char const *text;

	memset(&h3r, 0, sizeof(h3r));
	h3r.dialog_ms = H3R_DEFAULT_DIALOG_MS;
	if (h3r_elements(cache, "ui\\global_datasources\\player_rank", &count, &elements))
	{
		for (k = 0; k < count && k < H3_RATINGS_ICONS; k++)
		{
			unsigned long element = elements + 0x28 * (unsigned long)k;

			if (h3r_element_value(cache, element, 0x18, "name", &value) && (text = h3r_id_raw(value)) != NULL)
			{
				wide_from_utf8(h3r.rank_names[k], NUMBEROF(h3r.rank_names[k]), text);
				named++;
			}
			if (h3r_element_value(cache, element, 0x18, "player_grade", &value) && (text = h3r_id_raw(value)) != NULL)
				wide_from_utf8(h3r.grade_names[k], NUMBEROF(h3r.grade_names[k]), text);
		}
	}
	h3r_text_keep(h3r.rank_and_grade, sizeof(h3r.rank_and_grade), h3r_string_raw(cache, "player_rank_and_grade"));
	h3r_text_keep(h3r.experience_format, sizeof(h3r.experience_format), h3r_string_raw(cache, "xp_format"));
	for (k = 0; k < NUMBER_OF_H3R_NEXT_LINES; k++)
		h3r_text_keep(h3r.next[k], sizeof(h3r.next[k]), named_string_raw(cache, &h3m.screens[_h3m_screen_service_record], next_names[k]));
	for (k = 0; k < 2; k++)
		if ((text = h3r_string_raw(cache, species_names[k])) != NULL)
			wide_from_utf8(h3r.species[k], NUMBEROF(h3r.species[k]), text);
	for (k = 0; k < H3R_INSIGNIA; k++)
	{
		char path[128];
		long e;

		snprintf(path, sizeof(path), "ui\\halox\\start_menu\\panes\\hq_service_record\\%s", h3r_insignia_names[k]);
		if (!h3r_elements(cache, path, &count, &elements))
			continue;
		for (e = 0; e < count && e < H3R_INSIGNIA_ELEMENTS; e++)
		{
			struct h3r_insignia_element *made = &h3r.insignia[k].elements[h3r.insignia[k].count++];
			unsigned long element = elements + 0x28 * (unsigned long)e;

			made->value = h3r_element_value(cache, element, 0x0, "value", &value) ? (long)(int)value : NONE;
			made->image = h3r_element_value(cache, element, 0x0, "image", &value) ? (short)value : NONE;
			if (h3r_element_value(cache, element, 0x18, "title", &value) && (text = h3r_id_raw(value)) != NULL)
				wide_from_utf8(made->title, NUMBEROF(made->title), text);
			if (h3r_element_value(cache, element, 0x18, "message", &value) && (text = h3r_id_raw(value)) != NULL)
				wide_from_utf8(made->message, NUMBEROF(made->message), text);
		}
	}
	{
		long skin = h3_cache_find_tag(cache, 'skn3', "ui\\halox\\start_menu\\panes\\hq_service_record\\insignia_list");
		struct h3_cache_tag t;
		static short const zero[2] = { 0, 0 };

		if (skin != NONE && h3_cache_tag_get(cache, skin, &t) && h3_cache_block(cache, t.address + 0x10, 0x6C, &count, &elements))
		{
			for (k = 0; k < count && h3r.insignia_bitmap_count < H3R_INSIGNIA_BITMAPS; k++)
			{
				bitmap_widget_read(cache, elements + 0x6C * (unsigned long)k, zero, &h3r.insignia_bitmaps[h3r.insignia_bitmap_count]);
				texture_want(h3r.insignia_bitmaps[h3r.insignia_bitmap_count++].tag);
			}
		}
	}
	/* (the promotion dialog's time: its constants' spartan_rank_display_time) */
	if (h3r_elements(cache, "ui\\halox\\spartan_program\\spartan_rank_constants", &count, &elements))
	{
		for (k = 0; k < count; k++)
		{
			unsigned long element = elements + 0x28 * (unsigned long)k;
			char name[48] = "";

			if (h3r_element_value(cache, element, 0x18, "name", &value))
				name_of(cache, value, name, sizeof(name));
			if (!strcmp(name, "spartan_rank_display_time") && h3r_element_value(cache, element, 0x0, "value", &value) && (long)value > 0)
				h3r.dialog_ms = (long)value;
		}
	}
	platform_log("h3 menu: ranks: %ld of %d rank names, insignia %d %d %d %d, %d skin bitmaps, the promotion shown %ld ms", named, H3_RATINGS_ICONS,
		(int)h3r.insignia[0].count, (int)h3r.insignia[1].count, (int)h3r.insignia[2].count, (int)h3r.insignia[3].count,
		(int)h3r.insignia_bitmap_count, h3r.dialog_ms);
}

/* ---------- the ratings */

#include "../halo3/h3_ratings_players.inc"

/* whether the rows' skill numbers are a playlist's (matchmaking has found the lobby's game), and that playlist's ID */
static boolean h3r_game_found(char *playlist, int size)
{
	struct h3_match_view view;

	h3_match_view(&view);
	h3_match_playlist_id(playlist, size);
	return h3o.matched || view.state == _h3_match_found;
}

/* ---------- the map's words */

/* text with each "%s" or "%d" of a format of the map's filled from values, in order */
static void h3r_format(char const *format, wchar_t const *const *values, long value_count, wchar_t *out, long size)
{
	wchar_t wide[96];
	long n = 0, k, used = 0;

	wide_from_utf8(wide, NUMBEROF(wide), format);
	for (k = 0; wide[k] && n < size - 1; k++)
	{
		if (wide[k] == L'%' && (wide[k + 1] == L's' || wide[k + 1] == L'd'))
		{
			long j;

			for (j = 0; used < value_count && values[used][j] && n < size - 1; j++)
				out[n++] = values[used][j];
			used++;
			k++;
			continue;
		}
		out[n++] = wide[k];
	}
	out[n] = 0;
}

static void h3r_number(long value, wchar_t *out, long size)
{
	char digits[24];

	snprintf(digits, sizeof(digits), "%ld", value);
	wide_from_ascii(out, size, digits);
}

/* an icon's rank and grade as the map words them - the rank's name alone where the icon has no grade name; FALSE: none */
static boolean h3r_rank_text(short icon, wchar_t *out, long size)
{
	wchar_t const *values[2];

	out[0] = 0;
	if (icon < 0 || icon >= H3_RATINGS_ICONS || !h3r.rank_names[icon][0])
		return FALSE;
	values[0] = h3r.rank_names[icon];
	values[1] = h3r.grade_names[icon];
	if (h3r.grade_names[icon][0] && h3r.rank_and_grade[0])
		h3r_format(h3r.rank_and_grade, values, 2, out, size);
	else
		h3r_format("%s", values, 1, out, size);
	return TRUE;
}

/* a string of the map's with its tokens: each <token/> named in tokens replaced by its value, "|r|n" a new line */
static void h3r_tokens(char const *raw, char const *const *tokens, wchar_t const *const *values, long count, wchar_t *out, long size)
{
	char made[256];
	size_t n = 0;

	while (*raw && n < sizeof(made) - 32)
	{
		if (*raw == '<')
		{
			char const *end = strchr(raw, '>');
			long k, j;

			if (end)
			{
				for (k = 0; k < count; k++)
				{
					if (!strncmp(raw + 1, tokens[k], strlen(tokens[k])))
					{
						for (j = 0; values[k][j] && n < sizeof(made) - 2; j++)
							made[n++] = (char)values[k][j];
						break;
					}
				}
				raw = end + 1;
				continue;
			}
		}
		made[n++] = *raw++;
	}
	made[n] = 0;
	wide_from_utf8(out, size, made);
	/* (the map's line breaks, "|n" with "|r" before it, made once the text is wide: wide_from_utf8 keeps one line) */
	{
		long from, to;

		for (from = to = 0; out[from]; from++)
		{
			if (out[from] == L'|' && out[from + 1] == L'r')
				from++;
			else if (out[from] == L'|' && out[from + 1] == L'n')
			{
				out[to++] = L'\n';
				from++;
			}
			else
				out[to++] = out[from];
		}
		out[to] = 0;
	}
}

/* ---------- the service record */

/* a roster row's player made the service record's */
static void h3r_record_of(struct h3_net_player const *player)
{
	struct h3r_record *record = &h3r_shown.record;

	memset(record, 0, sizeof(*record));
	record->rated = h3_ratings_of_player(player, &record->rating);
	h3_ratings_rank(record->rating.experience_base, record->rating.experience_penalty, record->rating.highest_skill, &record->rank);
	if (player->name[0])
	{
		memcpy(record->name, player->name, sizeof(player->name));
		record->name[NUMBEROF(player->name) - 1] = 0;
	}
	else
		local_profile_name(record->name, NUMBEROF(record->name));
	/* (the service tag and the species are this machine's player's own: another player's are not known here) */
	if (player->local)
	{
		service_tag_now(record->service_tag, sizeof(record->service_tag));
		record->elite = h3p.options[_h3m_slot_model][0] != 0;
	}
}

/* the insignia's states for the record's player: trained, a Spartan, an officer by their class; the campaign's by its progress */
static struct h3r_insignia_element const *h3r_insignia_of(short item)
{
	short player_class = h3r_shown.record.rated ? h3_ratings_player_class(&h3r_shown.record.rating) : _h3_ratings_class_none;
	long value = item == 0 ? player_class >= _h3_ratings_class_graduate : item == 1 ? player_class >= _h3_ratings_class_spartan :
		item == 2 ? player_class >= _h3_ratings_class_officer : H3R_CAMPAIGN_NO_PROGRESS;
	short e;

	if (item < 0 || item >= H3R_INSIGNIA)
		return NULL;
	for (e = 0; e < h3r.insignia[item].count; e++)
		if (h3r.insignia[item].elements[e].value == value)
			return &h3r.insignia[item].elements[e];
	return h3r.insignia[item].count ? &h3r.insignia[item].elements[0] : NULL;
}

/* a service record's text widget's words (focus: the insignia in focus); FALSE: not drawn */
static boolean h3r_record_text(struct h3m_screen const *screen, struct h3m_text const *t, short focus, wchar_t *text, long size)
{
	struct h3r_record const *record = &h3r_shown.record;
	struct h3r_insignia_element const *insignia = h3r_insignia_of(focus);
	char const *raw;

	text[0] = 0;
	if (!strcmp(t->name, "player_name"))
		memcpy(text, record->name, sizeof(record->name));
	else if (!strcmp(t->name, "service_tag"))
	{
		wchar_t tag[8];
		long n, j;

		if (!record->service_tag[0])
			return FALSE;
		wide_from_ascii(tag, NUMBEROF(tag), record->service_tag);
		for (n = 0; h3r.species[record->elite ? 1 : 0][n] && n < size - 12; n++)
			text[n] = h3r.species[record->elite ? 1 : 0][n];
		for (j = 0; n && " - "[j]; j++)
			text[n++] = (wchar_t)" - "[j];
		for (j = 0; tag[j] && n < size - 1; j++)
			text[n++] = tag[j];
		text[n] = 0;
	}
	else if (!strcmp(t->name, "player_rank_and_grade"))
		return record->rated && h3r_rank_text(record->rank.icon, text, size);
	else if (!strcmp(t->name, "total_xp"))
	{
		wchar_t number[24];
		wchar_t const *values[1] = { number };

		if (!record->rated || !h3r.experience_format[0])
			return FALSE;
		h3r_number(record->rank.experience > 0 ? record->rank.experience : 0, number, NUMBEROF(number));
		h3r_format(h3r.experience_format, values, 1, text, size);
	}
	else if (!strcmp(t->name, "next_rating"))
	{
		static char const *const tokens[2] = { "next-rank-experience", "next-rank-skill" };
		long experience = record->rank.experience > 0 ? record->rank.experience : 0;
		long next_experience = h3_ratings_next_rank_experience(experience, record->rating.highest_skill);
		long next_skill = h3_ratings_next_rank_skill(experience, record->rating.highest_skill);
		wchar_t numbers[2][24];
		wchar_t const *values[2] = { numbers[0], numbers[1] };

		if (!record->rated)
			return FALSE;
		h3r_number(next_experience, numbers[0], NUMBEROF(numbers[0]));
		h3r_number(next_skill, numbers[1], NUMBEROF(numbers[1]));
		h3r_tokens(h3r.next[next_experience != -1 && next_skill != -1 ? _h3r_next_both : next_experience != -1 ? _h3r_next_experience :
			next_skill != -1 ? _h3r_next_skill : _h3r_next_neither], tokens, values, 2, text, size);
	}
	else if (!strcmp(t->name, "insignia_title") || !strcmp(t->name, "insignia_message"))
	{
		if (!insignia)
			return FALSE;
		memcpy(text, !strcmp(t->name, "insignia_title") ? insignia->title : insignia->message,
			!strcmp(t->name, "insignia_title") ? sizeof(insignia->title) : sizeof(insignia->message));
	}
	/* (the line that names Halo 3's own site: left out) */
	else if (!strcmp(t->name, "bnet_upsell"))
		return FALSE;
	else
	{
		long k;

		/* (the pane's two headers - the owner's, another player's - have the same place: the first alone) */
		for (k = 0; k < screen->text_count && &screen->texts[k] != t; k++)
			if (!strcmp(screen->texts[k].name, t->name))
				return FALSE;
		/* (the start menu's tabs have no place of their own in a pane opened on its own) */
		if (t->bounds[2] <= t->bounds[0] && t->bounds[3] <= t->bounds[1])
			return FALSE;
		if (!(raw = screen_string_raw(screen, t->value)))
			return FALSE;
		h3r_tokens(raw, NULL, NULL, 0, text, size);
	}
	return text[0] != 0;
}

/* a service record's bitmap widget's sprite: NONE its own, H3R_HIDDEN not drawn */
static short h3r_record_frame(struct h3m_bitmap const *b)
{
	struct h3r_record const *record = &h3r_shown.record;

	if (!strcmp(b->name, "experience"))
		return record->rated && record->rank.icon >= 0 ? record->rank.icon : H3R_HIDDEN;
	if (!strcmp(b->name, "skill_level"))
		return record->rated ? record->rating.highest_skill : 0;
	return NONE;
}

/* the service record's insignia: its list's four items, each its skin's field, its own picture - the sprite of its state,
dim while not earned - and, in focus, the skin's bar */
static void h3r_insignia_draw(struct h3m_screen const *screen, short focus)
{
	struct h3m_list const *list = NULL;
	short item, k;

	for (k = 0; k < screen->list_count; k++)
		if (!strcmp(screen->lists[k].datasource, "insignia_data"))
			list = &screen->lists[k];
	if (!list)
		return;
	for (item = 0; item < H3R_INSIGNIA && item < list->rows; item++)
	{
		struct h3r_insignia_element const *state = h3r_insignia_of(item);
		struct h3m_bitmap const *order[H3R_INSIGNIA_BITMAPS];
		long count = 0, q;
		float top = (float)(list->point[0] + list->row_top[item]), left = (float)(list->point[1] + list->row_left[item]);

		for (k = 0; k < h3r.insignia_bitmap_count; k++)
		{
			char const *name = h3r.insignia_bitmaps[k].name;

			if (!strncmp(name, "insignia_", 9) ? !strcmp(name, h3r_insignia_names[item]) : strcmp(name, "hilite") || item == focus)
				order[count++] = &h3r.insignia_bitmaps[k];
		}
		qsort(order, (size_t)count, sizeof(order[0]), depth_compare);
		for (q = 0; q < count; q++)
		{
			struct h3m_bitmap const *b = order[q];
			boolean picture = !strncmp(b->name, "insignia_", 9);
			float color[4], offset[2];

			widget_state(b->animation, item == focus, color, offset);
			if (color[0] <= 0.0f && !h3m_phase.wait && !h3m_phase.out)
				color[0] = 1.0f;
			if (picture && (!state || state->image == NONE))
				color[0] *= 0.3f;
			bitmap_draw(b, top + (float)b->bounds[0] + offset[1], left + (float)b->bounds[1] + offset[0], -1,
				picture && state && state->image != NONE ? state->image : NONE, color);
		}
	}
}

/* ---------- the roster */

/* a roster row's bitmap's sprite for its player: the rank's icon ("experience": left out with no rating), the skill's number
("skill_level": the playlist's once a game is found, left out for a player with none there; the first sprite before);
NONE: the widget's own */
static short h3r_roster_frame(struct h3m_bitmap const *b, struct h3_net_player const *player)
{
	struct h3_rating rating;
	struct h3_rank rank;
	char playlist[40];
	short skill;

	if (!strncmp(b->name, "experience", 10))
	{
		if (!h3_ratings_of_player(player, &rating))
			return H3R_HIDDEN;
		h3_ratings_rank(rating.experience_base, rating.experience_penalty, rating.highest_skill, &rank);
		return rank.icon >= 0 ? rank.icon : H3R_HIDDEN;
	}
	if (!strncmp(b->name, "skill_level", 11))
	{
		if (!h3r_game_found(playlist, (int)sizeof(playlist)))
			return 0;
		skill = h3_ratings_of_player(player, &rating) ? h3_ratings_playlist_skill(&rating, playlist) : (short)-1;
		return skill > 0 ? skill : H3R_HIDDEN;
	}
	return NONE;
}

/* the lobby's keys while its roster may take them: right from the lobby's rows reaches the roster, left leaves it, up and
down move in it; TRUE if the key was the roster's */
static boolean h3r_roster_input(short screen, int input)
{
	if (!H3M_IS_LOBBY(screen) || h3r_shown.roster_rows < 1)
		return FALSE;
	if (h3r_shown.roster_focus == NONE)
	{
		if (input != _h3m_right)
			return FALSE;
		h3r_shown.roster_focus = 0;
		return TRUE;
	}
	if (input == _h3m_left)
		h3r_shown.roster_focus = NONE;
	else if (input == _h3m_up || input == _h3m_down)
		h3r_shown.roster_focus = (short)((h3r_shown.roster_focus + (input == _h3m_up ? h3r_shown.roster_rows - 1 : 1)) % h3r_shown.roster_rows);
	return TRUE;
}

/* A on the roster's focused row: that player's service record, in the start menu's frame */
static boolean h3r_roster_accept(short screen)
{
	struct h3_net_player players[16];
	long count = screen == _h3m_screen_lobby || screen == _h3m_screen_lobby_forge ? h3o_roster(players, 16) :
		screen == _h3m_screen_lobby_matchmaking ? h3o_match_roster(players, 16) : 0;
	short row = h3r_shown.roster_focus;

	if (count < 1)
	{
		memset(&players[0], 0, sizeof(players[0]));
		players[0].local = TRUE;
		players[0].machine = players[0].controller = NONE;
		count = 1;
	}
	/* (the matchmaking lobby's rows are its party: the first is this machine's player's own) */
	if (screen == _h3m_screen_lobby_matchmaking && count == 1)
		players[0].local = TRUE;
	if (row < 0 || row >= count || !h3m.screens[_h3m_screen_service_record].read)
		return FALSE;
	h3r_record_of(&players[row]);
	platform_log("h3 menu: service record of row %d (%s)", (int)row, h3r_shown.record.rated ? "rated" : "no rating");
	screen_open(_h3m_screen_service_record, 0);
	return TRUE;
}

/* ---------- the promotion */

/* whether the dialog still shows the rank before (its first moments) */
static boolean h3r_dialog_early(void)
{
	return (long)(ui_now() - h3r_shown.dialog_at) < H3R_DIALOG_BEFORE_MS;
}

/* a promotion dialog's text widget's words (the player's strip, each rank group's title: the first the rank before's, the
second the new one's); FALSE: not drawn */
static boolean h3r_dialog_text(struct h3m_screen const *screen, struct h3m_text const *t, wchar_t *text, long size)
{
	long k, before = 0;

	text[0] = 0;
	for (k = 0; k < screen->text_count && &screen->texts[k] != t; k++)
		before += !strcmp(screen->texts[k].name, t->name);
	if (!strcmp(t->name, "player_name"))
		local_profile_name(text, size);
	else if (!strcmp(t->name, "service_tag"))
	{
		char tag[8];

		service_tag_now(tag, sizeof(tag));
		wide_from_ascii(text, size, tag);
	}
	else if (!strcmp(t->name, "title"))
		return (before != 0) != h3r_dialog_early() && h3r_rank_text(before ? h3r_shown.dialog_to : h3r_shown.dialog_from, text, size);
	else
		return string_text(screen, t->value, text, size);
	return text[0] != 0;
}

/* a promotion dialog's bitmap's sprite: each rank group's "image" its rank's icon (the first the rank before's); the
new rank's group - the second widget of each name - left out while the rank before is shown */
static short h3r_dialog_frame(struct h3m_screen const *screen, struct h3m_bitmap const *b)
{
	long k, before = 0;
	short icon;

	for (k = 0; k < screen->bitmap_count && &screen->bitmaps[k] != b; k++)
		before += !strcmp(screen->bitmaps[k].name, b->name);
	if (before && h3r_dialog_early())
		return H3R_HIDDEN;
	if (strcmp(b->name, "image"))
		return NONE;
	icon = before ? h3r_shown.dialog_to : h3r_shown.dialog_from;
	return icon >= 0 ? icon : H3R_HIDDEN;
}

/* a rank's icon higher than the one last announced: TRUE once, the icon kept with the profile */
static boolean h3r_announce(short icon)
{
	if (icon <= h3p.rank_announced)
		return FALSE;
	h3p.rank_announced = icon;
	profile_save();
	return TRUE;
}

/* (for the basic front end, h3_menu_basic.c: files without mainmenu.map have no promotion dialog) the same, with Halo 3's
settings read first where no front end of this file's has read them */
boolean h3_menu_rank_announce(short icon)
{
	if (!halo3_mode_active())
		return FALSE;
	if (!h3p.read)
		profile_read();
	return h3r_announce(icon);
}

/* each frame the front end is up: this machine's player's rank looked at. The first look this run is the rank to rise
from (none yet: the lowest); a rank's icon higher than it, while no pane is open, is the new one to rise from, and is
announced - the dialog, the icon kept with the profile - when it is also higher than the one last announced */
static void h3r_update(short screen)
{
	struct h3_rating rating;
	struct h3_rank rank;
	char handle[H3_RATINGS_HANDLE];
	boolean rated = h3_ratings_of_local(&rating, handle, sizeof(handle));
	unsigned long now = ui_now();

	if (h3r_shown.dialog && (long)(now - h3r_shown.dialog_at) > h3r.dialog_ms)
		h3r_shown.dialog = FALSE;
	if (!h3r_shown.icon_known || strcmp(h3r_shown.icon_handle, handle))
	{
		/* (another profile: its own ratings asked, its rank risen from anew) */
		if (h3r_shown.icon_known)
			h3_ratings_refresh();
		h3r_shown.icon_known = TRUE;
		h3r_shown.icon_before = 0;
		snprintf(h3r_shown.icon_handle, sizeof(h3r_shown.icon_handle), "%s", handle);
		return;
	}
	if (!rated)
		return;
	h3_ratings_rank(rating.experience_base, rating.experience_penalty, rating.highest_skill, &rank);
	if (rank.icon <= h3r_shown.icon_before || H3M_IS_PANE(screen))
		return;
	if (h3r_announce(rank.icon))
	{
		h3r_shown.dialog = h3m.screens[_h3m_screen_rank_dialog].read;
		h3r_shown.dialog_at = now;
		h3r_shown.dialog_from = h3r_shown.icon_before;
		h3r_shown.dialog_to = rank.icon;
		platform_log("h3 menu: promotion: rank icon %d to %d (experience %ld, highest skill %d)", (int)h3r_shown.icon_before, (int)rank.icon,
			rank.experience, (int)rating.highest_skill);
	}
	h3r_shown.icon_before = rank.icon;
}

/* each frame a game is up: a few seconds into its postgame the ratings are asked for again, once */
static void h3r_game_update(void)
{
	unsigned long now = system_milliseconds();

	if (!game_engine_showing_postgame())
	{
		h3r_shown.postgame_at = 0;
		h3r_shown.postgame_asked = FALSE;
		return;
	}
	if (!h3r_shown.postgame_at)
		h3r_shown.postgame_at = now ? now : 1;
	if (!h3r_shown.postgame_asked && now - h3r_shown.postgame_at >= H3R_POSTGAME_REFRESH_MS)
	{
		h3r_shown.postgame_asked = TRUE;
		h3_ratings_refresh();
	}
}
