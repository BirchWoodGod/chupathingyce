/*
H3_BOTS.H

port: the multiplayer bots' (mpbots.c) rules on a Halo 3 level
(h3_bots.c). mpbots.c asks these only inside HALO_HALO2 blocks; each answers
"as before" anywhere but on a Halo 3 level, so a Halo 1 or Halo 2 game's
bots are unchanged.
*/

#ifndef __H3_BOTS_H
#define __H3_BOTS_H

#include "cseries.h"

/* whether the bots play by this file's rules: a Halo 3 level is loaded
(HALO_H3_BOTS=0: never, to compare) */
boolean h3_bots_active(void);

/* a bot with the game's flag, ball or bomb in hand: TRUE when it must not
pull the trigger, which lets the flag, the ball or the bomb go in this
engine's game types */
boolean h3_bots_carrier_holds_fire(void);

#endif
