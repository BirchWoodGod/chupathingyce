/*
EMBLEM_NET_TEST.C

The checks of Halo 2 emblems' data (port/linux/game/h2_emblem_protocol.c),
on the desktop: run_emblem_net_test.sh.
*/

#include "h2_emblem_protocol.h"

#include <stdio.h>
#include <string.h>

static int checks, failures;

#define CHECK(condition) do { checks++; if (!(condition)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #condition); } } while (0)

int main(void)
{
	struct h2_emblem emblem, out;
	struct emblem_net_message message;
	static struct emblem_net_table table;
	struct emblem_net_rate rate;
	int machine, controller, present, i, taken;
	unsigned long seed;

	/* Halo 2's default profile, every range's edges */
	h2_emblem_default(&emblem);
	CHECK(h2_emblem_valid(&emblem));
	CHECK(emblem.colors[0] == 10 && emblem.colors[1] == 0 && emblem.colors[2] == 0 && emblem.colors[3] == 10);
	emblem.foreground = 63; emblem.background = 31; emblem.colors[2] = 17; emblem.flags = 0x0F;
	CHECK(h2_emblem_valid(&emblem));
	emblem.foreground = 64;
	CHECK(!h2_emblem_valid(&emblem));
	emblem.foreground = 0; emblem.background = 32;
	CHECK(!h2_emblem_valid(&emblem));
	emblem.background = 0; emblem.colors[1] = 18;
	CHECK(!h2_emblem_valid(&emblem));
	emblem.colors[1] = 0; emblem.flags = 0x10;
	CHECK(!h2_emblem_valid(&emblem));
	for (seed = 0; seed < 5000; seed++)
	{
		h2_emblem_from_seed(seed, &emblem);
		CHECK(h2_emblem_valid(&emblem));
		CHECK(emblem.colors[0] < 16 && emblem.colors[3] < 16);
	}

	/* a round trip */
	h2_emblem_default(&emblem);
	emblem.foreground = 20; emblem.background = 9; emblem.flags = 1; emblem.colors[2] = 5; emblem.model = 1;
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	CHECK(emblem_net_decode(&message, &machine, &controller, &present, &out));
	CHECK(machine == 7 && controller == 3 && present == 1 && !memcmp(&out, &emblem, sizeof(out)));

	/* what is dropped */
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.version = 2;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.machine = 128;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.controller = 4;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.present = 2;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.foreground = 64;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.background = 255;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.colors[3] = 18;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.model = 2;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.reserved = 1;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.flags = 0x80;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));
	/* (flag 3, "show it in a campaign", valid to Halo 2, not kept) */
	emblem_net_encode(&message, 7, 3, 1, &emblem);
	message.flags = 0x09;
	CHECK(emblem_net_decode(&message, &machine, &controller, &present, &out) && out.flags == 1);
	/* (a removal's fields zero) */
	emblem_net_encode(&message, 7, 3, 0, NULL);
	CHECK(emblem_net_decode(&message, &machine, &controller, &present, &out) && !present);
	message.foreground = 1;
	CHECK(!emblem_net_decode(&message, &machine, &controller, &present, &out));

	/* the table */
	emblem_net_table_reset(&table);
	CHECK(!emblem_net_table_get(&table, 7, 3));
	CHECK(emblem_net_table_set(&table, 7, 3, &emblem));
	CHECK(!emblem_net_table_set(&table, 7, 3, &emblem));
	CHECK(table.serial == 1);
	CHECK(emblem_net_table_get(&table, 7, 3) != NULL);
	CHECK(!emblem_net_table_set(&table, 128, 0, &emblem));
	CHECK(!emblem_net_table_set(&table, -1, 0, &emblem));
	CHECK(!emblem_net_table_set(&table, 0, 4, &emblem));
	emblem.foreground = 200;
	CHECK(!emblem_net_table_set(&table, 1, 0, &emblem));
	CHECK(emblem_net_table_clear_machine(&table, 7));
	CHECK(!emblem_net_table_get(&table, 7, 3));
	CHECK(table.entries[7][3].serial == 2);
	CHECK(!emblem_net_table_clear(&table, 7, 3));

	/* the host's rate: the burst, then one a second */
	memset(&rate, 0, sizeof(rate));
	for (i = 0, taken = 0; i < 100; i++)
		taken += emblem_net_rate_take(&rate, 5000);
	CHECK(taken == EMBLEM_NET_BURST);
	CHECK(!emblem_net_rate_take(&rate, 5500));
	CHECK(emblem_net_rate_take(&rate, 6000));
	CHECK(!emblem_net_rate_take(&rate, 6000));
	for (i = 0, taken = 0; i < 100; i++)
		taken += emblem_net_rate_take(&rate, 100000);
	CHECK(taken == EMBLEM_NET_BURST);
	/* (the clock past its wrap) */
	memset(&rate, 0, sizeof(rate));
	CHECK(emblem_net_rate_take(&rate, 0xFFFFFF00u));
	CHECK(emblem_net_rate_take(&rate, 0x00000100u));

	printf("%d checks, %d failures\n", checks, failures);
	return failures != 0;
}
