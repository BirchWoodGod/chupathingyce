/*
H3_ACHIEVEMENTS.H

(Halo 3 mode) Halo 3's and Halo 3: ODST's achievements earned in a game and
kept on the player's profile (h3_achievements.c). Which there are and when a
game lets one be earned is h3_achievement_rules.h's; here the game tells what
happened - a mission won, a script's grant, a kill, a game's end - and each
one earned goes to the profile's record, to the Delta achievements service
and, at a quiet moment, to a toast.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef __H3_ACHIEVEMENTS_H
#define __H3_ACHIEVEMENTS_H

#include "cseries.h"

struct h3_achievement_kill;

/* the players of a script's grant: one of the mission's (0 to 3), or all */
enum
{
	H3_ACHIEVEMENTS_ALL_PLAYERS = 4,
};

/* (halo2_mode.c, each frame of Halo 3 mode) the grants the service does not
have yet sent again, a multiplayer game's end, the toasts */
void h3_achievements_frame(void);

/* (h3_campaign.c) the mission's end: the level's own achievement, the level
kept as finished on the profile, the campaign's. from_start: played from the
mission's start. by_test: ended by a test's switch, not its scripts (counted
only where the awards go to a test's file) */
void h3_achievements_mission_won(char const *map, boolean from_start, boolean by_test);

/* (h3_campaign.c) a script's grant by name, to a mission's player (0 to 3:
the scripts' player0 to player3) or to all (H3_ACHIEVEMENTS_ALL_PLAYERS) */
void h3_achievements_script_grant(short slot, char const *string_id);
/* a skull found by a mission's player: a primary one (0 to 8) is an
achievement above Easy; a secondary one (0 to 4) is kept alone */
void h3_achievements_script_skull(short slot, boolean primary, long skull);
/* ODST: a count on the way to an achievement (said in the log) */
void h3_achievements_script_progress(short slot, char const *string_id, long count);

/* the first player's multiplayer rank reached one of Halo 3's three steps (0: out of basic training, 1 and 2: the two
ranks after), each an achievement in any game. For the ranks' code: nothing calls it yet */
void h3_achievements_rank_reached(int step);

/* (statistics, a multiplayer game begins) the players' kill counts cleared */
void h3_achievements_game_start(void);
/* (h3_medals.c, every machine) a player's kill of another team's player, as
the medals count it; a player's death, or a kill of a teammate */
void h3_achievements_kill(long killing_player_index, struct h3_achievement_kill const *kill);
void h3_achievements_kills_forget(long player_index);
/* (title_results_game.c, the machine that deals the damage) a unit killed by
a player's damage: the damage effect, and whether it hit the head */
void h3_achievements_unit_killed(long unit_index, long damage_definition_index, long owner_player_index, boolean headshot);

/* whether a local player's profile has an achievement, by its string id */
boolean h3_achievements_owned(short local_player_index, char const *string_id);
/* whether a local player has what one of Halo 3's unlocks asks, by the
unlock's string id: an achievement's own name, "skulls..." tiers by the
skulls found, "completed_030..." and "completed_070..." by those levels
finished. The "achievements_250" to "achievements_1000" tiers ask for a
score the files do not hold: never met here */
boolean h3_achievements_unlockable(short local_player_index, char const *unlockable);
/* how many of the title's own achievements a local player's profile has */
long h3_achievements_owned_count(short local_player_index);

#endif /* __H3_ACHIEVEMENTS_H */
