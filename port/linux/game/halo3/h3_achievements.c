/*
H3_ACHIEVEMENTS.C

(Halo 3 mode) Halo 3's and Halo 3: ODST's achievements (h3_achievements.h).

Who earns: this machine's first player. Its other local players are Delta's
guests, and a guest earned nothing in Halo 3 either. This engine plays no
saved films, so nothing here asks whether one is playing.

Where it goes, in order:
- the profile's record, halo3_achievements.txt in the profile's folder (with
  no profile, the save root's private folder), written at once and marked
  pending;
- the Delta achievements service (delta_achievements_award). While it says
  it is not there yet the grant stays pending and is sent again, every
  H3A_SEND_MS and at the next start, until the service has taken it: each
  grant reaches it once;
- a toast (the Guide's), held back while the game is paused, the Guide is
  open or a cinematic plays, and for two seconds after one, as Halo 3 held
  its own. The toast's name is the service's, from its page of the
  achievements the player has (h3a_read_owned), read when the record is
  and again after an award is taken; with no name, "Achievement earned"
  alone - this engine keeps no achievement's name.
An achievement the service's page lists is the player's: kept in the record
as the service's, not earned again, no toast.

What is told here, and what earns from it (the numbers are Halo 3's):
- a mission won from its start above Easy: the level's own (0 to 8); the
  level kept as finished on that difficulty, alone or in co-op; every level
  with an achievement finished on Normal, Heroic or Legendary: the
  campaign's (9 to 11), the lower ones with a higher. The record of levels
  starts empty: a profile's earlier play is not known;
- a script's skull award above Easy (22 to 30) and its grants by name;
- a multiplayer kill, from the medals' count of it, on every machine: the
  laser's pair (34), a chain of three (36) and of four (37), ten without
  dying (38), three in a chain with the sword (39), a splatter from a
  Mongoose (40), five melee kills (41), five stuck grenades (42);
- a unit killed by the first player's damage, where the damage is dealt (a
  campaign game, a hosted one): five with the needler (44), ten sniper
  headshots or ten headshots in a multiplayer game (46), a rocket, missile or
  laser kill of a Banshee's pilot (45), a vehicle destroyed with three or
  more enemies aboard (48) or by a trip mine with an enemy driving (47);
- a team game's end: the first player of the report (35);
- a rank reached (31 to 33): h3_achievements_rank_reached, for the ranks'
  code to call. Nothing calls it yet.
Each is held to the game's leave (h3_achievement_allowed). No Delta playlist
says it is ranked yet, so the ranked ones cannot be earned in play; a custom
game earns none of the multiplayer ones, as in Halo 3.

ODST: a mission won (0 to 7) and the campaign's (8 to 10) the same way, and
its scripts' grants, each held to the map's achievements tag ('achi': a
block of achievement, flags, level name, goal; 0x10 an entry in MCC's
layout). The tag lists more than the game's 47 in MCC's files: one of those
is numbered as the tag numbers it, its name the map's string that many after
the first achievement's.

Tests: HALO_TEST_H3_ACHIEVEMENTS=<file> stands in for the service: each
award is appended there as a line of JSON and counts as taken.
HALO_TEST_H3_ACHIEVEMENT_NAMES=<file> (a JSON object of string ids and names)
stands in for the service's names, and HALO_TEST_H3_ACHIEVEMENTS_OWNED=<file>
(the page: {"owned":[{"achievement":N,"name":"<string id>","title_text":
"<name>"}],"next":null}) for its page. HALO_TEST_H3_ACHIEVEMENT_GATES=0, with the
first of these alone, lets a game that is not matchmade earn the multiplayer
ones. HALO_H3_ACHIEVEMENT_LOG=1: each thing told, in the log.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* ---------- headers */

#include "cseries.h"
#include "game/game.h"
#include "game/game_allegiance.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "interface/player_ui.h"
#include "main/main.h"
#include "memory/data.h"
#include "objects/objects.h"
#include "saved games/player_profile.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"

#include "../halo2/carnage_report.h"
#include "../halo2/h3_cache.h"
#include "../halo2/h3_coop.h"
#include "../halo2/h3_level.h"
#include "../halo2/h3_survival.h"
#include "../../src/port_folders.h"
#include "h3_achievement_rules.h"
#include "h3_achievements.h"
#include "halo_port_limits.h"
#include "titles.h"

#ifdef HALO_GUIDE
#include "../../src/delta_services/delta_services.h"
#include "../../src/delta_services/delta_achievements.h"
#include "../../src/delta_services/delta_identity.h"
#endif

#include <time.h>

/* ---------- constants */

enum
{
	H3A_LOCAL_PLAYERS = 4,
	H3A_PLAYERS = HALO_PORT_MAXIMUM_NETWORK_PLAYERS,
	H3A_PATH = 400,
	H3A_TOASTS = 16,
	H3A_NAMES_SIZE = 16384,
	H3A_PAGE_SIZE = 32768,
	H3A_TEXTS = 160,
	H3A_TEXT_SIZE = 96,
	/* how often the grants the service does not have are sent again */
	H3A_SEND_MS = 60000,
	/* a toast waits this long after a cinematic, and after the toast before it */
	H3A_AFTER_CINEMATIC_MS = 2000,
	H3A_BETWEEN_TOASTS_MS = 6000,
	/* an entry of ODST's achievements tag */
	H3A_RULE_SIZE = 0x10,
};

/* ---------- globals */

static struct
{
	/* the first player's record and the file it is (path_host: a path of the host's, not a game folder's) */
	boolean loaded, path_host;
	char path[H3A_PATH];
	struct h3_achievement_store store;

	unsigned long sent_at;

	/* the names the service's page gives the achievements the player has */
	struct
	{
		char name[H3_ACHIEVEMENT_NAME_SIZE];
		char text[H3A_TEXT_SIZE];
	} texts[H3A_TEXTS];
	long text_count;

	struct
	{
		int title;
		char name[H3_ACHIEVEMENT_NAME_SIZE];
	} toasts[H3A_TOASTS];
	long toast_count;
	unsigned long toast_at, cinematic_at;
	boolean cinematic_seen;

	/* a multiplayer game's kills, by player */
	struct h3_achievement_kills kills[H3A_PLAYERS];
	/* the campaign's (the first player's; kept from level to level) */
	struct h3_achievement_kills campaign_kills;
	boolean postgame_seen;

	/* ODST's achievements tag, of the map loaded; the names of the achievements it lists past the game's own 47 (MCC's
	files'), by number: "" not one */
	boolean rules_tried;
	unsigned long rules_generation;
	long rule_count;
	struct odst_achievement_rule rules[ODST_ACHIEVEMENT_RULES];
	char extra_names[ODST_ACHIEVEMENT_RULES][H3_ACHIEVEMENT_NAME_SIZE];
} h3a;

extern unsigned long halo_map_generation;

/* ---------- prototypes */

void platform_log(char const *format, ...);
const char *platform_folder(enum port_folder folder);
boolean h3_campaign_cinematic_playing(void);
char const *title_results_game_id(void);
#ifdef HALO_GUIDE
void guide_toast(char const *title, char const *line);
boolean guide_active(void);
boolean guide_match_in_game(void);
#endif

/* ---------- private code */

static boolean h3a_log(void)
{
	char const *setting = HALO_ENV_TICK("HALO_H3_ACHIEVEMENT_LOG");

	return setting && atoi(setting) != 0;
}

static char const *h3a_test_file(void)
{
	char const *path = HALO_ENV_TICK("HALO_TEST_H3_ACHIEVEMENTS");

	return path && path[0] ? path : NULL;
}

/* a test's leave for the multiplayer ones in a game that is not matchmade */
static boolean h3a_test_gates_open(void)
{
	char const *setting = HALO_ENV_TICK("HALO_TEST_H3_ACHIEVEMENT_GATES");

	return h3a_test_file() && setting && setting[0] && !atoi(setting);
}

/* a file of the host's opened by its path as it is: the private folder's, a test's (the game's own fopen takes a game
folder's path) */
static FILE *h3a_host_fopen(char const *path, char const *mode)
{
#pragma push_macro("fopen")
#undef fopen
	return fopen(path, mode);
#pragma pop_macro("fopen")
}

static int h3a_title(void)
{
	return title_current() == TITLE_HALO3ODST || h3_level_direct_odst() ? TITLE_HALO3ODST : TITLE_HALO3;
}

/* the first player's record's file: the profile's folder's, else the private folder's */
static boolean h3a_path(char *path, size_t size, boolean *host)
{
	/* (the profile's folder last found: the engine forgets the profile last used each time a level loads, and the
	record must not move to the private folder's in the middle of a game) */
	static char known_directory[300];
	long profile_index = player_ui_get_active_player_profile_index(0);
	char directory[300];
	char const *folder;
	size_t length;

	if (profile_index == NONE)
		profile_index = player_ui_get_player1_last_used_profile_index();
	directory[0] = 0;
	if (profile_index != NONE && player_profile_get_enclosing_directory_path(profile_index, directory) && directory[0])
		snprintf(known_directory, sizeof(known_directory), "%s", directory);
	else
		snprintf(directory, sizeof(directory), "%s", known_directory);
	if ((length = strlen(directory)) > 0)
	{
		snprintf(path, size, "%s%shalo3_achievements.txt", directory, directory[length - 1] == '\\' || directory[length - 1] == '/' ? "" : "\\");
		*host = FALSE;
		return TRUE;
	}
	folder = platform_folder(_port_folder_private);
	if (!folder || !folder[0])
		return FALSE;
	snprintf(path, size, "%s/halo3_achievements.txt", folder);
	*host = TRUE;
	return TRUE;
}

static void h3a_store_write(void);

/* the service's page of the achievements the first player has, read into the record: each one is kept as the service's
(not earned again, no toast), and its name there is the name a toast shows. The one place the page is read. The service
has no such call in the game yet: a test's file (HALO_TEST_H3_ACHIEVEMENTS_OWNED) is the page */
static void h3a_read_owned(void)
{
	static char page[H3A_PAGE_SIZE];
	char const *path = HALO_ENV_TICK("HALO_TEST_H3_ACHIEVEMENTS_OWNED"), *at;
	char name[H3_ACHIEVEMENT_NAME_SIZE + 16], text[H3A_TEXT_SIZE];
	FILE *file = path && path[0] ? h3a_host_fopen(path, "rb") : NULL;
	boolean changed = FALSE;
	long index;
	int number, title = h3a_title();

	if (!file)
		return;
	page[fread(page, 1, sizeof(page) - 1, file)] = 0;
	fclose(file);
	for (at = h3_achievement_owned_first(page); at && (at = h3_achievement_owned_next(at, &number, name, sizeof(name), text, sizeof(text))) != NULL; )
	{
		char const *bare = name[0] ? h3_achievement_bare_name(name) : h3_achievement_name(title, number);
		/* (the title is the one whose list has the name: the two games share none) */
		int of = h3_achievement_named(TITLE_HALO3, bare) != -1 ? TITLE_HALO3 : h3_achievement_named(TITLE_HALO3ODST, bare) != -1 ? TITLE_HALO3ODST : title;

		if (!bare[0])
			continue;
		if (h3_achievement_store_owned(&h3a.store, of, bare))
		{
			changed = TRUE;
			if (h3a_log())
				platform_log("h3 achievements: the service has %s %d (%s)", h3_achievement_title_key(of), number, bare);
		}
		for (index = 0; index < h3a.text_count && strcmp(h3a.texts[index].name, bare); index++)
			;
		if (text[0] && index < H3A_TEXTS)
		{
			snprintf(h3a.texts[index].name, sizeof(h3a.texts[index].name), "%s", bare);
			snprintf(h3a.texts[index].text, sizeof(h3a.texts[index].text), "%s", text);
			h3a.text_count = MAX(h3a.text_count, index + 1);
		}
	}
	if (changed)
		h3a_store_write();
}

/* the first player's record, read again when the profile is another */
static struct h3_achievement_store *h3a_store(void)
{
	char path[H3A_PATH];
	boolean host = FALSE;

	if (!h3a_path(path, sizeof(path), &host))
		return NULL;
	if (!h3a.loaded || strcmp(path, h3a.path))
	{
		FILE *file = host ? h3a_host_fopen(path, "rb") : fopen(path, "rb");
		boolean found = file != NULL;

		h3_achievement_store_read(&h3a.store, file);
		if (file)
			fclose(file);
		snprintf(h3a.path, sizeof(h3a.path), "%s", path);
		h3a.path_host = host;
		h3a.loaded = TRUE;
		/* (the grants it holds that the service does not have: sent at the next frame) */
		h3a.sent_at = 0;
		if (h3a_log())
			platform_log("h3 achievements: %s: %s, %d earned, %d levels", path, found ? "read" : "none yet", h3a.store.record_count,
				h3a.store.level_count);
		h3a_read_owned();
	}
	return &h3a.store;
}

static void h3a_store_write(void)
{
	FILE *file;

	if (!h3a.loaded)
		return;
	file = h3a.path_host ? h3a_host_fopen(h3a.path, "wb") : fopen(h3a.path, "wb");
	if (!file)
	{
		platform_log("h3 achievements: %s could not be written", h3a.path);
		return;
	}
	h3_achievement_store_write(&h3a.store, file);
	fclose(file);
}

/* an award sent to the service: TRUE when it has it. The one place an award is sent */
static boolean h3a_send(struct h3_achievement_record const *record)
{
	char const *test = h3a_test_file();

	if (test)
	{
		char request[512];
		FILE *file = h3a_host_fopen(test, "ab");

		if (!file)
			return FALSE;
		h3_achievement_request(request, sizeof(request), record);
		fprintf(file, "%s\n", request);
		fclose(file);
		return TRUE;
	}
#ifdef HALO_GUIDE
	{
		struct delta_identity_user user;

		/* (an achievement known by its name alone waits for a service that takes names) */
		if (record->number < 0 || delta_identity_user(record->title, 0, NULL, &user) != DELTA_SERVICE_OK || !user.id)
			return FALSE;
		return delta_achievements_award(record->title, user.id, record->number) == DELTA_SERVICE_OK;
	}
#else
	return FALSE;
#endif
}

/* the grants the service does not have, sent in the order earned */
static void h3a_send_pending(void)
{
	struct h3_achievement_store *store = h3a_store();
	boolean changed = FALSE;
	int index;

	if (!store)
		return;
	for (index = h3_achievement_store_pending(store, 0); index != -1; index = h3_achievement_store_pending(store, index + 1))
	{
		if (!h3a_send(&store->records[index]))
			continue;
		store->records[index].sent = 1;
		changed = TRUE;
	}
	if (changed)
	{
		h3a_store_write();
		h3a_read_owned();
	}
}

static void h3a_toast_add(int title, char const *name)
{
	if (h3a.toast_count >= H3A_TOASTS)
		return;
	h3a.toasts[h3a.toast_count].title = title;
	snprintf(h3a.toasts[h3a.toast_count].name, sizeof(h3a.toasts[h3a.toast_count].name), "%s", name);
	h3a.toast_count++;
}

#ifdef HALO_GUIDE
/* an achievement's name as the service gives it (a test's file stands in: the service gives none yet) */
static boolean h3a_display_name(char const *name, char *out, size_t size)
{
	static char names[H3A_NAMES_SIZE];
	static boolean read;
	char const *path = getenv("HALO_TEST_H3_ACHIEVEMENT_NAMES");
	long index;

	for (index = 0; index < h3a.text_count; index++)
	{
		if (!strcmp(h3a.texts[index].name, h3_achievement_bare_name(name)))
		{
			snprintf(out, size, "%s", h3a.texts[index].text);
			return TRUE;
		}
	}
	if (!read)
	{
		FILE *file = path && path[0] ? h3a_host_fopen(path, "rb") : NULL;

		read = TRUE;
		if (file)
		{
			names[fread(names, 1, sizeof(names) - 1, file)] = 0;
			fclose(file);
		}
	}
	return h3_achievement_display_name(names, name, out, size) != 0;
}

static void h3a_toasts_update(void)
{
	unsigned long now = system_milliseconds();
	char line[128];
	long index;

	if (h3_campaign_cinematic_playing())
	{
		h3a.cinematic_seen = TRUE;
		h3a.cinematic_at = now;
	}
	if (!h3a.toast_count || game_time_get_paused() || guide_active() || h3_campaign_cinematic_playing() ||
		(h3a.cinematic_seen && now - h3a.cinematic_at < H3A_AFTER_CINEMATIC_MS) ||
		(h3a.toast_at && now - h3a.toast_at < H3A_BETWEEN_TOASTS_MS))
	{
		return;
	}
	if (h3a_display_name(h3a.toasts[0].name, line, sizeof(line)))
		guide_toast("ACHIEVEMENT EARNED", line);
	else
		guide_toast(h3a.toasts[0].title == TITLE_HALO3ODST ? "ACHIEVEMENT" : "HALO 3", "Achievement earned");
	if (h3a_log())
		platform_log("h3 achievements: the toast for %s", h3a.toasts[0].name);
	h3a.toast_at = now ? now : 1;
	for (index = 1; index < h3a.toast_count; index++)
		h3a.toasts[index - 1] = h3a.toasts[index];
	h3a.toast_count--;
}
#endif

/* ODST's achievements tag read from the map loaded */
static void h3a_rules_load(void)
{
	char const *scenario = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;
	struct h3_cache *cache;
	struct h3_cache_tag tag;
	char why[H3_CACHE_WHY_SIZE];
	unsigned long elements, first_name;
	long tag_index, count, index;

	if (h3a.rules_tried && h3a.rules_generation == halo_map_generation)
		return;
	h3a.rules_tried = TRUE;
	h3a.rules_generation = halo_map_generation;
	h3a.rule_count = 0;
	if (!scenario || strncmp(scenario, "h3\\", 3) || !h3_level_direct_loaded() || !h3_level_direct_odst())
		return;
	why[0] = 0;
	cache = h3_cache_open(h3_maps_directory_of(scenario + 3), scenario + 3, why, sizeof(why));
	if (!cache)
	{
		platform_log("h3 achievements: %s: %s: no achievements tag read", scenario + 3, why);
		return;
	}
	tag_index = h3_cache_find_tag(cache, 'achi', NULL);
	first_name = h3_cache_string_id(cache, "_achievement_beat_sc100");
	memset(h3a.extra_names, 0, sizeof(h3a.extra_names));
	if (tag_index != NONE && h3_cache_tag_get(cache, tag_index, &tag) && h3_cache_block(cache, tag.address, H3A_RULE_SIZE, &count, &elements))
	{
		for (index = 0; index < count && h3a.rule_count < ODST_ACHIEVEMENT_RULES; index++)
		{
			struct odst_achievement_rule *rule = &h3a.rules[h3a.rule_count++];
			unsigned long element = elements + H3A_RULE_SIZE * (unsigned long)index;
			char const *name;

			rule->achievement = (long)h3_cache_read32(cache, element);
			rule->flags = (long)h3_cache_read32(cache, element + 4);
			snprintf(rule->level, sizeof(rule->level), "%s", h3_cache_string(cache, h3_cache_read32(cache, element + 8)));
			rule->goal = (long)h3_cache_read32(cache, element + 0xC);
			/* (an achievement past the game's own: its name is the string that many after the first's, as the 47 are) */
			name = first_name && rule->achievement >= ODST_ACHIEVEMENT_COUNT && rule->achievement < ODST_ACHIEVEMENT_RULES ?
				h3_cache_string(cache, first_name + (unsigned long)rule->achievement) : "";
			if (!strncmp(name, "_achievement_", 13))
				snprintf(h3a.extra_names[rule->achievement], H3_ACHIEVEMENT_NAME_SIZE, "%s", name + 13);
			if (h3a_log())
				platform_log("h3 achievements: the map's rule %ld: achievement %ld (%s), flags %lx, level \"%s\", goal %ld", index, rule->achievement,
					rule->achievement < ODST_ACHIEVEMENT_COUNT ? h3_achievement_name(TITLE_HALO3ODST, (int)rule->achievement) :
					rule->achievement < ODST_ACHIEVEMENT_RULES ? h3a.extra_names[rule->achievement] : "", (unsigned long)rule->flags, rule->level,
					rule->goal);
		}
	}
	h3_cache_close(cache);
	platform_log("h3 achievements: %s: %ld achievement rules read from the map", scenario + 3, h3a.rule_count);
}

/* the number the map's tag gives an ODST achievement past the game's own 47, by its name (-1: none) */
static int h3a_odst_extra(char const *string_id)
{
	char const *bare = h3_achievement_bare_name(string_id);
	int number;

	h3a_rules_load();
	for (number = ODST_ACHIEVEMENT_COUNT; bare[0] && number < ODST_ACHIEVEMENT_RULES; number++)
	{
		if (!strcmp(h3a.extra_names[number], bare))
			return number;
	}
	return -1;
}

/* the level loaded, as the maps name it ("sc100") */
static char const *h3a_map(void)
{
	char const *scenario = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;
	char const *last;

	if (!scenario)
		return "";
	last = strrchr(scenario, '\\');
	return last ? last + 1 : scenario;
}

static boolean h3a_multiplayer(void)
{
	return game_engine != NULL;
}

/* the game played now, for Halo 3's leave */
static void h3a_game(struct h3_achievement_game *game)
{
	memset(game, 0, sizeof(*game));
	game->campaign = !h3a_multiplayer() && h3_level_direct_loaded() && !h3_survival_state()->on;
	game->difficulty = game_difficulty_level_get();
	game->teams = h3a_multiplayer() && game_engine_has_teams();
#ifdef HALO_GUIDE
	game->matchmade = h3a_multiplayer() && guide_match_in_game();
#endif
	/* (no playlist says it is ranked yet: none is) */
	game->ranked = 0;
	if (h3a_multiplayer() && h3a_test_gates_open())
		game->matchmade = game->ranked = 1;
}

/* whether the game lets the title's achievement of that number be earned now */
static boolean h3a_allowed(int title, int number)
{
	if (title == TITLE_HALO3ODST)
	{
		h3a_rules_load();
		return odst_achievement_allowed(h3a.rules, (int)h3a.rule_count, number, h3a_map(), h3_survival_state()->on,
			!strcmp(h3a_map(), "h100")) != 0;
	}
	else
	{
		struct h3_achievement_game game;

		h3a_game(&game);
		return h3_achievement_allowed(number, &game) != 0;
	}
}

/* an achievement earned by the first player: kept, sent, toasted. TRUE when it is new */
static boolean h3a_grant(int title, char const *string_id, char const *why)
{
	struct h3_achievement_store *store = h3a_store();
	struct h3_achievement_record *record;

	if (!store)
		return FALSE;
	record = h3_achievement_store_grant(store, title, string_id, (long long)time(NULL), h3a_multiplayer() ? title_results_game_id() : "");
	if (!record)
		return FALSE;
	if (record->number == -1 && title == TITLE_HALO3ODST)
		record->number = h3a_odst_extra(record->name);
	platform_log("h3 achievements: earned %s %d (%s): %s", h3_achievement_title_key(title), record->number, record->name, why);
	if (h3a_send(record))
		record->sent = 1;
	h3a_store_write();
	/* (the service's page again: it names what it has just taken) */
	if (record->sent)
		h3a_read_owned();
	h3a_toast_add(title, record->name);
	return TRUE;
}

/* the title's achievement of a number earned, if the game lets it be */
static boolean h3a_grant_number(int title, int number, char const *why)
{
	char const *name = h3_achievement_name(title, number);

	if (!name[0])
		return FALSE;
	if (!h3a_allowed(title, number))
	{
		if (h3a_log())
			platform_log("h3 achievements: %s %d (%s) not earned: this game does not let it be (%s)", h3_achievement_title_key(title), number,
				name, why);
		return FALSE;
	}
	return h3a_grant(title, name, why);
}

/* whether a player is this machine's first */
static boolean h3a_first_player(long player_index)
{
	return player_index != NONE && local_player_get_player_index(0) == player_index;
}

/* whether a script's player (0 to 3, or all) is or takes in this machine's first */
static boolean h3a_slot_is_first(short slot)
{
	if (slot == H3_ACHIEVEMENTS_ALL_PLAYERS)
		return local_player_get_player_index(0) != NONE;
	if (slot > 0 && slot < H3_ACHIEVEMENTS_ALL_PLAYERS)
		return h3_coop_active() && h3a_first_player(h3_coop_player_index(slot));
	/* (player0: alone, the one player; in co-op the player of that number) */
	return slot == 0 && (!h3_coop_active() || h3_coop_player_index(0) == NONE || h3a_first_player(h3_coop_player_index(0)));
}

static struct h3_achievement_kills *h3a_kills(long player_index)
{
	long index = player_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) : NONE;

	return index >= 0 && index < H3A_PLAYERS ? &h3a.kills[index] : NULL;
}

static void h3a_grant_bits(unsigned long long earned, char const *why)
{
	int number;

	for (number = 0; number < H3_ACHIEVEMENT_COUNT; number++)
	{
		if (earned & (1ULL << number))
			h3a_grant_number(TITLE_HALO3, number, why);
	}
}

/* a tag's name has a word */
static boolean h3a_tag_named(long definition_index, char const *word)
{
	char const *name = definition_index != NONE ? tag_get_name(definition_index) : NULL;

	return name && strstr(name, word) != NULL;
}

/* the vehicle a unit rides (NONE: none) */
static long h3a_vehicle_of(long unit_index)
{
	struct unit_datum *unit = unit_index != NONE ? unit_try_and_get(unit_index) : NULL;

	if (!unit || unit->object.parent_object_index == NONE || !object_try_and_get(unit->object.parent_object_index))
		return NONE;
	return unit->object.parent_object_index;
}

/* whether a unit is an enemy of a player's: in a multiplayer game another player's, not of the player's team; in the
campaign a unit of a team at war with the player's (no player's) */
static boolean h3a_enemy(long player_index, struct object_datum const *object)
{
	struct player_datum *player = player_try_and_get(player_index), *other;
	long other_index = TEST_FLAG(_object_mask_unit, object->object.type) ? ((struct unit_datum const *)object)->unit.player_index : NONE;

	if (!player)
		return FALSE;
	if (other_index != NONE)
	{
		other = player_try_and_get(other_index);
		return h3a_multiplayer() && other && other_index != player_index && !(game_engine_has_teams() && other->team_index == player->team_index);
	}
	return !h3a_multiplayer() && game_team_is_enemy(player->team_index, object->object.owner_team_index);
}

/* a team game's end: the report's first player */
static void h3a_game_ended(void)
{
	static struct carnage_report report;
	struct carnage_report_row const *best = NULL;
	long index;

	if (!game_engine_has_teams() || !carnage_report_read(&report) || !report.teams)
		return;
	for (index = 0; index < report.row_count; index++)
	{
		struct carnage_report_row const *row = &report.rows[index];

		if (row->team_row || row->quit)
			continue;
		if (!best || row->score_value > best->score_value || (row->score_value == best->score_value && (row->kills > best->kills ||
			(row->kills == best->kills && row->deaths < best->deaths))))
		{
			best = row;
		}
	}
	if (h3a_log())
		platform_log("h3 achievements: the team game ended: its first player is %s (%s)", best ? best->name : "no one",
			best && best->local && best->local_player_index == 0 ? "this machine's" : "not this machine's first");
	if (best && best->local && best->local_player_index == 0)
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_TOP_PLAYER, "the first player of a team game");
}

/* ---------- public code */

void h3_achievements_frame(void)
{
	unsigned long now = system_milliseconds();

	if (!h3a.sent_at || now - h3a.sent_at >= H3A_SEND_MS)
	{
		h3a.sent_at = now ? now : 1;
		h3a_send_pending();
	}
	if (h3a_multiplayer() && h3_level_direct_loaded() && !h3_level_direct_odst())
	{
		boolean postgame = game_engine_postgame_mode() > 0;

		if (postgame && !h3a.postgame_seen)
			h3a_game_ended();
		h3a.postgame_seen = postgame;
	}
	else
		h3a.postgame_seen = FALSE;
#ifdef HALO_GUIDE
	h3a_toasts_update();
#endif
}

void h3_achievements_mission_won(char const *map, boolean from_start, boolean by_test)
{
	int title = h3a_title();
	int mission = h3_achievement_mission(title, map), difficulty = game_difficulty_level_get(), highest, tier;
	struct h3_achievement_store *store = h3a_store();
	boolean coop = h3_coop_active() && h3_coop_player_count() > 1;
	char why[96];

	if (h3a_log())
		platform_log("h3 achievements: %s won on difficulty %d%s%s%s: mission %d", map ? map : "", difficulty, coop ? ", co-op" : "",
			from_start ? "" : ", not from its start", by_test ? ", by a test" : "", mission);
	if (!store || !map || !from_start || h3_survival_state()->on || (by_test && !h3a_test_file()) ||
		local_player_get_player_index(0) == NONE)
	{
		return;
	}
	snprintf(why, sizeof(why), "%s won on difficulty %d", map, difficulty);
	if (mission != -1 && difficulty > H3_ACHIEVEMENT_EASY)
		h3a_grant_number(title, mission, why);
	if (h3_achievement_store_level(store, title, map, difficulty, coop))
		h3a_store_write();
	highest = h3_achievement_store_campaign(store, title);
	for (tier = H3_ACHIEVEMENT_NORMAL; tier <= highest; tier++)
	{
		h3a_grant_number(title, (title == TITLE_HALO3ODST ? ODST_ACHIEVEMENT_CAMPAIGN_NORMAL : H3_ACHIEVEMENT_CAMPAIGN_NORMAL) +
			(tier - H3_ACHIEVEMENT_NORMAL), "every mission finished");
	}
}

void h3_achievements_script_grant(short slot, char const *string_id)
{
	int title = h3a_title();
	int number = h3_achievement_named(title, string_id);

	if (h3a_log())
		platform_log("h3 achievements: a script grants %s to player %d", string_id ? string_id : "", (int)slot);
	if (!string_id || strncmp(string_id, "_achievement_", 13) || !h3a_slot_is_first(slot))
		return;
	/* (Halo 3's grant by name asks no leave of the game; ODST's asks the map's tag) */
	if (title == TITLE_HALO3ODST && number == -1)
		number = h3a_odst_extra(string_id);
	if (title == TITLE_HALO3ODST && number != -1 && !h3a_allowed(title, number))
	{
		if (h3a_log())
			platform_log("h3 achievements: %s not earned: the map's achievements tag does not let it be here", string_id);
		return;
	}
	h3a_grant(title, string_id, "a script's grant");
}

void h3_achievements_script_skull(short slot, boolean primary, long skull)
{
	struct h3_achievement_store *store = h3a_store();
	unsigned *mask;

	if (h3a_log())
		platform_log("h3 achievements: a script awards %s skull %ld to player %d", primary ? "primary" : "secondary", skull, (int)slot);
	if (!store || h3a_title() != TITLE_HALO3 || !h3a_slot_is_first(slot) || skull < 0 ||
		skull >= (primary ? H3_ACHIEVEMENT_SKULLS : H3_ACHIEVEMENT_SECONDARY_SKULLS))
	{
		return;
	}
	/* (a primary skull's bit goes with its achievement: not on Easy) */
	if (primary && !h3a_allowed(TITLE_HALO3, H3_ACHIEVEMENT_SKULL_FIRST + (int)skull))
		return;
	mask = primary ? &store->primary_skulls : &store->secondary_skulls;
	if (!(*mask & (1u << skull)))
	{
		*mask |= 1u << skull;
		h3a_store_write();
	}
	if (primary)
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_SKULL_FIRST + (int)skull, "a skull found");
}

void h3_achievements_script_progress(short slot, char const *string_id, long count)
{
	int number = h3_achievement_named(TITLE_HALO3ODST, string_id);
	struct odst_achievement_rule const *rule;

	h3a_rules_load();
	rule = odst_achievement_rule_of(h3a.rules, (int)h3a.rule_count, number);
	if (h3a_slot_is_first(slot))
		platform_log("h3 achievements: %s: %ld of %ld", string_id ? string_id : "", count, rule ? rule->goal : 0L);
}

void h3_achievements_rank_reached(int step)
{
	if (step >= 0 && step < 3 && h3a_title() == TITLE_HALO3)
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_RANK_FIRST + step, "a rank reached");
}

void h3_achievements_game_start(void)
{
	memset(h3a.kills, 0, sizeof(h3a.kills));
	h3a.postgame_seen = FALSE;
}

void h3_achievements_kill(long killing_player_index, struct h3_achievement_kill const *kill)
{
	struct h3_achievement_kills *kills = h3a_kills(killing_player_index);
	unsigned long long earned;

	if (!kills || !kill)
		return;
	earned = h3_achievement_kill_earns(kills, kill);
	if (h3a_log())
		platform_log("h3 achievements: a kill by %08lx: kind %d, chain %d, spree %d%s: earns %llx%s", (unsigned long)killing_player_index, kill->kind,
			kill->chain, kill->spree, kill->mongoose ? ", on a Mongoose" : "", earned, h3a_first_player(killing_player_index) ? "" : " (not this machine's first player)");
	if (earned && h3a_first_player(killing_player_index))
		h3a_grant_bits(earned, "a multiplayer kill");
}

void h3_achievements_kills_forget(long player_index)
{
	struct h3_achievement_kills *kills = h3a_kills(player_index);

	if (kills)
		h3_achievement_kills_forget(kills);
}

void h3_achievements_unit_killed(long unit_index, long damage_definition_index, long owner_player_index, boolean headshot)
{
	struct unit_datum *unit = unit_index != NONE ? unit_try_and_get(unit_index) : NULL;
	struct player_datum *owner = owner_player_index != NONE ? player_try_and_get(owner_player_index) : NULL;
	struct h3_achievement_kills *kills;
	boolean needler, sniper, launcher, tripmine;
	long vehicle;

	if (!unit || !owner || !h3_level_direct_loaded() || h3_level_direct_odst() || !h3a_first_player(owner_player_index) ||
		unit->unit.player_index == owner_player_index)
	{
		return;
	}
	kills = h3a_multiplayer() ? h3a_kills(owner_player_index) : &h3a.campaign_kills;
	if (!kills)
		return;
	needler = h3a_tag_named(damage_definition_index, "needler");
	sniper = h3a_tag_named(damage_definition_index, "sniper_rifle") || h3a_tag_named(damage_definition_index, "beam_rifle");
	launcher = h3a_tag_named(damage_definition_index, "rocket_launcher") || h3a_tag_named(damage_definition_index, "missile_pod") ||
		h3a_tag_named(damage_definition_index, "spartan_laser");
	tripmine = h3a_tag_named(damage_definition_index, "tripmine");
	if (h3a_log())
		platform_log("h3 achievements: the first player's damage (%s) killed unit %08lx (%s)%s", tag_get_name(damage_definition_index),
			(unsigned long)unit_index, tag_get_name(unit->definition_index), headshot ? ", a headshot" : "");
	/* a vehicle destroyed: the enemies aboard */
	if (unit->object.type == _object_type_vehicle)
	{
		long child, aboard = 0;
		boolean driver = FALSE;

		for (child = unit->object.first_child_object_index; child != NONE; )
		{
			struct object_datum *object = object_try_and_get(child);

			if (!object)
				break;
			if (TEST_FLAG(_object_mask_unit, object->object.type) && h3a_enemy(owner_player_index, object))
			{
				aboard++;
				driver = driver || ((struct unit_datum *)object)->unit.parent_seat_index == 0;
			}
			child = object->object.next_object_index;
		}
		if (aboard >= 3)
			h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_FULL_VEHICLE, "a vehicle destroyed with three aboard");
		if (tripmine && driver)
			h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_TRIPMINE_VEHICLE, "a trip mine destroyed a driven vehicle");
		return;
	}
	if (!h3a_enemy(owner_player_index, (struct object_datum const *)unit))
		return;
	if (needler && kills->needler_kills < 255 && ++kills->needler_kills == 5)
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_NEEDLER_5, "five needler kills");
	if (sniper && headshot && kills->sniper_headshots < 255 && ++kills->sniper_headshots == 10)
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_HEADSHOT_10, "ten sniper headshots");
	if (headshot && h3a_multiplayer() && ++kills->headshot_kills >= 10)
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_HEADSHOT_10, "ten headshots in a game");
	vehicle = h3a_vehicle_of(unit_index);
	if (launcher && vehicle != NONE && h3a_tag_named(object_get(vehicle)->definition_index, "banshee"))
		h3a_grant_number(TITLE_HALO3, H3_ACHIEVEMENT_BANSHEE_SHOT_DOWN, "a Banshee's pilot shot down");
}

boolean h3_achievements_owned(short local_player_index, char const *string_id)
{
	struct h3_achievement_store *store = local_player_index == 0 ? h3a_store() : NULL;

	return store && h3_achievement_store_find(store, h3a_title(), string_id) != NULL;
}

long h3_achievements_owned_count(short local_player_index)
{
	struct h3_achievement_store *store = local_player_index == 0 ? h3a_store() : NULL;
	int title = h3a_title();
	long owned = 0;
	int index;

	for (index = 0; store && index < store->record_count; index++)
	{
		owned += store->records[index].title == title && store->records[index].number >= 0 &&
			store->records[index].number < (title == TITLE_HALO3ODST ? ODST_ACHIEVEMENT_COUNT : H3_ACHIEVEMENT_COUNT);
	}
	return owned;
}

boolean h3_achievements_unlockable(short local_player_index, char const *unlockable)
{
	struct h3_achievement_store *store = local_player_index == 0 ? h3a_store() : NULL;
	long skulls = 0;
	unsigned bits, done;

	if (!store || !unlockable || !unlockable[0])
		return FALSE;
	/* (the score tiers: the files hold no achievement's score) */
	if (!strncmp(unlockable, "achievements_", 13))
		return FALSE;
	if (!strncmp(unlockable, "skulls_", 7))
	{
		for (bits = store->primary_skulls; bits; bits >>= 1)
			skulls += bits & 1;
		for (bits = store->secondary_skulls; bits; bits >>= 1)
			skulls += bits & 1;
		return skulls >= (!strcmp(unlockable, "skulls_first_tier") ? 5 : !strcmp(unlockable, "skulls_second_tier") ? 9 : 13);
	}
	if (!strncmp(unlockable, "completed_030_", 14) || !strncmp(unlockable, "completed_070_", 14))
	{
		done = h3_achievement_store_level_done(store, TITLE_HALO3, unlockable[11] == '3' ? "030_outskirts" : "070_waste");
		return (done >> (!strcmp(unlockable + 14, "legendary") ? H3_ACHIEVEMENT_LEGENDARY : H3_ACHIEVEMENT_HEROIC)) != 0;
	}
	return h3_achievement_store_find(store, TITLE_HALO3, unlockable) != NULL;
}
