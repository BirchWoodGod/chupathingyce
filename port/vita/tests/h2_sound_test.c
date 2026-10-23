/*
H2_SOUND_TEST.C

Tests of Halo 2 (MCC)'s sound effects made Xbox ADPCM (port/linux/src/h2_sound_codec.c,
port/linux/game/h2_gestalt.c), run by run_h2_sound_test.sh with AddressSanitizer
and UBSan:
	- synthetic Xbox ADPCM streams of sines (44.1 and 48 kHz, mono and stereo, in
	  two chunks) are made mono 22.05 kHz: the output is exactly the blocks the
	  frames call for, the sine keeps its pitch and level (0.5 dB), a tone in the
	  passband (5 kHz) is kept within 1 dB, one above the new Nyquist (15 kHz)
	  is taken out (30 dB at least), a stereo pair in phase is kept and one out
	  of phase is taken out; a mono 22.05 kHz stream is copied byte for byte
	  and followed by silence;
	- an output too short is cut off, a sink that stops stops the output, a
	  chunk outside the dat fails to read, and garbage as Opus and as ADPCM
	  (random chunk tables, random bytes, every length) stays within the output
	  and the working memory;
	- Opus: a stream of TOC-only packets (no libopus encoder is built) decodes to
	  the packets' frames;
	- with --maps <folder> (the player's MCC Halo 2 maps and sounds_neutral.dat;
	  not in this repository): the sound gestalt of zanzibar.map and shared.map
	  read for a list of sounds - every permutation's chunks within the dat, their
	  decoded bytes adding up to the permutation's, the codec known - each
	  decoded to the frames the gestalt says and made 22.05 kHz mono Xbox ADPCM
	  of the size it calls for, and, with --reference <folder> (made by
	  tools/h2mcc/h2_sound_reference.py), equal to the reference decode (Xbox
	  ADPCM exactly, Opus within 2 of 32768 on all but 0.1% of the samples:
	  libopus 1.5.2 here, the system's in the reference). Reports the decode
	  time as multiples of real time.
Exits 0 when every test passed.
*/

#include "cseries.h"
#include "h2_cache.h"
#include "h2_gestalt.h"
#include "h2_sound_codec.h"
#include "xbox_adpcm_encoder.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---------- helpers */

static int failures;
static int checks;

#define CHECK(condition, ...) \
	do \
	{ \
		checks++; \
		if (!(condition)) \
		{ \
			failures++; \
			printf("FAIL %s:%d: ", __FILE__, __LINE__); \
			printf(__VA_ARGS__); \
			printf("\n"); \
		} \
	} while (0)

struct memory
{
	uint8_t const *data;
	uint32_t size;
};

static int memory_read(void *context, uint32_t offset, uint32_t size, void *buffer)
{
	struct memory const *memory = (struct memory const *)context;

	if (offset > memory->size || size > memory->size - offset)
		return 0;
	memcpy(buffer, memory->data + offset, size);
	return 1;
}

struct collect
{
	uint8_t *bytes;
	uint32_t size;
	uint32_t pieces;
	uint32_t stop_after;
};

static int collect_sink(void *context, uint8_t const *bytes, uint32_t size, uint32_t offset)
{
	struct collect *collect = (struct collect *)context;

	if (offset != collect->size || collect->size + size > 64u * 1024 * 1024)
		return 0;
	memcpy(collect->bytes + offset, bytes, size);
	collect->size += size;
	collect->pieces++;
	return !(collect->stop_after && collect->pieces >= collect->stop_after);
}

static void *aligned_work(void **raw)
{
	size_t bytes = h2_sound_codec_work_bytes() + 32;

	*raw = malloc(bytes);
	return (void *)(((uintptr_t)*raw + 15) & ~(uintptr_t)15);
}

/* an Xbox ADPCM stream of a sine (two sines for two channels: frequencies a
and b, `phase_b` the second's sign) */
static uint8_t *make_adpcm(uint32_t frames, int channels, double rate, double a, double b, double amplitude, double sign_b,
	uint32_t *bytes)
{
	uint32_t size = xbox_adpcm_bytes(frames, channels);
	uint8_t *out = (uint8_t *)calloc(size, 1);
	struct xbox_adpcm_encoder encoder;
	uint32_t i;

	xbox_adpcm_encoder_begin(&encoder, out, size, channels);
	for (i = 0; i < frames; i++)
	{
		int frame[2];

		frame[0] = (int)lrint(amplitude * sin(2 * M_PI * a * (double)i / rate));
		frame[1] = (int)lrint(sign_b * amplitude * sin(2 * M_PI * b * (double)i / rate));
		xbox_adpcm_encoder_frame(&encoder, frame);
	}
	xbox_adpcm_encoder_finish(&encoder);
	*bytes = size;
	return out;
}

/* the stream through the codec: the mono ADPCM bytes it makes and the PCM
the mixer would make of them */
struct made
{
	uint8_t *adpcm;
	uint32_t adpcm_bytes;
	short *pcm;
	uint32_t pcm_frames;
	struct h2_sound_codec_result result;
	enum h2_sound_codec_status status;
};

static void transcode_channels(struct h2_sound_codec_stream const *stream, struct memory *memory, long output_rate, int output_channels,
	uint32_t output_bytes, uint32_t stop_after, struct made *made)
{
	void *raw;
	void *work = aligned_work(&raw);
	struct collect collect;
	static uint8_t staging[4096];
	uint32_t blocks, i;

	memset(made, 0, sizeof(*made));
	collect.bytes = (uint8_t *)calloc(output_bytes + 4096, 1);
	collect.size = 0;
	collect.pieces = 0;
	collect.stop_after = stop_after;
	made->status = h2_sound_codec_transcode(stream, memory_read, memory, work, h2_sound_codec_work_bytes(), output_rate, output_channels, staging,
		sizeof(staging), output_bytes, collect_sink, &collect, &made->result);
	made->adpcm = collect.bytes;
	made->adpcm_bytes = collect.size;
	blocks = collect.size / (XBOX_ADPCM_BLOCK_BYTES * (uint32_t)output_channels);
	made->pcm = (short *)calloc((size_t)blocks * XBOX_ADPCM_BLOCK_SAMPLES * (size_t)output_channels + 1, sizeof(short));
	for (i = 0; i < blocks; i++)
	{
		short frames[XBOX_ADPCM_BLOCK_SAMPLES * XBOX_ADPCM_MAXIMUM_CHANNELS];

		xbox_adpcm_block_decode(collect.bytes + (size_t)i * XBOX_ADPCM_BLOCK_BYTES * (size_t)output_channels, output_channels, frames);
		memcpy(made->pcm + (size_t)i * XBOX_ADPCM_BLOCK_SAMPLES * (size_t)output_channels, frames,
			XBOX_ADPCM_BLOCK_SAMPLES * (size_t)output_channels * sizeof(short));
	}
	made->pcm_frames = blocks * XBOX_ADPCM_BLOCK_SAMPLES;
	free(raw);
}

static void transcode(struct h2_sound_codec_stream const *stream, struct memory *memory, long output_rate, uint32_t output_bytes,
	uint32_t stop_after, struct made *made)
{
	transcode_channels(stream, memory, output_rate, 1, output_bytes, stop_after, made);
}

static void made_free(struct made *made)
{
	free(made->adpcm);
	free(made->pcm);
}

/* the amplitude of a sine at `frequency` in the samples (a Goertzel over the
middle of the sound, away from the filter's ends) */
static double amplitude_at(short const *pcm, uint32_t frames, double rate, double frequency)
{
	uint32_t start = frames / 8, end = frames - frames / 8, i;
	double re = 0, im = 0;

	for (i = start; i < end; i++)
	{
		re += pcm[i] * cos(2 * M_PI * frequency * (double)i / rate);
		im += pcm[i] * sin(2 * M_PI * frequency * (double)i / rate);
	}
	return 2.0 * sqrt(re * re + im * im) / (double)(end - start);
}

static double db(double ratio)
{
	return 20.0 * log10(ratio > 1e-9 ? ratio : 1e-9);
}

/* ---------- synthetic tests */

static void tone_test(char const *label, int channels, double rate, double a, double b, double sign_b, double expect_a_db_low,
	double expect_a_db_high, double check_frequency)
{
	uint32_t frames = (uint32_t)rate;
	uint32_t bytes;
	uint8_t *adpcm = make_adpcm(frames, channels, rate, a, b, 12000.0, sign_b, &bytes);
	struct h2_sound_codec_chunk chunks[2];
	struct h2_sound_codec_stream stream;
	struct memory memory = { adpcm, bytes };
	uint32_t out_frames = h2_sound_codec_output_frames(frames, (long)rate, 22050);
	uint32_t out_bytes = xbox_adpcm_bytes(out_frames, 1);
	struct made made;
	uint32_t block_bytes = (uint32_t)XBOX_ADPCM_BLOCK_BYTES * (uint32_t)channels;
	uint32_t half = (bytes / block_bytes / 2) * block_bytes;
	double level;

	chunks[0].offset = 0;
	chunks[0].bytes = half;
	chunks[1].offset = half;
	chunks[1].bytes = bytes - half;
	stream.kind = H2_SOUND_CODEC_KIND_XBOX_ADPCM;
	stream.channels = channels;
	stream.rate = (long)rate;
	stream.frames = frames;
	stream.chunk_count = 2;
	stream.chunks = chunks;
	transcode(&stream, &memory, 22050, out_bytes, 0, &made);
	CHECK(made.status == _h2_sound_codec_ok, "%s: status %s", label, h2_sound_codec_status_describe(made.status));
	CHECK(made.adpcm_bytes == out_bytes, "%s: %u bytes, wanted %u", label, made.adpcm_bytes, out_bytes);
	CHECK(made.result.frames_decoded == out_frames, "%s: %u frames, wanted %u", label, made.result.frames_decoded, out_frames);
	level = db(amplitude_at(made.pcm, made.result.frames_decoded, 22050.0, check_frequency) / 12000.0);
	CHECK(level >= expect_a_db_low && level <= expect_a_db_high, "%s: %.0f Hz at %.2f dB, wanted %.2f to %.2f", label,
		check_frequency, level, expect_a_db_low, expect_a_db_high);
	made_free(&made);
	free(adpcm);
}

static void synthetic_tests(void)
{
	/* pitch and level kept */
	tone_test("440 Hz 44.1k mono", 1, 44100.0, 440.0, 440.0, 1.0, -0.6, 0.4, 440.0);
	tone_test("440 Hz 48k mono", 1, 48000.0, 440.0, 440.0, 1.0, -0.6, 0.4, 440.0);
	tone_test("5 kHz 44.1k mono", 1, 44100.0, 5000.0, 5000.0, 1.0, -1.0, 0.6, 5000.0);
	tone_test("5 kHz 48k mono", 1, 48000.0, 5000.0, 5000.0, 1.0, -1.0, 0.6, 5000.0);
	/* above the new Nyquist (11025 Hz): 15 kHz folds to 7.1 kHz (44.1k) and 14 kHz to 8.05 kHz (48k) */
	tone_test("15 kHz 44.1k aliased", 1, 44100.0, 15000.0, 15000.0, 1.0, -90.0, -30.0, 7100.0);
	tone_test("14 kHz 48k aliased", 1, 48000.0, 14000.0, 14000.0, 1.0, -90.0, -30.0, 8050.0);
	/* a stereo pair: in phase kept, out of phase taken out (mixed to mono) */
	tone_test("stereo in phase", 2, 44100.0, 440.0, 440.0, 1.0, -0.6, 0.4, 440.0);
	tone_test("stereo out of phase", 2, 44100.0, 440.0, 440.0, -1.0, -140.0, -30.0, 440.0);
	tone_test("stereo L only", 2, 44100.0, 440.0, 880.0, 0.0, -6.6, -5.4, 440.0);

	/* a mono 22.05 kHz stream is copied as it lies, silence after it */
	{
		uint32_t bytes;
		uint8_t *adpcm = make_adpcm(8192, 1, 22050.0, 440.0, 440.0, 8000.0, 1.0, &bytes);
		struct h2_sound_codec_chunk chunks[2];
		struct h2_sound_codec_stream stream;
		struct memory memory = { adpcm, bytes };
		struct made made;
		uint32_t out_bytes = bytes + 5 * XBOX_ADPCM_BLOCK_BYTES, i;
		uint32_t half = (bytes / XBOX_ADPCM_BLOCK_BYTES / 2) * XBOX_ADPCM_BLOCK_BYTES;

		chunks[0].offset = 0;
		chunks[0].bytes = half;
		chunks[1].offset = half;
		chunks[1].bytes = bytes - half;
		stream.kind = H2_SOUND_CODEC_KIND_XBOX_ADPCM;
		stream.channels = 1;
		stream.rate = 22050;
		stream.frames = 8192;
		stream.chunk_count = 2;
		stream.chunks = chunks;
		CHECK(h2_sound_codec_is_copy(stream.kind, 1, 22050, 22050, 1), "a 22 kHz mono ADPCM stream is a copy");
		CHECK(!h2_sound_codec_is_copy(stream.kind, 2, 22050, 22050, 1), "a stereo one is not");
		CHECK(!h2_sound_codec_is_copy(H2_SOUND_CODEC_KIND_OPUS, 1, 48000, 22050, 1), "Opus is not");
		transcode(&stream, &memory, 22050, out_bytes, 0, &made);
		CHECK(made.status == _h2_sound_codec_ok && made.result.copied, "copy: status %d copied %d", (int)made.status, made.result.copied);
		CHECK(made.adpcm_bytes == out_bytes, "copy: %u bytes, wanted %u", made.adpcm_bytes, out_bytes);
		CHECK(!memcmp(made.adpcm, adpcm, bytes), "copy: the blocks are not the source's");
		for (i = bytes; i < out_bytes; i++)
		{
			if (made.adpcm[i])
				break;
		}
		CHECK(i == out_bytes, "copy: the silence after the blocks is not zero (byte %u)", i);
		made_free(&made);
		/* too short an output: cut off at the blocks that fit */
		transcode(&stream, &memory, 22050, 3 * XBOX_ADPCM_BLOCK_BYTES, 0, &made);
		CHECK(made.adpcm_bytes == 3 * XBOX_ADPCM_BLOCK_BYTES && !memcmp(made.adpcm, adpcm, made.adpcm_bytes), "copy cut off: %u bytes",
			made.adpcm_bytes);
		made_free(&made);
		transcode(&stream, &memory, 22050, out_bytes, 2, &made);
		CHECK(made.result.stopped, "copy: a sink that stops stops the output");
		made_free(&made);
		free(adpcm);
	}

	/* stereo kept: 44.1 kHz stereo ADPCM copied as it lies; 48 kHz stereo taken to 22.05 kHz keeps its sides apart */
	{
		uint32_t bytes;
		uint8_t *adpcm = make_adpcm(44100, 2, 44100.0, 440.0, 1000.0, 8000.0, 1.0, &bytes);
		struct h2_sound_codec_chunk chunk = { 0, bytes };
		struct h2_sound_codec_stream stream;
		struct memory memory = { adpcm, bytes };
		struct made made;

		stream.kind = H2_SOUND_CODEC_KIND_XBOX_ADPCM;
		stream.channels = 2;
		stream.rate = 44100;
		stream.frames = 44100;
		stream.chunk_count = 1;
		stream.chunks = &chunk;
		CHECK(h2_sound_codec_is_copy(stream.kind, 2, 44100, 44100, 2), "stereo 44.1 kHz is a copy at 44.1 kHz stereo");
		CHECK(!h2_sound_codec_is_copy(stream.kind, 2, 44100, 44100, 1), "but not into mono");
		transcode_channels(&stream, &memory, 44100, 2, bytes + 4 * 72, 0, &made);
		CHECK(made.result.copied && made.adpcm_bytes == bytes + 4 * 72 && !memcmp(made.adpcm, adpcm, bytes), "stereo copy: %u bytes", made.adpcm_bytes);
		made_free(&made);
		transcode_channels(&stream, &memory, 22050, 2, xbox_adpcm_bytes(h2_sound_codec_output_frames(44100, 44100, 22050), 2), 0, &made);
		CHECK(made.status == _h2_sound_codec_ok && !made.result.copied, "stereo converted: %s", h2_sound_codec_status_describe(made.status));
		{
			uint32_t frames = made.pcm_frames, i;
			double left_440 = 0, left_1000 = 0, right_440 = 0, right_1000 = 0, re, im;
			short *l = (short *)calloc(frames, sizeof(short)), *r = (short *)calloc(frames, sizeof(short));

			for (i = 0; i < frames; i++)
			{
				l[i] = made.pcm[2 * i];
				r[i] = made.pcm[2 * i + 1];
			}
			left_440 = amplitude_at(l, frames, 22050.0, 440.0);
			left_1000 = amplitude_at(l, frames, 22050.0, 1000.0);
			right_440 = amplitude_at(r, frames, 22050.0, 440.0);
			right_1000 = amplitude_at(r, frames, 22050.0, 1000.0);
			(void)re;
			(void)im;
			CHECK(left_440 > 7000 && left_1000 < 300 && right_1000 > 7000 && right_440 < 300, "stereo sides apart: L %.0f/%.0f R %.0f/%.0f",
				left_440, left_1000, right_440, right_1000);
			free(l);
			free(r);
		}
		made_free(&made);
		free(adpcm);
	}

	/* converted outputs: too short cut off, a sink that stops, a chunk outside the dat */
	{
		uint32_t bytes;
		uint8_t *adpcm = make_adpcm(44100, 1, 44100.0, 440.0, 440.0, 8000.0, 1.0, &bytes);
		struct h2_sound_codec_chunk chunk = { 0, bytes };
		struct h2_sound_codec_stream stream;
		struct memory memory = { adpcm, bytes };
		struct made made;

		stream.kind = H2_SOUND_CODEC_KIND_XBOX_ADPCM;
		stream.channels = 1;
		stream.rate = 44100;
		stream.frames = 44100;
		stream.chunk_count = 1;
		stream.chunks = &chunk;
		transcode(&stream, &memory, 22050, 10 * XBOX_ADPCM_BLOCK_BYTES, 0, &made);
		CHECK(made.status == _h2_sound_codec_ok && made.adpcm_bytes == 10 * XBOX_ADPCM_BLOCK_BYTES, "short output: %u bytes",
			made.adpcm_bytes);
		made_free(&made);
		transcode(&stream, &memory, 22050, 600 * XBOX_ADPCM_BLOCK_BYTES, 1, &made);
		CHECK(made.result.stopped && made.adpcm_bytes <= 2u * 4096, "a sink that stops: stopped %d bytes %u", made.result.stopped,
			made.adpcm_bytes);
		made_free(&made);
		chunk.offset = bytes - 100;
		transcode(&stream, &memory, 22050, 200 * XBOX_ADPCM_BLOCK_BYTES, 0, &made);
		CHECK(made.status == _h2_sound_codec_read_failed || made.status == _h2_sound_codec_bad_stream, "a chunk past the dat: %s",
			h2_sound_codec_status_describe(made.status));
		made_free(&made);
		chunk.offset = 0xFFFFFFF0u;
		transcode(&stream, &memory, 22050, 200 * XBOX_ADPCM_BLOCK_BYTES, 0, &made);
		CHECK(made.status != _h2_sound_codec_ok, "a chunk at the end of the 32 bits: %s", h2_sound_codec_status_describe(made.status));
		made_free(&made);
		free(adpcm);
	}

	/* bad arguments and unsupported formats */
	{
		struct h2_sound_codec_stream stream;
		struct made made;
		struct memory memory = { (uint8_t const *)"", 0 };
		struct h2_sound_codec_chunk chunk = { 0, 0 };

		memset(&stream, 0, sizeof(stream));
		stream.kind = H2_SOUND_CODEC_KIND_OPUS;
		stream.channels = 3;
		stream.rate = 48000;
		stream.chunks = &chunk;
		stream.chunk_count = 1;
		transcode(&stream, &memory, 22050, 360, 0, &made);
		CHECK(made.status == _h2_sound_codec_bad_arguments, "three channels: %s", h2_sound_codec_status_describe(made.status));
		made_free(&made);
		stream.channels = 1;
		stream.rate = 44100;
		transcode(&stream, &memory, 22050, 360, 0, &made);
		CHECK(made.status == _h2_sound_codec_unsupported, "Opus at 44.1 kHz: %s", h2_sound_codec_status_describe(made.status));
		made_free(&made);
		stream.rate = 48000;
		transcode(&stream, &memory, 99999, 360, 0, &made);
		CHECK(made.status == _h2_sound_codec_unsupported, "an output rate above 48 kHz: %s", h2_sound_codec_status_describe(made.status));
		made_free(&made);
		CHECK(h2_sound_codec_output_frames(1000, 48000, 22050) == 460, "460 frames of 1000 at 48 kHz: %u",
			h2_sound_codec_output_frames(1000, 48000, 22050));
		CHECK(h2_sound_codec_output_frames(1000, 500, 22050) == 0, "rates out of bounds are 0");
	}

	/* Opus: packets of the TOC alone, the last one's length negated */
	{
		uint8_t data[3 * 3 * 4];
		struct h2_sound_codec_chunk chunk;
		struct h2_sound_codec_stream stream;
		struct memory memory;
		struct made made;
		uint32_t i, size = 0;

		for (i = 0; i < 12; i++)
		{
			int last = i == 11;
			uint16_t length = last ? (uint16_t)(65536 - 1) : 1;

			data[size++] = (uint8_t)(length & 0xFF);
			data[size++] = (uint8_t)(length >> 8);
			data[size++] = 0xE8;
		}
		memory.data = data;
		memory.size = size;
		chunk.offset = 0;
		chunk.bytes = size;
		stream.kind = H2_SOUND_CODEC_KIND_OPUS;
		stream.channels = 1;
		stream.rate = 48000;
		stream.frames = 12 * 240;
		stream.chunk_count = 1;
		stream.chunks = &chunk;
		transcode(&stream, &memory, 22050, xbox_adpcm_bytes(h2_sound_codec_output_frames(12 * 240, 48000, 22050), 1), 0, &made);
		CHECK(made.status == _h2_sound_codec_ok, "opus packets: %s", h2_sound_codec_status_describe(made.status));
		CHECK(made.result.source_frames == 12 * 240, "opus packets: %u source frames, wanted %u", made.result.source_frames, 12 * 240);
		made_free(&made);
	}

	/* garbage */
	{
		uint32_t seed = 12345;
		int round;

		for (round = 0; round < 3000; round++)
		{
			uint8_t data[2048];
			struct h2_sound_codec_chunk chunks[4];
			struct h2_sound_codec_stream stream;
			struct memory memory;
			struct made made;
			uint32_t i, count;

			for (i = 0; i < sizeof(data); i++)
			{
				seed = seed * 1664525u + 1013904223u;
				data[i] = (uint8_t)(seed >> 24);
				if (round % 3 == 0 && (i % 3) == 2)
					data[i] = 0xE8;
			}
			seed = seed * 1664525u + 1013904223u;
			count = 1 + (seed >> 24) % 4;
			for (i = 0; i < count; i++)
			{
				seed = seed * 1664525u + 1013904223u;
				chunks[i].offset = (seed >> 8) % (sizeof(data) + 64);
				seed = seed * 1664525u + 1013904223u;
				chunks[i].bytes = (seed >> 8) % (sizeof(data) + 64);
			}
			memory.data = data;
			memory.size = sizeof(data);
			stream.kind = round & 1 ? H2_SOUND_CODEC_KIND_OPUS : H2_SOUND_CODEC_KIND_XBOX_ADPCM;
			stream.channels = 1 + (round >> 1 & 1);
			stream.rate = stream.kind == H2_SOUND_CODEC_KIND_OPUS ? 48000 : 44100;
			stream.frames = 20000;
			stream.chunk_count = count;
			stream.chunks = chunks;
			transcode(&stream, &memory, 22050, 40 * XBOX_ADPCM_BLOCK_BYTES, 0, &made);
			CHECK(made.adpcm_bytes <= 40 * XBOX_ADPCM_BLOCK_BYTES, "garbage: %u bytes", made.adpcm_bytes);
			made_free(&made);
		}
	}
}

/* ---------- the player's maps */

static double now_seconds(void)
{
	struct timespec t;

	clock_gettime(CLOCK_MONOTONIC, &t);
	return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

struct frames_collect
{
	short *pcm;
	uint32_t count;
	uint32_t capacity;
};

static void frames_give(void *context, int value)
{
	struct frames_collect *c = (struct frames_collect *)context;

	if (c->count < c->capacity)
		c->pcm[c->count] = (short)value;
	c->count++;
}

struct dat
{
	uint8_t *data;
	uint32_t size;
};

static int dat_open(struct dat *dat, char const *path)
{
	FILE *file = fopen(path, "rb");
	long size;

	dat->data = NULL;
	if (!file)
		return 0;
	fseek(file, 0, SEEK_END);
	size = ftell(file);
	fseek(file, 0, SEEK_SET);
	dat->data = (uint8_t *)malloc((size_t)size);
	if (!dat->data || fread(dat->data, 1, (size_t)size, file) != (size_t)size)
	{
		free(dat->data);
		dat->data = NULL;
		fclose(file);
		return 0;
	}
	dat->size = (uint32_t)size;
	fclose(file);
	return 1;
}

static char const *const probe_names[] =
{
	"sound\\weapons\\smg\\fire", "sound\\weapons\\magnum\\magnum_fire", "sound\\weapons\\battle_rifle\\fire_burst",
	"sound\\weapons\\plasma_rifle\\plasma_rifle_fire", "sound\\weapons\\shotgun\\fire", "sound\\weapons\\sniper_rifle\\fire",
	"sound\\weapons\\rocket_launcher\\fire", "sound\\weapons\\needler\\fire", "sound\\weapons\\frag_grenade\\frag_expl",
	"sound\\vehicles\\warthog\\new_warthog_left\\track1\\loop", "sound\\vehicles\\ghost\\ghost_left\\track1\\loop",
	"sound\\characters\\footsteps\\chief\\dirt\\walk", "sound\\characters\\footsteps\\chief\\water_shallow\\run",
	"sound\\materials\\hard\\terrain_stone\\stone_med", "sound\\weapons\\impacts_riccs\\bullet_impact_metal_thick",
	"sound\\ui\\shield_hit", "sound\\ui\\shield_charge\\charge\\loop", "sound\\ui\\pickup_health",
	"sound\\characters\\masterchief\\mc_warthog_d_enter", "sound\\dialog\\combat\\masterchief\\death",
	"sound\\dialog\\combat\\masterchief\\pain", "sound\\characters\\bodyfalls\\generic_non_havok",
	"sound\\weapons\\flag\\flag_ready", "sound\\vehicles\\warthog\\jeep_crash_hard"
};

static char const *const dat_files[] = { "neutral", "en", "sp", "de", "fr", "it" };

static void maps_test(char const *folder, char const *reference)
{
	char why[160];
	struct h2_cache *caches[2];
	struct h2_gestalt *gestalts[2];
	struct dat dats[6];
	char path[600];
	long name_index, c;
	unsigned long permutations_tested = 0, bytes_decoded = 0;
	double audio_seconds = 0, decode_seconds = 0, transcode_seconds = 0;
	unsigned long compared = 0, mismatched = 0, exact_checks = 0;
	FILE *index = NULL;

	memset(dats, 0, sizeof(dats));
	for (c = 0; c < 6; c++)
	{
		snprintf(path, sizeof(path), "%s/sounds_%s.dat", folder, dat_files[c]);
		dat_open(&dats[c], path);
	}
	CHECK(dats[0].data != NULL, "sounds_neutral.dat is not in %s", folder);
	if (!dats[0].data)
		return;
	snprintf(path, sizeof(path), "%s/", folder);
	caches[0] = h2_cache_open(path, "zanzibar", why, sizeof(why));
	caches[1] = h2_cache_open(path, "shared", why, sizeof(why));
	CHECK(caches[0] && caches[1], "zanzibar.map and shared.map: %s", why);
	if (!caches[0] || !caches[1])
		return;
	gestalts[0] = h2_gestalt_open(caches[0]);
	gestalts[1] = h2_gestalt_open(caches[1]);
	CHECK(gestalts[0] && gestalts[1], "the maps' sound gestalts");
	if (reference)
	{
		snprintf(path, sizeof(path), "%s/index.txt", reference);
		index = fopen(path, "r");
	}
	for (name_index = 0; name_index < (long)(sizeof(probe_names) / sizeof(probe_names[0])); name_index++)
	{
		long which = -1, i, count;
		struct h2_cache_tag tag;
		struct h2_snd snd;
		long r;
		long n = 0;
		int channels, opus;
		long rate;

		for (c = 0; c < 2 && which < 0; c++)
		{
			count = h2_cache_tag_count(caches[c]);
			for (i = 0; i < count; i++)
			{
				if (h2_cache_tag_get(caches[c], i, &tag) && tag.group_tag == 'snd!' && tag.address && tag.size &&
					h2_cache_address_source(caches[c], tag.address) == 0 &&
					!strcmp(h2_cache_tag_name(caches[c], i), probe_names[name_index]))
				{
					which = c;
					break;
				}
			}
		}
		CHECK(which >= 0, "%s is in neither map", probe_names[name_index]);
		if (which < 0 || !gestalts[which])
			continue;
		CHECK(h2_gestalt_sound(gestalts[which], tag.address, &snd), "%s: the tag", probe_names[name_index]);
		channels = h2_gestalt_codec_channels(snd.codec);
		rate = h2_gestalt_codec_rate(snd.codec);
		opus = h2_gestalt_codec_is_opus(snd.codec);
		CHECK(channels && rate, "%s: codec %d is not one the port knows", probe_names[name_index], (int)snd.codec);
		if (!channels || !rate)
			continue;
		for (r = 0; r < snd.range_count; r++)
		{
			struct h2_snd_range range;
			long k;

			CHECK(h2_gestalt_range(gestalts[which], snd.first_range + r, &range), "%s: range %ld", probe_names[name_index], r);
			for (k = 0; k < range.permutation_count; k++, n++)
			{
				struct h2_snd_permutation permutation;
				struct h2_sound_codec_chunk chunk_pool[H2_SOUND_CODEC_MAXIMUM_CHUNKS];
				struct h2_sound_codec_stream stream;
				unsigned long decoded_sum = 0;
				long j;
				int dat = 0;
				struct memory memory;
				void *raw;
				void *work = aligned_work(&raw);
				struct frames_collect collected;
				uint32_t produced = 0;
				double started;
				enum h2_sound_codec_status status;

				if (!h2_gestalt_permutation(gestalts[which], range.first_permutation + k, 0, &permutation))
				{
					CHECK(0, "%s: permutation %ld", probe_names[name_index], range.first_permutation + k);
					free(raw);
					continue;
				}
				CHECK(permutation.chunk_count >= 1 && permutation.chunk_count <= H2_SOUND_CODEC_MAXIMUM_CHUNKS,
					"%s: %d chunks", probe_names[name_index], (int)permutation.chunk_count);
				if (permutation.chunk_count < 1 || permutation.chunk_count > H2_SOUND_CODEC_MAXIMUM_CHUNKS)
				{
					free(raw);
					continue;
				}
				for (j = 0; j < permutation.chunk_count; j++)
				{
					struct h2_snd_chunk chunk;

					if (!h2_gestalt_chunk(gestalts[which], 0, permutation.first_chunk + j, &chunk))
					{
						CHECK(0, "%s: chunk %ld", probe_names[name_index], permutation.first_chunk + j);
						break;
					}
					chunk_pool[j].offset = (uint32_t)chunk.offset;
					chunk_pool[j].bytes = (uint32_t)chunk.bytes;
					decoded_sum += chunk.decoded_bytes;
				}
				CHECK(decoded_sum == permutation.decoded_bytes, "%s: chunks decode to %lu bytes, the permutation says %lu",
					probe_names[name_index], decoded_sum, (unsigned long)permutation.decoded_bytes);
				/* (the dat the reference found it in, else neutral) */
				if (index)
				{
					char line[300], safe[200];
					int idx, dat_offset_ref;
					unsigned decoded_ref;
					char dat_name[16];
					int rate_ref, channels_ref;
					size_t s;

					snprintf(safe, sizeof(safe), "%s", probe_names[name_index]);
					for (s = 0; safe[s]; s++)
						if (safe[s] == '\\')
							safe[s] = '_';
					rewind(index);
					while (fgets(line, sizeof(line), index))
					{
						char name_ref[200];

						if (sscanf(line, "%199s %d %15s %d %u %d %d", name_ref, &idx, dat_name, &dat_offset_ref, &decoded_ref, &rate_ref,
							&channels_ref) == 7 && !strcmp(name_ref, safe) && idx == n)
						{
							for (dat = 0; dat < 6 && strcmp(dat_files[dat], dat_name); dat++)
								;
							if (dat >= 6)
								dat = 0;
							break;
						}
					}
				}
				memory.data = dats[dat].data;
				memory.size = dats[dat].size;
				stream.kind = opus ? H2_SOUND_CODEC_KIND_OPUS : H2_SOUND_CODEC_KIND_XBOX_ADPCM;
				stream.channels = channels;
				stream.rate = rate;
				stream.frames = (uint32_t)(permutation.decoded_bytes / (2UL * (unsigned long)channels));
				stream.chunk_count = (uint32_t)permutation.chunk_count;
				stream.chunks = chunk_pool;
				collected.capacity = stream.frames + 16;
				collected.pcm = (short *)calloc(collected.capacity, sizeof(short));
				collected.count = 0;
				started = now_seconds();
				status = h2_sound_codec_decode(&stream, memory_read, &memory, work, h2_sound_codec_work_bytes(), frames_give, &collected,
					&produced);
				decode_seconds += now_seconds() - started;
				CHECK(status == _h2_sound_codec_ok, "%s %ld: %s", probe_names[name_index], n, h2_sound_codec_status_describe(status));
				CHECK(produced == stream.frames, "%s %ld: %u frames decoded, the tag says %u", probe_names[name_index], n, produced, stream.frames);
				audio_seconds += (double)stream.frames / (double)rate;
				bytes_decoded += permutation.decoded_bytes;
				permutations_tested++;
				/* the reference */
				if (reference)
				{
					char safe[200], file_name[600];
					size_t s;
					FILE *file;

					snprintf(safe, sizeof(safe), "%s", probe_names[name_index]);
					for (s = 0; safe[s]; s++)
						if (safe[s] == '\\')
							safe[s] = '_';
					snprintf(file_name, sizeof(file_name), "%s/%s.%ld.pcm", reference, safe, n);
					file = fopen(file_name, "rb");
					if (file)
					{
						short *ref = (short *)malloc((size_t)stream.frames * sizeof(short) + 8);
						size_t got = fread(ref, sizeof(short), stream.frames, file);
						size_t q;
						unsigned long bad = 0;

						CHECK(got == stream.frames, "%s %ld: the reference has %zu frames", probe_names[name_index], n, got);
						for (q = 0; q < got && q < produced; q++)
						{
							int difference = abs(ref[q] - collected.pcm[q]);

							if (opus ? difference > 2 : difference != 0)
								bad++;
						}
						compared += got;
						mismatched += bad;
						exact_checks++;
						CHECK(opus ? bad * 1000 <= got : bad == 0, "%s %ld: %lu of %zu samples differ from the reference", probe_names[name_index], n,
							bad, got);
						free(ref);
						fclose(file);
					}
				}
				/* the permutation made 22.05 kHz mono Xbox ADPCM: its size, and not silent */
				{
					struct made made;
					uint32_t out_frames = h2_sound_codec_output_frames(stream.frames, rate, 22050);
					uint32_t out_bytes = xbox_adpcm_bytes(out_frames, 1);
					double rms = 0;
					uint32_t q;

					double transcode_started = now_seconds();

					transcode(&stream, &memory, 22050, out_bytes, 0, &made);
					transcode_seconds += now_seconds() - transcode_started;
					CHECK(made.status == _h2_sound_codec_ok, "%s %ld transcoded: %s", probe_names[name_index], n,
						h2_sound_codec_status_describe(made.status));
					CHECK(made.adpcm_bytes == out_bytes && made.result.frames_decoded == out_frames,
						"%s %ld: %u bytes and %u frames, wanted %u and %u", probe_names[name_index], n, made.adpcm_bytes,
						made.result.frames_decoded, out_bytes, out_frames);
					for (q = 0; q < made.result.frames_decoded; q++)
						rms += (double)made.pcm[q] * made.pcm[q];
					rms = sqrt(rms / (made.result.frames_decoded ? made.result.frames_decoded : 1));
					CHECK(rms > 20.0, "%s %ld is silent (RMS %.1f)", probe_names[name_index], n, rms);
					made_free(&made);
				}
				free(collected.pcm);
				free(raw);
			}
		}
		CHECK(n > 0, "%s has no permutations", probe_names[name_index]);
	}
	printf("maps: %lu permutations of %zu sounds, %.1f s of audio decoded in %.3f s (%.0f times real time per core), then made "
		"22.05 kHz mono Xbox ADPCM in %.3f s (%.0f times real time), %lu KB of decoded PCM%s\n", permutations_tested,
		sizeof(probe_names) / sizeof(probe_names[0]), audio_seconds, decode_seconds,
		decode_seconds > 0 ? audio_seconds / decode_seconds : 0.0, transcode_seconds,
		transcode_seconds > 0 ? audio_seconds / transcode_seconds : 0.0, bytes_decoded / 1024, reference ? "" : " (no reference)");
	if (reference)
		printf("maps: %lu permutations compared with the reference, %lu samples, %lu different\n", exact_checks, compared, mismatched);
	if (index)
		fclose(index);
	for (c = 0; c < 2; c++)
	{
		h2_gestalt_close(gestalts[c]);
		h2_cache_close(caches[c]);
	}
	for (c = 0; c < 6; c++)
		free(dats[c].data);
}

int main(int argc, char **argv)
{
	char const *maps = NULL, *reference = NULL;
	int i;

	for (i = 1; i < argc; i++)
	{
		if (!strcmp(argv[i], "--maps") && i + 1 < argc)
			maps = argv[++i];
		else if (!strcmp(argv[i], "--reference") && i + 1 < argc)
			reference = argv[++i];
	}
	synthetic_tests();
	if (maps)
		maps_test(maps, reference);
	else
		printf("no --maps: the player's maps are not tested\n");
	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
