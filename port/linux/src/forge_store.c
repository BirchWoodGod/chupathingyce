/*
FORGE_STORE.C

Forge's layouts on disk (forge_store.h): <save root>/forge/<map>/<name>.hmv.

What is never done here: open a name this port did not make (a folder whose
name is not a map's, a file whose name is not a layout's are passed over),
take a byte of a file before the validator has passed all of it
(forge_file_decode, its folder's map expected), or leave a file half
written. A save writes <name>.hmv.tmp, checks the write (every byte, the
close), reads it back through the validator, and only then puts it in
place: the old file, if it passes the validator, renamed <name>.hmv.prev
(the last good copy, which a load and a list fall back to when the file
fails its checks; a failing one is kept as .bad), the new one renamed in.
Whatever fails, the temporary file is deleted and the old one is where it
was. Before writing, the disk must have the file's size and
FORGE_STORE_SPACE_MARGIN free.

SPDX-FileCopyrightText: 2026 BirchWoodGod
SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#include "port_folders.h"
#include "posix.h"
#include "forge_store.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* (the map pictures' PNGs: forge_store_topdown_*) */
#define STBIW_ASSERT(x) ((void)0)
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#define STBI_WRITE_NO_STDIO
#include "../../third_party/stb/stb_image_write.h"
#define STBI_ASSERT(x) ((void)0)
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_STATIC
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include "../../third_party/stb/stb_image.h"

/* (the game's: platform.h, which this unit leaves out to build alone in
the tests) */
const char *platform_folder(enum port_folder folder);
void platform_log(const char *format, ...);

/* ---------- constants */

#define FORGE_STORE_PATH_SIZE 512
#define FORGE_STORE_SPACE_MARGIN (256 * 1024)
#define FORGE_STORE_TEMPORARY_EXTENSION ".tmp"
#define FORGE_STORE_OLD_EXTENSION ".prev"
#define FORGE_STORE_BAD_EXTENSION ".bad"
/* the most map folders looked in */
#define FORGE_STORE_MAXIMUM_MAPS 64
/* a save under a title's name: the most numbers tried after it */
#define FORGE_STORE_MAXIMUM_NUMBER 999


/* ---------- private code */

static void forge_store_why(
	char *why,
	int why_size,
	char const *text)
{
	if (why && why_size > 0)
		snprintf(why, (size_t)why_size, "%s", text);
}

static int forge_store_root(
	char *path,
	int size)
{
	char const *folder = platform_folder(_port_folder_forge);

	return folder && folder[0] && snprintf(path, (size_t)size, "%s", folder) < size;
}

static int forge_store_file_path(
	char const *map_name,
	char const *file_name,
	char const *extension,
	char *path,
	int size)
{
	char folder[FORGE_STORE_PATH_SIZE];

	if (!forge_file_name_valid(file_name) || !forge_store_folder(map_name, 0, folder, sizeof(folder)))
		return 0;
	return snprintf(path, (size_t)size, "%s/%s%s", folder, file_name, extension ? extension : "") < size;
}

static int forge_store_file_exists(
	char const *path)
{
	struct posix_file_information information;

	return posix_stat(path, &information) == 0 && !(information.flags & _posix_file_is_directory);
}

/* a file's bytes, at most FORGE_FILE_MAXIMUM_SIZE (one larger is read one
byte past it, and refused by the validator); the count, or -1 */
static int forge_store_read(
	char const *path,
	unsigned char *bytes,
	int capacity)
{
	FILE *file = fopen(path, "rb");
	size_t count;

	if (!file)
		return -1;
	count = fread(bytes, 1, (size_t)capacity, file);
	fclose(file);
	return (int)count;
}

/* bytes written to path whole: 1, or 0 (the file deleted) */
static int forge_store_write(
	char const *path,
	unsigned char const *bytes,
	int size)
{
	FILE *file = fopen(path, "wb");
	int written = 1;
	int count = size;

	if (!file)
		return 0;
	if (fwrite(bytes, 1, (size_t)count, file) != (size_t)count)
		written = 0;
	if (fflush(file) != 0)
		written = 0;
	if (fclose(file) != 0)
		written = 0;
	if (!written)
		remove(path);
	return written;
}

/* (a file that failed its checks: whether its .prev, the last good copy,
passes; layout is then filled from it) */
static int forge_store_prev_good(char const *map_name, char const *name, unsigned char *bytes,
	struct forge_file_layout *layout)
{
	char prev[FORGE_STORE_PATH_SIZE];
	int size;

	if (!forge_store_file_path(map_name, name, FORGE_STORE_OLD_EXTENSION, prev, sizeof(prev)))
		return 0;
	size = forge_store_read(prev, bytes, FORGE_FILE_MAXIMUM_SIZE + 1);
	if (size < 0 || forge_file_decode(bytes, size, map_name, layout, NULL, 0) != _forge_file_ok)
		return 0;
	platform_log("forge store: %s/%s restored from the last good copy", map_name, name);
	return 1;
}

static void forge_store_entry_fill(
	struct forge_store_entry *entry,
	char const *map_name,
	char const *file_name,
	struct forge_file_layout const *layout,
	unsigned long size)
{
	memset(entry, 0, sizeof(*entry));
	snprintf(entry->map_name, sizeof(entry->map_name), "%s", map_name);
	snprintf(entry->file_name, sizeof(entry->file_name), "%s", file_name);
	entry->size = size;
	if (!layout)
	{
		entry->damaged = 1;
		snprintf(entry->title, sizeof(entry->title), "%s", file_name);
		return;
	}
	snprintf(entry->title, sizeof(entry->title), "%s", layout->title);
	snprintf(entry->author, sizeof(entry->author), "%s", layout->author);
	snprintf(entry->description, sizeof(entry->description), "%s", layout->description);
	snprintf(entry->date, sizeof(entry->date), "%s", layout->date);
	entry->objects = layout->record_count;
	entry->packs = layout->pack_count;
}

/* a map's folder's layouts added to the list */
static int forge_store_list_map(
	char const *map_name,
	struct forge_store_entry *entries,
	int count,
	int capacity,
	unsigned char *bytes,
	struct forge_file_layout *layout)
{
	char folder[FORGE_STORE_PATH_SIZE];
	char name[256];
	void *directory;

	if (!forge_store_folder(map_name, 0, folder, sizeof(folder)))
		return count;
	directory = posix_directory_open(folder);
	if (!directory)
		return count;
	while (count < capacity && posix_directory_next(directory, name, sizeof(name)))
	{
		char path[FORGE_STORE_PATH_SIZE];
		char why[96];
		int size;
		int length = (int)strlen(name);

		/* (a save's temporary file left by a stop part way: deleted) */
		if (length > 8 && !strcmp(name + length - 8, FORGE_FILE_EXTENSION FORGE_STORE_TEMPORARY_EXTENSION))
		{
			name[length - 4] = 0;
			if (forge_file_name_valid(name) && forge_store_file_path(map_name, name, FORGE_STORE_TEMPORARY_EXTENSION, path,
				sizeof(path)))
			{
				remove(path);
				platform_log("forge store: %s/%s.tmp, a save's temporary file, deleted", map_name, name);
			}
			continue;
		}
		if (!forge_file_name_valid(name) || !forge_store_file_path(map_name, name, NULL, path, sizeof(path)) ||
			!forge_store_file_exists(path))
		{
			continue;
		}
		size = forge_store_read(path, bytes, FORGE_FILE_MAXIMUM_SIZE + 1);
		if (size < 0)
			continue;
		if (forge_file_decode(bytes, size, map_name, layout, why, sizeof(why)) != _forge_file_ok &&
			!forge_store_prev_good(map_name, name, bytes, layout))
		{
			platform_log("forge store: %s/%s refused: %s", map_name, name, why);
			forge_store_entry_fill(&entries[count++], map_name, name, NULL, (unsigned long)size);
			continue;
		}
		forge_store_entry_fill(&entries[count++], map_name, name, layout, (unsigned long)size);
	}
	posix_directory_close(directory);
	return count;
}

/* two texts compared with ASCII's letters' case ignored */
static int forge_store_compare_text(
	char const *left,
	char const *right)
{
	for (;; left++, right++)
	{
		int a = (unsigned char)*left;
		int b = (unsigned char)*right;

		if (a >= 'A' && a <= 'Z')
			a += 'a' - 'A';
		if (b >= 'A' && b <= 'Z')
			b += 'a' - 'A';
		if (a != b || !a)
			return a - b;
	}
}

static int forge_store_entry_compare(
	void const *a,
	void const *b)
{
	struct forge_store_entry const *left = a;
	struct forge_store_entry const *right = b;
	int order = strcmp(left->map_name, right->map_name);

	if (order)
		return order;
	if (left->damaged != right->damaged)
		return left->damaged - right->damaged;
	order = forge_store_compare_text(left->title, right->title);
	return order ? order : strcmp(left->file_name, right->file_name);
}

/* ---------- public code */

int forge_store_folder(
	char const *map_name,
	int make,
	char *path,
	int size)
{
	char root[FORGE_STORE_PATH_SIZE];

	if (!forge_store_root(root, sizeof(root)))
		return 0;
	if (make)
		posix_make_directory(root);
	if (!map_name)
		return snprintf(path, (size_t)size, "%s", root) < size;
	if (!forge_file_map_name_valid(map_name) || snprintf(path, (size_t)size, "%s/%s", root, map_name) >= size)
		return 0;
	if (make)
		posix_make_directory(path);
	return 1;
}

int forge_store_list(
	char const *map_name,
	struct forge_store_entry *entries,
	int capacity)
{
	unsigned char *bytes;
	struct forge_file_layout *layout;
	int count = 0;

	if (!entries || capacity <= 0)
		return 0;
	if (capacity > FORGE_STORE_MAXIMUM_LISTED)
		capacity = FORGE_STORE_MAXIMUM_LISTED;
	bytes = malloc(FORGE_FILE_MAXIMUM_SIZE + 1);
	layout = malloc(sizeof(*layout));
	if (!bytes || !layout)
	{
		free(bytes);
		free(layout);
		return 0;
	}
	if (map_name)
	{
		count = forge_store_list_map(map_name, entries, 0, capacity, bytes, layout);
	}
	else
	{
		char root[FORGE_STORE_PATH_SIZE];
		char maps[FORGE_STORE_MAXIMUM_MAPS][FORGE_FILE_MAP_NAME_SIZE];
		char name[256];
		int map_count = 0;
		int map_index;
		void *directory;

		/* (the map folders' names first: each is listed after the walk) */
		if (forge_store_folder(NULL, 0, root, sizeof(root)) && (directory = posix_directory_open(root)) != NULL)
		{
			while (map_count < FORGE_STORE_MAXIMUM_MAPS && posix_directory_next(directory, name, sizeof(name)))
			{
				if (forge_file_map_name_valid(name))
					snprintf(maps[map_count++], sizeof(maps[0]), "%s", name);
			}
			posix_directory_close(directory);
		}
		for (map_index = 0; map_index < map_count && count < capacity; map_index++)
			count = forge_store_list_map(maps[map_index], entries, count, capacity, bytes, layout);
	}
	free(bytes);
	free(layout);
	qsort(entries, (size_t)count, sizeof(entries[0]), forge_store_entry_compare);
	return count;
}

int forge_store_load(
	char const *map_name,
	char const *file_name,
	struct forge_file_layout *layout,
	char *why,
	int why_size)
{
	char path[FORGE_STORE_PATH_SIZE];
	char reason[96];
	unsigned char *bytes;
	int size;
	int result;

	if (!forge_store_file_path(map_name, file_name, NULL, path, sizeof(path)))
	{
		forge_store_why(why, why_size, "Not a layout's name.");
		return 0;
	}
	bytes = malloc(FORGE_FILE_MAXIMUM_SIZE + 1);
	if (!bytes)
	{
		forge_store_why(why, why_size, "Not enough memory to read the layout.");
		return 0;
	}
	size = forge_store_read(path, bytes, FORGE_FILE_MAXIMUM_SIZE + 1);
	if (size < 0)
	{
		free(bytes);
		forge_store_why(why, why_size, "The layout couldn't be read.");
		return 0;
	}
	result = forge_file_decode(bytes, size, map_name, layout, reason, sizeof(reason));
	if (result != _forge_file_ok && result != _forge_file_wrong_map && forge_store_prev_good(map_name, file_name, bytes, layout))
		result = _forge_file_ok;
	free(bytes);
	if (result != _forge_file_ok)
	{
		platform_log("forge store: %s/%s refused: %s", map_name, file_name, reason);
		forge_store_why(why, why_size, result == _forge_file_wrong_map ? "The layout is of another map." :
			result == _forge_file_newer_version ? "The layout needs a newer build of the game." :
			"The layout is damaged and can't be used.");
		return 0;
	}
	platform_log("forge store: %s/%s read: \"%s\", %d objects", map_name, file_name, layout->title, layout->record_count);
	return 1;
}

int forge_store_save(
	struct forge_file_layout const *layout,
	char const *file_name,
	char *saved_name,
	int saved_size,
	char *why,
	int why_size)
{
	char folder[FORGE_STORE_PATH_SIZE];
	char name[FORGE_FILE_NAME_SIZE];
	char path[FORGE_STORE_PATH_SIZE];
	char temporary[FORGE_STORE_PATH_SIZE];
	char old[FORGE_STORE_PATH_SIZE];
	unsigned char *bytes;
	struct forge_file_layout *check;
	int size;
	int result;
	int replaced = 0;

	if (!layout || !forge_store_folder(layout->map_name, 1, folder, sizeof(folder)))
	{
		forge_store_why(why, why_size, "The layout couldn't be saved.");
		return 0;
	}
	/* (the name: the one given, else the title's, numbered past those
	there) */
	if (file_name && file_name[0])
	{
		snprintf(name, sizeof(name), "%s", file_name);
	}
	else
	{
		int number;

		name[0] = 0;
		for (number = 1; number <= FORGE_STORE_MAXIMUM_NUMBER; number++)
		{
			forge_file_name_from_title(layout->title, number, name, sizeof(name));
			if (forge_store_file_path(layout->map_name, name, NULL, path, sizeof(path)) && !forge_store_file_exists(path))
				break;
			name[0] = 0;
		}
	}
	if (!forge_store_file_path(layout->map_name, name, NULL, path, sizeof(path)) ||
		!forge_store_file_path(layout->map_name, name, FORGE_STORE_TEMPORARY_EXTENSION, temporary, sizeof(temporary)) ||
		!forge_store_file_path(layout->map_name, name, FORGE_STORE_OLD_EXTENSION, old, sizeof(old)))
	{
		forge_store_why(why, why_size, "Too many layouts of that name.");
		return 0;
	}
	bytes = malloc(FORGE_FILE_MAXIMUM_SIZE + 1);
	check = malloc(sizeof(*check));
	if (!bytes || !check)
	{
		free(bytes);
		free(check);
		forge_store_why(why, why_size, "Not enough memory to save the layout.");
		return 0;
	}
	size = forge_file_encode(layout, bytes, FORGE_FILE_MAXIMUM_SIZE, &result);
	if (size <= 0)
	{
		platform_log("forge store: %s not written: %s", name, forge_file_result_name(result));
		free(bytes);
		free(check);
		forge_store_why(why, why_size, "The layout couldn't be saved.");
		return 0;
	}
	/* (room on the disk for it, and some) */
	{
		posix_ulong free_low = 0, free_high = 0, total_low = 0, total_high = 0;

		if (posix_disk_space(folder, &free_low, &free_high, &total_low, &total_high) == 0 && !free_high &&
			free_low < (posix_ulong)(size + FORGE_STORE_SPACE_MARGIN))
		{
			platform_log("forge store: %s not written: %lu bytes free", name, (unsigned long)free_low);
			free(bytes);
			free(check);
			forge_store_why(why, why_size, "The disk is full. Nothing was saved.");
			return 0;
		}
	}
	remove(temporary);
	if (!forge_store_write(temporary, bytes, size))
	{
		platform_log("forge store: %s not written: the write failed (a full disk?)", name);
		free(bytes);
		free(check);
		forge_store_why(why, why_size, "Couldn't write it (is the disk full?).\nNothing was saved.");
		return 0;
	}
	/* (read back as any file is, before it takes the old one's place) */
	result = forge_store_read(temporary, bytes, FORGE_FILE_MAXIMUM_SIZE + 1);
	if (result != size || forge_file_decode(bytes, size, layout->map_name, check, NULL, 0) != _forge_file_ok)
	{
		remove(temporary);
		platform_log("forge store: %s not written: it did not read back", name);
		free(bytes);
		free(check);
		forge_store_why(why, why_size, "Couldn't write it (is the disk full?).\nNothing was saved.");
		return 0;
	}
	free(bytes);
	free(check);
	if (forge_store_file_exists(path))
	{
		/* (only a good file becomes the last good copy; else it is kept as .bad) */
		unsigned char *current = malloc(FORGE_FILE_MAXIMUM_SIZE + 1);
		struct forge_file_layout *current_layout = malloc(sizeof(*current_layout));
		int good = 0;

		if (current && current_layout)
		{
			int current_size = forge_store_read(path, current, FORGE_FILE_MAXIMUM_SIZE + 1);

			good = current_size >= 0 &&
				forge_file_decode(current, current_size, layout->map_name, current_layout, NULL, 0) == _forge_file_ok;
		}
		free(current);
		free(current_layout);
		if (!good)
		{
			char bad[FORGE_STORE_PATH_SIZE];

			if (forge_store_file_path(layout->map_name, name, FORGE_STORE_BAD_EXTENSION, bad, sizeof(bad)))
			{
				remove(bad);
				rename(path, bad);
			}
			remove(path);
		}
		else
		{
			remove(old);
			if (rename(path, old) != 0)
			{
				remove(temporary);
				forge_store_why(why, why_size, "The old layout couldn't be replaced.\nNothing was saved.");
				return 0;
			}
			replaced = 1;
		}
	}
	if (rename(temporary, path) != 0)
	{
		remove(temporary);
		if (replaced)
			rename(old, path);
		forge_store_why(why, why_size, "The layout couldn't be put in place.\nNothing was saved.");
		return 0;
	}
	if (saved_name && saved_size > 0)
		snprintf(saved_name, (size_t)saved_size, "%s", name);
	platform_log("forge store: %s/%s written: \"%s\", %d objects, %d bytes%s", layout->map_name, name, layout->title,
		layout->record_count, size, replaced ? " (replacing the old one)" : "");
	return 1;
}

int forge_store_delete(
	char const *map_name,
	char const *file_name)
{
	char path[FORGE_STORE_PATH_SIZE];
	char prev[FORGE_STORE_PATH_SIZE];

	if (!forge_store_file_path(map_name, file_name, NULL, path, sizeof(path)) || remove(path) != 0)
		return 0;
	/* (its last good copy too: a deleted variant must not come back) */
	if (forge_store_file_path(map_name, file_name, FORGE_STORE_OLD_EXTENSION, prev, sizeof(prev)))
		remove(prev);
	platform_log("forge store: %s/%s deleted", map_name, file_name);
	return 1;
}

int forge_store_rename(
	char const *map_name,
	char const *file_name,
	char const *title,
	char *why,
	int why_size)
{
	struct forge_file_layout *layout = malloc(sizeof(*layout));
	int saved;

	if (!layout)
	{
		forge_store_why(why, why_size, "Not enough memory to read the layout.");
		return 0;
	}
	if (!forge_store_load(map_name, file_name, layout, why, why_size))
	{
		free(layout);
		return 0;
	}
	if (!title || !title[0] || strlen(title) >= sizeof(layout->title) ||
		!forge_file_text_valid(title, (int)sizeof(layout->title)))
	{
		free(layout);
		forge_store_why(why, why_size, "That name can't be used.");
		return 0;
	}
	snprintf(layout->title, sizeof(layout->title), "%s", title);
	saved = forge_store_save(layout, file_name, NULL, 0, why, why_size);
	free(layout);
	return saved;
}

int forge_store_exists(
	char const *map_name,
	char const *file_name)
{
	char path[FORGE_STORE_PATH_SIZE];

	return forge_store_file_path(map_name, file_name, NULL, path, sizeof(path)) && forge_store_file_exists(path);
}

/* a text file's path in a map's folder: its name [a-z0-9_] ending ".txt" */
static int forge_store_text_path(
	char const *map_name,
	char const *file_name,
	int make,
	char *path,
	int size)
{
	char folder[FORGE_STORE_PATH_SIZE];
	int length = file_name ? (int)strlen(file_name) : 0;
	int index;

	if (length < 5 || length > FORGE_FILE_STEM_MAXIMUM_LENGTH || strcmp(file_name + length - 4, ".txt"))
		return 0;
	for (index = 0; index < length - 4; index++)
	{
		char c = file_name[index];

		if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
			return 0;
	}
	if (!forge_store_folder(map_name, make, folder, sizeof(folder)))
		return 0;
	return snprintf(path, (size_t)size, "%s/%s", folder, file_name) < size;
}

int forge_store_text_read(
	char const *map_name,
	char const *file_name,
	char *text,
	int capacity)
{
	char path[FORGE_STORE_PATH_SIZE];
	int count;

	if (!text || capacity < 2 || !forge_store_text_path(map_name, file_name, 0, path, sizeof(path)))
		return -1;
	count = forge_store_read(path, (unsigned char *)text, capacity - 1 < FORGE_STORE_TEXT_MAXIMUM ? capacity - 1 :
		FORGE_STORE_TEXT_MAXIMUM);
	if (count < 0)
		return -1;
	text[count] = 0;
	return count;
}

int forge_store_text_write(
	char const *map_name,
	char const *file_name,
	char const *text)
{
	char path[FORGE_STORE_PATH_SIZE];
	char temporary[FORGE_STORE_PATH_SIZE + 8];
	int size;

	if (!forge_store_text_path(map_name, file_name, 1, path, sizeof(path)))
		return 0;
	if (!text)
	{
		remove(path);
		return !forge_store_file_exists(path);
	}
	size = (int)strlen(text);
	if (size > FORGE_STORE_TEXT_MAXIMUM ||
		snprintf(temporary, sizeof(temporary), "%s%s", path, FORGE_STORE_TEMPORARY_EXTENSION) >= (int)sizeof(temporary) ||
		!forge_store_write(temporary, (unsigned char const *)text, size))
	{
		return 0;
	}
	if (rename(temporary, path) != 0)
	{
		/* (a system whose rename doesn't replace a file: the old one first) */
		remove(path);
		if (rename(temporary, path) != 0)
		{
			remove(temporary);
			return 0;
		}
	}
	platform_log("forge store: %s/%s written, %d bytes", map_name, file_name, size);
	return 1;
}

/* ---- the map pictures */

/* the largest picture file read */
#define FORGE_STORE_TOPDOWN_MAXIMUM_SIZE (48 * 1024 * 1024)

/* <cache>/topdown/<map><extension>, the folders made when make is set */
static int forge_store_topdown_path(
	char const *map_name,
	char const *extension,
	int make,
	char *path,
	int size)
{
	char const *cache = platform_folder(_port_folder_cache);

	if (!cache || !cache[0] || !map_name || !forge_file_map_name_valid(map_name))
		return 0;
	if (snprintf(path, (size_t)size, "%s/topdown", cache) >= size)
		return 0;
	if (make)
	{
		posix_make_directory(cache);
		posix_make_directory(path);
	}
	return snprintf(path, (size_t)size, "%s/topdown/%s%s", cache, map_name, extension) < size;
}

struct forge_store_png
{
	unsigned char *bytes;
	int size;
	int capacity;
	int failed;
};

static void forge_store_png_put(void *context, void *data, int size)
{
	struct forge_store_png *png = (struct forge_store_png *)context;

	if (png->failed || size <= 0)
		return;
	if (png->size + size > png->capacity)
	{
		int capacity = (png->size + size) * 2;
		unsigned char *bytes = realloc(png->bytes, (size_t)capacity);

		if (!bytes)
		{
			png->failed = 1;
			return;
		}
		png->bytes = bytes;
		png->capacity = capacity;
	}
	memcpy(png->bytes + png->size, data, (size_t)size);
	png->size += size;
}

/* bytes written whole to path (a temporary file renamed over it) */
static int forge_store_replace(
	char const *path,
	unsigned char const *bytes,
	int size)
{
	char temporary[FORGE_STORE_PATH_SIZE + 8];

	if (snprintf(temporary, sizeof(temporary), "%s%s", path, FORGE_STORE_TEMPORARY_EXTENSION) >= (int)sizeof(temporary) ||
		!forge_store_write(temporary, bytes, size))
	{
		return 0;
	}
	if (rename(temporary, path) != 0)
	{
		remove(path);
		if (rename(temporary, path) != 0)
		{
			remove(temporary);
			return 0;
		}
	}
	return 1;
}

int forge_store_topdown_write(
	char const *map_name,
	unsigned char const *rgba,
	int width,
	int height)
{
	char path[FORGE_STORE_PATH_SIZE];
	struct forge_store_png png = { NULL, 0, 0, 0 };
	int written;

	if (!rgba || width <= 0 || height <= 0 || !forge_store_topdown_path(map_name, ".png", 1, path, sizeof(path)))
		return 0;
	stbi_write_png_compression_level = 6;
	written = stbi_write_png_to_func(forge_store_png_put, &png, width, height, 4, rgba, width * 4) && !png.failed &&
		forge_store_replace(path, png.bytes, png.size);
	free(png.bytes);
	platform_log("forge store: %s %s (%dx%d)", path, written ? "written" : "could not be written", width, height);
	return written;
}

unsigned char *forge_store_topdown_read(
	char const *map_name,
	int *width,
	int *height)
{
	char path[FORGE_STORE_PATH_SIZE];
	unsigned char *bytes, *rgba;
	int count, channels;

	if (!forge_store_topdown_path(map_name, ".png", 0, path, sizeof(path)) || !forge_store_file_exists(path))
		return NULL;
	bytes = malloc(FORGE_STORE_TOPDOWN_MAXIMUM_SIZE);
	if (!bytes)
		return NULL;
	count = forge_store_read(path, bytes, FORGE_STORE_TOPDOWN_MAXIMUM_SIZE);
	rgba = count > 0 ? stbi_load_from_memory(bytes, count, width, height, &channels, 4) : NULL;
	free(bytes);
	if (rgba && (*width <= 0 || *height <= 0 || *width > 8192 || *height > 8192))
	{
		stbi_image_free(rgba);
		rgba = NULL;
	}
	return rgba;
}

void forge_store_topdown_free(
	unsigned char *rgba)
{
	if (rgba)
		stbi_image_free(rgba);
}

int forge_store_topdown_exists(
	char const *map_name)
{
	char path[FORGE_STORE_PATH_SIZE];

	return forge_store_topdown_path(map_name, ".png", 0, path, sizeof(path)) && forge_store_file_exists(path);
}

int forge_store_topdown_text_read(
	char const *map_name,
	char *text,
	int capacity)
{
	char path[FORGE_STORE_PATH_SIZE];
	int count;

	if (!text || capacity < 2 || !forge_store_topdown_path(map_name, ".txt", 0, path, sizeof(path)))
		return -1;
	count = forge_store_read(path, (unsigned char *)text, capacity - 1 < FORGE_STORE_TEXT_MAXIMUM ? capacity - 1 :
		FORGE_STORE_TEXT_MAXIMUM);
	if (count < 0)
		return -1;
	text[count] = 0;
	return count;
}

int forge_store_topdown_text_write(
	char const *map_name,
	char const *text)
{
	char path[FORGE_STORE_PATH_SIZE];
	int size = text ? (int)strlen(text) : 0;

	if (!text || size > FORGE_STORE_TEXT_MAXIMUM || !forge_store_topdown_path(map_name, ".txt", 1, path, sizeof(path)))
		return 0;
	return forge_store_replace(path, (unsigned char const *)text, size);
}

void forge_store_date_now(
	char *date,
	int size)
{
	time_t now = time(NULL);
	struct tm *local = localtime(&now);

	if (!local || local->tm_year < 100 || local->tm_year > 8099)
	{
		if (size > 0)
			date[0] = 0;
		return;
	}
	snprintf(date, (size_t)size, "%04d-%02d-%02d %02d:%02d", local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
		local->tm_hour, local->tm_min);
}
