/*
H3_PARTY.H

(Halo 2 mode, its Halo 3) Halo 3's lobby is a Delta party (delta_party.h,
h3_party.c): the party leader's lobby is the party's session - the leader's
copy tells the party each game it hosts for the internet or joins, the
members' copies follow it into that lobby through Halo 3's own invite join -,
invites to it are offered in Halo 3's dialog, and the roster's party
members have Halo 3's party actions.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef H3_PARTY_H
#define H3_PARTY_H

enum
{
	H3_PARTY_MEMBERS = 8,
};

/* the party as the lobby shows it: its members' names, which is the leader (NONE none) and which is this player, its
size and most, whether this player leads it */
struct h3_party_view
{
	short count, largest, leader;
	boolean you_lead;
	char names[H3_PARTY_MEMBERS][32];
	boolean you[H3_PARTY_MEMBERS];
};

/* each frame Halo 3's front end is up (asking: a question may be put to the player now - the main menu or a lobby on
top, no dialog): the leader's game told, a member following it, an invite offered, an action's answer said */
void h3_party_update(unsigned long now, int asking);
/* the party now: FALSE in none (view: none) */
boolean h3_party_view(struct h3_party_view *view);
/* A on a roster row whose player is named so: the party's actions for that member put to the player (the leader's
Give Party Leadership and Kick From Party; one's own Leave Party); FALSE if that player is no party member it has an
action for */
boolean h3_party_member_actions(char const *name);

/* (h3_menu.c, h3_menu_basic.c) a party's line in the front end's dialog (title "PARTY"); a question (title, message,
its two answers; chosen: the first's deed, other: the second's, NULL none): TRUE if put - FALSE where the front end
has no question to put (the basic front end) or one is up already */
void h3_menu_party_error(char const *text);
boolean h3_menu_party_ask(char const *title, char const *message, char const *yes, char const *no, void (*chosen)(void),
	void (*other)(void));

#endif
