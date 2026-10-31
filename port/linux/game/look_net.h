/*
LOOK_NET.H

Multiplayer looks between this project's builds (player_look_protocol.h says
what is sent and how it is checked).
*/

#ifndef HALO_LOOK_NET_H
#define HALO_LOOK_NET_H

#include "player_look_protocol.h"

struct network_game_client;
struct network_game_server;
struct network_game_server_client_machine;

void look_net_client_handle_message(struct network_game_client *client, unsigned short *message, short message_size);
void look_net_server_handle_message(struct network_game_server *server,
	struct network_game_server_client_machine *machine, unsigned short *message, short message_size);
/* (each frame) this machine's players' sent when they change, a host's table
sent on */
void look_net_update(void);
/* a game player's look as this machine can show it: FALSE none known */
int look_net_player(long player_index, struct player_look *look);

#endif
