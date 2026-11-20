/*
HALO2_FILES.C

Where the player's own Halo 2 files are, for Halo 2 mode
(port/linux/game/halo2_mode.c).

Two places, in this order:
- maps_halo2 beside maps in the data root: a copy of (or a link to) MCC's
  halo2/h2_maps_win64_dx11 folder;
- MCC's install in a Steam library, found as the Workshop maps' shared files
  are (steam_workshop.c), and read in place: nothing is copied.

A folder counts once it holds shared.map, which every Halo 2 map needs.
*/

#include "halo2_files.h"
#include "platform.h"
#include "posix.h"
#include "steam_workshop.h"

#include <stdio.h>
#include <string.h>

#ifdef HALO_HALO2

static int searched;
static int found_local;
static char found[STEAM_WORKSHOP_PATH_SIZE];

static int holds_halo2(const char *folder)
{
	char on_disk[256];

	return posix_find_entry_case_insensitive(folder, "shared.map", on_disk, sizeof(on_disk));
}

static void search(void)
{
	char on_disk[256], path[STEAM_WORKSHOP_PATH_SIZE];
	const char *root = platform_data_root();

	searched = 1;
	found[0] = 0;
	found_local = 0;
	if (root && root[0] && posix_find_entry_case_insensitive(root, HALO2_FILES_FOLDER, on_disk, sizeof(on_disk)) &&
		snprintf(path, sizeof(path), "%s/%s", root, on_disk) < (int)sizeof(path) && holds_halo2(path))
	{
		snprintf(found, sizeof(found), "%s", path);
		found_local = 1;
	}
	else if (steam_workshop_mcc_folder(HALO2_FILES_MCC_FOLDER, path, sizeof(path)) && holds_halo2(path))
		snprintf(found, sizeof(found), "%s", path);
	if (found[0])
		platform_log("halo2: the player's Halo 2 files are in %s", found_local ? HALO2_FILES_FOLDER : "MCC's install");
}

int halo2_files_folder(char *path, unsigned long size)
{
	if (!searched)
		search();
	if (!found[0] || strlen(found) >= size)
		return 0;
	if (path)
		snprintf(path, size, "%s", found);
	return 1;
}

int halo2_files_local(void)
{
	if (!searched)
		search();
	return found_local;
}

#else

int halo2_files_folder(char *path, unsigned long size)
{
	(void)path;
	(void)size;
	return 0;
}

int halo2_files_local(void)
{
	return 0;
}

#endif
