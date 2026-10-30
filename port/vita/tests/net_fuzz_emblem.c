/*
NET_FUZZ_EMBLEM.C

A fuzz target for Halo 2 emblems' messages (port/linux/game/h2_emblem_protocol.c):
what another machine's emblem messages carry, as the host and a joiner take
them. The handlers themselves (emblem_net.c) only pass decoded bytes here.

An input is a list of 14-byte messages, each after a byte that says who took
it: bit 0 a host (else a joiner), bits 1-7 the milliseconds since the last
one in tens. Checked after every message: whatever came in, nothing out of
range is in the table, every emblem in it is valid, its flags only what is
kept; a host never takes a removal or more than its rate lets through.
Built as the other targets are, by run_net_fuzz_test.sh.
*/

#include "../../linux/game/h2_emblem_protocol.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct emblem_net_table host_table, joiner_table;
static struct emblem_net_rate rate;
static uint32_t now_ms;
static uint32_t taken_this_second, second_start;

static void check_table(struct emblem_net_table const *table)
{
	int machine, controller;

	for (machine = 0; machine < EMBLEM_NET_MACHINES; machine++)
	{
		for (controller = 0; controller < EMBLEM_NET_PLAYERS; controller++)
		{
			struct emblem_net_entry const *entry = &table->entries[machine][controller];
			struct h2_emblem const *emblem = emblem_net_table_get(table, machine, controller);

			if (entry->known)
			{
				if (!emblem || !h2_emblem_valid(emblem) || (emblem->flags & ~H2_EMBLEM_FLAGS_KEPT) ||
					emblem->model >= H2_EMBLEM_MODELS)
					abort();
			}
			else if (emblem)
			{
				abort();
			}
		}
	}
	if (emblem_net_table_get(table, EMBLEM_NET_MACHINES, 0) || emblem_net_table_get(table, -1, 0) ||
		emblem_net_table_get(table, 0, EMBLEM_NET_PLAYERS) || emblem_net_table_get(table, 0, -1))
	{
		abort();
	}
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	emblem_net_table_reset(&host_table);
	emblem_net_table_reset(&joiner_table);
	memset(&rate, 0, sizeof(rate));
	now_ms = 1000;
	taken_this_second = 0;
	second_start = now_ms;
	while (size >= 1 + sizeof(struct emblem_net_message))
	{
		struct emblem_net_message message;
		struct h2_emblem emblem;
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
			/* (a burst, then one a second, and what a second's boundary lets
			through at most) */
			if (++taken_this_second > EMBLEM_NET_BURST + 1)
				abort();
			if (emblem_net_decode(&message, &machine, &controller, &present, &emblem) && present)
				emblem_net_table_set(&host_table, machine, controller, &emblem);
			check_table(&host_table);
		}
		else if (emblem_net_decode(&message, &machine, &controller, &present, &emblem))
		{
			if (machine < 0 || machine >= EMBLEM_NET_MACHINES || controller < 0 || controller >= EMBLEM_NET_PLAYERS)
				abort();
			if (present)
				emblem_net_table_set(&joiner_table, machine, controller, &emblem);
			else
				emblem_net_table_clear(&joiner_table, machine, controller);
			check_table(&joiner_table);
		}
	}
	return 0;
}

/* (without libFuzzer too) inputs from a fixed seed, many near a valid message */
int net_fuzz_checks(void)
{
	static uint8_t input[15 * 64];
	uint32_t state = 0x6A09E667u;
	int round;

	for (round = 0; round < 20000; round++)
	{
		int count = 1 + round % 64, i;

		for (i = 0; i < count; i++)
		{
			uint8_t *at = input + 15 * i;
			struct emblem_net_message message;
			struct h2_emblem emblem;
			int k;

			state = state * 1664525u + 1013904223u;
			at[0] = (uint8_t)(state >> 24);
			for (k = 0; k < 14; k++)
			{
				state = state * 1664525u + 1013904223u;
				at[1 + k] = (uint8_t)(state >> 16);
			}
			if (state & 0x300)
			{
				/* (a good one, often with one field past its limit) */
				h2_emblem_from_seed(state, &emblem);
				emblem_net_encode(&message, (int)((state >> 8) & 127), (int)((state >> 4) & 3), (state >> 3) & 1, &emblem);
				memcpy(at + 1, &message, sizeof(message));
				if (!(state & 7))
					at[1 + (state >> 12) % 14] = (uint8_t)(state >> 20);
			}
		}
		LLVMFuzzerTestOneInput(input, (size_t)(15 * count));
	}
	return 0;
}
