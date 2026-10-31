/*
PLAYER_LOOK_LIMITS_TEST.C

What a game holds for players' looks (player_look_limits.h).
*/

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "player_look_limits.h"

enum { LOCAL = PLAYER_LOOK_OWNER_LOCAL, PLACES = 8 };

/* the slots as a game gives them: each asker in turn, its place in the table taken */
static int ask(short *owners, int *count, int owner, int local_players)
{
	if (!player_look_worn_grant(owners, *count, owner, local_players, PLACES - *count))
		return 0;
	owners[(*count)++] = (short)owner;
	return 1;
}

/* a joiner cannot take them all: one machine, one slot */
static void test_one_machine_one_slot(void)
{
	short owners[PLAYER_LOOK_WORN];
	int count = 0, try;

	assert(ask(owners, &count, 3, 1));
	for (try = 0; try < 20; try++)
		assert(!ask(owners, &count, 3, 1));
	assert(count == 1);
}

/* however many remote machines come first, the local player's slot is there */
static void test_local_reserved(void)
{
	short owners[PLAYER_LOOK_WORN];
	int count = 0, machine;

	for (machine = 1; machine < 16; machine++)
		ask(owners, &count, machine, 1);
	assert(count == PLAYER_LOOK_WORN - 1);
	assert(ask(owners, &count, LOCAL, 1));
	assert(count == PLAYER_LOOK_WORN);
	assert(!ask(owners, &count, LOCAL, 1));
}

/* four splitscreen players: each theirs */
static void test_splitscreen_reserved(void)
{
	short owners[PLAYER_LOOK_WORN];
	int count = 0, machine, local;

	for (machine = 1; machine < 16; machine++)
		ask(owners, &count, machine, 4);
	assert(count == 2);
	for (local = 0; local < 4; local++)
		assert(ask(owners, &count, LOCAL, 4));
}

/* the table's places: two kept from a look of another machine, one from a local
player's */
static void test_table_places(void)
{
	short none[1];

	assert(player_look_worn_grant(none, 0, 5, 1, 3));
	assert(!player_look_worn_grant(none, 0, 5, 1, PLAYER_LOOK_TABLE_PLACES_KEPT));
	assert(player_look_worn_grant(none, 0, LOCAL, 1, PLAYER_LOOK_TABLE_PLACES_KEPT));
	assert(!player_look_worn_grant(none, 0, LOCAL, 1, PLAYER_LOOK_TABLE_PLACES_KEPT - 1));
}

/* a lobby's builds: one for a machine, a game's worth in all, each kind of level
its own; a new lobby begins them again, not the run's */
static void test_budget(void)
{
	static struct player_look_build_budget budget;
	int machine, kept = 0, lobby;

	assert(player_look_build_budget_take(&budget, 3, 0));
	assert(!player_look_build_budget_take(&budget, 3, 0));
	assert(player_look_build_budget_take(&budget, 3, 1));
	for (machine = 4; machine < 40; machine++)
		kept += player_look_build_budget_take(&budget, machine, 0);
	assert(kept == PLAYER_LOOK_BUILDS_A_LOBBY - 1);
	assert(!player_look_build_budget_take(&budget, -1, 0));
	assert(!player_look_build_budget_take(&budget, PLAYER_LOOK_NET_MACHINES, 0));
	assert(!player_look_build_budget_take(&budget, 5, 2));
	/* (a hostile host cycling maps stops at the run's) */
	for (lobby = kept = 0; lobby < 100; lobby++)
	{
		player_look_build_budget_lobby(&budget);
		for (machine = 0; machine < 16; machine++)
			kept += player_look_build_budget_take(&budget, machine, lobby & 1);
	}
	assert(budget.run == PLAYER_LOOK_BUILDS_A_RUN);
}

static void pack_set(struct player_look_kept_pack *pack, int seconds, int megabytes, int wanted)
{
	memset(pack, 0, sizeof(*pack));
	pack->seconds = (unsigned long)seconds;
	pack->bytes = (unsigned long long)megabytes * 1024ULL * 1024ULL;
	pack->wanted = wanted;
}

/* the cap holds: the oldest used go, never the player's own or this map's */
static void test_disk_room(void)
{
	static struct player_look_kept_pack packs[40];
	int index, gone = 0;

	/* (24 files: one more needs one gone, the oldest not wanted) */
	for (index = 0; index < 24; index++)
		pack_set(&packs[index], 100 + index, 30, 0);
	packs[0].wanted = 1;
	assert(player_look_packs_room(packs, 24, 1, PLAYER_LOOK_PACK_ESTIMATE_BYTES));
	assert(!packs[0].evicted && packs[1].evicted);
	for (index = 2; index < 24; index++)
		assert(!packs[index].evicted);
	/* (bytes, under the files' limit) */
	for (index = 0; index < 12; index++)
		pack_set(&packs[index], 100 + index, 90, 0);
	assert(player_look_packs_room(packs, 12, 1, PLAYER_LOOK_PACK_ESTIMATE_BYTES));
	for (index = 0; index < 12; index++)
		gone += packs[index].evicted;
	assert(gone == 2 && packs[0].evicted && packs[1].evicted);
	/* (a directory far over them comes back under) */
	for (index = 0; index < 40; index++)
		pack_set(&packs[index], 500 - index, 1, 0);
	assert(player_look_packs_room(packs, 40, 0, 0));
	for (index = gone = 0; index < 40; index++)
		gone += packs[index].evicted;
	assert(gone == 16);
	assert(packs[39].evicted && !packs[0].evicted);
	/* (every one wanted: no room, none gone) */
	for (index = 0; index < 24; index++)
		pack_set(&packs[index], index, 30, 1);
	assert(!player_look_packs_room(packs, 24, 1, 0));
	for (index = 0; index < 24; index++)
		assert(!packs[index].evicted);
}

int main(void)
{
	test_one_machine_one_slot();
	test_local_reserved();
	test_splitscreen_reserved();
	test_table_places();
	test_budget();
	test_disk_room();
	printf("player look limits: passed\n");
	return 0;
}
