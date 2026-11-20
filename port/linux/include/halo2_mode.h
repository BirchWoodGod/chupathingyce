/*
HALO2_MODE.H

Halo 2's maps as an early mode (port/linux/game/halo2_mode.c): whether it is
on, and where the player's own Halo 2 files are. The mode is picked as the
packs' menus are (game.pack_menus = "halo2", the setup screen's Play list,
--mode halo2), but it has no ui.map: the menus stay the game's own.

A build has the mode only with HALO_HALO2 (configure.py --halo2, on for the
Linux desktop builds); without it every function here is constant and the
engine's calls into the mode compile away.
*/

#ifndef HALO2_MODE_H
#define HALO2_MODE_H

/* the mode's id: game.pack_menus = "halo2", --mode halo2 */
#define HALO2_MODE_PACK_ID "halo2"

/* the folder beside maps for a copy of MCC's halo2/h2_maps_win64_dx11 */
#define HALO2_MODE_FOLDER "maps_halo2"

/* the folder's Xbox path, with its separator: Halo 2's map files and its
.dat files are read from here (xbox_files.c gives MCC's own folder for it
when the data root has none) */
#define HALO2_MODE_MAPS_PATH "d:\\" HALO2_MODE_FOLDER "\\"

/* whether Halo 2 mode is on: picked, in this build, with the files here */
boolean halo2_mode_active(void);

/* a line in debug.txt, in Halo 2 mode only */
void halo2_mode_log(char const *format, ...);

/* whether a game on another machine is not joined: every one in Halo 2
mode, which plays offline and split screen for now (the player is told) */
boolean halo2_mode_join_refused(char const *map_name);

/* whether a machine from elsewhere is kept out of this one's game: every
one in Halo 2 mode */
boolean halo2_mode_remote_machine_refused(void);

#endif
