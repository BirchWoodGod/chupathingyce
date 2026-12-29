/*
H3_ARMOR_EFFECTS.H

(Halo 3 mode) The effects a multiplayer player's armour carries
(h3_armor_effects.c): an attachment of the player's biped at a marker that
only one armour piece's model has - the staff chest's flame - shown while
that piece is worn and its wearer may wear it.
*/

#ifndef __H3_ARMOR_EFFECTS_H
#define __H3_ARMOR_EFFECTS_H

struct h3_cache;

/* (the level's make, h3_effects.inc) the players' bipeds' armour effects read from the map; and the k-th one's
effect tag of the map, to be made (NONE past the last) */
void h3_armor_effects_gather(struct h3_cache *cache);
long h3_armor_effects_effect(long k);

/* (h3_appearance_update, each pass) a player's unit, its armour put on: its armour's effects started or stopped;
then the pass done, those of units not seen stopped */
void h3_armor_effects_unit(long player_index, long unit_index, int model);
void h3_armor_effects_pass_end(void);

#endif
