/*
GAME_STATE_XBOX.C

symbols in this file:
001AFBB0 0160:
	_game_state_allocate_buffer (0000)
001AFD10 0040:
	_game_state_free_buffer (0000)
001AFD50 00d0:
	_game_state_create_or_open_file (0000)
001AFE20 0040:
	_game_state_close_file (0000)
001AFE60 00e0:
	_game_state_write_to_file (0000)
001AFF40 0120:
	_game_state_read_from_file (0000)
001B0060 0090:
	_game_state_write_core (0000)
001B00F0 0080:
	_game_state_read_core_header (0000)
001B0170 00a0:
	_game_state_read_core (0000)
001B0210 0010:
	_game_state_get_persistent_storage_filename (0000)
001B0220 0020:
	_game_state_get_persistent_storage_path (0000)
001B0240 0030:
	_delete_persistent_storage (0000)
001B0270 0190:
	_game_state_open_persistent_storage (0000)
001B0400 01b0:
	_game_state_read_header_from_persistent_storage (0000)
001B05B0 0160:
	_game_state_write_to_persistent_storage (0000)
001B0710 00b0:
	_game_state_read_from_persistent_storage (0000)
001B07C0 0020:
	_game_state_create_persistent_storage (0000)
002A8084 001f:
	??_C@_0BP@IDAHEHI@?$CIunsigned?5long?$CJresult?$DN?$DNaddress?$AA@ (0000)
002A80A4 001e:
	??_C@_0BO@BBKFFHIP@?$CB?$CIgpu_size?$CG?$CICPU_PAGE_SIZE?91?$CJ?$CJ?$AA@ (0000)
002A80C4 001e:
	??_C@_0BO@BHHCKDPL@?$CB?$CIcpu_size?$CG?$CICPU_PAGE_SIZE?91?$CJ?$CJ?$AA@ (0000)
002A80E4 000b:
	??_C@_0L@JBLOLKNC@gpu_size?$DO0?$AA@ (0000)
002A80F0 000b:
	??_C@_0L@CBGHMJFA@cpu_size?$DO0?$AA@ (0000)
002A80FC 002a:
	??_C@_0CK@FIOMLFFF@?$CBxbox_game_state_globals?4buffer_@ (0000)
002A8128 002d:
	??_C@_0CN@KDCMADJG@c?3?2halo?2SOURCE?2saved?5games?2game_@ (0000)
002A8158 0029:
	??_C@_0CJ@FFFLELDG@xbox_game_state_globals?4buffer_a@ (0000)
002A8184 002e:
	??_C@_0CO@BEKHBMJJ@couldn?8t?5open?5or?5create?5saved?5ga@ (0000)
002A81B4 0010:
	??_C@_0BA@MOOKLLKO@z?3?2savegame?4bin?$AA@ (0000)
002A81C4 0023:
	??_C@_0CD@DDMIEKAL@?$CBxbox_game_state_globals?4file_op@ (0000)
002A81E8 0022:
	??_C@_0CC@CLCLOOEI@xbox_game_state_globals?4file_ope@ (0000)
002A820C 0025:
	??_C@_0CF@BLHGLGEN@couldn?8t?5write?5saved?5game?5file?5?$CI@ (0000)
002A8234 0024:
	??_C@_0CE@CPCCDNFP@couldn?8t?5read?5saved?5game?5file?5?$CI?$CD@ (0000)
002A8258 0048:
	??_C@_0EI@JODPNGEB@xbox_game_state_globals?4file_val@ (0000)
002A82A0 000b:
	??_C@_0L@BACPNKLN@d?3?2core?2?$CFs?$AA@ (0000)
002A82AC 0008:
	??_C@_07ELALHFFD@d?3?2core?$AA@ (0000)
002A82B4 0036:
	??_C@_0DG@PGBLNDAA@game?5state?5has?5been?5corrupted?5?$CIt@ (0000)
002A82EC 000d:
	??_C@_0N@KAKGDJDL@savegame?4bin?$AA@ (0000)
002A82FC 0030:
	??_C@_0DA@GAKEGFCK@couldn?8t?5open?5or?5create?5persiste@ (0000)
002A832C 0028:
	??_C@_0CI@LDKKAEDE@couldn?8t?5resize?5persistent?5stora@ (0000)
002A8354 0033:
	??_C@_0DD@EGEEEGAD@couldn?8t?5read?5header?5from?5persis@ (0000)
002A8388 0026:
	??_C@_0CG@JDCOBIBA@checksum?5failed?5on?5persistent?5st@ (0000)
002A83B0 002c:
	??_C@_0CM@LDKGDBEH@failed?5to?5write?5to?5persistent?5st@ (0000)
002A83DC 0021:
	??_C@_0CB@GFGKONGF@header_size?$DMsizeof?$CIsaved_header?$CJ@ (0000)
002A8400 002d:
	??_C@_0CN@DOEIAHAD@failed?5to?5read?5from?5persistent?5s@ (0000)
004D27D0 0014:
	_xbox_game_state_globals (0000)
*/

/* ---------- headers */

#include "cache/physical_memory_map.h"
#include "cseries/cseries.h"
#include "cseries/errors.h"
#include "interface/player_ui.h"
#include "memory/crc.h"
#include "saved games/game_state.h"
#include "sound/sound_manager.h"
#include <xtl.h>

/* ---------- constants */

enum
{
	CPU_PAGE_SIZE = 0x1000,
#ifdef HALO_LINUX
	/* the native builds' larger game state (halo_port_capacity.h); the saved
	game files only need to hold it */
	GAME_STATE_SIZE = HALO_PORT_GAME_STATE_SIZE,
	GAME_STATE_FILE_SIZE = HALO_PORT_GAME_STATE_SIZE
#else
	GAME_STATE_SIZE = 0x345000,
	GAME_STATE_FILE_SIZE = 0x380000
#endif
};

/* ---------- structures */

struct xbox_game_state_globals_prefix
{
	boolean buffer_allocated;
	byte reserved001[3];
	void *buffer;
	long buffer_size;
	boolean file_open;
	boolean file_valid_for_read;
	byte reserved00E[2];
	HANDLE handle;
};

typedef char verify_xbox_game_state_buffer_offset[
	offsetof(struct xbox_game_state_globals_prefix, buffer) == 0x4 ? 1 : -1];
typedef char verify_xbox_game_state_file_open_offset[
	offsetof(struct xbox_game_state_globals_prefix, file_open) == 0xC ? 1 : -1];
typedef char verify_xbox_game_state_handle_offset[
	offsetof(struct xbox_game_state_globals_prefix, handle) == 0x10 ? 1 : -1];
typedef char verify_xbox_game_state_globals_prefix_size[
	sizeof(struct xbox_game_state_globals_prefix) == 0x14 ? 1 : -1];

/* ---------- prototypes */

static void game_state_header_terminate(
	void *header,
	long header_size);
static HANDLE game_state_open_persistent_storage(
	const char *directory);
#ifdef HALO_LINUX
static void delete_persistent_storage(
	void);
static __inline boolean game_state_get_persistent_storage_path(
	char *path);
/* bumped whenever this program writes or deletes the campaign save */
static unsigned long game_state_persistent_storage_generation = 1;
/* (port) the save file's name without its extension: the campaign's
(savegame) unless game_state_set_persistent_storage_custom chose the
custom campaign maps' own (savegame_custom: a Custom Edition or MCC mod
campaign map's Save and Quit, kept apart from the stock campaign's; 2 a
Halo 2 campaign level's, savegame_h2) */
static boolean game_state_persistent_storage_custom;
static char const *game_state_persistent_storage_name(
	void)
{
	return game_state_persistent_storage_custom == 2 ? "savegame_h2" :
		game_state_persistent_storage_custom ? "savegame_custom" : "savegame";
}
static struct
{
	boolean valid;
	boolean result;
	boolean corrupted;
	unsigned long generation;
	long header_size;
	long buffer_size;
	char path[256];
	byte header[2048];
} persistent_header_cache;

/* (port) The campaign menu's "is there a game to continue" check read the
whole 16 MB save to checksum it, 1.4 s on the Vita the first time each
session. The answer is kept next to the save, in savegame.chk, with the
save's header (its stored checksum included), size and modification time:
while the save still has that header, size and time it is the same save,
and the answer stands without reading it through. Save and Quit writes
the answer for the save it has just written; a check that read a save
through writes it too. A save changed behind the game's back (a backup
put back) has another time or header and is read through again; the
resume itself still checks the bytes it loads (game_state_read_persistent
_storage_staged). */
#define PERSISTENT_CHECK_MAGIC 0x6b686368UL /* 'hchk' */
#define PERSISTENT_CHECK_HEADER_MAXIMUM 2048

struct persistent_check_file
{
	unsigned long magic;
	long header_size;
	long buffer_size;
	unsigned long file_size;
	FILETIME modification_time;
	unsigned char result;
	unsigned char corrupted;
	unsigned char pad[2];
	byte header[PERSISTENT_CHECK_HEADER_MAXIMUM];
};

/* the save's and its check's paths, and the save's size and time */
static boolean persistent_check_paths_named(
	char const *name,
	char *save_path,
	char *check_path,
	unsigned long *file_size,
	FILETIME *modification_time)
{
	char directory[256];
	WIN32_FILE_ATTRIBUTE_DATA attributes;

	if (!game_state_get_persistent_storage_path(directory) || strlen(directory) > 200)
		return FALSE;
	sprintf(save_path, "%s%s.bin", directory, name);
	sprintf(check_path, "%s%s.chk", directory, name);
	if (!GetFileAttributesExA(save_path, GetFileExInfoStandard, &attributes))
		return FALSE;
	*file_size = attributes.nFileSizeLow;
	*modification_time = attributes.ftLastWriteTime;
	return TRUE;
}

static boolean persistent_check_paths(
	char *save_path,
	char *check_path,
	unsigned long *file_size,
	FILETIME *modification_time)
{
	return persistent_check_paths_named(game_state_persistent_storage_name(), save_path, check_path, file_size, modification_time);
}

/* the kept answer for the save whose header (as stored) is given */
static boolean persistent_check_read(
	void const *stored_header,
	long header_size,
	long buffer_size,
	boolean *result,
	boolean *corrupted)
{
	char save_path[256], check_path[256];
	unsigned long file_size;
	FILETIME modification_time;
	struct persistent_check_file check;
	unsigned long bytes_read = 0;
	HANDLE file;
	boolean found = FALSE;

	if (header_size > PERSISTENT_CHECK_HEADER_MAXIMUM ||
		!persistent_check_paths(save_path, check_path, &file_size, &modification_time))
	{
		return FALSE;
	}
	file = CreateFileA(check_path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return FALSE;
	if (ReadFile(file, &check, sizeof(check), &bytes_read, NULL) && bytes_read == sizeof(check) &&
		check.magic == PERSISTENT_CHECK_MAGIC && check.header_size == header_size && check.buffer_size == buffer_size &&
		check.file_size == file_size &&
		check.modification_time.dwLowDateTime == modification_time.dwLowDateTime &&
		check.modification_time.dwHighDateTime == modification_time.dwHighDateTime &&
		!memcmp(check.header, stored_header, header_size))
	{
		*result = check.result != 0;
		*corrupted = check.corrupted != 0;
		found = TRUE;
	}
	CloseHandle(file);
	return found;
}

static void persistent_check_write_named(
	char const *name,
	void const *stored_header,
	long header_size,
	long buffer_size,
	boolean result,
	boolean corrupted)
{
	char save_path[256], check_path[256];
	struct persistent_check_file check;
	unsigned long bytes_written = 0;
	HANDLE file;

	memset(&check, 0, sizeof(check));
	if (header_size > PERSISTENT_CHECK_HEADER_MAXIMUM ||
		!persistent_check_paths_named(name, save_path, check_path, &check.file_size, &check.modification_time))
	{
		return;
	}
	check.magic = PERSISTENT_CHECK_MAGIC;
	check.header_size = header_size;
	check.buffer_size = buffer_size;
	check.result = result ? 1 : 0;
	check.corrupted = corrupted ? 1 : 0;
	memcpy(check.header, stored_header, header_size);
	file = CreateFileA(check_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return;
	WriteFile(file, &check, sizeof(check), &bytes_written, NULL);
	CloseHandle(file);
}

static void persistent_check_write(
	void const *stored_header,
	long header_size,
	long buffer_size,
	boolean result,
	boolean corrupted)
{
	persistent_check_write_named(game_state_persistent_storage_name(), stored_header, header_size, buffer_size, result, corrupted);
}
#endif

/* ---------- globals */

struct xbox_game_state_globals_prefix xbox_game_state_globals = { 0 };

#ifdef HALO_LINUX
/* (port) The checkpoint without the hitch. The Xbox wrote the whole game
state to z:\savegame.bin at every checkpoint and read it back to revert;
the native builds' game state is 16 MB (halo_port_capacity.h, the Xbox's
was 3.3 MB), and writing it froze the Vita for a second at every
checkpoint (main_stop_time around it).

Now a checkpoint copies the game state into a buffer allocated once (tens
of milliseconds on the Vita), and that copy is what a revert loads (death,
cinematic skip, Save and Quit's revert before it writes the persistent
save): the same bytes the file would have given back. The file is still
written, from the copy, on a thread of its own, so it holds the last
checkpoint as before; a checkpoint waits for the previous one's write to
finish before it overwrites the copy, and anything that reads or closes
the file waits for the write too. Without the memory for the copy, the
file is written and read as on the Xbox. */
#include <pthread.h>
#include "halo_cond.h"
#ifdef HALO_GXM_NULL
#include <sys/mman.h>
#endif
#include <stdlib.h>
#ifdef HALO_VITA
#include <psp2/kernel/sysmem.h>
/* (the Vita's renderer sees writes into guest memory only when told:
xbox_files.c's reads do the same) */
void memory_watch_prepare_write(void *address, unsigned long size);
/* (port/vita/host/vita_fourth_core.c: the writer on the fourth core when
Fourth core helpers is All async and the system allows it) */
int vita_host_fourth_core_join(const char *role, int level);
#endif
void platform_log(const char *format, ...);

#define GAME_STATE_WRITE_PIECE (256 * 1024)

/* (port) whether the next checkpoint is also the profile's campaign save
(game_state_save: a Halo 2 campaign level, one player) */
static boolean game_state_persist_next;
void game_state_port_persist_next_checkpoint(
	boolean persist)
{
	game_state_persist_next = persist;
}

static struct
{
	/* (the copy's pieces: game_state_copy below; NULL none made) */
	unsigned char **snapshot;
	boolean snapshot_valid;
	boolean unavailable;
	boolean write_pending;
	boolean writing;
	/* (a Halo 2 campaign checkpoint, also the profile's save: its path, the
	file written in place of the checkpoint file) */
	boolean persist;
	char persist_path[256];
	pthread_mutex_t lock;
	halo_cond_t changed;
	pthread_t thread;
	unsigned long writes;
#ifdef HALO_VITA
	/* (the copy's memory block; the thread that takes the checkpoints) */
	int snapshot_block;
	pthread_t taker;
	boolean taker_known;
#endif
} game_state_writer;

/* (port) The copy is kept in pieces of GAME_STATE_COPY_PIECE: a piece of the
game state all zeros has none (most of the 16 MB is - a Halo 2 campaign
level's checkpoint at its start had 1.3 MB that were not), the others are
taken from slabs of GAME_STATE_COPY_SLAB, in user RAM while that leaves
GAME_STATE_COPY_FLOOR_MB free, else in the C heap while that keeps as much;
kept from checkpoint to checkpoint, given back with the copy. One 16 MB
block, made whole at the first checkpoint, left a real Vita in a Halo 2
campaign level 1 MB of user RAM (the dev Vita, 01b: its HUD, the shader
compiler's heap and the derived textures then had none), or was refused
(5ackwood's 01b). A checkpoint whose pieces find no room is written to the
file as it is taken, as with no copy. */
enum
{
	GAME_STATE_COPY_PIECE = 16 * 1024,
	/* (256 KB: a level's 1.2-1.4 MB of pieces held 2 MB in 1 MB slabs,
	and the dev Vita's 03a then missed its HUD's 2 MB block by 104 KB) */
	GAME_STATE_COPY_SLAB = 256 * 1024,
	GAME_STATE_COPY_PIECES_PER_SLAB = GAME_STATE_COPY_SLAB / GAME_STATE_COPY_PIECE,
	GAME_STATE_COPY_SLABS = 64,
	GAME_STATE_COPY_FLOOR_MB = 8
};

static struct
{
	long count;
	unsigned char **spare;
	long spare_count;
	struct
	{
		unsigned char *base;
		boolean own_block;
	} slabs[GAME_STATE_COPY_SLABS];
	long slab_count;
	/* (the writer's: the pieces put together for a write) */
	unsigned char *staging;
	unsigned long refused;
} game_state_copy;

static unsigned char const game_state_copy_zeros[GAME_STATE_COPY_PIECE];

void platform_heap_usage(unsigned long *in_use, unsigned long *capacity);
#ifdef HALO_VITA
unsigned long vita_host_free_user_bytes(void);
#endif
void *h2_user_block_alloc_named(char const *name, unsigned long size);
void *h2_any_block_alloc_named(char const *name, unsigned long size, int *where);
int h2_user_block_free(void *data);

/* a piece for the copy: a spare one, else a new slab's; NULL none */
static unsigned char *game_state_copy_piece_get(
	void)
{
	unsigned char *slab = NULL;
	boolean own_block = FALSE;
	long k;

	if (game_state_copy.spare_count)
		return game_state_copy.spare[--game_state_copy.spare_count];
	/* (debug) HALO_CHECKPOINT_COPY_MB=n: no more than n MB of slabs - the
	checkpoint that finds no room for its pieces */
	if (game_state_copy.slab_count >= GAME_STATE_COPY_SLABS || (getenv("HALO_CHECKPOINT_COPY_MB") &&
		game_state_copy.slab_count * (GAME_STATE_COPY_SLAB / 1024) >= atol(getenv("HALO_CHECKPOINT_COPY_MB")) * 1024))
	{
		return NULL;
	}
#ifdef HALO_VITA
	if (vita_host_free_user_bytes() >= GAME_STATE_COPY_SLAB + GAME_STATE_COPY_FLOOR_MB * 1024UL * 1024UL)
	{
		slab = h2_user_block_alloc_named("game state checkpoint", GAME_STATE_COPY_SLAB);
		own_block = slab != NULL;
	}
#endif
	if (!slab)
	{
		unsigned long in_use = 0, capacity = 0;

		platform_heap_usage(&in_use, &capacity);
		if (!capacity || capacity - in_use >= GAME_STATE_COPY_SLAB + GAME_STATE_COPY_FLOOR_MB * 1024UL * 1024UL)
			slab = malloc(GAME_STATE_COPY_SLAB);
	}
	if (!slab)
		return NULL;
	game_state_copy.slabs[game_state_copy.slab_count].base = slab;
	game_state_copy.slabs[game_state_copy.slab_count].own_block = own_block;
	game_state_copy.slab_count++;
	for (k = GAME_STATE_COPY_PIECES_PER_SLAB - 1; k > 0; k--)
		game_state_copy.spare[game_state_copy.spare_count++] = slab + k * GAME_STATE_COPY_PIECE;
	return slab;
}

static boolean game_state_copy_piece_zero(
	unsigned char const *piece)
{
	unsigned long const *word = (unsigned long const *)piece;
	long k;

	for (k = 0; k < GAME_STATE_COPY_PIECE / (long)sizeof(*word); k += 4)
	{
		if (word[k] | word[k + 1] | word[k + 2] | word[k + 3])
			return FALSE;
	}
	return TRUE;
}

/* the game state into the copy; FALSE: no room for its pieces (the copy
not valid) */
static boolean game_state_copy_take(
	void)
{
	unsigned char const *buffer = xbox_game_state_globals.buffer;
	long index;

	for (index = 0; index < game_state_copy.count; index++)
	{
		unsigned char const *from = buffer + index * GAME_STATE_COPY_PIECE;
		unsigned char **piece = &game_state_writer.snapshot[index];

		if (game_state_copy_piece_zero(from))
		{
			if (*piece)
				game_state_copy.spare[game_state_copy.spare_count++] = *piece;
			*piece = NULL;
			continue;
		}
		if (!*piece && !(*piece = game_state_copy_piece_get()))
		{
			if (game_state_copy.refused++ < 8)
				platform_log("game state: no room for the checkpoint copy's pieces (%ld KB in %ld slabs): this checkpoint "
					"written to the file as it is taken", game_state_copy.slab_count * (GAME_STATE_COPY_SLAB / 1024),
					game_state_copy.slab_count);
			return FALSE;
		}
		memcpy(*piece, from, GAME_STATE_COPY_PIECE);
	}
	return TRUE;
}

/* size bytes of the copy at offset into to */
static void game_state_copy_read(
	long offset,
	void *to,
	long size)
{
	unsigned char *out = to;

	while (size > 0)
	{
		long index = offset / GAME_STATE_COPY_PIECE;
		long within = offset - index * GAME_STATE_COPY_PIECE;
		long length = GAME_STATE_COPY_PIECE - within;
		unsigned char const *piece = index < game_state_copy.count ? game_state_writer.snapshot[index] : NULL;

		if (length > size)
			length = size;
		memcpy(out, (piece ? piece : game_state_copy_zeros) + within, (size_t)length);
		out += length;
		offset += length;
		size -= length;
	}
}

/* every slab given back, the copy's pieces none */
static void game_state_copy_free(
	void)
{
	long k;

	for (k = 0; k < game_state_copy.slab_count; k++)
	{
		if (!game_state_copy.slabs[k].own_block || !h2_user_block_free(game_state_copy.slabs[k].base))
			free(game_state_copy.slabs[k].base);
	}
	game_state_copy.slab_count = 0;
	game_state_copy.spare_count = 0;
	if (game_state_writer.snapshot)
		memset(game_state_writer.snapshot, 0, sizeof(*game_state_writer.snapshot) * (size_t)game_state_copy.count);
}

/* (no copy to take it: the read back, Resume's staged read) a whole image's
memory beside the game state: the C heap's, else a block of its own from any
memory; NULL none. *own_block: which */
static void *game_state_image_alloc(
	boolean *own_block)
{
	void *image = malloc(xbox_game_state_globals.buffer_size);

	*own_block = FALSE;
	if (!image)
	{
		image = h2_any_block_alloc_named("game state read back", (unsigned long)xbox_game_state_globals.buffer_size, NULL);
		*own_block = image != NULL;
	}
	return image;
}

static void game_state_image_free(
	void *image,
	boolean own_block)
{
	if (own_block)
		h2_user_block_free(image);
	else
		free(image);
}

static double game_state_writer_ms(
	LARGE_INTEGER const *from)
{
	LARGE_INTEGER now, frequency;

	QueryPerformanceCounter(&now);
	QueryPerformanceFrequency(&frequency);
	return frequency.QuadPart ? (double)(now.QuadPart - from->QuadPart) * 1000.0 / (double)frequency.QuadPart : 0.0;
}


/* (port) a checkpoint of a Halo 2 campaign level is the profile's save too,
as Halo 2's are (Resume: "Load your most recent saved checkpoint"): the copy
written to the profile's savegame_h2.bin in the format Save and Quit writes
(game_state_write_to_persistent_storage: the header's checksum is the CRC
of the whole game state with the checksum field zero; the body first and
the header last), instead of the checkpoint file, which nothing reads back
while the copy is valid. Returns whether the file was written. */
static boolean game_state_persist_snapshot(
	long size,
	char const *path)
{
	long header_size = sizeof(struct game_state_header), offset;
	unsigned long checksum, bytes_written = 0;
	byte saved_header[2048];
	boolean written = TRUE;
	HANDLE file;

	if (header_size > (long)sizeof(saved_header) || size != GAME_STATE_FILE_SIZE || !game_state_copy.staging)
		return FALSE;
	/* (the checksum: the whole state, the header's checksum field zero) */
	game_state_copy_read(0, saved_header, header_size);
	((struct game_state_header *)saved_header)->checksum = 0;
	crc_new(&checksum);
	crc_checksum_buffer(&checksum, saved_header, header_size);
	for (offset = header_size; offset < size; offset += GAME_STATE_WRITE_PIECE)
	{
		long piece = size - offset;

		if (piece > GAME_STATE_WRITE_PIECE)
			piece = GAME_STATE_WRITE_PIECE;
		game_state_copy_read(offset, game_state_copy.staging, piece);
		crc_checksum_buffer(&checksum, game_state_copy.staging, piece);
	}
	((struct game_state_header *)saved_header)->checksum = checksum;
	file = CreateFileA(path, GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL);
	if (file == INVALID_HANDLE_VALUE)
		return FALSE;
	/* (an old save's header goes first: a torn write leaves no header to match the body) */
	{
		byte zeroes[2048];
		OVERLAPPED overlapped;

		memset(zeroes, 0, sizeof(zeroes));
		memset(&overlapped, 0, sizeof(overlapped));
		written = WriteFile(file, zeroes, header_size, &bytes_written, &overlapped) && bytes_written == (unsigned long)header_size;
	}
	for (offset = header_size; written && offset < size; offset += GAME_STATE_WRITE_PIECE)
	{
		OVERLAPPED overlapped;
		long piece = size - offset;

		if (piece > GAME_STATE_WRITE_PIECE)
			piece = GAME_STATE_WRITE_PIECE;
		game_state_copy_read(offset, game_state_copy.staging, piece);
		memset(&overlapped, 0, sizeof(overlapped));
		overlapped.Offset = (unsigned long)offset;
		bytes_written = 0;
		written = WriteFile(file, game_state_copy.staging, piece, &bytes_written, &overlapped) && bytes_written == (unsigned long)piece;
		Sleep(1);
	}
	if (written)
	{
		OVERLAPPED overlapped;

		memset(&overlapped, 0, sizeof(overlapped));
		written = WriteFile(file, saved_header, header_size, &bytes_written, &overlapped) && bytes_written == (unsigned long)header_size;
	}
	if (written && GetFileSize(file, NULL) != (unsigned long)GAME_STATE_FILE_SIZE)
		written = FALSE;
	CloseHandle(file);
	game_state_persistent_storage_generation++;
	if (written)
		persistent_check_write_named("savegame_h2", saved_header, header_size, size, TRUE, FALSE);
	return written;
}

static void *game_state_writer_thread(
	void *unused)
{
	(void)unused;
#ifdef HALO_VITA
	/* (late on a busy fourth core costs only the wait of the next
	checkpoint, a revert or a load for this write, which takes a second of
	the memory card's time already) */
	vita_host_fourth_core_join("checkpoint writer", 2);
#endif
	for (;;)
	{
		OVERLAPPED overlapped;
		LARGE_INTEGER started;
		unsigned long bytes_written = 0;
		BOOL written;

		pthread_mutex_lock(&game_state_writer.lock);
		while (!game_state_writer.write_pending)
			halo_cond_wait(&game_state_writer.changed, &game_state_writer.lock);
		game_state_writer.write_pending = FALSE;
		game_state_writer.writing = TRUE;
		pthread_mutex_unlock(&game_state_writer.lock);

		/* (positioned writes, the file pointer untouched, in pieces with a
		pause between them: one 16 MB write held the memory card for a
		second, and every other read or write - the cache file thread's
		textures and sounds, the log - waited behind it) */
		QueryPerformanceCounter(&started);
		written = TRUE;
		if (game_state_writer.persist)
		{
			/* (the profile's save in place of the checkpoint file; the lock
			held by no one: the copy is read by nobody until this is done) */
			if (game_state_persist_snapshot(xbox_game_state_globals.buffer_size, game_state_writer.persist_path))
			{
				if (game_state_writer.writes++ < 4)
					platform_log("game state: checkpoint written to the profile's campaign save in %.1f ms (in the background)",
						game_state_writer_ms(&started));
			}
			else
				platform_log("game state: couldn't write the checkpoint to the profile's campaign save (#%d)", (int)GetLastError());
			written = TRUE;
		}
		else
		{
			long offset;

			for (offset = 0; written && offset < xbox_game_state_globals.buffer_size; offset += GAME_STATE_WRITE_PIECE)
			{
				long piece = xbox_game_state_globals.buffer_size - offset;

				if (piece > GAME_STATE_WRITE_PIECE)
					piece = GAME_STATE_WRITE_PIECE;
				game_state_copy_read(offset, game_state_copy.staging, piece);
				memset(&overlapped, 0, sizeof(overlapped));
				overlapped.Offset = (unsigned long)offset;
				bytes_written = 0;
				written = WriteFile(xbox_game_state_globals.handle, game_state_copy.staging,
					piece, &bytes_written, &overlapped) && bytes_written == (unsigned long)piece;
				Sleep(1);
			}
		}
		if (!written)
			platform_log("game state: couldn't write the checkpoint to the saved game file (#%d)", (int)GetLastError());
		else if (game_state_writer.writes++ < 4)
			platform_log("game state: checkpoint written to the saved game file in %.1f ms (in the background)",
				game_state_writer_ms(&started));

		pthread_mutex_lock(&game_state_writer.lock);
		game_state_writer.writing = FALSE;
		halo_cond_broadcast(&game_state_writer.changed);
		pthread_mutex_unlock(&game_state_writer.lock);
	}
	return NULL;
}

/* the copy and its thread, made at the first checkpoint */
static boolean game_state_writer_ready(
	void)
{
	if (game_state_writer.snapshot)
		return TRUE;
	if (game_state_writer.unavailable)
		return FALSE;
	game_state_writer.unavailable = TRUE;
	/* (debug) HALO_CHECKPOINT_COPY=0: no copy, as when the Vita's user RAM
	has no 16 MB for it (an insider.6 tester's, 00a): checkpoints written
	and reverted through the file */
	if (getenv("HALO_CHECKPOINT_COPY") && !atoi(getenv("HALO_CHECKPOINT_COPY")))
	{
		platform_log("game state: no memory for the checkpoint copy (%ld bytes; HALO_CHECKPOINT_COPY=0): checkpoints "
			"write the file as they are taken", (long)xbox_game_state_globals.buffer_size);
		return FALSE;
	}
	/* (the pieces' table and the writer's staging: the pieces themselves
	as checkpoints need them, game_state_copy_take) */
	game_state_copy.count = xbox_game_state_globals.buffer_size / GAME_STATE_COPY_PIECE;
	game_state_writer.snapshot = calloc((size_t)game_state_copy.count, sizeof(*game_state_writer.snapshot));
	game_state_copy.spare = malloc(sizeof(*game_state_copy.spare) * GAME_STATE_COPY_SLABS * GAME_STATE_COPY_PIECES_PER_SLAB);
	game_state_copy.staging = malloc(GAME_STATE_WRITE_PIECE);
	if (!game_state_writer.snapshot || !game_state_copy.spare || !game_state_copy.staging ||
		game_state_copy.count * GAME_STATE_COPY_PIECE != xbox_game_state_globals.buffer_size)
	{
		free(game_state_writer.snapshot);
		free(game_state_copy.spare);
		free(game_state_copy.staging);
		game_state_writer.snapshot = NULL;
		game_state_copy.spare = NULL;
		game_state_copy.staging = NULL;
		platform_log("game state: no memory for the checkpoint copy's table: checkpoints write the file as they are taken");
		return FALSE;
	}
	pthread_mutex_init(&game_state_writer.lock, NULL);
	halo_cond_init(&game_state_writer.changed);
	{
		pthread_attr_t attributes;
		int created;

		pthread_attr_init(&attributes);
		pthread_attr_setdetachstate(&attributes, PTHREAD_CREATE_DETACHED);
		pthread_attr_setstacksize(&attributes, 64 * 1024);
		created = pthread_create(&game_state_writer.thread, &attributes, game_state_writer_thread, NULL);
		pthread_attr_destroy(&attributes);
		if (created != 0)
		{
			/* (the copy stays allocated; it is not used) */
			platform_log("game state: couldn't start the checkpoint writer: checkpoints write the file as they are taken");
			game_state_writer.snapshot = NULL;
			return FALSE;
		}
	}
	game_state_writer.unavailable = FALSE;
	return TRUE;
}

/* until the copy's write, if any, is done */
static void game_state_writer_wait(
	void)
{
	if (!game_state_writer.snapshot)
		return;
	pthread_mutex_lock(&game_state_writer.lock);
	while (game_state_writer.write_pending || game_state_writer.writing)
		halo_cond_wait(&game_state_writer.changed, &game_state_writer.lock);
	pthread_mutex_unlock(&game_state_writer.lock);
}

#ifdef HALO_VITA
/* (port/linux/src/xbox_memory.c) the checkpoint copy given back when user
RAM runs out: it is the game state's size (16 MB), made at the first
checkpoint and kept - in Ben's 343 Guilty Spark from MCC's files (1.2.0
insider.4) it left 3 MB of user RAM, and a structure BSP switch found no
room for its blocks 20 minutes later. Only on the thread that takes the
checkpoints, with no write of it pending (the file holds the last one, so
a revert reads that); checkpoints then write the file as they are taken.
TRUE if it was given back. */
boolean game_state_checkpoint_copy_release(
	void)
{
	long slabs = game_state_copy.slab_count;

	if (!game_state_writer.snapshot || !slabs || !game_state_writer.taker_known ||
		!pthread_equal(game_state_writer.taker, pthread_self()))
	{
		return FALSE;
	}
	game_state_writer_wait();
	pthread_mutex_lock(&game_state_writer.lock);
	game_state_writer.snapshot_valid = FALSE;
	game_state_copy_free();
	pthread_mutex_unlock(&game_state_writer.lock);
	platform_log("game state: the checkpoint copy's pieces (%ld KB) given back for room in user RAM: the next checkpoint "
		"takes them again if there is room", slabs * (GAME_STATE_COPY_SLAB / 1024));
	return TRUE;
}
#endif

/* (cache_files.c, a map's tags let go) the copy's pieces given back: the
copy is of the map left, which no revert can use now (a new map's game
state starts over, and its first checkpoint takes them again); its write,
if any, done first - the profile's save of it (savegame_h2.bin) included.
The Heretic's (1 MB of slabs, user RAM or the C heap) were kept while The
Armory was made. The table and the writer's thread stay */
void game_state_checkpoint_copy_map_unloaded(
	void)
{
	long slabs = game_state_copy.slab_count;

	if (!game_state_writer.snapshot || !slabs)
		return;
	game_state_writer_wait();
	pthread_mutex_lock(&game_state_writer.lock);
	game_state_writer.snapshot_valid = FALSE;
	game_state_copy_free();
	pthread_mutex_unlock(&game_state_writer.lock);
	platform_log("game state: the checkpoint copy's pieces (%ld KB) given back with the map", slabs * (GAME_STATE_COPY_SLAB / 1024));
}
#endif

/* ---------- public code */

void *game_state_allocate_buffer(
	unsigned long address,
	unsigned long cpu_size,
	unsigned long gpu_size)
{
	void *result;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		46,
		!xbox_game_state_globals.buffer_allocated);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		48,
		address);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		49,
		cpu_size>0);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		50,
		gpu_size>0);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		53,
		!(cpu_size&(CPU_PAGE_SIZE-1)));
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		54,
		!(gpu_size&(CPU_PAGE_SIZE-1)));

	result = physical_memory_get_game_state_base_address();
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		58,
		result);
#ifndef HALO_RELOCATABLE_TAG_CACHE
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		59,
		(unsigned long)result==address);
#else
	/* port: the game state goes wherever physical_memory_allocate put it */
	address = (unsigned long)result;
#endif

	XPhysicalProtect(
		(void *)(address+cpu_size),
		gpu_size,
		PAGE_READWRITE|PAGE_WRITECOMBINE);

	xbox_game_state_globals.buffer_allocated = TRUE;
	xbox_game_state_globals.buffer = (void *)address;
	xbox_game_state_globals.buffer_size = cpu_size+gpu_size;

	return result;
}

void game_state_free_buffer(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		75,
		xbox_game_state_globals.buffer_allocated);
	XPhysicalFree(xbox_game_state_globals.buffer);
	xbox_game_state_globals.buffer_allocated = FALSE;

	return;
}

void game_state_create_or_open_file(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		86,
		xbox_game_state_globals.buffer_allocated);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		87,
		!xbox_game_state_globals.file_open);

	xbox_game_state_globals.handle = CreateFileA("z:\\savegame.bin",
		GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_ALWAYS,
		FILE_FLAG_NO_BUFFERING|FILE_FLAG_SEQUENTIAL_SCAN, NULL);
	if (xbox_game_state_globals.handle != INVALID_HANDLE_VALUE &&
		SetFilePointer(xbox_game_state_globals.handle, GAME_STATE_FILE_SIZE, NULL,
			FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
		SetEndOfFile(xbox_game_state_globals.handle))
	{
		xbox_game_state_globals.file_open = TRUE;
	}
	else
	{
		match_vassert(
			"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
			97,
			FALSE,
			csprintf(temporary, "couldn't open or create saved game file (#%d)",
				GetLastError()));
	}

	return;
}

void game_state_close_file(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		106,
		xbox_game_state_globals.file_open);
#ifdef HALO_LINUX
	game_state_writer_wait();
#endif
	CloseHandle(xbox_game_state_globals.handle);
	xbox_game_state_globals.file_open = FALSE;

	return;
}

boolean game_state_write_to_file(
	void)
{
	unsigned long bytes_written;
	boolean result = FALSE;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		120,
		xbox_game_state_globals.buffer_allocated);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		121,
		xbox_game_state_globals.file_open);

#ifdef HALO_LINUX
	/* (the copy, written in the background: above) */
	if (game_state_writer_ready())
	{
		static unsigned long checkpoints_logged;
		LARGE_INTEGER started;

		QueryPerformanceCounter(&started);
#ifdef HALO_VITA
		game_state_writer.taker = pthread_self();
		game_state_writer.taker_known = TRUE;
#endif
		game_state_writer_wait();
		if (!game_state_copy_take())
		{
			game_state_writer.snapshot_valid = FALSE;
			goto no_copy;
		}
		if (checkpoints_logged++ < 64)
			platform_log("game state: checkpoint taken in %.1f ms (%ld KB of pieces in %ld slabs)", game_state_writer_ms(&started),
				(game_state_copy.slab_count * GAME_STATE_COPY_PIECES_PER_SLAB - game_state_copy.spare_count) *
				(GAME_STATE_COPY_PIECE / 1024), game_state_copy.slab_count);
		game_state_writer.snapshot_valid = TRUE;
		xbox_game_state_globals.file_valid_for_read = TRUE;
		pthread_mutex_lock(&game_state_writer.lock);
		game_state_writer.persist = FALSE;
		if (game_state_persist_next)
		{
			char directory[256];

			if (game_state_get_persistent_storage_path(directory) && strlen(directory) < 200)
			{
				sprintf(game_state_writer.persist_path, "%ssavegame_h2.bin", directory);
				game_state_writer.persist = TRUE;
			}
		}
		game_state_writer.write_pending = TRUE;
		halo_cond_broadcast(&game_state_writer.changed);
		pthread_mutex_unlock(&game_state_writer.lock);

		return TRUE;
	}
no_copy:
#endif
	if (SetFilePointer(xbox_game_state_globals.handle, 0, NULL, FILE_BEGIN) !=
			INVALID_SET_FILE_POINTER &&
		WriteFile(xbox_game_state_globals.handle, xbox_game_state_globals.buffer,
			xbox_game_state_globals.buffer_size, &bytes_written, NULL) &&
		bytes_written == xbox_game_state_globals.buffer_size)
	{
		xbox_game_state_globals.file_valid_for_read = TRUE;
		result = TRUE;
	}
	else
	{
		match_vassert(
			"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
			132,
			FALSE,
			csprintf(temporary, "couldn't write saved game file (#%d)", GetLastError()));
	}

	return result;
}

boolean game_state_read_from_file(
	void)
{
	unsigned long bytes_read = 0;
	boolean result = FALSE;
	void *image;

	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		144,
		xbox_game_state_globals.buffer_allocated);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		145,
		xbox_game_state_globals.file_open);
	match_assert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		146,
		xbox_game_state_globals.file_valid_for_read || recover_saved_games_hack);

#ifdef HALO_LINUX
	/* (the last checkpoint's copy holds what the file would give back:
	above; this build's own, taken without a check) */
	if (game_state_writer.snapshot_valid)
	{
#ifdef HALO_VITA
		memory_watch_prepare_write(xbox_game_state_globals.buffer, xbox_game_state_globals.buffer_size);
#endif
		game_state_copy_read(0, xbox_game_state_globals.buffer, xbox_game_state_globals.buffer_size);

		return TRUE;
	}
	game_state_writer_wait();
#endif

	/* port (from OpenCE, MrBruh's "Third hardening round"): the file is
	read beside the game state, and taken once checked
	(game_state_image_accept) */
#ifdef HALO_LINUX
	/* (no copy - a Vita short of user RAM -: beside it in the C heap, else
	a block of its own from any memory the system has; else read where the
	game state is, as the Xbox did, and checked there. The 16 MB the C
	heap, in pieces during a level, could not give was why a cinematic's
	skip or a revert with no copy restarted the level: 5ackwood's 01b,
	insider.7 - the read refused, the map reset) */
	{
		boolean own_block = FALSE;
		boolean in_place = FALSE;
		/* (debug) HALO_CHECKPOINT_READ_BACK=1: no C heap for it, =2: in
		place only - the paths a Vita short of memory takes */
		int forced = getenv("HALO_CHECKPOINT_READ_BACK") ? atoi(getenv("HALO_CHECKPOINT_READ_BACK")) : 0;

		image = NULL;
		if (!forced)
			image = game_state_image_alloc(&own_block);
		else if (forced < 2)
		{
			image = h2_any_block_alloc_named("game state read back", (unsigned long)xbox_game_state_globals.buffer_size, NULL);
			own_block = image != NULL;
		}
		if (!image)
		{
			image = xbox_game_state_globals.buffer;
			in_place = TRUE;
#ifdef HALO_VITA
			memory_watch_prepare_write(xbox_game_state_globals.buffer, xbox_game_state_globals.buffer_size);
#endif
		}
		if (SetFilePointer(xbox_game_state_globals.handle, 0, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
			ReadFile(xbox_game_state_globals.handle, image, xbox_game_state_globals.buffer_size, &bytes_read, NULL) &&
			bytes_read == xbox_game_state_globals.buffer_size &&
			(in_place ? game_state_image_valid(image, xbox_game_state_globals.buffer_size) :
				game_state_image_accept(image, xbox_game_state_globals.buffer_size)))
		{
			result = TRUE;
		}
		else
		{
			platform_log("game state: the checkpoint read back from the file was not taken (%s, %lu of %ld bytes read, #%d)",
				in_place ? "read in place" : own_block ? "read into a block of its own" : "read beside it",
				(unsigned long)bytes_read, (long)xbox_game_state_globals.buffer_size, (int)GetLastError());
		}
		{
			static unsigned long said;

			if ((own_block || in_place) && said++ < 16)
				platform_log("game state: no checkpoint copy and no C heap for the read back: read %s",
					in_place ? "where the game state is" : "into a block of its own");
		}
		if (!in_place)
			game_state_image_free(image, own_block);
	}
#else
	image = malloc(xbox_game_state_globals.buffer_size);
	if (image &&
		SetFilePointer(xbox_game_state_globals.handle, 0, NULL, FILE_BEGIN) !=
			INVALID_SET_FILE_POINTER &&
		ReadFile(xbox_game_state_globals.handle, image,
			xbox_game_state_globals.buffer_size, &bytes_read, NULL) &&
		bytes_read == xbox_game_state_globals.buffer_size &&
		game_state_image_accept(image, xbox_game_state_globals.buffer_size))
	{
		result = TRUE;
	}
	else
	{
		match_vassert(
			"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
			156,
			FALSE,
			csprintf(temporary, "couldn't read saved game file (#%d)", GetLastError()));
	}
	free(image);
#endif

	return result;
}

boolean game_state_write_core(
	const char *name,
	void *buffer,
	long buffer_size)
{
	char path[1024];
	HANDLE file;
	unsigned long bytes_written;
	boolean result = FALSE;

	CreateDirectoryA("d:\\core", NULL);
	sprintf(path, "d:\\core\\%s", name);
	file = CreateFileA(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
		NULL);
	if (file != INVALID_HANDLE_VALUE)
	{
		if (WriteFile(file, buffer, buffer_size, &bytes_written, NULL) &&
			bytes_written == buffer_size)
		{
			result = TRUE;
		}
	}
	CloseHandle(file);

	return result;
}

boolean game_state_read_core_header(
	const char *name,
	void *header,
	long header_size)
{
	char path[1024];
	HANDLE file;
	unsigned long bytes_read;
	boolean result = FALSE;

	sprintf(path, "d:\\core\\%s", name);
	file = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
		NULL);
	if (file != INVALID_HANDLE_VALUE)
	{
		if (ReadFile(file, header, header_size, &bytes_read, NULL) &&
			bytes_read == header_size)
		{
			game_state_header_terminate(header, header_size);
			result = TRUE;
		}
	}
	CloseHandle(file);

	return result;
}

void game_state_read_core(
	const char *name,
	void *buffer,
	long buffer_size)
{
	char path[1024];
	HANDLE file;
	unsigned long bytes_read;

	void *image = malloc(buffer_size);

	sprintf(path, "d:\\core\\%s", name);
	file = CreateFileA(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL,
		NULL);
	/* port: read beside the game state, and taken once checked */
	match_vassert(
		"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
		226,
		image && file != INVALID_HANDLE_VALUE &&
			ReadFile(file, image, buffer_size, &bytes_read, NULL) &&
			bytes_read == buffer_size &&
			game_state_image_accept(image, buffer_size),
		"game state has been corrupted (thank you, come again)");
	(void)buffer;
	CloseHandle(file);
	free(image);

	return;
}

const char *game_state_get_persistent_storage_filename(
	void)
{
	return "savegame.bin";
}

#ifdef HALO_LINUX
/* (port) which save the persistent storage calls below use: the stock
campaign's (FALSE, the default) or the custom campaign maps' (TRUE); the
previous choice is returned, for the caller to put back */
boolean game_state_set_persistent_storage_custom(
	boolean custom)
{
	boolean previous = game_state_persistent_storage_custom;

	/* (2: a Halo 2 campaign level's, savegame_h2) */
	game_state_persistent_storage_custom = custom == 2 ? 2 : custom ? TRUE : FALSE;
	return previous;
}

/* (port) whether the chosen save's file is there (opening it would make
one, 16 MB of zeroes) */
boolean game_state_persistent_storage_exists(
	void)
{
	char path[256];

	if (!game_state_get_persistent_storage_path(path) || strlen(path) > 200)
		return FALSE;
	strcat(path, game_state_persistent_storage_name());
	strcat(path, ".bin");
	return GetFileAttributesA(path) != (unsigned long)-1;
}

/* (port) the profile's directory (ends in the separator), for the Halo 2
campaign's progress file (h2_progress.c); FALSE with no profile chosen */
boolean game_state_port_profile_directory(
	char *path)
{
	return game_state_get_persistent_storage_path(path) && strlen(path) < 200;
}

/* (port) Save and Quit on a Halo 2 campaign level: the last checkpoint's
copy written as the profile's save, the game left as it is - Halo 2 quits
from where the player is. The revert this engine's Save and Quit makes
before it writes ran the level on from the checkpoint until the main menu
took over: 00a's checkpoint is its cinematic's skip save, so the revert
skipped The Heretic, won the level and loaded 01a in place of the main menu.
FALSE without the copy (none taken yet, or given back for room): the caller
reverts and writes as before */
boolean game_state_port_write_last_checkpoint(
	void)
{
	struct game_state_header *header;

	if (!game_state_writer.snapshot || !game_state_writer.snapshot_valid)
		return FALSE;
	game_state_writer_wait();
	if (!game_state_writer.snapshot_valid)
		return FALSE;
	/* (the copy whole beside the game state for the write; no memory for
	that: as with no copy) */
	{
		boolean own_block;
		void *image = game_state_image_alloc(&own_block);

		if (!image)
			return FALSE;
		game_state_copy_read(0, image, xbox_game_state_globals.buffer_size);
		header = (struct game_state_header *)image;
		game_state_write_to_persistent_storage(image, &header->checksum, sizeof(*header), GAME_STATE_SIZE);
		game_state_image_free(image, own_block);
	}
	return TRUE;
}

/* (port) the Halo 2 campaign save deleted (New Campaign and Select Level
start a level over: Halo 2 warns the saved progress is lost; the game's
end) */
void game_state_port_discard_h2_save(
	void)
{
	char directory[256], path[300];

	if (!game_state_port_profile_directory(directory))
		return;
	game_state_writer_wait();
	game_state_persistent_storage_generation++;
	sprintf(path, "%ssavegame_h2.bin", directory);
	DeleteFileA(path);
	sprintf(path, "%ssavegame_h2.chk", directory);
	DeleteFileA(path);
}
#endif

static __inline boolean game_state_get_persistent_storage_path(
	char *path)
{
	boolean result;

#ifdef HALO_LINUX
	{
		/* (port, debug) HALO_TEST_PERSISTENT_DIR: the campaign save's
		directory without a profile chosen in the menu, for driving Save
		and Quit and the resume from the harness (HALO_TEST_COMMANDS) */
		const char *directory = getenv("HALO_TEST_PERSISTENT_DIR");

		if (directory && *directory)
		{
			strcpy(path, directory);
			return TRUE;
		}
	}
#endif
	result = player_ui_get_path_to_local_player_profile_directory(0, path) != FALSE;

	return result;
}

static void delete_persistent_storage(
	void)
{
	char path[256];

#ifdef HALO_LINUX
	game_state_persistent_storage_generation++;
#endif
	if (game_state_get_persistent_storage_path(path))
		DeleteFileA(path);

	return;
}

static HANDLE game_state_open_persistent_storage(
	const char *directory)
{
	char path[256];
	byte zeroes[16*1024];
	HANDLE file;
	unsigned long bytes_written;
	boolean success = FALSE;

	if (directory || game_state_get_persistent_storage_path(path))
	{
		if (directory)
		{
			strcpy(path, directory);
		}
		else
		{
			game_state_get_persistent_storage_path(path);
		}
#ifdef HALO_LINUX
		strcat(path, game_state_persistent_storage_name());
		strcat(path, ".bin");
#else
		strcat(path, "savegame.bin");
#endif

		file = CreateFileA(path, GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0,
			NULL);
		if (file != INVALID_HANDLE_VALUE)
		{
			success = TRUE;
			if (GetFileSize(file, NULL) != GAME_STATE_FILE_SIZE)
			{
				memset(zeroes, 0, sizeof(zeroes));
				if (!WriteFile(file, zeroes, sizeof(zeroes), &bytes_written, NULL) ||
					bytes_written != sizeof(zeroes) ||
					SetFilePointer(file, GAME_STATE_FILE_SIZE, NULL, FILE_BEGIN) ==
						INVALID_SET_FILE_POINTER ||
					!SetEndOfFile(file))
				{
#ifdef HALO_LINUX
					/* (port) the release builds compile the assertions out:
					debug.txt is the only trace a failed save leaves */
					error(_error_silent, "couldn't resize persistent storage \"%s\" (#%d)", path,
						(int)GetLastError());
#endif
					match_vassert(
						"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
						491,
						FALSE,
						csprintf(temporary,
							"couldn't resize persistent storage \"%s\"", path));
					delete_persistent_storage();
					CloseHandle(file);
					success = FALSE;
				}
			}
		}
		else
		{
#ifdef HALO_LINUX
			error(_error_silent, "couldn't open or create persistent storage \"%s\" (#%d)", path,
				(int)GetLastError());
#endif
			match_vassert(
				"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
				498,
				FALSE,
				csprintf(temporary, "couldn't open or create persistent storage \"%s\"",
					path));
		}
	}

	return success ? file : INVALID_HANDLE_VALUE;
}

/* port: the strings of a header read from a file end in it (the file is
anyone's) */
static void game_state_header_terminate(
	void *header,
	long header_size)
{
	if (header_size == sizeof(struct game_state_header))
	{
		struct game_state_header *game_state_header = header;

		game_state_header->map_name[NUMBEROF(game_state_header->map_name) - 1] = 0;
		game_state_header->build_number[NUMBEROF(game_state_header->build_number) - 1] = 0;
	}
}

boolean game_state_read_header_from_persistent_storage(
	void *header,
	unsigned long *header_checksum,
	long header_size,
	long buffer_size,
	boolean *corrupted)
{
	byte buffer[128*1024];
	HANDLE file;
	unsigned long checksum;
	unsigned long stored_checksum;
	unsigned long bytes_read;
	long remaining_size;
	long read_size;
	boolean result;
#ifdef HALO_LINUX
	/* (port) the last answer, while the save is the one it was given for:
	the campaign menu asks whenever it is built, and each answer read and
	checksummed the whole 16 MB save from the card (1.3-1.7 s frames in the
	menu). Only this program writes or deletes the save
	(game_state_persistent_storage_generation); a different profile's save
	is another path. */
	char cache_path[256];
	boolean have_path = game_state_get_persistent_storage_path(cache_path) && strlen(cache_path) < 200;

	/* (the file's name too: the campaign's save and the custom maps' share
	the directory) */
	if (have_path)
		strcat(cache_path, game_state_persistent_storage_name());

	if (have_path && persistent_header_cache.valid &&
		persistent_header_cache.generation == game_state_persistent_storage_generation &&
		persistent_header_cache.header_size == header_size &&
		persistent_header_cache.buffer_size == buffer_size &&
		header_size <= (long)sizeof(persistent_header_cache.header) &&
		!strcmp(persistent_header_cache.path, cache_path))
	{
		memcpy(header, persistent_header_cache.header, header_size);
		if (corrupted)
			*corrupted = persistent_header_cache.corrupted;
		if (!persistent_header_cache.result)
			error(_error_silent, "checksum failed on persistent storage");
		return persistent_header_cache.result;
	}
#endif

	file = game_state_open_persistent_storage(NULL);
	result = FALSE;
	if (corrupted)
		*corrupted = FALSE;

	if (file != INVALID_HANDLE_VALUE)
	{
		if (SetFilePointer(file, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
			!ReadFile(file, header, header_size, &bytes_read, NULL) ||
			bytes_read != header_size)
		{
			game_state_header_terminate(header, header_size);
			match_vassert(
				"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
				298,
				FALSE,
				csprintf(temporary,
					"couldn't read header from persistent storage (#%d)",
					GetLastError()));
			delete_persistent_storage();
		}
		else
		{
#ifdef HALO_LINUX
			boolean kept_result, kept_corrupted;
			byte stored_header[PERSISTENT_CHECK_HEADER_MAXIMUM];
			boolean have_stored_header = header_size <= (long)sizeof(stored_header);

			if (have_stored_header)
				memcpy(stored_header, header, header_size);
			if (have_stored_header &&
				persistent_check_read(stored_header, header_size, buffer_size, &kept_result, &kept_corrupted))
			{
				/* (the header as the read below leaves it: its checksum
				field zero) */
				*header_checksum = 0;
				result = kept_result;
				if (corrupted)
					*corrupted = kept_corrupted;
				if (!result)
					error(_error_silent, "checksum failed on persistent storage");
				if (have_path)
				{
					memcpy(persistent_header_cache.header, header, header_size);
					strcpy(persistent_header_cache.path, cache_path);
					persistent_header_cache.header_size = header_size;
					persistent_header_cache.buffer_size = buffer_size;
					persistent_header_cache.result = result;
					persistent_header_cache.corrupted = kept_corrupted;
					persistent_header_cache.generation = game_state_persistent_storage_generation;
					persistent_header_cache.valid = TRUE;
				}
				CloseHandle(file);
				return result;
			}
#endif
			game_state_header_terminate(header, header_size);
			stored_checksum = *header_checksum;

			crc_new(&checksum);
			*header_checksum = 0;
			crc_checksum_buffer(&checksum, header, header_size);

			remaining_size = buffer_size-header_size;
			while (remaining_size>0)
			{
				read_size = MIN(sizeof(buffer), remaining_size);
				if (ReadFile(file, buffer, read_size, &bytes_read, NULL) &&
					bytes_read == read_size)
				{
					crc_checksum_buffer(&checksum, buffer, read_size);
				}
				sound_idle();
				remaining_size -= read_size;
			}

			if (checksum == stored_checksum)
			{
				result = TRUE;
			}
			else
			{
				if (corrupted && stored_checksum)
					*corrupted = TRUE;
				error(_error_silent, "checksum failed on persistent storage");
			}
#ifdef HALO_LINUX
			/* (an answer read through to the end: remembered) */
			if (have_path && header_size <= (long)sizeof(persistent_header_cache.header))
			{
				memcpy(persistent_header_cache.header, header, header_size);
				strcpy(persistent_header_cache.path, cache_path);
				persistent_header_cache.header_size = header_size;
				persistent_header_cache.buffer_size = buffer_size;
				persistent_header_cache.result = result;
				persistent_header_cache.corrupted = !result && stored_checksum;
				persistent_header_cache.generation = game_state_persistent_storage_generation;
				persistent_header_cache.valid = TRUE;
			}
			if (have_stored_header)
				persistent_check_write(stored_header, header_size, buffer_size, result, !result && stored_checksum);
#endif
		}
		CloseHandle(file);
	}

	return result;
}

void game_state_write_to_persistent_storage(
	void *buffer,
	unsigned long *header_checksum,
	long header_size,
	long buffer_size)
{
	byte saved_header[2048];
	HANDLE file;
	unsigned long checksum;
	unsigned long bytes_written;
#ifdef HALO_LINUX
	boolean written_whole = FALSE;

	game_state_persistent_storage_generation++;
#endif
	file = game_state_open_persistent_storage(NULL);
	if (file != INVALID_HANDLE_VALUE)
	{
		*header_checksum = 0;

		crc_new(&checksum);
		crc_checksum_buffer(&checksum, buffer, GAME_STATE_SIZE);
		*header_checksum = checksum;

		match_assert(
			"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
			333,
			header_size<sizeof(saved_header));

		memcpy(saved_header, buffer, header_size);
		memset(buffer, 0, header_size);

		if (SetFilePointer(file, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
			!WriteFile(file, buffer, buffer_size, &bytes_written, NULL) ||
			bytes_written != buffer_size ||
			SetFilePointer(file, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
			!WriteFile(file, saved_header, header_size, &bytes_written, NULL) ||
			bytes_written != header_size)
		{
#ifdef HALO_LINUX
			error(_error_silent, "failed to write to persistent storage (#%d)", (int)GetLastError());
#endif
			match_vassert(
				"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
				351,
				FALSE,
				csprintf(temporary, "failed to write to persistent storage (#%d)",
					GetLastError()));
			delete_persistent_storage();
		}
#ifdef HALO_LINUX
		else
		{
			/* (port) so a device's debug.txt shows that Save and Quit
			wrote the campaign save */
			error(_error_silent, "saved the last checkpoint to persistent storage");
			written_whole = TRUE;
		}
#endif

		memcpy(buffer, saved_header, header_size);
		CloseHandle(file);
#ifdef HALO_LINUX
		/* (the save just written is whole, its checksum the one computed
		above: the answer the menu will ask for, kept) */
		if (written_whole)
			persistent_check_write(saved_header, header_size, buffer_size, TRUE, FALSE);
#endif
	}

	return;
}

void game_state_read_from_persistent_storage(
	void *buffer,
	long buffer_size)
{
	HANDLE file;
	unsigned long bytes_read;

	file = game_state_open_persistent_storage(NULL);
	if (file != INVALID_HANDLE_VALUE)
	{
		/* port: read beside the game state, and taken once checked (the C
		heap's, else a block of its own) */
#ifdef HALO_LINUX
		boolean own_block = FALSE;
		void *image = buffer_size == xbox_game_state_globals.buffer_size ? game_state_image_alloc(&own_block) :
			malloc(buffer_size);
#else
		void *image = malloc(buffer_size);
#endif

		if (!image ||
			SetFilePointer(file, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
			!ReadFile(file, image, buffer_size, &bytes_read, NULL) ||
			bytes_read != buffer_size ||
			!game_state_image_accept(image, buffer_size))
		{
			match_vassert(
				"c:\\halo\\SOURCE\\saved games\\game_state_xbox.c",
				383,
				FALSE,
				csprintf(temporary, "failed to read from persistent storage (#%d)",
					GetLastError()));
			delete_persistent_storage();
		}
		(void)buffer;
#ifdef HALO_LINUX
		game_state_image_free(image, own_block);
#else
		free(image);
#endif
		CloseHandle(file);
	}

	return;
}

void game_state_create_persistent_storage(
	const char *path)
{
	HANDLE handle;

	handle = game_state_open_persistent_storage(path);
	if (handle != INVALID_HANDLE_VALUE)
		CloseHandle(handle);

	return;
}

#ifdef HALO_LINUX
/* (port) Loading the persistent save at a map's start. The Xbox read its
header and the whole file to check the checksum, and if the header named
this map, read the whole file again into the game state: 32 MB from the
memory card on the native builds, for every new map while a save exists,
even one for another level (the header is checked only after the
checksum).

game_state_peek_persistent_storage_header reads the header alone, so a
save that cannot be loaded is not read through; game_state_read_persistent
_storage_staged reads the file once, into the checkpoint copy (above),
checks the checksum as the Xbox did (the header's checksum field taken as
zero, then everything), and game_state_load_staged_persistent_storage
copies it into the game state: the same bytes, one read. The checkpoint
copy is the last checkpoint of the map being left, which no revert can
use once a new map is loading (game_state_initialize_for_new_map marks it
invalid); the game state's save right after the load makes a new one. */
/* (port) any bytes of the campaign save, at an offset */
boolean game_state_peek_persistent_storage(
	long offset,
	void *bytes,
	long size)
{
	HANDLE file = game_state_open_persistent_storage(NULL);
	unsigned long bytes_read = 0;
	boolean result = FALSE;

	if (file != INVALID_HANDLE_VALUE)
	{
		result = SetFilePointer(file, offset, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
			ReadFile(file, bytes, size, &bytes_read, NULL) &&
			bytes_read == (unsigned long)size;
		CloseHandle(file);
	}
	return result;
}

boolean game_state_peek_persistent_storage_header(
	void *header,
	long header_size)
{
	HANDLE file = game_state_open_persistent_storage(NULL);
	unsigned long bytes_read;
	boolean result = FALSE;

	if (file != INVALID_HANDLE_VALUE)
	{
		if (SetFilePointer(file, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER ||
			!ReadFile(file, header, header_size, &bytes_read, NULL) ||
			bytes_read != (unsigned long)header_size)
		{
			/* (as the full read does when the header cannot be read) */
			error(_error_silent, "couldn't read header from persistent storage (#%d)", (int)GetLastError());
			delete_persistent_storage();
		}
		else
		{
			result = TRUE;
		}
		CloseHandle(file);
	}
	return result;
}

/* 1: read and checked beside the game state; 0: unreadable or the checksum
failed; -1: no memory to read it into (the caller reads as the Xbox did) */
/* (the staged read's image, until game_state_load_staged_persistent_storage
takes it) */
static void *game_state_staged_image;
static boolean game_state_staged_own_block;

int game_state_read_persistent_storage_staged(
	long header_size,
	long checksum_offset,
	long buffer_size)
{
	byte saved_header[2048];
	unsigned long stored_checksum;
	unsigned long checksum;
	unsigned long bytes_read;
	HANDLE file;
	int result = 0;
	byte *image;

	if (!game_state_writer_ready() || buffer_size > xbox_game_state_globals.buffer_size ||
		header_size > (long)sizeof(saved_header))
	{
		return -1;
	}
	/* (the copy's last write is done; the copy is the map left's, which no
	revert can use now) */
	game_state_writer_wait();
	game_state_writer.snapshot_valid = FALSE;
	/* (read beside the game state: the C heap, else a block of its own;
	none - the caller reads as the Xbox did) */
	if (game_state_staged_image)
		game_state_image_free(game_state_staged_image, game_state_staged_own_block);
	game_state_staged_image = game_state_image_alloc(&game_state_staged_own_block);
	image = game_state_staged_image;
	if (!image)
		return -1;
	file = game_state_open_persistent_storage(NULL);
	if (file == INVALID_HANDLE_VALUE)
	{
		game_state_image_free(game_state_staged_image, game_state_staged_own_block);
		game_state_staged_image = NULL;
		return 0;
	}
	if (SetFilePointer(file, 0, NULL, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
		ReadFile(file, image, buffer_size, &bytes_read, NULL) &&
		bytes_read == (unsigned long)buffer_size)
	{
		memcpy(saved_header, image, header_size);
		memcpy(&stored_checksum, saved_header + checksum_offset, sizeof(stored_checksum));
		memset(saved_header + checksum_offset, 0, sizeof(stored_checksum));
		crc_new(&checksum);
		crc_checksum_buffer(&checksum, saved_header, header_size);
		crc_checksum_buffer(&checksum, image + header_size, buffer_size - header_size);
		if (checksum != stored_checksum)
			error(_error_silent, "checksum failed on persistent storage");
		/* port (from OpenCE, MrBruh's "Third hardening round"): and an image
		of this build's game state (game_state_image_valid), checked where
		it was read: a crafted or damaged save is not loaded, and the level
		starts over */
		else if (buffer_size == xbox_game_state_globals.buffer_size &&
			game_state_image_valid(image, buffer_size))
			result = 1;
	}
	else
	{
		error(_error_silent, "failed to read from persistent storage (#%d)", (int)GetLastError());
	}
	CloseHandle(file);
	if (result != 1)
	{
		game_state_image_free(game_state_staged_image, game_state_staged_own_block);
		game_state_staged_image = NULL;
	}
	return result;
}

void game_state_load_staged_persistent_storage(
	void *buffer,
	long buffer_size)
{
	if (!game_state_staged_image)
		return;
#ifdef HALO_VITA
	memory_watch_prepare_write(buffer, buffer_size);
#endif
	memcpy(buffer, game_state_staged_image, buffer_size);
	game_state_image_free(game_state_staged_image, game_state_staged_own_block);
	game_state_staged_image = NULL;
}
#endif

/* ---------- private code */
