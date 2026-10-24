/*
H2_DAMAGE.H

port: Halo 2's damage model on a Halo 2 level (h2_damage.c).

The level builder (h2_level.c, h2_biped.c, h2_weapons.c, h2_vehicles.c)
writes Halo 2's values into this engine's tags:
 - a player's collision model (h2_damage_player_read): Halo 2's body and
   shield vitality, stun and recharge times (its hlmt's damage info), its
   materials of the material types this file names for each species
   (h2_damage_player_material_type), their leak and multipliers none;
 - a damage effect made from a Halo 2 one (h2_damage_modifiers_write): its
   material modifiers for those material types Halo 2's damage table's
   (globals: the damage effect's damage groups by the struck material's
   armor; damage.cpp function_d5bc0).
At run time (damage.c on a Halo 2 level, h2_damage_rules) the shield's
overflow reaches the body as raw damage (Halo 2 divides it by the shield's
multiplier) and a player's body regenerates (stun, then recharge, to the
recharge fraction; damage.cpp function_d5de0).
*/

#ifndef __H2_DAMAGE_H
#define __H2_DAMAGE_H

#include "cseries.h"

struct h2_cache;

/* ---------- constants */

enum
{
	_h2_damage_spartan = 0,
	_h2_damage_elite,
	NUMBER_OF_H2_DAMAGE_SPECIES,

	_h2_damage_body = 0,
	_h2_damage_shield,
	NUMBER_OF_H2_DAMAGE_LAYERS,
};

/* ---------- structures */

/* a Halo 2 model's damage info (its hlmt's "new damage info") */
struct h2_damage_info
{
	boolean found;
	float body_vitality;
	float body_minimum_stun_damage;
	float body_stun_time;
	float body_recharge_time;
	float body_recharge_fraction;
	float shield_vitality;
	float shield_minimum_stun_damage;
	float shield_stun_time;
	float shield_recharge_time;
	unsigned long body_material;    /* string ids: its global materials */
	unsigned long shield_material;
};

/* ---------- prototypes (the builder) */

/* the bipd's name for a species (objects\characters\...\..._mp) */
char const *h2_damage_species_biped(short species);
/* the species of a converted biped's name ("spartan", "elite"); NONE */
short h2_damage_species_named(char const *name);
/* the material type this engine's tags give a species' body or shield */
short h2_damage_player_material_type(short species, short layer);

/* a Halo 2 object's (bipd, vehi...: its model at +0x34) damage info */
boolean h2_damage_info_read(struct h2_cache *cache, long object_tag, struct h2_damage_info *info);

/* Halo 2's damage table's multiplier for a damage effect (jpt!) on a global
material (its armor) */
float h2_damage_multiplier(struct h2_cache *cache, long damage_tag, unsigned long global_material);

/* a damage effect's material modifiers (this engine's damage effect's
material_modifiers, NUMBER_OF_MATERIAL_TYPES floats at modifiers) for the
players' material types made Halo 2's, damage_tag Halo 2's damage effect;
writef writes a float into the tag. FALSE: none (no damage effect, no
table) */
boolean h2_damage_modifiers_write(struct h2_cache *cache, long damage_tag, void *modifiers,
	void (*write_real)(void *at, float value));

/* a damage effect of this engine's (its tag's bytes at definition) made
Halo 2's damage_tag's: its damage (minimum Halo 2's lower bound - the
damage at no scale -, lower and upper bound its upper bound's range) and
its material modifiers
(h2_damage_modifiers_write). FALSE: not (no damage effect) */
boolean h2_damage_effect_write(struct h2_cache *cache, long damage_tag, void *definition,
	void (*write_real)(void *at, float value));

/* ---------- prototypes (the game) */

/* whether a Halo 2 level is being played (its rules apply) */
boolean h2_damage_rules(void);
/* (damage.c) an object's body took damage (stuns its regeneration) */
void h2_damage_body_damaged(long object_index, real damage);
/* (damage.c, each tick) an object's body regenerates */
void h2_damage_body_update(long object_index);
/* (damage.c, HALO_H2_DAMAGE_LOG) one damage's log line */
void h2_damage_log(long object_index, long definition_index, real shield_before, real body_before);

#endif
