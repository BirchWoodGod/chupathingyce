/*
H3_MENU_BASIC_RANKS.INC

Halo 3's skill, experience and rank in the basic front end (part of
h3_menu_basic.c: files with no mainmenu.map, MCC's): a SERVICE RECORD page
and each roster row's rank, in words, from a player's rating (h3_ratings.h).

The ranks' names are the files' own: a multiplayer level's map holds the
global datasource player_rank (an element a rank's icon, in order: its name
and its grade) and the global strings they are in, with the string that
puts the two together (player_rank_and_grade). They are read once, from the
first multiplayer map found. Files without them show the rank and grade as
numbers, a STAND-IN.

The page's own words (its labels, the next promotion's line) are this front
end's, as all its labels are: the 360's service record's are in mainmenu.map
alone. The rank's icon, the insignia and the promotion dialog are that
map's too and are not drawn here; a promotion is said once in the note line
(what was last announced is kept with Halo 3's settings, as the full front
end keeps it).

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "../halo3/h3_ratings.h"
#include "../halo3/h3_ratings_players.inc"

/* (h3_menu.c) a rank's icon higher than the one last announced: TRUE once, and kept with Halo 3's settings */
boolean h3_menu_rank_announce(short icon);

enum
{
	BASIC_RANK_NAME = 48,
	BASIC_RANK_TEXT = 2 * BASIC_RANK_NAME + 16,
	BASIC_RECORD_PLAYLISTS = 5,
};

static struct
{
	boolean read;
	long named;
	/* (UTF-8, by icon) */
	char names[H3_RATINGS_ICONS][BASIC_RANK_NAME];
	char grades[H3_RATINGS_ICONS][BASIC_RANK_NAME];
	/* (the files' "%s (%s)") */
	char rank_and_grade[32];
	/* the rank to rise from: the first look's, for the profile of that handle */
	boolean icon_known;
	short icon_before;
	char icon_handle[H3_RATINGS_HANDLE];
} basic_ranks;

/* ---------- the files' rank names */

/* a datasource element's string id value by its name (its string values: a block at 0x18, a name and a value, 8 each) */
static unsigned long basic_ranks_value(struct h3_cache *cache, unsigned long element, char const *name)
{
	long count, j;
	unsigned long pairs;

	if (!h3_cache_block(cache, element + 0x18, 8, &count, &pairs))
		return 0;
	for (j = 0; j < count; j++)
	{
		char const *pair_name = h3_cache_string(cache, h3_cache_read32(cache, pairs + 8 * (unsigned long)j));

		if (pair_name && !strcmp(pair_name, name))
			return h3_cache_read32(cache, pairs + 8 * (unsigned long)j + 4);
	}
	return 0;
}

/* the names read, once the maps are listed: from the first multiplayer map that opens */
static void basic_ranks_read(void)
{
	struct h3_cache *cache = NULL;
	char why[160];
	short m;

	if (basic_ranks.read || !basic.maps_read)
		return;
	basic_ranks.read = TRUE;
	for (m = 0; m < basic.map_count && !cache; m++)
		cache = h3_cache_open(h3_maps_directory_of(basic.maps[m].file), basic.maps[m].file, why, sizeof(why));
	if (cache)
	{
		long source = h3_cache_find_tag(cache, 'dsrc', "ui\\global_datasources\\player_rank");
		long strings = h3_cache_find_tag(cache, 'unic', "ui\\global_strings\\global_strings");
		long first = 0, range = 0, count = 0, k;
		unsigned long elements = 0, id;
		struct h3_cache_tag t;
		char const *text;

		if (strings != NONE && h3_cache_unic_range(cache, strings, &first, &range) && source != NONE && h3_cache_tag_get(cache, source, &t) &&
			h3_cache_block(cache, t.address + 0x10, 0x28, &count, &elements))
		{
			for (k = 0; k < count && k < H3_RATINGS_ICONS; k++)
			{
				unsigned long element = elements + 0x28 * (unsigned long)k;

				if ((id = basic_ranks_value(cache, element, "name")) != 0 && (text = h3_cache_locale_text(cache, id, first, range)) != NULL && text[0])
				{
					snprintf(basic_ranks.names[k], sizeof(basic_ranks.names[k]), "%s", text);
					basic_ranks.named++;
				}
				if ((id = basic_ranks_value(cache, element, "player_grade")) != 0 && (text = h3_cache_locale_text(cache, id, first, range)) != NULL)
					snprintf(basic_ranks.grades[k], sizeof(basic_ranks.grades[k]), "%s", text);
			}
			if ((id = h3_cache_string_id(cache, "player_rank_and_grade")) != 0 && (text = h3_cache_locale_text(cache, id, first, range)) != NULL)
				snprintf(basic_ranks.rank_and_grade, sizeof(basic_ranks.rank_and_grade), "%s", text);
		}
		h3_cache_close(cache);
	}
	platform_log("h3 menu: basic: ranks: %ld of %d rank names in the files%s", basic_ranks.named, H3_RATINGS_ICONS,
		basic_ranks.named ? "" : " (ranks shown as numbers)");
}

/* a rank in words: the files' name, with its grade where it has one as the files put them together; numbers without */
static void basic_ranks_text(struct h3_rank const *rank, boolean with_grade, char *out, size_t size)
{
	char const *name = rank->icon >= 0 && rank->icon < H3_RATINGS_ICONS ? basic_ranks.names[rank->icon] : "";
	char const *grade = rank->icon >= 0 && rank->icon < H3_RATINGS_ICONS ? basic_ranks.grades[rank->icon] : "";

	if (!name[0])
	{
		/* (a STAND-IN: no names in these files) */
		if (with_grade && rank->grade > 0)
			snprintf(out, size, "Rank %d, Grade %d", (int)rank->rank, (int)rank->grade + 1);
		else
			snprintf(out, size, "Rank %d", (int)rank->rank);
	}
	else if (with_grade && grade[0])
	{
		char const *format = basic_ranks.rank_and_grade;
		char const *first = strstr(format, "%s"), *second = first ? strstr(first + 2, "%s") : NULL;

		if (second)
			snprintf(out, size, "%.*s%s%.*s%s%s", (int)(first - format), format, name, (int)(second - first - 2), first + 2, grade, second + 2);
		else
			snprintf(out, size, "%s, %s", name, grade);
	}
	else
		snprintf(out, size, "%s", name);
}

/* ---------- the roster */

/* a roster row's rank, in words; FALSE for a player with no rating (a bot, a player who proved no Delta handle) or no
rank yet */
static boolean basic_ranks_of_player(struct h3_net_player const *player, char *out, size_t size)
{
	struct h3_rating rating;
	struct h3_rank rank;

	basic_ranks_read();
	if (!h3_ratings_of_player(player, &rating))
		return FALSE;
	h3_ratings_rank(rating.experience_base, rating.experience_penalty, rating.highest_skill, &rank);
	if (rank.rank <= 0)
		return FALSE;
	basic_ranks_text(&rank, FALSE, out, size);
	return TRUE;
}

/* ---------- the page */

/* SERVICE RECORD: this machine's player's rank, experience, highest skill, next promotion, games and playlist skills */
static void basic_ranks_page_draw(float x, float y)
{
	struct h3_rating rating;
	struct h3_rank rank;
	char handle[H3_RATINGS_HANDLE], name[MAXIMUM_PLAYER_PROFILE_NAME_LENGTH], value[BASIC_RANK_TEXT], line[96];
	boolean rated;
	float top = y + 30.0f;
	short k;

	basic_ranks_read();
	rated = h3_ratings_of_local(&rating, handle, sizeof(handle));
	profile_name_of(profile_now(FALSE), name, sizeof(name));
	text_draw(TRUE, 14.0f, x + 8.0f, y, UI_ALIGN_LEFT, BASIC_WHITE, name[0] ? name : "Player");
	if (handle[0])
		snprintf(line, sizeof(line), "Delta profile: %s", handle);
	else
		snprintf(line, sizeof(line), "No Delta profile linked");
	text_draw(FALSE, 10.0f, x + 428.0f, y + 4.0f, UI_ALIGN_RIGHT, BASIC_DIM, line);
	if (!rated)
	{
		text_draw(FALSE, 11.0f, x + 8.0f, top + 4.0f, UI_ALIGN_LEFT, BASIC_TEXT, "No rating to show yet.");
		return;
	}
	h3_ratings_rank(rating.experience_base, rating.experience_penalty, rating.highest_skill, &rank);
	if (rank.rank > 0)
		basic_ranks_text(&rank, TRUE, value, sizeof(value));
	else
		snprintf(value, sizeof(value), "NONE");
	row_draw(x, top, 436.0f, FALSE, TRUE, "RANK", value);
	snprintf(value, sizeof(value), "%ld", rank.experience);
	row_draw(x, top + 22.0f, 436.0f, FALSE, TRUE, "EXPERIENCE (EXP)", value);
	snprintf(value, sizeof(value), "%d", (int)rating.highest_skill);
	row_draw(x, top + 44.0f, 436.0f, FALSE, TRUE, "HIGHEST SKILL ACHIEVED", value);
	{
		long next_experience = h3_ratings_next_rank_experience(rank.experience, rating.highest_skill);
		long next_skill = h3_ratings_next_rank_skill(rank.experience, rating.highest_skill);

		if (next_experience != -1 && next_skill != -1)
			snprintf(value, sizeof(value), "%ld EXP OR HIGHEST SKILL %ld", next_experience, next_skill);
		else if (next_experience != -1)
			snprintf(value, sizeof(value), "%ld EXP", next_experience);
		else if (next_skill != -1)
			snprintf(value, sizeof(value), "HIGHEST SKILL %ld", next_skill);
		else
			snprintf(value, sizeof(value), "CANNOT INCREASE RATING");
		row_draw(x, top + 66.0f, 436.0f, FALSE, TRUE, "NEXT PROMOTION", value);
	}
	snprintf(value, sizeof(value), "%ld RANKED, %ld SOCIAL, %ld CUSTOM", rating.ranked, rating.social, rating.custom);
	row_draw(x, top + 88.0f, 436.0f, FALSE, TRUE, "GAMES COMPLETED", value);
	if (rating.playlist_count > 0)
		text_draw(FALSE, 10.0f, x + 8.0f, top + 122.0f, UI_ALIGN_LEFT, BASIC_DIM, "SKILL BY PLAYLIST");
	for (k = 0; k < rating.playlist_count && k < BASIC_RECORD_PLAYLISTS; k++)
	{
		snprintf(value, sizeof(value), "%d", (int)rating.playlists[k].skill);
		row_draw(x, top + 138.0f + 20.0f * (float)k, 436.0f, FALSE, TRUE, rating.playlists[k].id, value);
	}
}

/* ---------- a promotion */

/* each frame the front end is shown: this machine's player's rank looked at, as the full front end does (the first look
is the rank to rise from; an icon higher than it, and higher than the one last announced, is said once in the note line) */
static void basic_ranks_update(void)
{
	struct h3_rating rating;
	struct h3_rank rank;
	char handle[H3_RATINGS_HANDLE], text[BASIC_RANK_TEXT], line[BASIC_NOTE];
	boolean rated = h3_ratings_of_local(&rating, handle, sizeof(handle));

	if (!basic_ranks.icon_known || strcmp(basic_ranks.icon_handle, handle))
	{
		/* (another profile: its own ratings asked, its rank risen from anew) */
		if (basic_ranks.icon_known)
			h3_ratings_refresh();
		basic_ranks.icon_known = TRUE;
		basic_ranks.icon_before = 0;
		snprintf(basic_ranks.icon_handle, sizeof(basic_ranks.icon_handle), "%s", handle);
		return;
	}
	if (!rated)
		return;
	h3_ratings_rank(rating.experience_base, rating.experience_penalty, rating.highest_skill, &rank);
	if (rank.icon <= basic_ranks.icon_before || basic.screen == _basic_screen_service_record)
		return;
	basic_ranks.icon_before = rank.icon;
	if (h3_menu_rank_announce(rank.icon))
	{
		basic_ranks_read();
		basic_ranks_text(&rank, TRUE, text, sizeof(text));
		snprintf(line, sizeof(line), "Promoted: %s", text);
		note(line);
		platform_log("h3 menu: basic: promotion: rank icon %d (experience %ld, highest skill %d)", (int)rank.icon, rank.experience,
			(int)rating.highest_skill);
	}
}
