/*
PLAYER_LOOK_NET_TEST.C

A player's look as data (port/linux/game/player_look_protocol.c): its checks,
a round trip, what is dropped, the table and what a machine shows of a look it
has no files for. run_player_look_net_test.sh.
*/

#include "../../linux/game/player_look_protocol.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition) do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); failures++; } } while (0)

/* a host's messages at a joiner: a table's worth and more in a second, then none
until the next */
static void test_host_rate(void)
{
	struct player_look_net_host_rate rate;
	int index;

	memset(&rate, 0, sizeof(rate));
	for (index = 0; index < PLAYER_LOOK_NET_HOST_MESSAGES; index++)
		CHECK(player_look_net_host_rate_take(&rate, 5000u + (uint32_t)index % 900));
	CHECK(!player_look_net_host_rate_take(&rate, 5900));
	CHECK(player_look_net_host_rate_take(&rate, 6000));
	/* (the clock wraps) */
	memset(&rate, 0, sizeof(rate));
	CHECK(player_look_net_host_rate_take(&rate, 0xFFFFFFF0u));
	CHECK(rate.count == 1);
	CHECK(player_look_net_host_rate_take(&rate, 2000));
	CHECK(rate.count == 1);
}

int main(void)
{
	struct player_look look, out;
	struct player_look_net_message message;
	struct player_look_net_table table;
	static uint8_t const counts[PLAYER_LOOK_PARTS] = { 10, 5, 5, 8, 4, 4, 2 };
	int machine, controller, present, i;

	test_host_rate();
	player_look_default(&look);
	CHECK(player_look_valid(&look));
	look.model = PLAYER_LOOK_MODELS;
	CHECK(!player_look_valid(&look));
	player_look_default(&look);
	look.visor = PLAYER_LOOK_VISORS;
	CHECK(!player_look_valid(&look));
	player_look_default(&look);
	look.secondary = PLAYER_LOOK_SECONDARIES;
	CHECK(!player_look_valid(&look));
	/* (armour on a model without any) */
	player_look_default(&look);
	look.model = PLAYER_LOOK_MODEL_H2_ELITE;
	look.parts[0] = 3;
	CHECK(!player_look_valid(&look));
	look.model = PLAYER_LOOK_MODEL_H3_ELITE;
	CHECK(player_look_valid(&look));
	look.parts[0] = PLAYER_LOOK_PART_INDICES;
	CHECK(!player_look_valid(&look));

	/* a round trip */
	player_look_default(&look);
	look.model = PLAYER_LOOK_MODEL_H3_SPARTAN;
	look.visor = 7;
	look.secondary = 11;
	look.parts[0] = 4;
	look.parts[3] = 80;
	look.catalog = 0xDEADBEEFu;
	player_look_net_encode(&message, 9, 2, 1, &look);
	CHECK(player_look_net_decode(&message, &machine, &controller, &present, &out));
	CHECK(machine == 9 && controller == 2 && present == 1 && !memcmp(&out, &look, sizeof(out)));

	/* what is dropped */
#define DROPPED(change) do { player_look_net_encode(&message, 9, 2, 1, &look); change; \
	CHECK(!player_look_net_decode(&message, &machine, &controller, &present, &out)); } while (0)
	DROPPED(message.version = 2);
	DROPPED(message.machine = PLAYER_LOOK_NET_MACHINES);
	DROPPED(message.controller = PLAYER_LOOK_NET_PLAYERS);
	DROPPED(message.present = 2);
	DROPPED(message.reserved = 1);
	DROPPED(message.model = 5);
	DROPPED(message.model = 255);
	DROPPED(message.visor = 12);
	DROPPED(message.secondary = 18);
	DROPPED(message.parts[6] = 81);
	/* a hello or removal with anything in it */
	DROPPED(message.present = 0);
	player_look_net_encode(&message, 0, 0, 0, NULL);
	CHECK(player_look_net_decode(&message, &machine, &controller, &present, &out) && !present);
	message.catalog[2] = 1;
	CHECK(!player_look_net_decode(&message, &machine, &controller, &present, &out));

	/* the table */
	player_look_net_table_reset(&table);
	CHECK(player_look_net_table_set(&table, 3, 1, &look));
	CHECK(!player_look_net_table_set(&table, 3, 1, &look));
	CHECK(player_look_net_table_get(&table, 3, 1) != NULL);
	CHECK(!player_look_net_table_get(&table, 3, 0));
	CHECK(!player_look_net_table_get(&table, PLAYER_LOOK_NET_MACHINES, 0));
	CHECK(!player_look_net_table_get(&table, -1, 0));
	CHECK(!player_look_net_table_get(&table, 0, PLAYER_LOOK_NET_PLAYERS));
	CHECK(!player_look_net_table_set(&table, PLAYER_LOOK_NET_MACHINES, 0, &look));
	CHECK(player_look_net_table_clear_machine(&table, 3));
	CHECK(!player_look_net_table_get(&table, 3, 1));

	/* a machine with none of the files: the stock Spartan, nothing of it left */
	out = look;
	player_look_sanitize(&out, 0, 0, 0, 0, NULL);
	CHECK(out.model == PLAYER_LOOK_MODEL_H1_SPARTAN && player_look_valid(&out));
	for (i = 0; i < PLAYER_LOOK_PARTS; i++)
		CHECK(!out.parts[i]);
	/* Halo 2's and no Halo 3: the same species */
	out = look;
	player_look_sanitize(&out, 0, 1, 0, 0, NULL);
	CHECK(out.model == PLAYER_LOOK_MODEL_H2_SPARTAN);
	out = look;
	out.model = PLAYER_LOOK_MODEL_H3_ELITE;
	player_look_sanitize(&out, 0, 1, 0, 0, NULL);
	CHECK(out.model == PLAYER_LOOK_MODEL_H2_ELITE);
	/* the same model, another catalog: the model's own armour */
	out = look;
	player_look_sanitize(&out, 0x12345678u, 1, 1, 1, counts);
	CHECK(out.model == PLAYER_LOOK_MODEL_H3_SPARTAN && !out.parts[0] && out.catalog == 0x12345678u);
	/* the same catalog: an index past a list is the model's own */
	out = look;
	player_look_sanitize(&out, look.catalog, 1, 1, 1, counts);
	CHECK(out.parts[0] == 4 && out.parts[3] == 0);
	/* something invalid: the stock Spartan */
	out = look;
	out.model = 200;
	player_look_sanitize(&out, 0, 1, 1, 1, counts);
	CHECK(out.model == PLAYER_LOOK_MODEL_H1_SPARTAN);

	if (failures)
		printf("-- %d checks failed\n", failures);
	else
		printf("PASS player look: checks, round trip, drops, table, stand-ins\n");
	return failures != 0;
}
