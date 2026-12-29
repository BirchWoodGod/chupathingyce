/*
H3_RATINGS.H

Halo 3's skill, experience and rank, as its menus show them. A player's
numbers come from Delta's ratings service (delta_ratings.h); what a menu
shows is worked out from them here, by Halo 3's own rule:

- experience (EXP) is what the player earned less their quitting penalty;
- the rank (0 to 13) and its grade (0 to 3) need both enough experience and
  a high enough highest skill: an officer's ranks are closed until the
  player's highest skill reaches each one's gate;
- one number, the icon (0 to 42), names the rank and grade for the menus: it
  is the frame of every rank picture and the element of the map's
  player_rank list, where the rank's and the grade's names are.

Nothing here draws or names a rank: the names and pictures are the map's.

The rule and its tables as Halo 3 has them (Aaron Summers' Halo 3 decomp,
summers-aaron/halo-3-xbox-360, commit f0728e3:
blamlibxbox/multiplayer_game_hopper.cpp
multiplayer_game_hopper_compute_experience_rank,
multiplayer_game_hopper_get_next_rank_experience,
multiplayer_game_hopper_get_next_rank_skill;
networkinglibxbox/network_configuration.cpp, the configuration's defaults
and network_configuration_get_player_class;
interfacelibxbox/user_interface_utilities.cpp
g_experience_rank_icon_element_handles). The tables are the game's built-in
defaults: Halo 3 took newer ones from its title server when it had them.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef __H3_RATINGS_H
#define __H3_RATINGS_H

#include <stddef.h>

enum
{
	H3_RATINGS_RANKS = 14,
	H3_RATINGS_GRADES = 4,
	H3_RATINGS_ICONS = 43,
	H3_RATINGS_MAXIMUM_SKILL = 50,
	/* (the most experience Halo 3 keeps for a player, either way) */
	H3_RATINGS_MAXIMUM_EXPERIENCE = 0x1FFFF,
	H3_RATINGS_PLAYLISTS = 16,
	H3_RATINGS_PLAYLIST_NAME = 32,
	H3_RATINGS_HANDLE = 24,
	/* (a Delta account ID: 32 hexadecimal digits) */
	H3_RATINGS_ACCOUNT = 33,
};

/* the player classes (the service record's insignia): none, in training
(a rank or a game completed), trained, a Spartan (a sergeant or above), an
officer */
enum
{
	_h3_ratings_class_none,
	_h3_ratings_class_recruit,
	_h3_ratings_class_graduate,
	_h3_ratings_class_spartan,
	_h3_ratings_class_officer,
};

/* a player's numbers, as the service has them */
struct h3_rating
{
	/* nonzero: the numbers are known. Zero: no rank is shown */
	int valid;
	/* experience earned (never negative) and the quitting penalty */
	long experience_base;
	long experience_penalty;
	/* the highest skill reached in any ranked playlist: 1 to 50 */
	short highest_skill;
	/* games completed */
	long ranked;
	long social;
	long custom;
	/* the skill shown in each playlist played (1 to 50) */
	short playlist_count;
	struct
	{
		char id[H3_RATINGS_PLAYLIST_NAME];
		short skill;
	} playlists[H3_RATINGS_PLAYLISTS];
};

/* what the menus show of a rating */
struct h3_rank
{
	/* earned less penalty: the EXP shown (may be 0 or less) */
	long experience;
	short rank;
	short grade;
	/* 0 to 42 */
	short icon;
};

/* the rank of a player's experience (earned, penalty) and highest skill */
void h3_ratings_rank(long experience_base, long experience_penalty, long highest_skill, struct h3_rank *rank);
/* the tables the rank goes by are Halo 3's built-in defaults until the
service's rank model for Halo 3 is read (h3_ratings_parse); this puts the
defaults back */
void h3_ratings_tables_default(void);
/* a rank and grade's icon: 0 to 42, -1 for a grade the rank has not */
short h3_ratings_icon(short rank, short grade);
/* the experience the next promotion takes with the highest skill as it is
(-1: none), and the highest skill that opens the next rank the experience is
already enough for (-1: none) */
long h3_ratings_next_rank_experience(long experience, long highest_skill);
long h3_ratings_next_rank_skill(long experience, long highest_skill);
/* a rating's player class; none for one that is not valid */
short h3_ratings_player_class(const struct h3_rating *rating);
/* a rating's skill shown in a playlist (its ID as the site names it): 1 to
50, -1 where the player has none there */
short h3_ratings_playlist_skill(const struct h3_rating *rating, const char *playlist);

/* the service's answer (text, size bytes) read, the one reader of it. Its
player is the one with the account ID (32 hexadecimal digits) where both the
caller and the answer's player have one, else the one named handle; the first
player when neither is given. Nonzero and the rating valid when the answer
has that player; zero (the rating not valid) otherwise, or when the answer is
not well formed. A well formed answer's rank model for Halo 3 ("models"),
when it is whole, becomes the tables the rank goes by */
int h3_ratings_parse(const char *text, size_t size, const char *account, const char *handle, struct h3_rating *rating);

/* ---------- the ratings kept for the menus

A rating is asked of the service the first time a menu wants it and after
each h3_ratings_refresh; what was last heard is shown meanwhile, so no frame
waits for an answer. */

/* every rating kept is asked for again the next time it is wanted (the menu
shown, another profile, a few seconds into the postgame) */
void h3_ratings_refresh(void);
/* this machine's first player's rating (account: their Delta account ID's
digits, "" or NULL none; handle: their Delta handle, "" or NULL when the
profile is not linked; player: their 64-bit Delta ID); nonzero when it is
valid */
int h3_ratings_local(const char *account, const char *handle, unsigned long long player, struct h3_rating *rating);
/* another player's, by their verified Delta account ID (and handle, 64-bit
ID); nonzero when it is valid. A player with neither an account ID nor a
handle has none */
int h3_ratings_player(const char *account, const char *handle, unsigned long long player, struct h3_rating *rating);

#endif
