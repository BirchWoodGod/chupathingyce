/*
H3_SAVED_GAME.C

port: a Halo 3 mission's last checkpoint kept in the profile's folder (h3_saved_game.h).

The campaign's file, savegame_h3_campaign.bin, beside the engine's savegame_h3.bin:
- a header: its kind and version; the mission's scenario, its difficulty; the game state's checksum and tick it goes
  with; a print of the made level (each tag's group and name, the structure BSP parts' own tags left out - they
  change as the parts come and go) and of the parts' layout (each part's id and size); a checksum of what follows;
  the build that wrote it (for the log). A saved game that cannot be taken back on a fresh load says why instead and
  holds no parts.
- then each part the campaign keeps with a checkpoint (h3_campaign.c's h3_campaign_checkpoint_part): its id, its
  size, its bytes.

Halo 3 writes its saved game at SAVE AND QUIT only, from the last checkpoint, and not in co-op (main.cpp's
main_save_map_and_exit_private in summers-aaron/halo-3-xbox-360 f0728e3: game_state_revert, then
saved_game_files_write_saved_game_state; its checkpoints are written to the cache drive, not the profile).
*/

#include "cseries.h"
#include "h3_saved_game.h"
#include "h3_level.h"
#include "cache/cache_files.h"
#include "saved games/game_state.h"
#include "tag_files/tag_files.h"
#include "main/main.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);
boolean game_state_port_profile_directory(char *path);
boolean h3_level_part_object(long definition_index);
const char *build_identity_version(void);
const char *build_identity_commit(void);
extern long global_scenario_index;

#define H3SG_MAGIC "H3CKPT1"
/* (the layout of this file and of what it holds: a part's meaning changed without its size is a new version) */
#define H3SG_VERSION 1
#define H3SG_FILE "savegame_h3_campaign.bin"
#define H3SG_IMAGE_FILE "savegame_h3.bin"
#define H3SG_MOST_PARTS 32
#define H3SG_MOST_BYTES (256UL * 1024 * 1024)

struct h3sg_header
{
	char magic[8];
	uint32_t version, header_size;
	char map[256];
	int32_t difficulty;
	uint32_t image_checksum;
	int32_t tick;
	uint32_t level_print, layout_print;
	uint32_t part_count;
	uint32_t data_size, data_checksum;
	char refused[160];          /* (why it cannot be taken back: empty, it can) */
	char build_version[48], build_commit[48];
};

struct h3sg_part
{
	uint32_t id, size;
};

static struct
{
	boolean resume_asked;
	boolean accepted;           /* (the saved game's campaign side read and checked: the engine may take its game state) */
	boolean taken;              /* (the engine took it: put back at the level's first update) */
	boolean resumed;            /* (this level's game begun from the saved game, put back whole) */
	unsigned char *data;        /* (the parts, as read) */
	uint32_t data_size, part_count;
	long tick;
} h3sg;

/* ---------- private code */

static uint32_t print_bytes(uint32_t print, void const *bytes, unsigned long size)
{
	unsigned char const *at = bytes;
	unsigned long i;

	for (i = 0; i < size; i++)
		print = (print ^ at[i]) * 16777619u;
	return print;
}

/* the made level: each tag's group and name, in order, but the structure BSP parts' own */
static uint32_t level_print(void)
{
	struct tag_iterator iterator;
	uint32_t print = 2166136261u;
	long index, count = 0;

	tag_iterator_new(&iterator, NONE);
	while ((index = tag_iterator_next(&iterator)) != NONE)
	{
		unsigned long group = tag_get_group_tag(index);
		char const *name = tag_get_name(index);

		if (h3_level_part_object(index))
			continue;
		print = print_bytes(print, &group, sizeof(group));
		if (name)
			print = print_bytes(print, name, strlen(name) + 1);
		count++;
	}
	return print_bytes(print, &count, sizeof(count));
}

/* the parts' ids and sizes as this level and build keep them (a part of any size counts by its id alone) */
static uint32_t layout_print(void)
{
	uint32_t print = 2166136261u + H3SG_VERSION;
	long i;

	for (i = 0; i < h3_campaign_checkpoint_part_count(); i++)
	{
		unsigned long id, size = h3_campaign_checkpoint_part(i, &id, NULL, 0, TRUE);

		print = print_bytes(print, &id, sizeof(id));
		print = print_bytes(print, &size, sizeof(size));
	}
	return print;
}

static boolean file_path(char *path, unsigned long size, char const *name)
{
	char directory[256];

	if (!game_state_port_profile_directory(directory) || strlen(directory) + strlen(name) + 1 > size)
		return FALSE;
	snprintf(path, size, "%s%s", directory, name);
	return TRUE;
}

static void pending_free(void)
{
	/* (cseries.h's free, debug_free: never given NULL) */
	if (h3sg.data)
		free(h3sg.data);
	h3sg.data = NULL;
	h3sg.data_size = h3sg.part_count = 0;
	h3sg.accepted = h3sg.taken = FALSE;
}

/* the saved game not taken: said in the log and on screen; the mission begins from its start */
static void refuse(char const *map, char const *why)
{
	platform_log("h3 saved game: %s not taken back: %s; the mission begins from its start", map, why);
#ifdef HALO_GUIDE
	{
		void guide_toast(char const *title, char const *line);

		guide_toast("SAVED GAME NOT LOADED", why);
	}
#endif
}

static boolean file_write(char const *path, struct h3sg_header const *header, unsigned char const *data)
{
	char temporary[300];
	FILE *file;
	boolean written;

	snprintf(temporary, sizeof(temporary), "%s.new", path);
	if (!(file = fopen(temporary, "wb")))
		return FALSE;
	written = fwrite(header, sizeof(*header), 1, file) == 1 && (!header->data_size || fwrite(data, header->data_size, 1, file) == 1);
	written = fclose(file) == 0 && written;
	if (!written || rename(temporary, path) != 0)
	{
		remove(temporary);
		return FALSE;
	}
	return TRUE;
}

/* ---------- public code */

boolean h3_saved_game_level(void)
{
	return global_scenario_index != NONE && h3_campaign_mission_named();
}

void h3_saved_game_resume_asked(boolean asked)
{
	h3sg.resume_asked = asked;
}

void h3_saved_game_write(void)
{
	struct h3sg_header header;
	struct game_state_header image_header;
	char path[300], why[160];
	unsigned char *data = NULL;
	unsigned long size = 0, at = 0;
	long tick, i, count = h3_campaign_checkpoint_part_count();

	if (!h3_saved_game_level())
	{
		platform_log("h3 saved game: %s is not one of Halo 3's missions (made %d): no saved game of its own",
			global_scenario_index != NONE ? tag_get_name(global_scenario_index) : "no level", (int)h3_level_direct_loaded());
		return;
	}
	if (!file_path(path, sizeof(path), H3SG_FILE))
	{
		platform_log("h3 saved game: no profile in use: the checkpoint is not kept");
		return;
	}
	/* (the engine's game state as it wrote it: the campaign's side goes with that one) */
	if (!game_state_read_persistent_storage_header(&image_header, sizeof(image_header)) || !image_header.checksum)
	{
		remove(path);
		platform_log("h3 saved game: the engine wrote no game state: no saved game");
		return;
	}
	memset(&header, 0, sizeof(header));
	memcpy(header.magic, H3SG_MAGIC, sizeof(header.magic));
	header.version = H3SG_VERSION;
	header.header_size = sizeof(header);
	snprintf(header.map, sizeof(header.map), "%s", tag_get_name(global_scenario_index));
	header.difficulty = image_header.difficulty;
	header.image_checksum = (uint32_t)image_header.checksum;
	snprintf(header.build_version, sizeof(header.build_version), "%s", build_identity_version());
	snprintf(header.build_commit, sizeof(header.build_commit), "%s", build_identity_commit());
	if (!h3_campaign_checkpoint_writable(why, sizeof(why), &tick))
		snprintf(header.refused, sizeof(header.refused), "%s", why);
	else
	{
		char line[400];

		/* (the game reverted to the checkpoint: its state as written) */
		h3_campaign_checkpoint_line(line, sizeof(line));
		platform_log("h3 saved game: the checkpoint written: %s", line);
	}
	if (!header.refused[0])
	{
		for (i = 0; i < count; i++)
			size += sizeof(struct h3sg_part) + h3_campaign_checkpoint_part(i, NULL, NULL, 0, FALSE);
		if (count > H3SG_MOST_PARTS || size > H3SG_MOST_BYTES || !(data = malloc(size ? size : 1)))
			snprintf(header.refused, sizeof(header.refused), "the checkpoint was too big to keep (%lu bytes)", size);
	}
	if (data)
	{
		for (i = 0; i < count; i++)
		{
			struct h3sg_part part;
			unsigned long id, part_size = h3_campaign_checkpoint_part(i, &id, NULL, 0, FALSE);

			part.id = (uint32_t)id;
			part.size = (uint32_t)part_size;
			memcpy(data + at, &part, sizeof(part));
			at += sizeof(part);
			h3_campaign_checkpoint_part(i, NULL, data + at, part_size, FALSE);
			at += part_size;
		}
		header.tick = (int32_t)tick;
		header.level_print = level_print();
		header.layout_print = layout_print();
		header.part_count = (uint32_t)count;
		header.data_size = (uint32_t)at;
		header.data_checksum = print_bytes(2166136261u, data, at);
	}
	if (!file_write(path, &header, data))
		platform_log("h3 saved game: %s could not be written", path);
	else if (header.refused[0])
		platform_log("h3 saved game: %s: written without the checkpoint: %s", path, header.refused);
	else
		platform_log("h3 saved game: the checkpoint of tick %ld of %s on difficulty %d written to %s (%lu bytes in %ld parts, level %08lx, "
			"layout %08lx)", tick, header.map, (int)header.difficulty, path, at, count, (unsigned long)header.level_print,
			(unsigned long)header.layout_print);
	if (data)
		free(data);
}

/* (game_state.c, the level's start, before the engine takes its saved game: halo2_hooks.h) TRUE to let the engine take
it - a level not one of Halo 3's missions as before; a Halo 3 mission's only after RESUME SOLO GAME and with its
campaign side whole and of this level */
int halo2_saved_game_acceptable(char const *map_name, short difficulty, unsigned long checksum)
{
	struct h3sg_header header;
	char path[300], why[200];
	FILE *file = NULL;
	unsigned char *data = NULL;
	boolean asked = h3sg.resume_asked;
	unsigned long at = 0;
	long i;

	h3sg.resumed = FALSE;
	if (!h3_saved_game_level())
		return TRUE;
	h3sg.resume_asked = FALSE;
	pending_free();
	why[0] = 0;
	if (!asked)
	{
		platform_log("h3 saved game: %s begun from its start (not RESUME SOLO GAME): the saved game not taken", map_name);
		return FALSE;
	}
	if (!file_path(path, sizeof(path), H3SG_FILE) || !(file = fopen(path, "rb")))
		snprintf(why, sizeof(why), "its mission's checkpoint is missing");
	else if (fread(&header, sizeof(header), 1, file) != 1 || memcmp(header.magic, H3SG_MAGIC, sizeof(header.magic)) ||
		header.header_size != sizeof(header))
		snprintf(why, sizeof(why), "its mission's checkpoint is not one this build reads");
	else if (header.version != H3SG_VERSION)
		snprintf(why, sizeof(why), "it was saved by another version of the game (checkpoint version %lu, this build's %d)",
			(unsigned long)header.version, H3SG_VERSION);
	else if ((header.map[sizeof(header.map) - 1] = 0, header.refused[sizeof(header.refused) - 1] = 0, header.refused[0]))
		snprintf(why, sizeof(why), "%s", header.refused);
	else if (strcmp(header.map, map_name) || strcmp(header.map, tag_get_name(global_scenario_index)))
		snprintf(why, sizeof(why), "its checkpoint is of another mission");
	else if (header.difficulty != difficulty)
		snprintf(why, sizeof(why), "its checkpoint is of another difficulty");
	else if (header.image_checksum != (uint32_t)checksum)
		snprintf(why, sizeof(why), "its checkpoint is not the one its game state was saved with");
	else if (header.layout_print != layout_print() || header.part_count != (uint32_t)h3_campaign_checkpoint_part_count())
		snprintf(why, sizeof(why), "it was saved by another build (its checkpoint's layout differs)");
	else if (header.level_print != level_print())
		snprintf(why, sizeof(why), "the level is made differently in this build or from these files");
	else if (header.data_size > H3SG_MOST_BYTES || !(data = malloc(header.data_size ? header.data_size : 1)) ||
		(header.data_size && fread(data, header.data_size, 1, file) != 1) ||
		print_bytes(2166136261u, data, header.data_size) != header.data_checksum)
		snprintf(why, sizeof(why), "its checkpoint is damaged");
	if (file)
		fclose(file);
	/* (each part where this level has it, of its size) */
	for (i = 0; !why[0] && i < (long)header.part_count; i++)
	{
		struct h3sg_part part;
		unsigned long id, expected;

		expected = h3_campaign_checkpoint_part(i, &id, NULL, 0, TRUE);
		if (at + sizeof(part) > header.data_size)
		{
			snprintf(why, sizeof(why), "its checkpoint is damaged");
			break;
		}
		memcpy(&part, data + at, sizeof(part));
		at += sizeof(part);
		if (part.id != id || (expected != H3_CHECKPOINT_PART_ANY_SIZE && part.size != expected) || at + part.size > header.data_size)
			snprintf(why, sizeof(why), "it was saved by another build (its checkpoint's part %lu differs)", (unsigned long)part.id);
		at += part.size;
	}
	if (why[0])
	{
		if (data)
			free(data);
		refuse(map_name, why);
		return FALSE;
	}
	h3sg.data = data;
	h3sg.data_size = header.data_size;
	h3sg.part_count = header.part_count;
	h3sg.tick = header.tick;
	h3sg.accepted = TRUE;
	platform_log("h3 saved game: %s's checkpoint of tick %ld read (written by %s %s): the game state taken with it", map_name,
		(long)header.tick, header.build_version, header.build_commit);
	return TRUE;
}

/* (game_state.c, the engine's saved game taken) */
void halo2_saved_game_taken(void)
{
	if (h3sg.accepted && h3_saved_game_level())
		h3sg.taken = TRUE;
}

boolean h3_saved_game_taken(void)
{
	return h3sg.taken;
}

boolean h3_saved_game_apply(void)
{
	unsigned long at = 0;
	long i;
	boolean whole = h3sg.taken && h3sg.data;

	for (i = 0; whole && i < (long)h3sg.part_count; i++)
	{
		struct h3sg_part part;

		memcpy(&part, h3sg.data + at, sizeof(part));
		at += sizeof(part);
		whole = h3_campaign_checkpoint_part(i, NULL, h3sg.data + at, part.size, TRUE) == part.size;
		at += part.size;
	}
	if (whole)
	{
		h3_campaign_checkpoint_parts_put();
		h3sg.resumed = TRUE;
		platform_log("h3 saved game: the campaign's checkpoint of tick %ld put back (%lu bytes in %lu parts)", h3sg.tick,
			(unsigned long)h3sg.data_size, (unsigned long)h3sg.part_count);
	}
	pending_free();
	return whole;
}

boolean h3_saved_game_resumed(void)
{
	/* (taken by the engine: the level's first update puts the rest back) */
	return h3sg.resumed || h3sg.taken;
}

void h3_saved_game_discard(char const *why)
{
	char path[300];
	boolean let_go = FALSE;

	if (file_path(path, sizeof(path), H3SG_FILE))
		let_go = remove(path) == 0;
	if (file_path(path, sizeof(path), H3SG_IMAGE_FILE))
		let_go = remove(path) == 0 || let_go;
	if (let_go)
		platform_log("h3 saved game: %s begun from its start: the profile's saved game let go", why);
}
