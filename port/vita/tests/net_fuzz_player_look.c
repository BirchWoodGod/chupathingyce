/*
NET_FUZZ_PLAYER_LOOK.C

A fuzz target for multiplayer looks' messages (port/linux/game/
player_look_protocol.c): what another machine's look messages carry, as the host
and a joiner take them, then what a machine shows of them. The handlers
themselves (look_net.c) only pass decoded bytes here.

An input is a list of 20-byte messages, each after a byte that says who took
it: bit 0 a host (else a joiner), bits 1-7 the milliseconds since the last one
in tens. Checked after every message: whatever came in, nothing out of range is
in the table, every look in it is valid, a host never takes more than its rate
lets through, and every look sanitized for a machine with any mix of files is
valid and indexes nothing past that machine's lists.
Built as the other targets are, by run_net_fuzz_test.sh.
*/

#include "../../linux/game/h2_emblem_protocol.c"
#include "../../linux/game/player_look_protocol.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct player_look_net_table host_table, joiner_table;
static struct emblem_net_rate rate;
static uint32_t now_ms;
static uint32_t taken_this_second, second_start;

static void check_shown(struct player_look const *look)
{
	static uint8_t const counts[PLAYER_LOOK_PARTS] = { 61, 48, 48, 44, 26, 28, 2 };
	int files;

	for (files = 0; files < 8; files++)
	{
		struct player_look shown = *look;
		int part;

		player_look_sanitize(&shown, (files & 2) || (files & 4) ? look->catalog ^ (uint32_t)(files == 6) : 0, files & 1, files & 2, files & 4,
			(files & 2) || (files & 4) ? counts : NULL);
		if (!player_look_valid(&shown))
			abort();
		if ((shown.model == PLAYER_LOOK_MODEL_H3_SPARTAN && !(files & 2)) || (shown.model == PLAYER_LOOK_MODEL_H3_ELITE && !(files & 4)) ||
			((shown.model == PLAYER_LOOK_MODEL_H2_SPARTAN || shown.model == PLAYER_LOOK_MODEL_H2_ELITE) && !(files & 1)))
		{
			abort();
		}
		for (part = 0; part < PLAYER_LOOK_PARTS; part++)
		{
			if (shown.parts[part] > counts[part])
				abort();
		}
	}
}

static void check_table(struct player_look_net_table const *table)
{
	int machine, controller;

	for (machine = 0; machine < PLAYER_LOOK_NET_MACHINES; machine++)
	{
		for (controller = 0; controller < PLAYER_LOOK_NET_PLAYERS; controller++)
		{
			struct player_look_net_entry const *entry = &table->entries[machine][controller];
			struct player_look const *look = player_look_net_table_get(table, machine, controller);

			if (entry->known)
			{
				if (!look || !player_look_valid(look))
					abort();
				check_shown(look);
			}
			else if (look)
			{
				abort();
			}
		}
	}
	if (player_look_net_table_get(table, PLAYER_LOOK_NET_MACHINES, 0) || player_look_net_table_get(table, -1, 0) ||
		player_look_net_table_get(table, 0, PLAYER_LOOK_NET_PLAYERS) || player_look_net_table_get(table, 0, -1))
	{
		abort();
	}
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	player_look_net_table_reset(&host_table);
	player_look_net_table_reset(&joiner_table);
	memset(&rate, 0, sizeof(rate));
	now_ms = 1000;
	taken_this_second = 0;
	second_start = now_ms;
	while (size >= 1 + sizeof(struct player_look_net_message))
	{
		struct player_look_net_message message;
		struct player_look look;
		int machine, controller, present, host = data[0] & 1;

		now_ms += (uint32_t)(data[0] >> 1) * 10;
		if (now_ms - second_start >= EMBLEM_NET_REFILL_MS)
		{
			second_start = now_ms;
			taken_this_second = 0;
		}
		memcpy(&message, data + 1, sizeof(message));
		data += 1 + sizeof(message);
		size -= 1 + sizeof(message);
		if (host)
		{
			if (!emblem_net_rate_take(&rate, now_ms))
				continue;
			if (++taken_this_second > EMBLEM_NET_BURST + 1)
				abort();
			if (player_look_net_decode(&message, &machine, &controller, &present, &look) && present)
				player_look_net_table_set(&host_table, machine, controller, &look);
			check_table(&host_table);
		}
		else if (player_look_net_decode(&message, &machine, &controller, &present, &look))
		{
			if (machine < 0 || machine >= PLAYER_LOOK_NET_MACHINES || controller < 0 || controller >= PLAYER_LOOK_NET_PLAYERS)
				abort();
			if (present)
				player_look_net_table_set(&joiner_table, machine, controller, &look);
			else
				player_look_net_table_clear(&joiner_table, machine, controller);
			check_table(&joiner_table);
		}
	}
	return 0;
}

/* (without libFuzzer too) inputs from a fixed seed, many near a valid message */
int net_fuzz_checks(void)
{
	static uint8_t input[21 * 64];
	uint32_t state = 0x6A09E667u;
	int round;

	for (round = 0; round < 2000; round++)
	{
		int count = 1 + round % 64, i;

		for (i = 0; i < count; i++)
		{
			uint8_t *at = input + 21 * i;
			struct player_look_net_message message;
			struct player_look look;
			int k;

			state = state * 1664525u + 1013904223u;
			at[0] = (uint8_t)(state >> 24);
			for (k = 0; k < 20; k++)
			{
				state = state * 1664525u + 1013904223u;
				at[1 + k] = (uint8_t)(state >> 16);
			}
			if (state & 0x300)
			{
				/* (a good one, often with one field past its limit) */
				player_look_default(&look);
				look.model = (uint8_t)((state >> 9) % PLAYER_LOOK_MODELS);
				look.visor = (uint8_t)((state >> 13) % PLAYER_LOOK_VISORS);
				if (look.model == PLAYER_LOOK_MODEL_H3_SPARTAN || look.model == PLAYER_LOOK_MODEL_H3_ELITE)
					look.parts[(state >> 17) % PLAYER_LOOK_PARTS] = (uint8_t)((state >> 20) % PLAYER_LOOK_PART_INDICES);
				look.catalog = state;
				player_look_net_encode(&message, (int)((state >> 8) & 127), (int)((state >> 4) & 3), (state >> 3) & 1, &look);
				memcpy(at + 1, &message, sizeof(message));
				if (!(state & 7))
					at[1 + (state >> 12) % 20] = (uint8_t)(state >> 20);
			}
		}
		LLVMFuzzerTestOneInput(input, (size_t)count * 21);
	}
	return 0;
}
