/*
H3_RATINGS.C

Halo 3's skill, experience and rank (h3_ratings.h): the rank rule and its
tables, the service's answer read, and the ratings kept for the menus.

HALO_TEST_H3_RATINGS=FILE (tests): a file holding the service's answer,
read in the service's place while it is not built.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "h3_ratings.h"
#include "../../src/json_reader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
/* (the test file is named by a host path, not one of the game's Xbox paths: port/linux/include/stdio.h) */
#undef fopen

#if defined(HALO_GAME_BROWSER)
#include "halo_port_features.h"
#include "../../src/delta_services/delta_services.h"
#include "../../src/delta_services/delta_ratings.h"
#include "titles.h"
#endif

/* ---------- constants */

enum
{
	/* the ratings kept: this machine's player's and a game's other players' */
	H3_RATINGS_KEPT = 17,
	H3_RATINGS_ANSWER_MAXIMUM_SIZE = 256 * 1024,
	/* (a rank at or past this one is an officer's: the first with a skill gate) */
	H3_RATINGS_FIRST_OFFICER_RANK = 7,
	H3_RATINGS_FIRST_SPARTAN_RANK = 5,
	/* (basic training is over at this much experience earned, or this many games completed) */
	H3_RATINGS_TRAINING_EXPERIENCE = 5,
	H3_RATINGS_TRAINING_GAMES = 10,
};

/* the experience each rank's grades take (0: the rank has no such grade) */
static const long grade_experience[H3_RATINGS_RANKS][H3_RATINGS_GRADES] =
{
	{ 0, 0, 0, 0 },
	{ 1, 0, 0, 0 },
	{ 2, 3, 0, 0 },
	{ 5, 7, 0, 0 },
	{ 10, 15, 0, 0 },
	{ 20, 30, 40, 0 },
	{ 50, 60, 150, 300 },
	{ 70, 85, 200, 400 },
	{ 100, 150, 300, 600 },
	{ 200, 300, 600, 1200 },
	{ 300, 450, 900, 1800 },
	{ 400, 600, 1200, 2400 },
	{ 500, 1000, 2000, 4000 },
	{ 600, 1200, 2500, 5000 },
};

/* the highest skill each rank takes */
static const long rank_skill[H3_RATINGS_RANKS] = { 0, 0, 0, 0, 0, 0, 0, 10, 20, 30, 35, 40, 45, 50 };

static const short rank_icons[H3_RATINGS_RANKS][H3_RATINGS_GRADES] =
{
	{ 0, -1, -1, -1 },
	{ 1, -1, -1, -1 },
	{ 2, 3, -1, -1 },
	{ 4, 5, -1, -1 },
	{ 6, 7, -1, -1 },
	{ 8, 9, 10, -1 },
	{ 11, 12, 13, 14 },
	{ 15, 16, 17, 18 },
	{ 19, 20, 21, 22 },
	{ 23, 24, 25, 26 },
	{ 27, 28, 29, 30 },
	{ 31, 32, 33, 34 },
	{ 35, 36, 37, 38 },
	{ 39, 40, 41, 42 },
};

/* ---------- the rank rule */

short h3_ratings_icon(short rank, short grade)
{
	if (rank < 0 || rank >= H3_RATINGS_RANKS || grade < 0 || grade >= H3_RATINGS_GRADES)
		return -1;
	return rank_icons[rank][grade];
}

void h3_ratings_rank(long experience_base, long experience_penalty, long highest_skill, struct h3_rank *rank)
{
	long experience = experience_base - experience_penalty, step, open = 0, index;

	rank->experience = experience;
	rank->rank = rank->grade = 0;
	if (experience_base != 0)
	{
		if (experience <= 0)
			rank->rank = 1;
		else
		{
			/* (the highest rank the highest skill opens, then the highest grade under it the experience reaches) */
			for (index = H3_RATINGS_RANKS - 1; index >= 0; index--)
			{
				if (rank_skill[index] <= highest_skill)
				{
					open = index;
					break;
				}
			}
			for (step = open * H3_RATINGS_GRADES + H3_RATINGS_GRADES - 1; step > 0; step--)
			{
				long needed = grade_experience[step / H3_RATINGS_GRADES][step % H3_RATINGS_GRADES];

				if (needed != 0 && needed <= experience)
					break;
			}
			rank->rank = (short)(step / H3_RATINGS_GRADES);
			rank->grade = (short)(step % H3_RATINGS_GRADES);
		}
	}
	rank->icon = h3_ratings_icon(rank->rank, rank->grade);
}

long h3_ratings_next_rank_experience(long experience, long highest_skill)
{
	struct h3_rank now;
	long next = -1, rank, grade;

	h3_ratings_rank(experience, 0, highest_skill, &now);
	for (rank = now.rank; rank < H3_RATINGS_RANKS; rank++)
	{
		if (rank_skill[rank] > highest_skill)
			continue;
		for (grade = 0; grade < H3_RATINGS_GRADES; grade++)
		{
			long needed = grade_experience[rank][grade];

			if (needed != 0 && needed > now.experience && (next == -1 || needed < next))
				next = needed;
		}
	}
	return next;
}

long h3_ratings_next_rank_skill(long experience, long highest_skill)
{
	struct h3_rank now;
	long rank, grade;

	h3_ratings_rank(experience, 0, highest_skill, &now);
	for (rank = now.rank + 1; rank < H3_RATINGS_RANKS; rank++)
	{
		if (rank_skill[rank] <= highest_skill)
			continue;
		for (grade = 0; grade < H3_RATINGS_GRADES; grade++)
		{
			long needed = grade_experience[rank][grade];

			if (needed != 0 && needed <= now.experience)
				return rank_skill[rank];
		}
	}
	return -1;
}

short h3_ratings_player_class(const struct h3_rating *rating)
{
	struct h3_rank rank;
	long games;

	if (!rating || !rating->valid)
		return _h3_ratings_class_none;
	h3_ratings_rank(rating->experience_base, rating->experience_penalty, rating->highest_skill, &rank);
	games = rating->ranked + rating->social;
	if (rank.rank >= H3_RATINGS_FIRST_OFFICER_RANK && rating->highest_skill >= rank_skill[H3_RATINGS_FIRST_OFFICER_RANK])
		return _h3_ratings_class_officer;
	if (rank.rank >= H3_RATINGS_FIRST_SPARTAN_RANK)
		return _h3_ratings_class_spartan;
	if (rating->experience_base >= H3_RATINGS_TRAINING_EXPERIENCE || games >= H3_RATINGS_TRAINING_GAMES)
		return _h3_ratings_class_graduate;
	if (rank.rank >= 1 || games > 0)
		return _h3_ratings_class_recruit;
	return _h3_ratings_class_none;
}

short h3_ratings_playlist_skill(const struct h3_rating *rating, const char *playlist)
{
	short index;

	if (!rating || !rating->valid || !playlist || !playlist[0])
		return -1;
	for (index = 0; index < rating->playlist_count; index++)
	{
		if (!strcmp(rating->playlists[index].id, playlist))
			return rating->playlists[index].skill;
	}
	return -1;
}

/* ---------- the service's answer

{"title":"halo3","players":[{"handle":"name","experience":{"base":N,
"penalty":N},"highest_skill":N,"games":{"ranked":N,"social":N,"custom":N},
"playlists":[{"id":"team_slayer","skill":N}]}]}

A field not named here is passed over. */

static long within(long long value, long minimum, long maximum)
{
	return value < minimum ? minimum : value > maximum ? maximum : (long)value;
}

/* a whole number that may have a minus sign */
static int signed_number(struct json *json, long long *value)
{
	int negative = take(json, '-');

	if (!json_integer(json, 0, 0x7FFFFFFFLL, value))
		return 0;
	if (negative)
		*value = -*value;
	return 1;
}

/* an object of whole numbers: each of names' fields into values, the others passed over */
static int numbers_read(struct json *json, const char *const *names, long long *values, int count)
{
	char name[32];
	int index;

	if (!take(json, '{'))
		return 0;
	if (take(json, '}'))
		return 1;
	do
	{
		if (!json_string(json, name, sizeof(name)) || !take(json, ':'))
			return 0;
		for (index = 0; index < count && strcmp(name, names[index]); index++)
			;
		if (index < count ? !signed_number(json, &values[index]) : !json_skip(json, 1))
			return 0;
	} while (take(json, ','));
	return take(json, '}');
}

static int playlists_read(struct json *json, struct h3_rating *rating)
{
	if (!take(json, '['))
		return 0;
	if (take(json, ']'))
		return 1;
	do
	{
		char name[32], id[H3_RATINGS_PLAYLIST_NAME] = "";
		long long skill = 0;

		if (!take(json, '{'))
			return 0;
		if (!take(json, '}'))
		{
			do
			{
				if (!json_string(json, name, sizeof(name)) || !take(json, ':'))
					return 0;
				if (!strcmp(name, "id") ? !json_string(json, id, sizeof(id)) :
					!strcmp(name, "skill") ? !signed_number(json, &skill) : !json_skip(json, 1))
				{
					return 0;
				}
			} while (take(json, ','));
			if (!take(json, '}'))
				return 0;
		}
		if (id[0] && skill >= 1 && rating->playlist_count < H3_RATINGS_PLAYLISTS)
		{
			snprintf(rating->playlists[rating->playlist_count].id, sizeof(rating->playlists[0].id), "%s", id);
			rating->playlists[rating->playlist_count++].skill = (short)within(skill, 1, H3_RATINGS_MAXIMUM_SKILL);
		}
	} while (take(json, ','));
	return take(json, ']');
}

/* one player of the answer: their handle and numbers, kept within what Halo 3 keeps */
static int player_read(struct json *json, char *handle, size_t handle_size, struct h3_rating *rating)
{
	static const char *const experience_names[] = { "base", "penalty" };
	static const char *const games_names[] = { "ranked", "social", "custom" };
	long long experience[2] = { 0, 0 }, games[3] = { 0, 0, 0 }, highest_skill = 0;
	char name[32];

	memset(rating, 0, sizeof(*rating));
	handle[0] = 0;
	if (!take(json, '{'))
		return 0;
	if (!take(json, '}'))
	{
		do
		{
			int read;

			if (!json_string(json, name, sizeof(name)) || !take(json, ':'))
				return 0;
			if (!strcmp(name, "handle"))
				read = json_string(json, handle, handle_size);
			else if (!strcmp(name, "experience"))
				read = numbers_read(json, experience_names, experience, 2);
			else if (!strcmp(name, "highest_skill"))
				read = signed_number(json, &highest_skill);
			else if (!strcmp(name, "games"))
				read = numbers_read(json, games_names, games, 3);
			else if (!strcmp(name, "playlists"))
				read = playlists_read(json, rating);
			else
				read = json_skip(json, 1);
			if (!read)
				return 0;
		} while (take(json, ','));
		if (!take(json, '}'))
			return 0;
	}
	rating->valid = 1;
	rating->experience_base = within(experience[0], 0, H3_RATINGS_MAXIMUM_EXPERIENCE);
	rating->experience_penalty = within(experience[1], -H3_RATINGS_MAXIMUM_EXPERIENCE, H3_RATINGS_MAXIMUM_EXPERIENCE);
	rating->highest_skill = (short)within(highest_skill, 1, H3_RATINGS_MAXIMUM_SKILL);
	rating->ranked = within(games[0], 0, H3_RATINGS_MAXIMUM_EXPERIENCE);
	rating->social = within(games[1], 0, H3_RATINGS_MAXIMUM_EXPERIENCE);
	rating->custom = within(games[2], 0, H3_RATINGS_MAXIMUM_EXPERIENCE);
	return 1;
}

static int same_handle(const char *a, const char *b)
{
	for (; *a && *b; a++, b++)
	{
		char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;

		if (x != y)
			return 0;
	}
	return !*a && !*b;
}

int h3_ratings_parse(const char *text, size_t size, const char *handle, struct h3_rating *rating)
{
	struct json json;
	struct h3_rating found;
	char name[32];
	int have = 0;

	memset(rating, 0, sizeof(*rating));
	memset(&found, 0, sizeof(found));
	if (!text)
		return 0;
	json.at = text;
	json.end = text + size;
	if (!take(&json, '{'))
		return 0;
	if (!take(&json, '}'))
	{
		do
		{
			if (!json_string(&json, name, sizeof(name)) || !take(&json, ':'))
				return 0;
			if (strcmp(name, "players"))
			{
				if (!json_skip(&json, 1))
					return 0;
				continue;
			}
			if (!take(&json, '['))
				return 0;
			if (take(&json, ']'))
				continue;
			do
			{
				struct h3_rating one;
				char one_handle[H3_RATINGS_HANDLE];

				if (!player_read(&json, one_handle, sizeof(one_handle), &one))
					return 0;
				if (!have && (!handle || !handle[0] || same_handle(handle, one_handle)))
				{
					found = one;
					have = 1;
				}
			} while (take(&json, ','));
			if (!take(&json, ']'))
				return 0;
		} while (take(&json, ','));
		if (!take(&json, '}'))
			return 0;
	}
	skip_space(&json);
	if (json.at != json.end || !have)
		return 0;
	*rating = found;
	return 1;
}

/* ---------- the ratings kept */

struct kept_rating
{
	int used;
	char handle[H3_RATINGS_HANDLE];
	unsigned long long player;
	struct h3_rating rating;
	/* the refresh it was last asked for in (0: never), and when the service last said to wait */
	unsigned long asked;
	time_t waited;
};

/* (the first is this machine's player's) */
static struct kept_rating kept[H3_RATINGS_KEPT];
static unsigned long refresh_count = 1;

void h3_ratings_refresh(void)
{
	refresh_count++;
}

/* the test file's answer for a player: nonzero when HALO_TEST_H3_RATINGS names a file (the rating not valid when the
file has no such player) */
static int answer_from_file(const char *handle, struct h3_rating *rating)
{
	const char *path = getenv("HALO_TEST_H3_RATINGS");
	FILE *file;
	char *text;
	size_t size;

	memset(rating, 0, sizeof(*rating));
	if (!path || !path[0])
		return 0;
	if (!(file = fopen(path, "rb")))
		return 1;
	if ((text = malloc(H3_RATINGS_ANSWER_MAXIMUM_SIZE)) != NULL)
	{
		size = fread(text, 1, H3_RATINGS_ANSWER_MAXIMUM_SIZE, file);
		h3_ratings_parse(text, size, handle, rating);
		free(text);
	}
	fclose(file);
	return 1;
}

#if defined(HALO_GAME_BROWSER)
/* the service's rating as Halo 3's numbers. The service's record has one experience number and a level: taken as the
experience earned (no penalty) and the highest skill until its answer carries Halo 3's own fields */
static void rating_from_service(const struct delta_rating *answer, struct h3_rating *rating)
{
	memset(rating, 0, sizeof(*rating));
	rating->valid = 1;
	rating->experience_base = within(answer->experience, 0, H3_RATINGS_MAXIMUM_EXPERIENCE);
	rating->highest_skill = (short)within(answer->level, 1, H3_RATINGS_MAXIMUM_SKILL);
	rating->social = within(answer->games, 0, H3_RATINGS_MAXIMUM_EXPERIENCE);
}
#endif

/* a kept rating asked for again where a refresh is due: the service's answer, the test file's while the service is not
built, else none. While the service says to wait, what was last heard stays, and it is asked again a second later */
static void kept_ask(struct kept_rating *entry, int first_of_file)
{
	struct h3_rating rating;
	time_t now = time(NULL);

	if (entry->asked == refresh_count || (entry->waited && now == entry->waited))
		return;
	memset(&rating, 0, sizeof(rating));
#if defined(HALO_GAME_BROWSER)
	{
		struct delta_rating answer;
		int said = delta_ratings_get(TITLE_HALO3, NULL, entry->player, &answer);

		if (said == DELTA_SERVICE_WAITING)
		{
			entry->waited = now;
			return;
		}
		if (said == DELTA_SERVICE_OK)
			rating_from_service(&answer, &rating);
		else if (said == DELTA_SERVICE_NOT_YET)
			answer_from_file(first_of_file ? NULL : entry->handle, &rating);
	}
#else
	answer_from_file(first_of_file ? NULL : entry->handle, &rating);
#endif
	entry->rating = rating;
	entry->asked = refresh_count;
	entry->waited = 0;
}

int h3_ratings_local(const char *handle, unsigned long long player, struct h3_rating *rating)
{
	struct kept_rating *entry = &kept[0];

	if (!handle)
		handle = "";
	if (!entry->used || entry->player != player || strcmp(entry->handle, handle))
	{
		memset(entry, 0, sizeof(*entry));
		entry->used = 1;
		entry->player = player;
		snprintf(entry->handle, sizeof(entry->handle), "%s", handle);
	}
	/* (a profile with no handle: the test file's first player) */
	kept_ask(entry, !handle[0]);
	*rating = entry->rating;
	return rating->valid;
}

int h3_ratings_player(const char *handle, unsigned long long player, struct h3_rating *rating)
{
	struct kept_rating *entry = NULL;
	int index, oldest = 1;

	memset(rating, 0, sizeof(*rating));
	if (!handle || !handle[0])
		return 0;
	for (index = 1; index < H3_RATINGS_KEPT; index++)
	{
		if (kept[index].used && same_handle(kept[index].handle, handle))
		{
			entry = &kept[index];
			break;
		}
		if (!kept[index].used || (kept[oldest].used && kept[index].asked < kept[oldest].asked))
			oldest = index;
	}
	if (!entry)
	{
		entry = &kept[oldest];
		memset(entry, 0, sizeof(*entry));
		entry->used = 1;
		snprintf(entry->handle, sizeof(entry->handle), "%s", handle);
	}
	entry->player = player;
	kept_ask(entry, 0);
	*rating = entry->rating;
	return rating->valid;
}
