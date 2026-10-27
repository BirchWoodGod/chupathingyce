/*
NETWORK_GAME_PROTOCOL.H

Shared game-protocol constants for the connection and message consumers.
*/

#ifndef __NETWORK_GAME_PROTOCOL_H
#define __NETWORK_GAME_PROTOCOL_H
#pragma once

/* ---------- constants */

enum
{
	NETWORK_GAME_SERVER_PORT = 0x141E,
	NETWORK_GAME_CLIENT_PORT = 0x141F,
};

enum
{
	_rejection_code_version_too_old = 0,
	_rejection_code_version_too_new,
	_rejection_code_bad_join_token,
	_rejection_code_bad_password,
	_rejection_code_game_is_full,
	_rejection_code_game_is_closed,
	_rejection_code_blacklisted_machine,
	/* port: a game for Vitas only, and the joiner said it is the PC build
	(network_wire.h); an older client shows its generic refusal */
	_rejection_code_vitas_only,
	/* port: a game on a Halo 2 level, and the joiner (a build that plays
	them: network_wire.h's NETWORK_WIRE_JOIN_HALO2_MARK) has another Halo 2
	compatibility or none; one with no mark is refused as too old */
	_rejection_code_halo2,
	NUMBER_OF_SERVER_REJECTION_CODES,
};

#endif // __NETWORK_GAME_PROTOCOL_H
