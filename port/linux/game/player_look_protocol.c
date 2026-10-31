/*
PLAYER_LOOK_PROTOCOL.C

See player_look_protocol.h.
*/

#include "player_look_protocol.h"

#include <string.h>

void player_look_default(struct player_look *look)
{
	memset(look, 0, sizeof(*look));
}

static int look_model_has_armour(int model)
{
	return model == PLAYER_LOOK_MODEL_H3_SPARTAN || model == PLAYER_LOOK_MODEL_H3_ELITE;
}

int player_look_valid(struct player_look const *look)
{
	int i;

	if (look->model >= PLAYER_LOOK_MODELS || look->visor >= PLAYER_LOOK_VISORS || look->secondary >= PLAYER_LOOK_SECONDARIES)
		return 0;
	for (i = 0; i < PLAYER_LOOK_PARTS; i++)
	{
		if (look->parts[i] >= PLAYER_LOOK_PART_INDICES || (look->parts[i] && !look_model_has_armour(look->model)))
			return 0;
	}
	return 1;
}

void player_look_net_encode(struct player_look_net_message *message, int machine, int controller, int present,
	struct player_look const *look)
{
	memset(message, 0, sizeof(*message));
	message->version = PLAYER_LOOK_NET_VERSION;
	message->machine = (uint8_t)machine;
	message->controller = (uint8_t)controller;
	message->present = (uint8_t)(present != 0);
	if (present && look)
	{
		message->model = look->model;
		message->visor = look->visor;
		message->secondary = look->secondary;
		memcpy(message->parts, look->parts, PLAYER_LOOK_PARTS);
		message->catalog[0] = (uint8_t)look->catalog;
		message->catalog[1] = (uint8_t)(look->catalog >> 8);
		message->catalog[2] = (uint8_t)(look->catalog >> 16);
		message->catalog[3] = (uint8_t)(look->catalog >> 24);
	}
}

int player_look_net_decode(struct player_look_net_message const *message, int *machine, int *controller, int *present,
	struct player_look *look)
{
	if (message->version != PLAYER_LOOK_NET_VERSION || message->machine >= PLAYER_LOOK_NET_MACHINES ||
		message->controller >= PLAYER_LOOK_NET_PLAYERS || message->present > 1 || message->reserved)
	{
		return 0;
	}
	memset(look, 0, sizeof(*look));
	if (message->present)
	{
		look->model = message->model;
		look->visor = message->visor;
		look->secondary = message->secondary;
		memcpy(look->parts, message->parts, PLAYER_LOOK_PARTS);
		look->catalog = (uint32_t)message->catalog[0] | ((uint32_t)message->catalog[1] << 8) |
			((uint32_t)message->catalog[2] << 16) | ((uint32_t)message->catalog[3] << 24);
		if (!player_look_valid(look))
			return 0;
	}
	else
	{
		static uint8_t const zeros[PLAYER_LOOK_PARTS + 4];
		uint8_t rest[PLAYER_LOOK_PARTS + 4];

		memcpy(rest, message->parts, PLAYER_LOOK_PARTS);
		memcpy(rest + PLAYER_LOOK_PARTS, message->catalog, 4);
		if (message->model || message->visor || message->secondary || memcmp(rest, zeros, sizeof(rest)))
			return 0;
	}
	*machine = message->machine;
	*controller = message->controller;
	*present = message->present;
	return 1;
}

int player_look_net_host_rate_take(struct player_look_net_host_rate *rate, uint32_t now_ms)
{
	if (!rate->started || now_ms - rate->window_ms >= 1000)
	{
		rate->started = 1;
		rate->window_ms = now_ms;
		rate->count = 0;
	}
	if (rate->count >= PLAYER_LOOK_NET_HOST_MESSAGES)
		return 0;
	rate->count++;
	return 1;
}

void player_look_net_table_reset(struct player_look_net_table *table)
{
	memset(table, 0, sizeof(*table));
}

static int player_look_net_in_range(int machine, int controller)
{
	return machine >= 0 && machine < PLAYER_LOOK_NET_MACHINES && controller >= 0 && controller < PLAYER_LOOK_NET_PLAYERS;
}

int player_look_net_table_set(struct player_look_net_table *table, int machine, int controller, struct player_look const *look)
{
	struct player_look_net_entry *entry;

	if (!player_look_net_in_range(machine, controller) || !player_look_valid(look))
		return 0;
	entry = &table->entries[machine][controller];
	if (entry->known && !memcmp(&entry->look, look, sizeof(*look)))
		return 0;
	entry->known = 1;
	entry->look = *look;
	entry->serial = ++table->serial;
	return 1;
}

int player_look_net_table_clear(struct player_look_net_table *table, int machine, int controller)
{
	struct player_look_net_entry *entry;

	if (!player_look_net_in_range(machine, controller))
		return 0;
	entry = &table->entries[machine][controller];
	if (!entry->known)
		return 0;
	entry->known = 0;
	memset(&entry->look, 0, sizeof(entry->look));
	entry->serial = ++table->serial;
	return 1;
}

int player_look_net_table_clear_machine(struct player_look_net_table *table, int machine)
{
	int controller, cleared = 0;

	for (controller = 0; controller < PLAYER_LOOK_NET_PLAYERS; controller++)
		cleared |= player_look_net_table_clear(table, machine, controller);
	return cleared;
}

struct player_look const *player_look_net_table_get(struct player_look_net_table const *table, int machine, int controller)
{
	if (!player_look_net_in_range(machine, controller) || !table->entries[machine][controller].known)
		return 0;
	return &table->entries[machine][controller].look;
}

void player_look_sanitize(struct player_look *look, uint32_t catalog, int has_halo2, int has_halo3_spartan, int has_halo3_elite,
	uint8_t const *part_counts)
{
	int i;

	if (!player_look_valid(look))
		player_look_default(look);
	/* (a model this machine has no files for: the same species', else the
	stock Spartan) */
	if (look->model == PLAYER_LOOK_MODEL_H3_ELITE && !has_halo3_elite)
		look->model = PLAYER_LOOK_MODEL_H2_ELITE;
	if (look->model == PLAYER_LOOK_MODEL_H3_SPARTAN && !has_halo3_spartan)
		look->model = has_halo2 ? PLAYER_LOOK_MODEL_H2_SPARTAN : PLAYER_LOOK_MODEL_H1_SPARTAN;
	if (look->model == PLAYER_LOOK_MODEL_H2_ELITE && !has_halo2)
		look->model = PLAYER_LOOK_MODEL_H1_SPARTAN;
	if (look->model == PLAYER_LOOK_MODEL_H2_SPARTAN && !has_halo2)
		look->model = PLAYER_LOOK_MODEL_H1_SPARTAN;
	if (look->model != PLAYER_LOOK_MODEL_H3_SPARTAN && look->model != PLAYER_LOOK_MODEL_H3_ELITE)
		memset(look->parts, 0, sizeof(look->parts));
	/* (another catalog: its indices mean nothing here) */
	if (look->catalog != catalog || !part_counts)
		memset(look->parts, 0, sizeof(look->parts));
	else
	{
		for (i = 0; i < PLAYER_LOOK_PARTS; i++)
		{
			if (look->parts[i] > part_counts[i])
				look->parts[i] = 0;
		}
	}
	look->catalog = catalog;
}
