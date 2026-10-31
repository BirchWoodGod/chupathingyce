/*
PLAYER_LOOK_LIMITS.C

(player_look_limits.h)
*/

#include "player_look_limits.h"

#include <string.h>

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

void player_look_build_budget_lobby(
	struct player_look_build_budget *budget)
{
	memset(budget->machine, 0, sizeof(budget->machine));
	memset(budget->lobby, 0, sizeof(budget->lobby));
}

int player_look_build_budget_take(
	struct player_look_build_budget *budget,
	int machine,
	int kind)
{
	if (machine < 0 || machine >= PLAYER_LOOK_NET_MACHINES || kind < 0 || kind >= PLAYER_LOOK_LEVEL_KINDS ||
		budget->machine[machine][kind] >= PLAYER_LOOK_BUILDS_A_MACHINE || budget->lobby[kind] >= PLAYER_LOOK_BUILDS_A_LOBBY ||
		budget->run >= PLAYER_LOOK_BUILDS_A_RUN)
	{
		return 0;
	}
	budget->machine[machine][kind]++;
	budget->lobby[kind]++;
	budget->run++;
	return 1;
}

int player_look_packs_room(
	struct player_look_kept_pack *packs,
	int count,
	int files_new,
	unsigned long long bytes_new)
{
	unsigned long long bytes = bytes_new;
	int files = files_new, index;

	for (index = 0; index < count; index++)
	{
		packs[index].evicted = 0;
		bytes += packs[index].bytes;
		files++;
	}
	while (files > PLAYER_LOOK_KEPT_PACKS || bytes > PLAYER_LOOK_KEPT_BYTES)
	{
		int oldest = -1;

		for (index = 0; index < count; index++)
		{
			if (!packs[index].wanted && !packs[index].evicted && (oldest < 0 || packs[index].seconds < packs[oldest].seconds))
				oldest = index;
		}
		if (oldest < 0)
			return 0;
		packs[oldest].evicted = 1;
		bytes -= packs[oldest].bytes;
		files--;
	}
	return 1;
}
