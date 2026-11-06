/*
GAME_MANAGER.C

(game_manager.h) The checks of the menus' GAME MANAGER, GAMES page.

Halo CE: the maps folder's maps (those that are not Halo 2's) read by their header - the magic, and the file size the
header says against the real one: a truncated map (a copy that stopped), a changed one. Halo 2: the MCC maps by the same
header; the levels this machine made (t:\h2, or the Halo 2 folders the maps lane moves them to, halo2/levels and
halo2/maps, with the old places as the fallback: both are read) against the manifest the PC helper writes
(saves/t/h2/h2-manifest.txt: SHA-256, size, place and builder stamp, a tab between) and the level's builder stamp in its header
against this game's - out of date means Setup is run again, or the level deleted so that it is made again.

The hashing is a thread's (the files are gigabytes: the menus' thread only reads what it says); it reports how far it is.
*/

#include "game_manager.h"
#include "h2_level.h"
#include "../src/posix.h"

#include <fcntl.h>
#include <pthread.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
void platform_log(char const *format, ...);
const char *cache_files_map_directory(void);
void *posix_directory_open(const char *path);
int posix_directory_next(void *listing, char *entry, unsigned long size);
void posix_directory_close(void *listing);

struct halo_sha256_stream
{
	unsigned long long opaque[16];
};
void halo_sha256_begin(struct halo_sha256_stream *context);
void halo_sha256_add(struct halo_sha256_stream *context, const void *data, unsigned long size);
void halo_sha256_end(struct halo_sha256_stream *context, unsigned char *digest);

/* the checks' thread's stack (game_manager_scan) */
#define GAME_MANAGER_STACK_BYTES (128 * 1024)

/* the maps that are Halo 2's (MCC's), by file name without ".map" */
static char const *const h2_maps[] =
{
	"00a_introduction", "01a_tutorial", "01b_spacestation", "03a_oldmombasa", "03b_newmombasa", "04a_gasgiant",
	"04b_floodlab", "05a_deltaapproach", "05b_deltatowers", "06a_sentinelwalls", "06b_floodzone", "07a_highcharity",
	"07b_forerunnership", "08a_deltacliffs", "08b_deltacontrol", "zanzibar", "lockout", "coagulation", "ascension",
	"midship", "headlong", "beavercreek", "burial_mounds", "colossus", "cyclotron", "deltatap", "dune", "elongation",
	"foundation", "gemini", "highplains", "triplicate", "turf", "warlock", "waterworks", "containment", "backwash",
	"derelict", "needle", "street_sweeper", "shared", "single_player_shared", "mainmenu",
};

static struct
{
	pthread_mutex_t lock;
	boolean initialized;
	boolean running;
	struct game_manager_game games[NUMBER_OF_GAME_MANAGER_GAMES];
	char outdated[24][64];
	char outdated_dir[24][512];
	/* (a Halo 2 map found is MCC's: its pictures are in textures.dat) */
	boolean h2_mcc_seen;
} manager = { PTHREAD_MUTEX_INITIALIZER };

/* an Xbox-style folder (d:\\maps\\, t:\\h2) as a host path with its closing slash */
static void host_folder(char const *source, char *host, size_t size)
{
	size_t length;

	platform_translate_path(source, host, (unsigned long)size);
	length = strlen(host);
	while (length > 1 && (host[length - 1] == '/' || host[length - 1] == '\\'))
		host[--length] = 0;
	if (length + 2 < size)
	{
		host[length++] = '/';
		host[length] = 0;
	}
}

/* (the files are read by the host's own calls: this game's fopen takes its Xbox paths) the first `size` bytes of a file; -1 if it
cannot be opened */
static int host_open(char const *path)
{
#ifdef O_LARGEFILE
	return open(path, O_RDONLY | O_LARGEFILE);
#else
	return open(path, O_RDONLY);
#endif
}

/* the Xbox path of a host path inside the folders this game maps (the maps folder, t:\\h2): "" for others */
static char xbox_maps[512], xbox_h2[512];
/* (the host folder the maps folder's missing files are read from - the insider app's: the stable app's - with its
closing slash, or "") */
static char fallback_maps[1024];
static char const *xbox_path_of(char const *host_path, char *xbox_text, size_t size)
{
	char folder[1024];

	xbox_text[0] = 0;
	/* (read through the game's own maps path, which reads the other app's file: a raw host path is not opened on
	the Vita) */
	if (fallback_maps[0] && !strncmp(host_path, fallback_maps, strlen(fallback_maps)))
	{
		snprintf(xbox_text, size, "%s%s", xbox_maps, host_path + strlen(fallback_maps));
		return xbox_text;
	}
	host_folder("d:\\halo2\\maps", folder, sizeof(folder));
	if (!strncmp(host_path, folder, strlen(folder)))
	{
		snprintf(xbox_text, size, "d:\\halo2\\maps\\%s", host_path + strlen(folder));
		return xbox_text;
	}
	host_folder(xbox_maps, folder, sizeof(folder));
	if (!strncmp(host_path, folder, strlen(folder)))
	{
		snprintf(xbox_text, size, "%s%s", xbox_maps, host_path + strlen(folder));
		return xbox_text;
	}
	host_folder(xbox_h2, folder, sizeof(folder));
	if (!strncmp(host_path, folder, strlen(folder)))
	{
		snprintf(xbox_text, size, "%s\\%s", xbox_h2, host_path + strlen(folder));
		return xbox_text;
	}
	return NULL;
}

static int host_read_start(char const *path, void *buffer, size_t size)
{
	char xbox_text[1024];
	char const *game_path = xbox_path_of(path, xbox_text, sizeof(xbox_text));

	if (game_path)
	{
		FILE *file = fopen(game_path, "rb");
		size_t got;

		if (!file)
			return -1;
		got = fread(buffer, 1, size, file);
		fclose(file);
		return (int)got;
	}
	{
		int descriptor = host_open(path);
		ssize_t got;

		if (descriptor < 0)
			return -1;
		got = read(descriptor, buffer, size);
		close(descriptor);
		return (int)got;
	}
}

static boolean is_h2_map(char const *stem)
{
	long index;

	for (index = 0; index < (long)(sizeof(h2_maps) / sizeof(h2_maps[0])); index++)
	{
		if (!strcmp(stem, h2_maps[index]))
			return TRUE;
	}
	return FALSE;
}

static unsigned long read_le32(unsigned char const *bytes)
{
	return (unsigned long)bytes[0] | ((unsigned long)bytes[1] << 8) | ((unsigned long)bytes[2] << 16) | ((unsigned long)bytes[3] << 24);
}

static unsigned long long file_size_of(char const *path)
{
	struct posix_file_information information;

	if (posix_stat(path, &information) != 0)
		return 0;
	return ((unsigned long long)information.size_high << 32) | information.size_low;
}

/* (the lock held) one more thing wrong */
static void issue(struct game_manager_game *game, int kind, char const *file_name)
{
	char name[40];
	/* (a map's name without its .map; another file - textures.dat - keeps its extension, as the player looks for it) */
	char const *dot = strrchr(file_name, '.');
	size_t length = dot && !strcmp(dot, ".map") ? (size_t)(dot - file_name) : strlen(file_name);

	snprintf(name, sizeof(name), "%.*s", (int)length, file_name);
	platform_log("game manager: %s: issue %d", file_name, kind);
	/* (one line a map or level and kind: its several files say it once) */
	{
		int index;

		for (index = 0; index < game->issue_count && index < GAME_MANAGER_MAXIMUM_ISSUES; index++)
		{
			if (game->issues[index].kind == kind && !strcmp(game->issues[index].name, name))
			{
				game->state = 3;
				return;
			}
		}
	}
	if (game->issue_count < GAME_MANAGER_MAXIMUM_ISSUES)
	{
		game->issues[game->issue_count].kind = kind;
		snprintf(game->issues[game->issue_count].name, sizeof(game->issues[0].name), "%s", name);
	}
	game->issue_count++;
	game->state = 3;
}

static void set_progress(int game, int percent)
{
	pthread_mutex_lock(&manager.lock);
	manager.games[game].progress = percent;
	pthread_mutex_unlock(&manager.lock);
}

/* a map's header: the magic, and the size it says against the real size; 0 good, else what is wrong */
static int header_problem(char const *path, unsigned long long real)
{
	unsigned char header[16];
	int got = host_read_start(path, header, sizeof(header));
	unsigned long said;

	if (got < 0)
		return _game_manager_issue_unreadable;
	if (got != (int)sizeof(header) || read_le32(header) != 0x68656164UL)
		return _game_manager_issue_not_a_map;
	said = read_le32(header + 8);
	/* (a PC map is stored packed: its file is shorter than the header's size, and a packed copy that stopped is not seen here -
	the game's own check when it loads is; a file longer than its header says was changed) */
	if (read_le32(header + 4) == 5 && said && real > said)
		return _game_manager_issue_longer_than_header;
	return -1;
}

int halo_content_library_found(void);
int xbox_files_read_fallback_directory(const char *host_directory, char *out, unsigned long out_size);

static void scan_maps_in(int game, char const *host_directory, char const *skip_directory, boolean halo2, int *checked);

/* the maps of a folder, one game's (halo2: Halo 2's, else not); counted, sized, their headers read */
static void scan_maps(int game, char const *directory, boolean halo2, int *checked, int total_guess)
{
	char folder[1024];

	(void)total_guess;
	host_folder(directory, folder, sizeof(folder));
	scan_maps_in(game, folder, NULL, halo2, checked);
}

/* the same for a host folder (with its closing slash); a map that `skip_directory` (another host folder, or NULL) also
has is not counted again */
static void scan_maps_in(int game, char const *host_directory, char const *skip_directory, boolean halo2, int *checked)
{
	char folder[1024], base_path[1024];
	void *listing;
	char entry[256];
	size_t folder_length;

	/* (the listing wants the folder without its closing slash) */
	snprintf(folder, sizeof(folder), "%s", host_directory);
	snprintf(base_path, sizeof(base_path), "%s", folder);
	folder_length = strlen(folder);
	while (folder_length > 1 && (folder[folder_length - 1] == '/' || folder[folder_length - 1] == '\\'))
		folder[--folder_length] = 0;
	listing = posix_directory_open(folder);
	platform_log("game manager: maps folder %s: %s", folder, listing ? "listed" : "not opened");

	while (listing && posix_directory_next(listing, entry, sizeof(entry)))
	{
		size_t length = strlen(entry);
		char path[1100], stem[256];
		unsigned long long size;
		int problem;

		if (length < 5 || strcmp(entry + length - 4, ".map"))
			continue;
		snprintf(stem, sizeof(stem), "%.*s", (int)(length - 4), entry);
		if (is_h2_map(stem) != halo2)
			continue;
		if (skip_directory)
		{
			snprintf(path, sizeof(path), "%s%s", skip_directory, entry);
			if (file_size_of(path) > 0)
				continue;
		}
		snprintf(path, sizeof(path), "%s%s", base_path, entry);
		size = file_size_of(path);
		pthread_mutex_lock(&manager.lock);
		manager.games[game].map_count++;
		manager.games[game].bytes += size;
		pthread_mutex_unlock(&manager.lock);
		/* (the resource maps - bitmaps, loc, sounds - have no such header) */
		problem = halo2 || !strcmp(stem, "bitmaps") || !strcmp(stem, "loc") || !strcmp(stem, "sounds") ? -1 : header_problem(path, size);
		if (problem < 0 && halo2)
		{
			/* (MCC's maps are packed: their size is not the header's; only the magic is read - and the version, 13 an MCC
			map's, whose pictures are in textures.dat) */
			unsigned char header[8];

			if (host_read_start(path, header, 8) != 8 || read_le32(header) != 0x68656164UL)
				problem = _game_manager_issue_not_a_map;
			else if (read_le32(header + 4) == 13)
			{
				pthread_mutex_lock(&manager.lock);
				manager.h2_mcc_seen = TRUE;
				pthread_mutex_unlock(&manager.lock);
			}
		}
		if (problem >= 0)
		{
			pthread_mutex_lock(&manager.lock);
			issue(&manager.games[game], problem, entry);
			pthread_mutex_unlock(&manager.lock);
		}
		(*checked)++;
	}
	if (listing)
		posix_directory_close(listing);
}

/* where Halo 2's folders are: the game's root (the saves' folder's parent's parent) */
static void halo2_places(char places[4][512], int *count)
{
	char levels[512], root[512];
	char *cut;

	*count = 0;
	platform_translate_path("t:\\h2", levels, sizeof(levels));
	snprintf(places[(*count)++], 512, "%s/", levels);
	snprintf(root, sizeof(root), "%s", levels);
	/* (.../saves/t/h2 -> the game's folder) */
	if ((cut = strrchr(root, '/')) != NULL)
		*cut = 0;
	if ((cut = strrchr(root, '/')) != NULL)
		*cut = 0;
	if ((cut = strrchr(root, '/')) != NULL)
		*cut = 0;
	snprintf(places[(*count)++], 512, "%s/halo2/levels/", root);
	snprintf(places[(*count)++], 512, "%s/halo2/maps/", root);
	host_folder(cache_files_map_directory(), places[(*count)++], 512);
}

static boolean find_file(char places[4][512], int count, char const *name, char *path, size_t size)
{
	int index;

	for (index = 0; index < count; index++)
	{
		snprintf(path, size, "%s%s", places[index], name);
		if (file_size_of(path))
			return TRUE;
	}
	return FALSE;
}

static boolean hex_digest(char const *path, unsigned long long size, int game, unsigned long long *done, unsigned long long total,
	char *text)
{
	char xbox_text[1024];
	char const *game_path = xbox_path_of(path, xbox_text, sizeof(xbox_text));
	FILE *file = game_path ? fopen(game_path, "rb") : NULL;
	int descriptor = file ? -1 : host_open(path);
	static unsigned char buffer[1 << 20];
	struct halo_sha256_stream context;
	unsigned char digest[32];
	ssize_t got;
	int index;

	if (!file && descriptor < 0)
		return FALSE;
	halo_sha256_begin(&context);
	while ((got = file ? (ssize_t)fread(buffer, 1, sizeof(buffer), file) : read(descriptor, buffer, sizeof(buffer))) > 0)
	{
		halo_sha256_add(&context, buffer, (unsigned long)got);
		*done += (unsigned long long)got;
		if (total)
			set_progress(game, (int)(100 * *done / total));
	}
	if (file)
		fclose(file);
	else
		close(descriptor);
	halo_sha256_end(&context, digest);
	for (index = 0; index < 32; index++)
		snprintf(text + 2 * index, 3, "%02x", digest[index]);
	(void)size;
	return TRUE;
}

/* Setup's h2-manifest.txt: halo2/maps' (Setup writes it there), else an
earlier Setup's beside its levels (halo2/levels, t:\\h2) */
static boolean find_manifest(char places[4][512], int count, char *path, size_t size)
{
	char maps[1][512];

	if (count > 2)
	{
		snprintf(maps[0], sizeof(maps[0]), "%s", places[2]);
		if (find_file(maps, 1, "h2-manifest.txt", path, size))
			return TRUE;
	}
	return find_file(places, count, "h2-manifest.txt", path, size);
}

/* Halo 2's levels against the manifest and the builder's stamp */
static void scan_levels(int game)
{
	char places[4][512], manifest_path[600], path[1100];
	unsigned char level_header[0x720];
	int place_count, checked = 0, level_outdated = 0;
	static char manifest_text[1 << 20];
	int manifest_length;
	char *line_cursor, *line_next;
	unsigned long long total = 0, done = 0;
	int pass;

	halo2_places(places, &place_count);
	if (!find_manifest(places, place_count, manifest_path, sizeof(manifest_path)))
	{
		platform_log("game manager: no h2-manifest.txt: the levels are checked by size and stamp");
	}
	manager.games[game].manifest_used = find_manifest(places, place_count, manifest_path, sizeof(manifest_path));
	/* two passes: the sizes first (the progress's total), then the hashes */
	for (pass = 0; pass < 2; pass++)
	{
		manifest_length = find_manifest(places, place_count, manifest_path, sizeof(manifest_path)) ?
			host_read_start(manifest_path, manifest_text, sizeof(manifest_text) - 1) : 0;
		if (manifest_length < 0)
			manifest_length = 0;
		manifest_text[manifest_length] = 0;
		for (line_cursor = manifest_text; *line_cursor; line_cursor = line_next)
		{
			char *line = line_cursor;

			line_next = strchr(line_cursor, '\n');
			if (line_next)
				*line_next++ = 0;
			else
				line_next = line_cursor + strlen(line_cursor);
			char *sha = strtok(line, "\t"), *size_text = strtok(NULL, "\t"), *place = strtok(NULL, "\t"), *stamp = strtok(NULL, "\t\r\n");
			char const *name;
			unsigned long long size, real;

			(void)stamp;
			if (!sha || !size_text || !place || strlen(sha) != 64)
				continue;
			name = strrchr(place, '/') ? strrchr(place, '/') + 1 : place;
			size = strtoull(size_text, NULL, 10);
			if (!find_file(places, place_count, name, path, sizeof(path)))
			{
				/* (a level's files are made as it is chosen: one gone - deleted here - is not missing; a map is) */
				if (pass == 1 && (strstr(place, "/maps/") || !strncmp(place, "maps/", 5)))
				{
					pthread_mutex_lock(&manager.lock);
					issue(&manager.games[game], _game_manager_issue_missing, name);
					pthread_mutex_unlock(&manager.lock);
				}
				continue;
			}
			real = file_size_of(path);
			if (pass == 0)
			{
				total += real;
				continue;
			}
			if (real != size)
			{
				pthread_mutex_lock(&manager.lock);
				issue(&manager.games[game], real < size ? _game_manager_issue_truncated : _game_manager_issue_changed_size, name);
				pthread_mutex_unlock(&manager.lock);
				done += real;
				continue;
			}
			{
				char digest[65];

				if (hex_digest(path, real, game, &done, total, digest) && strcmp(digest, sha))
				{
					pthread_mutex_lock(&manager.lock);
					issue(&manager.games[game], _game_manager_issue_changed_content, name);
					pthread_mutex_unlock(&manager.lock);
				}
			}
		}
	}
	/* levels the builder of earlier insiders made (halo2/levels): no longer
	used - each level is made as it loads from MCC's map, with no file -, so
	every one is out of date, to be deleted for its room */
	{
		int index, found_places;

		for (found_places = 0; found_places < place_count; found_places++)
		{
			char folder[1024];
			void *listing;
			char entry[256];
			size_t folder_length;

			snprintf(folder, sizeof(folder), "%s", places[found_places]);
			folder_length = strlen(folder);
			while (folder_length > 1 && (folder[folder_length - 1] == '/' || folder[folder_length - 1] == '\\\\'))
				folder[--folder_length] = 0;
			listing = posix_directory_open(folder);

			while (listing && posix_directory_next(listing, entry, sizeof(entry)))
			{
				size_t length = strlen(entry);
				char stem[256];

				if (length < 5 || strcmp(entry + length - 4, ".map"))
					continue;
				snprintf(stem, sizeof(stem), "%.*s", (int)(length - 4), entry);
				if (!is_h2_map(stem) || !strcmp(stem, "shared") || !strcmp(stem, "single_player_shared"))
					continue;
				snprintf(path, sizeof(path), "%s%s", places[found_places], entry);
				if (host_read_start(path, level_header, sizeof(level_header)) == (int)sizeof(level_header) &&
					h2_level_header_is_made(level_header))
				{
					checked++;
					{
						pthread_mutex_lock(&manager.lock);
						if (level_outdated < 24)
						{
							snprintf(manager.outdated[level_outdated], sizeof(manager.outdated[0]), "%s", stem);
							snprintf(manager.outdated_dir[level_outdated], sizeof(manager.outdated_dir[0]), "%s", places[found_places]);
						}
						level_outdated++;
						manager.games[game].outdated_levels = level_outdated;
						issue(&manager.games[game], _game_manager_issue_out_of_date, stem);
						pthread_mutex_unlock(&manager.lock);
					}
				}
			}
			if (listing)
				posix_directory_close(listing);
		}
		(void)index;
	}
	/* (MCC's maps without textures.dat - a card set up for insider.4 or earlier -: no Halo 2 level can be made, every
	picture is in it; said as a file missing, Setup copies it. Where the game reads it: Halo 2's maps folder, the maps
	folder - h2_resource_directory) */
	if (manager.h2_mcc_seen)
	{
		char maps_places[2][512];

		host_folder("d:\\halo2\\maps", maps_places[0], sizeof(maps_places[0]));
		host_folder(cache_files_map_directory(), maps_places[1], sizeof(maps_places[1]));
		if (!find_file(maps_places, 2, "textures.dat", path, sizeof(path)))
		{
			platform_log("game manager: MCC's Halo 2 maps and no textures.dat in %s or %s", maps_places[0], maps_places[1]);
			pthread_mutex_lock(&manager.lock);
			issue(&manager.games[game], _game_manager_issue_missing, "textures.dat");
			pthread_mutex_unlock(&manager.lock);
		}
	}
	pthread_mutex_lock(&manager.lock);
	manager.games[game].installed = manager.games[game].installed || checked > 0;
	pthread_mutex_unlock(&manager.lock);
}

static void *worker(void *unused)
{
	int checked = 0;
	char const *maps = cache_files_map_directory();
	int game;

	(void)unused;
	snprintf(xbox_maps, sizeof(xbox_maps), "%s", cache_files_map_directory());
	snprintf(xbox_h2, sizeof(xbox_h2), "%s", "t:\\h2");
	/* Halo CE: the maps folder, and the folder its missing files are read from (the insider app's: the stable app's,
	only read - HALO_READ_FALLBACK) */
	scan_maps(_game_manager_halo_ce, maps, FALSE, &checked, 0);
	{
		char own[1024], other[1024];
		size_t length;

		host_folder(maps, own, sizeof(own));
		length = strlen(own);
		while (length > 1 && own[length - 1] == '/')
			own[--length] = 0;
		if (xbox_files_read_fallback_directory(own, other, sizeof(other)) && strlen(other) + 2 < sizeof(other))
		{
			strcat(other, "/");
			own[length] = '/';
			own[length + 1] = 0;
			snprintf(fallback_maps, sizeof(fallback_maps), "%s", other);
			scan_maps_in(_game_manager_halo_ce, other, own, FALSE, &checked);
		}
	}
	/* (and the Halo content folder's: MCC's own Halo CE maps, d:\\mcc\\halo1\\maps - an install from MCC alone, the Vita's
	Setup in automatic mode, has no Xbox maps but the PC's bitmaps, loc and sounds in the maps folder; only read) */
	if (halo_content_library_found())
	{
		char mcc[1024];

		host_folder("d:\\mcc\\halo1\\maps", mcc, sizeof(mcc));
		scan_maps_in(_game_manager_halo_ce, mcc, NULL, FALSE, &checked);
	}
	pthread_mutex_lock(&manager.lock);
	manager.games[_game_manager_halo_ce].installed = manager.games[_game_manager_halo_ce].map_count > 0;
	if (manager.games[_game_manager_halo_ce].state != 3)
	{
		manager.games[_game_manager_halo_ce].state = 2;
	}
	manager.games[_game_manager_halo_ce].progress = 100;
	pthread_mutex_unlock(&manager.lock);
	/* Halo 2: its own folder's maps (d:\\halo2\\maps: on the Vita <folder>/halo2/maps, HALO_HALO2_ROOT, where Setup sends
	them), and any in the maps folder (where they were before) */
	{
		char own[1024], old_place[1024];

		host_folder("d:\\halo2\\maps", own, sizeof(own));
		host_folder(maps, old_place, sizeof(old_place));
		scan_maps_in(_game_manager_halo2, own, NULL, TRUE, &checked);
		if (strcmp(own, old_place))
			scan_maps_in(_game_manager_halo2, old_place, own, TRUE, &checked);
	}
	pthread_mutex_lock(&manager.lock);
	manager.games[_game_manager_halo2].installed = manager.games[_game_manager_halo2].map_count > 0;
	pthread_mutex_unlock(&manager.lock);
	if (manager.games[_game_manager_halo2].installed)
		scan_levels(_game_manager_halo2);
	pthread_mutex_lock(&manager.lock);
	if (manager.games[_game_manager_halo2].state != 3)
	{
		manager.games[_game_manager_halo2].state = 2;
	}
	manager.games[_game_manager_halo2].progress = 100;
	for (game = 0; game < NUMBER_OF_GAME_MANAGER_GAMES; game++)
	{
		if (manager.games[game].state == 1)
			manager.games[game].state = 2;
	}
	manager.running = FALSE;
	pthread_mutex_unlock(&manager.lock);
	platform_log("game manager: checked: Halo CE %d maps, Halo 2 %d maps", manager.games[_game_manager_halo_ce].map_count,
		manager.games[_game_manager_halo2].map_count);
	return NULL;
}

void game_manager_scan(void)
{
	pthread_t thread;
	pthread_attr_t attributes;

	pthread_mutex_lock(&manager.lock);
	if (manager.running)
	{
		pthread_mutex_unlock(&manager.lock);
		return;
	}
	manager.running = TRUE;
	memset(manager.games, 0, sizeof(manager.games));
	manager.h2_mcc_seen = FALSE;
	manager.games[_game_manager_halo_ce].state = manager.games[_game_manager_halo2].state = 1;
	manager.games[_game_manager_halo3].state = 0;
	pthread_mutex_unlock(&manager.lock);
	pthread_attr_init(&attributes);
	pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
	/* (its own stack size: on the Vita a thread made with attributes and none
	set gets the SDK's 4 KiB minimum, not the 256 KB the port gives one made
	without (vita_stubs.c) - the worker's folder listings and paths take
	about 12 KB: GAME MANAGER's opening overran it and the game died with no
	dump of its own, an insider.5 tester's Vita; Vita3K: a read past the
	stack as the worker returned, PC 0) */
	pthread_attr_setstacksize(&attributes, GAME_MANAGER_STACK_BYTES);
	if (pthread_create(&thread, &attributes, worker, NULL) != 0)
	{
		pthread_mutex_lock(&manager.lock);
		manager.running = FALSE;
		pthread_mutex_unlock(&manager.lock);
	}
	pthread_attr_destroy(&attributes);
}

void game_manager_get(int game, struct game_manager_game *out)
{
	memset(out, 0, sizeof(*out));
	if (game < 0 || game >= NUMBER_OF_GAME_MANAGER_GAMES)
		return;
	pthread_mutex_lock(&manager.lock);
	*out = manager.games[game];
	pthread_mutex_unlock(&manager.lock);
}

int game_manager_delete_outdated(void)
{
	/* (every file the level builder of 1.2.0's insiders left beside a level) */
	static char const *const extensions[] = { ".map", ".h2hud", ".h2menu", ".h2art", ".h2rec", ".texcache", ".fxcache", ".made" };
	int index, extension, deleted = 0;

	pthread_mutex_lock(&manager.lock);
	for (index = 0; index < manager.games[_game_manager_halo2].outdated_levels && index < 24; index++)
	{
		for (extension = 0; extension < (int)(sizeof(extensions) / sizeof(extensions[0])); extension++)
		{
			char path[1100];

			snprintf(path, sizeof(path), "%s%s%s", manager.outdated_dir[index], manager.outdated[index], extensions[extension]);
			if (unlink(path) == 0 && extension == 0)
				deleted++;
		}
	}
	manager.games[_game_manager_halo2].outdated_levels = 0;
	pthread_mutex_unlock(&manager.lock);
	platform_log("game manager: %d old Halo 2 level files deleted: each level is made as it loads", deleted);
	return deleted;
}
