/*
PLAYER_LOOKS.C

What a player wears in a multiplayer game (player_looks.h).

Which pairs of model and level are drawn, and how (level, the model chosen):

	Halo CE's level    Halo 1 Spartan: the level's own
	                   Halo 2 Spartan: its model, from a pack of a Halo 2 level
	                   this machine has built (low resolution: the level's
	                   small copies of its maps), bone by bone by name; the
	                   level's own until it has built one
	                   Halo 3 Spartan: its pack, on the cyborg's bones
	                   Elites: the level's own Spartan: Halo CE has no Elite's
	                   animations, and an Elite's bones are not a Spartan's
	Halo 2's level     Halo 1 Spartan: Halo CE's model, from a pack of a Halo CE
	                   map, bone by bone by name on Halo 2's Spartan
	                   Halo 2 Spartan, Halo 2 Elite: the level's own
	                   Halo 3 Spartan: its pack, bone by bone on Halo 2's
	                   Halo 3 Elite: its pack, on Halo 2's Elite (emblem.model)

A pack is made once for each look (h3_spartan.c: 1.5 s of reading and inflating
shared.map, on the packs' worker), kept in t:\packs, and put beside the level
when it is ready: until then, and for a machine without the player's Halo 3
files, the level's own. At most MAXIMUM_WORN looks in a game: packs take tag
room, and a game of many looks keeps the first few.
*/

/* ---------- headers */

#include "cseries.h"
#include "tag_files/tag_groups.h"
#include "cache/cache_files.h"
#include "memory/data.h"
#include "models/model_definitions.h"
#include "objects/objects.h"
#include "objects/object_definitions.h"
#include "units/units.h"
#include "game/game.h"
#include "game/players.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "saved games/saved_game_files.h"
#include "interface/player_ui.h"

#include "player_looks.h"
#include "player_look_limits.h"
#include "player_models.h"
#include "player_cosmetics.h"
#include "scene_packs.h"
#include "scene_pack.h"
#include "scene_pack_blocks.h"
#include "h2_emblem.h"
#include "h3_spartan.h"
#include "h2_player_models.h"
#include "look_net.h"
#include "../src/posix.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);
void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
long menu_scene_spartan_object(void);
boolean custom_edition_maps_h2_level(char const *level_name);
unsigned long scene_packs_map_epoch(void);

/* ---------- constants */

#define PLAYER_LOOKS_FILE "t:\\player_looks.txt"
#define PLAYER_LOOKS_TEMPORARY "t:\\player_looks.tmp"
#define CE_SPARTAN_PACK "ce_spartan"

enum
{
	MAXIMUM_LOOK_PROFILES = 32,
	LOOK_PROFILE_KEY_SIZE = 64,
	/* the looks a game draws at once (player_look_limits.h) */
	MAXIMUM_WORN = PLAYER_LOOK_WORN,
	/* the Halo 2 species a level's bodies are */
	MAXIMUM_WORN_BIPEDS = 2,
	/* the bodies left behind that keep their look */
	MAXIMUM_REMEMBERED = 32,
	/* a pack's look text */
	LOOK_TEXT_SIZE = 200,
	PACK_NAME_SIZE = 32,
	MAXIMUM_DRAWN_NODES = 64,
	MAXIMUM_LOOK_PLAYERS = 128,
	/* the looks' packs kept on the disk */
	MAXIMUM_KEPT_PACKS = 24,
	/* a multiplayer scenario (scenario_definitions.h) */
	SCENARIO_TYPE_MULTIPLAYER = 1,
};

/* each part's region (Halo 3's names) by model */
static char const *const part_regions[2][PLAYER_LOOK_PARTS] =
{
	{ "helmet", "leftshoulder", "rightshoulder", "chest", "arms", "legs", "body" },
	{ "head", "leftshoulder", "rightshoulder", "chest", "arms", "legs", "body" },
};

/* ---------- structures */

/* a pack's model drawn on a biped's model's nodes: each of the pack model's the
biped's */
struct worn_node_map
{
	long biped_model;
	short nodes[MAXIMUM_DRAWN_NODES];
	short node_count;
	boolean identity;
};

struct worn_look
{
	char pack[PACK_NAME_SIZE];
	long model_tag;
	/* (the game's thread's) whose slot it is: PLAYER_LOOK_OWNER_LOCAL or a machine */
	short owner;
	/* (two bodies can wear one pack on different bipeds, a Spartan and an
	Elite: each its map, not one made again on every draw. The renderer's) */
	struct worn_node_map maps[MAXIMUM_WORN_BIPEDS];
	short next_map;
};

/* ---------- globals */

static struct
{
	boolean catalogs_tried[NUMBER_OF_H3_MODELS];
	struct h3_model_catalog catalogs[NUMBER_OF_H3_MODELS];
	/* the file */
	boolean read;
	short profile_count;
	char keys[MAXIMUM_LOOK_PROFILES][LOOK_PROFILE_KEY_SIZE];
	struct player_looks_profile profiles[MAXIMUM_LOOK_PROFILES];
	/* (the game's thread writes, the renderer reads) each player's, by its
	datum's absolute index */
	struct { boolean known; short worn; short secondary; short visor; } players[MAXIMUM_LOOK_PLAYERS];
	/* (the game's thread's) what each player's look was worked out to: a look
	unchanged costs no pack's name, recipe or table scan a frame */
	struct { boolean valid; struct player_look look; short worn; } seen[MAXIMUM_LOOK_PLAYERS];
	/* the level's */
	short worn_count;
	struct worn_look worn[MAXIMUM_WORN];
	struct { long object_index; short worn; short secondary; } remembered[MAXIMUM_REMEMBERED];
	short remembered_next;
	short preview_secondary;
	boolean preview_secondary_set;
	/* what a test wears, every player (HALO_TEST_LOOK) */
	boolean test_read;
	char test_look[LOOK_TEXT_SIZE];
} player_looks;

static real_matrix4x3 drawn_nodes[MAXIMUM_DRAWN_NODES];
static real_rgb_color drawn_colors[NUMBER_OF_OBJECT_CHANGE_COLORS];
static char const drawn_permutations[MAXIMUM_REGIONS_PER_OBJECT] = { 0 };

/* ---------- private code */

static short catalog_of_model(short model)
{
	return model == PLAYER_LOOK_MODEL_H3_ELITE ? H3_MODEL_ELITE : model == PLAYER_LOOK_MODEL_H3_SPARTAN ? H3_MODEL_SPARTAN : NONE;
}

static struct h3_model_catalog const *catalog_get(short model)
{
	short which = catalog_of_model(model);

	if (which == NONE || !h3_spartan_offered())
		return NULL;
	if (!player_looks.catalogs_tried[which])
	{
		player_looks.catalogs_tried[which] = TRUE;
		h3_model_catalog_read(which, &player_looks.catalogs[which]);
		platform_log("player looks: %s: %d regions, catalog %08lx", which == H3_MODEL_ELITE ? "Halo 3 Elite" : "Halo 3 Spartan",
			player_looks.catalogs[which].region_count, player_looks.catalogs[which].identity);
	}
	return player_looks.catalogs[which].read ? &player_looks.catalogs[which] : NULL;
}

/* a part's region's list, NULL if the model has no such row: a region with one
choice has nothing to choose */
static boolean part_region(struct h3_model_catalog const *catalog, short model, short part, short *region)
{
	short index;

	for (index = 0; catalog && index < catalog->region_count; index++)
	{
		if (!strcmp(catalog->regions[index].name, part_regions[model == PLAYER_LOOK_MODEL_H3_ELITE ? 1 : 0][part]))
		{
			*region = index;
			return catalog->regions[index].permutation_count > 0;
		}
	}
	return FALSE;
}

static unsigned long fnv32(unsigned long hash, void const *data, unsigned long size)
{
	unsigned char const *bytes = data;
	unsigned long index;

	for (index = 0; index < size; index++)
		hash = ((hash ^ bytes[index]) * 16777619UL) & 0xFFFFFFFFUL;
	return hash;
}

/* a profile's key: its folder's name (player_models.c's) */
static boolean profile_key(long profile_index, char *key, int size)
{
	char path[256];
	char *end, *start;

	key[0] = 0;
	if (profile_index == NONE || !saved_game_file_get_path_to_enclosing_directory(profile_index, path))
		return FALSE;
	end = path + strlen(path);
	while (end > path && (end[-1] == '\\' || end[-1] == '/'))
		*--end = 0;
	start = end;
	while (start > path && start[-1] != '\\' && start[-1] != '/')
		start--;
	if (!*start || strlen(start) >= (size_t)size)
		return FALSE;
	snprintf(key, (size_t)size, "%s", start);
	return TRUE;
}

static boolean word_valid(char const *text, int size)
{
	int length = 0;

	for (; text[length]; length++)
	{
		if (length >= size - 1 || (unsigned char)text[length] <= 0x20 || (unsigned char)text[length] >= 0x7F)
			return FALSE;
	}
	return length > 0;
}

static short profile_slot(char const *key, boolean add)
{
	short index;

	for (index = 0; index < player_looks.profile_count; index++)
	{
		if (!strcmp(player_looks.keys[index], key))
			return index;
	}
	if (!add || player_looks.profile_count >= MAXIMUM_LOOK_PROFILES)
		return NONE;
	index = player_looks.profile_count++;
	snprintf(player_looks.keys[index], LOOK_PROFILE_KEY_SIZE, "%s", key);
	memset(&player_looks.profiles[index], 0, sizeof(player_looks.profiles[index]));
	return index;
}

/* the file read, once (anyone's file: each line checked, a bad one left out):
"<profile> mode <one|separate>" and
"<profile> look <slot> <model> <visor> <part>=<permutation>,..." */
static void file_read(void)
{
	FILE *file;
	char line[512];

	if (player_looks.read)
		return;
	player_looks.read = TRUE;
	file = fopen(PLAYER_LOOKS_FILE, "rb");
	if (!file)
		return;
	while (fgets(line, sizeof(line), file))
	{
		char key[LOOK_PROFILE_KEY_SIZE + 1], word[16], parts[300], extra[2];
		int slot, model, visor, count;
		short index;

		if (line[0] == '#' || sscanf(line, "%64s %15s", key, word) != 2 || !word_valid(key, LOOK_PROFILE_KEY_SIZE))
			continue;
		if (!strcmp(word, "mode"))
		{
			char mode[16];

			if (sscanf(line, "%*s %*s %15s %1s", mode, extra) == 1 && (index = profile_slot(key, TRUE)) != NONE)
				player_looks.profiles[index].separate = !strcmp(mode, "separate");
			continue;
		}
		if (strcmp(word, "look"))
			continue;
		parts[0] = 0;
		count = sscanf(line, "%*s %*s %d %d %d %299s %1s", &slot, &model, &visor, parts, extra);
		if ((count != 3 && count != 4) || slot < 0 || slot >= PLAYER_LOOK_SLOTS || model < 0 || model >= PLAYER_LOOK_MODELS ||
			visor < 0 || visor >= PLAYER_LOOK_VISORS || (index = profile_slot(key, TRUE)) == NONE)
		{
			continue;
		}
		{
			struct player_look_saved *look = &player_looks.profiles[index].looks[slot];
			char *at = parts;

			memset(look, 0, sizeof(*look));
			look->model = (unsigned char)model;
			look->visor = (unsigned char)visor;
			while (at && *at)
			{
				char *comma = strchr(at, ',');
				char *equals = strchr(at, '=');
				int part;

				if (comma)
					*comma = 0;
				part = equals ? atoi(at) : -1;
				if (equals && part >= 0 && part < PLAYER_LOOK_PARTS && strlen(equals + 1) < PLAYER_LOOK_PART_NAME_SIZE &&
					word_valid(equals + 1, PLAYER_LOOK_PART_NAME_SIZE))
				{
					snprintf(look->parts[part], PLAYER_LOOK_PART_NAME_SIZE, "%s", equals + 1);
				}
				at = comma ? comma + 1 : NULL;
			}
		}
	}
	fclose(file);
}

static boolean file_write(void)
{
	FILE *file = fopen(PLAYER_LOOKS_TEMPORARY, "wb");
	boolean written;
	short index, slot, part;

	if (!file)
		return FALSE;
	written = fprintf(file, "# each profile's multiplayer look (CUSTOMIZATION): the check mark, then a look for every game\n"
		"# and for each game: model, visor, armour\n") > 0;
	for (index = 0; index < player_looks.profile_count && written; index++)
	{
		struct player_looks_profile const *profile = &player_looks.profiles[index];

		written = fprintf(file, "%s mode %s\n", player_looks.keys[index], profile->separate ? "separate" : "one") > 0;
		for (slot = 0; slot < PLAYER_LOOK_SLOTS && written; slot++)
		{
			struct player_look_saved const *look = &profile->looks[slot];
			boolean first = TRUE;

			written = fprintf(file, "%s look %d %d %d ", player_looks.keys[index], slot, look->model, look->visor) > 0;
			for (part = 0; part < PLAYER_LOOK_PARTS && written; part++)
			{
				if (look->parts[part][0])
				{
					written = fprintf(file, "%s%d=%s", first ? "" : ",", part, look->parts[part]) > 0;
					first = FALSE;
				}
			}
			written = written && fprintf(file, "\n") > 0;
		}
	}
	if (fclose(file))
		written = FALSE;
	if (!written)
	{
		remove(PLAYER_LOOKS_TEMPORARY);
		return FALSE;
	}
	remove(PLAYER_LOOKS_FILE);
	if (rename(PLAYER_LOOKS_TEMPORARY, PLAYER_LOOKS_FILE))
	{
		remove(PLAYER_LOOKS_TEMPORARY);
		return FALSE;
	}
	return TRUE;
}

/* ---------- the packs */

/* the recipe of a model's pack, the stock Spartan's tags with the model made from
the player's files (h3 look text given) or kept (NULL) */
static void recipe_make(char *recipe, long size, char const *pack, char const *look)
{
	snprintf(recipe, (size_t)size,
		"pack %s\n"
		"map bloodgulch chillout boardingaction sidewinder damnation hangemhigh ratrace prisoner putput longest carousel wizard beavercreek\n"
		"%s%s%s"
		"tag bipd %s\n"
		"%s"
		"strip snd!\nstrip lsnd\nstrip effe\nstrip part\nstrip pctl\nstrip cont\nstrip deca\nstrip jpt!\nstrip ligh\nstrip lens\n"
		"strip glw!\nstrip udlg\nstrip foot\nstrip wphi\nstrip unhi\nstrip hud#\nstrip trak\nstrip mgs2\nstrip spla\nstrip proj\nstrip eqip\n"
		"strip mode weapons\\assault rifle\\fp\\fp\n"
		"strip antr weapons\\assault rifle\\fp\\fp\n"
		"strip weap weapons\\pistol\\pistol\n"
		"keep characters\\cyborg\\cyborg|stand rifle idle\n"
		"keep characters\\cyborg\\cyborg|stand rifle aim-still\n"
		"keep characters\\cyborg\\cyborg|stand rifle aim-move\n"
		"keep characters\\cyborg\\cyborg|stand rifle turn-left\n"
		"keep characters\\cyborg\\cyborg|stand rifle turn-right\n"
		"keep characters\\cyborg\\cyborg|stand rifle ready\n"
		"keep characters\\cyborg\\cyborg|stand look\n", pack, look ? "h3spartan " : "", look ? look : "", look ? "\n" : "",
		look ? SCENE_PACK_H3_SPARTAN_BIPED : "characters\\cyborg_mp\\cyborg_mp",
		/* (a statue holds nothing) */
		look && strstr(look, "statue=") ? "" : "tag weap weapons\\assault rifle\\assault rifle\n");
}

/* a look's text, as a recipe has it: "" for a look of no Halo 3 model */
static void look_text(struct player_look const *look, char *text, long size)
{
	short model = look->model, part;
	struct h3_model_catalog const *catalog = catalog_get(model);
	long length;

	text[0] = 0;
	if (!catalog)
		return;
	length = snprintf(text, (size_t)size, "model=%s", model == PLAYER_LOOK_MODEL_H3_ELITE ? "elite" : "spartan");
	for (part = 0; part < PLAYER_LOOK_PARTS && look->catalog == catalog->identity; part++)
	{
		short region;

		if (look->parts[part] && part_region(catalog, model, part, &region) &&
			look->parts[part] <= catalog->regions[region].permutation_count && length < size - 1)
		{
			length += snprintf(text + length, (size_t)(size - length), ",%s=%s", catalog->regions[region].name,
				catalog->regions[region].permutations[look->parts[part] - 1]);
		}
	}
}

static boolean skeleton_of_look(char const *look, struct h3_spartan_skeleton *skeleton);
static unsigned long level_skeleton(short species);

/* a Halo 2 multiplayer level this machine has built (t:\\h2\\<name>.map: its
model tags are this engine's), looked for once a map; NULL none */
static char const *built_halo2_level(void)
{
	static unsigned long looked_at_epoch;
	static char const *level;

	static char const *const levels[] = { "zanzibar", "coagulation", "ascension", "lockout", "midship", "headlong", "beavercreek", "burial_mounds",
		"colossus", "cyclotron", "deltatap", "dune", "elongation", "foundation", "gemini", "highplains", "triplicate", "turf", "warlock", "waterworks",
		"containment", "backwash" };
	short index;

	if (looked_at_epoch == scene_packs_map_epoch())
		return level;
	looked_at_epoch = scene_packs_map_epoch();
	level = NULL;
	for (index = 0; index < (short)NUMBEROF(levels); index++)
	{
		char xbox_path[64];
		FILE *file;

		snprintf(xbox_path, sizeof(xbox_path), "t:\\h2\\%s.map", levels[index]);
		file = fopen(xbox_path, "rb");
		if (file)
		{
			fclose(file);
			level = levels[index];
			break;
		}
	}
	platform_log("player looks: a Halo 2 level built here: %s", level ? level : "none");
	return level;
}

/* the recipe of a Halo 2 model's pack, from a level this machine built */
static void h2_recipe_make(char *recipe, long size, char const *pack, char const *level, boolean elite)
{
	snprintf(recipe, (size_t)size,
		"pack %s\n"
		"map %s\n"
		"h2levels\n"
		"tag bipd h2\\characters\\%s\\%s\n"
		"strip snd!\nstrip lsnd\nstrip effe\nstrip part\nstrip pctl\nstrip cont\nstrip deca\nstrip jpt!\nstrip ligh\nstrip lens\n"
		"strip glw!\nstrip udlg\nstrip foot\nstrip wphi\nstrip unhi\nstrip hud#\nstrip trak\nstrip mgs2\nstrip spla\nstrip proj\nstrip eqip\n"
		"strip weap\nstrip antr\n", pack, level, elite ? "elite_mp" : "spartan_mp", elite ? "elite_mp" : "spartan_mp");
}

/* a look's pack, worked out: nothing registered, nothing wanted */
struct look_pack
{
	char name[PACK_NAME_SIZE];
	/* its look's text ("": the stock cyborg's, recipe_make's NULL) */
	char text[LOOK_TEXT_SIZE];
	/* (a Halo 2 model's) the level it is read from */
	char const *level;
	boolean elite;
};

/* a look's pack: FALSE, the level's own is drawn. Cheap but for a recipe's bytes:
nothing is held until look_pack_register */
static boolean look_pack_of(struct player_look const *look, boolean halo2_level, boolean preview, struct look_pack *pack)
{
	char text[LOOK_TEXT_SIZE];

	memset(pack, 0, sizeof(*pack));
#ifdef HALO_VITA
	(void)look, (void)halo2_level, (void)preview, (void)text;
	return FALSE;
#else
	if (look->model == PLAYER_LOOK_MODEL_H1_SPARTAN)
	{
		if (!halo2_level)
			return FALSE;
		snprintf(pack->name, sizeof(pack->name), "%s", CE_SPARTAN_PACK);
		return TRUE;
	}
	/* (Halo 2's: the level's own on its levels; on Halo CE's, and in the menus,
	from a Halo 2 level this machine has built - an Elite's bones are not a
	Spartan's: the menus' alone) */
	if (look->model == PLAYER_LOOK_MODEL_H2_SPARTAN || look->model == PLAYER_LOOK_MODEL_H2_ELITE)
	{
		boolean elite = look->model == PLAYER_LOOK_MODEL_H2_ELITE;
		char const *level = built_halo2_level();

		if (halo2_level || !level || (elite && !preview))
			return FALSE;
		snprintf(pack->name, sizeof(pack->name), "%s", elite ? "h2_elite_look" : "h2_spartan_look");
		pack->level = level;
		pack->elite = elite;
		return TRUE;
	}
	/* (an Elite's bones are not a Spartan's: on Halo CE's levels, the level's own) */
	if (look->model == PLAYER_LOOK_MODEL_H3_ELITE && !halo2_level && !preview)
		return FALSE;
	look_text(look, text, sizeof(text));
	if (!text[0])
		return FALSE;
	if (preview)
	{
		/* (the menus' Elite: a statue, the cyborg's bones not being its own) */
		if (look->model == PLAYER_LOOK_MODEL_H3_ELITE)
			snprintf(text + strlen(text), sizeof(text) - strlen(text), ",statue=1");
	}
	else if (halo2_level)
	{
		unsigned long bones = level_skeleton(look->model == PLAYER_LOOK_MODEL_H3_ELITE ? H2_PLAYER_MODEL_ELITE : H2_PLAYER_MODEL_SPARTAN);

		if (!bones)
			return FALSE;
		snprintf(text + strlen(text), sizeof(text) - strlen(text), ",bones=%08lx", bones);
	}
	snprintf(pack->name, sizeof(pack->name), "h3_%08lx", fnv32(2166136261UL, text, (unsigned long)strlen(text)));
	snprintf(pack->text, sizeof(pack->text), "%s", text);
	return TRUE;
#endif
}

/* a look's pack's recipe given to the packs, for it to be wanted now */
static boolean look_pack_register(struct look_pack const *pack)
{
	char recipe[2048];

	scene_pack_h3_spartan_read = h3_spartan_read;
	scene_pack_h3_spartan_free = h3_spartan_free;
	scene_pack_h3_skeleton_of_look = skeleton_of_look;
	if (pack->level)
		h2_recipe_make(recipe, sizeof(recipe), pack->name, pack->level, pack->elite);
	else
		recipe_make(recipe, sizeof(recipe), pack->name, pack->text[0] ? pack->text : NULL);
	return scene_packs_recipe_register(pack->name, recipe);
}

/* ---------- a Halo 2 level's bones

On a Halo 2 level a Halo 3 model is rebound to the level's own biped's skeleton
(the Elite's bones are not the cyborg's, and a Spartan's on Halo 2's have their
own order): the look's text says which, by a hash, and the pack's maker asks for
it here, on the worker */

static struct
{
	unsigned long hash;
	struct h3_spartan_skeleton skeleton;
	unsigned char nodes[H3_SPARTAN_MAXIMUM_NODES * sizeof(struct model_node)];
} level_skeletons[2];

static boolean skeleton_of_look(char const *look, struct h3_spartan_skeleton *skeleton)
{
	char const *at = strstr(look, "bones=");
	short index;

	if (!at)
		return FALSE;
	for (index = 0; index < (short)NUMBEROF(level_skeletons); index++)
	{
		if (level_skeletons[index].hash && level_skeletons[index].hash == strtoul(at + 6, NULL, 16))
		{
			*skeleton = level_skeletons[index].skeleton;
			return TRUE;
		}
	}
	return FALSE;
}

/* the level's biped of a model's species made a skeleton: its hash, 0 none */
static unsigned long level_skeleton(short species)
{
#ifdef HALO_VITA
	(void)species;
	return 0;
#else
	long biped = h2_player_models_biped(species);
	struct object_definition const *definition;
	struct model const *model;
	struct model_node const *nodes;
	struct h3_spartan_skeleton *skeleton = &level_skeletons[species].skeleton;
	unsigned long hash = 2166136261UL;
	short index;

	if (biped == NONE)
		return 0;
	definition = (struct object_definition const *)tag_get('bipd', biped);
	if (definition->object.model.index == NONE)
		return 0;
	model = model_definition_get(definition->object.model.index);
	if (model->nodes.count < 1 || model->nodes.count > H3_SPARTAN_MAXIMUM_NODES)
		return 0;
	nodes = (struct model_node const *)model->nodes.address;
	for (index = 0; index < model->nodes.count; index++)
		hash = fnv32(hash, nodes[index].name, (unsigned long)strlen(nodes[index].name));
	if (level_skeletons[species].hash == hash)
		return hash;
	memset(skeleton, 0, sizeof(*skeleton));
	skeleton->node_count = (short)model->nodes.count;
	skeleton->node_size = sizeof(struct model_node);
	skeleton->nodes = level_skeletons[species].nodes;
	memcpy(level_skeletons[species].nodes, nodes, (unsigned long)model->nodes.count * sizeof(struct model_node));
	for (index = 0; index < model->nodes.count; index++)
	{
		memcpy(skeleton->names[index], nodes[index].name, 31);
		skeleton->parents[index] = nodes[index].parent_node_index;
		memcpy(skeleton->inverse[index], &nodes[index].runtime_default_inverse_matrix, 13 * sizeof(float));
	}
	__atomic_store_n(&level_skeletons[species].hash, hash, __ATOMIC_RELEASE);
	return hash;
#endif
}

static boolean level_multiplayer(void)
{
	struct scenario *scenario = global_scenario_get();

	return scenario && scenario->type == SCENARIO_TYPE_MULTIPLAYER;
}

static boolean level_halo2(void)
{
	return global_scenario_index != NONE && custom_edition_maps_h2_level(tag_get_name(global_scenario_index));
}

static void saved_to_look(struct player_look_saved const *saved, short secondary, struct player_look *look)
{
	/* (a look saved with files this machine has no more: the first model) */
	short part, model = player_looks_model_offered(saved->model) ? saved->model : PLAYER_LOOK_MODEL_H1_SPARTAN;
	struct h3_model_catalog const *catalog = catalog_get(model);

	player_look_default(look);
	look->model = (uint8_t)model;
	look->visor = saved->visor;
	look->secondary = (uint8_t)(secondary >= 0 && secondary < PLAYER_LOOK_SECONDARIES ? secondary : 0);
	if (!catalog)
		return;
	look->catalog = (uint32_t)catalog->identity;
	for (part = 0; part < PLAYER_LOOK_PARTS; part++)
		look->parts[part] = (uint8_t)player_looks_part_choice(model, part, saved->parts[part]);
}

/* the look a test gives every player (HALO_TEST_LOOK: "<model>" or
"<model>,<part>=<permutation>,...", "2,0=mp_eva,1=mp_eva") */
static boolean test_look(struct player_look *look)
{
	struct player_look_saved saved;
	char const *at;

	if (!player_looks.test_read)
	{
		char const *setting = getenv("HALO_TEST_LOOK");

		player_looks.test_read = TRUE;
		snprintf(player_looks.test_look, sizeof(player_looks.test_look), "%s", setting ? setting : "");
	}
	if (!player_looks.test_look[0])
		return FALSE;
	memset(&saved, 0, sizeof(saved));
	saved.model = (unsigned char)atoi(player_looks.test_look);
	for (at = strchr(player_looks.test_look, ','); at; at = strchr(at + 1, ','))
	{
		int part = atoi(at + 1);
		char const *equals = strchr(at, '=');

		if (at[1] == 'v' && equals)
		{
			saved.visor = (unsigned char)atoi(equals + 1);
			continue;
		}

		if (equals && part >= 0 && part < PLAYER_LOOK_PARTS)
			sscanf(equals + 1, "%31[^,]", saved.parts[part]);
	}
	if (saved.model >= PLAYER_LOOK_MODELS)
		return FALSE;
	saved_to_look(&saved, 1, look);
	return TRUE;
}

/* ---------- public code: the choices offered */

boolean player_looks_model_offered(short model)
{
	switch (model)
	{
	case PLAYER_LOOK_MODEL_H1_SPARTAN:
		return TRUE;
	case PLAYER_LOOK_MODEL_H2_SPARTAN:
	case PLAYER_LOOK_MODEL_H2_ELITE:
		return h2_emblem_available();
	case PLAYER_LOOK_MODEL_H3_SPARTAN:
	case PLAYER_LOOK_MODEL_H3_ELITE:
		return catalog_get(model) != NULL;
	}
	return FALSE;
}

char const *player_looks_model_name(short model)
{
	static char const *const names[PLAYER_LOOK_MODELS] = { "Halo 1 Spartan", "Halo 2 Spartan", "Halo 3 Spartan", "Halo 2 Elite", "Halo 3 Elite" };

	return model >= 0 && model < PLAYER_LOOK_MODELS ? names[model] : names[0];
}

short player_looks_model_step(short model, short step)
{
	short index;

	for (index = 0; index < PLAYER_LOOK_MODELS; index++)
	{
		model = (short)((model + step + PLAYER_LOOK_MODELS) % PLAYER_LOOK_MODELS);
		if (player_looks_model_offered(model))
			return model;
	}
	return PLAYER_LOOK_MODEL_H1_SPARTAN;
}

boolean player_looks_model_has_armour(short model)
{
	return catalog_get(model) != NULL;
}

short player_looks_part_count(short model, short part)
{
	struct h3_model_catalog const *catalog = catalog_get(model);
	short region;

	if (part < 0 || part >= PLAYER_LOOK_PARTS || !part_region(catalog, model, part, &region))
		return 0;
	return (short)(catalog->regions[region].permutation_count + 1);
}

char const *player_looks_part_permutation(short model, short part, short choice)
{
	struct h3_model_catalog const *catalog = catalog_get(model);
	short region;

	if (choice <= 0 || !part_region(catalog, model, part, &region) || choice > catalog->regions[region].permutation_count)
		return "";
	return catalog->regions[region].permutations[choice - 1];
}

short player_looks_part_choice(short model, short part, char const *permutation)
{
	struct h3_model_catalog const *catalog = catalog_get(model);
	short region, index;

	if (!permutation[0] || !part_region(catalog, model, part, &region))
		return 0;
	for (index = 0; index < catalog->regions[region].permutation_count; index++)
	{
		if (!strcmp(catalog->regions[region].permutations[index], permutation))
			return (short)(index + 1);
	}
	return 0;
}

void player_looks_part_text(short model, short part, short choice, char *text, long text_size)
{
	char const *name = player_looks_part_permutation(model, part, choice);
	long length = 0;

	if (!name[0])
	{
		snprintf(text, (size_t)text_size, "DEFAULT");
		return;
	}
	/* ("mp_eva": "EVA", "el_air_assault": "AIR ASSAULT") */
	if (!strncmp(name, "mp_", 3) || !strncmp(name, "el_", 3))
		name += 3;
	for (; *name && length < text_size - 1; name++)
		text[length++] = *name == '_' ? ' ' : *name >= 'a' && *name <= 'z' ? (char)(*name - 'a' + 'A') : *name;
	text[length] = 0;
}

/* ---------- public code: a profile's */

void player_looks_profile_get(long profile_index, struct player_looks_profile *profile)
{
	char key[LOOK_PROFILE_KEY_SIZE];
	short index;

	memset(profile, 0, sizeof(*profile));
	file_read();
	if (!profile_key(profile_index, key, sizeof(key)) || (index = profile_slot(key, FALSE)) == NONE)
		return;
	*profile = player_looks.profiles[index];
}

boolean player_looks_profile_save(long profile_index, struct player_looks_profile const *profile)
{
	char key[LOOK_PROFILE_KEY_SIZE];
	short index;

	file_read();
	if (!profile_key(profile_index, key, sizeof(key)) || (index = profile_slot(key, TRUE)) == NONE)
		return FALSE;
	player_looks.profiles[index] = *profile;
	if (!file_write())
	{
		platform_log("player looks: the choice of %s cannot be written", key);
		return FALSE;
	}
	platform_log("player looks: %s: %s, %s", key, profile->separate ? "a look for each game" : "one look for all games",
		player_looks_model_name(profile->looks[profile->separate ? PLAYER_LOOK_SLOT_HALO1 : PLAYER_LOOK_SLOT_ALL].model));
	return TRUE;
}

struct player_look_saved const *player_looks_profile_look(struct player_looks_profile const *profile, short slot)
{
	return &profile->looks[profile->separate ? slot : PLAYER_LOOK_SLOT_ALL];
}

/* ---------- public code: the game */

void player_looks_local(short local_player_index, struct player_look *look)
{
	struct player_looks_profile profile;
	struct h2_emblem emblem;
	long profile_index = local_player_index == 0 ? player_models_first_profile() :
		player_ui_get_active_player_profile_index(local_player_index);

	player_look_default(look);
	if (test_look(look))
		return;
	player_looks_profile_get(profile_index, &profile);
	h2_emblem_profile_get(profile_index, &emblem);
	saved_to_look(player_looks_profile_look(&profile, level_halo2() ? PLAYER_LOOK_SLOT_HALO2 : PLAYER_LOOK_SLOT_HALO1),
		emblem.colors[1], look);
}

boolean player_looks_of_player(long player_index, struct player_look *look)
{
	struct player_datum *player = player_index != NONE && player_data ? player_try_and_get(player_index) : NULL;

	if (!player)
		return FALSE;
	if (player->local_player_index != NONE)
	{
		player_looks_local(player->local_player_index, look);
		return TRUE;
	}
	if (!look_net_player(player_index, look))
		return FALSE;
	/* (what came from another machine, as this one can show it: its own
	tables' indices, a stand-in for what it has no files for) */
	{
		uint8_t counts[PLAYER_LOOK_PARTS];
		struct h3_model_catalog const *catalog = catalog_get(look->model);
		short part;

		for (part = 0; part < PLAYER_LOOK_PARTS; part++)
			counts[part] = (uint8_t)(player_looks_part_count(look->model, part) > 0 ? player_looks_part_count(look->model, part) - 1 : 0);
		player_look_sanitize(look, catalog ? (uint32_t)catalog->identity : 0, h2_emblem_available(),
			player_looks_model_offered(PLAYER_LOOK_MODEL_H3_SPARTAN), player_looks_model_offered(PLAYER_LOOK_MODEL_H3_ELITE), catalog ? counts : NULL);
	}
	return TRUE;
}

short player_looks_game_visor(long player_index)
{
	long absolute = player_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) : NONE;

	return absolute != NONE && absolute < MAXIMUM_LOOK_PLAYERS && player_looks.players[absolute].known ? player_looks.players[absolute].visor :
		(short)NONE;
}

void player_looks_map_unloaded(void)
{
	/* (the renderer's table first: nothing of the packs drawn from here) */
	memset(player_looks.players, 0, sizeof(player_looks.players));
	memset(player_looks.seen, 0, sizeof(player_looks.seen));
	player_looks.worn_count = 0;
	memset(player_looks.remembered, 0, sizeof(player_looks.remembered));
	player_looks.remembered_next = 0;
}

/* the worn look of this pack: granted first (player_look_limits.h), its recipe
registered only then (another machine's look costs nothing it is not granted),
and asked for */
static short worn_of_pack(struct look_pack const *pack, short owner, short local_players)
{
	short owners[MAXIMUM_WORN];
	short index, pending = 0;

	for (index = 0; index < player_looks.worn_count; index++)
	{
		if (!strcmp(player_looks.worn[index].pack, pack->name))
			return index;
		owners[index] = player_looks.worn[index].owner;
		pending += player_looks.worn[index].model_tag == NONE;
	}
	if (!player_look_worn_grant(owners, player_looks.worn_count, owner, local_players, scene_packs_table_places() - pending) ||
		!look_pack_register(pack))
	{
		return NONE;
	}
	index = player_looks.worn_count;
	memset(&player_looks.worn[index], 0, sizeof(player_looks.worn[index]));
	snprintf(player_looks.worn[index].pack, PACK_NAME_SIZE, "%s", pack->name);
	player_looks.worn[index].model_tag = NONE;
	player_looks.worn[index].owner = owner;
	player_looks.worn[index].maps[0].biped_model = NONE;
	player_looks.worn[index].maps[1].biped_model = NONE;
	__atomic_store_n(&player_looks.worn_count, (short)(index + 1), __ATOMIC_RELEASE);
	return index;
}

static void panel_update(void);

void player_looks_update(void)
{
	short index, pass, local_players = 0;
	struct data_iterator iterator;
	struct player_datum *player;

	panel_update();
	for (index = 0; index < MAXIMUM_LOOK_PLAYERS; index++)
		player_looks.players[index].known = FALSE;
	if (!player_data || !game_in_progress() || !level_multiplayer())
		return;
	data_iterator_new(&iterator, player_data);
	while ((player = data_iterator_next(&iterator)) != NULL)
		local_players += player->local_player_index != NONE;
	/* (this machine's players first: theirs are asked for before another's) */
	for (pass = 0; pass < 2; pass++)
	{
		data_iterator_new(&iterator, player_data);
		while ((player = data_iterator_next(&iterator)) != NULL)
		{
			struct player_look look;
			long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index);
			struct look_pack pack;
			boolean local = player->local_player_index != NONE;

			if ((pass == 0) != local || absolute >= MAXIMUM_LOOK_PLAYERS || !player_looks_of_player(iterator.datum_index, &look))
				continue;
			/* (the renderer reads this table; the looks are worked out here, on
			the game's thread, and each pack once) */
			if (!player_looks.seen[absolute].valid || memcmp(&player_looks.seen[absolute].look, &look, sizeof(look)))
			{
				player_looks.seen[absolute].valid = TRUE;
				player_looks.seen[absolute].look = look;
				player_looks.seen[absolute].worn = NONE;
				if (look_pack_of(&look, level_halo2(), FALSE, &pack))
				{
					player_looks.seen[absolute].worn = worn_of_pack(&pack, local ? PLAYER_LOOK_OWNER_LOCAL :
						(short)player->network_player_data.machine_index, local_players);
				}
			}
			player_looks.players[absolute].worn = player_looks.seen[absolute].worn;
			player_looks.players[absolute].secondary = look.secondary;
			player_looks.players[absolute].visor = look.visor;
			player_looks.players[absolute].known = TRUE;
		}
	}
#ifndef HALO_VITA
	for (index = 0; index < player_looks.worn_count; index++)
	{
		struct worn_look *worn = &player_looks.worn[index];
		short state;

		if (worn->model_tag != NONE)
			continue;
		state = scene_packs_want(worn->pack);
		if (state == _scene_pack_state_loaded)
		{
			long roots[1];

			if (scene_packs_roots(worn->pack, roots, 1) == 1 && roots[0] != NONE && tag_get_group_tag(roots[0]) == 'bipd')
			{
				struct object_definition const *definition = (struct object_definition const *)tag_get('bipd', roots[0]);

				__atomic_store_n(&worn->model_tag, definition->object.model.index, __ATOMIC_RELEASE);
				platform_log("player looks: %s loaded: model %08lx", worn->pack, (unsigned long)definition->object.model.index);
			}
		}
		else if (state == _scene_pack_state_failed)
		{
			char why[SCENE_PACK_WHY_SIZE];

			scene_packs_status(worn->pack, NULL, why, sizeof(why));
			platform_log("player looks: %s not worn: %s", worn->pack, why);
			worn->model_tag = 0;
		}
	}
#endif
}

#ifndef HALO_VITA
/* a node's name without "bip01 ", spaces and capitals: Halo CE's "bip01 l
thigh", Halo 2's "l thigh" and Halo 3's "l_thigh" alike */
static void node_key(char const *name, char *key, long size)
{
	long i = 0;

	if (!strncmp(name, "bip01 ", 6))
		name += 6;
	for (; name[i] && i + 1 < size; i++)
		key[i] = name[i] == ' ' ? '_' : (name[i] >= 'A' && name[i] <= 'Z' ? (char)(name[i] + 32) : name[i]);
	key[i] = 0;
}

/* each of the worn model's nodes the same name's of the biped's model, else its
nearest ancestor's that has one */
static boolean node_map_make(struct worn_look const *worn, struct worn_node_map *map, long biped_model)
{
	struct model const *from = model_definition_get(worn->model_tag), *to = model_definition_get(biped_model);
	struct model_node const *from_nodes = (struct model_node const *)from->nodes.address;
	struct model_node const *to_nodes = (struct model_node const *)to->nodes.address;
	short i, j;

	if (from->nodes.count > MAXIMUM_DRAWN_NODES)
		return FALSE;
	map->identity = from->nodes.count == to->nodes.count;
	for (i = 0; i < from->nodes.count; i++)
	{
		short up = i, found = 0;

		while (up != NONE)
		{
			char key[40], other[40];
			boolean matched = FALSE;

			node_key(from_nodes[up].name, key, sizeof(key));
			for (j = 0; j < to->nodes.count && !matched; j++)
			{
				node_key(to_nodes[j].name, other, sizeof(other));
				if (!strcmp(key, other))
				{
					found = j;
					matched = TRUE;
				}
			}
			if (matched)
				break;
			up = from_nodes[up].parent_node_index;
		}
		map->nodes[i] = found;
		if (found != i)
			map->identity = FALSE;
	}
	map->node_count = from->nodes.count;
	map->biped_model = biped_model;
	return TRUE;
}

/* a worn pack's map to a biped's model, made once: NULL if it cannot be */
static struct worn_node_map const *node_map_of(struct worn_look *worn, long biped_model)
{
	struct worn_node_map *map;
	short index;

	for (index = 0; index < MAXIMUM_WORN_BIPEDS; index++)
	{
		if (worn->maps[index].biped_model == biped_model)
			return &worn->maps[index];
	}
	map = &worn->maps[worn->next_map];
	if (!node_map_make(worn, map, biped_model))
		return NULL;
	worn->next_map = (short)((worn->next_map + 1) % MAXIMUM_WORN_BIPEDS);
	return map;
}
#endif

void player_looks_draw(long object_index, long *model_index, real_matrix4x3 const **node_matrices, char const **region_permutations,
	real_rgb_color const **change_colors)
{
	struct unit_datum *unit;
	long absolute;
	short secondary = NONE, worn_index = NONE;
	/* (a corpse's remembered worn slot of a level gone cannot be: map_unloaded
	clears them) */
	unsigned long rgb;

#ifndef HALO_VITA
	if (object_index != NONE && object_index == menu_scene_spartan_object())
	{
		if (player_looks.preview_secondary_set)
			secondary = player_looks.preview_secondary;
	}
	else
	{
		short index;

		if (!game_in_progress() || !level_multiplayer() || !(unit = unit_try_and_get(object_index)))
			return;
		absolute = unit->unit.player_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(unit->unit.player_index) : NONE;
		if (absolute != NONE && absolute < MAXIMUM_LOOK_PLAYERS && player_looks.players[absolute].known)
		{
			worn_index = player_looks.players[absolute].worn;
			secondary = player_looks.players[absolute].secondary;
			/* (remembered: its body keeps it) */
			if (worn_index != NONE)
			{
				for (index = 0; index < MAXIMUM_REMEMBERED; index++)
				{
					if (player_looks.remembered[index].object_index == object_index)
						break;
				}
				if (index == MAXIMUM_REMEMBERED)
				{
					index = player_looks.remembered_next;
					player_looks.remembered_next = (short)((index + 1) % MAXIMUM_REMEMBERED);
					player_looks.remembered[index].object_index = object_index;
				}
				player_looks.remembered[index].worn = worn_index;
				player_looks.remembered[index].secondary = secondary;
			}
		}
		else
		{
			for (index = 0; index < MAXIMUM_REMEMBERED; index++)
			{
				if (player_looks.remembered[index].object_index == object_index && object_index != 0)
				{
					worn_index = player_looks.remembered[index].worn;
					secondary = player_looks.remembered[index].secondary;
				}
			}
		}
		if (secondary == NONE)
			return;
	}
	if (worn_index != NONE)
	{
		struct worn_look *worn = &player_looks.worn[worn_index];
		long model_tag = __atomic_load_n(&worn->model_tag, __ATOMIC_ACQUIRE);

		if (model_tag != NONE && model_tag != 0 && *model_index != NONE)
		{
			struct worn_node_map const *map = node_map_of(worn, *model_index);

			if (!map)
				return;
			if (!map->identity)
			{
				short index;

				for (index = 0; index < map->node_count; index++)
					drawn_nodes[index] = (*node_matrices)[map->nodes[index]];
				*node_matrices = drawn_nodes;
			}
			*model_index = model_tag;
			*region_permutations = drawn_permutations;
		}
	}
	/* the second colour: this engine's objects have it only where a level gave
	it. A look's is the emblem's, one of Halo 2's eighteen; without Halo 2's
	files, of Halo CE's eighteen */
	rgb = h2_emblem_available() ? h2_emblem_color_rgb(secondary) : player_cosmetics_color_rgb(secondary);
	memcpy(drawn_colors, *change_colors, sizeof(drawn_colors));
	drawn_colors[3].red = ((rgb >> 16) & 0xFF) / 255.0f;
	drawn_colors[3].green = ((rgb >> 8) & 0xFF) / 255.0f;
	drawn_colors[3].blue = (rgb & 0xFF) / 255.0f;
	/* (Halo CE's armour takes change colour A, which a Halo 2 biped leaves: the
	player's own, C) */
	if (worn_index != NONE && !strcmp(player_looks.worn[worn_index].pack, CE_SPARTAN_PACK))
		drawn_colors[0] = drawn_colors[2];
	/* (a test's colours: HALO_TEST_LOOK_COLORS="RRGGBB RRGGBB") */
	{
		char const *setting = getenv("HALO_TEST_LOOK_COLORS");
		unsigned long first, second;

		if (setting && sscanf(setting, "%lx %lx", &first, &second) == 2)
		{
			drawn_colors[2].red = ((first >> 16) & 0xFF) / 255.0f;
			drawn_colors[2].green = ((first >> 8) & 0xFF) / 255.0f;
			drawn_colors[2].blue = (first & 0xFF) / 255.0f;
			drawn_colors[3].red = ((second >> 16) & 0xFF) / 255.0f;
			drawn_colors[3].green = ((second >> 8) & 0xFF) / 255.0f;
			drawn_colors[3].blue = (second & 0xFF) / 255.0f;
		}
	}
	*change_colors = drawn_colors;
#else
	(void)object_index, (void)model_index, (void)node_matrices, (void)region_permutations, (void)change_colors, (void)unit, (void)absolute,
		(void)secondary, (void)worn_index, (void)rgb;
#endif
}

void player_looks_packs_prune(void)
{
#ifndef HALO_VITA
	/* (each look is a pack of tens of MB in t:\packs: only the latest kept) */
	char directory[1024], entry[256];
	struct { char name[48]; unsigned long seconds; } packs[MAXIMUM_KEPT_PACKS + 1];
	short count = 0;
	void *listing;

	platform_translate_path("t:\\packs", directory, sizeof(directory));
	listing = posix_directory_open(directory);
	while (listing && posix_directory_next(listing, entry, sizeof(entry)))
	{
		char path[1300];
		struct posix_file_information information;
		long length = (long)strlen(entry);
		short index, oldest = 0;

		if (strncmp(entry, "h3_", 3) || length < 6 || length >= 48 || strcmp(entry + length - 5, ".pack"))
			continue;
		snprintf(path, sizeof(path), "%s/%s", directory, entry);
		if (posix_stat(path, &information) != 0)
			continue;
		snprintf(packs[count].name, sizeof(packs[count].name), "%s", entry);
		packs[count].seconds = information.modification_seconds;
		count++;
		if (count <= MAXIMUM_KEPT_PACKS)
			continue;
		/* (one too many: the oldest goes, its mark too) */
		for (index = 1; index < count; index++)
		{
			if (packs[index].seconds < packs[oldest].seconds)
				oldest = index;
		}
		snprintf(path, sizeof(path), "%s/%s", directory, packs[oldest].name);
		remove(path);
		snprintf(path, sizeof(path), "%s/%s.ok", directory, packs[oldest].name);
		remove(path);
		platform_log("player looks: %s removed, the oldest of the looks kept", packs[oldest].name);
		packs[oldest] = packs[--count];
	}
	if (listing)
		posix_directory_close(listing);
#endif
}

char const *player_looks_preview_pack(struct player_look_saved const *saved)
{
	static char name[PACK_NAME_SIZE];
	struct player_look look;
	struct look_pack pack;

	saved_to_look(saved, 0, &look);
	if (look.model == PLAYER_LOOK_MODEL_H1_SPARTAN || !look_pack_of(&look, FALSE, TRUE, &pack) || !look_pack_register(&pack))
		return NULL;
	snprintf(name, sizeof(name), "%s", pack.name);
	return name;
}

void player_looks_preview_secondary(short color)
{
	player_looks.preview_secondary = color;
	player_looks.preview_secondary_set = color != NONE;
}

/* ---------- the settings panel (its own thread)

The first local player's profile's looks, a copy the panel reads and changes;
each change queued, the game saves it at the top of a frame */

enum
{
	PANEL_REQUESTS = 16,
	PANEL_NAME_SIZE = 28,
};

static struct
{
	int volatile lock;
	boolean read;
	struct player_looks_profile profile;
	short game;
	struct { short row; short index; } requests[PANEL_REQUESTS];
	int volatile request_read, request_written;
	char names[H3_CATALOG_MAXIMUM_PERMUTATIONS + 1][PANEL_NAME_SIZE];
} looks_panel;

static void panel_take(void)
{
	while (__atomic_exchange_n(&looks_panel.lock, 1, __ATOMIC_ACQUIRE))
		;
}

static void panel_give(void)
{
	__atomic_store_n(&looks_panel.lock, 0, __ATOMIC_RELEASE);
}

static struct player_look_saved *panel_look(void)
{
	return &looks_panel.profile.looks[looks_panel.profile.separate ? looks_panel.game : PLAYER_LOOK_SLOT_ALL];
}

static short panel_part(int row)
{
	return (short)(row - PLAYER_LOOKS_PANEL_HELMET);
}

static boolean panel_several_models(void)
{
	return player_looks_model_step(PLAYER_LOOK_MODEL_H1_SPARTAN, 1) != PLAYER_LOOK_MODEL_H1_SPARTAN;
}

int player_looks_panel_offered(int row)
{
	if (!looks_panel.read || !panel_several_models())
		return 0;
	switch (row)
	{
	case PLAYER_LOOKS_PANEL_MODEL:
	case PLAYER_LOOKS_PANEL_ALL_GAMES:
	case PLAYER_LOOKS_PANEL_VISOR:
		return 1;
	case PLAYER_LOOKS_PANEL_GAME:
		return looks_panel.profile.separate;
	}
	return row >= PLAYER_LOOKS_PANEL_HELMET && row < PLAYER_LOOKS_PANEL_ROWS && player_looks_part_count(panel_look()->model, panel_part(row)) > 0;
}

int player_looks_panel_count(int row)
{
	switch (row)
	{
	case PLAYER_LOOKS_PANEL_MODEL:
	{
		short model;
		int count = 0;

		for (model = 0; model < PLAYER_LOOK_MODELS; model++)
			count += player_looks_model_offered(model) ? 1 : 0;
		return count;
	}
	case PLAYER_LOOKS_PANEL_ALL_GAMES:
		return 2;
	case PLAYER_LOOKS_PANEL_GAME:
		return PLAYER_LOOK_SLOTS - PLAYER_LOOK_SLOT_HALO1;
	case PLAYER_LOOKS_PANEL_VISOR:
		return PLAYER_LOOK_VISORS;
	}
	return player_looks_part_count(panel_look()->model, panel_part(row));
}

/* the index-th model offered */
static short panel_model(int index)
{
	short model;

	for (model = 0; model < PLAYER_LOOK_MODELS; model++)
	{
		if (player_looks_model_offered(model) && index-- == 0)
			return model;
	}
	return PLAYER_LOOK_MODEL_H1_SPARTAN;
}

char const *player_looks_panel_name(int row, int index)
{
	static char const *const games[] = { "Halo CE", "Halo 2", "Halo 3" };

	switch (row)
	{
	case PLAYER_LOOKS_PANEL_MODEL:
		return player_looks_model_name(panel_model(index));
	case PLAYER_LOOKS_PANEL_ALL_GAMES:
		return index ? "Off" : "On";
	case PLAYER_LOOKS_PANEL_GAME:
		return games[index >= 0 && index < 3 ? index : 0];
	case PLAYER_LOOKS_PANEL_VISOR:
		return player_cosmetics_visor_name((short)index);
	}
	if (index < 0 || index > H3_CATALOG_MAXIMUM_PERMUTATIONS)
		return "";
	player_looks_part_text(panel_look()->model, panel_part(row), (short)index, looks_panel.names[index], PANEL_NAME_SIZE);
	return looks_panel.names[index];
}

int player_looks_panel_chosen(int row)
{
	struct player_look_saved const *look = panel_look();

	switch (row)
	{
	case PLAYER_LOOKS_PANEL_MODEL:
	{
		int index, count = player_looks_panel_count(row);

		for (index = 0; index < count; index++)
		{
			if (panel_model(index) == look->model)
				return index;
		}
		return 0;
	}
	case PLAYER_LOOKS_PANEL_ALL_GAMES:
		return looks_panel.profile.separate ? 1 : 0;
	case PLAYER_LOOKS_PANEL_GAME:
		return looks_panel.game - PLAYER_LOOK_SLOT_HALO1;
	case PLAYER_LOOKS_PANEL_VISOR:
		return look->visor;
	}
	return player_looks_part_choice(look->model, panel_part(row), look->parts[panel_part(row)]);
}

void player_looks_panel_choose(int row, int index)
{
	struct player_look_saved *look;

	panel_take();
	look = panel_look();
	switch (row)
	{
	case PLAYER_LOOKS_PANEL_MODEL:
		look->model = (unsigned char)panel_model(index);
		break;
	case PLAYER_LOOKS_PANEL_ALL_GAMES:
		looks_panel.profile.separate = index != 0;
		break;
	case PLAYER_LOOKS_PANEL_GAME:
		looks_panel.game = (short)(PLAYER_LOOK_SLOT_HALO1 + (index >= 0 && index < 3 ? index : 0));
		break;
	case PLAYER_LOOKS_PANEL_VISOR:
		look->visor = (unsigned char)(index >= 0 && index < PLAYER_LOOK_VISORS ? index : 0);
		break;
	default:
		if (row >= PLAYER_LOOKS_PANEL_HELMET && row < PLAYER_LOOKS_PANEL_ROWS)
			snprintf(look->parts[panel_part(row)], PLAYER_LOOK_PART_NAME_SIZE, "%s",
				player_looks_part_permutation(look->model, panel_part(row), (short)index));
		break;
	}
	__atomic_store_n(&looks_panel.request_written, 1, __ATOMIC_RELEASE);
	panel_give();
}

/* the panel's copy read, and a change saved (the game's thread) */
static void panel_update(void)
{
	long profile_index = player_models_first_profile();

	if (profile_index == NONE)
		return;
	if (!looks_panel.read)
	{
		struct player_looks_profile profile;

		player_looks_model_offered(PLAYER_LOOK_MODEL_H3_SPARTAN);
		player_looks_model_offered(PLAYER_LOOK_MODEL_H3_ELITE);
		player_looks_profile_get(profile_index, &profile);
		panel_take();
		looks_panel.profile = profile;
		looks_panel.game = PLAYER_LOOK_SLOT_HALO1;
		looks_panel.read = TRUE;
		panel_give();
	}
	if (__atomic_load_n(&looks_panel.request_written, __ATOMIC_ACQUIRE))
	{
		struct player_looks_profile profile;
		struct h2_emblem emblem;
		short h2_model;

		panel_take();
		profile = looks_panel.profile;
		looks_panel.request_written = 0;
		panel_give();
		player_looks_profile_save(profile_index, &profile);
		/* (Halo 2's species is its look's) */
		h2_model = player_looks_profile_look(&profile, PLAYER_LOOK_SLOT_HALO2)->model;
		h2_emblem_profile_get(profile_index, &emblem);
		emblem.model = (uint8_t)(h2_model == PLAYER_LOOK_MODEL_H2_ELITE || h2_model == PLAYER_LOOK_MODEL_H3_ELITE);
		h2_emblem_profile_save_separate(profile_index, &emblem, profile.separate);
	}
}

boolean player_looks_command(char const *arguments)
{
	short model, part;
	int row = 0, index = 0;

	/* ("looks panel <row> <index>": what the settings panel's rows do, the
	tests' way to them) */
	if (sscanf(arguments, "panel %d %d", &row, &index) == 2)
	{
		player_looks_panel_choose(row, index);
		return TRUE;
	}
	for (model = 0; model < PLAYER_LOOK_MODELS; model++)
	{
		platform_log("player looks: %s: %s", player_looks_model_name(model), player_looks_model_offered(model) ? "offered" : "hidden");
		for (part = 0; part < PLAYER_LOOK_PARTS; part++)
		{
			if (player_looks_part_count(model, part))
				platform_log("player looks:   part %d: %d choices", part, player_looks_part_count(model, part));
		}
	}
	return TRUE;
}
