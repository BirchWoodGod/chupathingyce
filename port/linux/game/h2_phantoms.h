/*
H2_PHANTOMS.H

port: Halo 2's phantoms - gravity lifts, man cannons - on a Halo 2 level
(h2_phantoms.c).
*/

#ifndef __H2_PHANTOMS_H
#define __H2_PHANTOMS_H

#include "cseries.h"

/* (cache_files.c) a map loaded: a Halo 2 level's phantoms read from its
Halo 2 map (nothing for any other) */
void h2_phantoms_map_loaded(char const *map_name);
/* (game_time.c) each game tick: what is in a phantom pushed */
void h2_phantoms_tick(void);

#endif
