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

/* the experience each rank's grades take (0: the rank has no such grade): Halo 3's built-in defaults */
static const long default_grade_experience[H3_RATINGS_RANKS][H3_RATINGS_GRADES] =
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

/* the highest skill each rank takes: the defaults */
static const long default_rank_skill[H3_RATINGS_RANKS] = { 0, 0, 0, 0, 0, 0, 0, 10, 20, 30, 35, 40, 45, 50 };

/* the tables in force: the defaults until the service's rank model for Halo 3 is read (h3_ratings_parse), as Halo 3 took
newer tables from its title server when it had them */
static long grade_experience[H3_RATINGS_RANKS][H3_RATINGS_GRADES];
static long rank_skill[H3_RATINGS_RANKS];
static int tables_set;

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

void h3_ratings_tables_default(void)
{
	memcpy(grade_experience, default_grade_experience, sizeof(grade_experience));
	memcpy(rank_skill, default_rank_skill, sizeof(rank_skill));
	tables_set = 1;
}

static void tables_ready(void)
{
	if (!tables_set)
		h3_ratings_tables_default();
}

short h3_ratings_icon(short rank, short grade)
{
	if (rank < 0 || rank >= H3_RATINGS_RANKS || grade < 0 || grade >= H3_RATINGS_GRADES)
		return -1;
	return rank_icons[rank][grade];
}

void h3_ratings_rank(long experience_base, long experience_penalty, long highest_skill, struct h3_rank *rank)
{
	long experience = experience_base - experience_penalty, step, open = 0, index;

	tables_ready();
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

A player may also carry "account_id" (their Delta account ID's 32 hexadecimal
digits): a player is looked for by it where both sides have one, by handle
otherwise.

The answer may hold the rank models too:
"models":[{"title":"halo3","grade_experience":[[N,N,N,N], ... 14 ranks],
"rank_skill":[N, ... 14 ranks]}]
Halo 3's, when it is whole, replaces the built-in tables.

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

/* one player of the answer: their account ID, handle and numbers, kept within what Halo 3 keeps */
static int player_read(struct json *json, char *account, size_t account_size, char *handle, size_t handle_size, struct h3_rating *rating)
{
	static const char *const experience_names[] = { "base", "penalty" };
	static const char *const games_names[] = { "ranked", "social", "custom" };
	long long experience[2] = { 0, 0 }, games[3] = { 0, 0, 0 }, highest_skill = 0;
	char name[32];

	memset(rating, 0, sizeof(*rating));
	handle[0] = account[0] = 0;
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
			else if (!strcmp(name, "account_id"))
				read = json_string(json, account, account_size);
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

/* a list of whole numbers, count at most: how many it held in *held (more than count: not well formed for the caller) */
static int number_list_read(struct json *json, long long *values, int count, int *held)
{
	*held = 0;
	if (!take(json, '['))
		return 0;
	if (take(json, ']'))
		return 1;
	do
	{
		long long value;

		if (!signed_number(json, &value))
			return 0;
		if (*held < count)
			values[*held] = value;
		(*held)++;
	} while (take(json, ','));
	return take(json, ']');
}

/* the tables of a rank model, as the answer's "models" member has them */
struct model_tables
{
	int have;
	long grade_experience[H3_RATINGS_RANKS][H3_RATINGS_GRADES];
	long rank_skill[H3_RATINGS_RANKS];
};

/* one rank model: Halo 3's ("title":"halo3") kept in tables when it is whole - every rank's four grade thresholds
("grade_experience") and every rank's skill gate ("rank_skill"), each within what Halo 3 keeps, a threshold only where
the rank has that grade's icon. Another title's, or one that is not whole, is passed over */
static int model_read(struct json *json, struct model_tables *tables)
{
	struct model_tables one;
	char name[32], title[16] = "";
	int ranks = 0, skills = 0, whole = 1, rank, grade;

	memset(&one, 0, sizeof(one));
	if (!take(json, '{'))
		return 0;
	if (!take(json, '}'))
	{
		do
		{
			if (!json_string(json, name, sizeof(name)) || !take(json, ':'))
				return 0;
			if (!strcmp(name, "title"))
			{
				if (!json_string(json, title, sizeof(title)))
					return 0;
			}
			else if (!strcmp(name, "grade_experience"))
			{
				if (!take(json, '['))
					return 0;
				if (!take(json, ']'))
				{
					do
					{
						long long values[H3_RATINGS_GRADES];
						int held;

						if (!number_list_read(json, values, H3_RATINGS_GRADES, &held))
							return 0;
						if (held != H3_RATINGS_GRADES || ranks >= H3_RATINGS_RANKS)
							whole = 0;
						else
						{
							for (grade = 0; grade < H3_RATINGS_GRADES; grade++)
							{
								if (values[grade] < 0 || values[grade] > H3_RATINGS_MAXIMUM_EXPERIENCE ||
									(values[grade] != 0 && rank_icons[ranks][grade] < 0))
								{
									whole = 0;
								}
								one.grade_experience[ranks][grade] = (long)values[grade];
							}
						}
						ranks++;
					} while (take(json, ','));
					if (!take(json, ']'))
						return 0;
				}
			}
			else if (!strcmp(name, "rank_skill"))
			{
				long long values[H3_RATINGS_RANKS];

				if (!number_list_read(json, values, H3_RATINGS_RANKS, &skills))
					return 0;
				for (rank = 0; rank < skills && rank < H3_RATINGS_RANKS; rank++)
				{
					if (values[rank] < 0 || values[rank] > H3_RATINGS_MAXIMUM_SKILL)
						whole = 0;
					one.rank_skill[rank] = (long)values[rank];
				}
			}
			else if (!json_skip(json, 1))
				return 0;
		} while (take(json, ','));
		if (!take(json, '}'))
			return 0;
	}
	if (!strcmp(title, "halo3") && whole && ranks == H3_RATINGS_RANKS && skills == H3_RATINGS_RANKS)
	{
		one.have = 1;
		*tables = one;
	}
	return 1;
}

int h3_ratings_parse(const char *text, size_t size, const char *account, const char *handle, struct h3_rating *rating)
{
	struct json json;
	struct h3_rating found;
	struct model_tables tables;
	char name[32];
	int have = 0;

	memset(rating, 0, sizeof(*rating));
	memset(&found, 0, sizeof(found));
	tables.have = 0;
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
			int players;

			if (!json_string(&json, name, sizeof(name)) || !take(&json, ':'))
				return 0;
			players = !strcmp(name, "players");
			if (!players && strcmp(name, "models"))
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
				char one_account[H3_RATINGS_ACCOUNT], one_handle[H3_RATINGS_HANDLE];

				if (!players)
				{
					if (!model_read(&json, &tables))
						return 0;
					continue;
				}
				if (!player_read(&json, one_account, sizeof(one_account), one_handle, sizeof(one_handle), &one))
					return 0;
				/* (by account ID where both sides have one, else by handle; neither asked for: the first) */
				if (!have && (account && account[0] && one_account[0] ? same_handle(account, one_account) :
					!handle || !handle[0] ? !account || !account[0] : same_handle(handle, one_handle)))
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
	if (json.at != json.end)
		return 0;
	/* (the answer is well formed: its rank model for Halo 3 is the tables from here on) */
	if (tables.have)
	{
		memcpy(grade_experience, tables.grade_experience, sizeof(grade_experience));
		memcpy(rank_skill, tables.rank_skill, sizeof(rank_skill));
		tables_set = 1;
	}
	if (!have)
		return 0;
	*rating = found;
	return 1;
}

/* ---------- the ratings kept */

struct kept_rating
{
	int used;
	/* who: their Delta account ID's digits ("" none), their handle, their 64-bit ID */
	char account[H3_RATINGS_ACCOUNT];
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

/* a test file read as the service's answer (h3_ratings_parse, the one reader): zero when it cannot be opened */
static int file_parse(const char *path, const char *account, const char *handle, struct h3_rating *rating)
{
	FILE *file = fopen(path, "rb");
	char *text;

	if (!file)
		return 0;
	if ((text = malloc(H3_RATINGS_ANSWER_MAXIMUM_SIZE)) != NULL)
	{
		size_t size = fread(text, 1, H3_RATINGS_ANSWER_MAXIMUM_SIZE, file);

		h3_ratings_parse(text, size, account, handle, rating);
		free(text);
	}
	fclose(file);
	return 1;
}

/* the test files' answer for a player (the rating not valid when they have no such player): HALO_TEST_H3_RATINGS names
the players' file, which may hold the rank models too; HALO_TEST_H3_RATING_MODELS a file of the models alone, read first */
static void answer_from_files(const char *account, const char *handle, struct h3_rating *rating)
{
	const char *models = getenv("HALO_TEST_H3_RATING_MODELS"), *players = getenv("HALO_TEST_H3_RATINGS");

	if (models && models[0])
		file_parse(models, NULL, NULL, rating);
	memset(rating, 0, sizeof(*rating));
	if (players && players[0])
		file_parse(players, account, handle, rating);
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

/* a kept rating asked for again where a refresh is due: the service's answer (by the player's 64-bit ID), the test
files' while the service is not built, else none. While the service says to wait, what was last heard stays, and it is
asked again a second later */
static void kept_ask(struct kept_rating *entry, int first_of_file)
{
	struct h3_rating rating;
	time_t now = time(NULL);
	const char *account = first_of_file ? NULL : entry->account, *handle = first_of_file ? NULL : entry->handle;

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
			answer_from_files(account, handle, &rating);
	}
#else
	answer_from_files(account, handle, &rating);
#endif
	entry->rating = rating;
	entry->asked = refresh_count;
	entry->waited = 0;
}

int h3_ratings_local(const char *account, const char *handle, unsigned long long player, struct h3_rating *rating)
{
	struct kept_rating *entry = &kept[0];

	if (!account)
		account = "";
	if (!handle)
		handle = "";
	if (!entry->used || entry->player != player || strcmp(entry->handle, handle) || strcmp(entry->account, account))
	{
		memset(entry, 0, sizeof(*entry));
		entry->used = 1;
		entry->player = player;
		snprintf(entry->account, sizeof(entry->account), "%s", account);
		snprintf(entry->handle, sizeof(entry->handle), "%s", handle);
	}
	/* (a profile with no handle: the test file's first player) */
	kept_ask(entry, !handle[0]);
	*rating = entry->rating;
	return rating->valid;
}

int h3_ratings_player(const char *account, const char *handle, unsigned long long player, struct h3_rating *rating)
{
	struct kept_rating *entry = NULL;
	int index, oldest = 1;

	memset(rating, 0, sizeof(*rating));
	if (!account)
		account = "";
	if (!handle)
		handle = "";
	if (!account[0] && !handle[0])
		return 0;
	/* (kept by account ID where the player has one, by handle otherwise) */
	for (index = 1; index < H3_RATINGS_KEPT; index++)
	{
		if (kept[index].used && (account[0] ? same_handle(kept[index].account, account) :
			!kept[index].account[0] && same_handle(kept[index].handle, handle)))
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
		snprintf(entry->account, sizeof(entry->account), "%s", account);
	}
	snprintf(entry->handle, sizeof(entry->handle), "%s", handle);
	entry->player = player;
	kept_ask(entry, 0);
	*rating = entry->rating;
	return rating->valid;
}
