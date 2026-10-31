/*
EMBLEM_NET.C

Halo 2 emblems in the game's own messages (emblem_net.h; the checks are
h2_emblem_protocol.c's). A joiner names only its own players: the host takes
the machine from the connection, never from the message. A host's message
is taken only from the host (network_client_message_handler.c) and checked
the same, so a bad host can name nothing out of range. The host relays a
change once, at a rate each machine is held to, so one joiner cannot make it
flood the others.
*/

#include "cseries.h"
#include "networking/network_messages.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_game_protocol.h"
#include "networking/network_client_manager.h"
#include "networking/network_server_manager.h"
#include "networking/network_server_manager_internal.h"
#include "game/players.h"
#include "halo_port_limits.h"

#include "emblem_net.h"
#include "h2_emblem.h"
#include "network_wire.h"

#include <string.h>

boolean network_game_client_send_to_server(struct network_game_client *client, void *message);
void platform_log(char const *format, ...);
unsigned long system_milliseconds(void);
boolean network_game_is_splitscreen_local(void);

/* (network_messages.c's packet table: the classes of the messages) */
#define EMBLEM_NET_CLASS_CLIENT 3
#define EMBLEM_NET_CLASS_SERVER 2
/* (network_client_manager.c's client states) */
#define EMBLEM_NET_CLIENT_STATE_PREGAME 2
#define EMBLEM_NET_CLIENT_STATE_INGAME 3
/* a machine told at most this many of the table's changes a frame */
#define EMBLEM_NET_SENDS_A_FRAME 8

typedef char emblem_net_machines_check[HALO_PORT_MAXIMUM_NETWORK_MACHINES == EMBLEM_NET_MACHINES ? 1 : -1];

static struct
{
	/* every machine's players' emblems (a joiner's: as its host told it) */
	struct emblem_net_table table;
	/* (the host's) each machine's table sent up to this serial, and its rate */
	uint32_t sent[EMBLEM_NET_MACHINES];
	struct emblem_net_rate rates[EMBLEM_NET_MACHINES];
	/* this machine's players' as last told */
	boolean told[EMBLEM_NET_PLAYERS];
	struct h2_emblem own[EMBLEM_NET_PLAYERS];
	boolean in_game;
	boolean said_sent, said_relayed;
} emblem_net;

boolean custom_edition_maps_h2_level(char const *level_name);

static boolean emblem_net_decode_message(unsigned short *message, short message_size, short expected_type,
	long packet_class, struct emblem_net_message *decoded)
{
	short packet_type = expected_type;
	short packet_version = HALO_PORT_NETWORK_GAME_MESSAGE_VERSION;

	message_size -= sizeof(unsigned short);
	return message_size > 0 &&
		decode_network_game_message(decoded, message + 1, &message_size, &packet_type, &packet_version, packet_class) &&
		packet_type == expected_type;
}

void emblem_net_client_handle_message(struct network_game_client *client, unsigned short *message, short message_size)
{
	struct emblem_net_message decoded;
	struct h2_emblem emblem;
	int machine, controller, present;

	(void)client;
	if (!emblem_net_decode_message(message, message_size, _message_server_emblem, EMBLEM_NET_CLASS_SERVER, &decoded) ||
		!emblem_net_decode(&decoded, &machine, &controller, &present, &emblem))
	{
		network_event("emblem net: a host's message that could not be taken");
		return;
	}
	if (present ? emblem_net_table_set(&emblem_net.table, machine, controller, &emblem) :
		emblem_net_table_clear(&emblem_net.table, machine, controller))
	{
		platform_log("emblem net: the host says machine %d player %d: %s foreground %d background %d flags %d colours %d %d %d %d", machine,
			controller, present ? "has" : "gone,", emblem.foreground, emblem.background, emblem.flags, emblem.colors[0],
			emblem.colors[1], emblem.colors[2], emblem.colors[3]);
	}
}

void emblem_net_server_handle_message(struct network_game_server *server,
	struct network_game_server_client_machine *machine, unsigned short *message, short message_size)
{
	struct emblem_net_message decoded;
	struct h2_emblem emblem;
	int named_machine, controller, present;
	long machine_index = NONE;

	/* (the sender's machine as this host has it: the message's is not taken) */
	network_game_server_get_client_machine(server, machine, &machine_index);
	if (!VALID_INDEX(machine_index, EMBLEM_NET_MACHINES) ||
		!emblem_net_rate_take(&emblem_net.rates[machine_index], (uint32_t)system_milliseconds()))
	{
		return;
	}
	if (!emblem_net_decode_message(message, message_size, _message_client_emblem, EMBLEM_NET_CLASS_CLIENT, &decoded) ||
		!emblem_net_decode(&decoded, &named_machine, &controller, &present, &emblem) || !present)
	{
		network_event("emblem net: a joiner's message that could not be taken");
		return;
	}
	if (emblem_net_table_set(&emblem_net.table, (int)machine_index, controller, &emblem))
	{
		platform_log("emblem net: machine %ld player %d: foreground %d background %d flags %d colours %d %d %d %d", machine_index, controller,
			emblem.foreground, emblem.background, emblem.flags, emblem.colors[0], emblem.colors[1], emblem.colors[2], emblem.colors[3]);
	}
}

struct h2_emblem const *emblem_net_player(int machine, int controller)
{
	return emblem_net_table_get(&emblem_net.table, machine, controller);
}

/* this machine's players' emblems told (a host's kept at once) */
static void emblem_net_own_players(struct network_game_client *client, struct network_game_server *server,
	struct network_game *game, int own_machine)
{
	long index;

	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		struct network_player *player = &game->players[index];
		struct h2_emblem emblem;
		int controller = player->controller_index;
		short local;

		if (!network_player_is_valid(player) || player->machine_index != own_machine ||
			!VALID_INDEX(controller, EMBLEM_NET_PLAYERS))
		{
			continue;
		}
		/* (a player of this machine: its first local player's profile,
		its others' in their order) */
		local = (short)controller;
		h2_emblem_local(local, &emblem);
		if (emblem_net.told[controller] && !csmemcmp(&emblem_net.own[controller], &emblem, sizeof(emblem)))
			continue;
		if (server)
		{
			emblem_net_table_set(&emblem_net.table, own_machine, controller, &emblem);
		}
		else if (client)
		{
			struct emblem_net_message outgoing;
			void *encoded;

			emblem_net_encode(&outgoing, 0, controller, TRUE, &emblem);
			encoded = create_network_game_message(_message_client_emblem, &outgoing, sizeof(outgoing));
			if (!emblem_net.said_sent)
			{
				/* (the crossplay test's: never in a crossplay wire's log) */
				emblem_net.said_sent = TRUE;
				platform_log("emblem net: this machine's emblem sent to its host");
			}
			if (!encoded || !network_game_client_send_to_server(client, encoded))
			{
				network_event("emblem net: a player's emblem could not be sent to the host");
				continue;
			}
		}
		emblem_net.told[controller] = TRUE;
		emblem_net.own[controller] = emblem;
	}
}

/* (the host) machines gone forgotten, the table's changes sent on */
static void emblem_net_host_update(struct network_game *game, int own_machine)
{
	boolean present[EMBLEM_NET_MACHINES];
	long index;
	int machine;

	csmemset(present, 0, sizeof(present));
	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		struct network_player *player = &game->players[index];

		if (network_player_is_valid(player) && VALID_INDEX(player->machine_index, EMBLEM_NET_MACHINES))
			present[(int)player->machine_index] = TRUE;
	}
	for (machine = 0; machine < EMBLEM_NET_MACHINES; machine++)
	{
		int sends;

		if (!present[machine])
		{
			emblem_net_table_clear_machine(&emblem_net.table, machine);
			emblem_net.sent[machine] = 0;
			csmemset(&emblem_net.rates[machine], 0, sizeof(emblem_net.rates[machine]));
			continue;
		}
		if (machine == own_machine)
			continue;
		/* (oldest first: what a machine has been sent is one serial) */
		for (sends = 0; sends < EMBLEM_NET_SENDS_A_FRAME && emblem_net.sent[machine] < emblem_net.table.serial; sends++)
		{
			struct emblem_net_entry const *next = NULL;
			struct emblem_net_message outgoing;
			int from, controller, next_from = 0, next_controller = 0;
			void *encoded;

			for (from = 0; from < EMBLEM_NET_MACHINES; from++)
			{
				for (controller = 0; controller < EMBLEM_NET_PLAYERS; controller++)
				{
					struct emblem_net_entry const *entry = &emblem_net.table.entries[from][controller];

					if (entry->serial > emblem_net.sent[machine] && (!next || entry->serial < next->serial))
					{
						next = entry;
						next_from = from;
						next_controller = controller;
					}
				}
			}
			if (!next)
			{
				emblem_net.sent[machine] = emblem_net.table.serial;
				break;
			}
			emblem_net_encode(&outgoing, next_from, next_controller, next->known, &next->emblem);
			encoded = create_network_game_message(_message_server_emblem, &outgoing, sizeof(outgoing));
			if (!emblem_net.said_relayed)
			{
				emblem_net.said_relayed = TRUE;
				platform_log("emblem net: an emblem relayed to a joiner");
			}
			if (!encoded || !network_game_server_port_send_to_machine(machine, encoded))
			{
				network_event("emblem net: an emblem to machine #%d could not be sent", machine);
				break;
			}
			emblem_net.sent[machine] = next->serial;
		}
	}
}

void emblem_net_update(void)
{
	struct network_game_client *client = global_network_game_client_get();
	struct network_game_server *server = global_network_game_server_get();
	short state = client ? network_game_client_get_state(client, NULL) : NONE;
	struct network_game *game;
	boolean playing = !network_game_is_splitscreen_local() && !network_wire_crossplay() &&
		(server != NULL || state == EMBLEM_NET_CLIENT_STATE_PREGAME || state == EMBLEM_NET_CLIENT_STATE_INGAME);
	int own_machine;

	if (playing)
		playing = (game = server ? network_game_server_get_game(server) : network_game_client_get_game(client)) != NULL;
	/* (a Halo 2 level's game alone: only this project's builds with Halo 2 join
	one, so a released 1.1.1 on the same wire - run_netns_online_test.sh code,
	HALO_TEST_JOINER_BUILD - is never sent these) */
	if (playing)
		playing = custom_edition_maps_h2_level(game->map.name);
	if (!playing)
	{
		if (emblem_net.in_game)
			csmemset(&emblem_net, 0, sizeof(emblem_net));
		return;
	}
	emblem_net.in_game = TRUE;
	own_machine = client ? network_game_client_get_machine_index(client) : NONE;
#ifndef HALO_DEDICATED_SERVER
	if (VALID_INDEX(own_machine, EMBLEM_NET_MACHINES) && h2_emblem_ready())
		emblem_net_own_players(client, server, game, own_machine);
#endif
	if (server)
		emblem_net_host_update(game, own_machine);
}
