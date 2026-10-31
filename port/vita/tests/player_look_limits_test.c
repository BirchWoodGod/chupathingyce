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

int main(void)
{
	test_one_machine_one_slot();
	test_local_reserved();
	test_splitscreen_reserved();
	test_table_places();
	printf("player look limits: passed\n");
	return 0;
}
