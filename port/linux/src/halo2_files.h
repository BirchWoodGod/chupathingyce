/*
HALO2_FILES.H

Where the player's own Halo 2 files are (halo2_files.c), for Halo 2 mode
(port/linux/game/halo2_mode.c): never shipped, never downloaded, read in
place.
*/

#ifndef HALO2_FILES_H
#define HALO2_FILES_H

/* the mode's id (game.pack_menus, --mode) */
#define HALO2_FILES_MODE_ID "halo2"

/* the data root's folder for them */
#define HALO2_FILES_FOLDER "maps_halo2"

/* MCC's folder of them, in its install */
#define HALO2_FILES_MCC_FOLDER "halo2/h2_maps_win64_dx11"

/* the host folder holding Halo 2's maps (shared.map and the rest): the data
root's maps_halo2 if it has them, else MCC's own folder in a Steam library.
1 and the path, or 0 with none here. Looked for once a run. */
int halo2_files_folder(char *path, unsigned long size);

/* whether that folder is the data root's own (0: MCC's, or none) */
int halo2_files_local(void);

#endif
