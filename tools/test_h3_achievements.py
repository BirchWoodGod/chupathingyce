"""Halo 3's and Halo 3: ODST's achievements (port/linux/game/halo3/
h3_achievement_rules.h): the lists by number and name, when a game lets one
be earned, what a kill earns, the profile's record with its pending grants,
the award as the service is sent it, and the service's names.

The header is compiled with the system's C compiler and its rules run."""
import shutil
import subprocess
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parent.parent
HEADER = ROOT / "port" / "linux" / "game" / "halo3" / "h3_achievement_rules.h"

PROGRAM = r"""
#include <stdio.h>
#include "h3_achievement_rules.h"

#define CHECK(x) do { if (!(x)) { printf("FAILED %s (line %d)\n", #x, __LINE__); failed++; } } while (0)

static struct h3_achievement_game game(int campaign, int difficulty, int matchmade, int ranked, int teams)
{
	struct h3_achievement_game g;

	g.campaign = campaign;
	g.difficulty = difficulty;
	g.matchmade = matchmade;
	g.ranked = ranked;
	g.teams = teams;
	return g;
}

static struct h3_achievement_kill kill(int kind, int chain, int spree, int mongoose)
{
	struct h3_achievement_kill k;

	memset(&k, 0, sizeof(k));
	k.kind = kind;
	k.chain = chain;
	k.spree = spree;
	k.mongoose = mongoose;
	return k;
}

int main(int argc, char **argv)
{
	static struct h3_achievement_store store, again;
	struct h3_achievement_game easy = game(1, 0, 0, 0, 0), normal = game(1, 1, 0, 0, 0), custom = game(0, 0, 0, 0, 0);
	struct h3_achievement_game custom_teams = game(0, 0, 0, 0, 1), social = game(0, 0, 1, 0, 0), social_teams = game(0, 0, 1, 0, 1);
	struct h3_achievement_game ranked = game(0, 0, 1, 1, 0), ranked_teams = game(0, 0, 1, 1, 1), ranked_flag_alone = game(0, 0, 0, 1, 0);
	struct odst_achievement_rule rules[3];
	struct h3_achievement_kills kills;
	struct h3_achievement_kill k;
	struct h3_achievement_record *record;
	char line[512], name[64], path[1024];
	int failed = 0, count, n;
	const char *const *names;
	FILE *file;

	if (argc < 2)
		return 2;

	/* the lists */
	names = h3_achievement_names(H3_ACHIEVEMENT_TITLE_HALO3, &count);
	CHECK(count == 57);
	CHECK(!strcmp(names[0], "complete_mission_jungle"));
	CHECK(!strcmp(names[48], "full_vehicle_kill"));
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_complete_mission_jungle") == 0);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_complete_campaign_legendary") == 11);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_iron_skull") == 22);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_mvp") == 35);
	/* (36 to 45 by the maps' own names) */
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_triple_kill") == 36);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_overkill") == 37);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_kill_frenzy") == 38);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_laser_or_missle_kill_banshee") == 45);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "mvp") == 35);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_ace_mind_the_gap") == 49);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_ace_final_grunt") == 56);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_tourist") == -1);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_HALO3, NULL) == -1);
	names = h3_achievement_names(H3_ACHIEVEMENT_TITLE_ODST, &count);
	CHECK(count == 47);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_ODST, "_achievement_beat_sc100") == 0);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_ODST, "_achievement_beat_campaign_normal") == 8);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_ODST, "_achievement_tourist") == 46);
	CHECK(h3_achievement_named(H3_ACHIEVEMENT_TITLE_ODST, "_achievement_ace_one_got_away") == -1);
	CHECK(!strcmp(h3_achievement_name(H3_ACHIEVEMENT_TITLE_ODST, 22), "headcase"));
	CHECK(!h3_achievement_name(H3_ACHIEVEMENT_TITLE_ODST, 47)[0]);
	CHECK(h3_achievement_mission(H3_ACHIEVEMENT_TITLE_HALO3, "010_jungle") == 0);
	CHECK(h3_achievement_mission(H3_ACHIEVEMENT_TITLE_HALO3, "120_halo") == 8);
	CHECK(h3_achievement_mission(H3_ACHIEVEMENT_TITLE_HALO3, "005_intro") == -1);
	CHECK(h3_achievement_mission(H3_ACHIEVEMENT_TITLE_ODST, "l300") == 7);
	CHECK(h3_achievement_mission(H3_ACHIEVEMENT_TITLE_ODST, "h100") == -1);

	/* when a game lets one be earned, by number */
	for (n = 0; n <= 21; n++)
	{
		CHECK(h3_achievement_allowed(n, &easy));
		CHECK(!h3_achievement_allowed(n, &custom));
		CHECK(!h3_achievement_allowed(n, &ranked));
	}
	for (n = 22; n <= 30; n++)
	{
		CHECK(!h3_achievement_allowed(n, &easy));
		CHECK(h3_achievement_allowed(n, &normal));
		CHECK(!h3_achievement_allowed(n, &ranked));
	}
	for (n = 31; n <= 33; n++)
	{
		CHECK(h3_achievement_allowed(n, &custom));
		CHECK(h3_achievement_allowed(n, &easy));
	}
	for (n = 34; n <= 42; n++)
	{
		if (n == 35)
			continue;
		CHECK(h3_achievement_allowed(n, &ranked));
		CHECK(!h3_achievement_allowed(n, &ranked_teams));
		CHECK(!h3_achievement_allowed(n, &social));
		CHECK(!h3_achievement_allowed(n, &custom));
		CHECK(!h3_achievement_allowed(n, &ranked_flag_alone));
		CHECK(!h3_achievement_allowed(n, &normal));
	}
	CHECK(h3_achievement_allowed(35, &ranked_teams));
	CHECK(!h3_achievement_allowed(35, &ranked));
	CHECK(!h3_achievement_allowed(35, &social_teams));
	CHECK(!h3_achievement_allowed(35, &custom_teams));
	CHECK(h3_achievement_allowed(43, &social));
	CHECK(h3_achievement_allowed(43, &ranked));
	CHECK(!h3_achievement_allowed(43, &social_teams));
	CHECK(!h3_achievement_allowed(43, &custom));
	CHECK(!h3_achievement_allowed(43, &normal));
	for (n = 44; n <= 46; n += 2)
	{
		CHECK(h3_achievement_allowed(n, &ranked));
		CHECK(!h3_achievement_allowed(n, &ranked_teams));
		CHECK(h3_achievement_allowed(n, &easy));
		CHECK(!h3_achievement_allowed(n, &social));
		CHECK(!h3_achievement_allowed(n, &custom));
	}
	for (n = 45; n <= 48; n += n == 45 ? 2 : 1)
	{
		CHECK(h3_achievement_allowed(n, &ranked));
		CHECK(h3_achievement_allowed(n, &ranked_teams));
		CHECK(h3_achievement_allowed(n, &easy));
		CHECK(!h3_achievement_allowed(n, &social_teams));
		CHECK(!h3_achievement_allowed(n, &custom));
	}
	CHECK(h3_achievement_allowed(49, &custom));
	CHECK(!h3_achievement_allowed(-1, &normal));

	/* ODST's tag */
	memset(rules, 0, sizeof(rules));
	rules[0].achievement = 0;
	snprintf(rules[0].level, sizeof(rules[0].level), "sc100");
	rules[0].flags = ODST_ACHIEVEMENT_NOT_FIREFIGHT;
	rules[1].achievement = 12;
	rules[1].flags = ODST_ACHIEVEMENT_HUB_ONLY;
	rules[2].achievement = 36;
	rules[2].flags = ODST_ACHIEVEMENT_NOT_CAMPAIGN | ODST_ACHIEVEMENT_NOT_HUB;
	CHECK(odst_achievement_allowed(rules, 3, 0, "sc100", 0, 0));
	CHECK(!odst_achievement_allowed(rules, 3, 0, "sc110", 0, 0));
	CHECK(!odst_achievement_allowed(rules, 3, 0, "sc100", 1, 0));
	CHECK(odst_achievement_allowed(rules, 3, 12, "h100", 0, 1));
	CHECK(!odst_achievement_allowed(rules, 3, 12, "sc100", 0, 0));
	CHECK(odst_achievement_allowed(rules, 3, 36, "sc100", 1, 0));
	CHECK(!odst_achievement_allowed(rules, 3, 36, "sc100", 0, 0));
	CHECK(!odst_achievement_allowed(rules, 3, 36, "h100", 1, 1));
	CHECK(odst_achievement_allowed(rules, 3, 46, "c100", 0, 0));
	CHECK(odst_achievement_allowed(NULL, 0, 5, "sc150", 0, 0));
	CHECK(!odst_achievement_allowed(rules, 3, -1, "sc100", 0, 0));
	CHECK(odst_achievement_rule_of(rules, 3, 12) == &rules[1]);
	CHECK(!odst_achievement_rule_of(rules, 3, 13));

	/* what a kill earns */
	memset(&kills, 0, sizeof(kills));
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 1, 1, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 2, 2, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 3, 3, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 36);
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 4, 4, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 37);
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 5, 5, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 1, 10, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 38);
	/* the laser's pair: two in a chain, both the laser's */
	memset(&kills, 0, sizeof(kills));
	k = kill(H3_ACHIEVEMENT_KILL_LASER, 1, 1, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	k = kill(H3_ACHIEVEMENT_KILL_LASER, 1, 2, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	k = kill(H3_ACHIEVEMENT_KILL_LASER, 2, 3, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 34);
	k = kill(H3_ACHIEVEMENT_KILL_OTHER, 3, 4, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 36);
	/* three in a chain with the sword; a death between forgets the kills */
	memset(&kills, 0, sizeof(kills));
	k = kill(H3_ACHIEVEMENT_KILL_SWORD, 1, 1, 0);
	h3_achievement_kill_earns(&kills, &k);
	k = kill(H3_ACHIEVEMENT_KILL_SWORD, 2, 2, 0);
	h3_achievement_kill_earns(&kills, &k);
	k = kill(H3_ACHIEVEMENT_KILL_SWORD, 3, 3, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == ((1ULL << 36) | (1ULL << 39)));
	h3_achievement_kills_forget(&kills);
	k = kill(H3_ACHIEVEMENT_KILL_SWORD, 3, 1, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 36);
	/* a splatter, from a Mongoose or not */
	memset(&kills, 0, sizeof(kills));
	k = kill(H3_ACHIEVEMENT_KILL_SPLATTER, 1, 1, 0);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	k = kill(H3_ACHIEVEMENT_KILL_SPLATTER, 1, 2, 1);
	CHECK(h3_achievement_kill_earns(&kills, &k) == 1ULL << 40);
	/* five melee kills in a game (deaths between do not matter), five stuck grenades */
	memset(&kills, 0, sizeof(kills));
	for (n = 1; n <= 5; n++)
	{
		k = kill(H3_ACHIEVEMENT_KILL_MELEE, 1, 1, 0);
		h3_achievement_kills_forget(&kills);
		CHECK((h3_achievement_kill_earns(&kills, &k) != 0) == (n == 5));
	}
	CHECK(kills.melee_kills == 5);
	memset(&kills, 0, sizeof(kills));
	for (n = 1; n <= 5; n++)
	{
		k = kill(H3_ACHIEVEMENT_KILL_STICKY, 1, n, 0);
		CHECK(h3_achievement_kill_earns(&kills, &k) == (n == 5 ? 1ULL << 42 : 0));
	}
	/* (the sword's are not melee kills) */
	memset(&kills, 0, sizeof(kills));
	for (n = 1; n <= 5; n++)
	{
		k = kill(H3_ACHIEVEMENT_KILL_SWORD, 1, n, 0);
		CHECK(h3_achievement_kill_earns(&kills, &k) == 0);
	}

	/* the record: grants, pending and sent, levels, written and read again */
	memset(&store, 0, sizeof(store));
	record = h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_complete_mission_jungle", 1798500000LL, "");
	CHECK(record && record->number == 0 && !record->sent && !strcmp(record->name, "complete_mission_jungle"));
	CHECK(!h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_complete_mission_jungle", 1798500001LL, ""));
	CHECK(!h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "complete_mission_jungle", 1798500001LL, ""));
	record = h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_triple_kill", 1798500002LL, "00ff00ff");
	CHECK(record && record->number == 36 && !strcmp(record->game, "00ff00ff"));
	record = h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_ODST, "_achievement_ace_one_got_away", 1798500003LL, "");
	CHECK(record && record->number == -1);
	/* (the same name under another title is its own) */
	CHECK(h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_ODST, "_achievement_triple_kill", 1798500004LL, "") != NULL);
	CHECK(!h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "", 1, ""));
	CHECK(store.record_count == 4);
	CHECK(h3_achievement_store_find(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_triple_kill") != NULL);
	CHECK(!h3_achievement_store_find(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_overkill"));
	/* pending: in the order earned; one taken is not sent again; the rest still wait */
	CHECK(h3_achievement_store_pending(&store, 0) == 0);
	store.records[0].sent = 1;
	CHECK(h3_achievement_store_pending(&store, 0) == 1);
	CHECK(h3_achievement_store_pending(&store, 2) == 2);
	store.records[1].sent = store.records[2].sent = store.records[3].sent = 1;
	CHECK(h3_achievement_store_pending(&store, 0) == -1);
	store.records[2].sent = 0;
	/* levels and the campaign's */
	CHECK(h3_achievement_store_campaign(&store, H3_ACHIEVEMENT_TITLE_HALO3) == -1);
	for (n = 0; n < H3_ACHIEVEMENT_MISSIONS; n++)
		CHECK(h3_achievement_store_level(&store, H3_ACHIEVEMENT_TITLE_HALO3, h3_achievement_mission_map(H3_ACHIEVEMENT_TITLE_HALO3, n), n == 3 ? 1 : 2, n & 1));
	CHECK(!h3_achievement_store_level(&store, H3_ACHIEVEMENT_TITLE_HALO3, "010_jungle", 2, 0));
	CHECK(h3_achievement_store_level(&store, H3_ACHIEVEMENT_TITLE_HALO3, "010_jungle", 2, 1));
	CHECK(h3_achievement_store_campaign(&store, H3_ACHIEVEMENT_TITLE_HALO3) == 1);
	CHECK(h3_achievement_store_level(&store, H3_ACHIEVEMENT_TITLE_HALO3, "040_voi", 3, 0));
	CHECK(h3_achievement_store_campaign(&store, H3_ACHIEVEMENT_TITLE_HALO3) == 2);
	CHECK(h3_achievement_store_campaign(&store, H3_ACHIEVEMENT_TITLE_ODST) == -1);
	CHECK(!h3_achievement_store_level(&store, H3_ACHIEVEMENT_TITLE_HALO3, "010_jungle", 4, 0));
	CHECK(h3_achievement_store_level_done(&store, H3_ACHIEVEMENT_TITLE_HALO3, "040_voi") == 0xA);
	store.primary_skulls = 0x105;
	store.secondary_skulls = 0x3;
	snprintf(store.other[store.other_count++], H3_ACHIEVEMENT_LINE_SIZE, "later 1 2 3");
	snprintf(path, sizeof(path), "%s/halo3_achievements.txt", argv[1]);
	file = fopen(path, "wb");
	CHECK(file != NULL);
	if (file)
	{
		h3_achievement_store_write(&store, file);
		fclose(file);
	}
	file = fopen(path, "rb");
	CHECK(file != NULL);
	h3_achievement_store_read(&again, file);
	if (file)
		fclose(file);
	CHECK(again.record_count == 4 && again.level_count == store.level_count);
	CHECK(again.records[0].sent && again.records[1].sent && !again.records[2].sent && again.records[3].sent);
	CHECK(again.records[1].number == 36 && again.records[1].at == 1798500002LL && !strcmp(again.records[1].game, "00ff00ff"));
	CHECK(again.records[2].number == -1 && again.records[2].title == H3_ACHIEVEMENT_TITLE_ODST && !again.records[2].game[0]);
	CHECK(h3_achievement_store_pending(&again, 0) == 2);
	CHECK(h3_achievement_store_campaign(&again, H3_ACHIEVEMENT_TITLE_HALO3) == 2);
	CHECK(again.primary_skulls == 0x105 && again.secondary_skulls == 0x3);
	CHECK(again.other_count == 1 && !strcmp(again.other[0], "later 1 2 3"));
	h3_achievement_store_read(&again, NULL);
	CHECK(again.record_count == 0 && again.level_count == 0);

	/* the award as it is sent */
	h3_achievement_request(line, sizeof(line), &store.records[1]);
	CHECK(!strcmp(line, "{\"title\":\"halo3\",\"achievement\":36,\"name\":\"_achievement_triple_kill\",\"at\":1798500002,\"game\":\"00ff00ff\"}"));
	h3_achievement_request(line, sizeof(line), &store.records[2]);
	CHECK(!strcmp(line, "{\"title\":\"halo3odst\",\"achievement\":-1,\"name\":\"_achievement_ace_one_got_away\",\"at\":1798500003,\"game\":\"\"}"));
	/* (a name's odd characters never reach the line) */
	record = h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_x\"y z", 5, "a\"b");
	CHECK(record && !strcmp(record->name, "x_y_z") && !strcmp(record->game, "a_b"));

	/* the service's names */
	CHECK(h3_achievement_display_name("{\"_achievement_mvp\": \"First \\\"Name\\\"\", \"_achievement_overkill\":\"Second\"}", "_achievement_mvp", name, sizeof(name)));
	CHECK(!strcmp(name, "First \"Name\""));
	CHECK(h3_achievement_display_name("{\"_achievement_mvp\": \"First\", \"_achievement_overkill\":\"Second\"}", "overkill", name, sizeof(name)));
	CHECK(!strcmp(name, "Second"));
	CHECK(!h3_achievement_display_name("{\"_achievement_mvp\": \"First\"}", "_achievement_overkill", name, sizeof(name)));
	CHECK(!h3_achievement_display_name("{\"x\":\"_achievement_mvp\"}", "_achievement_mvp", name, sizeof(name)));
	CHECK(!h3_achievement_display_name("", "_achievement_mvp", name, sizeof(name)));
	CHECK(!h3_achievement_display_name(NULL, "_achievement_mvp", name, sizeof(name)));
	CHECK(!h3_achievement_display_name("{\"_achievement_mvp\":\"\"}", "_achievement_mvp", name, sizeof(name)));

	/* the service's page of the achievements a player has */
	{
		const char *page = "{ \"owned\" : [ {\"achievement\": 35, \"name\": \"_achievement_mvp\", \"title_text\": \"A {name}, \\\"quoted\\\"\"},\n"
			" {\"title_text\":\"Other\",\"extra\":{\"name\":\"inner\"},\"name\":\"_achievement_overkill\"},"
			" {\"achievement\":36} ], \"next\": null, \"later\": [ {\"achievement\": 1} ] }";
		const char *at = h3_achievement_owned_first(page);
		char text[64];

		CHECK(at != NULL);
		at = h3_achievement_owned_next(at, &n, name, sizeof(name), text, sizeof(text));
		CHECK(at && n == 35 && !strcmp(name, "_achievement_mvp") && !strcmp(text, "A {name}, \"quoted\""));
		at = h3_achievement_owned_next(at, &n, name, sizeof(name), text, sizeof(text));
		CHECK(at && n == -1 && !strcmp(text, "Other"));
		at = h3_achievement_owned_next(at, &n, name, sizeof(name), text, sizeof(text));
		CHECK(at && n == 36 && !name[0] && !text[0]);
		CHECK(!h3_achievement_owned_next(at, &n, name, sizeof(name), text, sizeof(text)));
		CHECK(!h3_achievement_owned_first("{\"next\":null}"));
		CHECK(!h3_achievement_owned_first(NULL));
		at = h3_achievement_owned_first("{\"owned\":[]}");
		CHECK(at && !h3_achievement_owned_next(at, &n, name, sizeof(name), text, sizeof(text)));
		CHECK(!h3_achievement_owned_next("{\"name\":\"cut", &n, name, sizeof(name), text, sizeof(text)));
		/* one the service has: kept as sent, a pending one of ours too; nothing new the second time */
		memset(&store, 0, sizeof(store));
		h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_overkill", 7, "");
		CHECK(h3_achievement_store_owned(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_mvp"));
		CHECK(h3_achievement_store_owned(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_overkill"));
		CHECK(!h3_achievement_store_owned(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_mvp"));
		CHECK(store.record_count == 2 && store.records[0].sent && store.records[1].sent && store.records[0].at == 7);
		CHECK(h3_achievement_store_pending(&store, 0) == -1);
		CHECK(!h3_achievement_store_grant(&store, H3_ACHIEVEMENT_TITLE_HALO3, "_achievement_mvp", 9, ""));
	}

	return failed != 0;
}
"""


def test_h3_achievement_rules(tmp_path):
    compiler = shutil.which("cc") or shutil.which("clang") or shutil.which("gcc")
    if not compiler:
        pytest.skip("no C compiler")
    source = tmp_path / "rules.c"
    source.write_text(PROGRAM, encoding="utf-8")
    program = tmp_path / "rules"
    subprocess.run([compiler, "-std=c99", "-Wall", "-Werror", "-I", str(HEADER.parent), str(source), "-o", str(program)],
                   check=True)
    result = subprocess.run([str(program), str(tmp_path)], capture_output=True, text=True)
    assert result.returncode == 0, result.stdout
