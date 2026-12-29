/*
H3_ACHIEVEMENT_RULES.H

Halo 3's and Halo 3: ODST's achievements as the games count them: which
there are, when a game lets one be earned, and a profile's record of the
ones earned. Header only (no game or SDL dependency), so a test builds and
runs it anywhere (tools/test_h3_achievements.py); h3_achievements.c is the
game's side.

An achievement is its number in the game's own list and its internal name,
the string id the maps' string tables hold ("_achievement_" and the name
here: a map's scripts grant by that name). Nothing a player reads is kept
here: a name shown comes from the service's answer.

Halo 3 has 49 (0 to 48). MCC's maps name 8 more after them, which their
scripts grant: kept as 49 to 56. ODST has 47; a name its scripts grant that
is not among them (MCC's files add many) has no number here (-1): the game's
side numbers it from the map.

When Halo 3 lets one be earned, by number (h3_achievement_allowed):
- 0 to 21: a campaign game;
- 22 to 30: a campaign game above Easy;
- 31 to 33: always;
- 34 and 36 to 42: a ranked matchmade game without teams;
- 35: a ranked matchmade game with teams;
- 43: a matchmade game without teams;
- 44 and 46: a ranked matchmade game without teams, or a campaign game;
- 45, 47 and 48: a ranked matchmade game, or a campaign game.
A grant a map's script makes by name is not held to these.

ODST's are held to its achievements tag instead (odst_achievement_allowed):
an entry names the achievement, a level (none: any), a goal to count to, and
flags - 1 not in the campaign, 2 not in Firefight, 4 not in the hub level, 8
in the hub level alone.

The record (a text file in the profile's folder, h3_achievement_store_*):
each achievement earned with when, the game it was earned in and whether the
service has it yet; the campaign levels finished, by difficulty, alone and in
co-op; the skulls found. A line it does not know is kept as it is.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef __H3_ACHIEVEMENT_RULES_H
#define __H3_ACHIEVEMENT_RULES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

enum
{
	H3_ACHIEVEMENT_COUNT = 49,
	H3_ACHIEVEMENT_EXTRA_COUNT = 8,
	ODST_ACHIEVEMENT_COUNT = 47,

	/* (the titles' numbers: titles.h's) */
	H3_ACHIEVEMENT_TITLE_HALO3 = 3,
	H3_ACHIEVEMENT_TITLE_ODST = 6,

	H3_ACHIEVEMENT_NAME_SIZE = 64,
	H3_ACHIEVEMENT_GAME_SIZE = 40,
	H3_ACHIEVEMENT_MAP_SIZE = 32,
	H3_ACHIEVEMENT_RECORDS = 192,
	H3_ACHIEVEMENT_LEVELS = 48,
	H3_ACHIEVEMENT_OTHER_LINES = 32,
	H3_ACHIEVEMENT_LINE_SIZE = 256,
	ODST_ACHIEVEMENT_RULES = 96,

	/* Halo 3's numbers used by name here */
	H3_ACHIEVEMENT_MISSION_FIRST = 0,
	H3_ACHIEVEMENT_MISSIONS = 9,
	H3_ACHIEVEMENT_CAMPAIGN_NORMAL = 9,
	H3_ACHIEVEMENT_SKULL_FIRST = 22,
	H3_ACHIEVEMENT_SKULLS = 9,
	H3_ACHIEVEMENT_SECONDARY_SKULLS = 5,
	H3_ACHIEVEMENT_RANK_FIRST = 31,
	H3_ACHIEVEMENT_LASER_PAIR = 34,
	H3_ACHIEVEMENT_TOP_PLAYER = 35,
	H3_ACHIEVEMENT_CHAIN_3 = 36,
	H3_ACHIEVEMENT_CHAIN_4 = 37,
	H3_ACHIEVEMENT_SPREE_10 = 38,
	H3_ACHIEVEMENT_SWORD_CHAIN_3 = 39,
	H3_ACHIEVEMENT_MONGOOSE_SPLATTER = 40,
	H3_ACHIEVEMENT_MELEE_5 = 41,
	H3_ACHIEVEMENT_STICKY_5 = 42,
	H3_ACHIEVEMENT_REBOARD = 43,
	H3_ACHIEVEMENT_NEEDLER_5 = 44,
	H3_ACHIEVEMENT_BANSHEE_SHOT_DOWN = 45,
	H3_ACHIEVEMENT_HEADSHOT_10 = 46,
	H3_ACHIEVEMENT_TRIPMINE_VEHICLE = 47,
	H3_ACHIEVEMENT_FULL_VEHICLE = 48,

	/* ODST's */
	ODST_ACHIEVEMENT_MISSIONS = 8,
	ODST_ACHIEVEMENT_CAMPAIGN_NORMAL = 8,

	/* an ODST achievements tag entry's flags */
	ODST_ACHIEVEMENT_NOT_CAMPAIGN = 1,
	ODST_ACHIEVEMENT_NOT_FIREFIGHT = 2,
	ODST_ACHIEVEMENT_NOT_HUB = 4,
	ODST_ACHIEVEMENT_HUB_ONLY = 8,

	/* the difficulties, as the campaign counts them */
	H3_ACHIEVEMENT_EASY = 0,
	H3_ACHIEVEMENT_NORMAL,
	H3_ACHIEVEMENT_HEROIC,
	H3_ACHIEVEMENT_LEGENDARY,
	H3_ACHIEVEMENT_DIFFICULTIES,

	/* a kill's kind, for the kills kept in a row (h3_achievement_kills) */
	H3_ACHIEVEMENT_KILL_OTHER = 0,
	H3_ACHIEVEMENT_KILL_MELEE,      /* (a blow, the flag's, the bomb's, the ball's) */
	H3_ACHIEVEMENT_KILL_SWORD,
	H3_ACHIEVEMENT_KILL_LASER,
	H3_ACHIEVEMENT_KILL_STICKY,
	H3_ACHIEVEMENT_KILL_SPLATTER,
	H3_ACHIEVEMENT_KILLS_KEPT = 5,
};

/* ---------- the lists */

/* a title's achievement names in its own order (count: how many) */
static inline const char *const *h3_achievement_names(int title, int *count)
{
	static const char *const halo3[H3_ACHIEVEMENT_COUNT + H3_ACHIEVEMENT_EXTRA_COUNT] =
	{
		"complete_mission_jungle", "complete_mission_base", "complete_mission_outskirts", "complete_mission_voi",
		"complete_mission_floodvoi", "complete_mission_wasteland", "complete_mission_citadel", "complete_mission_highcharity",
		"complete_mission_halo", "complete_campaign_normal", "complete_campaign_heroic", "complete_campaign_legendary",
		"complete_access_all_terminals", "campaign_metagame_guerilla", "campaign_metagame_demon", "campaign_metagame_cavalier",
		"campaign_metagame_askar", "campaign_metagame_exterminator", "campaign_metagame_ranger", "campaign_metagame_vanguard",
		"campaign_metagame_orpheus", "campaign_metagame_reclaimer", "iron_skull", "black_eye_skull", "tough_luck_skull",
		"catch_skull", "fog_skull", "famine_skull", "thunderstorm_skull", "tilt_skull", "mythic_skull", "spartan_recruit",
		"spartan_graduate", "spartan_officer", "extra_crispy", "mvp", "triple_kill", "overkill", "kill_frenzy",
		"triple_sword_kill", "mongoose_splatter", "melee_kill_x5", "sticky_x5", "reboard_vehicle", "needler_kill_x5",
		"laser_or_missle_kill_banshee", "headshot_kill_x10", "tripmine_vehicle_kill", "full_vehicle_kill",
		/* (MCC's maps) */
		"ace_mind_the_gap", "ace_begins_with_a_single_step", "ace_who_needs_them", "ace_siege_of_the_madrigal",
		"ace_cant_keep_him_down", "ace_flipyap", "ace_sounds_familiar", "ace_final_grunt",
	};
	static const char *const odst[ODST_ACHIEVEMENT_COUNT] =
	{
		"beat_sc100", "beat_sc110", "beat_sc120", "beat_sc130", "beat_sc140", "beat_sc150", "beat_l200", "beat_l300",
		"beat_campaign_normal", "beat_campaign_heroic", "beat_campaign_legendary", "wraith_killer", "naughty_naughty",
		"good_samaritan", "dome_inspector", "laser_blaster", "both_tubes", "i_like_fire", "my_clothes", "pink_and_deadly",
		"dark_times", "trading_down", "headcase", "boom_headshot", "ewww_sticky", "junior_detective", "gumshoe", "super_sleuth",
		"metagame_points_in_sc100", "metagame_points_in_sc110", "metagame_points_in_sc120", "metagame_points_in_sc130a",
		"metagame_points_in_sc130b", "metagame_points_in_sc140", "metagame_points_in_l200", "metagame_points_in_l300",
		"be_like_marty", "find_all_audio_logs", "find_01_audio_logs", "find_03_audio_logs", "find_15_audio_logs",
		"vidmaster_challenge_deja_vu", "vidmaster_challenge_endure", "vidmaster_challenge_classic", "heal_up", "stunning",
		"tourist",
	};

	if (title == H3_ACHIEVEMENT_TITLE_ODST)
	{
		*count = ODST_ACHIEVEMENT_COUNT;
		return odst;
	}
	*count = H3_ACHIEVEMENT_COUNT + H3_ACHIEVEMENT_EXTRA_COUNT;
	return halo3;
}

/* a string id's name without its "_achievement_" */
static inline const char *h3_achievement_bare_name(const char *string_id)
{
	if (!string_id)
		return "";
	return !strncmp(string_id, "_achievement_", 13) ? string_id + 13 : string_id;
}

/* the number of the title's achievement a string id names (-1: none of its list) */
static inline int h3_achievement_named(int title, const char *string_id)
{
	int count, index;
	const char *const *names = h3_achievement_names(title, &count);
	const char *bare = h3_achievement_bare_name(string_id);

	for (index = 0; index < count; index++)
	{
		if (!strcmp(bare, names[index]))
			return index;
	}
	return -1;
}

/* an achievement's name ("" for a number out of the list) */
static inline const char *h3_achievement_name(int title, int number)
{
	int count;
	const char *const *names = h3_achievement_names(title, &count);

	return number >= 0 && number < count ? names[number] : "";
}

/* the campaign levels that have an achievement, in its order: Halo 3's 0 to
8, ODST's 0 to 7 (-1: not one) */
static inline int h3_achievement_mission(int title, const char *map)
{
	static const char *const halo3[H3_ACHIEVEMENT_MISSIONS] = { "010_jungle", "020_base", "030_outskirts", "040_voi",
		"050_floodvoi", "070_waste", "100_citadel", "110_hc", "120_halo" };
	static const char *const odst[ODST_ACHIEVEMENT_MISSIONS] = { "sc100", "sc110", "sc120", "sc130", "sc140", "sc150",
		"l200", "l300" };
	const char *const *maps = title == H3_ACHIEVEMENT_TITLE_ODST ? odst : halo3;
	int count = title == H3_ACHIEVEMENT_TITLE_ODST ? ODST_ACHIEVEMENT_MISSIONS : H3_ACHIEVEMENT_MISSIONS, index;

	for (index = 0; map && index < count; index++)
	{
		if (!strcmp(map, maps[index]))
			return index;
	}
	return -1;
}

static inline const char *h3_achievement_mission_map(int title, int mission)
{
	static const char *const halo3[H3_ACHIEVEMENT_MISSIONS] = { "010_jungle", "020_base", "030_outskirts", "040_voi",
		"050_floodvoi", "070_waste", "100_citadel", "110_hc", "120_halo" };
	static const char *const odst[ODST_ACHIEVEMENT_MISSIONS] = { "sc100", "sc110", "sc120", "sc130", "sc140", "sc150",
		"l200", "l300" };

	if (title == H3_ACHIEVEMENT_TITLE_ODST)
		return mission >= 0 && mission < ODST_ACHIEVEMENT_MISSIONS ? odst[mission] : "";
	return mission >= 0 && mission < H3_ACHIEVEMENT_MISSIONS ? halo3[mission] : "";
}

/* ---------- when a game lets one be earned */

struct h3_achievement_game
{
	int campaign;
	int difficulty;         /* (a campaign game's) */
	int matchmade;
	int ranked;             /* (a matchmade game's playlist) */
	int teams;
};

static inline int h3_achievement_allowed(int number, const struct h3_achievement_game *game)
{
	int ranked = game->matchmade && game->ranked && !game->campaign;
	int matchmade = game->matchmade && !game->campaign;

	if (number < 0)
		return 0;
	if (number <= 21)
		return game->campaign != 0;
	if (number <= 30)
		return game->campaign && game->difficulty >= H3_ACHIEVEMENT_NORMAL;
	if (number <= 33)
		return 1;
	switch (number)
	{
	case H3_ACHIEVEMENT_TOP_PLAYER:
		return ranked && game->teams;
	case H3_ACHIEVEMENT_REBOARD:
		return matchmade && !game->teams;
	case H3_ACHIEVEMENT_NEEDLER_5:
	case H3_ACHIEVEMENT_HEADSHOT_10:
		return (ranked && !game->teams) || game->campaign;
	case H3_ACHIEVEMENT_BANSHEE_SHOT_DOWN:
	case H3_ACHIEVEMENT_TRIPMINE_VEHICLE:
	case H3_ACHIEVEMENT_FULL_VEHICLE:
		return ranked || game->campaign;
	default:
		break;
	}
	if (number < H3_ACHIEVEMENT_COUNT)
		return ranked && !game->teams;
	/* (the names MCC's maps add: their scripts' alone) */
	return 1;
}

struct odst_achievement_rule
{
	long achievement;
	long flags;
	char level[H3_ACHIEVEMENT_MAP_SIZE];    /* ("" any) */
	long goal;
};

/* the tag's entry for an achievement (NULL: none) */
static inline const struct odst_achievement_rule *odst_achievement_rule_of(const struct odst_achievement_rule *rules, int count,
	int number)
{
	int index;

	for (index = 0; rules && index < count; index++)
	{
		if (rules[index].achievement == number)
			return &rules[index];
	}
	return NULL;
}

/* whether ODST lets an achievement be earned on a level: the tag's entry
for it (none: yes), the level played, Firefight or the campaign, and whether
the level is the hub */
static inline int odst_achievement_allowed(const struct odst_achievement_rule *rules, int count, int number, const char *map,
	int firefight, int hub)
{
	const struct odst_achievement_rule *rule = odst_achievement_rule_of(rules, count, number);

	if (number < 0)
		return 0;
	if (!rule)
		return 1;
	if (rule->level[0] && (!map || strcmp(rule->level, map)))
		return 0;
	if (rule->flags & (firefight ? ODST_ACHIEVEMENT_NOT_FIREFIGHT : ODST_ACHIEVEMENT_NOT_CAMPAIGN))
		return 0;
	if ((rule->flags & ODST_ACHIEVEMENT_NOT_HUB) && hub)
		return 0;
	if ((rule->flags & ODST_ACHIEVEMENT_HUB_ONLY) && !hub)
		return 0;
	return 1;
}

/* ---------- a player's kills in a row */

struct h3_achievement_kills
{
	/* the kinds of the last kills, the newest first; how many are kept */
	unsigned char kinds[H3_ACHIEVEMENT_KILLS_KEPT];
	int kept;
	/* this game's */
	int melee_kills, sticky_kills, headshot_kills;
	/* (not cleared by a death) */
	int needler_kills, sniper_headshots;
};

static inline void h3_achievement_kills_forget(struct h3_achievement_kills *kills)
{
	kills->kept = 0;
}

static inline void h3_achievement_kills_add(struct h3_achievement_kills *kills, int kind)
{
	int index;

	for (index = H3_ACHIEVEMENT_KILLS_KEPT - 1; index > 0; index--)
		kills->kinds[index] = kills->kinds[index - 1];
	kills->kinds[0] = (unsigned char)kind;
	if (kills->kept < H3_ACHIEVEMENT_KILLS_KEPT)
		kills->kept++;
}

/* whether the last count kills were all of a kind */
static inline int h3_achievement_kills_all(const struct h3_achievement_kills *kills, int count, int kind)
{
	int index;

	if (kills->kept < count)
		return 0;
	for (index = 0; index < count; index++)
	{
		if (kills->kinds[index] != kind)
			return 0;
	}
	return 1;
}

/* a kill another player's death made, as the game tells it */
struct h3_achievement_kill
{
	int kind;               /* (H3_ACHIEVEMENT_KILL_*) */
	int assassination;      /* (a blow from behind: a melee kill too) */
	int chain;              /* (kills each soon after the last, this one counted) */
	int spree;              /* (kills without dying, this one counted) */
	int mongoose;           /* (the killer rides or drives one) */
};

/* the kill counted, and the achievements it earns (bit n: Halo 3's number
n; the game's leave is the caller's to ask) */
static inline unsigned long long h3_achievement_kill_earns(struct h3_achievement_kills *kills,
	const struct h3_achievement_kill *kill)
{
	unsigned long long earned = 0;
	int melee = kill->kind == H3_ACHIEVEMENT_KILL_MELEE;

	h3_achievement_kills_add(kills, kill->kind);
	if (melee)
		kills->melee_kills++;
	if (kill->kind == H3_ACHIEVEMENT_KILL_STICKY)
		kills->sticky_kills++;
	if (kill->chain >= 2 && h3_achievement_kills_all(kills, 2, H3_ACHIEVEMENT_KILL_LASER))
		earned |= 1ULL << H3_ACHIEVEMENT_LASER_PAIR;
	if (kill->chain == 3)
		earned |= 1ULL << H3_ACHIEVEMENT_CHAIN_3;
	if (kill->chain == 4)
		earned |= 1ULL << H3_ACHIEVEMENT_CHAIN_4;
	if (kill->spree == 10)
		earned |= 1ULL << H3_ACHIEVEMENT_SPREE_10;
	if (kill->chain == 3 && h3_achievement_kills_all(kills, 3, H3_ACHIEVEMENT_KILL_SWORD))
		earned |= 1ULL << H3_ACHIEVEMENT_SWORD_CHAIN_3;
	if (kill->kind == H3_ACHIEVEMENT_KILL_SPLATTER && kill->mongoose)
		earned |= 1ULL << H3_ACHIEVEMENT_MONGOOSE_SPLATTER;
	if ((kill->spree == 5 && h3_achievement_kills_all(kills, 5, H3_ACHIEVEMENT_KILL_MELEE)) || (melee && kills->melee_kills >= 5))
		earned |= 1ULL << H3_ACHIEVEMENT_MELEE_5;
	if (kill->kind == H3_ACHIEVEMENT_KILL_STICKY && kills->sticky_kills >= 5)
		earned |= 1ULL << H3_ACHIEVEMENT_STICKY_5;
	(void)kill->assassination;
	return earned;
}

/* ---------- a profile's record */

struct h3_achievement_record
{
	int title;
	int number;             /* (-1: by its name alone) */
	char name[H3_ACHIEVEMENT_NAME_SIZE];
	long long at;           /* (when, in seconds since 1970) */
	char game[H3_ACHIEVEMENT_GAME_SIZE]; /* (the results' game it was earned in, "" none) */
	int sent;               /* (the service has it) */
};

struct h3_achievement_level
{
	int title;
	char map[H3_ACHIEVEMENT_MAP_SIZE];
	/* (bit d: finished on difficulty d) */
	unsigned solo, coop;
};

struct h3_achievement_store
{
	int record_count;
	struct h3_achievement_record records[H3_ACHIEVEMENT_RECORDS];
	int level_count;
	struct h3_achievement_level levels[H3_ACHIEVEMENT_LEVELS];
	/* Halo 3's skulls found (bit n: skull n) */
	unsigned primary_skulls, secondary_skulls;
	int other_count;
	char other[H3_ACHIEVEMENT_OTHER_LINES][H3_ACHIEVEMENT_LINE_SIZE];
};

/* a name fit for a line: letters, digits and '_' kept, anything else '_' */
static inline void h3_achievement_word(char *out, size_t size, const char *in)
{
	size_t length = 0;

	for (; in && *in && length + 1 < size; in++)
	{
		char c = *in;

		out[length++] = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ? c : '_';
	}
	out[length] = 0;
}

static inline struct h3_achievement_record *h3_achievement_store_find(struct h3_achievement_store *store, int title,
	const char *string_id)
{
	const char *bare = h3_achievement_bare_name(string_id);
	int index;

	for (index = 0; index < store->record_count; index++)
	{
		if (store->records[index].title == title && !strcmp(store->records[index].name, bare))
			return &store->records[index];
	}
	return NULL;
}

/* an achievement earned: the new record, not yet sent (NULL: had already,
not a name, or no room) */
static inline struct h3_achievement_record *h3_achievement_store_grant(struct h3_achievement_store *store, int title,
	const char *string_id, long long at, const char *game)
{
	struct h3_achievement_record *record;
	char name[H3_ACHIEVEMENT_NAME_SIZE];

	h3_achievement_word(name, sizeof(name), h3_achievement_bare_name(string_id));
	if (!name[0] || h3_achievement_store_find(store, title, name) || store->record_count >= H3_ACHIEVEMENT_RECORDS)
		return NULL;
	record = &store->records[store->record_count++];
	memset(record, 0, sizeof(*record));
	record->title = title;
	record->number = h3_achievement_named(title, name);
	snprintf(record->name, sizeof(record->name), "%s", name);
	record->at = at;
	h3_achievement_word(record->game, sizeof(record->game), game);
	return record;
}

/* the next record the service does not have yet, from index on (-1: none) */
static inline int h3_achievement_store_pending(const struct h3_achievement_store *store, int from)
{
	int index;

	for (index = from < 0 ? 0 : from; index < store->record_count; index++)
	{
		if (!store->records[index].sent)
			return index;
	}
	return -1;
}

/* a campaign level finished on a difficulty: whether that is new */
static inline int h3_achievement_store_level(struct h3_achievement_store *store, int title, const char *map, int difficulty,
	int coop)
{
	struct h3_achievement_level *level = NULL;
	char word[H3_ACHIEVEMENT_MAP_SIZE];
	unsigned bit, *mask;
	int index;

	h3_achievement_word(word, sizeof(word), map);
	if (!word[0] || difficulty < 0 || difficulty >= H3_ACHIEVEMENT_DIFFICULTIES)
		return 0;
	for (index = 0; index < store->level_count && !level; index++)
	{
		if (store->levels[index].title == title && !strcmp(store->levels[index].map, word))
			level = &store->levels[index];
	}
	if (!level)
	{
		if (store->level_count >= H3_ACHIEVEMENT_LEVELS)
			return 0;
		level = &store->levels[store->level_count++];
		memset(level, 0, sizeof(*level));
		level->title = title;
		snprintf(level->map, sizeof(level->map), "%s", word);
	}
	bit = 1u << difficulty;
	mask = coop ? &level->coop : &level->solo;
	if (*mask & bit)
		return 0;
	*mask |= bit;
	return 1;
}

/* the difficulties a level was finished on, alone or in co-op (bits) */
static inline unsigned h3_achievement_store_level_done(const struct h3_achievement_store *store, int title, const char *map)
{
	int index;

	for (index = 0; index < store->level_count; index++)
	{
		if (store->levels[index].title == title && !strcmp(store->levels[index].map, map))
			return store->levels[index].solo | store->levels[index].coop;
	}
	return 0;
}

/* the highest difficulty every level with an achievement was finished on,
each on that difficulty or a higher one (-1: not all of them on any) */
static inline int h3_achievement_store_campaign(const struct h3_achievement_store *store, int title)
{
	int missions = title == H3_ACHIEVEMENT_TITLE_ODST ? ODST_ACHIEVEMENT_MISSIONS : H3_ACHIEVEMENT_MISSIONS;
	int difficulty, mission;

	for (difficulty = H3_ACHIEVEMENT_LEGENDARY; difficulty >= H3_ACHIEVEMENT_EASY; difficulty--)
	{
		for (mission = 0; mission < missions; mission++)
		{
			if (!(h3_achievement_store_level_done(store, title, h3_achievement_mission_map(title, mission)) >> difficulty))
				break;
		}
		if (mission == missions)
			return difficulty;
	}
	return -1;
}

static inline void h3_achievement_store_parse(struct h3_achievement_store *store, const char *line)
{
	struct h3_achievement_record record;
	struct h3_achievement_level level;
	char state[16], game[H3_ACHIEVEMENT_GAME_SIZE];
	unsigned primary, secondary;

	memset(&record, 0, sizeof(record));
	memset(&level, 0, sizeof(level));
	state[0] = game[0] = 0;
	if (!line[0] || line[0] == '#')
		return;
	if (sscanf(line, "achievement %d %d %63s %lld %15s %39s", &record.title, &record.number, record.name, &record.at, state,
		game) >= 5 && (!strcmp(state, "sent") || !strcmp(state, "pending")))
	{
		if (store->record_count < H3_ACHIEVEMENT_RECORDS && !h3_achievement_store_find(store, record.title, record.name))
		{
			record.sent = !strcmp(state, "sent");
			if (strcmp(game, "-"))
				snprintf(record.game, sizeof(record.game), "%s", game);
			store->records[store->record_count++] = record;
		}
		return;
	}
	if (sscanf(line, "level %d %31s %u %u", &level.title, level.map, &level.solo, &level.coop) == 4)
	{
		if (store->level_count < H3_ACHIEVEMENT_LEVELS)
			store->levels[store->level_count++] = level;
		return;
	}
	if (sscanf(line, "skulls %u %u", &primary, &secondary) == 2)
	{
		store->primary_skulls = primary;
		store->secondary_skulls = secondary;
		return;
	}
	if (store->other_count < H3_ACHIEVEMENT_OTHER_LINES)
		snprintf(store->other[store->other_count++], H3_ACHIEVEMENT_LINE_SIZE, "%s", line);
}

/* the record read from an open file's lines (what it held before is gone) */
static inline void h3_achievement_store_read(struct h3_achievement_store *store, FILE *file)
{
	char line[H3_ACHIEVEMENT_LINE_SIZE];

	memset(store, 0, sizeof(*store));
	while (file && fgets(line, sizeof(line), file))
	{
		size_t length = strlen(line);

		while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
			line[--length] = 0;
		h3_achievement_store_parse(store, line);
	}
}

/* the record written to an open file */
static inline void h3_achievement_store_write(const struct h3_achievement_store *store, FILE *file)
{
	int index;

	fprintf(file, "# achievements earned: title, number, name, when, sent or pending, the game\n");
	for (index = 0; index < store->record_count; index++)
	{
		const struct h3_achievement_record *record = &store->records[index];

		fprintf(file, "achievement %d %d %s %lld %s %s\n", record->title, record->number, record->name, record->at,
			record->sent ? "sent" : "pending", record->game[0] ? record->game : "-");
	}
	for (index = 0; index < store->level_count; index++)
	{
		fprintf(file, "level %d %s %u %u\n", store->levels[index].title, store->levels[index].map, store->levels[index].solo,
			store->levels[index].coop);
	}
	if (store->primary_skulls || store->secondary_skulls)
		fprintf(file, "skulls %u %u\n", store->primary_skulls, store->secondary_skulls);
	for (index = 0; index < store->other_count; index++)
		fprintf(file, "%s\n", store->other[index]);
}

/* ---------- what the service is sent */

/* a title's key, as the site names it */
static inline const char *h3_achievement_title_key(int title)
{
	return title == H3_ACHIEVEMENT_TITLE_ODST ? "halo3odst" : "halo3";
}

/* an award as the service is to be sent it: one JSON object (no line end);
its length. The one place its shape is made */
static inline int h3_achievement_request(char *out, size_t size, const struct h3_achievement_record *record)
{
	return snprintf(out, size, "{\"title\":\"%s\",\"achievement\":%d,\"name\":\"_achievement_%s\",\"at\":%lld,\"game\":\"%s\"}",
		h3_achievement_title_key(record->title), record->number, record->name, record->at, record->game);
}

/* the name a service's answer gives an achievement, from a JSON object of
string ids and names ({"_achievement_mvp":"..."}): TRUE and the name (UTF-8),
or FALSE */
static inline int h3_achievement_display_name(const char *json, const char *string_id, char *out, size_t size)
{
	char key[H3_ACHIEVEMENT_NAME_SIZE + 24];
	const char *at;
	size_t length = 0;

	if (!json || !string_id || !string_id[0] || size < 2)
		return 0;
	snprintf(key, sizeof(key), "\"_achievement_%s\"", h3_achievement_bare_name(string_id));
	for (at = strstr(json, key); at; at = strstr(at + 1, key))
	{
		const char *value = at + strlen(key);

		while (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n')
			value++;
		if (*value != ':')
			continue;
		value++;
		while (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n')
			value++;
		if (*value != '"')
			continue;
		for (value++; *value && *value != '"' && length + 1 < size; value++)
		{
			if (*value == '\\' && value[1])
			{
				value++;
				out[length++] = *value == 'n' || *value == 't' ? ' ' : *value;
			}
			else
				out[length++] = *value;
		}
		out[length] = 0;
		return *value == '"' && length > 0;
	}
	return 0;
}

/* ---------- what the service answers */

/* a field of a JSON object's text between start and end, by its key: a
string's characters (its escapes undone) or a number's digits; whether it
was there */
static inline int h3_achievement_json_field(const char *start, const char *end, const char *key, char *out, size_t size)
{
	char quoted[48];
	const char *at;
	size_t key_length, length = 0;

	out[0] = 0;
	snprintf(quoted, sizeof(quoted), "\"%s\"", key);
	key_length = strlen(quoted);
	for (at = start; at + key_length < end; at++)
	{
		const char *value;

		if (*at == '"' && strncmp(at, quoted, key_length))
		{
			/* (another string: passed over whole, a key or a value) */
			for (at++; at < end && *at != '"'; at++)
				at += *at == '\\' && at + 1 < end;
			continue;
		}
		if (*at != '"')
			continue;
		value = at + key_length;
		while (value < end && (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n'))
			value++;
		if (value >= end || *value != ':')
		{
			at += key_length - 1;
			continue;
		}
		value++;
		while (value < end && (*value == ' ' || *value == '\t' || *value == '\r' || *value == '\n'))
			value++;
		if (value < end && *value == '"')
		{
			for (value++; value < end && *value != '"' && length + 1 < size; value++)
			{
				if (*value == '\\' && value + 1 < end)
				{
					value++;
					out[length++] = *value == 'n' || *value == 't' ? ' ' : *value;
				}
				else
					out[length++] = *value;
			}
		}
		else
		{
			for (; value < end && ((*value >= '0' && *value <= '9') || *value == '-') && length + 1 < size; value++)
				out[length++] = *value;
		}
		out[length] = 0;
		return 1;
	}
	return 0;
}

/* a page of a player's achievements as the service lists them,
{"owned":[{"achievement":N,"name":"<string id>","title_text":"<its name>"}],"next":null}:
where its list begins (NULL: no list) */
static inline const char *h3_achievement_owned_first(const char *json)
{
	const char *at = json ? strstr(json, "\"owned\"") : NULL;

	at = at ? strchr(at, '[') : NULL;
	return at ? at + 1 : NULL;
}

/* the list's next entry from at: its number (-1: none given), its string
id ("" none) and its name ("" none); where to go on from, NULL at the
list's end */
static inline const char *h3_achievement_owned_next(const char *at, int *number, char *name, size_t name_size, char *text,
	size_t text_size)
{
	const char *start, *end;
	char digits[16];
	int depth = 0;

	while (at && *at && *at != '{' && *at != ']')
		at++;
	if (!at || *at != '{')
		return NULL;
	start = at;
	for (end = start; *end; end++)
	{
		if (*end == '"')
		{
			for (end++; *end && *end != '"'; end++)
				end += *end == '\\' && end[1];
			if (!*end)
				return NULL;
		}
		else if (*end == '{')
			depth++;
		else if (*end == '}' && --depth == 0)
			break;
	}
	if (!*end)
		return NULL;
	*number = h3_achievement_json_field(start, end, "achievement", digits, sizeof(digits)) && digits[0] ? atoi(digits) : -1;
	h3_achievement_json_field(start, end, "name", name, name_size);
	h3_achievement_json_field(start, end, "title_text", text, text_size);
	return end + 1;
}

/* an achievement the service says the player has: kept as sent. TRUE when
the record changed (a new one, or one that was pending) */
static inline int h3_achievement_store_owned(struct h3_achievement_store *store, int title, const char *string_id)
{
	struct h3_achievement_record *record = h3_achievement_store_find(store, title, string_id);

	if (!record)
		record = h3_achievement_store_grant(store, title, string_id, 0, "");
	if (!record || record->sent)
		return 0;
	record->sent = 1;
	return 1;
}

#endif /* __H3_ACHIEVEMENT_RULES_H */
