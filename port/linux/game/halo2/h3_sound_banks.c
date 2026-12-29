/*
H3_SOUND_BANKS.C

MCC's Halo 3 sound banks read in place (h3_sound_banks.h; the files are
described in docs/reading/mcc_halo3_sound_banks.md):

- each bank (sfx.fsb, and english.fsb for the dialogue) is FSB5 (fsb5.c
  reads it), its streams FMOD's Vorbis: a stream is its packets one after
  another, each a 16-bit size and the packet, and names its Vorbis setup
  header only by that header's CRC-32;
- the bank's .info list gives every stream, in the bank's order, a number,
  the number a sound tag's permutation names (the sound gestalt's
  permutation, 0x10);
- the setup headers are the player's halo3.dll's: FMOD keeps each one
  there as a table entry, a base header and a short run of bytes put over
  it at an offset. The table is found by the CRCs the banks name, and every
  header made from it must have its CRC, so another MCC build's DLL is read
  as well or refused, never guessed;
- a stream decoded is its packets given to stb_vorbis (the game's one,
  content_vorbis.c) as a standard Ogg Vorbis stream: an identification
  header (the stream's channels and rate, blocks of 256 and 2048 samples,
  as FMOD's encoder writes them), an empty comment header and the setup
  header, then the packets in pages; the last page's position is the
  stream's sample count, so the last block is cut there.

Nothing of the DLL or the banks is kept on disk or anywhere else: the
banks' tables and the setup headers made from the DLL are held in memory
for the run.

A few streams are more than stereo: four mono layers (the quad ambiences
and some cinematic music, weapon tails) or 5.1 (cinematics' foley and
lines, some levels' beds). Each is one Vorbis stream of all its channels,
named by the mono setup header; they are decoded whole and given out mixed
to stereo (stream_downmix), as the voices here play mono or stereo.

A Workshop level's item may ship banks of its own: its
halo3\fmod\pc\sfx.<name>.fsb, each with its .fsb.info. h3_sound_banks_item
opens them beside MCC's while the level is loaded. Their streams name the
same setup headers, made from MCC's halo3.dll (never a DLL an item ships),
and numbers of their own; they are looked up before MCC's.
*/

#include "cseries.h"
#include "h3_sound_banks.h"
#include "fsb5.h"
#include "../../../third_party/zlib/zlib_prefixed.h"

#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the game's one stb_vorbis is content_vorbis.c's: its functions only here) */
#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"

/* (the install's files are the host's: the C library's fopen, not the
game's path-translating one) */
#undef fopen
/* (the C library's heap: the tables are large; a sample buffer given out
is freed by h2_heap_free, which takes either) */
#undef malloc
#undef free
#undef realloc
#undef calloc

void platform_log(char const *format, ...);
void platform_translate_path(const char *xbox_path, char *host_path, unsigned long host_path_size);
int halo2_files_mcc_install(char *path, unsigned long size);
/* (posix_files.c and the Windows platform's) */
void *posix_directory_open(const char *path);
int posix_directory_next(void *directory, char *name, unsigned long name_size);
void posix_directory_close(void *directory);
int posix_find_entry_case_insensitive(const char *directory, const char *name, char *result, unsigned long result_size);

/* ---------- constants */

enum
{
	/* MCC's two (sfx, english), then a Workshop item's own */
	STOCK_BANKS = 2,
	ITEM_BANKS = 8,
	BANKS = STOCK_BANKS + ITEM_BANKS,
	ITEM_BANK_NAME_SIZE = 96,
	BANK_PATH_SIZE = 768,
	SETUPS = 16,
	/* a .info record: the stream's number at 0, its 16-bit PCM bytes at 4, its source file's name at 0x18 */
	INFO_RECORD = 0x118,
	/* the DLL's table entry: base header and run, see the file's comment */
	SETUP_ENTRY = 0x20,
	SETUP_MAXIMUM_BYTES = 0x10000,
	DLL_MAXIMUM_BYTES = 256 << 20,
	/* an Ogg page: its header, at most 255 lacing values */
	OGG_HEADER = 27,
	OGG_SEGMENTS = 255,
	OGG_PAGE_BODY = 0xFF00,
	/* the most samples a stream is decoded to (a channel): ten minutes at 48 kHz */
	MAXIMUM_FRAMES = 48000 * 600,
};

static char const *const bank_names[STOCK_BANKS] = { "sfx", "english" };

/* ---------- structures */

struct bank_number
{
	uint32_t number;
	uint32_t stream;
	unsigned char bank;
};

struct setup
{
	uint32_t crc;
	unsigned char *bytes;   /* (NULL: not in the DLL) */
	uint32_t size;
	boolean tried;          /* (looked for in the DLL) */
};

struct bank
{
	FILE *file;
	struct fsb5 fsb;
	boolean open;
};

/* a bank's streams by number: MCC's banks' together, a Workshop item's banks' together */
struct numbers
{
	struct bank_number *list;
	long count;
};

static struct
{
	pthread_mutex_t lock;
	boolean lock_made;
	boolean tried, ready;
	char maps[BANK_PATH_SIZE];
	char install[BANK_PATH_SIZE];
	char why[160];
	struct bank banks[BANKS];
	struct numbers stock, item;
	/* (a Workshop level's item: its folder as the game names it, its banks' names) */
	char item_folder[BANK_PATH_SIZE];
	char item_names[ITEM_BANKS][ITEM_BANK_NAME_SIZE];
	long item_banks;
	struct setup setups[SETUPS];
	long setup_count, setups_made;
	uint32_t ogg_crc[256];
} banks;

/* ---------- private code: files */

static uint32_t le32(unsigned char const *p)
{
	return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static uint64_t le64(unsigned char const *p)
{
	return (uint64_t)le32(p) | (uint64_t)le32(p + 4) << 32;
}

static boolean file_exists(char const *path)
{
	FILE *file = fopen(path, "rb");

	if (file)
		fclose(file);
	return file != NULL;
}

/* a whole file read (at most limit bytes): its bytes (malloc'd), NULL if it cannot be */
static unsigned char *file_read_all(char const *path, unsigned long limit, unsigned long *size)
{
	FILE *file = fopen(path, "rb");
	unsigned char *bytes = NULL;
	long length;

	*size = 0;
	if (!file)
		return NULL;
	if (fseek(file, 0, SEEK_END) == 0 && (length = ftell(file)) > 0 && (unsigned long)length <= limit &&
		fseek(file, 0, SEEK_SET) == 0 && (bytes = malloc((size_t)length)) != NULL)
	{
		if (fread(bytes, 1, (size_t)length, file) == (size_t)length)
			*size = (unsigned long)length;
		else
		{
			free(bytes);
			bytes = NULL;
		}
	}
	fclose(file);
	return bytes;
}

static int bank_read(void *context, uint64_t offset, uint32_t size, void *buffer)
{
	FILE *file = (FILE *)context;

	/* (the banks are under 2 GB: a long seek; a larger one is refused as it opens) */
	return offset <= 0x7FFFFFFFull && fseek(file, (long)offset, SEEK_SET) == 0 && fread(buffer, 1, size, file) == size;
}

/* the install's halo3 folder (holding halo3.dll and fmod\pc) of a folder
given: the folder itself or its halo3 folder; FALSE if neither */
static boolean install_from(char const *folder, char *out, unsigned long out_size)
{
	char path[BANK_PATH_SIZE + 64];
	size_t length = strlen(folder);
	char const *slash = length && (folder[length - 1] == '/' || folder[length - 1] == '\\') ? "" : "/";
	int k;

	if (!length || length >= BANK_PATH_SIZE)
		return FALSE;
	for (k = 0; k < 2; k++)
	{
		char const *below = k ? "halo3/" : "";

		snprintf(path, sizeof(path), "%s%s%shalo3.dll", folder, slash, below);
		if (!file_exists(path))
			continue;
		snprintf(path, sizeof(path), "%s%s%sfmod/pc/sfx.fsb", folder, slash, below);
		if (!file_exists(path))
			continue;
		return snprintf(out, out_size, "%s%s%s", folder, slash, below) < (int)out_size;
	}
	return FALSE;
}

/* where the install is: the setting, the maps' own folder's parent, MCC's in a Steam library */
static boolean install_find(char const *maps_directory)
{
	char const *setting = getenv("HALO_H3_MCC_FOLDER");
	char host[BANK_PATH_SIZE], parent[BANK_PATH_SIZE + 8];

	if (setting && setting[0])
	{
		if (install_from(setting, banks.install, sizeof(banks.install)))
			return TRUE;
		snprintf(banks.why, sizeof(banks.why), "halo3.mcc_folder (%.80s) has no halo3.dll and fmod\\pc\\sfx.fsb", setting);
		return FALSE;
	}
	host[0] = 0;
	platform_translate_path(maps_directory, host, sizeof(host));
	if (host[0])
	{
		size_t length = strlen(host);
		char const *slash = host[length - 1] == '/' || host[length - 1] == '\\' ? "" : "/";

		/* (through the folder as given, so a link to MCC's maps folder leads to its install) */
		snprintf(parent, sizeof(parent), "%s%s..", host, slash);
		if (install_from(parent, banks.install, sizeof(banks.install)))
			return TRUE;
	}
	if (halo2_files_mcc_install(host, sizeof(host)) && install_from(host, banks.install, sizeof(banks.install)))
		return TRUE;
	snprintf(banks.why, sizeof(banks.why), "no MCC install with halo3.dll and fmod\\pc beside the maps (set halo3.mcc_folder)");
	return FALSE;
}

/* ---------- private code: the banks and their lists */

static int number_compare(void const *a, void const *b)
{
	uint32_t x = ((struct bank_number const *)a)->number, y = ((struct bank_number const *)b)->number;

	return x < y ? -1 : x > y;
}

/* a bank (its .fsb and .fsb.info, path less ".fsb") opened into bank slot
index, its streams' numbers added to the list; FALSE and banks.why if not */
static boolean bank_open(int index, char const *path_stem, char const *label, struct numbers *numbers)
{
	struct bank *b = &banks.banks[index];
	char path[BANK_PATH_SIZE + 2 * ITEM_BANK_NAME_SIZE], error[160];
	unsigned char *info;
	unsigned long info_size = 0, k;
	long file_bytes;
	struct bank_number *grown;

	snprintf(path, sizeof(path), "%s.fsb", path_stem);
	b->file = fopen(path, "rb");
	if (!b->file || fseek(b->file, 0, SEEK_END) != 0 || (file_bytes = ftell(b->file)) <= 0)
	{
		snprintf(banks.why, sizeof(banks.why), "%s.fsb cannot be read", label);
		return FALSE;
	}
	if (!fsb5_open(bank_read, b->file, (uint64_t)file_bytes, 0, &b->fsb, error, sizeof(error)))
	{
		snprintf(banks.why, sizeof(banks.why), "%s.fsb: %s", label, error);
		return FALSE;
	}
	b->open = TRUE;
	if (b->fsb.format != _fsb5_format_vorbis)
	{
		snprintf(banks.why, sizeof(banks.why), "%s.fsb is not Vorbis (format %d)", label, (int)b->fsb.format);
		return FALSE;
	}
	snprintf(path, sizeof(path), "%s.fsb.info", path_stem);
	info = file_read_all(path, 64UL << 20, &info_size);
	if (!info || info_size % INFO_RECORD || info_size / INFO_RECORD != b->fsb.stream_count)
	{
		free(info);
		snprintf(banks.why, sizeof(banks.why), "%s.fsb.info is missing or does not list the bank's %lu streams", label,
			(unsigned long)b->fsb.stream_count);
		return FALSE;
	}
	grown = realloc(numbers->list, sizeof(*numbers->list) * (size_t)(numbers->count + (long)b->fsb.stream_count));
	if (!grown)
	{
		free(info);
		snprintf(banks.why, sizeof(banks.why), "no memory for the banks' lists");
		return FALSE;
	}
	numbers->list = grown;
	for (k = 0; k < b->fsb.stream_count; k++)
	{
		struct bank_number *n = &numbers->list[numbers->count++];

		n->number = le32(info + INFO_RECORD * k);
		n->stream = (uint32_t)k;
		n->bank = (unsigned char)index;
	}
	free(info);
	return TRUE;
}

static void bank_close(int index)
{
	if (banks.banks[index].open)
		fsb5_close(&banks.banks[index].fsb);
	if (banks.banks[index].file)
		fclose(banks.banks[index].file);
	memset(&banks.banks[index], 0, sizeof(banks.banks[index]));
}

static struct bank_number const *numbers_find(struct numbers const *numbers, uint32_t number)
{
	struct bank_number key;

	key.number = number;
	return numbers->list ? bsearch(&key, numbers->list, (size_t)numbers->count, sizeof(*numbers->list), number_compare) : NULL;
}

/* a stream by number: the Workshop item's banks' first (their numbers
are their own: none of MCC's, in the items checked), then MCC's */
static struct bank_number const *number_find(uint32_t number)
{
	struct bank_number const *n = numbers_find(&banks.item, number);

	return n ? n : numbers_find(&banks.stock, number);
}

/* ---------- private code: the setup headers from the DLL */

struct image
{
	unsigned char const *bytes;
	unsigned long size;
	uint64_t base;
	unsigned char const *sections;
	int section_count;
};

static boolean image_read(struct image *image, unsigned char const *bytes, unsigned long size)
{
	unsigned long pe, optional;

	memset(image, 0, sizeof(*image));
	if (size < 0x40 || bytes[0] != 'M' || bytes[1] != 'Z')
		return FALSE;
	pe = le32(bytes + 0x3C);
	if (pe > size - 24 || memcmp(bytes + pe, "PE\0\0", 4))
		return FALSE;
	optional = pe + 24;
	/* (a 64-bit image only: MCC's) */
	if (optional + 32 > size || bytes[optional] != 0x0B || bytes[optional + 1] != 0x02)
		return FALSE;
	image->bytes = bytes;
	image->size = size;
	image->base = le64(bytes + optional + 24);
	image->section_count = bytes[pe + 6] | bytes[pe + 7] << 8;
	image->sections = bytes + optional + (bytes[pe + 20] | bytes[pe + 21] << 8);
	if ((unsigned long)(image->sections - bytes) + 40UL * (unsigned long)image->section_count > size)
		return FALSE;
	return TRUE;
}

/* the file's bytes at an address of the image (count of them): NULL if they are not all in one section's file data */
static unsigned char const *image_at(struct image const *image, uint64_t address, unsigned long count)
{
	int k;

	if (address < image->base)
		return NULL;
	address -= image->base;
	for (k = 0; k < image->section_count; k++)
	{
		unsigned char const *s = image->sections + 40 * k;
		uint64_t start = le32(s + 12), raw_size = le32(s + 16), raw = le32(s + 20);

		if (address >= start && address + count <= start + raw_size && raw + (address - start) + count <= image->size)
			return image->bytes + raw + (address - start);
	}
	return NULL;
}

/* the setup header of a CRC made from the DLL's table: malloc'd, NULL if none there has that CRC */
static unsigned char *setup_make(struct image const *image, uint32_t crc, uint32_t *size)
{
	unsigned long at;

	/* (an entry: the run's address, the header's size, the CRC, the base's address, the run's offset and length) */
	for (at = 0; at + SETUP_ENTRY <= image->size; at += 8)
	{
		unsigned char const *e = image->bytes + at;
		unsigned char const *run, *base;
		uint32_t total, offset, count;
		unsigned char *header;

		if (le32(e + 0xC) != crc)
			continue;
		total = le32(e + 8);
		offset = le32(e + 0x18);
		count = le32(e + 0x1C);
		if (total < 64 || total > SETUP_MAXIMUM_BYTES || offset > total || count > total - offset ||
			!(base = image_at(image, le64(e + 0x10), total)) || !(run = image_at(image, le64(e), count ? count : 1)) ||
			memcmp(base, "\x05vorbis", 7))
		{
			continue;
		}
		if (!(header = malloc(total)))
			return NULL;
		memcpy(header, base, total);
		memcpy(header + offset, run, count);
		if ((uint32_t)crc32(0L, header, (uInt)total) == crc)
		{
			*size = total;
			return header;
		}
		free(header);
	}
	return NULL;
}

/* the setup headers the open banks name made from the DLL, those not
looked for before (a Workshop item's banks may name more): FALSE and
banks.why when none of them all is there */
static boolean setups_make(void)
{
	char path[BANK_PATH_SIZE + 16];
	unsigned long size = 0, made = 0;
	unsigned char *dll;
	struct image image;
	int b;
	long k, asked = 0;

	/* (the CRCs the banks name; an unopened bank's stream count is 0) */
	for (b = 0; b < BANKS; b++)
	{
		for (k = 0; k < (long)banks.banks[b].fsb.stream_count; k++)
		{
			uint32_t crc = banks.banks[b].fsb.streams[k].vorbis_setup_crc;
			long s;

			for (s = 0; s < banks.setup_count && banks.setups[s].crc != crc; s++)
				;
			if (s == banks.setup_count && banks.setup_count < SETUPS)
				banks.setups[banks.setup_count++].crc = crc;
		}
	}
	for (k = 0; k < banks.setup_count; k++)
		asked += !banks.setups[k].tried;
	if (!asked)
		return banks.setups_made > 0;
	snprintf(path, sizeof(path), "%shalo3.dll", banks.install);
	dll = file_read_all(path, DLL_MAXIMUM_BYTES, &size);
	if (!dll || !image_read(&image, dll, size))
	{
		free(dll);
		snprintf(banks.why, sizeof(banks.why), "halo3.dll cannot be read as MCC's 64-bit DLL");
		return FALSE;
	}
	for (k = 0; k < banks.setup_count; k++)
	{
		if (!banks.setups[k].tried)
		{
			banks.setups[k].tried = TRUE;
			banks.setups[k].bytes = setup_make(&image, banks.setups[k].crc, &banks.setups[k].size);
			made += banks.setups[k].bytes != NULL;
		}
	}
	free(dll);
	banks.setups_made += (long)made;
	if (!banks.setups_made)
	{
		snprintf(banks.why, sizeof(banks.why), "halo3.dll holds none of the banks' %ld Vorbis setup headers (another MCC build?)",
			banks.setup_count);
		return FALSE;
	}
	return TRUE;
}

static struct setup const *setup_of(uint32_t crc)
{
	long k;

	for (k = 0; k < banks.setup_count; k++)
	{
		if (banks.setups[k].crc == crc)
			return banks.setups[k].bytes ? &banks.setups[k] : NULL;
	}
	return NULL;
}

/* a stream's channels as one Vorbis stream: its layers' (a layered stream
is one Vorbis stream of its layers' channels together - the quad
ambiences' four mono layers decode as four channels, front left, front
right, back left, back right) */
static int stream_vorbis_channels(struct fsb5_stream const *s)
{
	return (int)s->channels * (s->vorbis_layers > 1 ? (int)s->vorbis_layers : 1);
}

/* the channels a stream is given out with: its own when mono or stereo,
else stereo (stream_downmix) */
static int stream_out_channels(struct fsb5_stream const *s)
{
	return stream_vorbis_channels(s) <= 2 ? stream_vorbis_channels(s) : 2;
}

/* whether a stream can be decoded here: mono, stereo, quad (four layers)
or 5.1 - the banks hold no other -, its setup header made */
static boolean stream_decodable(struct fsb5_stream const *s)
{
	int channels = stream_vorbis_channels(s);

	return (channels == 1 || channels == 2 || channels == 4 || channels == 6) && setup_of(s->vorbis_setup_crc) && s->samples &&
		s->samples <= MAXIMUM_FRAMES && s->vorbis_layers <= 4;
}

/* a quad or 5.1 stream's samples (frames of `channels`, in Vorbis's order:
quad's front left, front right, back left, back right; 5.1's front left,
centre, front right, back left, back right, LFE) mixed to stereo in place: each back channel at
-3 dB to its side, 5.1's centre at -3 dB to both, its LFE left out - the
usual downmix (ITU-R BS.775), a stand-in: how MCC's own mixer folds these
for stereo is not measured. The voices here play mono or stereo; the 360's
maps' multichannel sounds play their first channel or pair */
static void stream_downmix(short *pcm, unsigned long frames, int channels)
{
	unsigned long n;

	for (n = 0; n < frames; n++)
	{
		short const *in = pcm + n * (unsigned long)channels;
		float left, right;
		long l, r;

		if (channels == 6)
		{
			left = in[0] + 0.7071f * (in[1] + in[3]);
			right = in[2] + 0.7071f * (in[1] + in[4]);
		}
		else
		{
			left = in[0] + 0.7071f * in[2];
			right = in[1] + 0.7071f * in[3];
		}
		l = (long)(left < 0.0f ? left - 0.5f : left + 0.5f);
		r = (long)(right < 0.0f ? right - 0.5f : right + 0.5f);
		pcm[2 * n] = (short)(l > 32767 ? 32767 : l < -32768 ? -32768 : l);
		pcm[2 * n + 1] = (short)(r > 32767 ? 32767 : r < -32768 ? -32768 : r);
	}
}

/* the Workshop item's banks closed, their numbers forgotten */
static void item_free(void)
{
	long k;

	for (k = 0; k < ITEM_BANKS; k++)
		bank_close(STOCK_BANKS + (int)k);
	free(banks.item.list);
	memset(&banks.item, 0, sizeof(banks.item));
	memset(banks.item_names, 0, sizeof(banks.item_names));
	banks.item_folder[0] = 0;
	banks.item_banks = 0;
}

static void banks_free(void)
{
	int b;
	long k;

	item_free();
	for (b = 0; b < STOCK_BANKS; b++)
		bank_close(b);
	for (k = 0; k < banks.setup_count; k++)
		free(banks.setups[k].bytes);
	memset(banks.setups, 0, sizeof(banks.setups));
	banks.setup_count = banks.setups_made = 0;
	free(banks.stock.list);
	memset(&banks.stock, 0, sizeof(banks.stock));
	banks.ready = FALSE;
}

/* ---------- private code: a stream made an Ogg Vorbis stream */

struct ogg
{
	unsigned char *bytes;
	unsigned long used, capacity;
	uint32_t sequence;
};

static void ogg_page(struct ogg *o, unsigned char const *const *packets, unsigned long const *sizes, int count, uint64_t granule,
	unsigned char flags)
{
	unsigned char *page = o->bytes + o->used;
	unsigned long body = 0, n;
	int k, segments = 0;
	uint32_t crc = 0;

	memcpy(page, "OggS", 4);
	page[4] = 0;
	page[5] = flags;
	for (k = 0; k < 8; k++)
		page[6 + k] = (unsigned char)(granule >> (8 * k));
	/* (the stream's serial: any, the same on every page) */
	memcpy(page + 14, "h3fb", 4);
	for (k = 0; k < 4; k++)
		page[18 + k] = (unsigned char)(o->sequence >> (8 * k));
	memset(page + 22, 0, 4);
	for (k = 0; k < count; k++)
	{
		unsigned long left = sizes[k];

		while (left >= 255)
		{
			page[OGG_HEADER + segments++] = 255;
			left -= 255;
		}
		page[OGG_HEADER + segments++] = (unsigned char)left;
	}
	page[26] = (unsigned char)segments;
	for (k = 0; k < count; k++)
	{
		memcpy(page + OGG_HEADER + segments + body, packets[k], sizes[k]);
		body += sizes[k];
	}
	n = OGG_HEADER + (unsigned long)segments + body;
	for (k = 0; k < (int)n; k++)
		crc = (crc << 8) ^ banks.ogg_crc[((crc >> 24) ^ page[k]) & 0xFF];
	for (k = 0; k < 4; k++)
		page[22 + k] = (unsigned char)(crc >> (8 * k));
	o->used += n;
	o->sequence++;
}

static unsigned long segments_of(unsigned long size)
{
	return size / 255 + 1;
}

/* the stream (its bytes in the bank) as Ogg: FALSE if its packets are not whole */
static boolean ogg_make(struct fsb5_stream const *stream, unsigned char const *data, struct setup const *setup, struct ogg *o)
{
	unsigned char ident[30], comment[16];
	unsigned char const *packets[OGG_SEGMENTS];
	unsigned long sizes[OGG_SEGMENTS], at = 0, packet_count = 0, page_segments = 0, page_body = 0;
	int k, in_page = 0;

	/* (pass 1: the packets whole, and how many) */
	while (at + 2 <= stream->bytes)
	{
		unsigned long size = (unsigned long)(data[at] | data[at + 1] << 8);

		if (!size)
			break;
		if (size > stream->bytes - at - 2 || segments_of(size) > OGG_SEGMENTS)
			return FALSE;
		at += 2 + size;
		packet_count++;
	}
	if (!packet_count)
		return FALSE;
	o->capacity = stream->bytes + setup->size + 256 + (packet_count + 4) * (OGG_HEADER + OGG_SEGMENTS);
	o->used = 0;
	o->sequence = 0;
	if (!(o->bytes = malloc(o->capacity)))
		return FALSE;
	/* the identification header: version 0, channels, rate, no bitrates, blocks of 2^8 and 2^11, framing */
	memset(ident, 0, sizeof(ident));
	memcpy(ident, "\x01vorbis", 7);
	ident[11] = (unsigned char)stream_vorbis_channels(stream);
	for (k = 0; k < 4; k++)
		ident[12 + k] = (unsigned char)(stream->rate >> (8 * k));
	ident[28] = (11 << 4) | 8;
	ident[29] = 1;
	/* the comment header: no vendor, no comments, framing */
	memset(comment, 0, sizeof(comment));
	memcpy(comment, "\x03vorbis", 7);
	comment[15] = 1;
	packets[0] = ident;
	sizes[0] = sizeof(ident);
	ogg_page(o, packets, sizes, 1, 0, 2);
	packets[0] = comment;
	sizes[0] = sizeof(comment);
	packets[1] = setup->bytes;
	sizes[1] = setup->size;
	if (segments_of(sizes[0]) + segments_of(sizes[1]) > OGG_SEGMENTS)
		return FALSE;
	ogg_page(o, packets, sizes, 2, 0, 0);
	/* (pass 2: the packets in pages, each page's position unknown but the
	last's, a page of its own: the stream's sample count) */
	at = 0;
	while (packet_count)
	{
		unsigned long size = (unsigned long)(data[at] | data[at + 1] << 8);
		boolean last = packet_count == 1;

		if (in_page && (last || page_segments + segments_of(size) > OGG_SEGMENTS || page_body + size > OGG_PAGE_BODY))
		{
			ogg_page(o, packets, sizes, in_page, ~(uint64_t)0, 0);
			in_page = 0;
			page_segments = page_body = 0;
		}
		packets[in_page] = data + at + 2;
		sizes[in_page++] = size;
		page_segments += segments_of(size);
		page_body += size;
		at += 2 + size;
		packet_count--;
	}
	ogg_page(o, packets, sizes, in_page, stream->samples, 4);
	return TRUE;
}

/* ---------- public code */

boolean h3_sound_banks_open(char const *maps_directory, char *why, long why_size)
{
	int b;
	long k, decodable = 0;

	if (!banks.lock_made)
	{
		pthread_mutex_init(&banks.lock, NULL);
		banks.lock_made = TRUE;
		for (k = 0; k < 256; k++)
		{
			uint32_t c = (uint32_t)k << 24;
			int j;

			for (j = 0; j < 8; j++)
				c = c & 0x80000000u ? (c << 1) ^ 0x04C11DB7u : c << 1;
			banks.ogg_crc[k] = c;
		}
	}
	if (!maps_directory)
		maps_directory = "";
	pthread_mutex_lock(&banks.lock);
	if (banks.tried && !strcmp(banks.maps, maps_directory))
	{
		if (why && why_size > 0)
			snprintf(why, (size_t)why_size, "%s", banks.why);
		pthread_mutex_unlock(&banks.lock);
		return banks.ready;
	}
	banks_free();
	banks.tried = TRUE;
	snprintf(banks.maps, sizeof(banks.maps), "%s", maps_directory);
	banks.why[0] = 0;
	if (install_find(maps_directory))
	{
		boolean ok = TRUE;
		char path[BANK_PATH_SIZE + 64];

		/* (the dialogue's bank may be left out: the rest plays) */
		for (b = 0; b < STOCK_BANKS && ok; b++)
		{
			snprintf(path, sizeof(path), "%sfmod/pc/%s.fsb", banks.install, bank_names[b]);
			if (b && !file_exists(path))
				continue;
			snprintf(path, sizeof(path), "%sfmod/pc/%s", banks.install, bank_names[b]);
			ok = bank_open(b, path, bank_names[b], &banks.stock);
		}
		if (ok)
		{
			qsort(banks.stock.list, (size_t)banks.stock.count, sizeof(*banks.stock.list), number_compare);
			ok = setups_make();
		}
		if (ok)
		{
			for (b = 0; b < STOCK_BANKS; b++)
			{
				for (k = 0; k < (long)banks.banks[b].fsb.stream_count; k++)
					decodable += stream_decodable(&banks.banks[b].fsb.streams[k]);
			}
			banks.ready = TRUE;
			snprintf(banks.why, sizeof(banks.why), "open");
			platform_log("h3 sound banks: %s: %s.fsb %lu streams, %s.fsb %lu; %ld of %ld Vorbis setup headers from halo3.dll; "
				"%ld streams decodable", banks.install, bank_names[0], (unsigned long)banks.banks[0].fsb.stream_count, bank_names[1],
				(unsigned long)banks.banks[1].fsb.stream_count, banks.setups_made, banks.setup_count, decodable);
		}
	}
	if (!banks.ready)
	{
		char reason[sizeof(banks.why)];

		snprintf(reason, sizeof(reason), "%s", banks.why);
		banks_free();
		snprintf(banks.why, sizeof(banks.why), "%s", reason);
	}
	if (why && why_size > 0)
		snprintf(why, (size_t)why_size, "%s", banks.why);
	pthread_mutex_unlock(&banks.lock);
	return banks.ready;
}

/* a Workshop item's fmod\pc folder (its halo3\fmod\pc, else fmod\pc,
any case) below its host folder: FALSE if it has none */
static boolean item_fmod_folder(char const *host, char *out, unsigned long out_size)
{
	static char const *const paths[2][3] = { { "halo3", "fmod", "pc" }, { "fmod", "pc", NULL } };
	int k, part;

	for (k = 0; k < 2; k++)
	{
		char at[BANK_PATH_SIZE], found[256];

		snprintf(at, sizeof(at), "%s", host);
		for (part = 0; part < 3 && paths[k][part]; part++)
		{
			size_t length = strlen(at);

			if (!posix_find_entry_case_insensitive(at, paths[k][part], found, sizeof(found)) ||
				length + 1 + strlen(found) + 1 >= sizeof(at))
			{
				break;
			}
			snprintf(at + length, sizeof(at) - length, "%s%s", length && at[length - 1] != '/' ? "/" : "", found);
		}
		if (part == 3 || !paths[k][part])
			return snprintf(out, out_size, "%s/", at) < (int)out_size;
	}
	return FALSE;
}

static int name_compare(void const *a, void const *b)
{
	return strcmp((char const *)a, (char const *)b);
}

long h3_sound_banks_item(char const *item_folder)
{
	char host[BANK_PATH_SIZE], fmod[BANK_PATH_SIZE], name[256], path[BANK_PATH_SIZE + 2 * ITEM_BANK_NAME_SIZE];
	char names[ITEM_BANKS][ITEM_BANK_NAME_SIZE];
	long count = 0, k, streams = 0, decodable = 0, setups_before;
	void *directory;

	if (!item_folder)
		item_folder = "";
	if (!banks.lock_made)
		return 0;
	pthread_mutex_lock(&banks.lock);
	if (!strcmp(banks.item_folder, item_folder))
	{
		count = banks.item_banks;
		pthread_mutex_unlock(&banks.lock);
		return count;
	}
	item_free();
	snprintf(banks.item_folder, sizeof(banks.item_folder), "%s", item_folder);
	host[0] = 0;
	if (banks.ready && item_folder[0])
		platform_translate_path(item_folder, host, sizeof(host));
	/* (every .fsb of its fmod\pc with its .fsb.info beside it - sfx.<name>.fsb
	in the items seen -, in name order) */
	if (host[0] && item_fmod_folder(host, fmod, sizeof(fmod)) && (directory = posix_directory_open(fmod)) != NULL)
	{
		while (count < ITEM_BANKS && posix_directory_next(directory, name, sizeof(name)))
		{
			size_t length = strlen(name);

			if (length > 4 && length < ITEM_BANK_NAME_SIZE && (name[length - 4] == '.' && (name[length - 3] | 0x20) == 'f' &&
				(name[length - 2] | 0x20) == 's' && (name[length - 1] | 0x20) == 'b'))
			{
				snprintf(path, sizeof(path), "%s%s.info", fmod, name);
				if (file_exists(path))
					snprintf(names[count++], sizeof(names[0]), "%.*s", (int)(length - 4), name);
			}
		}
		posix_directory_close(directory);
		qsort(names, (size_t)count, sizeof(names[0]), name_compare);
	}
	setups_before = banks.setups_made;
	for (k = 0; k < count; k++)
	{
		int slot = STOCK_BANKS + (int)banks.item_banks;

		snprintf(path, sizeof(path), "%s%s", fmod, names[k]);
		if (!bank_open(slot, path, names[k], &banks.item))
		{
			platform_log("h3 sound banks: Workshop item %s: %s: not read", item_folder, banks.why);
			bank_close(slot);
			continue;
		}
		snprintf(banks.item_names[banks.item_banks++], sizeof(banks.item_names[0]), "%s", names[k]);
	}
	if (banks.item_banks)
	{
		qsort(banks.item.list, (size_t)banks.item.count, sizeof(*banks.item.list), number_compare);
		/* (the setup headers its banks name that MCC's don't) */
		setups_make();
		for (k = 0; k < banks.item_banks; k++)
		{
			struct fsb5 const *fsb = &banks.banks[STOCK_BANKS + k].fsb;
			unsigned long n;

			streams += (long)fsb->stream_count;
			for (n = 0; n < fsb->stream_count; n++)
				decodable += stream_decodable(&fsb->streams[n]);
		}
		platform_log("h3 sound banks: Workshop item %s: %ld banks of its own beside MCC's (%s%s%s), %ld streams, %ld decodable; "
			"%ld more Vorbis setup headers from halo3.dll", item_folder, banks.item_banks, banks.item_names[0],
			banks.item_banks > 1 ? ", " : "", banks.item_banks > 1 ? banks.item_names[1] : "", streams, decodable,
			banks.setups_made - setups_before);
	}
	count = banks.item_banks;
	pthread_mutex_unlock(&banks.lock);
	return count;
}

boolean h3_sound_banks_ready(void)
{
	return banks.ready;
}

boolean h3_sound_banks_listed(unsigned long number)
{
	return banks.ready && number_find((uint32_t)number) != NULL;
}

boolean h3_sound_banks_find(unsigned long number, unsigned long *frames, int *channels, long *rate, unsigned long *bytes)
{
	struct bank_number const *n;
	struct fsb5_stream const *s;

	if (!banks.ready || !(n = number_find((uint32_t)number)))
		return FALSE;
	s = &banks.banks[n->bank].fsb.streams[n->stream];
	if (!stream_decodable(s))
		return FALSE;
	if (frames)
		*frames = s->samples;
	if (channels)
		*channels = stream_out_channels(s);
	if (rate)
		*rate = (long)s->rate;
	if (bytes)
		*bytes = s->bytes;
	return TRUE;
}

boolean h3_sound_banks_decode(unsigned long number, short **pcm, unsigned long *frames)
{
	struct bank_number const *n;
	struct fsb5_stream stream;
	struct setup const *setup;
	struct ogg o;
	unsigned char *data = NULL;
	stb_vorbis *vorbis;
	stb_vorbis_info info;
	short *out = NULL;
	unsigned long made = 0;
	int error = 0, channels;
	boolean ok;

	*pcm = NULL;
	*frames = 0;
	memset(&o, 0, sizeof(o));
	if (!h3_sound_banks_find(number, NULL, NULL, NULL, NULL))
		return FALSE;
	/* (the bank's bytes read and the stream made Ogg under the lock, decoded without it) */
	pthread_mutex_lock(&banks.lock);
	ok = banks.ready && (n = number_find((uint32_t)number)) != NULL;
	if (ok)
	{
		stream = banks.banks[n->bank].fsb.streams[n->stream];
		setup = setup_of(stream.vorbis_setup_crc);
		ok = setup && (data = malloc(stream.bytes ? stream.bytes : 1)) != NULL &&
			bank_read(banks.banks[n->bank].file, stream.offset, stream.bytes, data) && ogg_make(&stream, data, setup, &o);
	}
	pthread_mutex_unlock(&banks.lock);
	free(data);
	if (!ok || o.used > 0x7FFFFFFFUL)
	{
		free(o.bytes);
		return FALSE;
	}
	channels = stream_vorbis_channels(&stream);
	vorbis = stb_vorbis_open_memory(o.bytes, (int)o.used, &error, NULL);
	if (vorbis)
	{
		info = stb_vorbis_get_info(vorbis);
		if (info.channels == channels &&
			(out = malloc(((size_t)stream.samples + 4096) * (size_t)channels * sizeof(short))) != NULL)
		{
			for (;;)
			{
				int got = stb_vorbis_get_frame_short_interleaved(vorbis, channels, out + made * (unsigned long)channels,
					(int)((stream.samples + 4096 - made) * (unsigned long)channels));

				if (got <= 0)
					break;
				made += (unsigned long)got;
				if (made >= stream.samples)
					break;
			}
		}
		stb_vorbis_close(vorbis);
	}
	free(o.bytes);
	if (made > stream.samples)
		made = stream.samples;
	if (!made)
	{
		free(out);
		return FALSE;
	}
	if (channels > 2)
		stream_downmix(out, made, channels);
	*pcm = out;
	*frames = made;
	return TRUE;
}
