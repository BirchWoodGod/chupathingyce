/*
LOOK_NET.C

Multiplayer looks in the game's own messages (look_net.h; the checks are
player_look_protocol.c's). As emblem_net.c: a joiner names only its own players,
the host takes the machine from the connection and never from the message; a
host's message is taken only from the host and checked the same; each change is
relayed once, at a rate each machine is held to.

Only between this project's builds, and never on the crossplay wire. A build
says it takes looks with a hello (a client_look message with nothing in it): a
released 1.1.1 host drops it as an unknown packet type and is never sent anything
else, and a 1.1.1 joiner, which says no hello, is sent nothing at all. A joiner
sends its look once its host has answered; a host sends a table only to a
machine that said hello.

A look only ever draws (player_looks.h). Whatever a look says, the machine that
receives it uses its own tables, by index, after player_look_sanitize.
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

#include "look_net.h"
#include "player_looks.h"
#include "network_wire.h"

#include <string.h>

boolean network_game_client_send_to_server(struct network_game_client *client, void *message);
void platform_log(char const *format, ...);
unsigned long system_milliseconds(void);
boolean network_game_is_splitscreen_local(void);
int halo_main_menu_loaded(void);

/* (network_messages.c's packet table: the classes of the messages) */
#define LOOK_NET_CLASS_CLIENT 3
#define LOOK_NET_CLASS_SERVER 2
/* (network_client_manager.c's client states) */
#define LOOK_NET_CLIENT_STATE_PREGAME 2
#define LOOK_NET_CLIENT_STATE_INGAME 3
#define LOOK_NET_CLIENT_STATE_POSTGAME 4
/* a machine told at most this many of the table's changes a frame */
#define LOOK_NET_SENDS_A_FRAME 8
/* a hello said again this often, this many times, until the host answers */
#define LOOK_NET_HELLO_MS 4000
#define LOOK_NET_HELLOS 4

typedef char look_net_machines_check[HALO_PORT_MAXIMUM_NETWORK_MACHINES == PLAYER_LOOK_NET_MACHINES ? 1 : -1];

static struct
{
	/* every machine's players' looks (a joiner's: as its host told it) */
	struct player_look_net_table table;
	/* (the host's) a machine said hello, is answered, what it was sent, its rate */
	boolean speaks[PLAYER_LOOK_NET_MACHINES];
	boolean answered[PLAYER_LOOK_NET_MACHINES];
	uint32_t sent[PLAYER_LOOK_NET_MACHINES];
	struct emblem_net_rate rates[PLAYER_LOOK_NET_MACHINES];
	/* (a joiner's) its host answered; its hellos; its host's rate */
	struct player_look_net_host_rate host_rate;
	boolean host_speaks;
	short hellos;
	unsigned long hello_ms;
	/* this machine's players' as last told */
	boolean told[PLAYER_LOOK_NET_PLAYERS];
	struct player_look own[PLAYER_LOOK_NET_PLAYERS];
	boolean in_game;
	boolean said_sent, said_relayed;
} look_net;

static boolean look_net_decode_message(unsigned short *message, short message_size, short expected_type,
	long packet_class, struct player_look_net_message *decoded)
{
	short packet_type = expected_type;
	short packet_version = HALO_PORT_NETWORK_GAME_MESSAGE_VERSION;

	message_size -= sizeof(unsigned short);
	return message_size > 0 &&
		decode_network_game_message(decoded, message + 1, &message_size, &packet_type, &packet_version, packet_class) &&
		packet_type == expected_type;
}

/* (the host's session: its lobby, its game, the scores after it. A joiner that
forgot the table at the scores said hello again to a host that had answered: its
next game had no looks at all) */
static boolean look_net_client_state_playing(short state)
{
	return state == LOOK_NET_CLIENT_STATE_PREGAME || state == LOOK_NET_CLIENT_STATE_INGAME || state == LOOK_NET_CLIENT_STATE_POSTGAME;
}

void look_net_client_handle_message(struct network_game_client *client, unsigned short *message, short message_size)
{
	struct player_look_net_message decoded;
	struct player_look look;
	int machine, controller, present;
	short state = client ? network_game_client_get_state(client, NULL) : NONE;

	/* (only in a game's lobby or the game: a table from before that would
	stay into the next host's session) */
	if (!look_net_client_state_playing(state) || !player_look_net_host_rate_take(&look_net.host_rate, (uint32_t)system_milliseconds()))
	{
		return;
	}
	if (!look_net_decode_message(message, message_size, _message_server_look, LOOK_NET_CLASS_SERVER, &decoded) ||
		!player_look_net_decode(&decoded, &machine, &controller, &present, &look))
	{
		network_event("look net: a host's message that could not be taken");
		return;
	}
	look_net.host_speaks = TRUE;
	if (present ? player_look_net_table_set(&look_net.table, machine, controller, &look) :
		player_look_net_table_clear(&look_net.table, machine, controller))
	{
		platform_log("look net: the host says machine %d player %d: %s model %d visor %d", machine, controller, present ? "wears" : "gone,",
			look.model, look.visor);
	}
}

void look_net_server_handle_message(struct network_game_server *server,
	struct network_game_server_client_machine *machine, unsigned short *message, short message_size)
{
	struct player_look_net_message decoded;
	struct player_look look;
	int named_machine, controller, present;
	long machine_index = NONE;

	/* (the sender's machine as this host has it: the message's is not taken) */
	network_game_server_get_client_machine(server, machine, &machine_index);
	if (!VALID_INDEX(machine_index, PLAYER_LOOK_NET_MACHINES) ||
		!emblem_net_rate_take(&look_net.rates[machine_index], (uint32_t)system_milliseconds()))
	{
		return;
	}
	if (!look_net_decode_message(message, message_size, _message_client_look, LOOK_NET_CLASS_CLIENT, &decoded) ||
		!player_look_net_decode(&decoded, &named_machine, &controller, &present, &look))
	{
		network_event("look net: a joiner's message that could not be taken");
		return;
	}
	/* (a hello) */
	if (!present)
	{
		if (!look_net.speaks[machine_index])
			platform_log("look net: machine %ld takes looks", machine_index);
		look_net.speaks[machine_index] = TRUE;
		return;
	}
	if (look_net.speaks[machine_index] && player_look_net_table_set(&look_net.table, (int)machine_index, controller, &look))
		platform_log("look net: machine %ld player %d: model %d visor %d", machine_index, controller, look.model, look.visor);
}

int look_net_player(long player_index, struct player_look *look)
{
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	struct player_look const *known = player ?
		player_look_net_table_get(&look_net.table, player->network_player_data.machine_index, player->network_player_data.controller_index) : NULL;

	if (!known)
		return 0;
	*look = *known;
	return 1;
}

char const *look_net_lobby_map(void)
{
	struct network_game_client *client;
	struct network_game_server *server;
	struct network_game *game;

	if (!look_net.in_game || !halo_main_menu_loaded())
		return NULL;
	client = global_network_game_client_get();
	server = global_network_game_server_get();
	game = server ? network_game_server_get_game(server) : client ? network_game_client_get_game(client) : NULL;
	return game ? game->map.name : NULL;
}

unsigned long look_net_table_serial(void)
{
	return look_net.table.serial;
}

int look_net_table_look(int machine, int controller, struct player_look *look, int *own)
{
	struct network_game_client *client = global_network_game_client_get();
	struct player_look const *known = player_look_net_table_get(&look_net.table, machine, controller);

	if (!known)
		return 0;
	*look = *known;
	*own = client && network_game_client_get_machine_index(client) == machine;
	return 1;
}

/* this machine's players' looks told (a host's kept at once) */
static void look_net_own_players(struct network_game_client *client, struct network_game_server *server,
	struct network_game *game, int own_machine)
{
	long index;

	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		struct network_player *player = &game->players[index];
		struct player_look look;
		int controller = player->controller_index;

		if (!network_player_is_valid(player) || player->machine_index != own_machine ||
			!VALID_INDEX(controller, PLAYER_LOOK_NET_PLAYERS))
		{
			continue;
		}
		player_looks_local((short)controller, &look);
		if (look_net.told[controller] && !csmemcmp(&look_net.own[controller], &look, sizeof(look)))
			continue;
		if (server)
		{
			player_look_net_table_set(&look_net.table, own_machine, controller, &look);
		}
		else if (client)
		{
			struct player_look_net_message outgoing;
			void *encoded;

			player_look_net_encode(&outgoing, 0, controller, TRUE, &look);
			encoded = create_network_game_message(_message_client_look, &outgoing, sizeof(outgoing));
			if (!look_net.said_sent)
			{
				/* (the crossplay test's: never in a crossplay wire's log) */
				look_net.said_sent = TRUE;
				platform_log("look net: this machine's look sent to its host");
			}
			if (!encoded || !network_game_client_send_to_server(client, encoded))
			{
				network_event("look net: a player's look could not be sent to the host");
				continue;
			}
		}
		look_net.told[controller] = TRUE;
		look_net.own[controller] = look;
	}
}

/* (a joiner) "this build takes looks" said to the host, a few times */
static void look_net_hello(struct network_game_client *client)
{
	unsigned long now = system_milliseconds();

	if (look_net.host_speaks || look_net.hellos >= LOOK_NET_HELLOS || (look_net.hellos && now - look_net.hello_ms < LOOK_NET_HELLO_MS))
		return;
	{
		struct player_look_net_message outgoing;
		void *encoded;

		player_look_net_encode(&outgoing, 0, 0, FALSE, NULL);
		encoded = create_network_game_message(_message_client_look, &outgoing, sizeof(outgoing));
		if (encoded)
			network_game_client_send_to_server(client, encoded);
	}
	look_net.hellos++;
	look_net.hello_ms = now;
}

/* (the host) machines gone forgotten, hellos answered, the table's changes sent on */
static void look_net_host_update(struct network_game *game, int own_machine)
{
	boolean present[PLAYER_LOOK_NET_MACHINES];
	long index;
	int machine;

	csmemset(present, 0, sizeof(present));
	for (index = 0; index < HALO_PORT_MAXIMUM_NETWORK_PLAYERS; index++)
	{
		struct network_player *player = &game->players[index];

		if (network_player_is_valid(player) && VALID_INDEX(player->machine_index, PLAYER_LOOK_NET_MACHINES))
			present[(int)player->machine_index] = TRUE;
	}
	for (machine = 0; machine < PLAYER_LOOK_NET_MACHINES; machine++)
	{
		int sends;

		if (!present[machine])
		{
			player_look_net_table_clear_machine(&look_net.table, machine);
			look_net.sent[machine] = 0;
			/* (its rate stays: a machine with no valid player is not gone,
			and a new one's tokens come back with time) */
			look_net.speaks[machine] = look_net.answered[machine] = FALSE;
			continue;
		}
		if (machine == own_machine || !look_net.speaks[machine])
			continue;
		/* (the answer: a removal of nothing, which a joiner's own table does
		not hold) */
		if (!look_net.answered[machine])
		{
			struct player_look_net_message outgoing;
			void *encoded;

			player_look_net_encode(&outgoing, machine, 0, FALSE, NULL);
			encoded = create_network_game_message(_message_server_look, &outgoing, sizeof(outgoing));
			if (!encoded || !network_game_server_port_send_to_machine(machine, encoded))
				continue;
			look_net.answered[machine] = TRUE;
		}
		/* (oldest first: what a machine has been sent is one serial) */
		for (sends = 0; sends < LOOK_NET_SENDS_A_FRAME && look_net.sent[machine] < look_net.table.serial; sends++)
		{
			struct player_look_net_entry const *next = NULL;
			struct player_look_net_message outgoing;
			int from, controller, next_from = 0, next_controller = 0;
			void *encoded;

			for (from = 0; from < PLAYER_LOOK_NET_MACHINES; from++)
			{
				for (controller = 0; controller < PLAYER_LOOK_NET_PLAYERS; controller++)
				{
					struct player_look_net_entry const *entry = &look_net.table.entries[from][controller];

					if (entry->serial > look_net.sent[machine] && (!next || entry->serial < next->serial))
					{
						next = entry;
						next_from = from;
						next_controller = controller;
					}
				}
			}
			if (!next)
			{
				look_net.sent[machine] = look_net.table.serial;
				break;
			}
			player_look_net_encode(&outgoing, next_from, next_controller, next->known, &next->look);
			encoded = create_network_game_message(_message_server_look, &outgoing, sizeof(outgoing));
			if (!look_net.said_relayed)
			{
				look_net.said_relayed = TRUE;
				platform_log("look net: a look relayed to a joiner");
			}
			if (!encoded || !network_game_server_port_send_to_machine(machine, encoded))
			{
				network_event("look net: a look to machine #%d could not be sent", machine);
				break;
			}
			look_net.sent[machine] = next->serial;
		}
	}
}

void look_net_update(void)
{
	struct network_game_client *client = global_network_game_client_get();
	struct network_game_server *server = global_network_game_server_get();
	short state = client ? network_game_client_get_state(client, NULL) : NONE;
	struct network_game *game = NULL;
	boolean playing = !network_game_is_splitscreen_local() && !network_wire_crossplay() &&
		(server != NULL || look_net_client_state_playing(state));
	int own_machine;

	if (playing)
		playing = (game = server ? network_game_server_get_game(server) : network_game_client_get_game(client)) != NULL;
	if (!playing)
	{
		/* (all of it, whatever came before the game: the next host's session
		starts empty) */
		if (look_net.in_game || look_net.host_speaks || look_net.table.serial)
			csmemset(&look_net, 0, sizeof(look_net));
		return;
	}
	look_net.in_game = TRUE;
	own_machine = client ? network_game_client_get_machine_index(client) : NONE;
#ifndef HALO_DEDICATED_SERVER
	if (!server && client)
		look_net_hello(client);
	if (VALID_INDEX(own_machine, PLAYER_LOOK_NET_MACHINES) && (server || look_net.host_speaks))
		look_net_own_players(client, server, game, own_machine);
#endif
	if (server)
		look_net_host_update(game, own_machine);
}
