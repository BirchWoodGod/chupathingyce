/*
H3_RATINGS_PLAYERS.INC

Whose rating a Halo 3 front end shows (part of h3_menu.c and of
h3_menu_basic.c): this machine's player's by their Delta profile, another
player's by the Delta account they proved in the lobby's game (delta_peer.h:
its account ID, with the handle bound to it).
A bot, a player who proved no handle and a player of another network have
none. Nothing here waits: h3_ratings.h keeps the answers and asks again on
its own.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-FileCopyrightText: 2026 Milenko x Horrible Dev
SPDX-License-Identifier: GPL-3.0-or-later
*/

#if defined(HALO_GAME_BROWSER)
#include "../../src/delta_services/delta_identity.h"
#include "../../src/delta_peer.h"
int delta_peer_game_player_identity(int machine_index, int local_player, struct delta_peer_identity *identity);
void ark_halo2_services_start(void);
#endif

enum
{
	/* (this machine's player's Delta identity is read again this often) */
	H3_RATINGS_IDENTITY_MS = 1000,
};

/* this machine's player's rating, by their Delta profile (its handle and ID read again each second); the handle in handle */
static boolean h3_ratings_of_local(struct h3_rating *rating, char *handle, size_t handle_size)
{
#if defined(HALO_GAME_BROWSER)
	static struct delta_identity_user user;
	static unsigned long at;
	static boolean known;
	unsigned long now = system_milliseconds();

	if (!known || now - at > H3_RATINGS_IDENTITY_MS)
	{
		ark_halo2_services_start();
		delta_identity_user(TITLE_HALO3, 0, NULL, &user);
		known = TRUE;
		at = now;
	}
	if (handle)
		snprintf(handle, handle_size, "%s", user.delta ? user.handle : "");
	return h3_ratings_local(user.player_id, user.delta ? user.handle : "", user.id, rating) != 0;
#else
	if (handle && handle_size)
		handle[0] = 0;
	return h3_ratings_local("", "", 0, rating) != 0;
#endif
}

/* a roster row's player's rating: this machine's own, or another's by the Delta account they proved in the lobby's game
(its ID; the handle bound to it goes along). A bot, or a player who proved none, has no rating */
static boolean h3_ratings_of_player(struct h3_net_player const *player, struct h3_rating *rating)
{
	memset(rating, 0, sizeof(*rating));
	if (player->bot)
		return FALSE;
	if (player->local)
		return h3_ratings_of_local(rating, NULL, 0);
#if defined(HALO_GAME_BROWSER)
	if (player->machine != NONE)
	{
		struct delta_peer_identity identity;
		char account[2 * sizeof(identity.account) + 1];
		size_t k;

		if (!delta_peer_game_player_identity(player->machine, player->controller, &identity) || !identity.bound || identity.other_network)
			return FALSE;
		for (k = 0; k < sizeof(identity.account); k++)
			snprintf(account + 2 * k, 3, "%02x", identity.account[k]);
		return h3_ratings_player(account, identity.handle, delta_identity_id_of(account), rating) != 0;
	}
#endif
	return FALSE;
}
