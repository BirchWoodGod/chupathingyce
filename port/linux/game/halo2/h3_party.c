/*
H3_PARTY.C

(Halo 2 mode, its Halo 3) Halo 3's lobby as a Delta party (h3_party.h,
delta_party.h). Halo 3's lobby was a Live party session; here it is the
player's Delta party, as Halo 2's squad is (h2_party.c):

- The party leader's lobby is the party's session. Each game the leader's
  copy hosts for the internet (XBOX LIVE's HOST GAME, the basic front end's
  HOST ONLINE GAME) or joins, it tells the party (its invite), once a game.
- A member's copy, with Halo 3's front end up, follows it through Halo 3's
  own invite join into the leader's custom games lobby, with no question,
  unless FOLLOW LEADER is NEVER; a game it can't follow (another title's, a
  full one) is said in Halo 3's dialog. The Guide is told Halo 3 follows,
  so it doesn't offer the same game again. Matchmaking is the party's
  already: the Guide's search is the leader's for the whole party
  (h3_match.c).
- An invite to a party comes up once in Halo 3's two-answer dialog (the
  front end built from the files' own screens; the basic front end leaves
  invites to the Guide's PARTY, which offers them for every title).
- The roster is the party: A on a member's row (the roster's focus) gives
  the leader Halo 3's Give Party Leadership and Kick From Party, a member
  Leave Party on their own row.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "cseries.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_server_manager.h"
#include "../../src/p2p.h"
#include "../../src/delta_services/delta_services.h"
#include "../../src/delta_services/delta_party.h"
#include "../../src/social.h"
#include "titles.h"
#include "h3_party.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);
const char *config_string(const char *name);
unsigned long system_milliseconds(void);
boolean halo2_mode_join_invite(char const *link, int open);
/* (ark_halo2.c) the services on the backend the chosen online service has, as Halo 3's Live rows start them
(title_current: Halo 3's) */
void ark_halo2_services_start(void);

#define H3_PARTY_ANSWER_WAIT 15000
#define H3_PARTY_READ_MS 250

static struct
{
	struct delta_party party;
	/* the action out, and what it was (for its log line and its error) */
	boolean acting;
	char action[24];
	unsigned long since;
	/* the leader's game told (its invite), the party it was told to; the go a member last acted on */
	char told[160];
	char party_id[DELTA_PARTY_ID_SIZE];
	long long seen;
	/* a follow under way (Halo 3's join started) */
	unsigned long followed;
	/* the invites offered this run (by party ID), and the one asked about */
	char offered[8][DELTA_PARTY_ID_SIZE];
	int offered_next;
	struct delta_party_invite asked;
	/* the member a roster action is for (its ID) */
	char member[DELTA_PARTY_MEMBER_ID_SIZE];
} h3_party;

/* ---------- the actions */

static void h3_party_asked(int answer, char const *action)
{
	if (answer == DELTA_SERVICE_WAITING)
	{
		h3_party.acting = TRUE;
		h3_party.since = system_milliseconds();
		snprintf(h3_party.action, sizeof(h3_party.action), "%s", action);
		platform_log("h3 party: %s asked", action);
		return;
	}
	platform_log("h3 party: %s not asked (%s)", action, delta_service_result_text(answer));
	h3_menu_party_error(answer == DELTA_SERVICE_OFFLINE ? "Sign in to Delta to play in a party." :
		answer == DELTA_SERVICE_REFUSED ? "Wait a moment, then try again." : "Can't do that right now.");
}

static void h3_party_accept_asked(void)
{
	h3_party_asked(delta_party_accept(h3_party.asked.party), "accept");
}

static void h3_party_decline_asked(void)
{
	h3_party_asked(delta_party_decline(h3_party.asked.party), "decline");
}

static void h3_party_lead_asked(void)
{
	h3_party_asked(delta_party_lead(h3_party.member), "lead");
}

static void h3_party_kick_asked(void)
{
	h3_party_asked(delta_party_kick(h3_party.member), "kick");
}

static void h3_party_leave_asked(void)
{
	h3_party_asked(delta_party_leave(), "leave");
}

/* ---------- the invites offered */

static boolean h3_party_was_offered(char const *party_id)
{
	int k;

	for (k = 0; k < (int)NUMBEROF(h3_party.offered); k++)
	{
		if (!strcmp(h3_party.offered[k], party_id))
			return TRUE;
	}
	return FALSE;
}

static void h3_party_offer(void)
{
	int k;

	for (k = 0; k < h3_party.party.invite_count; k++)
	{
		struct delta_party_invite const *invite = &h3_party.party.invites[k];
		char message[256];

		if (h3_party_was_offered(invite->party))
			continue;
		h3_party.asked = *invite;
		snprintf(message, sizeof(message), "%s invited you to join their party%s.", invite->name,
			invite->title != TITLE_HALO3 ? " in another game" : "");
		/* (no question to put - the basic front end -: the Guide's PARTY offers it) */
		if (!h3_menu_party_ask("PARTY INVITE", message, "Join Party", "Decline", h3_party_accept_asked, h3_party_decline_asked))
			return;
		snprintf(h3_party.offered[h3_party.offered_next], sizeof(h3_party.offered[0]), "%s", invite->party);
		h3_party.offered_next = (h3_party.offered_next + 1) % (int)NUMBEROF(h3_party.offered);
		platform_log("h3 party: an invite from %s offered", invite->from);
		return;
	}
}

/* ---------- the leader's game, and following it */

static void h3_party_where(unsigned long now)
{
	struct network_game const *game = network_game_get_game();
	char invite[160], link[DELTA_PARTY_LINK_SIZE], line[DELTA_PARTY_LINE_SIZE];
	int decision, hosting;

	/* (the game this copy hosts on the internet or joined: its lobby too, before its game starts) */
	if (!p2p_hosting_invite(invite, sizeof(invite)) && !p2p_joined_invite(invite, sizeof(invite)))
		invite[0] = 0;
	if (!h3_party.party.has)
	{
		h3_party.told[0] = 0;
		return;
	}
	/* (another party: its leader's game told anew, its go acted on once) */
	if (strcmp(h3_party.party_id, h3_party.party.id))
	{
		snprintf(h3_party.party_id, sizeof(h3_party.party_id), "%s", h3_party.party.id);
		h3_party.seen = 0;
		h3_party.told[0] = 0;
	}
	if (h3_party.party.leader)
	{
		/* (the leader's lobby: the party's game, told once a game) */
		if (invite[0] && strcmp(invite, h3_party.told))
		{
			snprintf(h3_party.told, sizeof(h3_party.told), "%s", invite);
			delta_party_go(invite);
			platform_log("h3 party: the party is told the leader's lobby");
		}
		else if (!invite[0])
			h3_party.told[0] = 0;
		return;
	}
	if (h3_party.followed && now - h3_party.followed < 10000)
		return;
	h3_party.followed = 0;
	if (!strcmp(config_string("delta.follow_leader"), "never"))
		return;
	hosting = global_network_game_server_get() && game && game->machine_count > 1;
	decision = delta_party_follow(&h3_party.party, TITLE_HALO3, h3_party.seen, invite, hosting, link, sizeof(link), line,
		sizeof(line));
	if (decision == DELTA_PARTY_FOLLOW_NONE)
		return;
	h3_party.seen = h3_party.party.go_serial;
	if (decision == DELTA_PARTY_FOLLOW_THERE)
		return;
	if (decision != DELTA_PARTY_FOLLOW_GO)
	{
		platform_log("h3 party: can't follow the leader: %s", line);
		h3_menu_party_error(line);
		return;
	}
	/* (Halo 3's own invite join: the custom games lobby opened for it, h3_net_join_invite) */
	if (!halo2_mode_join_invite(link, 0))
	{
		platform_log("h3 party: following the leader: the join didn't start");
		h3_menu_party_error("Can't follow right now.");
		return;
	}
	h3_party.followed = now ? now : 1;
	platform_log("h3 party: following the leader into their lobby");
}

/* ---------- tests (outside release builds)

A loopback game has no Delta site, so no party. HALO_TEST_H3_PARTY gives this copy one the site would answer, kept
here, through the services' own backend seam (delta_services_use), so every call above runs as it does on the site:
- HALO_TEST_H3_PARTY: its members, ";" between them; a name ending "*" leads it, one ending "@" is this player;
- HALO_TEST_H3_PARTY_INVITE: a name: an invite from them to their party (Halo 3's) waiting;
- HALO_TEST_H3_PARTY_GO: the leader's game (its halo://join link), told this copy's party.
The actions change it as the site would: an invite accepted makes its party this player's (its sender leading), a
decline drops it, a lead moves the leader, a kick drops the member, a leave the party; a go told is logged. Nothing
leaves this machine. */

#if !defined(HALO_RELEASE)
static struct
{
	boolean on;
	struct social_state state;
	int serial, asked;
} h3_party_test;

static void h3_party_test_member(char const *name, int leader, int you)
{
	struct social_party *party = &h3_party_test.state.party;
	struct social_party_member *member;

	if (party->member_count >= SOCIAL_PARTY_LARGEST)
		return;
	member = &party->members[party->member_count];
	snprintf(member->id, sizeof(member->id), "0a0b0c%02x", party->member_count);
	snprintf(member->name, sizeof(member->name), "%s", name);
	member->leader = leader;
	member->you = you;
	party->member_count++;
	if (you)
		party->leader = leader;
}

static int h3_party_test_title(void) { return TITLE_HALO3; }
static int h3_party_test_linked(char *handle, int size) { snprintf(handle, (size_t)size, "%s", "loopback"); return 1; }
static int h3_party_test_state(struct social_state *out, int *serial)
{
	*out = h3_party_test.state;
	*serial = h3_party_test.serial;
	return DELTA_SERVICE_OK;
}
static void h3_party_test_get(struct social_party *party, int *serial)
{
	*party = h3_party_test.state.party;
	*serial = h3_party_test.serial;
}

static int h3_party_test_act(char const *action, char const *value)
{
	struct social_party *party = &h3_party_test.state.party;
	int k;

	platform_log("h3 party: test: %s %s", action, value ? value : "");
	if (!strcmp(action, "accept") && h3_party_test.state.party_invite_count > 0)
	{
		struct social_party_invite const *invite = &h3_party_test.state.party_invites[0];

		memset(party, 0, sizeof(*party));
		party->has = 1;
		snprintf(party->id, sizeof(party->id), "%s", invite->party);
		snprintf(party->who_can_join, sizeof(party->who_can_join), "%s", "invite");
		party->largest = SOCIAL_PARTY_LARGEST;
		party->title = TITLE_HALO3;
		h3_party_test_member(invite->display, 1, 0);
		h3_party_test_member("Player", 0, 1);
		h3_party_test.state.party_invite_count = 0;
	}
	else if (!strcmp(action, "decline"))
		h3_party_test.state.party_invite_count = 0;
	else if (!strcmp(action, "leave"))
		memset(party, 0, sizeof(*party));
	else if (!strcmp(action, "lead") || !strcmp(action, "kick"))
	{
		for (k = 0; k < party->member_count; k++)
		{
			if (!strcmp(action, "lead"))
				party->members[k].leader = !strcmp(party->members[k].id, value);
			else if (!strcmp(party->members[k].id, value))
			{
				memmove(&party->members[k], &party->members[k + 1], sizeof(party->members[0]) * (size_t)(party->member_count - k - 1));
				party->member_count--;
				break;
			}
		}
		for (k = 0, party->leader = 0; k < party->member_count; k++)
			party->leader |= party->members[k].you && party->members[k].leader;
	}
	h3_party_test.serial++;
	return ++h3_party_test.asked;
}

static int h3_party_test_answer(int serial, char *line, int size)
{
	if (size > 0)
		line[0] = 0;
	return serial == h3_party_test.asked ? DELTA_SERVICE_OK : DELTA_SERVICE_REFUSED;
}

static void h3_party_test_go(char const *invite)
{
	platform_log("h3 party: test: the party told the leader's game (%.20s...)", invite);
}

static void h3_party_test_start(void)
{
	static struct delta_services_backend backend;
	static boolean tried;
	char const *members = getenv("HALO_TEST_H3_PARTY"), *invite = getenv("HALO_TEST_H3_PARTY_INVITE");
	char const *go = getenv("HALO_TEST_H3_PARTY_GO");

	if (tried)
		return;
	tried = TRUE;
	if (!(members && members[0]) && !(invite && invite[0]))
		return;
	memset(&h3_party_test.state, 0, sizeof(h3_party_test.state));
	if (members && members[0])
	{
		struct social_party *party = &h3_party_test.state.party;
		char list[256], *name, *next;

		party->has = 1;
		snprintf(party->id, sizeof(party->id), "%s", "00112233aabbccdd");
		snprintf(party->who_can_join, sizeof(party->who_can_join), "%s", "invite");
		party->largest = SOCIAL_PARTY_LARGEST;
		party->title = TITLE_HALO3;
		snprintf(list, sizeof(list), "%s", members);
		for (name = list; name; name = next)
		{
			size_t length;
			int leader = 0, you = 0;

			next = strchr(name, ';');
			if (next)
				*next++ = 0;
			for (length = strlen(name); length > 0 && (name[length - 1] == '*' || name[length - 1] == '@'); length--)
			{
				leader |= name[length - 1] == '*';
				you |= name[length - 1] == '@';
				name[length - 1] = 0;
			}
			if (name[0])
				h3_party_test_member(name, leader, you);
		}
		if (go && go[0])
		{
			party->go.has = 1;
			party->go.serial = 1;
			party->go.title = TITLE_HALO3;
			snprintf(party->go.join, sizeof(party->go.join), "%s", go);
		}
	}
	if (invite && invite[0])
	{
		struct social_party_invite *row = &h3_party_test.state.party_invites[h3_party_test.state.party_invite_count++];

		snprintf(row->party, sizeof(row->party), "%s", "ffeeddccbbaa0011");
		snprintf(row->from, sizeof(row->from), "%s", "invited");
		snprintf(row->display, sizeof(row->display), "%s", invite);
		row->size = 2;
		row->title = TITLE_HALO3;
	}
	h3_party_test.serial = 1;
	memset(&backend, 0, sizeof(backend));
	backend.title = h3_party_test_title;
	backend.profile_linked = h3_party_test_linked;
	backend.social_state = h3_party_test_state;
	backend.party_get = h3_party_test_get;
	backend.party_act = h3_party_test_act;
	backend.party_answer = h3_party_test_answer;
	backend.party_go = h3_party_test_go;
	delta_services_use(&backend);
	h3_party_test.on = TRUE;
	platform_log("h3 party: test: a party of %d kept here (HALO_TEST_H3_PARTY)%s", h3_party_test.state.party.member_count,
		h3_party_test.state.party_invite_count ? ", an invite waiting" : "");
}
#endif

/* ---------- public code */

void h3_party_update(unsigned long now, int asking)
{
	static unsigned long read;
	static char logged[160];
	char said[160];

	/* (the services on their backend, as Halo 3's Live rows start them; Halo 3's front end follows the leader: the
	Guide doesn't offer it) */
	ark_halo2_services_start();
#if !defined(HALO_RELEASE)
	h3_party_test_start();
#endif
	delta_party_title_follows(1);
	if (!read || now - read >= H3_PARTY_READ_MS)
	{
		read = now | 1;
		if (delta_party_get(&h3_party.party) != DELTA_SERVICE_OK)
			memset(&h3_party.party, 0, sizeof(h3_party.party));
		snprintf(said, sizeof(said), "%s%s, %d members, %s, go %lld", h3_party.party.has ? "in a party" : "no party",
			h3_party.party.leader ? " (leader)" : "", h3_party.party.count, delta_party_rule_key(h3_party.party.rule),
			h3_party.party.go_serial);
		if (strcmp(said, logged))
		{
			snprintf(logged, sizeof(logged), "%s", said);
			platform_log("h3 party: %s", said);
		}
		h3_party_where(now);
		if (asking && !h3_party.acting)
			h3_party_offer();
	}
	if (h3_party.acting)
	{
		char line[DELTA_PARTY_LINE_SIZE];
		int answer = delta_party_answer(line, sizeof(line));

		if (answer == DELTA_SERVICE_WAITING && now - h3_party.since < H3_PARTY_ANSWER_WAIT)
			return;
		h3_party.acting = FALSE;
		if (answer == DELTA_SERVICE_OK)
			platform_log("h3 party: %s done", h3_party.action);
		else
		{
			platform_log("h3 party: %s refused: %s", h3_party.action, line[0] ? line : "no answer");
			if (strcmp(h3_party.action, "decline"))
				h3_menu_party_error(answer == DELTA_SERVICE_WAITING || !line[0] ? "Can't do that right now." : line);
		}
	}
}

boolean h3_party_view(struct h3_party_view *view)
{
	int k;

	memset(view, 0, sizeof(*view));
	view->leader = NONE;
	if (!h3_party.party.has)
		return FALSE;
	view->count = h3_party.party.count < H3_PARTY_MEMBERS ? h3_party.party.count : H3_PARTY_MEMBERS;
	view->largest = h3_party.party.largest;
	view->you_lead = h3_party.party.leader != 0;
	for (k = 0; k < view->count; k++)
	{
		snprintf(view->names[k], sizeof(view->names[k]), "%s", h3_party.party.members[k].name);
		view->you[k] = h3_party.party.members[k].you != 0;
		if (h3_party.party.members[k].leader)
			view->leader = (short)k;
	}
	return TRUE;
}

/* the party's member by name (a roster row's player's), NONE none */
static int h3_party_member_named(char const *name)
{
	int k;

	for (k = 0; name && name[0] && k < h3_party.party.count; k++)
	{
		if (!strcmp(h3_party.party.members[k].name, name))
			return k;
	}
	return NONE;
}

boolean h3_party_member_actions(char const *name)
{
	int k = h3_party.party.has && !h3_party.acting ? h3_party_member_named(name) : NONE;
	struct delta_party_member const *member;

	if (k == NONE)
		return FALSE;
	member = &h3_party.party.members[k];
	snprintf(h3_party.member, sizeof(h3_party.member), "%s", member->id);
	/* (your own row: leave the party; a member's, the leader's: lead it, or out of it) */
	if (member->you)
		return h3_menu_party_ask(member->name, "Leave this party?", "Leave Party", "Cancel", h3_party_leave_asked, NULL);
	if (!h3_party.party.leader)
		return FALSE;
	return h3_menu_party_ask(member->name, "", "Give Party Leadership", "Kick From Party", h3_party_lead_asked,
		h3_party_kick_asked);
}
