/*
PLAYER_LOOK_LIMITS.H

What a game holds for players' looks, as data, with no game in it, so that it is
tested on its own (port/vita/tests/player_look_limits_test.c; player_looks.c
uses it). A look is another machine's to choose and this machine's to pay for:
tag room, a place in the game's tag table, a pack's build and its disk.

A remote look's pack is built only in a session's lobby, never in a game: at most
one for each machine, and as many as a game can wear of them, each lobby for each
kind of level (a Halo 2 level's rebound pack is another), and a limit for a run of
the game. In a game a look has its pack from the disk, or the level's own is drawn.
A lobby of any size can so appear; a budget of three a map could not, and a build
during a game is what a hostile host could otherwise time. Packs on the disk are
bounded here too, oldest use first, never one of the player's own or of this map.

The slots of a game's worn looks: a pack per look, for the whole map (packs go
only last loaded first, so a look is never given back). Each local player's slot
is always there, a remote machine has one, and two of the tag table's places stay
for the game's own packs (Forge's, a Custom Edition model), one if it comes to a
local player's.
*/

#ifndef __PLAYER_LOOK_LIMITS_H
#define __PLAYER_LOOK_LIMITS_H

#include <stdint.h>

#include "player_look_protocol.h"

enum
{
	/* the looks a game draws at once (scene_packs.h keeps 8 packs) */
	PLAYER_LOOK_WORN = 6,
	/* the owner of a local player's slot; a remote machine's is its index */
	PLAYER_LOOK_OWNER_LOCAL = -1,
	PLAYER_LOOK_TABLE_PLACES_KEPT = 2,

	/* a machine's builds a lobby, for one kind of level */
	PLAYER_LOOK_BUILDS_A_MACHINE = 1,
	/* every machine's: a game cannot wear more of them */
	PLAYER_LOOK_BUILDS_A_LOBBY = PLAYER_LOOK_WORN - 1,
	PLAYER_LOOK_BUILDS_A_RUN = 32,
	PLAYER_LOOK_LEVEL_KINDS = 2,

	/* the looks' packs on the disk */
	PLAYER_LOOK_KEPT_PACKS = 24,
};

/* (64-bit: a sum of files) the looks' packs' bytes kept on the disk, and what a
build is taken to need (the largest seen is 66 MB) */
#define PLAYER_LOOK_KEPT_BYTES (1024ULL * 1024ULL * 1024ULL)
#define PLAYER_LOOK_PACK_ESTIMATE_BYTES (72ULL * 1024ULL * 1024ULL)

/* what remote looks have been built lately */
struct player_look_build_budget
{
	uint8_t machine[PLAYER_LOOK_NET_MACHINES][PLAYER_LOOK_LEVEL_KINDS];
	uint8_t lobby[PLAYER_LOOK_LEVEL_KINDS];
	uint16_t run;
};

/* a look's pack on the disk */
struct player_look_kept_pack
{
	char name[48];
	unsigned long seconds;     /* its last use */
	unsigned long long bytes;
	int wanted;                /* the player's own, or this map's: stays */
	int evicted;               /* (player_look_packs_room's answer) */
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

/* a new lobby: its machines' and its count begun again, the run's not */
void player_look_build_budget_lobby(
	struct player_look_build_budget *budget);

/* whether this machine's look may be built now, for this kind of level (0 Halo
CE's, 1 Halo 2's): counted if so */
int player_look_build_budget_take(
	struct player_look_build_budget *budget,
	int machine,
	int kind);

/* the packs to go (evicted, oldest use first, never a wanted one) for files_new
more and bytes_new more bytes to fit the disk's limits: 0 if they cannot */
int player_look_packs_room(
	struct player_look_kept_pack *packs,
	int count,
	int files_new,
	unsigned long long bytes_new);

#endif
