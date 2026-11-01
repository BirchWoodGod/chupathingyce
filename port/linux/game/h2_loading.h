/*
H2_LOADING.H

Halo 2's own loading screen for a Halo 2 level (h2_loading.c): shown in place
of Halo CE's while custom_edition_cache_tags_load reads a level built from
the player's MCC maps - a campaign mission, a multiplayer map, the next
mission after one is won (the same load).

What it draws is read from the player's own files each time it comes up
and let go when the level is in (nothing of Halo 2's is shipped or kept):
the circuit plate, the HALO 2 logo with its ticker lines and the two
spinner rings of globals\loading_screen in mainmenu.map, the level's name,
its description and its picture (h2_level_title, h2_level_description,
h2_map_picture), and its text in the player's h2_fonts files. Halo 2's
loading screen (Xbox: the logo band over the circuit plate; MCC: the
mission's picture, name and description) has no map name or ring of its
own on the Xbox, so the picture, name and description follow MCC's
loading screen and the logo, plate and rings the Xbox's.

It draws with the engine's screen quad (the menus' and HUD's: no shader of
its own, so the Vita's shaders.pak holds all it needs), at most 1 MB of
textures on the PC and 350 KB on the Vita, none after the load.
*/

#ifndef __H2_LOADING_H
#define __H2_LOADING_H

#include "cseries.h"

/* custom_edition_cache_tags_load, before it asks for the loading screen:
the map about to load (its scenario's path or file name); anything but a
Halo 2 level's makes the next loading screen Halo CE's */
void h2_loading_prepare(char const *map_name);

/* game_loading_screen_begin: TRUE when the screen about to come up is
Halo 2's (its art read, its level named); FALSE leaves Halo CE's */
boolean h2_loading_begin(void);

/* whether Halo 2's loading screen is up */
boolean h2_loading_active(void);

/* render_frame_pregame, after the widgets: the screen at this progress
(0..1) over the viewport */
void h2_loading_draw(real progress);

/* game_loading_screen_end: the art let go */
void h2_loading_end(void);

#endif
