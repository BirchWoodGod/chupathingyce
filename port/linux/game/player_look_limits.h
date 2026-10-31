/*
PLAYER_LOOK_LIMITS.H

What a game holds for players' looks, as data, with no game in it, so that it is
tested on its own (port/vita/tests/player_look_limits_test.c; player_looks.c
uses it). A look is another machine's to choose and this machine's to pay for:
tag room, a place in the game's tag table, a pack's build and its disk.

The slots of a game's worn looks: a pack per look, for the whole map (packs go
only last loaded first, so a look is never given back). Each local player's slot
is always there, a remote machine has one, and two of the tag table's places stay
for the game's own packs (Forge's, a Custom Edition model), one if it comes to a
local player's.
*/

#ifndef __PLAYER_LOOK_LIMITS_H
#define __PLAYER_LOOK_LIMITS_H

enum
{
	/* the looks a game draws at once (scene_packs.h keeps 8 packs) */
	PLAYER_LOOK_WORN = 6,
	/* the owner of a local player's slot; a remote machine's is its index */
	PLAYER_LOOK_OWNER_LOCAL = -1,
	PLAYER_LOOK_TABLE_PLACES_KEPT = 2,
};

/* whether a look's new pack may be worn. owners: the slots' owners so far (count
of them), owner: who asks, local_players: this machine's players in the game,
table_places: the game's tag table's places free, the packs being loaded taken off */
int player_look_worn_grant(
	short const *owners,
	int count,
	int owner,
	int local_players,
	int table_places);

#endif
