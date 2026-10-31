/*
PLAYER_LOOK_LIMITS.C

(player_look_limits.h)
*/

#include "player_look_limits.h"

int player_look_worn_grant(
	short const *owners,
	int count,
	int owner,
	int local_players,
	int table_places)
{
	int index, remote = 0, own = 0;
	int reserved = local_players > 1 ? local_players : 1;

	if (count >= PLAYER_LOOK_WORN)
		return 0;
	for (index = 0; index < count; index++)
	{
		if (owners[index] != PLAYER_LOOK_OWNER_LOCAL)
			remote++;
		if (owners[index] == owner)
			own++;
	}
	if (owner == PLAYER_LOOK_OWNER_LOCAL)
		return table_places > PLAYER_LOOK_TABLE_PLACES_KEPT - 1;
	return own == 0 && remote < PLAYER_LOOK_WORN - reserved && table_places > PLAYER_LOOK_TABLE_PLACES_KEPT;
}
