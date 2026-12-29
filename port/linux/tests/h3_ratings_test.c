/*
H3_RATINGS_TEST.C

Halo 3's rank rule and the ratings answer's reader (port/linux/game/halo3/
h3_ratings.c): the tables' edges, the next promotion, the player classes,
the answer's fields and what a bad answer comes to, and the test file read
in the service's place.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "../game/halo3/h3_ratings.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); failures++; } } while (0)

static void expect_rank(long base, long penalty, long skill, short rank, short grade, short icon, int line)
{
	struct h3_rank got;

	h3_ratings_rank(base, penalty, skill, &got);
	if (got.rank != rank || got.grade != grade || got.icon != icon || got.experience != base - penalty)
	{
		printf("FAIL line %d: %ld less %ld at skill %ld: rank %d grade %d icon %d (wanted %d %d %d)\n", line, base, penalty, skill,
			got.rank, got.grade, got.icon, rank, grade, icon);
		failures++;
	}
}

#define RANK(base, penalty, skill, rank, grade, icon) expect_rank(base, penalty, skill, rank, grade, icon, __LINE__)

static void test_rule(void)
{
	/* never earned any: no rank, whatever the penalty or the skill */
	RANK(0, 0, 1, 0, 0, 0);
	RANK(0, 5, 50, 0, 0, 0);
	RANK(0, -5, 50, 0, 0, 0);
	/* the penalty took it all: the first rank */
	RANK(5, 5, 1, 1, 0, 1);
	RANK(5, 90, 50, 1, 0, 1);
	/* each rank's first grade, and the step under it */
	RANK(1, 0, 1, 1, 0, 1);
	RANK(2, 0, 1, 2, 0, 2);
	RANK(3, 0, 1, 2, 1, 3);
	RANK(4, 0, 1, 2, 1, 3);
	RANK(5, 0, 1, 3, 0, 4);
	RANK(7, 0, 1, 3, 1, 5);
	RANK(9, 0, 1, 3, 1, 5);
	RANK(10, 0, 1, 4, 0, 6);
	RANK(15, 0, 1, 4, 1, 7);
	RANK(19, 0, 1, 4, 1, 7);
	RANK(20, 0, 1, 5, 0, 8);
	RANK(40, 0, 1, 5, 2, 10);
	RANK(49, 0, 1, 5, 2, 10);
	RANK(50, 0, 1, 6, 0, 11);
	RANK(60, 0, 1, 6, 1, 12);
	/* a penalty counts against the grade */
	RANK(60, 1, 1, 6, 0, 11);
	RANK(60, -90, 1, 6, 2, 13);
	/* the skill gate: without it, the highest enlisted grade the experience reaches */
	RANK(70, 0, 9, 6, 1, 12);
	RANK(70, 0, 10, 7, 0, 15);
	RANK(149, 0, 9, 6, 1, 12);
	RANK(150, 0, 9, 6, 2, 13);
	RANK(5000, 0, 1, 6, 3, 14);
	RANK(5000, 0, 9, 6, 3, 14);
	RANK(5000, 0, 10, 7, 3, 18);
	RANK(5000, 0, 19, 7, 3, 18);
	RANK(5000, 0, 20, 8, 3, 22);
	RANK(5000, 0, 30, 9, 3, 26);
	RANK(5000, 0, 34, 9, 3, 26);
	RANK(5000, 0, 35, 10, 3, 30);
	RANK(5000, 0, 40, 11, 3, 34);
	RANK(5000, 0, 45, 12, 3, 38);
	RANK(5000, 0, 49, 12, 3, 38);
	RANK(5000, 0, 50, 13, 3, 42);
	RANK(4999, 0, 50, 13, 2, 41);
	RANK(131071, 0, 50, 13, 3, 42);
	/* a high skill with little experience: a rank whose first grade is not reached falls to the one under */
	RANK(69, 0, 50, 6, 1, 12);
	RANK(99, 0, 50, 7, 1, 16);
	RANK(100, 0, 50, 8, 0, 19);
	RANK(600, 0, 50, 13, 0, 39);
	RANK(599, 0, 50, 12, 0, 35);
	/* the grades a rank has not */
	CHECK(h3_ratings_icon(0, 1) == -1);
	CHECK(h3_ratings_icon(1, 1) == -1);
	CHECK(h3_ratings_icon(2, 2) == -1);
	CHECK(h3_ratings_icon(5, 3) == -1);
	CHECK(h3_ratings_icon(5, 2) == 10);
	CHECK(h3_ratings_icon(6, 0) == 11);
	CHECK(h3_ratings_icon(13, 3) == 42);
	CHECK(h3_ratings_icon(14, 0) == -1);
	CHECK(h3_ratings_icon(-1, 0) == -1);
	CHECK(h3_ratings_icon(3, 4) == -1);
	{
		short rank, grade, icons = 0;

		/* every icon once, in order */
		for (rank = 0; rank < H3_RATINGS_RANKS; rank++)
			for (grade = 0; grade < H3_RATINGS_GRADES; grade++)
				if (h3_ratings_icon(rank, grade) != -1)
					CHECK(h3_ratings_icon(rank, grade) == icons++);
		CHECK(icons == H3_RATINGS_ICONS);
	}
}

static void test_next(void)
{
	/* the next grade by experience */
	CHECK(h3_ratings_next_rank_experience(0, 1) == 1);
	CHECK(h3_ratings_next_rank_experience(1, 1) == 2);
	CHECK(h3_ratings_next_rank_experience(40, 1) == 50);
	CHECK(h3_ratings_next_rank_experience(60, 1) == 150);
	CHECK(h3_ratings_next_rank_experience(300, 1) == -1);
	CHECK(h3_ratings_next_rank_experience(300, 10) == 400);
	CHECK(h3_ratings_next_rank_experience(70, 10) == 85);
	CHECK(h3_ratings_next_rank_experience(5000, 50) == -1);
	CHECK(h3_ratings_next_rank_experience(4999, 50) == 5000);
	/* the skill that opens a rank the experience is already enough for */
	CHECK(h3_ratings_next_rank_skill(0, 1) == -1);
	CHECK(h3_ratings_next_rank_skill(69, 1) == -1);
	CHECK(h3_ratings_next_rank_skill(70, 1) == 10);
	CHECK(h3_ratings_next_rank_skill(70, 10) == -1);
	CHECK(h3_ratings_next_rank_skill(100, 10) == 20);
	CHECK(h3_ratings_next_rank_skill(5000, 45) == 50);
	CHECK(h3_ratings_next_rank_skill(5000, 50) == -1);
	/* both: 60 EXP at skill 1 can reach grade 3 at 150, or a lieutenant at skill 10 once at 70 - not yet */
	CHECK(h3_ratings_next_rank_experience(60, 1) == 150 && h3_ratings_next_rank_skill(60, 1) == -1);
	CHECK(h3_ratings_next_rank_experience(150, 1) == 300 && h3_ratings_next_rank_skill(150, 1) == 10);
}

static void test_class(void)
{
	struct h3_rating rating;

	memset(&rating, 0, sizeof(rating));
	CHECK(h3_ratings_player_class(NULL) == _h3_ratings_class_none);
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_none);
	rating.valid = 1;
	rating.highest_skill = 1;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_none);
	rating.social = 1;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_recruit);
	rating.social = 0;
	rating.experience_base = 1;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_recruit);
	rating.experience_base = 5;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_graduate);
	rating.experience_base = 1;
	rating.ranked = 4;
	rating.social = 6;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_graduate);
	rating.experience_base = 20;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_spartan);
	rating.experience_base = 5000;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_spartan);
	rating.highest_skill = 10;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_officer);
	/* a penalty that takes the rank away takes the class with it */
	rating.experience_penalty = 4990;
	CHECK(h3_ratings_player_class(&rating) == _h3_ratings_class_graduate);
}

static int parse(const char *text, const char *handle, struct h3_rating *rating)
{
	return h3_ratings_parse(text, strlen(text), NULL, handle, rating);
}

static const char answer[] =
	"{\"title\":\"halo3\",\"players\":["
	"{\"handle\":\"church\",\"experience\":{\"base\":640,\"penalty\":12},\"highest_skill\":37,"
	"\"games\":{\"ranked\":210,\"social\":95,\"custom\":31},"
	"\"playlists\":[{\"id\":\"team_slayer\",\"skill\":35},{\"id\":\"lone_wolves\",\"skill\":22}]},"
	"{\"handle\":\"Caboose\",\"experience\":{\"base\":3,\"penalty\":0},\"highest_skill\":1,"
	"\"games\":{\"ranked\":0,\"social\":4,\"custom\":0},\"playlists\":[],\"later\":{\"a\":[1,2,{\"b\":null}]}},"
	"{\"handle\":\"sarge\",\"experience\":{\"base\":900000,\"penalty\":-5},\"highest_skill\":77,\"games\":{}}"
	"]}";

static void test_parse(void)
{
	struct h3_rating rating;
	struct h3_rank rank;

	CHECK(parse(answer, "church", &rating) && rating.valid);
	CHECK(rating.experience_base == 640 && rating.experience_penalty == 12 && rating.highest_skill == 37);
	CHECK(rating.ranked == 210 && rating.social == 95 && rating.custom == 31);
	CHECK(rating.playlist_count == 2 && !strcmp(rating.playlists[1].id, "lone_wolves") && rating.playlists[1].skill == 22);
	CHECK(h3_ratings_playlist_skill(&rating, "team_slayer") == 35);
	CHECK(h3_ratings_playlist_skill(&rating, "big_team") == -1);
	CHECK(h3_ratings_playlist_skill(&rating, NULL) == -1);
	h3_ratings_rank(rating.experience_base, rating.experience_penalty, rating.highest_skill, &rank);
	CHECK(rank.experience == 628 && rank.rank == 10 && rank.grade == 1 && rank.icon == 28);
	/* a handle in other capitals; a field the reader does not know */
	CHECK(parse(answer, "caboose", &rating) && rating.experience_base == 3 && rating.social == 4 && rating.playlist_count == 0);
	CHECK(parse(answer, "CHURCH", &rating) && rating.experience_base == 640);
	/* numbers past what Halo 3 keeps are held to it */
	CHECK(parse(answer, "sarge", &rating) && rating.experience_base == H3_RATINGS_MAXIMUM_EXPERIENCE &&
		rating.experience_penalty == -5 && rating.highest_skill == H3_RATINGS_MAXIMUM_SKILL && rating.ranked == 0);
	/* no handle: the first player */
	CHECK(parse(answer, NULL, &rating) && rating.experience_base == 640);
	CHECK(parse(answer, "", &rating) && rating.experience_base == 640);
	/* a player the answer has not: no rating */
	CHECK(!parse(answer, "tucker", &rating) && !rating.valid);
	CHECK(h3_ratings_playlist_skill(&rating, "team_slayer") == -1);
	/* a player with nothing yet is valid: no rank earned, the lowest skill */
	CHECK(parse("{\"players\":[{\"handle\":\"new\"}]}", "new", &rating) && rating.valid && rating.experience_base == 0 &&
		rating.highest_skill == 1);
	/* answers that are not well formed, or empty */
	CHECK(!parse("", NULL, &rating) && !rating.valid);
	CHECK(!parse("{}", NULL, &rating));
	CHECK(!parse("{\"players\":[]}", NULL, &rating));
	CHECK(!parse("{\"players\":[{\"handle\":\"a\",\"experience\":{\"base\":1.5}}]}", "a", &rating));
	CHECK(!parse("{\"players\":[{\"handle\":\"a\",\"experience\":7}]}", "a", &rating));
	CHECK(!parse("{\"players\":[{\"handle\":\"a\"}]", "a", &rating));
	CHECK(!parse("{\"players\":[{\"handle\":\"a\"}]} x", "a", &rating));
	CHECK(!parse("[1,2]", NULL, &rating));
	CHECK(!h3_ratings_parse(NULL, 0, NULL, NULL, &rating));
	CHECK(!h3_ratings_parse(answer, sizeof(answer) / 2, NULL, "church", &rating) && !rating.valid);
}

/* the test file in the service's place: asked once a refresh, the first player's for a profile with no handle */
static void test_kept(const char *folder)
{
	struct h3_rating rating;
	char path[1024];
	FILE *file;

	CHECK(!h3_ratings_local(NULL, "", 0, &rating) && !rating.valid);
	CHECK(!h3_ratings_player(NULL, "church", 7, &rating));
	snprintf(path, sizeof(path), "%s/ratings.json", folder);
	file = fopen(path, "wb");
	CHECK(file != NULL);
	if (!file)
		return;
	fputs(answer, file);
	fclose(file);
	setenv("HALO_TEST_H3_RATINGS", path, 1);
	/* what was heard stays until a refresh */
	CHECK(!h3_ratings_local(NULL, "", 0, &rating));
	h3_ratings_refresh();
	CHECK(h3_ratings_local(NULL, "", 0, &rating) && rating.experience_base == 640);
	CHECK(h3_ratings_player(NULL, "Caboose", 7, &rating) && rating.experience_base == 3);
	CHECK(!h3_ratings_player(NULL, "tucker", 8, &rating));
	CHECK(!h3_ratings_player(NULL, "", 9, &rating));
	CHECK(!h3_ratings_player(NULL, NULL, 9, &rating));
	/* another profile: asked at once */
	CHECK(h3_ratings_local(NULL, "caboose", 5, &rating) && rating.experience_base == 3);
	CHECK(!h3_ratings_local(NULL, "tucker", 6, &rating));
	/* the file gone: no rating after the next refresh */
	remove(path);
	CHECK(h3_ratings_player(NULL, "caboose", 7, &rating));
	h3_ratings_refresh();
	CHECK(!h3_ratings_player(NULL, "caboose", 7, &rating));
	unsetenv("HALO_TEST_H3_RATINGS");
}

/* a player looked for by account ID where both sides have one; the rank model of the answer in the tables' place */
static void test_accounts_and_models(const char *folder)
{
	static const char accounts[] =
		"{\"players\":["
		"{\"account_id\":\"00112233445566778899aabbccddeeff\",\"handle\":\"old_name\",\"experience\":{\"base\":50,\"penalty\":0},\"highest_skill\":1},"
		"{\"handle\":\"plain\",\"experience\":{\"base\":7,\"penalty\":0},\"highest_skill\":1}]}";
	/* (every rank ten times dearer, the officers' gates five lower) */
	static const char models[] =
		"{\"models\":[{\"title\":\"halo2\",\"grade_experience\":[[1,2,3,4]],\"rank_skill\":[1]},"
		"{\"title\":\"halo3\",\"grade_experience\":[[0,0,0,0],[10,0,0,0],[20,30,0,0],[50,70,0,0],[100,150,0,0],[200,300,400,0],"
		"[500,600,1500,3000],[700,850,2000,4000],[1000,1500,3000,6000],[2000,3000,6000,12000],[3000,4500,9000,18000],"
		"[4000,6000,12000,24000],[5000,10000,20000,40000],[6000,12000,25000,50000]],"
		"\"rank_skill\":[0,0,0,0,0,0,0,5,15,25,30,35,40,45]}]}";
	/* (a rank short, a grade the rank has no icon for, a gate past the highest skill: none of them taken) */
	static const char *const broken[] =
	{
		"{\"models\":[{\"title\":\"halo3\",\"grade_experience\":[[0,0,0,0],[9,0,0,0]],\"rank_skill\":[0,0,0,0,0,0,0,5,15,25,30,35,40,45]}]}",
		"{\"models\":[{\"title\":\"halo3\",\"grade_experience\":[[0,0,0,0],[9,9,0,0],[20,30,0,0],[50,70,0,0],[100,150,0,0],[200,300,400,0],"
		"[500,600,1500,3000],[700,850,2000,4000],[1000,1500,3000,6000],[2000,3000,6000,12000],[3000,4500,9000,18000],"
		"[4000,6000,12000,24000],[5000,10000,20000,40000],[6000,12000,25000,50000]],\"rank_skill\":[0,0,0,0,0,0,0,5,15,25,30,35,40,45]}]}",
		"{\"models\":[{\"title\":\"halo3\",\"grade_experience\":[[0,0,0,0],[9,0,0,0],[20,30,0,0],[50,70,0,0],[100,150,0,0],[200,300,400,0],"
		"[500,600,1500,3000],[700,850,2000,4000],[1000,1500,3000,6000],[2000,3000,6000,12000],[3000,4500,9000,18000],"
		"[4000,6000,12000,24000],[5000,10000,20000,40000],[6000,12000,25000,50000]],\"rank_skill\":[0,0,0,0,0,0,0,5,15,25,30,35,40,51]}]}",
		"{\"models\":[{\"title\":\"halo3\",\"grade_experience\":[[0,0,0,0]",
	};
	struct h3_rating rating;
	char path[1024];
	FILE *file;
	size_t k;

	/* by account ID whatever the handle; by handle for a player of the answer with no account ID; never the wrong account */
	CHECK(h3_ratings_parse(accounts, strlen(accounts), "00112233445566778899AABBCCDDEEFF", "new_name", &rating) && rating.experience_base == 50);
	CHECK(h3_ratings_parse(accounts, strlen(accounts), "ffffffffffffffffffffffffffffffff", "plain", &rating) && rating.experience_base == 7);
	CHECK(!h3_ratings_parse(accounts, strlen(accounts), "ffffffffffffffffffffffffffffffff", "old_name", &rating));
	CHECK(h3_ratings_parse(accounts, strlen(accounts), NULL, "old_name", &rating) && rating.experience_base == 50);
	CHECK(h3_ratings_parse(accounts, strlen(accounts), NULL, NULL, &rating) && rating.experience_base == 50);
	/* the kept ratings: by account ID */
	snprintf(path, sizeof(path), "%s/accounts.json", folder);
	file = fopen(path, "wb");
	CHECK(file != NULL);
	if (file)
	{
		fputs(accounts, file);
		fclose(file);
		setenv("HALO_TEST_H3_RATINGS", path, 1);
		h3_ratings_refresh();
		CHECK(h3_ratings_player("00112233445566778899aabbccddeeff", "new_name", 3, &rating) && rating.experience_base == 50);
		CHECK(!h3_ratings_player("0123456789abcdef0123456789abcdef", "old_name", 4, &rating));
		CHECK(h3_ratings_player(NULL, "plain", 5, &rating) && rating.experience_base == 7);
	}
	/* the models: none in the answer, the defaults stay; Halo 3's whole model replaces them (no player there: zero) */
	expect_rank(10, 0, 1, 4, 0, 6, __LINE__);
	CHECK(!h3_ratings_parse(models, strlen(models), NULL, NULL, &rating));
	expect_rank(10, 0, 1, 1, 0, 1, __LINE__);
	expect_rank(100, 0, 1, 4, 0, 6, __LINE__);
	expect_rank(700, 0, 4, 6, 1, 12, __LINE__);
	expect_rank(700, 0, 5, 7, 0, 15, __LINE__);
	CHECK(h3_ratings_next_rank_experience(100, 1) == 150);
	CHECK(h3_ratings_next_rank_skill(700, 4) == 5);
	/* a model that is not whole, or an answer not well formed, changes nothing */
	for (k = 0; k < sizeof(broken) / sizeof(broken[0]); k++)
	{
		h3_ratings_parse(broken[k], strlen(broken[k]), NULL, NULL, &rating);
		expect_rank(10, 0, 1, 1, 0, 1, __LINE__);
	}
	h3_ratings_tables_default();
	expect_rank(10, 0, 1, 4, 0, 6, __LINE__);
	/* the models' own test file, read before the players' */
	snprintf(path, sizeof(path), "%s/models.json", folder);
	file = fopen(path, "wb");
	CHECK(file != NULL);
	if (file)
	{
		fputs(models, file);
		fclose(file);
		setenv("HALO_TEST_H3_RATING_MODELS", path, 1);
		h3_ratings_refresh();
		CHECK(h3_ratings_player(NULL, "plain", 5, &rating) && rating.experience_base == 7);
		expect_rank(10, 0, 1, 1, 0, 1, __LINE__);
		unsetenv("HALO_TEST_H3_RATING_MODELS");
	}
	unsetenv("HALO_TEST_H3_RATINGS");
	h3_ratings_tables_default();
}

int main(int argc, char **argv)
{
	test_rule();
	test_next();
	test_class();
	test_parse();
	test_kept(argc > 1 ? argv[1] : ".");
	test_accounts_and_models(argc > 1 ? argv[1] : ".");
	if (failures)
	{
		printf("%d failures\n", failures);
		return 1;
	}
	printf("ok\n");
	return 0;
}
