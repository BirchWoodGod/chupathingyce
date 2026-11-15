/*
CUSTOM_EDITION_MAPS.C

The Halo Custom Edition maps in the menus (custom_edition_maps.h).

The maps are the Custom Edition caches of multiplayer scenarios in the maps
folder, OpenSauce's ".yelo" maps among them (custom_edition_cache_multiplayer),
looked for whenever the level list opens. A map is offered under its file's
name, as the level levels\test\<name>\<name> as the Xbox levels are named:
the cache file loader finds a map by the last part of its level name. The
game engine keeps a level name in 64 characters, so a map whose name is
longer than 25 characters is left out, and so is a map named as one of the
Xbox levels, which that level already offers. A copy a player renamed
(cursed-bloodgulch.map, named bloodgulch inside) is offered under its
file's name as well: a Custom Edition one as any other, an Xbox one known
by that name in the cache partition too (cache_files_windows.c,
cache_file_read_header_from_dvd), and never shared
(custom_edition_maps_shareable).

The Custom Edition caches of solo scenarios, the campaign maps
(custom_edition_cache_campaign), are the campaign's level list's, after its
ten levels (ui_widget_event_handler_functions.c; OpenCE's CUSTOM
SINGLEPLAYER, ce41b41d), looked for whenever that list opens: played alone
as the campaign's levels are, at the difficulty chosen next, or hosted as
network co-op (Y on the difficulty). Their level name is
custom_maps\<name> (custom_edition_cache.h), which no campaign level has.
They come after the multiplayer maps in the maps array, with display
indices of their own.

(port) The maps of the mods folder's mods, Halo: CE Anniversary campaign
maps (custom_edition_mods.c), come after the Custom Edition campaign maps
in the campaign's level list, in their mods' order, with the titles and
descriptions their campaign files give; their level name is mods\<name>,
and they are played alone, never hosted (custom_edition_maps_campaign_level
does not take them) nor shared.

(port) With the Halo content folder (mcc_content.h), the multiplayer maps
of the Halo content folder come first among the multiplayer maps, named
mcc_<map> (levels\test\mcc_bloodgulch\mcc_bloodgulch) and shown as
"Blood Gulch (MCC)" with the Xbox level's picture, and MCC's campaign maps
first among the mods' (custom_edition_mods.c). Neither is ever shared
(custom_edition_maps_shareable); a network game on one needs every machine's
own MCC file, the same as the host's (custom_edition_maps_host_copy_matches,
network_client_manager.c).

A map's picture is the Windows bitmap <name>.bmp beside it, when there is one
(bmp_files.c): the middle of it with the shape of the menus' level pictures,
in a texture of its own that is drawn over the whole picture widget. A map
without one shows the unknown level's picture. A picture is read the first
time it is drawn, and let go when the maps are looked for again. A map's
description is the text file <name>.txt beside it, when there is one, with
its lines as they are written, as the Xbox levels' descriptions are written
in lines of about 20 characters.
*/

/* ---------- headers */

#include "cseries.h"
#include "errors.h"
#include "cseries_windows.h"
#include "tag_files/files.h"
#include "tag_files/tag_files.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmaps_internal.h"
#include "bitmaps/bitmap_group.h"
#include "cache/cache_files.h"
#include "bmp_files.h"
#include "png_files.h"
#include "custom_edition_cache.h"
#include "custom_edition_maps.h"
#include "h2_level.h"
#include "h3_level.h"
#include "map_checks.h"
#include "crossplay_maps.h"
#include "network_game_record.h"
#include "cache_file_formats.h"
#include "custom_edition_mods.h"
#include "map_loaders.h"
#include "mcc_content.h"
#include "h2_map_picture.h"
#include "text/unicode.h"
#include "../src/lang.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* main.c's */
short main_get_solo_level_from_name(char const *name);

/* ---------- constants */

#define MAXIMUM_CUSTOM_EDITION_MAPS CUSTOM_EDITION_MAPS_MAXIMUM
/* room for the level list's Xbox levels
(ui_widget_event_handler_functions.c offers 13) */
#define MAXIMUM_XBOX_LEVELS 16

/* levels\test\<name>\<name> in the 63 characters the game engine's stage
keeps of a level name (game_engine.c, struct game_engine_stage) */
#define LEVEL_NAME_FORMAT "levels\\test\\%s\\%s"
#define MAXIMUM_MAP_NAME_LENGTH 25

/* The maps' display indices: beyond every string and frame of the menus'
tags (the level names are 15 strings, the level pictures 14 frames); the
campaign maps' after the multiplayer maps' (OpenCE's numbers). */
#define FIRST_DISPLAY_INDEX 0x4000
#define FIRST_CAMPAIGN_DISPLAY_INDEX 0x6000

/* the level pictures, their shape (the level list's are 140 by 114 of the
menus' 640 by 480, the lobby's 139 by 113) and their frame of an unknown
level (ui_widget_game_data_input_functions.c) */
#define LEVEL_PICTURES_TAG_NAME "ui\\shell\\bitmaps\\mp_map_grafix"
#define LEVEL_PICTURE_SHAPE_WIDTH 140
#define LEVEL_PICTURE_SHAPE_HEIGHT 114
#define UNKNOWN_LEVEL_FRAME 13
/* the campaign's level pictures (the level list's), and their frame of a
level not reached yet (ui_widget_game_data_input_functions.c) */
#define CAMPAIGN_LEVEL_PICTURES_TAG_NAME "ui\\shell\\bitmaps\\sp_levels"
#define UNKNOWN_CAMPAIGN_LEVEL_FRAME 10

#define PICTURE_EXTENSION ".bmp"
/* a 4K screenshot is 25 MB as a bmp file */
#define MAXIMUM_PICTURE_FILE_BYTES 0x04000000L
/* (port) a mod map's picture, a stranger's file read whole into the C heap
(the Vita's is 48 MB): its PNG is at most 1024 a side (png_files.c), 4 MB
of pixels however it is compressed, and a bmp of that size is as large */
#define MAXIMUM_MOD_PICTURE_FILE_BYTES 0x00800000L
/* the width and height of a picture's texture: about twice the menus'
level pictures */
#define PICTURE_TEXTURE_SIZE 256

#define DESCRIPTION_EXTENSION ".txt"
/* (port) the characters of a map's name in the menus kept: a mod map's
title ("The Truth and Reconciliation") is longer than a file's name */
#define MAXIMUM_DISPLAY_NAME_LENGTH 47
/* (port) a mod map's description's lines, as the Xbox levels' are, and
their number */
#define MOD_DESCRIPTION_LINE_LENGTH 22
#define MOD_DESCRIPTION_LINES 8
/* the bytes of a description file read, and the characters of it kept: the
menus' descriptions are a few short lines */
#define MAXIMUM_DESCRIPTION_FILE_BYTES 1024
#define MAXIMUM_DESCRIPTION_LENGTH 127

/* bitmaps.c's format of 32-bit color with alpha */
enum
{
	_bitmap_format_a8r8g8b8 = 11,
};

/* ---------- structures */

struct custom_edition_map
{
	/* the name of its file, without the extension */
	char name[MAXIMUM_MAP_NAME_LENGTH + 1];
	/* saved_game_file_remember_last_used_multiplayer_map writes
	MAXIMUM_FILENAME_LENGTH+1 characters of a level name */
	char level_name[MAXIMUM_FILENAME_LENGTH + 1];
	wchar_t display_name[MAXIMUM_DISPLAY_NAME_LENGTH + 1];
	wchar_t description[MAXIMUM_DESCRIPTION_LENGTH + 1];
	boolean picture_read;
	struct bitmap_data *picture;
	/* an Xbox cache (a modded or newly built Xbox map), not a Custom Edition
	one */
	boolean xbox_cache;
	/* (port) an Xbox cache a player renamed, named inside as another map
	(custom_edition_cache_xbox_renamed): listed and played by its file's
	name, never shared */
	boolean xbox_renamed;
	/* a Custom Edition campaign map (a solo scenario) */
	boolean campaign;
	/* (port) a mod's map (custom_edition_mods.c), at `mod_order` in the
	mods' maps, with its picture's file (none: empty) */
	boolean mod;
	short mod_order;
	char picture_path[MAXIMUM_FILENAME_LENGTH + 1];
	/* (port) a multiplayer map of another game, Halo 2's (the player's own
	MCC or Xbox file), which its loader makes playable here (map_loaders.c):
	listed under its title, never shared */
	boolean halo2;
	/* (port, h3/direct-level) a Halo 3 multiplayer map (the player's own MCC
	file, HALO_H3_LEVELS: h3_level.h), listed under its MCC title, after the
	other games' multiplayer maps - the ElDewrito lobby's HALO 3 game, never
	the classic level list's -, never shared */
	boolean halo3;
	/* (port) one of MCC's own maps (mcc_content.h): its stock map's picture
	frame, -1 for none */
	boolean mcc;
	short mcc_frame;
};

struct custom_edition_maps_globals
{
	boolean looked_for;
	/* (port) the PC maps setting when they were looked for, and Halo CE
	content's */
	boolean looked_for_custom_edition;
	boolean looked_for_mcc_content;
	/* the maps: the multiplayer ones, then the campaign ones */
	short map_count;
	short multiplayer_count;
	short campaign_count;
	struct custom_edition_map maps[MAXIMUM_CUSTOM_EDITION_MAPS];
	/* the latest level list: its Xbox levels, then the maps' level names */
	short xbox_level_count;
	char *levels[MAXIMUM_XBOX_LEVELS + MAXIMUM_CUSTOM_EDITION_MAPS];
	/* (port) the list's maps after the Xbox levels: each one's index in
	maps (MCC's copy of an Xbox level whose file is not there stands in
	that level's place instead: list_levels) */
	short list_maps[MAXIMUM_CUSTOM_EDITION_MAPS];
	short list_count;
	char list_levels[MAXIMUM_XBOX_LEVELS][64];
};

/* What each map file of the maps folder was found to be, by its name and
the time it was last written, and the text of a description file by the
same, so that looking for the maps again - each time the level list opens -
opens none of the files it has seen (custom_edition_maps_look_for): each
was opened, its header read and closed, and its <name>.txt looked for, ~180
file calls and 0.5-0.7 s of the game thread on the Vita at each opening of
the level list (Oct 8 and 9). A file written since, or the setting changed,
is looked at again; a map share download forgets its map's
(custom_edition_maps_file_forget). */
#define MAXIMUM_REMEMBERED_MAP_FILES 192
/* the folder's files a look takes in (the maps and their descriptions) */
#define MAXIMUM_LISTED_FILES 512
#define LISTED_NAME_BYTES 64

struct remembered_map_file
{
	/* (its name and extension, as lower case, hashed: 0 is none) */
	unsigned long hash;
	struct file_last_modification_date date;
	boolean custom_edition_enabled;
	boolean xbox_cache;
	boolean xbox_renamed;
	boolean multiplayer;
	boolean campaign;
	boolean halo2;
	boolean halo3;
	/* its description file's text, as read when it was last written */
	boolean description_known;
	struct file_last_modification_date description_date;
	wchar_t description[MAXIMUM_DESCRIPTION_LENGTH + 1];
};

struct listed_file
{
	char name[LISTED_NAME_BYTES];
	char extension[8];
	struct file_last_modification_date date;
};

/* ---------- globals */

static struct custom_edition_maps_globals custom_edition_maps_globals;
static struct remembered_map_file remembered_map_files[MAXIMUM_REMEMBERED_MAP_FILES];
static short next_remembered_map_file;
static struct listed_file listed_files[MAXIMUM_LISTED_FILES];


/* the Xbox's own levels, whose copies differ by region (the PAL and NTSC
maps play together: port/linux/game/pal_tags.c), so they are never
compared and never custom maps: the multiplayer levels, and the campaign's
(network co-op plays them: port/linux/game/network_coop.c) */
static char const *const xbox_level_names[] =
{
	"beavercreek", "sidewinder", "damnation", "ratrace", "prisoner", "hangemhigh", "chillout",
	"carousel", "boardingaction", "bloodgulch", "wizard", "putput", "longest",
	"a10", "a30", "a50", "b30", "b40", "c10", "c20", "c40", "d20", "d40",
};

/* the Xbox levels' titles, as the menus name them (p2p_lobby.c's too), in
xbox_level_names' order */
static char const *const xbox_level_titles[] =
{
	"Battle Creek", "Sidewinder", "Damnation", "Rat Race", "Prisoner", "Hang 'Em High", "Chill Out",
	"Derelict", "Boarding Action", "Blood Gulch", "Wizard", "Chiron TL-34", "Longest",
	"The Pillar of Autumn", "Halo", "The Truth and Reconciliation", "The Silent Cartographer",
	"Assault on the Control Room", "343 Guilty Spark", "The Library", "Two Betrayals", "Keyes", "The Maw",
};

typedef char verify_xbox_level_titles[NUMBEROF(xbox_level_titles) == NUMBEROF(xbox_level_names) ? 1 : -1];

/* ---------- private code */

static boolean xbox_level_stock(
	char const *name)
{
	short index;

	for (index = 0; index < NUMBEROF(xbox_level_names); index++)
	{
		if (!csstrcasecmp(name, xbox_level_names[index]))
		{
			return TRUE;
		}
	}

	return FALSE;
}

static void custom_edition_maps_forget(
	void)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short map_index;

	for (map_index = 0; map_index < globals->map_count; map_index++)
	{
		bitmap_delete(globals->maps[map_index].picture);
	}
	globals->map_count = 0;
	globals->multiplayer_count = 0;
	globals->campaign_count = 0;

	return;
}

static boolean xbox_level_named(
	char const *name)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short level_index;

	/* (also before a level list was made: a client that joins never makes
	one) */
	if (xbox_level_stock(name))
	{
		return TRUE;
	}
	for (level_index = 0; level_index < globals->xbox_level_count; level_index++)
	{
		if (!csstrcasecmp(tag_name_strip_path(globals->levels[level_index]), name))
		{
			return TRUE;
		}
	}

	return FALSE;
}

/* Whether the player turned the map `name` off (the Vita settings panel's
Modded maps page): HALO_MAPS_DISABLED holds the names of those maps, commas
between them. An off map stays in the folder but is not in the level list. */
#define LOWER_CASE(c) ((c) >= 'A' && (c) <= 'Z' ? (c) - 'A' + 'a' : (c))

static boolean custom_edition_map_disabled(
	char const *name)
{
	char const *list = getenv("HALO_MAPS_DISABLED");

	while (list && *list)
	{
		short index = 0;

		/* (each name of the list against `name`, letters of either case) */
		while (name[index] && list[index] && list[index] != ',' &&
			LOWER_CASE(name[index]) == LOWER_CASE(list[index]))
		{
			index++;
		}
		if (!name[index] && (!list[index] || list[index] == ','))
		{
			return TRUE;
		}
		while (*list && *list != ',')
		{
			list++;
		}
		if (*list == ',')
		{
			list++;
		}
	}

	return FALSE;
}

/* (the scene packs, scene_packs.c) whether the map `name` is turned off
(custom_edition_map_disabled): a pack built from it is not offered */
boolean custom_edition_maps_turned_off(
	char const *name)
{
	return name && custom_edition_map_disabled(name);
}

/* the file name as the menus show it: "beavercreek_halo3" as
"Beavercreek Halo3" */
static void display_name_make(
	char const *name,
	wchar_t *display_name)
{
	boolean word_start = TRUE;
	short index;

	for (index = 0; name[index]; index++)
	{
		unsigned char character = (unsigned char)name[index];

		if (character == '_')
		{
			character = ' ';
		}
		else if (word_start && character >= 'a' && character <= 'z')
		{
			character = (unsigned char)(character - 'a' + 'A');
		}
		word_start = character == ' ';
		display_name[index] = (wchar_t)character;
	}
	display_name[index] = 0;

	return;
}

/* Reads the description of `map` from the text file <name>.txt beside it:
its lines, ended as the menus' strings end theirs, with tabs as spaces, each
character beyond printable ASCII as a '?', and at most
MAXIMUM_DESCRIPTION_LENGTH characters. A map without one, or with an empty
one, has the default description. */
static void custom_edition_map_description_read(
	struct custom_edition_map *map,
	struct remembered_map_file *remembered,
	boolean description_listed,
	struct file_last_modification_date const *description_date)
{
	char path[MAXIMUM_FILENAME_LENGTH + 1];
	byte text[MAXIMUM_DESCRIPTION_FILE_BYTES];
	FILE *stream;
	long text_size = 0;
	long text_index = 0;
	short length = 0;

	/* (the folder's listing said whether there is one, and when it was
	written: none is not looked for, one read before is not read again) */
	if (description_listed && !description_date)
	{
		stream = NULL;
	}
	else if (remembered && description_date && remembered->description_known &&
		!csmemcmp(&remembered->description_date, description_date, sizeof(*description_date)))
	{
		csmemcpy(map->description, remembered->description, sizeof(map->description));
		length = (short)ustrlen(map->description);
		goto described;
	}
	else
	{
		csprintf(path, "%s%s%s", cache_files_map_directory(), map->name, DESCRIPTION_EXTENSION);
		stream = fopen(path, "rb");
	}
	if (stream)
	{
		text_size = (long)fread(text, 1, sizeof(text), stream);
		fclose(stream);
	}
	/* the byte order mark of UTF-8 text */
	if (text_size >= 3 && text[0] == 0xEF && text[1] == 0xBB && text[2] == 0xBF)
	{
		text_index = 3;
	}
	for (; text_index < text_size && length < MAXIMUM_DESCRIPTION_LENGTH; text_index++)
	{
		byte character = text[text_index];

		if (character == '\n')
		{
			if (length + 2 > MAXIMUM_DESCRIPTION_LENGTH)
			{
				break;
			}
			map->description[length++] = '\r';
			map->description[length++] = '\n';
		}
		else if (character == '\t')
		{
			map->description[length++] = ' ';
		}
		else if (character >= ' ' && character < 0x7F)
		{
			map->description[length++] = character;
		}
		else if (character >= 0xC0)
		{
			/* the first byte of a character UTF-8 writes in several */
			map->description[length++] = '?';
		}
	}
	while (length > 0 &&
		(map->description[length - 1] == ' ' ||
			map->description[length - 1] == '\r' ||
			map->description[length - 1] == '\n'))
	{
		length--;
	}
	map->description[length] = 0;
	if (remembered && description_date)
	{
		csmemcpy(remembered->description, map->description, sizeof(remembered->description));
		remembered->description_date = *description_date;
		remembered->description_known = TRUE;
	}

described:
	/* (none: the default, in the manner of the Xbox levels', in the
	player's language, lang.h) */
	if (!length && map->halo2)
	{
		ustrncpy(map->description, TW(L"Halo 2 map,\r\nmade from your\r\nown Halo 2 files"), MAXIMUM_DESCRIPTION_LENGTH);
	}
	else if (!length && map->halo3)
	{
		ustrncpy(map->description, TW(L"Halo 3 map,\r\nplayed from your\r\nown Halo 3 files"), MAXIMUM_DESCRIPTION_LENGTH);
	}
	else if (!length && map->xbox_cache)
	{
		ustrncpy(map->description, TW(L"Custom map"), MAXIMUM_DESCRIPTION_LENGTH);
	}
	else if (!length)
	{
		ustrncpy(map->description, TW(L"Halo Custom\r\nEdition map"), MAXIMUM_DESCRIPTION_LENGTH);
	}
	map->description[MAXIMUM_DESCRIPTION_LENGTH] = 0;

	return;
}

/* Adds the map the file `name`.`extension` of the maps folder holds, when it
is a Custom Edition multiplayer or campaign map not added yet (as a .map and
a .yelo of one name are, which the loader reads the .map of). */
static unsigned long map_file_hash(
	char const *name,
	char const *extension)
{
	/* (FNV-1a of "name.extension" in lower case) */
	unsigned long hash = 2166136261UL;
	char const *part;
	short part_index;

	for (part_index = 0; part_index < 3; part_index++)
	{
		part = part_index == 0 ? name : part_index == 1 ? "." : extension;
		for (; *part; part++)
		{
			hash = (hash ^ (unsigned char)LOWER_CASE(*part)) * 16777619UL;
		}
	}

	return hash ? hash : 1;
}

static struct remembered_map_file *remembered_map_file_find(
	unsigned long hash)
{
	short index;

	for (index = 0; index < MAXIMUM_REMEMBERED_MAP_FILES; index++)
	{
		if (remembered_map_files[index].hash == hash)
		{
			return &remembered_map_files[index];
		}
	}

	return NULL;
}

/* (port) whether the maps folder's name.map is a Halo 2 multiplayer map -
MCC's or the Xbox's, a scenario under scenarios\multi\ (not shared.map,
mainmenu.map or a campaign level) - which its loader converts as it loads
(map_loaders.c, h2_level.c) */
static boolean halo2_multiplayer_map(
	char const *name)
{
	char path[MAXIMUM_FILENAME_LENGTH + 1];
	struct map_loader_entry entry;

	if (!name || !name[0] || csstrlen(h2_maps_directory_of(name)) + csstrlen(name) + 5 > MAXIMUM_FILENAME_LENGTH)
	{
		return FALSE;
	}
	csprintf(path, "%s%s.map", h2_maps_directory_of(name), name);
	if (map_format_of_file(path) != _map_format_halo2_mcc && map_format_of_file(path) != _map_format_halo2_xbox)
	{
		return FALSE;
	}
	if (!map_loader_for_file(path, &entry))
	{
		return FALSE;
	}
	return strstr(entry.scenario, "\\multi\\") != NULL || strstr(entry.scenario, "/multi/") != NULL;
}

/* (port, h3/direct-level) whether the maps folder's name.map is a Halo 3
multiplayer map - MCC's, a scenario under levels\multi\ or levels\dlc\ -
played as a direct level (h3_level.h), HALO_H3_LEVELS on */
static boolean halo3_multiplayer_map(
	char const *name)
{
	char path[MAXIMUM_FILENAME_LENGTH + 1];
	struct map_loader_entry entry;

	if (!h3_level_direct_enabled() || !name || !name[0] ||
		csstrlen(h3_maps_directory_of(name)) + csstrlen(name) + 5 > MAXIMUM_FILENAME_LENGTH)
	{
		return FALSE;
	}
	csprintf(path, "%s%s.map", h3_maps_directory_of(name), name);
	if (map_format_of_file(path) != _map_format_halo3_mcc || !map_loader_for_file(path, &entry))
	{
		return FALSE;
	}
	return strstr(entry.scenario, "\\multi\\") != NULL || strstr(entry.scenario, "\\dlc\\") != NULL;
}

/* (port) a Halo 3 map's title: MCC's own, its English name in the player's
info\<name>.mapinfo beside the maps (MCC's halo3\maps\info: the name at
0x44, UTF-16 big-endian, 32 characters - a "$" name is a string id of the
game's, not a title: the file's name then) */
static void halo3_display_name(
	char const *name,
	wchar_t *display_name)
{
	char path[MAXIMUM_FILENAME_LENGTH + 1];
	unsigned char bytes[0x40];
	FILE *file;
	short index;

	if (csstrlen(h3_maps_directory_of(name)) + csstrlen(name) + 14 > MAXIMUM_FILENAME_LENGTH)
		return;
	csprintf(path, "%sinfo\\%s.mapinfo", h3_maps_directory_of(name), name);
	file = fopen(path, "rb");
	if (!file)
		return;
	if (fseek(file, 0x44, SEEK_SET) == 0 && fread(bytes, 1, sizeof(bytes), file) == sizeof(bytes) && (bytes[0] || bytes[1]) &&
		!(bytes[0] == 0 && bytes[1] == '$'))
	{
		for (index = 0; index < MAXIMUM_DISPLAY_NAME_LENGTH && index < 32; index++)
		{
			wchar_t c = (wchar_t)((bytes[2 * index] << 8) | bytes[2 * index + 1]);

			display_name[index] = c;
			if (!c)
				break;
		}
		display_name[MIN(index, MAXIMUM_DISPLAY_NAME_LENGTH)] = 0;
	}
	fclose(file);
}

/* (port) whether the Halo 2 folder's map `name`, written at `date`, is a
Halo 2 multiplayer map: halo2_multiplayer_map, its header read only when
the file is new or written since the look before (the folder's every map -
the missions, shared.map - looked at each look otherwise) */
enum { REMEMBERED_HALO2_MAPS = 64 };
static boolean custom_edition_map_halo2_multiplayer_dated(
	char const *name,
	struct file_last_modification_date const *date)
{
	static struct
	{
		unsigned long hash;
		struct file_last_modification_date date;
		boolean multiplayer;
	} remembered[REMEMBERED_HALO2_MAPS];
	static short next;
	unsigned long hash = map_file_hash(name, "map");
	short index;

	for (index = 0; index < REMEMBERED_HALO2_MAPS; index++)
	{
		if (remembered[index].hash == hash && !csmemcmp(&remembered[index].date, date, sizeof(*date)))
		{
			return remembered[index].multiplayer;
		}
	}
	index = next;
	next = (short)((next + 1) % REMEMBERED_HALO2_MAPS);
	remembered[index].hash = hash;
	remembered[index].date = *date;
	remembered[index].multiplayer = halo2_multiplayer_map(name);
	return remembered[index].multiplayer;
}

/* (port) a Halo 2 multiplayer map's title, by its file's name (Halo 2's
own names for its levels: "deltatap" is Sanctuary); else as any other */
static void halo2_display_name(
	char const *name,
	wchar_t *display_name)
{
	static struct
	{
		char const *file;
		wchar_t const *title;
	} const titles[] =
	{
		{ "ascension", L"Ascension" }, { "backwash", L"Backwash" }, { "burial_mounds", L"Burial Mounds" },
		/* (Halo 2's beavercreek.map has Halo CE's Battle Creek's name: the
		Halo 2 one renamed to sit beside it, h2_beavercreek.map, loads too) */
		{ "beavercreek", L"Beaver Creek" }, { "h2_beavercreek", L"Beaver Creek" },
		{ "coagulation", L"Coagulation" }, { "colossus", L"Colossus" }, { "containment", L"Containment" },
		{ "cyclotron", L"Ivory Tower" }, { "deltatap", L"Sanctuary" }, { "derelict", L"Desolation" },
		{ "dune", L"Relic" }, { "elongation", L"Elongation" }, { "foundation", L"Foundation" },
		{ "gemini", L"Gemini" }, { "headlong", L"Headlong" }, { "highplains", L"Tombstone" },
		{ "lockout", L"Lockout" }, { "midship", L"Midship" }, { "needle", L"Uplift" },
		{ "street_sweeper", L"District" }, { "triplicate", L"Terminal" }, { "turf", L"Turf" },
		{ "warlock", L"Warlock" }, { "waterworks", L"Waterworks" }, { "zanzibar", L"Zanzibar" },
	};
	short index;

	for (index = 0; index < NUMBEROF(titles); index++)
	{
		if (!csstrcasecmp(name, titles[index].file))
		{
			ustrncpy(display_name, titles[index].title, MAXIMUM_DISPLAY_NAME_LENGTH);
			display_name[MAXIMUM_DISPLAY_NAME_LENGTH] = 0;
			return;
		}
	}
}

/* (port) whether name is one of Halo 2's own levels' names - its
multiplayer maps' (halo2_display_name's), its campaign's (01a_tutorial ...
08b_deltacontrol, 00a_introduction) - whether or not this machine has it: a
joiner without it is told it needs its own MCC files, and never asks the
host for a download (network_client_manager.c) */
boolean custom_edition_maps_h2_level_name(
	char const *level_name)
{
	char const *name = level_name ? tag_name_strip_path(level_name) : "";
	wchar_t title[MAXIMUM_DISPLAY_NAME_LENGTH + 1];

	/* (Beaver Creek's file is named as Halo CE's Battle Creek: that one is
	never taken for it) */
	if (!name[0] || custom_edition_maps_is_xbox_level(name))
		return FALSE;
	if (name[0] == '0' && name[1] >= '0' && name[1] <= '8' && name[2] >= 'a' && name[2] <= 'e' && name[3] == '_' && name[4])
		return TRUE;
	title[0] = 0;
	halo2_display_name(name, title);
	return title[0] != 0;
}

/* Adds the map the file `name`.`extension` of the maps folder holds, when it
is a Custom Edition multiplayer or campaign map not added yet (as a .map and
a .yelo of one name are, which the loader reads the .map of). With `date`,
when the file was last written, what it was found to be before is taken
rather than looked at again (remembered_map_files); with `listed`, whether
it has a description file is known: when it was last written, or NULL for
none. */
static void custom_edition_map_add(
	char const *name,
	char const *extension,
	struct file_last_modification_date const *date,
	boolean description_listed,
	struct file_last_modification_date const *description_date)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	struct custom_edition_map *map;
	struct remembered_map_file *remembered = NULL;
	boolean custom_edition_enabled = halo_custom_edition_enabled();
	short map_index;
	boolean xbox_cache;
	boolean xbox_renamed = FALSE;
	boolean multiplayer;
	boolean campaign = FALSE;
	boolean halo2 = FALSE;
	boolean halo3 = FALSE;

	if (csstrcasecmp(extension, "map") && csstrcasecmp(extension, "yelo"))
	{
		return;
	}
	for (map_index = 0; map_index < globals->map_count; map_index++)
	{
		if (!csstrcasecmp(globals->maps[map_index].name, name))
		{
			return;
		}
	}
	if (xbox_level_named(name))
	{
		return;
	}
	/* (port: a name of MCC's own maps, mcc_content.h, is only ever MCC's
	folder's: a file of the maps folder of that name is never played) */
	{
		char mcc_stem[MCC_CONTENT_STEM_BYTES];

		if (mcc_content_name_stem(name, mcc_stem) != _mcc_content_none)
		{
			error(_error_silent, "custom edition: the maps folder's '%s' is not listed: that name is MCC's own map's", name);
			return;
		}
	}
	if (custom_edition_map_disabled(name))
	{
		error(_error_silent, "custom edition: the map '%s' is turned off (HALO_MAPS_DISABLED)", name);
		return;
	}
	if (date)
	{
		remembered = remembered_map_file_find(map_file_hash(name, extension));
		if (remembered &&
			(csmemcmp(&remembered->date, date, sizeof(*date)) ||
				remembered->custom_edition_enabled != custom_edition_enabled))
		{
			/* (written since, or the setting changed: looked at again) */
			csmemset(remembered, 0, sizeof(*remembered));
			remembered = NULL;
		}
	}
	if (remembered)
	{
		xbox_cache = remembered->xbox_cache;
		xbox_renamed = remembered->xbox_renamed;
		multiplayer = remembered->multiplayer;
		campaign = remembered->campaign;
		halo2 = remembered->halo2;
		halo3 = remembered->halo3;
	}
	else
	{
		/* a modded or newly built Xbox map plays as the Xbox levels do; a
		Custom Edition one only with the setting on */
		xbox_cache = !csstrcasecmp(extension, "map") && custom_edition_cache_xbox_multiplayer(name);
		/* (a renamed copy: by its file's name) */
		xbox_renamed = xbox_cache && custom_edition_cache_xbox_renamed(name);
		multiplayer = !xbox_cache && custom_edition_enabled && custom_edition_cache_multiplayer(name);
		/* (a campaign map: the campaign's level list's) */
		campaign = !xbox_cache && !multiplayer && custom_edition_enabled && custom_edition_cache_campaign(name);
		/* (port: a Halo 2 multiplayer map, the player's own MCC or Xbox file,
		which h2_level.c converts as it loads: halo2_multiplayer_map) */
		halo2 = !xbox_cache && !multiplayer && !campaign && !csstrcasecmp(extension, "map") && halo2_multiplayer_map(name);
		/* (port: a Halo 3 multiplayer map, the player's own MCC file,
		played as a direct level: halo3_multiplayer_map) */
		halo3 = !xbox_cache && !multiplayer && !campaign && !halo2 && !csstrcasecmp(extension, "map") &&
			halo3_multiplayer_map(name);
		multiplayer = multiplayer || halo2 || halo3;
		if (date)
		{
			remembered = &remembered_map_files[next_remembered_map_file];
			next_remembered_map_file = (short)((next_remembered_map_file + 1) % MAXIMUM_REMEMBERED_MAP_FILES);
			csmemset(remembered, 0, sizeof(*remembered));
			remembered->hash = map_file_hash(name, extension);
			remembered->date = *date;
			remembered->custom_edition_enabled = custom_edition_enabled;
			remembered->xbox_cache = xbox_cache;
			remembered->xbox_renamed = xbox_renamed;
			remembered->multiplayer = multiplayer;
			remembered->campaign = campaign;
			remembered->halo2 = halo2;
			remembered->halo3 = halo3;
		}
	}
	if (!xbox_cache && !multiplayer && !campaign)
	{
		return;
	}
	if (csstrlen(name) > MAXIMUM_MAP_NAME_LENGTH)
	{
		error(
			_error_silent,
			"custom edition: the map '%s' is not in a level list: its name is longer than %d characters",
			name,
			MAXIMUM_MAP_NAME_LENGTH);
		return;
	}
	if (globals->map_count == MAXIMUM_CUSTOM_EDITION_MAPS)
	{
		error(
			_error_silent,
			"custom edition: the map '%s' is not in a level list, which hold %d of them",
			name,
			MAXIMUM_CUSTOM_EDITION_MAPS);
		return;
	}

	map = &globals->maps[globals->map_count++];
	csmemset(map, 0, sizeof(*map));
	map->xbox_cache = xbox_cache;
	map->xbox_renamed = xbox_renamed;
	map->campaign = campaign;
	map->halo2 = halo2;
	map->halo3 = halo3;
	csstrcpy(map->name, name);
	if (campaign)
	{
		csprintf(map->level_name, "%s%s", CUSTOM_EDITION_LEVEL_NAME_PREFIX, name);
	}
	else
	{
		csprintf(map->level_name, LEVEL_NAME_FORMAT, name, name);
	}
	display_name_make(name, map->display_name);
	if (halo2)
	{
		halo2_display_name(name, map->display_name);
	}
	if (halo3)
	{
		halo3_display_name(name, map->display_name);
	}
	custom_edition_map_description_read(map, remembered, description_listed, description_date);

	return;
}

/* the multiplayer maps first, then the campaign maps, each in the order of
their names */
static int custom_edition_map_compare(
	void const *first,
	void const *second)
{
	struct custom_edition_map const *first_map = first;
	struct custom_edition_map const *second_map = second;

	if (first_map->campaign != second_map->campaign)
	{
		return first_map->campaign ? 1 : -1;
	}
	/* (port: Halo 3's multiplayer maps after every other - the classic
	level list ends before them, custom_edition_maps_halo3_count) */
	if (!first_map->campaign && first_map->halo3 != second_map->halo3)
	{
		return first_map->halo3 ? 1 : -1;
	}
	/* (port: MCC's own multiplayer maps first, in their order) */
	if (!first_map->campaign && first_map->mcc != second_map->mcc)
	{
		return first_map->mcc ? -1 : 1;
	}
	if (!first_map->campaign && first_map->mcc)
	{
		return first_map->mod_order - second_map->mod_order;
	}
	/* (1.2.0 menu round 3: Halo 2's maps after all of Halo CE's, so that
Classic+'s list - Halo CE's maps alone - is the list without its end:
custom_edition_maps_level_list_halo1_count) */
	if (first_map->halo2 != second_map->halo2)
	{
		return first_map->halo2 ? 1 : -1;
	}
	/* (the mods' maps last, in their order) */
	if (first_map->mod != second_map->mod)
	{
		return first_map->mod ? 1 : -1;
	}
	if (first_map->mod)
	{
		return first_map->mod_order - second_map->mod_order;
	}

	return (int)csstrcasecmp(first_map->name, second_map->name);
}

/* (port) Appends the words of `text` to `description` (`*length`
characters of it so far) in lines of MOD_DESCRIPTION_LINE_LENGTH, while
there are fewer than MOD_DESCRIPTION_LINES of them (`*lines`). */
static void mod_description_append(
	wchar_t *description,
	short *length,
	short *lines,
	char const *text)
{
	short line_length = 0;

	while (*text && *lines < MOD_DESCRIPTION_LINES)
	{
		short word_length = 0;
		short index;

		while (*text == ' ')
		{
			text++;
		}
		while (text[word_length] && text[word_length] != ' ')
		{
			word_length++;
		}
		if (!word_length)
		{
			break;
		}
		if (line_length && line_length + 1 + word_length > MOD_DESCRIPTION_LINE_LENGTH)
		{
			if (*lines + 1 >= MOD_DESCRIPTION_LINES || *length + 2 > MAXIMUM_DESCRIPTION_LENGTH)
			{
				break;
			}
			description[(*length)++] = '\r';
			description[(*length)++] = '\n';
			(*lines)++;
			line_length = 0;
		}
		else if (line_length && *length < MAXIMUM_DESCRIPTION_LENGTH)
		{
			description[(*length)++] = ' ';
			line_length++;
		}
		for (index = 0; index < word_length && *length < MAXIMUM_DESCRIPTION_LENGTH; index++)
		{
			description[(*length)++] = (wchar_t)(unsigned char)text[index];
		}
		line_length += word_length;
		text += word_length;
	}
	description[*length] = 0;

	return;
}

/* (port) Adds the mods' maps (custom_edition_mods.c), looked for anew, as
campaign maps: each mod map not turned off (HALO_MAPS_DISABLED), named by
its title, described by its mod's title and its own description. */
static void custom_edition_mods_maps_add(
	void)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short count = custom_edition_mods_look_for();
	short index;

	for (index = 0; index < count; index++)
	{
		char const *name = custom_edition_mods_map_name(index);
		char const *title = custom_edition_mods_map_title(index);
		char const *mod_title = custom_edition_mods_map_mod_title(index);
		char const *picture_path = custom_edition_mods_map_picture_path(index);
		struct custom_edition_map *map;
		short length = 0;
		short lines = 0;
		short character;

		if (custom_edition_map_disabled(name))
		{
			error(_error_silent, "custom edition: the map '%s' is turned off (HALO_MAPS_DISABLED)", name);
			continue;
		}
		if (globals->map_count == MAXIMUM_CUSTOM_EDITION_MAPS)
		{
			error(_error_silent, "custom edition: the map '%s' is not in a level list, which hold %d of them", name,
				MAXIMUM_CUSTOM_EDITION_MAPS);
			break;
		}
		/* (1.2.0, owner Nov 11: MCC's files first - with the Xbox's level in the maps folder too, the Xbox name
		already plays MCC's copy (custom_edition_cache_campaign_level_translate), so MCC's own entry would be the
		same level twice; paths.content_prefer "xbox" keeps both) */
		{
			char mcc_stem[MCC_CONTENT_STEM_BYTES];

			if (mcc_content_name_stem(name, mcc_stem) == _mcc_content_campaign && !custom_edition_cache_prefer_xbox() &&
				map_check(mcc_stem, NULL, 0) != _map_check_missing)
			{
				error(_error_silent, "custom edition: MCC's campaign '%s' is not listed twice: the Xbox name plays MCC's copy", name);
				continue;
			}
		}
		map = &globals->maps[globals->map_count++];
		csmemset(map, 0, sizeof(*map));
		map->campaign = TRUE;
		map->mod = TRUE;
		map->mod_order = index;
		csstrcpy(map->name, name);
		/* (port: MCC's own campaign map, mcc_content.h: the stock level's
		picture) */
		{
			char mcc_stem[MCC_CONTENT_STEM_BYTES];

			map->mcc = mcc_content_name_stem(name, mcc_stem) == _mcc_content_campaign;
			map->mcc_frame = (short)(map->mcc ? mcc_content_picture_frame(mcc_stem) : -1);
		}
		csprintf(map->level_name, "%s%s", CUSTOM_EDITION_MODS_LEVEL_NAME_PREFIX, name);
		if (picture_path && csstrlen(picture_path) < (long)sizeof(map->picture_path))
		{
			csstrcpy(map->picture_path, picture_path);
		}
		if (title && title[0])
		{
			for (character = 0; title[character] && character < MAXIMUM_DISPLAY_NAME_LENGTH; character++)
			{
				map->display_name[character] = (wchar_t)(unsigned char)title[character];
			}
			map->display_name[character] = 0;
		}
		else
		{
			display_name_make(name, map->display_name);
		}
		mod_description_append(map->description, &length, &lines, mod_title && mod_title[0] ? mod_title : name);
		if (lines + 2 < MOD_DESCRIPTION_LINES && length + 4 <= MAXIMUM_DESCRIPTION_LENGTH)
		{
			map->description[length++] = '\r';
			map->description[length++] = '\n';
			map->description[length++] = '\r';
			map->description[length++] = '\n';
			map->description[length] = 0;
			lines += 2;
			mod_description_append(map->description, &length, &lines, custom_edition_mods_map_description(index));
		}
	}

	return;
}

/* (port) Adds the multiplayer maps of the Halo content folder (Halo CE
content MCC files, mcc_content.h): each stock multiplayer map whose file
there is a Halo: CE Anniversary cache of a multiplayer scenario, not turned
off (HALO_MAPS_DISABLED), as mcc_<map>, "Blood Gulch (MCC)". */
enum { REMEMBERED_MCC_MAPS = 48 };

static void mcc_multiplayer_maps_add(
	void)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short added = 0;
	int index;
	char const *stem;
	/* (each map file's date, by the folder's listing: a map not written
	since the look before is not opened again - its loader and scenario
	read once, remembered here; one the listing lacks (a folder read
	through from another app's) is looked at as before) */
	static struct
	{
		unsigned long hash;
		FILETIME date;
		boolean custom_edition_enabled;
		boolean playable;
	} remembered[REMEMBERED_MCC_MAPS];
	static short next_remembered;
	static struct
	{
		unsigned long hash;
		FILETIME date;
	} listed[REMEMBERED_MCC_MAPS];
	short listed_count = 0;

	{
		WIN32_FIND_DATAA data;
		HANDLE find = FindFirstFileA(MCC_CONTENT_MAPS_DIRECTORY "*.map", &data);

		if (find != INVALID_HANDLE_VALUE)
		{
			do
			{
				char *dot = strrchr(data.cFileName, '.');
				char file_stem[MAXIMUM_FILENAME_LENGTH + 1];

				if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !dot || dot - data.cFileName > MAXIMUM_FILENAME_LENGTH ||
					listed_count == REMEMBERED_MCC_MAPS)
				{
					continue;
				}
				csmemcpy(file_stem, data.cFileName, (size_t)(dot - data.cFileName));
				file_stem[dot - data.cFileName] = 0;
				listed[listed_count].hash = map_file_hash(file_stem, "map");
				listed[listed_count].date = data.ftLastWriteTime;
				listed_count++;
			} while (FindNextFileA(find, &data));
			CloseHandle(find);
		}
	}

	for (index = 0; (stem = mcc_content_multiplayer_stem(index)) != NULL; index++)
	{
		struct custom_edition_map *map;
		char name[MCC_CONTENT_NAME_BYTES];
		char title[MAXIMUM_DISPLAY_NAME_LENGTH + 1];
		short character;

		csprintf(name, "%s%s", MCC_CONTENT_NAME_PREFIX, stem);
		if (custom_edition_map_disabled(name))
		{
			error(_error_silent, "custom edition: the map '%s' is turned off (HALO_MAPS_DISABLED)", name);
			continue;
		}
		if (globals->map_count == MAXIMUM_CUSTOM_EDITION_MAPS)
		{
			break;
		}
		/* (its file there: the loader its header asks for Halo CE's, and read
		as that loader reads it: custom_edition_cache.c) */
		{
			char path[MAXIMUM_FILENAME_LENGTH + 1];
			unsigned long hash = map_file_hash(stem, "map");
			boolean custom_edition_enabled = halo_custom_edition_enabled();
			short listed_index, remembered_index = NONE;
			boolean playable;

			for (listed_index = 0; listed_index < listed_count && listed[listed_index].hash != hash; listed_index++)
			{
			}
			if (listed_index < listed_count)
			{
				short k;

				for (k = 0; k < REMEMBERED_MCC_MAPS; k++)
				{
					if (remembered[k].hash == hash && remembered[k].custom_edition_enabled == custom_edition_enabled &&
						!csmemcmp(&remembered[k].date, &listed[listed_index].date, sizeof(FILETIME)))
					{
						remembered_index = k;
						break;
					}
				}
			}
			if (remembered_index != NONE)
			{
				playable = remembered[remembered_index].playable;
			}
			else
			{
				playable = mcc_content_map_path(stem, path, sizeof(path)) &&
					custom_edition_cache_content_loader(path, NULL) == _content_library_loader_halo1 &&
					custom_edition_cache_multiplayer(name);
				if (listed_index < listed_count)
				{
					remembered_index = next_remembered;
					next_remembered = (short)((next_remembered + 1) % REMEMBERED_MCC_MAPS);
					remembered[remembered_index].hash = hash;
					remembered[remembered_index].date = listed[listed_index].date;
					remembered[remembered_index].custom_edition_enabled = custom_edition_enabled;
					remembered[remembered_index].playable = playable;
				}
			}
			if (!playable)
			{
				continue;
			}
		}
		map = &globals->maps[globals->map_count++];
		csmemset(map, 0, sizeof(*map));
		map->mcc = TRUE;
		map->mod_order = (short)index;
		map->mcc_frame = (short)mcc_content_picture_frame(stem);
		csstrcpy(map->name, name);
		csprintf(map->level_name, LEVEL_NAME_FORMAT, name, name);
		/* (MCC's copy of an Xbox map "(MCC)", told from the Xbox's beside it -
		an MCC-only install shows it in the Xbox map's place, under the Xbox's
		name: custom_edition_maps_level_list -; MCC's own maps, Halo PC's
		Danger Canyon and the rest, under their own names) */
		if (xbox_level_stock(stem))
			snprintf(title, sizeof(title), "%s (MCC)", mcc_content_title(stem));
		else
			snprintf(title, sizeof(title), "%s", mcc_content_title(stem));
		for (character = 0; title[character]; character++)
		{
			map->display_name[character] = (wchar_t)(unsigned char)title[character];
		}
		map->display_name[character] = 0;
		ustrncpy(map->description, TW(L"Your MCC files'\r\nown map."),
			MAXIMUM_DESCRIPTION_LENGTH);
		map->description[MAXIMUM_DESCRIPTION_LENGTH] = 0;
		added++;
	}
	error(_error_silent, "mcc: %d multiplayer maps of the Halo content folder's halo1", added);

	return;
}

/* (port) Says what the Halo content folder holds, game by game (mcc_content.h's
table): each game folder with maps, how many map files, and whether this
build has their loader (those without one are not listed). */
static void content_library_games_say(
	void)
{
	int index;
	struct content_library_game const *game;

	for (index = 0; (game = content_library_game_get(index)) != NULL; index++)
	{
		char pattern[MAXIMUM_FILENAME_LENGTH + 1];
		WIN32_FIND_DATAA data;
		HANDLE find;
		short files = 0;

		csprintf(pattern, "%s%s\\maps\\*.map", MCC_CONTENT_ROOT, game->folder);
		find = FindFirstFileA(pattern, &data);
		if (find == INVALID_HANDLE_VALUE)
		{
			continue;
		}
		do
		{
			files++;
		} while (FindNextFileA(find, &data));
		CloseHandle(find);
		error(_error_silent, "content: %s (%s): %d map files, %s", game->title, game->folder, files,
			game->loader != _content_library_loader_none ? "played by this build" : "no loader in this build yet: not listed");
	}

	return;
}

static void custom_edition_maps_look_for(
	void)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	struct file_reference directory;
	struct file_reference file;
	struct file_last_modification_date date;
	char name[MAXIMUM_FILENAME_LENGTH + 1];
	char extension[MAXIMUM_FILENAME_LENGTH + 1];
	short listed_count = 0;
	short index;

	custom_edition_maps_forget();
	globals->looked_for = TRUE;
	globals->looked_for_custom_edition = halo_custom_edition_enabled();
	globals->looked_for_mcc_content = halo_content_library_found();

	file_reference_create_from_path(&directory, cache_files_map_directory(), TRUE);
	find_files_start(0, &directory);
	/* the maps and their description files listed first (a map's own is
	then known to be there or not), each with when it was last written; a
	name too long to list is looked at as it is found */
	while (find_files_next(&file, &date))
	{
		file_reference_get_name(&file, FLAG(_name_filename_bit), name);
		file_reference_get_name(&file, FLAG(_name_extension_bit), extension);
		if (csstrcasecmp(extension, "map") && csstrcasecmp(extension, "yelo") && csstrcasecmp(extension, "txt"))
		{
			continue;
		}
		if (csstrlen(name) < LISTED_NAME_BYTES && csstrlen(extension) < (long)sizeof(listed_files[0].extension) &&
			listed_count < MAXIMUM_LISTED_FILES)
		{
			csstrcpy(listed_files[listed_count].name, name);
			csstrcpy(listed_files[listed_count].extension, extension);
			listed_files[listed_count].date = date;
			listed_count++;
		}
		else if (csstrcasecmp(extension, "txt"))
		{
			custom_edition_map_add(name, extension, NULL, FALSE, NULL);
		}
	}
	for (index = 0; index < listed_count; index++)
	{
		struct file_last_modification_date const *description_date = NULL;
		boolean description_listed = TRUE;
		short other;

		if (!csstrcasecmp(listed_files[index].extension, "txt"))
		{
			continue;
		}
		for (other = 0; other < listed_count; other++)
		{
			if (!csstrcasecmp(listed_files[other].extension, "txt") &&
				!csstrcasecmp(listed_files[other].name, listed_files[index].name))
			{
				/* (one named in another case than the map: read as
				before, by the map's name) */
				if (csstrcmp(listed_files[other].name, listed_files[index].name) ||
					csstrcmp(listed_files[other].extension, "txt"))
				{
					description_listed = FALSE;
				}
				description_date = &listed_files[other].date;
				break;
			}
		}
		custom_edition_map_add(
			listed_files[index].name,
			listed_files[index].extension,
			&listed_files[index].date,
			description_listed,
			description_listed ? description_date : NULL);
	}
	/* (port: Halo 2's own folder's multiplayer maps, h2_level.h's
	H2_MAPS_FOLDER - listed as Halo 2's alone, never as Halo CE's:
	custom_edition_map_add's halo2_multiplayer_map) */
	{
		WIN32_FIND_DATAA data;
		HANDLE find = FindFirstFileA(H2_MAPS_FOLDER "*.map", &data);

		if (find != INVALID_HANDLE_VALUE)
		{
			do
			{
				char *dot = strrchr(data.cFileName, '.');

				if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !dot || dot == data.cFileName ||
					dot - data.cFileName > MAXIMUM_FILENAME_LENGTH)
				{
					continue;
				}
				csmemcpy(name, data.cFileName, (size_t)(dot - data.cFileName));
				name[dot - data.cFileName] = 0;
				/* (with its listing's date: a map not written since the last
				look is not opened again - remembered_map_files, as the maps
				folder's are -; a Halo 2 map's description, the maps folder's
				<name>.txt, by that folder's listing, not looked for with an
				open each: ~7 s of a Vita's look with 25 of them, an insider.5
				tester's, each lobby's opening) */
				{
					struct file_last_modification_date map_date;
					struct file_last_modification_date const *description_date = NULL;
					boolean description_listed = TRUE;
					short other;

					csmemset(&map_date, 0, sizeof(map_date));
					csmemcpy(map_date.data, &data.ftLastWriteTime, MIN(sizeof(map_date.data), sizeof(data.ftLastWriteTime)));
					for (other = 0; other < listed_count; other++)
					{
						if (!csstrcasecmp(listed_files[other].extension, "txt") && !csstrcasecmp(listed_files[other].name, name))
						{
							if (csstrcmp(listed_files[other].name, name) || csstrcmp(listed_files[other].extension, "txt"))
								description_listed = FALSE;
							description_date = &listed_files[other].date;
							break;
						}
					}
					if (custom_edition_map_halo2_multiplayer_dated(name, &map_date))
					{
						custom_edition_map_add(name, "map", &map_date, description_listed,
							description_listed ? description_date : NULL);
					}
				}
			} while (FindNextFileA(find, &data));
			CloseHandle(find);
		}
	}
	/* (h3up: Halo 3's own folder's multiplayer maps, h3_level.h's
	H3_MAPS_FOLDER - with HALO_H3_LEVELS on alone; listed as Halo 3's:
	custom_edition_map_add's halo3_multiplayer_map. Its shared.map and
	campaign.map hold no scenario: halo3_multiplayer_map says no) */
	if (h3_level_direct_enabled())
	{
		WIN32_FIND_DATAA data;
		HANDLE find = FindFirstFileA(H3_MAPS_FOLDER "*.map", &data);

		if (find != INVALID_HANDLE_VALUE)
		{
			do
			{
				char *dot = strrchr(data.cFileName, '.');
				struct file_last_modification_date map_date;

				if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || !dot || dot == data.cFileName ||
					dot - data.cFileName > MAXIMUM_FILENAME_LENGTH)
				{
					continue;
				}
				csmemcpy(name, data.cFileName, (size_t)(dot - data.cFileName));
				name[dot - data.cFileName] = 0;
				if (!csstrcasecmp(name, "shared") || !csstrcasecmp(name, "campaign"))
					continue;
				csmemset(&map_date, 0, sizeof(map_date));
				csmemcpy(map_date.data, &data.ftLastWriteTime, MIN(sizeof(map_date.data), sizeof(data.ftLastWriteTime)));
				custom_edition_map_add(name, "map", &map_date, FALSE, NULL);
			} while (FindNextFileA(find, &data));
			CloseHandle(find);
		}
	}
	/* (port: the mods' maps, Halo: CE Anniversary campaign maps, which PC
	maps turns on too; and MCC's own, which the Halo content folder does,
	mcc_content.h) */
	platform_mcc_root_forget();
	if (halo_content_library_found())
	{
		content_library_games_say();
		mcc_multiplayer_maps_add();
	}
	if (halo_custom_edition_enabled() || halo_content_library_found())
	{
		custom_edition_mods_maps_add();
	}
	qsort(globals->maps, globals->map_count, sizeof(globals->maps[0]), custom_edition_map_compare);
	for (globals->multiplayer_count = 0;
		globals->multiplayer_count < globals->map_count && !globals->maps[globals->multiplayer_count].campaign;
		globals->multiplayer_count++)
	{
	}
	globals->campaign_count = globals->map_count - globals->multiplayer_count;
	error(
		_error_silent,
		"custom edition: %d multiplayer maps for the level list, %d campaign maps for the campaign's",
		globals->multiplayer_count,
		globals->campaign_count);

	return;
}

/* The picture of `map` as a texture, or NULL when it has none that can be
shown (which is logged). */
static struct bitmap_data *custom_edition_map_picture_read(
	struct custom_edition_map const *map)
{
	char path[MAXIMUM_FILENAME_LENGTH + 1];
	struct bmp_file_picture picture;
	enum bmp_file_status status;
	struct bitmap_data *bitmap = NULL;
	uint8_t *file = NULL;
	/* (port: a PNG's bitmap, png_files.c's memory) */
	uint8_t *converted = NULL;
	FILE *stream;
	long size = 0;

	if (map->mod)
	{
		/* (port: a mod map's, beside it in the mods folder, or none) */
		if (!map->picture_path[0])
		{
			return NULL;
		}
		csstrcpy(path, map->picture_path);
	}
	else
	{
		csprintf(path, "%s%s%s", cache_files_map_directory(), map->name, PICTURE_EXTENSION);
	}
	stream = fopen(path, "rb");
	/* (port: a PNG beside the map when it has no Windows bitmap - a Halo 2
	map's picture the player put there) */
	if (!stream && !map->mod)
	{
		csprintf(path, "%s%s.png", cache_files_map_directory(), map->name);
		stream = fopen(path, "rb");
	}
	if (!stream)
	{
		return NULL;
	}
	if (fseek(stream, 0, SEEK_END) == 0 &&
		(size = ftell(stream)) >= 0 &&
		size <= (map->mod ? MAXIMUM_MOD_PICTURE_FILE_BYTES : MAXIMUM_PICTURE_FILE_BYTES) &&
		fseek(stream, 0, SEEK_SET) == 0)
	{
		/* one more byte, so that an empty file is not a failed allocation */
		file = malloc((size_t)size + 1);
		if (file && fread(file, 1, (size_t)size, stream) != (size_t)size)
		{
			free(file);
			file = NULL;
		}
	}
	fclose(stream);
	if (!file)
	{
		error(_error_silent, "custom edition: the picture '%s' could not be read", path);
		return NULL;
	}
	/* (port: a mod map's PNG, made a bitmap first, png_files.c) */
	if (csstrlen(path) > 4 && !csstrcasecmp(path + csstrlen(path) - 4, ".png"))
	{
		uint32_t converted_size;
		enum png_file_status png_status = png_file_to_bitmap(file, (uint32_t)size, &converted, &converted_size);

		free(file);
		file = NULL;
		if (png_status != _png_file_status_ok)
		{
			error(_error_silent, "custom edition: the picture '%s' cannot be shown: %s", path, png_file_status_describe(png_status));
			return NULL;
		}
		size = (long)converted_size;
	}

	status = bmp_file_open(converted ? converted : file, (uint32_t)size, &picture);
	if (status == _bmp_file_status_ok)
	{
		bitmap = bitmap_2d_new(PICTURE_TEXTURE_SIZE, PICTURE_TEXTURE_SIZE, 0, _bitmap_format_a8r8g8b8);
		if (bitmap && bitmap->base_address)
		{
			bmp_file_fit(
				converted ? converted : file,
				&picture,
				LEVEL_PICTURE_SHAPE_WIDTH,
				LEVEL_PICTURE_SHAPE_HEIGHT,
				PICTURE_TEXTURE_SIZE,
				PICTURE_TEXTURE_SIZE,
				bitmap->base_address);
			bitmap_rebuild(bitmap);
		}
		if (bitmap && !bitmap->hardware_format)
		{
			bitmap_delete(bitmap);
			bitmap = NULL;
		}
	}
	else
	{
		error(_error_silent, "custom edition: the picture '%s' cannot be shown: %s", path, bmp_file_status_describe(status));
	}
	if (file)
	{
		free(file);
	}
	png_file_bitmap_free(converted);

	return bitmap;
}

/* the map shown with `display_index`, or NULL */
static struct custom_edition_map *custom_edition_map_get(
	short display_index)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short map_index = display_index - FIRST_DISPLAY_INDEX;
	short campaign_index = display_index - FIRST_CAMPAIGN_DISPLAY_INDEX;

	if (campaign_index >= 0 && campaign_index < globals->campaign_count)
	{
		return &globals->maps[globals->multiplayer_count + campaign_index];
	}

	return map_index >= 0 && map_index < globals->multiplayer_count ? &globals->maps[map_index] : NULL;
}

/* the display index of the map at `map_index` in the maps array */
static short custom_edition_map_display_index(
	short map_index)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;

	return globals->maps[map_index].campaign ?
		FIRST_CAMPAIGN_DISPLAY_INDEX + map_index - globals->multiplayer_count :
		FIRST_DISPLAY_INDEX + map_index;
}

/* ---------- public code */

char **custom_edition_maps_level_list(
	char **xbox_levels,
	short xbox_level_count,
	short *level_count)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short level_index;
	short map_index;

	globals->xbox_level_count = MIN(xbox_level_count, MAXIMUM_XBOX_LEVELS);
	for (level_index = 0; level_index < globals->xbox_level_count; level_index++)
	{
		globals->levels[level_index] = xbox_levels[level_index];
	}
	/* (looked for again each time the list opens, but not while a map copy
	is under way, when every file call of the look waits on the Vita for
	the memory card behind the copy: a host's lobby precaches the map it
	chose, and its map picker opened again then. The maps found last stand,
	unless the setting has changed or the maps were said to have: a map share
	download, the mod manager, custom_edition_maps_look_again) */
	if (!globals->looked_for || !cache_files_precache_in_progress() ||
		globals->looked_for_custom_edition != halo_custom_edition_enabled() ||
		globals->looked_for_mcc_content != halo_content_library_found())
	{
		custom_edition_maps_look_for();
	}
	/* (port: an install from MCC alone - the Vita's Setup, automatic mode;
	the recommended one - has none of the Xbox's multiplayer maps: each Xbox
	level whose MCC copy is there (map_check_use_mcc: first, 1.2.0; with paths.content_prefer "xbox" only when its file is not,
	as Forge, Command and FIREFIGHT play it) is that copy, in the Xbox
	level's place - its name, picture and description the Xbox's -, and the
	copy is not listed again after them; the Xbox layout's list is as it was) */
	{
		boolean taken[MAXIMUM_CUSTOM_EDITION_MAPS];
		short substituted = 0;

		csmemset(taken, 0, sizeof(taken));
		for (level_index = 0; level_index < globals->xbox_level_count; level_index++)
		{
			char mcc_level[64];

			if (!globals->levels[level_index] || !map_check_use_mcc(globals->levels[level_index], mcc_level, sizeof(mcc_level)))
			{
				continue;
			}
			for (map_index = 0; map_index < globals->multiplayer_count; map_index++)
			{
				if (!taken[map_index] && globals->maps[map_index].mcc && !csstrcasecmp(globals->maps[map_index].level_name, mcc_level))
				{
					break;
				}
			}
			if (map_index == globals->multiplayer_count)
			{
				continue;
			}
			taken[map_index] = TRUE;
			csstrcpy(globals->list_levels[level_index], mcc_level);
			globals->levels[level_index] = globals->list_levels[level_index];
			substituted++;
		}
		globals->list_count = 0;
		for (map_index = 0; map_index < globals->multiplayer_count; map_index++)
		{
			if (taken[map_index])
			{
				continue;
			}
			globals->list_maps[globals->list_count] = map_index;
			globals->levels[globals->xbox_level_count + globals->list_count] = globals->maps[map_index].level_name;
			globals->list_count++;
		}
		if (substituted)
		{
			error(_error_silent, "custom edition: %d of the Xbox's levels are MCC's copies (their files not in the maps folder)",
				substituted);
		}
	}
	*level_count = globals->xbox_level_count + globals->list_count;
	{
		/* (port: the custom maps it offers, said - those turned off in the
		mod manager are not among them) */
		char names[256];
		long length = 0;

		names[0] = 0;
		for (map_index = 0; map_index < globals->multiplayer_count && length < (long)sizeof(names) - 1; map_index++)
		{
			length += snprintf(names + length, sizeof(names) - (size_t)length, "%s%s", map_index ? ", " : "",
				globals->maps[map_index].name);
		}
		error(_error_silent, "custom edition: the multiplayer level list: %d Xbox levels, then %s", globals->xbox_level_count,
			globals->multiplayer_count ? names : "no custom map");
	}

	return globals->levels;
}

/* (1.2.0 menu round 3, owner Nov 8: Classic+ plays Halo CE's maps alone,
the Halo 2 menu Halo 2's, ElDewrito every game's) the level list's count
without Halo 2's maps, which are its last (custom_edition_map_compare):
the Xbox's multiplayer map list's while the Menu style is Classic+ */
short custom_edition_maps_level_list_halo1_count(
	short level_count)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short count = level_count;

	while (count > globals->xbox_level_count && count - globals->xbox_level_count <= globals->multiplayer_count &&
		globals->maps[count - globals->xbox_level_count - 1].halo2)
	{
		count--;
	}
	return count;
}

short custom_edition_maps_level_display_index(
	short level_index)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short list_index = level_index - globals->xbox_level_count;

	return list_index >= 0 && list_index < globals->list_count ? FIRST_DISPLAY_INDEX + globals->list_maps[list_index] :
		level_index;
}

/* (port, h3/direct-level) how many of the level list's multiplayer maps are
Halo 3's: its last (custom_edition_map_compare) - the classic level list
ends before them (ui_widget_event_handler_functions.c) */
short custom_edition_maps_halo3_count(
	void)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short map_index, count = 0;

	for (map_index = 0; map_index < globals->multiplayer_count; map_index++)
	{
		count += globals->maps[map_index].halo3 ? 1 : 0;
	}
	return count;
}

short custom_edition_maps_level_kind(
	short level_index)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short list_index = level_index - globals->xbox_level_count;
	struct custom_edition_map const *map;

	if (list_index < 0 || list_index >= globals->list_count)
	{
		return _custom_edition_maps_kind_halo1;
	}
	map = &globals->maps[globals->list_maps[list_index]];
	if (map->halo2)
	{
		return _custom_edition_maps_kind_halo2;
	}
	if (map->halo3)
	{
		return _custom_edition_maps_kind_halo3;
	}
	if (map->mod)
	{
		return _custom_edition_maps_kind_mod;
	}
	/* (MCC's own copies of the stock maps: Halo CE's) */
	if (map->mcc)
	{
		return _custom_edition_maps_kind_halo1;
	}

	return _custom_edition_maps_kind_custom;
}

short custom_edition_maps_display_index(
	char const *level_name)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	char const *name = tag_name_strip_path(level_name);
	short map_index;

	/* (an Xbox level's name is never a custom map's, custom_edition_map_add:
	answered without looking at the maps folder. A join's check asks of the
	host's map (cache_files_map_plays_multiplayer), and the first ask looked
	at every file of the folder on the game thread, an insider.10 tester's
	126 file calls and 0.4 s as it joined a Damnation game) */
	if (!name[0] || xbox_level_named(name))
	{
		return NONE;
	}
	if (!globals->looked_for)
	{
		custom_edition_maps_look_for();
	}
	for (map_index = 0; map_index < globals->map_count; map_index++)
	{
		if (!csstrcasecmp(globals->maps[map_index].name, name))
		{
			return custom_edition_map_display_index(map_index);
		}
	}

	return NONE;
}

boolean custom_edition_maps_multiplayer_listed(
	char const *name)
{
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	short map_index;

	if (!name || !name[0] || custom_edition_map_disabled(name) || xbox_level_named(name))
	{
		return FALSE;
	}
	if (!globals->looked_for)
	{
		custom_edition_maps_look_for();
	}
	for (map_index = 0; map_index < globals->multiplayer_count; map_index++)
	{
		if (!csstrcasecmp(globals->maps[map_index].name, name))
		{
			return TRUE;
		}
	}

	return FALSE;
}

wchar_t *custom_edition_maps_name(
	short display_index)
{
	struct custom_edition_map *map = custom_edition_map_get(display_index);

	return map ? map->display_name : NULL;
}

wchar_t *custom_edition_maps_description(
	short display_index)
{
	struct custom_edition_map *map = custom_edition_map_get(display_index);

	return map ? map->description : NULL;
}

struct bitmap_data *custom_edition_maps_picture(
	long bitmap_tag_index,
	short *frame_index)
{
	struct custom_edition_map *map;
	boolean campaign_pictures;

	if (*frame_index < FIRST_DISPLAY_INDEX || bitmap_tag_index == NONE)
	{
		return NULL;
	}
	/* (the multiplayer level pictures, or the campaign's: either list shows
	maps of its own kind, and the lobby a co-op game's campaign map) */
	campaign_pictures = !csstrcasecmp(tag_get_name(bitmap_tag_index), CAMPAIGN_LEVEL_PICTURES_TAG_NAME);
	if (!campaign_pictures && csstrcasecmp(tag_get_name(bitmap_tag_index), LEVEL_PICTURES_TAG_NAME))
	{
		/* (port: a Halo 2 mission's frame on another bitmap - the
		ElDewrito-style lobbies' own picture widgets -: its picture all the
		same, the widget's first frame when it has none) */
		if (*frame_index >= H2_MAP_PICTURE_FIRST_FRAME && *frame_index < H2_MAP_PICTURE_FIRST_FRAME + H2_MAP_PICTURE_SLOTS)
		{
			struct bitmap_data *picture = NULL;

			h2_map_picture_for_frame(*frame_index, &picture);
			*frame_index = 0;
			return picture;
		}
		return NULL;
	}

	/* (port: a Halo 2 mission's frame, the campaign lobby's card: the
	mission's own map shot, h2_map_picture.c) */
	if (*frame_index >= H2_MAP_PICTURE_FIRST_FRAME && *frame_index < H2_MAP_PICTURE_FIRST_FRAME + H2_MAP_PICTURE_SLOTS)
	{
		struct bitmap_data *picture = NULL;

		h2_map_picture_for_frame(*frame_index, &picture);
		*frame_index = campaign_pictures ? UNKNOWN_CAMPAIGN_LEVEL_FRAME : UNKNOWN_LEVEL_FRAME;
		return picture;
	}
	map = custom_edition_map_get(*frame_index);
	*frame_index = campaign_pictures ? UNKNOWN_CAMPAIGN_LEVEL_FRAME : UNKNOWN_LEVEL_FRAME;
	if (!map)
	{
		return NULL;
	}
	/* (port: a Halo 2 map's own picture, read from the player's map file
	and kept - h2_map_picture.c; none: the unknown map's frame) */
	if (map->halo2)
	{
		return h2_map_picture_get(map->name, map->campaign, NULL, NULL);
	}
	/* (port: MCC's own map: its stock level's frame of the pictures of its
	own kind, when it has one) */
	if (map->mcc)
	{
		if (map->mcc_frame >= 0 && map->campaign == campaign_pictures)
		{
			*frame_index = map->mcc_frame;
		}
		return NULL;
	}
	if (!map->picture_read)
	{
		map->picture = custom_edition_map_picture_read(map);
		map->picture_read = TRUE;
	}

	return map->picture;
}


/* whether the maps folder's name.map is a Halo 2 map (MCC's or the
Xbox's), which h2_level.c makes a level of on this machine */
/* (perf) the answer for a name kept 2 s: player_looks_update asked every
frame of a game, and the host's network code every tick - each a file opened
and its header read (on the Vita the path's folders scanned and the card
read, milliseconds a frame). A map file that appears is seen within 2 s. */
#include <pthread.h>
unsigned long long vita_host_time_us(void);
extern unsigned long halo_map_generation;
/* (h2_level.c: HALO_MAP_PROBE_CACHE=0 for the A/B; an entry holds 2 s and
through a game) */
boolean h2_map_probe_cache_enabled(void);
boolean h2_map_probe_cache_entry_holds(unsigned long long asked_us, unsigned long generation, unsigned long long now);
enum { HALO2_LEVEL_MAP_CACHE_ENTRIES = 8 };
static struct
{
	char name[64];
	unsigned long long asked_us;
	unsigned long generation;
	boolean halo2;
} halo2_level_map_cache[HALO2_LEVEL_MAP_CACHE_ENTRIES];
static pthread_mutex_t halo2_level_map_lock = PTHREAD_MUTEX_INITIALIZER;

static boolean halo2_level_map_probe(
	char const *name)
{
	char file[300];
	short format;

	snprintf(file, sizeof(file), "%s%s.map", h2_maps_directory_of(name), name);
	format = map_format_of_file(file);
	return format == _map_format_halo2_mcc || format == _map_format_halo2_xbox;
}

static boolean halo2_level_map(
	char const *name)
{
	unsigned long long now;
	long k, slot = -1, oldest = 0;
	boolean halo2;

	if (!name || !name[0] || !h2_level_name_plain(name))
		return FALSE;
	if (!h2_map_probe_cache_enabled() || strlen(name) >= sizeof(halo2_level_map_cache[0].name))
		return halo2_level_map_probe(name);
	now = vita_host_time_us();
	pthread_mutex_lock(&halo2_level_map_lock);
	for (k = 0; k < HALO2_LEVEL_MAP_CACHE_ENTRIES; k++)
	{
		if (halo2_level_map_cache[k].asked_us && !strcmp(halo2_level_map_cache[k].name, name))
			slot = k;
		if (halo2_level_map_cache[k].asked_us < halo2_level_map_cache[oldest].asked_us)
			oldest = k;
	}
	if (slot >= 0 && h2_map_probe_cache_entry_holds(halo2_level_map_cache[slot].asked_us, halo2_level_map_cache[slot].generation, now))
	{
		halo2 = halo2_level_map_cache[slot].halo2;
		pthread_mutex_unlock(&halo2_level_map_lock);
		return halo2;
	}
	pthread_mutex_unlock(&halo2_level_map_lock);
	halo2 = halo2_level_map_probe(name);
	pthread_mutex_lock(&halo2_level_map_lock);
	if (slot < 0)
		slot = oldest;
	snprintf(halo2_level_map_cache[slot].name, sizeof(halo2_level_map_cache[slot].name), "%s", name);
	halo2_level_map_cache[slot].asked_us = now ? now : 1;
	halo2_level_map_cache[slot].generation = halo_map_generation;
	halo2_level_map_cache[slot].halo2 = halo2;
	pthread_mutex_unlock(&halo2_level_map_lock);
	return halo2;
}

unsigned long custom_edition_maps_network_identity(
	char const *level_name)
{
	char const *name;

	if (!level_name || !level_name[0])
	{
		return 0;
	}
	/* (on the crossplay wire, what map.version means there, OpenCE's since its
	network version 29 (cache_files_map_version, 3e0ba551, CC0): a Custom
	Edition map's (custom_maps\<name>) version, its hash's first 32 bits,
	else 0. This build hosts no
	crossplay game but the network test's stand-in for a PC host
	(network_test.c); the legacy wire's identity below is as it was) */
	if (network_game_record_format_current() == _network_game_record_crossplay)
	{
		struct crossplay_local_map local;
		char file[CROSSPLAY_MAP_FILE_BYTES];

		if (crossplay_map_name_parse(level_name, csstrlen(level_name) + 1, file) != _crossplay_map_kind_custom_edition)
		{
			return 0;
		}
		custom_edition_cache_crossplay_facts(file, 0, &local);
		return local.file == _crossplay_map_file_custom_edition ? local.version : 0;
	}
	name = tag_name_strip_path(level_name);
	/* (a Halo 2 level this machine makes from the player's own MCC map:
	the level it makes, h2_level.c - another player's must be the same) */
	if (halo2_level_map(name))
		return h2_level_network_identity(h2_maps_directory_of(name), name);
	/* (a Halo PC map named as an Xbox level, which this machine plays with
	PC maps on, custom_edition_cache.c: not the Xbox level, and said, so that
	a player with the Xbox map does not load another map than the host's;
	versions before 1.1.0-beta.2 sent 0 and ignored it) */
	if (xbox_level_stock(name))
	{
		return halo_custom_edition_enabled() && custom_edition_cache_is_custom_edition(name) ?
			custom_edition_cache_map_identity(name) : 0;
	}

	return custom_edition_cache_map_identity(name);
}

/* whether the maps folder's name.map is a map of another game (MCC's Halo
2 or Halo 3, the Xbox's Halo 2), which its loader makes playable here from
the player's own file (map_loaders.c, cache_files_windows.c) */
static boolean other_game_map(
	char const *name)
{
	char file[300];
	short format;

	if (!name || !name[0])
		return FALSE;
	snprintf(file, sizeof(file), "%s%s.map", h2_maps_directory_of(name), name);
	format = map_format_of_file(file);
	return format != _map_format_unknown && format != _map_format_halo1;
}

/* (p2p_lobby.c's map titles, the browser's rows: a listing's map, a
peer's words) a Halo 2 level's own title, when the name is a plain file
name (halo2_level_map: never a path) of a Halo 2 map in this machine's maps
folder; else NULL */
static const char *halo2_listing_map_title(
	const char *leaf)
{
	char const *title;

	if (!halo2_level_map(leaf))
	{
		if (getenv("HALO_H2_DEBUG"))
			platform_log("custom maps: listing map '%s': not a Halo 2 map here", leaf ? leaf : "");
		return NULL;
	}
	title = custom_edition_maps_level_title(leaf);
	if (getenv("HALO_H2_DEBUG"))
		platform_log("custom maps: listing map '%s': %s", leaf, title ? title : "(none)");
	return title && title != leaf && strcmp(title, leaf) ? title : NULL;
}

/* (the browser's rows: a Halo 2 level's own title, p2p_lobby.c's hook -
set before the game starts: a joiner from Halo 2's menu browses before the
maps folder's list is ever looked at) */
extern const char *(*p2p_lobby_map_title_hook)(const char *leaf);

/* (... and which Halo 2 games it can join: this machine's compatibility) */
extern int (*p2p_lobby_halo2_compat_hook)(void);

static int halo2_listing_compat(
	void)
{
	return (int)h2_level_network_compat(h2_maps_directory());
}

__attribute__((constructor)) static void halo2_listing_map_title_hook_set(
	void)
{
	p2p_lobby_map_title_hook = halo2_listing_map_title;
	p2p_lobby_halo2_compat_hook = halo2_listing_compat;
}

/* whether a level's name is a Halo 2 level's this machine makes from its
own MCC map (the server's patience with a joiner making it) */
boolean custom_edition_maps_h2_level(
	char const *level_name)
{
	return level_name && halo2_level_map(tag_name_strip_path(level_name));
}

/* (port, h3/sandbox-on-maps) whether a level name (a scenario tag's name,
h3\riverworld, or a map's) is a Halo 3 multiplayer map played as a direct
level (player_looks.c: the Halo 3 Spartan by default on it) */
boolean custom_edition_maps_h3_level(
	char const *level_name)
{
	return level_name && halo3_multiplayer_map(tag_name_strip_path(level_name));
}

boolean custom_edition_maps_h2_level_differs(
	char const *level_name,
	unsigned long host_identity)
{
	char const *name = level_name ? tag_name_strip_path(level_name) : "";
	unsigned long identity;

	if (!halo2_level_map(name))
		return FALSE;
	identity = h2_level_network_identity(h2_maps_directory_of(name), name);
	/* (a host that names no level - none of this project's builds that
	play Halo 2 levels, which all send it -: never played on its word, its
	objects' tags may be another level's) */
	if (!host_identity)
	{
		error(_error_silent, "custom maps: the host plays the Halo 2 level '%s' without saying which: refused", name);
		return TRUE;
	}
	if (identity != host_identity)
	{
		error(_error_silent, "custom maps: this machine's Halo 2 level '%s' (0x%08lX) is not the host's (0x%08lX): "
			"another MCC map, game version or tier", name, identity, host_identity);
		return TRUE;
	}
	error(_error_silent, "custom maps: the host plays the Halo 2 level '%s', made here from this machine's map (the same level)",
		name);
	return FALSE;
}

boolean custom_edition_maps_host_copy_matches(
	char const *level_name,
	unsigned long host_identity,
	boolean *missing)
{
	unsigned long identity = custom_edition_maps_network_identity(level_name);
	char const *name = level_name ? tag_name_strip_path(level_name) : "";

	*missing = FALSE;
	/* (an Xbox level the host plays as one: its copies differ by region,
	and are never compared; this machine's file is checked by
	custom_edition_maps_stock_problem) */
	if (xbox_level_stock(name) && !host_identity)
	{
		return TRUE;
	}
	/* (a Halo PC map named as an Xbox level, the host's: this machine's
	file of that name, whatever it is, against it) */
	if (xbox_level_stock(name))
	{
		identity = custom_edition_cache_map_identity(name);
	}
	/* (a map of another game this machine has - MCC's Halo 2 or Halo 3, the
	Xbox's Halo 2 -, which its loader makes playable here from the
	player's own file, as the host's did from its: map_loaders.c. Its
	copies are not compared: played as this machine's) */
	/* (a Halo 2 level: compared by custom_edition_maps_h2_level_differs) */
	if (halo2_level_map(name))
		return TRUE;
	if (!identity && other_game_map(name))
	{
		error(_error_silent, "custom maps: the host plays '%s', this machine's map of another game: playing this machine's", name);
		return TRUE;
	}
	if (!identity)
	{
		*missing = TRUE;
		error(_error_silent, "custom maps: the host plays '%s', which this machine does not have", name);
		return FALSE;
	}
	if (!host_identity)
	{
		/* a host of a build that does not say which copy it plays */
		error(_error_silent, "custom maps: the host does not say which copy of '%s' it plays; playing this machine's", name);
		return TRUE;
	}
	if (identity != host_identity)
	{
		error(
			_error_silent,
			"custom maps: this machine's '%s' (0x%08lX) is not the host's (0x%08lX)",
			name,
			identity,
			host_identity);
		return FALSE;
	}

	return TRUE;
}

short custom_edition_maps_loadable(
	char const *level_name,
	char *missing,
	long missing_size)
{
	char const *name = level_name ? tag_name_strip_path(level_name) : "";
	char path[MAXIMUM_FILENAME_LENGTH + 1];

	if (missing_size > 0)
	{
		missing[0] = 0;
	}
	/* (port: one of MCC's own maps, mcc_content.h: with the Halo content
	folder, its file there, read as the loader reads it) */
	{
		char mcc_stem[MCC_CONTENT_STEM_BYTES];

		if (mcc_content_name_stem(name, mcc_stem) != _mcc_content_none)
		{
			if (!custom_edition_cache_multiplayer(name))
			{
				error(_error_silent, "custom maps: '%s' is MCC's own map, which this machine cannot load (no Halo content "
					"folder, or not in it)", name);
				return _custom_edition_maps_not_loadable;
			}
			return _custom_edition_maps_loadable;
		}
	}
	/* (an Xbox level's file: the Xbox map's, checked as it is precached,
	custom_edition_maps_stock_problem; or a Halo PC map of that name, which
	loads as the Custom Edition maps below do) */
	if (xbox_level_stock(name) && !custom_edition_cache_is_custom_edition(name))
	{
		return _custom_edition_maps_loadable;
	}
	/* (a map of another game: its loader's, as the host's) */
	if (other_game_map(name))
	{
		return _custom_edition_maps_loadable;
	}
	if (!name[0] || !custom_edition_cache_map_file_path(name, path, sizeof(path)))
	{
		return _custom_edition_maps_not_loadable;
	}
	if (custom_edition_cache_is_custom_edition(name))
	{
		/* (the resource maps first: PC maps on would not make it load) */
		if (custom_edition_cache_missing_resource_maps(name, missing, missing_size))
		{
			error(_error_silent, "custom maps: '%s' needs resource maps not in the maps folder: %s", name, missing);
			return _custom_edition_maps_needs_resource_maps;
		}
		if (!halo_custom_edition_enabled())
		{
			error(_error_silent, "custom maps: '%s' is a Custom Edition map, and PC maps is off", name);
			return _custom_edition_maps_needs_pc_maps;
		}
		return _custom_edition_maps_loadable;
	}
	if (!custom_edition_cache_xbox_multiplayer(name))
	{
		error(_error_silent, "custom maps: '%s' is not a multiplayer map this machine can load", name);
		return _custom_edition_maps_not_loadable;
	}

	return _custom_edition_maps_loadable;
}

boolean custom_edition_maps_stock_problem(
	char const *level_name,
	unsigned long host_identity,
	char *why,
	long why_size)
{
	char const *name = level_name ? tag_name_strip_path(level_name) : "";

	why[0] = 0;
	if (!xbox_level_stock(name) || host_identity)
	{
		return FALSE;
	}
	if (!cache_files_xbox_map_problem(level_name, why, why_size))
	{
		return FALSE;
	}
	error(_error_silent, "custom maps: the host plays the Xbox level '%s', which this machine cannot load: %s", name, why);

	return TRUE;
}

short custom_edition_maps_crossplay_check(
	char const *level_name,
	long level_name_size,
	unsigned long host_version,
	char file[CROSSPLAY_MAP_FILE_BYTES],
	char *why,
	long why_size)
{
	struct crossplay_local_map local;
	short kind = crossplay_map_name_parse(level_name, level_name_size, file);
	short verdict;

	why[0] = 0;
	csmemset(&local, 0, sizeof(local));
	/* (only a name that passed is looked for, and only as a file of the maps
	folder: crossplay_map_name_parse's file name, no folder) */
	if (kind == _crossplay_map_kind_xbox || kind == _crossplay_map_kind_custom_edition)
	{
		custom_edition_cache_crossplay_facts(file, kind == _crossplay_map_kind_custom_edition ? host_version : 0, &local);
		if (kind == _crossplay_map_kind_xbox && crossplay_map_file_is_stock(file) && !host_version)
		{
			local.stock_problem = custom_edition_maps_stock_problem(level_name, 0, why, why_size);
		}
		if (kind == _crossplay_map_kind_custom_edition && local.file == _crossplay_map_file_custom_edition)
		{
			/* (`why` names those missing) */
			local.resource_maps_missing = custom_edition_cache_missing_resource_maps(file, why, why_size);
		}
	}
	verdict = crossplay_map_verdict(kind, file, host_version, &local);
	if (verdict == _crossplay_map_unusable && !why[0])
	{
		snprintf(why, (size_t)why_size, "%s", cache_file_status_describe((enum cache_file_status)local.status));
	}
	if (verdict != _crossplay_map_playable)
	{
		crossplay_map_name_printable(level_name, level_name_size, file);
		error(
			_error_silent,
			"crossplay: the PC host's map '%s' (0x%08lX) is not played here: %s%s%s",
			file,
			host_version,
			crossplay_map_verdict_describe(verdict),
			why[0] ? ": " : "",
			why);
	}
	else if (local.file == _crossplay_map_file_custom_edition)
	{
		error(_error_silent, "crossplay: the PC host's Custom Edition map '%s' (0x%08lX) is this machine's", file, host_version);
		custom_edition_cache_crossplay_map_chosen(file, host_version);
	}

	return verdict;
}

char const *custom_edition_maps_level_title(
	char const *level_name)
{
	char const *name = level_name ? tag_name_strip_path(level_name) : "";
	short index;

#ifdef HALO_LINUX
	{
		/* (a Halo 2 level played from MCC's folder: its own name -
		h2_level.h; Beaver Creek, not this engine's Battle Creek) */
		char const *h2_level_title(char const *maps_directory, char const *name);
		char const *directory = name[0] ? h2_maps_directory_of(name) : cache_files_map_directory();
		char const *title = name[0] && directory ? h2_level_title(directory, name) : NULL;

		if (title)
			return title;
	}
#endif
	for (index = 0; index < NUMBEROF(xbox_level_names); index++)
	{
		if (!csstrcasecmp(name, xbox_level_names[index]))
		{
			return xbox_level_titles[index];
		}
	}

	return name;
}

boolean custom_edition_maps_is_xbox_level(
	char const *name)
{
	return name && xbox_level_stock(name);
}

void custom_edition_maps_look_again(
	void)
{

	custom_edition_maps_globals.looked_for = FALSE;
	/* (and the Xbox levels' files looked at again: map_checks.c; port: and
	MCC's folder looked for again, when none was found) */
	map_checks_forget();
	platform_mcc_root_forget();

	return;
}

void custom_edition_maps_file_forget(
	char const *name)
{
	struct remembered_map_file *remembered;

	while ((remembered = remembered_map_file_find(map_file_hash(name, "map"))) != NULL)
	{
		csmemset(remembered, 0, sizeof(*remembered));
	}
	while ((remembered = remembered_map_file_find(map_file_hash(name, "yelo"))) != NULL)
	{
		csmemset(remembered, 0, sizeof(*remembered));
	}

	return;
}

short custom_edition_maps_campaigns_find(
	void)
{
	custom_edition_maps_look_for();

	return custom_edition_maps_globals.campaign_count;
}

char const *custom_edition_maps_campaign_level_name(
	short campaign_index)
{
	struct custom_edition_map *map = custom_edition_map_get(FIRST_CAMPAIGN_DISPLAY_INDEX + campaign_index);

	return campaign_index >= 0 && map ? map->level_name : NULL;
}

short custom_edition_maps_campaign_display_index(
	short campaign_index)
{
	return campaign_index >= 0 && custom_edition_map_get(FIRST_CAMPAIGN_DISPLAY_INDEX + campaign_index) ?
		FIRST_CAMPAIGN_DISPLAY_INDEX + campaign_index :
		NONE;
}

boolean custom_edition_maps_campaign_level(
	char const *level_name)
{
	return level_name && (main_get_solo_level_from_name(level_name) != NONE || custom_edition_level_name(level_name));
}

char const *custom_edition_maps_campaign_next_level(
	char const *level_name)
{
	enum { FIRST_CAMPAIGN_LEVEL = 13, CAMPAIGN_LEVEL_NAME_LENGTH = 3 };
	struct custom_edition_maps_globals *globals = &custom_edition_maps_globals;
	char next_name[MAXIMUM_MAP_NAME_LENGTH + 1];
	char const *name;
	long length;
	short level_index;
	short map_index;

	/* (port: a mod map's goes on as its campaign lists, custom_edition_mods.c) */
	if (custom_edition_mods_level_name(level_name))
	{
		return custom_edition_mods_next_level(level_name);
	}
	if (!level_name || !custom_edition_level_name(level_name))
	{
		return NULL;
	}
	name = level_name + csstrlen(CUSTOM_EDITION_LEVEL_NAME_PREFIX);
	length = (long)csstrlen(name);
	/* (a prefix, then a campaign level's name, not the last's) */
	if (length <= CAMPAIGN_LEVEL_NAME_LENGTH || length > MAXIMUM_MAP_NAME_LENGTH)
	{
		return NULL;
	}
	for (level_index = FIRST_CAMPAIGN_LEVEL; level_index < NUMBEROF(xbox_level_names) - 1; level_index++)
	{
		if (!csstrcasecmp(name + length - CAMPAIGN_LEVEL_NAME_LENGTH, xbox_level_names[level_index]))
		{
			break;
		}
	}
	if (level_index >= NUMBEROF(xbox_level_names) - 1)
	{
		return NULL;
	}
	csmemcpy(next_name, name, length - CAMPAIGN_LEVEL_NAME_LENGTH);
	csstrcpy(next_name + length - CAMPAIGN_LEVEL_NAME_LENGTH, xbox_level_names[level_index + 1]);
	custom_edition_maps_look_for();
	for (map_index = 0; map_index < globals->map_count; map_index++)
	{
		if (globals->maps[map_index].campaign && !globals->maps[map_index].mod &&
			!csstrcasecmp(globals->maps[map_index].name, next_name))
		{
			return globals->maps[map_index].level_name;
		}
	}

	return NULL;
}

boolean custom_edition_maps_shareable(
	char const *level_name)
{
	char const *name;
	char mcc_stem[MCC_CONTENT_STEM_BYTES];

	if (!level_name || !level_name[0])
	{
		return FALSE;
	}
	name = tag_name_strip_path(level_name);

	/* (turned off since the list was made: HALO_MAPS_DISABLED is the panel's
	switch, read anew; port: a mod's map never, nor a renamed Xbox map's
	copy, which map sharing would know by the name inside it,
	map_share_protocol.c) */
	return !xbox_level_stock(name) &&
		!custom_edition_mods_level_name(level_name) &&
		/* (port: MCC's own maps never, mcc_content.h: the player's own files) */
		mcc_content_name_stem(name, mcc_stem) == _mcc_content_none &&
		(custom_edition_maps_display_index(level_name) == NONE ||
			(!custom_edition_map_get(custom_edition_maps_display_index(level_name))->mod &&
				!custom_edition_map_get(custom_edition_maps_display_index(level_name))->xbox_renamed &&
				!custom_edition_map_get(custom_edition_maps_display_index(level_name))->halo2 &&
				!custom_edition_map_get(custom_edition_maps_display_index(level_name))->halo3)) &&
		!custom_edition_map_disabled(name) &&
		custom_edition_maps_display_index(level_name) != NONE;
}
