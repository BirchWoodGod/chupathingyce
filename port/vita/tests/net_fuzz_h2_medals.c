/*
NET_FUZZ_H2_MEDALS.C

A fuzz target for a Halo 2 level's medal records' messages
(port/linux/game/h2_medals_protocol.c): the host's entries as a joiner
takes them. The handler itself (h2_medals.c h2_medals_network_handle) only
passes the entries here, after the distributed netcode's size check, and
only from the host.

An input is a list of 52-byte entries, each after a byte that says the
milliseconds since the last one in tens. Checked after every entry:
whatever came in, every record the table knows is of a player in range,
nothing is known of a player no entry named, a decoded entry's record is
what the entry carried, and the rate lets no more than its burst and
refill through. Built as the other targets are, by run_net_fuzz_test.sh.
*/

#include "../../linux/game/h2_medals_protocol.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct h2_medals_table table;
static uint8_t named[H2_MEDALS_PLAYERS];
static uint32_t now_ms;
static uint32_t taken_this_window, window_start;

static void check_table(void)
{
	int player;

	for (player = 0; player < H2_MEDALS_PLAYERS; player++)
	{
		struct h2_medal_record const *record = h2_medals_table_get(&table, player);

		if (table.known[player] != (record != 0))
			abort();
		if (record && !named[player])
			abort();
	}
	if (h2_medals_table_get(&table, H2_MEDALS_PLAYERS) || h2_medals_table_get(&table, -1) ||
		h2_medals_table_get(&table, 0x7FFFFFFF))
	{
		abort();
	}
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	h2_medals_table_reset(&table);
	memset(named, 0, sizeof(named));
	now_ms = 1000;
	taken_this_window = 0;
	window_start = now_ms;
	while (size >= 1 + sizeof(struct h2_medals_net_entry))
	{
		struct h2_medals_net_entry entry;
		struct h2_medal_record record;
		int player, decodes, taken;

		now_ms += (uint32_t)data[0] * 10;
		if (now_ms - window_start >= H2_MEDALS_REFILL_MS * H2_MEDALS_BURST)
		{
			window_start = now_ms;
			taken_this_window = 0;
		}
		memcpy(&entry, data + 1, sizeof(entry));
		data += 1 + sizeof(entry);
		size -= 1 + sizeof(entry);
		decodes = h2_medals_net_decode(&entry, &player, &record);
		if (decodes && (player < 0 || player >= H2_MEDALS_PLAYERS))
			abort();
		if (decodes)
			named[player] = 1;
		taken = h2_medals_table_take(&table, &entry, now_ms);
		if (taken && !decodes)
			abort();
		if (taken)
		{
			/* (a burst, then one each refill, and what a window's boundary
			lets through at most) */
			if (++taken_this_window > 2 * H2_MEDALS_BURST + 1)
				abort();
			if (memcmp(h2_medals_table_get(&table, player), &record, sizeof(record)))
				abort();
		}
		check_table();
	}
	return 0;
}

/* (without libFuzzer too) inputs from a fixed seed, many near a valid entry */
int net_fuzz_checks(void)
{
	static uint8_t input[(1 + sizeof(struct h2_medals_net_entry)) * 64];
	uint32_t state = 0x6A09E667u;
	int round;

	for (round = 0; round < 20000; round++)
	{
		int count = 1 + round % 64, i;

		for (i = 0; i < count; i++)
		{
			uint8_t *at = input + (1 + sizeof(struct h2_medals_net_entry)) * i;
			int k;

			state = state * 1664525u + 1013904223u;
			at[0] = (uint8_t)(state >> 24);
			for (k = 0; k < (int)sizeof(struct h2_medals_net_entry); k++)
			{
				state = state * 1664525u + 1013904223u;
				at[1 + k] = (uint8_t)(state >> 16);
			}
			if (state & 0x300)
			{
				/* (a good one, often with one field past its limit) */
				struct h2_medals_net_entry entry;
				struct h2_medal_record record;

				memset(&record, 0, sizeof(record));
				for (k = 0; k < H2_MEDAL_COUNT; k++)
				{
					state = state * 1664525u + 1013904223u;
					record.counts[k] = (uint8_t)(state >> 20);
				}
				record.best_spree = (uint16_t)(state >> 8);
				record.life_ticks = state;
				record.type_counts[0] = (uint16_t)(state >> 4);
				record.type_counts[1] = (uint16_t)(state >> 14);
				h2_medals_net_encode(&entry, (int)((state >> 8) & 127), &record);
				memcpy(at + 1, &entry, sizeof(entry));
				if (!(state & 7))
					at[1 + (state >> 12) % sizeof(entry)] = (uint8_t)(state >> 20);
			}
		}
		LLVMFuzzerTestOneInput(input, (1 + sizeof(struct h2_medals_net_entry)) * (size_t)count);
	}
	/* a seed for the fuzzer, and the plain cases */
	{
		struct h2_medals_net_entry entry;
		struct h2_medal_record record;
		uint8_t seed[1 + sizeof(entry)];

		memset(&record, 0, sizeof(record));
		record.counts[H2_MEDAL_MULTIPLE_KILL_2] = 3;
		record.counts[H2_MEDAL_5_KILLS_IN_A_ROW] = 1;
		record.best_spree = 7;
		record.life_ticks = 1800;
		record.type_counts[0] = 2;
		record.type_counts[1] = 1;
		h2_medals_net_encode(&entry, 2, &record);
		seed[0] = 5;
		memcpy(seed + 1, &entry, sizeof(entry));
		LLVMFuzzerTestOneInput(seed, sizeof(seed));
		if (!h2_medals_table_get(&table, 2) || h2_medals_table_get(&table, 2)->type_counts[0] != 2 ||
			h2_medals_table_get(&table, 2)->type_counts[1] != 1)
		{
			return 1;
		}
		entry.player = 200;
		memcpy(seed + 1, &entry, sizeof(entry));
		LLVMFuzzerTestOneInput(seed, sizeof(seed));
		if (h2_medals_table_get(&table, 2) || h2_medals_table_get(&table, 200 % H2_MEDALS_PLAYERS))
			return 1;
		entry.player = 2;
		entry.version = 7;
		memcpy(seed + 1, &entry, sizeof(entry));
		LLVMFuzzerTestOneInput(seed, sizeof(seed));
		if (h2_medals_table_get(&table, 2))
			return 1;
	}
	return 0;
}
