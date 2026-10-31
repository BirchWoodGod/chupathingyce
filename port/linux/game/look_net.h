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
/* (a session's lobby: this machine at the main menu in a host's session) the
level chosen, NULL if it is not in one */
char const *look_net_lobby_map(void);
/* the table's changes so far: it stands still while this does */
unsigned long look_net_table_serial(void);
/* the table's look of a machine's player: 0 none known; *own: this machine's */
int look_net_table_look(int machine, int controller, struct player_look *look, int *own);

#endif
