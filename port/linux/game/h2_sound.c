/*
H2_SOUND.C

Halo 2 (MCC)'s sound effects given to a Halo 2 level's stand-in sounds
(h2_sound.h).

The table (h2_sound_table.inc) says, for a stand-in sound of the level's
tags (its name), the Halo 2 sound tags that play as it: their permutations
(at most H2_SOUND_RANGE_PERMUTATIONS, evenly taken from all of them) become
the stand-in's one pitch range. A permutation's samples are the chunks the
gestalt lists for it, in sounds_neutral.dat or, for dialogue (the players'
grunts and deaths), in the language dats, which hold those with the same bytes:
the dat is the first of them in which the chunk's first packets are what its
codec's are. A permutation's place in the tag is the first chunk's offset in
that dat (and the dat in the samples' pad), its size the chunks' bytes, its
buffer size the Xbox ADPCM bytes of its mono frames at 22.05 kHz. The sound
cache turns it to Xbox ADPCM as it loads it (custom_edition_sounds.c,
h2_sound_codec.c).

Everything this file keeps comes in one block of the Custom Edition memory,
freed as the level goes: the sources (a permutation's stream, sorted by the
offset of its first chunk, which is how the sound cache finds it), their
chunks, and the pitch ranges and permutations of the tags that were changed.
The tags are changed in memory (the pitch range block's address and count, the
definition's few fields) after the engine's tag check, so the cache file has
none of it.

HALO_H2_SOUND=0 leaves the stand-ins; HALO_H2_SOUND_DUMP=1 logs every sound
tag of the level (name, class, permutations, rate) and each row's outcome.
*/

/* ---------- headers */

#include "cseries.h"
#include "errors.h"
#include "cseries_windows.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tag_files.h"
#include "cache/cache_files.h"
#include "sound/sound_definitions.h"
#include "h2_sound.h"
#include "h2_gestalt.h"
#include "h2_cache.h"
#include "h2_level.h"
#include "custom_edition_cache.h"
#include "cache_file_formats.h"
#include "../src/h2_sound_codec.h"
#include "../src/xbox_adpcm_encoder.h"

#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#undef malloc
#undef free
#undef calloc

/* ---------- constants */

enum
{
	MAXIMUM_ROWS = 512,
	MAXIMUM_NAMES = 8,
	NAME_BYTES = 192,
	SOURCE_MAXIMUM = 4096,
	CHUNK_POOL_MAXIMUM = 16384,
	DAT_NAME_BYTES = 512,
	/* the dats a stream may be in: sounds_neutral.dat (the effects), then the
	languages' */
	DAT_COUNT = 6,
	PLAUSIBLE_PACKETS = 24,
	PLAUSIBLE_BYTES = 8192
};

static char const *const dat_names[DAT_COUNT] =
{
	"sounds_neutral.dat", "sounds_en.dat", "sounds_sp.dat", "sounds_de.dat", "sounds_fr.dat", "sounds_it.dat"
};

/* ---------- the table */

struct row
{
	char const *ce;
	char const *h2;
	float trim_db;
};

#define H2_SOUND_ROW(ce, h2, trim) { ce, h2, trim },
static struct row const rows[] =
{
#include "h2_sound_table.inc"
	{ NULL, NULL, 0.f }
};
#undef H2_SOUND_ROW

/* ---------- structures */

struct source
{
	uint32_t dat_offset;
	uint32_t raw_bytes;
	uint32_t frames;
	uint32_t adpcm_bytes;
	uint32_t rate;
	uint16_t first_chunk;
	uint16_t chunk_count;
	uint8_t kind;
	uint8_t channels;
	uint8_t dat;
	uint8_t pad;
	struct sound_permutation *permutation;
};

struct pending_permutation
{
	uint32_t source;
	char name[32];
};

struct pending_sound
{
	long row;
	long tag_index;
	struct h2_snd snd;
	struct h2_snd_playback playback;
	boolean have_playback;
	long permutation_first;
	long permutation_count;
};

struct h2_caches
{
	struct h2_cache *cache[2];
	struct h2_gestalt *gestalt[2];
};

struct candidate
{
	long which;
	struct h2_snd snd;
	struct h2_snd_permutation permutation;
};

/* ---------- globals */

void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void);
void *halo_custom_edition_memory_alloc(unsigned long bytes);
void halo_custom_edition_memory_free(void *address);
int config_boolean(char const *name);
/* (custom_edition_sounds.c) */
void custom_edition_sounds_h2_loaded(void);
void custom_edition_sounds_stop(void);

static struct
{
	boolean loaded;
	char map_name[32];
	unsigned long map_bytes;
	unsigned long map_crc;
	unsigned long dat_bytes;
	unsigned long dat_sizes[DAT_COUNT];
	FILE *dats[DAT_COUNT];
	pthread_mutex_t dat_lock;
	byte *arena;
	unsigned long arena_bytes;
	struct source *sources;
	long source_count;
	struct h2_sound_codec_chunk *chunks;
	byte *work;
	unsigned long work_bytes;
} h2_sound_globals = { FALSE, "", 0, 0, 0, { 0 }, { NULL }, PTHREAD_MUTEX_INITIALIZER };

/* ---------- private code */

static long setting(char const *name, long fallback)
{
	char const *text = getenv(name);

	return text ? atol(text) : fallback;
}

static float db_to_gain(float db)
{
	return (float)pow(10.0, (double)db / 20.0);
}

static float cents_to_ratio(short cents)
{
	return (float)pow(2.0, (double)cents / 1200.0);
}

/* `size` bytes of dat `dat` at `offset` (the dats are read by the decoding
thread and by the plan: one lock) */
static int dat_read(unsigned long dat, unsigned long offset, unsigned long size, void *buffer)
{
	int ok = 0;

	if (dat >= DAT_COUNT)
		return 0;
	pthread_mutex_lock(&h2_sound_globals.dat_lock);
	if (h2_sound_globals.dats[dat] && offset <= h2_sound_globals.dat_sizes[dat] && size <= h2_sound_globals.dat_sizes[dat] - offset)
		ok = fseek(h2_sound_globals.dats[dat], (long)offset, SEEK_SET) == 0 && fread(buffer, 1, size, h2_sound_globals.dats[dat]) == size;
	pthread_mutex_unlock(&h2_sound_globals.dat_lock);
	return ok;
}

/* whether a whole chunk is what its codec's is in dat `dat`: a run of Opus
packets of a 16-bit length and a CELT TOC byte, the last one's length negated
and ending exactly at the chunk's end; or whole Xbox ADPCM blocks with an
index of 88 at most and a zero pad byte. The dialogue of the language dats is
at offsets where sounds_neutral.dat holds other sounds' chunks, which a look
at a chunk's first packet would take for it. */
static boolean chunk_plausible(unsigned long dat, boolean opus, int channels, unsigned long offset, unsigned long bytes)
{
	unsigned char buffer[PLAUSIBLE_BYTES];
	unsigned long p = 0;
	unsigned long window = 0, window_bytes = 0;
	unsigned long block_bytes = (unsigned long)XBOX_ADPCM_BLOCK_BYTES * (unsigned long)channels;

	if (!bytes)
		return FALSE;
	if (!opus && bytes % block_bytes)
		return FALSE;
	while (p < bytes)
	{
		unsigned long need = opus ? 2 + 4096 : block_bytes;
		unsigned char const *at;

		if (need > bytes - p)
			need = bytes - p;
		if (!window_bytes || p < window || p + need > window + window_bytes)
		{
			window = p;
			window_bytes = bytes - p < sizeof(buffer) ? bytes - p : sizeof(buffer);
			if (!dat_read(dat, offset + p, window_bytes, buffer))
				return FALSE;
		}
		at = buffer + (p - window);
		if (opus)
		{
			unsigned long length;
			int last;

			if (need < 3)
				return FALSE;
			length = (unsigned long)at[0] | (unsigned long)at[1] << 8;
			last = length >= 0x8000;
			if (last)
				length = 65536 - length;
			if (!length || length > 4096 || p + 2 + length > bytes || (at[2] & 0xF8) != 0xE8)
				return FALSE;
			p += 2 + length;
			if (last)
				return p == bytes;
		}
		else
		{
			int c;

			for (c = 0; c < channels; c++)
			{
				if (at[4 * c + 2] > 88 || at[4 * c + 3] != 0)
					return FALSE;
			}
			p += block_bytes;
		}
	}
	return !opus;
}

/* the sound tags of the maps by name: each map's own (a map lists the
shared map's tags too, with their data in the shared map: the gestalt that
goes with a tag is its own map's), the level's first */
struct sound_name
{
	char const *name;
	long which;
	struct h2_cache_tag tag;
};

static int sound_name_compare(void const *a, void const *b)
{
	struct sound_name const *x = (struct sound_name const *)a;
	struct sound_name const *y = (struct sound_name const *)b;
	int order = strcmp(x->name, y->name);

	return order ? order : (x->which < y->which ? -1 : x->which > y->which ? 1 : 0);
}

static struct sound_name *sound_names_make(struct h2_caches const *caches, long *count_out)
{
	long capacity = 0, count = 0, c;
	struct sound_name *names;

	for (c = 0; c < 2; c++)
		capacity += caches->cache[c] ? h2_cache_tag_count(caches->cache[c]) : 0;
	names = (struct sound_name *)calloc((size_t)capacity + 1, sizeof(*names));
	if (!names)
		return NULL;
	for (c = 0; c < 2; c++)
	{
		long n, i;

		if (!caches->cache[c])
			continue;
		n = h2_cache_tag_count(caches->cache[c]);
		for (i = 0; i < n; i++)
		{
			struct h2_cache_tag t;

			if (h2_cache_tag_get(caches->cache[c], i, &t) && t.group_tag == 'snd!' && t.address && t.size &&
				h2_cache_address_source(caches->cache[c], t.address) == 0)
			{
				names[count].name = h2_cache_tag_name(caches->cache[c], i);
				names[count].which = c;
				names[count].tag = t;
				count++;
			}
		}
	}
	qsort(names, (size_t)count, sizeof(*names), sound_name_compare);
	*count_out = count;
	return names;
}

static boolean h2_sound_find(
	struct sound_name const *names,
	long count,
	char const *name,
	long *which,
	struct h2_cache_tag *tag)
{
	long low = 0, high = count;

	while (low < high)
	{
		long middle = low + (high - low) / 2;

		if (strcmp(names[middle].name, name) < 0)
			low = middle + 1;
		else
			high = middle;
	}
	if (low < count && !strcmp(names[low].name, name))
	{
		*which = names[low].which;
		*tag = names[low].tag;
		return TRUE;
	}
	return FALSE;
}

static long cap_index(long i, long count)
{
	/* the i-th of H2_SOUND_RANGE_PERMUTATIONS taken evenly from count */
	if (count <= H2_SOUND_RANGE_PERMUTATIONS)
		return i;
	return (long)(((long long)i * count) / H2_SOUND_RANGE_PERMUTATIONS);
}

static char const *source_why;

/* a source for the permutation (its chunks added to the pool when new);
the index in `sources`, NONE if it cannot be */
static long source_add(
	struct source *sources,
	long *source_count,
	struct h2_sound_codec_chunk *pool,
	long *pool_count,
	struct h2_gestalt const *gestalt,
	struct h2_snd const *snd,
	struct h2_snd_permutation const *permutation)
{
	int channels = h2_gestalt_codec_channels(snd->codec);
	long rate = h2_gestalt_codec_rate(snd->codec);
	boolean opus = h2_gestalt_codec_is_opus(snd->codec);
	struct h2_snd_chunk chunk;
	struct source s;
	long k, i;
	unsigned long raw = 0;
	unsigned long dat;
	unsigned long first_offset = 0, first_bytes = 0;

	source_why = "ok";
	if (!channels || !rate || permutation->chunk_count < 1 || permutation->chunk_count > H2_SOUND_MAXIMUM_CHUNKS ||
		permutation->first_chunk < 0 || !permutation->decoded_bytes)
	{
		source_why = "codec, chunk count or decoded bytes";
		return NONE;
	}
	memset(&s, 0, sizeof(s));
	s.first_chunk = (uint16_t)*pool_count;
	s.chunk_count = (uint16_t)permutation->chunk_count;
	if (*pool_count + permutation->chunk_count > CHUNK_POOL_MAXIMUM)
		return NONE;
	for (k = 0; k < permutation->chunk_count; k++)
	{
		if (!h2_gestalt_chunk(gestalt, 0, permutation->first_chunk + k, &chunk) || !chunk.bytes)
		{
			source_why = "chunk unreadable";
			return NONE;
		}
		pool[*pool_count + k].offset = (uint32_t)chunk.offset;
		pool[*pool_count + k].bytes = (uint32_t)chunk.bytes;
		raw += chunk.bytes;
		if (k == 0)
		{
			s.dat_offset = (uint32_t)chunk.offset;
			first_offset = chunk.offset;
			first_bytes = chunk.bytes;
		}
	}
	/* (the dat whose chunk looks like the codec's) */
	for (dat = 0; dat < DAT_COUNT; dat++)
	{
		boolean fits = h2_sound_globals.dats[dat] != NULL;

		for (k = 0; fits && k < permutation->chunk_count; k++)
		{
			fits = pool[*pool_count + k].offset <= h2_sound_globals.dat_sizes[dat] &&
				pool[*pool_count + k].bytes <= h2_sound_globals.dat_sizes[dat] - pool[*pool_count + k].offset;
		}
		if (fits && chunk_plausible(dat, opus, channels, first_offset, first_bytes))
			break;
	}
	if (dat >= DAT_COUNT)
	{
		source_why = "no dat holds it";
		return NONE;
	}
	s.dat = (uint8_t)dat;
	s.raw_bytes = (uint32_t)raw;
	s.kind = (uint8_t)(opus ? H2_SOUND_CODEC_KIND_OPUS : H2_SOUND_CODEC_KIND_XBOX_ADPCM);
	s.channels = (uint8_t)channels;
	s.rate = (uint32_t)rate;
	s.frames = (uint32_t)(permutation->decoded_bytes / (2UL * (unsigned long)channels));
	if (!s.frames)
	{
		source_why = "no frames";
		return NONE;
	}
	{
		uint32_t out = h2_sound_codec_output_frames(s.frames, rate, H2_SOUND_OUTPUT_RATE);

		if (!out)
			return NONE;
		s.adpcm_bytes = (uint32_t)((out + XBOX_ADPCM_BLOCK_SAMPLES - 1) / XBOX_ADPCM_BLOCK_SAMPLES * XBOX_ADPCM_BLOCK_BYTES);
	}
	if (s.adpcm_bytes > 1024 * 1024)
	{
		source_why = "too long";
		return NONE;
	}
	/* (the same stream already: shared) */
	for (i = 0; i < *source_count; i++)
	{
		if (sources[i].dat_offset == s.dat_offset && sources[i].raw_bytes == s.raw_bytes && sources[i].dat == s.dat)
			return i;
	}
	if (*source_count >= SOURCE_MAXIMUM)
		return NONE;
	*pool_count += permutation->chunk_count;
	sources[*source_count] = s;
	return (*source_count)++;
}

/* the sound cache's order: what custom_edition_sounds.c's entries are
sorted by (offset, size, ADPCM bytes, and the dat in the format) */
static int source_compare(void const *a, void const *b)
{
	struct source const *x = (struct source const *)a;
	struct source const *y = (struct source const *)b;

	if (x->dat_offset != y->dat_offset)
		return x->dat_offset < y->dat_offset ? -1 : 1;
	if (x->raw_bytes != y->raw_bytes)
		return x->raw_bytes < y->raw_bytes ? -1 : 1;
	if (x->adpcm_bytes != y->adpcm_bytes)
		return x->adpcm_bytes < y->adpcm_bytes ? -1 : 1;
	return x->dat < y->dat ? -1 : x->dat > y->dat ? 1 : 0;
}

static long source_find(uint32_t dat, uint32_t dat_offset, uint32_t raw_bytes)
{
	long low = 0, high = h2_sound_globals.source_count;

	while (low < high)
	{
		long middle = low + (high - low) / 2;
		struct source const *s = &h2_sound_globals.sources[middle];

		if (s->dat_offset < dat_offset || (s->dat_offset == dat_offset && s->raw_bytes < raw_bytes))
			low = middle + 1;
		else
			high = middle;
	}
	for (; low < h2_sound_globals.source_count; low++)
	{
		struct source const *s = &h2_sound_globals.sources[low];

		if (s->dat_offset != dat_offset || s->raw_bytes != raw_bytes)
			break;
		if (s->dat == dat)
			return low;
	}
	return NONE;
}

static void close_files(void)
{
	long dat;

	pthread_mutex_lock(&h2_sound_globals.dat_lock);
	for (dat = 0; dat < DAT_COUNT; dat++)
	{
		if (h2_sound_globals.dats[dat])
		{
			fclose(h2_sound_globals.dats[dat]);
			h2_sound_globals.dats[dat] = NULL;
		}
		h2_sound_globals.dat_sizes[dat] = 0;
	}
	pthread_mutex_unlock(&h2_sound_globals.dat_lock);
}

static void dump_stand_ins(void)
{
	struct tag_iterator iterator;
	long tag_index;

	tag_iterator_new(&iterator, SOUND_DEFINITION_TAG);
	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		struct sound_definition *d = (struct sound_definition *)tag_get(SOUND_DEFINITION_TAG, tag_index);
		long permutations = 0;
		long r;

		for (r = 0; r < d->pitch_ranges.count; r++)
			permutations += TAG_BLOCK_GET_ELEMENT(&d->pitch_ranges, r, struct sound_pitch_range)->permutations.count;
		platform_log("h2 sound: stand-in %s: class %d rate %d enc %d comp %d ranges %d perms %ld dist %.2f-%.2f gain %.3f "
			"pitch %.3f-%.3f skip %.3f flags %lX",
			tag_get_name(tag_index), (int)d->sound_class, (int)d->sample_rate, (int)d->encoding, (int)d->compression,
			(int)d->pitch_ranges.count, permutations, d->minimum_distance, d->maximum_distance, d->gain_modifier,
			d->random_pitch_bounds.lower, d->random_pitch_bounds.upper, d->skip_fraction, (unsigned long)d->flags);
	}
}

/* ---------- public code */

void h2_sounds_map_loaded(
	char const *map_name)
{
	char const *directory = cache_files_map_directory();
	char path[DAT_NAME_BYTES];
	struct h2_caches caches;
	struct pending_sound *pending = NULL;
	struct pending_permutation *pending_permutations = NULL;
	struct source *sources = NULL;
	struct h2_sound_codec_chunk *pool = NULL;
	struct candidate *candidates = NULL;
	struct sound_name *sound_names = NULL;
	long sound_name_count = 0;
	unsigned long long opened_at, named_at;
	long pending_count = 0, pending_permutation_count = 0, source_count = 0, pool_count = 0;
	unsigned long long started = vita_host_time_us();
	long row_index, dat;
	long applied = 0, missing_stand_in = 0, missing_h2 = 0, skipped_permutations = 0;
	unsigned long arena_bytes, offset;
	char why[160];
	boolean dump = setting("HALO_H2_SOUND_DUMP", 0) != 0;

	if (h2_sound_globals.loaded || h2_sound_globals.arena)
		h2_sounds_unloaded();
	memset(&caches, 0, sizeof(caches));
	if (!map_name || !directory || !setting("HALO_H2_SOUND", 1) || !config_boolean("audio.enabled") ||
		!h2_level_is_halo2_map(directory, map_name))
	{
		return;
	}
	if (dump)
		dump_stand_ins();
	for (dat = 0; dat < DAT_COUNT; dat++)
	{
		FILE *file;

		snprintf(path, sizeof(path), "%s%s", directory, dat_names[dat]);
		file = fopen(path, "rb");
		if (file)
		{
			fseek(file, 0, SEEK_END);
			h2_sound_globals.dat_sizes[dat] = (unsigned long)ftell(file);
			h2_sound_globals.dats[dat] = file;
			h2_sound_globals.dat_bytes += h2_sound_globals.dat_sizes[dat];
		}
	}
	if (!h2_sound_globals.dats[0])
	{
		platform_log("h2 sound: %s%s is not beside the map; the level keeps its stand-in sounds", directory, dat_names[0]);
		goto done;
	}
	snprintf(h2_sound_globals.map_name, sizeof(h2_sound_globals.map_name), "%s", map_name);

	caches.cache[0] = h2_cache_open(directory, map_name, why, sizeof(why));
	caches.cache[1] = strcmp(map_name, "shared") ? h2_cache_open(directory, "shared", why, sizeof(why)) : NULL;
	if (!caches.cache[0])
	{
		platform_log("h2 sound: %s.map cannot be read: %s", map_name, why);
		goto done;
	}
	caches.gestalt[0] = h2_gestalt_open(caches.cache[0]);
	if (caches.cache[1])
		caches.gestalt[1] = h2_gestalt_open(caches.cache[1]);
	if (!caches.gestalt[0] && !caches.gestalt[1])
	{
		platform_log("h2 sound: no sound gestalt in %s.map or shared.map", map_name);
		goto done;
	}
	/* the identity the sound cache file is of: the map's size and its header's CRC-32 */
	{
		char map_path[DAT_NAME_BYTES];
		FILE *map;

		snprintf(map_path, sizeof(map_path), "%s%s.map", directory, map_name);
		map = fopen(map_path, "rb");
		if (map)
		{
			unsigned char header[0x800];
			size_t got = fread(header, 1, sizeof(header), map);

			fseek(map, 0, SEEK_END);
			h2_sound_globals.map_bytes = (unsigned long)ftell(map);
			h2_sound_globals.map_crc = cache_file_crc32_update(0, header, (uint32_t)got);
			fclose(map);
		}
	}

	opened_at = vita_host_time_us();
	sound_names = sound_names_make(&caches, &sound_name_count);
	named_at = vita_host_time_us();
	pending = (struct pending_sound *)calloc(MAXIMUM_ROWS, sizeof(*pending));
	pending_permutations = (struct pending_permutation *)calloc(MAXIMUM_ROWS * H2_SOUND_RANGE_PERMUTATIONS, sizeof(*pending_permutations));
	sources = (struct source *)calloc(SOURCE_MAXIMUM, sizeof(*sources));
	pool = (struct h2_sound_codec_chunk *)calloc(CHUNK_POOL_MAXIMUM, sizeof(*pool));
	candidates = (struct candidate *)calloc(H2_SOUND_MAXIMUM_PERMUTATIONS * MAXIMUM_NAMES, sizeof(*candidates));
	if (!sound_names || !pending || !pending_permutations || !sources || !pool || !candidates)
		goto done;

	for (row_index = 0; rows[row_index].ce && pending_count < MAXIMUM_ROWS; row_index++)
	{
		struct row const *row = &rows[row_index];
		long tag_index = tag_loaded(SOUND_DEFINITION_TAG, row->ce);
		struct pending_sound *p;
		char names[MAXIMUM_NAMES][NAME_BYTES];
		boolean first_only[MAXIMUM_NAMES];
		long name_count = 0;
		long n;
		long candidate_count = 0;
		long first_candidate_cache = NONE;
		long permutation_cap;
		long chosen;

		if (tag_index == NONE)
		{
			missing_stand_in++;
			if (dump)
				platform_log("h2 sound: row %s: no such stand-in in the level", row->ce);
			continue;
		}
		/* the names, '|' apart, each in the maps' "sound" folder */
		{
			char const *text = row->h2;

			while (*text && name_count < MAXIMUM_NAMES)
			{
				long length = 0;
				boolean first = FALSE;

				if (text[0] == '1' && text[1] == ':')
				{
					first = TRUE;
					text += 2;
				}
				while (text[length] && text[length] != '|')
					length++;
				if (length >= NAME_BYTES - 8)
					length = NAME_BYTES - 8;
				snprintf(names[name_count], NAME_BYTES, "sound\\%.*s", (int)length, text);
				first_only[name_count] = first;
				name_count++;
				text += length;
				if (*text == '|')
					text++;
			}
		}
		p = &pending[pending_count];
		memset(p, 0, sizeof(*p));
		p->row = row_index;
		p->tag_index = tag_index;
		p->permutation_first = pending_permutation_count;
		for (n = 0; n < name_count; n++)
		{
			long which;
			struct h2_cache_tag tag;
			struct h2_snd snd;
			long r;

			if (!h2_sound_find(sound_names, sound_name_count, names[n], &which, &tag) || !caches.gestalt[which] ||
				!h2_gestalt_sound(caches.gestalt[which], tag.address, &snd))
			{
				if (dump)
					platform_log("h2 sound: row %s: %s is not in the maps", row->ce, names[n]);
				continue;
			}
			if (first_candidate_cache == NONE)
			{
				first_candidate_cache = which;
				p->snd = snd;
				p->have_playback = h2_gestalt_playback(caches.gestalt[which], snd.playback_index, &p->playback);
			}
			for (r = 0; r < snd.range_count && !(first_only[n] && r > 0); r++)
			{
				struct h2_snd_range range;
				long k;

				if (!h2_gestalt_range(caches.gestalt[which], snd.first_range + r, &range))
					continue;
				for (k = 0; k < range.permutation_count && candidate_count < H2_SOUND_MAXIMUM_PERMUTATIONS * MAXIMUM_NAMES; k++)
				{
					if (h2_gestalt_permutation(caches.gestalt[which], range.first_permutation + k, 0,
						&candidates[candidate_count].permutation))
					{
						candidates[candidate_count].which = which;
						candidates[candidate_count].snd = snd;
						candidate_count++;
					}
				}
			}
		}
		if (!candidate_count)
		{
			missing_h2++;
			if (dump)
				platform_log("h2 sound: row %s: no permutations in %s (%ld names)", row->ce, row->h2, name_count);
			continue;
		}
		permutation_cap = candidate_count < H2_SOUND_RANGE_PERMUTATIONS ? candidate_count : H2_SOUND_RANGE_PERMUTATIONS;
		for (chosen = 0; chosen < permutation_cap; chosen++)
		{
			long c = cap_index(chosen, candidate_count);
			long source = source_add(sources, &source_count, pool, &pool_count, caches.gestalt[candidates[c].which],
				&candidates[c].snd, &candidates[c].permutation);

			if (source == NONE)
			{
				skipped_permutations++;
				if (dump)
					platform_log("h2 sound: row %s: permutation %ld of %s skipped: %s (codec %d, %d chunks)", row->ce, c, row->h2,
						source_why, (int)candidates[c].snd.codec, (int)candidates[c].permutation.chunk_count);
				continue;
			}
			pending_permutations[pending_permutation_count].source = (uint32_t)source;
			snprintf(pending_permutations[pending_permutation_count].name, sizeof(pending_permutations[0].name), "h2 %ld", c);
			pending_permutation_count++;
			p->permutation_count++;
		}
		if (!p->permutation_count)
		{
			missing_h2++;
			continue;
		}
		pending_count++;
	}
	if (!pending_count)
	{
		platform_log("h2 sound: no row of the table applies to this level (%ld stand-ins missing, %ld Halo 2 sounds missing)",
			missing_stand_in, missing_h2);
		goto done;
	}

	/* the block: the chunks, the sources (sorted), the ranges and permutations, the work */
	arena_bytes = (unsigned long)pool_count * sizeof(struct h2_sound_codec_chunk) + (unsigned long)source_count * sizeof(struct source) +
		(unsigned long)pending_count * sizeof(struct sound_pitch_range) +
		(unsigned long)pending_permutation_count * sizeof(struct sound_permutation) + 64;
	h2_sound_globals.arena = (byte *)halo_custom_edition_memory_alloc(arena_bytes + H2_SOUND_CODEC_WORK_BYTES + 16);
	if (!h2_sound_globals.arena)
	{
		platform_log("h2 sound: no room for the sound tables; the level keeps its stand-in sounds");
		goto done;
	}
	h2_sound_globals.arena_bytes = arena_bytes + H2_SOUND_CODEC_WORK_BYTES + 16;
	memset(h2_sound_globals.arena, 0, h2_sound_globals.arena_bytes);
	offset = 0;
	h2_sound_globals.chunks = (struct h2_sound_codec_chunk *)(h2_sound_globals.arena + offset);
	memcpy(h2_sound_globals.chunks, pool, (size_t)pool_count * sizeof(*pool));
	offset += (unsigned long)pool_count * sizeof(*pool);
	h2_sound_globals.sources = (struct source *)(h2_sound_globals.arena + offset);
	offset += (unsigned long)source_count * sizeof(struct source);
	{
		struct sound_pitch_range *ranges = (struct sound_pitch_range *)(h2_sound_globals.arena + offset);
		struct sound_permutation *permutations;
		long i, j;
		uint32_t *remap = (uint32_t *)calloc((size_t)source_count + 1, sizeof(uint32_t));
		struct sorted_source
		{
			struct source source;
			uint32_t original;
		} *sorted = (struct sorted_source *)calloc((size_t)source_count + 1, sizeof(struct sorted_source));

		offset += (unsigned long)pending_count * sizeof(struct sound_pitch_range);
		permutations = (struct sound_permutation *)(h2_sound_globals.arena + offset);
		offset += (unsigned long)pending_permutation_count * sizeof(struct sound_permutation);
		h2_sound_globals.work_bytes = H2_SOUND_CODEC_WORK_BYTES;
		h2_sound_globals.work = (byte *)(((unsigned long)(h2_sound_globals.arena + offset) + 15) & ~15UL);

		/* (sorted: the permutations name sources by their index before the sort) */
		if (!remap || !sorted)
		{
			free(remap);
			free(sorted);
			goto done;
		}
		for (i = 0; i < source_count; i++)
		{
			sorted[i].source = sources[i];
			sorted[i].original = (uint32_t)i;
		}
		/* (compared by the source alone: the struct's first member) */
		qsort(sorted, (size_t)source_count, sizeof(*sorted), source_compare);
		for (i = 0; i < source_count; i++)
		{
			remap[sorted[i].original] = (uint32_t)i;
			h2_sound_globals.sources[i] = sorted[i].source;
		}
		h2_sound_globals.source_count = source_count;
		for (i = 0; i < pending_permutation_count; i++)
			pending_permutations[i].source = remap[pending_permutations[i].source];
		free(remap);
		free(sorted);

		for (i = 0; i < pending_count; i++)
		{
			struct pending_sound *p = &pending[i];
			struct sound_definition *d = (struct sound_definition *)tag_get(SOUND_DEFINITION_TAG, p->tag_index);
			struct sound_pitch_range *template_range;
			struct sound_permutation template_permutation;
			struct sound_pitch_range *range = &ranges[i];
			uint32_t longest = 0;
			float trim = rows[p->row].trim_db;

			if (d->pitch_ranges.count < 1)
				continue;
			template_range = TAG_BLOCK_GET_ELEMENT(&d->pitch_ranges, 0, struct sound_pitch_range);
			if (template_range->permutations.count < 1)
				continue;
			template_permutation = *TAG_BLOCK_GET_ELEMENT(&template_range->permutations, 0, struct sound_permutation);
			*range = *template_range;
			range->actual_permutation_count = (short)p->permutation_count;
			range->played_permutation_mask = 0;
			range->previous_permutation_index = NONE;
			range->forced_permutation_index = NONE;
			for (j = 0; j < p->permutation_count; j++)
			{
				struct sound_permutation *permutation = &permutations[p->permutation_first + j];
				struct pending_permutation const *q = &pending_permutations[p->permutation_first + j];
				struct source *source = &h2_sound_globals.sources[q->source];

				*permutation = template_permutation;
				memset(permutation->name, 0, sizeof(permutation->name));
				strncpy(permutation->name, q->name, sizeof(permutation->name) - 1);
				permutation->skip_fraction = 0.f;
				permutation->gain = 1.f;
				permutation->compression = H2_SOUND_PERMUTATION_COMPRESSION;
				permutation->next_permutation_index = NONE;
				permutation->sample_buffer_size = source->adpcm_bytes;
				permutation->unknown3 = (unsigned long)p->tag_index;
				memset(&permutation->samples, 0, sizeof(permutation->samples));
				permutation->samples.size = (long)source->raw_bytes;
				permutation->samples.pad = source->dat;
				permutation->samples.file_offset = (long)source->dat_offset;
				memset(&permutation->mouth_data, 0, sizeof(permutation->mouth_data));
				memset(&permutation->subtitle_data, 0, sizeof(permutation->subtitle_data));
				if (!source->permutation)
					source->permutation = permutation;
				if (source->adpcm_bytes > longest)
					longest = source->adpcm_bytes;
			}
			range->permutations.count = p->permutation_count;
			range->permutations.address = &permutations[p->permutation_first];
			d->pitch_ranges.count = 1;
			d->pitch_ranges.address = range;
			d->sample_rate = 0;
			d->encoding = 0;
			d->compression = 1;
			SET_FLAG(d->flags, _sound_definition_linked_permutations_bit, FALSE);
			if (p->have_playback)
			{
				struct h2_snd_playback const *pb = &p->playback;

				if (pb->minimum_distance > 0.f && pb->maximum_distance > pb->minimum_distance)
				{
					d->minimum_distance = pb->minimum_distance;
					d->maximum_distance = pb->maximum_distance;
				}
				d->skip_fraction = pb->skip_fraction > 0.f && pb->skip_fraction < 1.f ? pb->skip_fraction : 0.f;
				/* (a trim of Halo 2's mix: the sound class sets the rest; a value far below it
				is the field's default, not a trim) */
				float gain_db = pb->gain_db < -20.f || pb->gain_db > 6.f ? 0.f : pb->gain_db < -12.f ? -12.f : pb->gain_db;

				d->gain_modifier = db_to_gain(gain_db + trim);
				if (pb->pitch_lower_cents || pb->pitch_upper_cents)
				{
					d->random_pitch_bounds.lower = cents_to_ratio(pb->pitch_lower_cents);
					d->random_pitch_bounds.upper = cents_to_ratio(pb->pitch_upper_cents);
				}
			}
			else
			{
				d->gain_modifier = db_to_gain(trim);
			}
			d->longest_permutation_length = (long)longest;
			applied++;
			if (dump)
			{
				platform_log("h2 sound: %s <- %s: %ld permutations, class %d, codec %d, dist %.2f-%.2f gain %.3f pitch %.3f-%.3f",
					tag_get_name(p->tag_index), rows[p->row].h2, p->permutation_count, (int)p->snd.sound_class, (int)p->snd.codec,
					d->minimum_distance, d->maximum_distance, d->gain_modifier, d->random_pitch_bounds.lower,
					d->random_pitch_bounds.upper);
			}
		}
	}
	h2_sound_globals.loaded = TRUE;
	{
		unsigned long adpcm = 0;
		long i, copied = 0;

		for (i = 0; i < h2_sound_globals.source_count; i++)
		{
			adpcm += h2_sound_globals.sources[i].adpcm_bytes;
			copied += h2_sound_codec_is_copy(h2_sound_globals.sources[i].kind, h2_sound_globals.sources[i].channels,
				(long)h2_sound_globals.sources[i].rate, H2_SOUND_OUTPUT_RATE);
		}
		platform_log("h2 sound: %s: %ld stand-in sounds given Halo 2's (%ld of the table missing from the level, %ld Halo 2 "
			"sounds not found, %ld permutations skipped); %ld streams (%ld copied as they lie), %lu KB of Xbox ADPCM, "
			"tables %lu KB, %.1f ms (maps and gestalts opened %.1f, names %.1f)",
			map_name, applied, missing_stand_in, missing_h2, skipped_permutations, h2_sound_globals.source_count, copied,
			adpcm / 1024, h2_sound_globals.arena_bytes / 1024, (double)(vita_host_time_us() - started) / 1000.0,
			(double)(opened_at - started) / 1000.0, (double)(named_at - opened_at) / 1000.0);
	}
	custom_edition_sounds_h2_loaded();

done:
	for (row_index = 0; row_index < 2; row_index++)
	{
		if (caches.gestalt[row_index])
			h2_gestalt_close(caches.gestalt[row_index]);
		if (caches.cache[row_index])
			h2_cache_close(caches.cache[row_index]);
	}
	free(pending);
	free(pending_permutations);
	free(sources);
	free(pool);
	free(candidates);
	free(sound_names);
	if (!h2_sound_globals.loaded)
	{
		if (h2_sound_globals.arena)
		{
			halo_custom_edition_memory_free(h2_sound_globals.arena);
			h2_sound_globals.arena = NULL;
		}
		h2_sound_globals.sources = NULL;
		h2_sound_globals.source_count = 0;
		close_files();
	}
}

void h2_sounds_unloaded(void)
{
	if (!h2_sound_globals.loaded && !h2_sound_globals.arena)
		return;
	/* (the decoding thread first: it reads these) */
	custom_edition_sounds_stop();
	close_files();
	if (h2_sound_globals.arena)
		halo_custom_edition_memory_free(h2_sound_globals.arena);
	h2_sound_globals.arena = NULL;
	h2_sound_globals.arena_bytes = 0;
	h2_sound_globals.sources = NULL;
	h2_sound_globals.chunks = NULL;
	h2_sound_globals.source_count = 0;
	h2_sound_globals.work = NULL;
	h2_sound_globals.dat_bytes = 0;
	h2_sound_globals.loaded = FALSE;
}

boolean h2_sound_permutation_is_h2(
	struct sound_permutation const *permutation)
{
	return h2_sound_globals.loaded && permutation->compression == H2_SOUND_PERMUTATION_COMPRESSION;
}

unsigned long h2_sound_permutation_dat(
	struct sound_permutation const *permutation)
{
	return (unsigned long)permutation->samples.pad;
}

boolean h2_sound_stream(
	struct sound_permutation const *permutation,
	struct h2_sound_codec_stream *stream)
{
	long index;
	struct source const *s;

	if (!h2_sound_globals.loaded || permutation->samples.file_offset < 0 || permutation->samples.size < 0)
		return FALSE;
	index = source_find((uint32_t)permutation->samples.pad, (uint32_t)permutation->samples.file_offset,
		(uint32_t)permutation->samples.size);
	if (index == NONE)
		return FALSE;
	s = &h2_sound_globals.sources[index];
	stream->kind = s->kind;
	stream->channels = s->channels;
	stream->rate = (long)s->rate;
	stream->frames = s->frames;
	stream->chunk_count = s->chunk_count;
	stream->chunks = h2_sound_globals.chunks + s->first_chunk;
	return TRUE;
}

int h2_sound_read(
	unsigned long dat,
	unsigned long offset,
	unsigned long size,
	void *buffer)
{
	return dat_read(dat, offset, size, buffer);
}

boolean h2_sound_source_crc(
	unsigned long dat,
	unsigned long dat_offset,
	unsigned long raw_bytes,
	unsigned long *crc)
{
	long index = source_find((uint32_t)dat, (uint32_t)dat_offset, (uint32_t)raw_bytes);
	struct source const *s;
	unsigned char buffer[4096];
	uint32_t value = 0;
	long k;

	if (index == NONE)
		return FALSE;
	s = &h2_sound_globals.sources[index];
	for (k = 0; k < s->chunk_count; k++)
	{
		struct h2_sound_codec_chunk const *chunk = &h2_sound_globals.chunks[s->first_chunk + k];
		unsigned long done = 0;

		while (done < chunk->bytes)
		{
			unsigned long size = chunk->bytes - done < sizeof(buffer) ? chunk->bytes - done : sizeof(buffer);

			if (!dat_read(dat, chunk->offset + done, size, buffer))
				return FALSE;
			value = cache_file_crc32_update(value, buffer, (uint32_t)size);
			done += size;
		}
	}
	*crc = value;
	return TRUE;
}

long h2_sound_source_count(void)
{
	return h2_sound_globals.source_count;
}

boolean h2_sound_source_get(
	long index,
	struct h2_sound_source_info *info)
{
	struct source const *s;

	if (index < 0 || index >= h2_sound_globals.source_count)
		return FALSE;
	s = &h2_sound_globals.sources[index];
	info->dat = s->dat;
	info->dat_offset = s->dat_offset;
	info->raw_bytes = s->raw_bytes;
	info->adpcm_bytes = s->adpcm_bytes;
	info->copied = h2_sound_codec_is_copy(s->kind, s->channels, (long)s->rate, H2_SOUND_OUTPUT_RATE);
	info->permutation = s->permutation;
	return TRUE;
}

boolean h2_sound_cache_source(
	char *name,
	long name_size,
	unsigned long *map_bytes,
	unsigned long *map_crc,
	unsigned long *dat_bytes)
{
	if (!h2_sound_globals.loaded || name_size < 1)
		return FALSE;
	snprintf(name, (size_t)name_size, "h2_%s", h2_sound_globals.map_name);
	*map_bytes = h2_sound_globals.map_bytes;
	*map_crc = h2_sound_globals.map_crc;
	*dat_bytes = h2_sound_globals.dat_bytes;
	return TRUE;
}

void *h2_sound_work(
	unsigned long *bytes)
{
	*bytes = h2_sound_globals.work_bytes;
	return h2_sound_globals.work;
}
