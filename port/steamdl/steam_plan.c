/*
STEAM_PLAN.C

steam_plan.h: the files Setup's Automatic (MCC) install takes, as a table.
Keep it in step with tools/installer/halo_ce_vita_installer.py (mcc_plan,
h2_plan, their constants): run_steam_download_test.sh compares the two.
*/

#include "steam_plan.h"

#include <stdio.h>
#include <string.h>

#define CE STEAM_GAME_HALO_CE
#define H2MP STEAM_GAME_HALO2_MULTIPLAYER
#define H2SP STEAM_GAME_HALO2_CAMPAIGN
#define D33 STEAM_DEPOT_HALO1_CAMPAIGN
#define D34 STEAM_DEPOT_HALO1_MULTIPLAYER
#define D35 STEAM_DEPOT_HALO2_CAMPAIGN
#define D36 STEAM_DEPOT_HALO2_MULTIPLAYER

#define CE_MAP(stem, depot, kind, required) \
	{ CE, { depot, 0 }, "halo1/maps/" stem ".map", STEAM_ROOT_CE, "mcc/halo1/maps/" stem ".map", kind, required }
#define CE_SHARED(path, kind, required) \
	{ CE, { D33, D34 }, "halo1/" path, STEAM_ROOT_CE, "mcc/halo1/" path, kind, required }
#define H2_MP(file, stem) \
	{ H2MP, { D36, 0 }, "halo2/h2_maps_win64_dx11/" file ".map", STEAM_ROOT_APP, "halo2/maps/" stem ".map", \
		STEAM_KIND_H2_MAP, 1 }
#define H2_SP(file) \
	{ H2SP, { D35, 0 }, "halo2/h2_maps_win64_dx11/" file ".map", STEAM_ROOT_APP, "halo2/maps/" file ".map", \
		STEAM_KIND_H2_MAP, 1 }
#define H2_SHARED(file, kind) \
	{ H2MP | H2SP, { D36, D35 }, "halo2/h2_maps_win64_dx11/" file, STEAM_ROOT_APP, "halo2/maps/" file, kind, 1 }

static const struct steam_plan_file plan[] = {
	/* Halo CE: MCC_CAMPAIGN_MAPS, bitmaps.map (required) */
	CE_MAP("a10", D33, STEAM_KIND_MCC_MAP, 1), CE_MAP("a30", D33, STEAM_KIND_MCC_MAP, 1),
	CE_MAP("a50", D33, STEAM_KIND_MCC_MAP, 1), CE_MAP("b30", D33, STEAM_KIND_MCC_MAP, 1),
	CE_MAP("b40", D33, STEAM_KIND_MCC_MAP, 1), CE_MAP("c10", D33, STEAM_KIND_MCC_MAP, 1),
	CE_MAP("c20", D33, STEAM_KIND_MCC_MAP, 1), CE_MAP("c40", D33, STEAM_KIND_MCC_MAP, 1),
	CE_MAP("d20", D33, STEAM_KIND_MCC_MAP, 1), CE_MAP("d40", D33, STEAM_KIND_MCC_MAP, 1),
	CE_SHARED("maps/bitmaps.map", STEAM_KIND_BITMAPS, 1),
	/* MCC_MULTIPLAYER_MAPS (each optional in Setup: left out if missing) */
	CE_MAP("beavercreek", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("sidewinder", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("damnation", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("ratrace", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("prisoner", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("hangemhigh", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("chillout", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("carousel", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("boardingaction", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("bloodgulch", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("wizard", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("putput", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("longest", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("dangercanyon", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("deathisland", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("gephyrophobia", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("icefields", D34, STEAM_KIND_MCC_MAP, 0), CE_MAP("infinity", D34, STEAM_KIND_MCC_MAP, 0),
	CE_MAP("timberland", D34, STEAM_KIND_MCC_MAP, 0),
	/* ui.map; custom_edition's PC_RESOURCE_MAPS; sound/pc's bank and
	MCC_SOUND_LISTS (optional) */
	CE_SHARED("maps/ui.map", STEAM_KIND_MCC_MAP, 0),
	CE_SHARED("maps/custom_edition/bitmaps.map", STEAM_KIND_RESOURCE, 0),
	CE_SHARED("maps/custom_edition/sounds.map", STEAM_KIND_RESOURCE, 0),
	CE_SHARED("maps/custom_edition/loc.map", STEAM_KIND_RESOURCE, 0),
	CE_SHARED("sound/pc/sounds_adpcm.fsb", STEAM_KIND_BANK, 0),
	/* (MCC_SOUND_CELT_BANKS: the dialogue, music, streams and Anniversary's
	own sound effects, made Xbox ADPCM as they play - fsb_celt.h) */
	CE_SHARED("sound/pc/sounds_dialogs.fsb", STEAM_KIND_BANK, 0),
	CE_SHARED("sound/pc/sounds_music.fsb", STEAM_KIND_BANK, 0),
	CE_SHARED("sound/pc/sounds_stream.fsb", STEAM_KIND_BANK, 0),
	CE_SHARED("sound/pc/sounds_debug.fsb", STEAM_KIND_BANK, 0),
	CE_SHARED("sound/pc/lst/sounds_adpcm.lst.bin", STEAM_KIND_LIST, 0),
	CE_SHARED("sound/pc/lst/sounds_dialogs.lst.bin", STEAM_KIND_LIST, 0),
	CE_SHARED("sound/pc/lst/sounds_music.lst.bin", STEAM_KIND_LIST, 0),
	CE_SHARED("sound/pc/lst/sounds_stream.lst.bin", STEAM_KIND_LIST, 0),
	CE_SHARED("sound/pc/lst/sounds_debug.lst.bin", STEAM_KIND_LIST, 0),

	/* Halo 2: H2_MULTIPLAYER_MAPS (H2_MAPS_LEFT_OUT is empty), beavercreek
	renamed (H2_RENAMED) */
	H2_MP("ascension", "ascension"), H2_MP("backwash", "backwash"), H2_MP("beavercreek", "h2_beavercreek"),
	H2_MP("burial_mounds", "burial_mounds"), H2_MP("coagulation", "coagulation"), H2_MP("colossus", "colossus"),
	H2_MP("containment", "containment"), H2_MP("cyclotron", "cyclotron"), H2_MP("deltatap", "deltatap"),
	H2_MP("derelict", "derelict"), H2_MP("dune", "dune"), H2_MP("elongation", "elongation"),
	H2_MP("foundation", "foundation"), H2_MP("gemini", "gemini"), H2_MP("headlong", "headlong"),
	H2_MP("highplains", "highplains"), H2_MP("lockout", "lockout"), H2_MP("midship", "midship"),
	H2_MP("needle", "needle"), H2_MP("street_sweeper", "street_sweeper"), H2_MP("triplicate", "triplicate"),
	H2_MP("turf", "turf"), H2_MP("warlock", "warlock"), H2_MP("waterworks", "waterworks"),
	H2_MP("zanzibar", "zanzibar"),
	/* H2_CAMPAIGN_MAPS, and H2_CAMPAIGN_SHARED_MAP with them */
	H2_SP("00a_introduction"), H2_SP("01a_tutorial"), H2_SP("01b_spacestation"), H2_SP("03a_oldmombasa"),
	H2_SP("03b_newmombasa"), H2_SP("04a_gasgiant"), H2_SP("04b_floodlab"), H2_SP("05a_deltaapproach"),
	H2_SP("05b_deltatowers"), H2_SP("06a_sentinelwalls"), H2_SP("06b_floodzone"), H2_SP("07a_highcharity"),
	H2_SP("08a_deltacliffs"), H2_SP("07b_forerunnership"), H2_SP("08b_deltacontrol"),
	H2_SP("single_player_shared"),
	/* H2_SHARED_MAPS, H2_SOUND_NEUTRAL, the first of H2_SOUND_LANGUAGES
	(en: MCC's depots carry every language), H2_TEXTURES */
	H2_SHARED("shared.map", STEAM_KIND_H2_MAP), H2_SHARED("mainmenu.map", STEAM_KIND_H2_MAP),
	H2_SHARED("sounds_neutral.dat", STEAM_KIND_DAT), H2_SHARED("sounds_en.dat", STEAM_KIND_DAT),
	H2_SHARED("textures.dat", STEAM_KIND_DAT),
	/* the font table (STAGING_H2_FONTS); the fonts it names are matched by
	steam_plan_font_* */
	{ H2MP | H2SP, { D36, D35 }, "halo2/h2_fonts/font_table.txt", STEAM_ROOT_APP, "halo2/h2_fonts/font_table.txt",
		STEAM_KIND_FONT_TABLE, 0 },
};

static const struct
{
	uint32_t depot, games;
} depot_games[] = {
	{ D33, CE }, { D34, CE }, { D36, H2MP }, { D35, H2SP },
};

const struct steam_plan_file *steam_plan_files(size_t *count)
{
	*count = sizeof(plan) / sizeof(plan[0]);
	return plan;
}

static uint32_t games_of_depot(uint32_t depot)
{
	size_t index;

	for (index = 0; index < sizeof(depot_games) / sizeof(depot_games[0]); index++)
		if (depot_games[index].depot == depot)
			return depot_games[index].games;
	return 0;
}

size_t steam_plan_depots(uint32_t games, uint32_t depots[4])
{
	size_t index, count = 0;

	for (index = 0; index < sizeof(depot_games) / sizeof(depot_games[0]); index++)
		if (depot_games[index].games & games)
			depots[count++] = depot_games[index].depot;
	return count;
}

uint32_t steam_plan_depot_of(uint32_t games, const struct steam_plan_file *file)
{
	unsigned int index;

	if (!(file->games & games))
		return 0;
	for (index = 0; index < 2; index++)
		if (file->depots[index] && (games_of_depot(file->depots[index]) & games))
			return file->depots[index];
	return 0;
}

int steam_plan_name_plain(const char *name)
{
	size_t length = strlen(name), index, part = 0;

	if (!length || length > 1024 || name[0] == '/')
		return 0;
	for (index = 0; index <= length; index++)
	{
		unsigned char c = (unsigned char)name[index];

		if (c == '/' || c == 0)
		{
			size_t part_length = index - part;

			if (!part_length || (part_length == 1 && name[part] == '.') ||
				(part_length == 2 && name[part] == '.' && name[part + 1] == '.'))
			{
				return 0;
			}
			part = index + 1;
			continue;
		}
		if (c < 0x20 || c == 0x7f || c == ':' || c == '\\')
			return 0;
	}
	return 1;
}

static int same_name(const char *a, const char *b)
{
	for (;; a++, b++)
	{
		char x = *a, y = *b;

		if (x >= 'A' && x <= 'Z')
			x = (char)(x - 'A' + 'a');
		if (y >= 'A' && y <= 'Z')
			y = (char)(y - 'A' + 'a');
		if (x != y)
			return 0;
		if (!x)
			return 1;
	}
}

const struct steam_plan_file *steam_plan_match(uint32_t games, uint32_t depot, const char *name)
{
	size_t index;

	if (!name || !steam_plan_name_plain(name))
		return NULL;
	for (index = 0; index < sizeof(plan) / sizeof(plan[0]); index++)
		if (same_name(plan[index].depot_path, name) && steam_plan_depot_of(games, &plan[index]) == depot)
			return &plan[index];
	return NULL;
}

int steam_plan_font_name_ok(const char *name)
{
	size_t length = strlen(name), index;

	if (!length || length > 63 || name[0] == '.' || name[length - 1] == '.' || name[length - 1] == ' ' ||
		strstr(name, ".."))
	{
		return 0;
	}
	for (index = 0; index < length; index++)
	{
		char c = name[index];

		if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' ||
			c == '.' || c == ' '))
		{
			return 0;
		}
	}
	/* (Windows' reserved names, as Setup's check_name) */
	{
		static const char *const reserved[] = { "con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5",
			"com6", "com7", "com8", "com9", "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9" };
		char stem[64];
		size_t stem_length = strcspn(name, ".");

		memcpy(stem, name, stem_length);
		stem[stem_length] = 0;
		for (index = 0; index < sizeof(reserved) / sizeof(reserved[0]); index++)
			if (same_name(stem, reserved[index]))
				return 0;
	}
	return 1;
}

size_t steam_plan_font_names(const char *table, size_t size, char names[][64], size_t maximum)
{
	size_t cursor = 0, count = 0;

	if (size > 4096)
		size = 4096;
	while (cursor < size && count < maximum)
	{
		size_t start = cursor, end, index;
		char line[64];
		int seen = 0;

		while (cursor < size && table[cursor] != '\n' && table[cursor] != '\r')
			cursor++;
		end = cursor;
		while (cursor < size && (table[cursor] == '\n' || table[cursor] == '\r'))
			cursor++;
		while (start < end && (table[start] == ' ' || table[start] == '\t'))
			start++;
		while (end > start && (table[end - 1] == ' ' || table[end - 1] == '\t'))
			end--;
		if (end == start || end - start >= sizeof(line))
			continue;
		memcpy(line, table + start, end - start);
		line[end - start] = 0;
		if (memchr(line, 0, end - start) || !steam_plan_font_name_ok(line))
			continue;
		for (index = 0; index < count; index++)
			if (!strcmp(names[index], line))
				seen = 1;
		if (!seen)
			memcpy(names[count++], line, end - start + 1);
	}
	return count;
}

int steam_plan_font_paths(const char *name, char *depot_path, size_t depot_capacity, char *destination,
	size_t destination_capacity)
{
	int a, b;

	if (!steam_plan_font_name_ok(name))
		return 0;
	a = snprintf(depot_path, depot_capacity, "halo2/h2_fonts/%s", name);
	b = snprintf(destination, destination_capacity, "halo2/h2_fonts/%s", name);
	return a > 0 && (size_t)a < depot_capacity && b > 0 && (size_t)b < destination_capacity;
}

int steam_plan_path(const struct steam_plan_file *file, const char *ce_root, const char *app_root, char *path,
	size_t capacity)
{
	int length = snprintf(path, capacity, "%s/%s", file->root == STEAM_ROOT_CE ? ce_root : app_root,
		file->destination);

	return length > 0 && (size_t)length < capacity;
}

static uint32_t le32(const uint8_t *p)
{
	return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

int steam_plan_header_ok(enum steam_plan_kind kind, const char *destination, const uint8_t *head, size_t head_size,
	uint64_t size)
{
	if (size == 0)
		return 0;
	switch (kind)
	{
	case STEAM_KIND_MCC_MAP:
		return size <= (2ull << 30) && head_size >= 8 && !memcmp(head, "daeh", 4) && le32(head + 4) == 13;
	case STEAM_KIND_H2_MAP:
		return size <= (256ull << 20) && head_size >= 8 && !memcmp(head, "daeh", 4) && le32(head + 4) == 13;
	case STEAM_KIND_BITMAPS:
		return size <= (2ull << 30) && head_size >= 4 && le32(head) == 1;
	case STEAM_KIND_BANK:
		return size <= (2ull << 30) && head_size >= 4 && !memcmp(head, "FSB5", 4);
	case STEAM_KIND_LIST:
		return size <= (2ull << 30) && head_size >= 4 && le32(head) == 1;
	case STEAM_KIND_DAT:
		return size <= (2ull << 30);
	case STEAM_KIND_FONT_TABLE:
		return size <= 4096;
	case STEAM_KIND_FONT:
		return size <= (4u << 20);
	case STEAM_KIND_RESOURCE:
	{
		/* (resource_map_ok: the type the name says, the names and index
		within the file) */
		static const struct
		{
			const char *name;
			uint32_t type;
			uint64_t maximum;
		} kinds[] = { { "bitmaps.map", 1, 512u << 20 }, { "sounds.map", 2, 256u << 20 }, { "loc.map", 3, 16u << 20 } };
		const char *base = strrchr(destination, '/');
		size_t index;

		base = base ? base + 1 : destination;
		if (head_size < 16)
			return 0;
		for (index = 0; index < 3; index++)
		{
			uint32_t names_offset = le32(head + 4), index_offset = le32(head + 8);
			int32_t count = (int32_t)le32(head + 12);

			if (strcmp(base, kinds[index].name))
				continue;
			return size <= kinds[index].maximum && le32(head) == kinds[index].type && names_offset >= 16 &&
				index_offset >= names_offset && count >= 0 && index_offset <= size &&
				(uint64_t)count <= (size - index_offset) / 12;
		}
		return 0;
	}
	}
	return 0;
}
