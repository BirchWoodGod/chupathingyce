/*
STEAM_PLAN.H

What the Steam download takes from MCC's depots and where each file goes on
the Vita: the same files, the same places and the same checks as Setup's
Automatic (MCC) install (tools/installer/halo_ce_vita_installer.py: mcc_plan
for Halo CE, h2_plan for Halo 2):

  Halo CE   ux0:data/project-ark/mcc/halo1/maps/...           (the CE root)
            (campaign and bitmaps.map from depot 976733, multiplayer maps
            from 976734; ui.map, custom_edition's three resource maps and
            sound/pc's bank and lists from 976733)
  Halo 2    <the app's folder>/halo2/maps/...  and  halo2/h2_fonts/...
            (multiplayer maps from 976736, missions and
            single_player_shared.map from 976735; shared.map, mainmenu.map,
            the sound .dats, textures.dat and the font from 976736 when
            multiplayer is chosen, else 976735)

A depot's file name is never made into a path: it is only compared (any
case, '/' for '\') with this table's exact depot paths, and the destination
is the table's own. The one exception is Halo 2's font files, which
font_table.txt names: a plain file name (steam_plan_font_name_ok) that is
also in the manifest, written only into halo2/h2_fonts.
*/

#ifndef STEAM_PLAN_H
#define STEAM_PLAN_H

#include <stddef.h>
#include <stdint.h>

#define STEAM_APP_MCC 976730u
#define STEAM_DEPOT_HALO1_CAMPAIGN 976733u
#define STEAM_DEPOT_HALO1_MULTIPLAYER 976734u
#define STEAM_DEPOT_HALO2_CAMPAIGN 976735u
#define STEAM_DEPOT_HALO2_MULTIPLAYER 976736u

/* what the player chose */
#define STEAM_GAME_HALO_CE 1u
#define STEAM_GAME_HALO2_MULTIPLAYER 2u
#define STEAM_GAME_HALO2_CAMPAIGN 4u
#define STEAM_GAMES_ALL 7u

enum steam_plan_root
{
	/* ux0:data/project-ark (Halo CE's files; the insider app reads them
	from there too) */
	STEAM_ROOT_CE,
	/* the app's own folder (project-ark or project-ark-insider) */
	STEAM_ROOT_APP,
};

/* the header checks Setup makes (_mcc_file_ok, _h2_file_ok) */
enum steam_plan_kind
{
	STEAM_KIND_MCC_MAP, /* "daeh", version 13 */
	STEAM_KIND_BITMAPS, /* halo1 bitmaps.map: 01 00 00 00 */
	STEAM_KIND_RESOURCE, /* custom_edition's bitmaps/sounds/loc.map */
	STEAM_KIND_BANK, /* "FSB5" */
	STEAM_KIND_LIST, /* u32 1 */
	STEAM_KIND_H2_MAP, /* "daeh", version 13, at most 256 MB */
	STEAM_KIND_DAT, /* a size, at most 2 GB */
	STEAM_KIND_FONT_TABLE, /* font_table.txt: read for the font names */
	STEAM_KIND_FONT, /* a font font_table.txt names */
};

struct steam_plan_file
{
	uint32_t games;
	/* the depots holding it, the one to take it from first (among those
	the choice downloads) */
	uint32_t depots[2];
	const char *depot_path;
	enum steam_plan_root root;
	const char *destination;
	enum steam_plan_kind kind;
	int required;
};

/* the table, and its length */
const struct steam_plan_file *steam_plan_files(size_t *count);

/* the depots a choice downloads, in order (at most 4): their count */
size_t steam_plan_depots(uint32_t games, uint32_t depots[4]);

/* the planned file a depot's file name is, for this choice and this depot,
or NULL (a name that is not plain never matches) */
const struct steam_plan_file *steam_plan_match(uint32_t games, uint32_t depot, const char *name);

/* the depot a planned file is taken from for this choice, 0 if none */
uint32_t steam_plan_depot_of(uint32_t games, const struct steam_plan_file *file);

/* a depot name is plain: no empty, "." or ".." part, no leading '/', no ':',
no control characters, at most 1024 bytes */
int steam_plan_name_plain(const char *name);

/* Halo 2's fonts: the font files font_table.txt (its text, at most 4 KB
read) names, as Setup's h2_font_files_named takes them: each line trimmed,
a plain file name (steam_plan_font_name_ok), each once. Writes up to
maximum names of up to 63 characters into names; their count */
size_t steam_plan_font_names(const char *table, size_t size, char names[][64], size_t maximum);
int steam_plan_font_name_ok(const char *name);
/* the depot path of a font file ("halo2/h2_fonts/<name>"), and its
destination ("halo2/h2_fonts/<name>", under the app's folder): 1, or 0 */
int steam_plan_font_paths(const char *name, char *depot_path, size_t depot_capacity, char *destination,
	size_t destination_capacity);

/* the planned file's full path: root (ce_root or app_root) + '/' +
destination: 1, or 0 if it does not fit */
int steam_plan_path(const struct steam_plan_file *file, const char *ce_root, const char *app_root, char *path,
	size_t capacity);

/* the file's header check (Setup's), on its first bytes and its size: 1 if
it passes */
int steam_plan_header_ok(enum steam_plan_kind kind, const char *destination, const uint8_t *head, size_t head_size,
	uint64_t size);

#endif
