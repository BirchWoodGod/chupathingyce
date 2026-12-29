/*
H2_ASSAULT.H

Halo 2's Assault (h2_assault.c): the calls of the port's own files past
game_engine.h's (the Halo 2 rules', the menus', the HUD's, the medals').
*/

#ifndef HALO_H2_ASSAULT_H
#define HALO_H2_ASSAULT_H

#include "game/game_engine.h"
#include "math/real_math.h"

struct h2_cache;

/* (h2_rules_map_loaded) a Halo 2 level's bombs and plates, from its
scenario's netgame flags (type 2 a bomb's spawn, type 3 a plate - Halo 2's
"bomb return"); shared: the multiplayer globals' map, for the bomb's blast
(NULL: the level's own) */
void h2_assault_map_loaded(
	struct h2_cache *cache,
	struct h2_cache *shared,
	char const *map_name);
void h2_assault_map_cleared(
	void);

/* (h3_level.c, a Halo 3 level being made) its objects for Halo 3's Assault:
cleared for the level (the map's name, its bomb weapon's flags - Halo 3's
"prevents grenade throwing" kept -, the reach of the multiplayer constants'
bomb explosion damage, 0 none read); each bomb spawn point (kind 0: team 0,
1 or 8 the neutral one) and goal area (kind 1: its team's) the level places
for Assault, with the games it is placed for (Halo 2's bits: 1 multi bomb,
2 one bomb, 4 neutral bomb; 0 every one) and an area's boundary (shape 1
sphere, 2 cylinder, 3 box; radius or width, length, the height above and
below its place), and where it is placed on a vehicle (its placement names a
vehicle the level places as its parent: Sandtrap's Elephants) that vehicle's
place, NULL none: it rides that vehicle */
void h2_assault_h3_clear(
	char const *map_name,
	unsigned long bomb_weapon_flags,
	real blast_radius);
/* (the level's make) Halo 3's bomb explosion and reset effects' names, as made ("" none) */
void h2_assault_h3_effects(
	char const *explosion,
	char const *reset);
void h2_assault_h3_add(
	short kind,
	short team,
	short games,
	real_point3d const *position,
	real yaw,
	short shape,
	real width,
	real length,
	real above,
	real below,
	real_point3d const *parent_place);
/* (game_engine.c) the level loaded is a Halo 3 one with Assault's objects */
boolean h2_assault_h3_level(
	void);

/* the built-in game types: MCC's Multi Bomb (Halo 2's Assault), Single Bomb
and Neutral Bomb */
struct game_variant *build_game_variant_assault(
	struct game_variant *variant);
struct game_variant *build_game_variant_single_bomb(
	struct game_variant *variant);
struct game_variant *build_game_variant_neutral_bomb(
	struct game_variant *variant);

/* (game_engine.c's hooks) a CTF variant with Assault's magic; its settings
in their ranges; its engine (CTF's with Assault's callbacks); whether that
engine is the running game's */
boolean assault_variant(
	struct game_variant const *variant);
void assault_variant_clamp(
	struct game_variant *variant);
struct game_engine *assault_engine_get(
	void);
boolean assault_active(
	void);
/* (Halo 3's lobby) a variant's own bomb arming time in seconds, played on a Halo 3 level in place of its level's built-in
variant's (seconds NONE: the level's again); the variant's own (NONE: none, the level's is played) */
void h2_assault_variant_set_arming(
	struct game_variant *variant,
	long seconds);
long h2_assault_variant_arming(
	struct game_variant const *variant);
/* (game_engine_port_player_goals) where a bot goes: its bomb, the plate
its bomb is armed on, the enemy's bomb; how many */
long assault_bot_goals(
	long player_index,
	real_point3d *positions,
	long maximum);
/* the distributed netcode: the game type's state, in CTF's place */
long assault_write_network_state(
	byte *buffer,
	long size);
boolean assault_read_network_state(
	byte const *buffer,
	long size,
	boolean first);

/* (h2_hud.c) the player's arming meter (Halo 2's "player is arming bomb"):
TRUE and its fraction while he arms a bomb; on a Halo 3 level also a
defender's disarming meter, the disarming left */
boolean h2_assault_hud_charge(
	long player_index,
	real *fraction);

/* (units.c's unit_can_enter_seat) the unit carries a bomb and the seat is
one Halo 2's bomb weapon refuses its holder (a driver's, a gunner's), the
variant not allowing it */
boolean h2_assault_refuses_seat(
	long unit_index,
	long target_unit_index,
	short seat_index);
/* (players.c, a player's action applied) the bomb carrier's controls as
Halo 2's, in place of Halo's rule for a weapon that must be readied (which
drops it at the trigger or the grenade button): switching weapons drops the
bomb, the trigger swings it (its melee), and no grenade is thrown while the
bomb weapon's tag prevents it. TRUE: weapon_index is a bomb in hand and the
action is changed in place (Halo's rule is not to run) */
/* (player_control.c) the weapon in the unit's inventory slot is a bomb in
hand and its carrier asked to switch weapons (asked: at this reading of the
controls; it stands until his next action is made): his action asks for no
weapon, which h2_assault_carrier_action takes as the drop */
boolean h2_assault_carrier_swap(
	long unit_index,
	short inventory_index,
	boolean asked);
boolean h2_assault_carrier_action(
	long unit_index,
	long weapon_index,
	unsigned long *control_flags,
	real *primary_trigger,
	short *desired_weapon_index);
/* (h2_hud.c's scoreboard, h2_menu.c's lobby) an Assault variant's name as
shown: its mode's whole name where the variant's 11 characters cut it short
("Neutral Bomb"); text the variant's name, changed in place */
void h2_assault_display_name(
	struct game_variant const *variant,
	char *text,
	long size);

/* (a Halo 3 level's game: h3_gametypes.c's arming traits) whether a player carries a bomb he is arming, or has armed
part of and not yet planted - its arming left over, running down -, as the original's arming traits are had (the
host's; a client's from its state) */
boolean h2_assault_player_arming(
	long player_index);
/* (a Halo 3 level's game) whether the round is in sudden death (the host's; a client's from its state) */
boolean h2_assault_sudden_death(void);
/* whether a player carries a bomb now (the host's; a client's from its state) */
boolean h2_assault_carrying(
	long player_index);
/* (a Halo 3 level's game) the player's bombs disarmed in this game (the
host's counts on every machine); (h3_hud_waypoints.c) the fuse seconds left
of the planted bomb whose nav point is goal_index (NONE: none planted) */
boolean h2_assault_player_disarms(
	long player_index,
	long *disarmed);
long h2_assault_goal_fuse_left(
	long goal_index);
/* (h2_menu.c's carnage report) the player's bombs armed and bomb carriers
killed in this game (the host's counts on every machine) */
boolean h2_assault_player_counts(
	long player_index,
	long *armed,
	long *carrier_kills);

#endif
