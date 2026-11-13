/*
DSOUND_SDL.C

Xbox DirectSound for the Linux build: a software mixer on an SDL3 audio
stream.

The game plays everything through DirectSound streams: 16-bit stereo PCM
(music and other uncompressed sounds) and Xbox ADPCM, mono or stereo, at 22
or 44 kHz. A packet is decoded to 16-bit PCM by the mixer as it plays it
(ADPCM a 64-sample block at a time, as far as each mix reaches), before it
completes: the sound cache may reuse its memory once it has. The mixer runs
on SDL's audio thread; for every voice it resamples to the output rate
(which is how SetFrequency changes pitch: linear interpolation, in fixed
point positions and with NEON where there is one) and applies:
	- the stream volume (millibels),
	- the front left and right mix bin volumes of 2D voices,
	- for 3D voices, DirectSound's inverse distance rolloff between the
	  minimum and maximum distance, an equal power pan from the source's
	  direction in listener space, and the low frequency part of the I3DL2
	  direct path, obstruction and occlusion levels.
Doppler, the high frequency filters, cones and I3DL2 reverb are not
modelled. A look-ahead limiter keeps the sum of the voices under full scale
(limit).

Packets the mixer has finished are completed from DirectSoundDoWork, which
the game calls every frame, and from Flush, never from the audio thread:
the game's completion callback is not meant to run concurrently with it.

Without an audio device, a clock thread runs the same mixer into a scratch
buffer, so streams still drain at their real rate.

audio.volume sets the master volume (default 1.0); audio.enabled = false
skips opening a device (port_config.c). audio.music_volume, effects_volume,
dialogue_volume and ambience_volume scale Halo's sound classes (the game's
sound manager asks halo_sound_class_volume for each sound's gain, Halo CE's
and Halo 2's alike); all five live - the settings panel and the menus'
SOUND page set their variables and bump halo_settings_generation.
*/

#include "platform.h"
#include "sdl_platform.h"
#include "port_config.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#ifdef HALO_VITA
#include "vita_compat.h"
#endif
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#define OUTPUT_RATE 48000
#define OUTPUT_CHANNELS 2
#define MAXIMUM_STREAM_PACKETS 64
#define MIX_CHUNK_FRAMES 1024

#define XBOX_ADPCM_BLOCK_BYTES 36
#define XBOX_ADPCM_BLOCK_SAMPLES 64

/* ---------- voices */

struct voice_packet
{
	XMEDIAPACKET packet;
	short *samples;           /* interleaved, source channel count; NULL until decoded */
	unsigned long frames;
	BOOL finished;            /* played out by the mixer, not yet completed */
	BOOL decoded;             /* samples made from packet.pvBuffer (mix_voice_packet) */
	unsigned long decoded_frames; /* the frames decoded so far (ADPCM: as the mixer reaches them) */
#ifdef HALO_VITA
	BOOL ngs_given;           /* (HALO_VITA_NGS) a buffer of the stream's NGS voice */
#endif
};

struct sdl_stream
{
	/* must be first: in C an IDirectSoundStream is just { lpVtbl } */
	IDirectSoundStream object;
	struct sdl_stream *next;
	ULONG reference_count;
	LPFNXMEDIAOBJECTCALLBACK callback;
	LPVOID context;

	/* format */
	BOOL adpcm;
	unsigned long channels;
	DWORD sample_rate;
	DWORD frequency;

	BOOL paused;

	/* 2D gains */
	float volume;             /* SetVolume */
	float mix_left, mix_right;
	float headroom;

	/* 3D */
	BOOL has_3d;
	DWORD mode;
	float position[3];
	float minimum_distance, maximum_distance;
	float i3dl2_gain;

	struct voice_packet packets[MAXIMUM_STREAM_PACKETS];
	unsigned long packet_head;
	unsigned long packet_count;
	/* position inside the head packet, in source frames */
	double cursor;
	/* the last frame of the previous packet, for interpolating across packets */
	float previous[2];
	/* (Halo 2's radio lines) this voice through the filter, its state */
	BOOL radio;
	float radio_state[2][4][2];
	/* gains the mixer is ramping from, to avoid clicks */
	float current_left, current_right;
	BOOL gains_valid;
	/* the mix pass that last mixed this voice (mix) */
	unsigned long mix_pass;
#ifdef HALO_VITA
	/* (HALO_VITA_NGS: ngs_sync) the NGS voice playing this stream (-1: none),
	whether it plays now, paused, whether NGS mixes the stream this granule,
	and the flushes since it last looked */
	int ngs_voice;
	BOOL ngs_playing, ngs_paused, ngs_active;
	unsigned long ngs_flushes, ngs_flushes_seen;
#endif
};

static pthread_mutex_t mixer_lock = PTHREAD_MUTEX_INITIALIZER;
/* the voices' and the listener's parameters (volumes, positions, pitch,
pause): the game sets them under this lock alone, held for a few stores,
and the mixer reads a voice's under it at the start of its mix, so the
dozens of parameter calls a frame never wait for a mix */
static pthread_mutex_t parameter_lock = PTHREAD_MUTEX_INITIALIZER;
static struct sdl_stream *streams;

/* the listener, in DirectSound's left-handed +y up space */
static struct
{
	float position[3];
	float front[3];
	float top[3];
	float rolloff_factor;
	/* meters a unit (SetDistanceFactor): the game sets 3.048, a world unit
	being 10 feet. Only Doppler, which is not modelled, would use it */
	float distance_factor;
} listener = { { 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, 1.0f, 1.0f };

static volatile float master_volume = 1.0f;

/* ---------- the volumes (1.2.0 menu rework: Settings > Sound, owner Nov 5) */

extern volatile unsigned long halo_settings_generation;

enum { VOLUME_MUSIC, VOLUME_EFFECTS, VOLUME_DIALOGUE, VOLUME_AMBIENCE, NUMBER_OF_VOLUMES };
static float class_volumes[NUMBER_OF_VOLUMES] = { 1.0f, 1.0f, 1.0f, 1.0f };
static unsigned long volumes_generation = ~0ul;

/* a volume: its variable as the settings panel and the menus set it, else config.toml's; 0 to 1 */
static float volume_read(char const *variable, char const *name)
{
	char const *value = getenv(variable);
	double volume = value && *value ? strtod(value, NULL) : config_real(name);

	return volume < 0.0 ? 0.0f : volume > 1.0 ? 1.0f : (float)volume;
}

static void volumes_read(void)
{
	unsigned long generation = halo_settings_generation;

	if (generation == volumes_generation)
		return;
	volumes_generation = generation;
	master_volume = volume_read("HALO_VOLUME", "audio.volume");
	class_volumes[VOLUME_MUSIC] = volume_read("HALO_MUSIC_VOLUME", "audio.music_volume");
	class_volumes[VOLUME_EFFECTS] = volume_read("HALO_EFFECTS_VOLUME", "audio.effects_volume");
	class_volumes[VOLUME_DIALOGUE] = volume_read("HALO_DIALOGUE_VOLUME", "audio.dialogue_volume");
	class_volumes[VOLUME_AMBIENCE] = volume_read("HALO_AMBIENCE_VOLUME", "audio.ambience_volume");
}

/* (sound_manager.c sound_manager_master_gain, the main thread) a Halo sound class's volume: music (32),
dialogue (the units' 19 and the scripts' 44, 46, 47), ambience (33 to 35), effects (the rest) - Halo 2's
sounds are given these classes as they load (h2_sound.c sound_class_from_halo2) */
float halo_sound_class_volume(short class_index)
{
	volumes_read();
	switch (class_index)
	{
	case 32:
		return class_volumes[VOLUME_MUSIC];
	case 19:
	case 44:
	case 46:
	case 47:
		return class_volumes[VOLUME_DIALOGUE];
	case 33:
	case 34:
	case 35:
		return class_volumes[VOLUME_AMBIENCE];
	default:
		return class_volumes[VOLUME_EFFECTS];
	}
}

static float gain_from_millibels(LONG millibels)
{
	if (millibels <= DSBVOLUME_MIN)
		return 0.0f;
	return powf(10.0f, (float)millibels / 2000.0f);
}

/* ---------- decoding */

static const int ima_index_table[16] =
{
	-1, -1, -1, -1, 2, 4, 6, 8,
	-1, -1, -1, -1, 2, 4, 6, 8,
};

static const int ima_step_table[89] =
{
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
	50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230,
	253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963,
	1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327,
	3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442,
	11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794,
	32767,
};

/* IMA ADPCM expansion from tables: the difference a nibble makes at each
step index and the step index it leads to, worked out once at start-up
with the same integer arithmetic a nibble-by-nibble expansion does */
static int ima_difference_table[89][16];
static unsigned char ima_next_index_table[89][16];
static int ima_tables_built;

static void ima_build_tables(void)
{
	int index, nibble;

	for (index = 0; index < 89; index++)
	{
		for (nibble = 0; nibble < 16; nibble++)
		{
			int step = ima_step_table[index];
			int difference = step >> 3;
			int next = index + ima_index_table[nibble];

			if (nibble & 1) difference += step >> 2;
			if (nibble & 2) difference += step >> 1;
			if (nibble & 4) difference += step;
			if (nibble & 8) difference = -difference;
			if (next < 0) next = 0;
			if (next > 88) next = 88;
			ima_difference_table[index][nibble] = difference;
			ima_next_index_table[index][nibble] = (unsigned char)next;
		}
	}
	ima_tables_built = 1;
}

static inline int ima_expand_fast(int nibble, int *predictor, int *index)
{
	int value = *predictor + ima_difference_table[*index][nibble];

	if (value > 32767) value = 32767;
	if (value < -32768) value = -32768;
	*predictor = value;
	*index = ima_next_index_table[*index][nibble];
	return value;
}

/* Xbox ADPCM: per block, a 4-byte header per channel (the first sample and
the step index), then 4-byte groups of eight nibbles, low nibble first,
alternating between channels; 64 samples per channel: the header's sample,
then 63 nibbles. The 64th nibble is padding (0 in every block of the game's
sounds): the Xbox does not play it.

Before 1.0.3 the port dropped the header's sample and played all 64
nibbles, the padding's included: every block's first sample was missing and
a made-up one ended it, a click every 64 samples (689 times a second for a
44 kHz sound) heard as a slight distortion of all the sound and music
(issue #6). HALO_ADPCM_LEGACY=1 decodes as before, for comparison. */
static int adpcm_legacy = -1;

/* blocks [first, end) of an Xbox ADPCM packet into samples (the whole
packet's interleaved 16-bit frames) */
static void decode_adpcm_blocks(const unsigned char *source, unsigned long channels, short *samples, unsigned long first,
	unsigned long end)
{
	unsigned long block_bytes = XBOX_ADPCM_BLOCK_BYTES * channels;
	unsigned long block, channel;

	if (!ima_tables_built)
		ima_build_tables();
	if (adpcm_legacy < 0)
		adpcm_legacy = getenv("HALO_ADPCM_LEGACY") && atoi(getenv("HALO_ADPCM_LEGACY"));
	for (block = first; block < end; block++)
	{
		const unsigned char *data = source + block * block_bytes;
		short *output = samples + block * XBOX_ADPCM_BLOCK_SAMPLES * channels;

		for (channel = 0; channel < channels; channel++)
		{
			const unsigned char *header = data + channel * 4;
			int predictor = (short)(header[0] | (header[1] << 8));
			int index = header[2] > 88 ? 88 : header[2];
			unsigned long group, byte;
			/* the sample the next nibble decodes to (the header's is the
			first) */
			unsigned long first_sample = adpcm_legacy ? 0 : 1;

			if (!adpcm_legacy)
				output[channel] = (short)predictor;
			for (group = 0; group < 8; group++)
			{
				const unsigned char *nibbles = data + 4 * channels + (group * channels + channel) * 4;

				for (byte = 0; byte < 4; byte++)
				{
					unsigned long sample = group * 8 + byte * 2 + first_sample;

					output[sample * channels + channel] = (short)ima_expand_fast(nibbles[byte] & 0xf, &predictor, &index);
					/* (the last nibble, padding, is not played) */
					if (sample + 1 < XBOX_ADPCM_BLOCK_SAMPLES)
						output[(sample + 1) * channels + channel] = (short)ima_expand_fast(nibbles[byte] >> 4, &predictor, &index);
				}
			}
		}
	}
}

static short *decode_pcm(const unsigned char *source, unsigned long size, unsigned long channels,
	unsigned long *frame_count)
{
	unsigned long frames = size / (2 * channels);
	short *samples = malloc((frames ? frames : 1) * channels * sizeof(short));

	if (samples)
		memcpy(samples, source, frames * channels * sizeof(short));
	*frame_count = samples ? frames : 0;
	return samples;
}

/* ---------- 3D */

static float dot3(const float *a, const float *b)
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/* (port/linux/game/h2_sound.c) a Halo 2 level's distance law, below */
int dsound_sdl_falloff_halo2 = 0;

static void spatialize(const struct sdl_stream *stream, float *left, float *right)
{
	float offset[3], right_axis[3], distance, attenuation, pan, side, ahead;
	int axis;

	if (stream->mode == DS3DMODE_HEADRELATIVE)
	{
		for (axis = 0; axis < 3; axis++)
			offset[axis] = stream->position[axis];
		side = offset[0];
		ahead = offset[2];
	}
	else
	{
		for (axis = 0; axis < 3; axis++)
			offset[axis] = stream->position[axis] - listener.position[axis];
		/* left-handed: right = top x front */
		right_axis[0] = listener.top[1] * listener.front[2] - listener.top[2] * listener.front[1];
		right_axis[1] = listener.top[2] * listener.front[0] - listener.top[0] * listener.front[2];
		right_axis[2] = listener.top[0] * listener.front[1] - listener.top[1] * listener.front[0];
		side = dot3(offset, right_axis);
		ahead = dot3(offset, listener.front);
	}
	/* in the game's units, those of the minimum and maximum distances: the
	distance factor turns units into meters for Doppler, and scaling by it
	here put every 3D sound 3 times as far away, up to 10 dB quieter */
	distance = sqrtf(dot3(offset, offset));

	/* DirectSound's inverse distance law, held beyond the maximum distance;
	or, on a Halo 2 level (dsound_sdl_falloff_halo2: port/linux/game/
	h2_sound.c), Halo 2's: the inverse distance times a fall from 1 at the
	minimum distance to nothing at the maximum (its sound_get_distance_gain,
	halo2-upstream-work src/unknown_124f90.cpp: minimum / max(minimum,
	distance) times function_12aff0(maximum, minimum, distance)) */
	attenuation = 1.0f;
	if (distance > stream->minimum_distance && stream->minimum_distance > 0.0f)
	{
		if (dsound_sdl_falloff_halo2 && stream->maximum_distance > stream->minimum_distance && stream->maximum_distance < 1.0e9f)
		{
			float fall = (stream->maximum_distance - distance) / (stream->maximum_distance - stream->minimum_distance);

			if (fall < 0.0f)
				fall = 0.0f;
			attenuation = stream->minimum_distance / distance * fall;
		}
		else
		{
			float clamped = distance < stream->maximum_distance ? distance : stream->maximum_distance;

			attenuation = stream->minimum_distance /
				(stream->minimum_distance + listener.rolloff_factor * (clamped - stream->minimum_distance));
		}
	}

	/* equal power pan; close sources and sources straight ahead or behind
	stay centred, and neither ear drops below a quarter */
	{
		float horizontal = sqrtf(side * side + ahead * ahead);
		float angle;

		pan = horizontal > 1.0e-4f ? side / horizontal : 0.0f;
		if (distance < stream->minimum_distance && stream->minimum_distance > 0.0f)
			pan *= distance / stream->minimum_distance;
		pan *= 0.75f;
		angle = (pan + 1.0f) * 0.25f * 3.14159265f;
		*left = cosf(angle) * 1.41421356f * 0.70710678f;
		*right = sinf(angle) * 1.41421356f * 0.70710678f;
	}
	*left *= attenuation * stream->i3dl2_gain;
	*right *= attenuation * stream->i3dl2_gain;
}

static void voice_gains(const struct sdl_stream *stream, float *left, float *right)
{
	if (stream->has_3d && stream->mode != DS3DMODE_DISABLE)
	{
		spatialize(stream, left, right);
	}
	else
	{
		*left = stream->mix_left;
		*right = stream->mix_right;
	}
	*left *= stream->volume * master_volume;
	*right *= stream->volume * master_volume;
}

/* ---------- mixing */

static float packet_sample(const struct voice_packet *packet, unsigned long frame, unsigned long channel,
	unsigned long channels)
{
	return packet->samples[frame * channels + channel] * (1.0f / 32768.0f);
}

/* the first packet of a stream that still has frames to play at the
cursor, marking the ones the cursor has passed finished; NULL once the
stream has run dry */
static void voice_packet_decode(const struct sdl_stream *stream, struct voice_packet *packet)
{
	unsigned long frames = 0;

	if (stream->adpcm)
	{
		/* (the samples' memory now, the blocks as the mixer reaches them:
		voice_packet_decoded) */
		unsigned long blocks = packet->packet.dwMaxSize / (XBOX_ADPCM_BLOCK_BYTES * stream->channels);

		frames = blocks * XBOX_ADPCM_BLOCK_SAMPLES;
		packet->samples = malloc((blocks ? blocks : 1) * XBOX_ADPCM_BLOCK_SAMPLES * stream->channels * sizeof(short));
		packet->decoded_frames = 0;
	}
	else
	{
		packet->samples = decode_pcm(packet->packet.pvBuffer, packet->packet.dwMaxSize, stream->channels, &frames);
		packet->decoded_frames = frames;
	}
	packet->frames = packet->samples ? frames : 0;
	packet->decoded = TRUE;
}

/* an ADPCM packet decoded through frame end at least (whole blocks, each
block being independent of the others): a packet is decoded as it plays,
spread over the mixes rather than all at the first (a long sound's whole
packet was a spike in one mix, and a voice stopped early had decoded what
it never played). The samples are the same */
static void voice_packet_decoded(const struct sdl_stream *stream, struct voice_packet *packet, unsigned long end)
{
	unsigned long first, last;

	if (end > packet->frames)
		end = packet->frames;
	if (end <= packet->decoded_frames)
		return;
	first = packet->decoded_frames / XBOX_ADPCM_BLOCK_SAMPLES;
	last = (end + XBOX_ADPCM_BLOCK_SAMPLES - 1) / XBOX_ADPCM_BLOCK_SAMPLES;
	decode_adpcm_blocks(packet->packet.pvBuffer, stream->channels, packet->samples, first, last);
	packet->decoded_frames = last * XBOX_ADPCM_BLOCK_SAMPLES;
}

static struct voice_packet *mix_voice_packet(struct sdl_stream *stream)
{
	for (;;)
	{
		struct voice_packet *packet = NULL;
		unsigned long position;

		for (position = 0; position < stream->packet_count; position++)
		{
			struct voice_packet *candidate = &stream->packets[(stream->packet_head + position) % MAXIMUM_STREAM_PACKETS];

			if (!candidate->finished)
			{
				packet = candidate;
				break;
			}
		}
		if (!packet)
			return NULL;
		if (!packet->decoded)
			voice_packet_decode(stream, packet);
		if (stream->cursor < (double)packet->frames)
			return packet;
		stream->cursor -= (double)packet->frames;
		if (packet->frames)
		{
			unsigned long last = packet->frames - 1;

			voice_packet_decoded(stream, packet, packet->frames);
			stream->previous[0] = packet_sample(packet, last, 0, stream->channels);
			stream->previous[1] = packet_sample(packet, last, stream->channels - 1, stream->channels);
		}
		packet->finished = TRUE;
	}
}

/* a voice's parameters for one mix, read under parameter_lock (mix_voice) */
struct voice_mix_parameters
{
	BOOL playing;
	double step;
	float target_left, target_right;
};

static void voice_mix_parameters(struct sdl_stream *stream, struct voice_mix_parameters *parameters)
{
	parameters->playing = FALSE;
	if (!stream->packet_count || !stream->sample_rate)
		return;
	pthread_mutex_lock(&parameter_lock);
	if (!stream->paused)
	{
		parameters->playing = TRUE;
		parameters->step = (double)(stream->frequency ? stream->frequency : stream->sample_rate) / OUTPUT_RATE;
		voice_gains(stream, &parameters->target_left, &parameters->target_right);
	}
	pthread_mutex_unlock(&parameter_lock);
}

/* the mix buffers are float arrays: telling the compiler so lets the Vita
build (-fmax-type-align=1 takes nothing as aligned) load and store them
straight from floating point registers instead of through integer ones */
typedef float aligned_float __attribute__((aligned(4)));

/* the per-frame positions of a run of frames: the cursor before each
frame, its whole part and its fraction (mix_voice_reference; one mixer runs
at a time) */
#define RUN_FRAMES 2048
static double run_cursors[RUN_FRAMES + 1];
static unsigned long run_indices[RUN_FRAMES];
static float run_fractions[RUN_FRAMES];

/* the mixer as it was before 1.0.5 (double cursor per frame, scalar),
kept as the reference HALO_AUDIO_VERIFY compares mix_voice with */
static void mix_voice_reference(struct sdl_stream *stream, const struct voice_mix_parameters *parameters,
	float *mix_output, unsigned long frames)
{
	aligned_float *output = (aligned_float *)mix_output;
	const aligned_float *fractions = (const aligned_float *)run_fractions;
	double step = parameters->step;
	float target_left = parameters->target_left, target_right = parameters->target_right;
	float left, right, ramp_left, ramp_right;
	unsigned long frame;

	if (!parameters->playing)
		return;
	if (!stream->gains_valid)
	{
		stream->current_left = target_left;
		stream->current_right = target_right;
		stream->gains_valid = TRUE;
	}
	left = stream->current_left;
	right = stream->current_right;
	ramp_left = (target_left - left) / (float)frames;
	ramp_right = (target_right - right) / (float)frames;

	frame = 0;
	while (frame < frames)
	{
		struct voice_packet *packet = mix_voice_packet(stream);
		const short *samples;
		unsigned long last, packet_frames, run, k;

		if (!packet)
			break;
		samples = packet->samples;
		packet_frames = packet->frames;
		last = packet_frames - 1;
		run = frames - frame;
		if (run > RUN_FRAMES)
			run = RUN_FRAMES;
		{
			double cursor = stream->cursor;

			for (k = 0; k < run; k++)
			{
				unsigned long index = (unsigned long)cursor;

				run_cursors[k] = cursor;
				run_indices[k] = index;
				run_fractions[k] = (float)(cursor - (double)index);
				cursor += step;
			}
			run_cursors[run] = cursor;
			/* (the frames this run can reach, and the next) */
			voice_packet_decoded(stream, packet, (unsigned long)cursor + 2);
		}
		if (stream->channels == 1)
		{
			for (k = 0; k < run; k++)
			{
				unsigned long index = run_indices[k];
				float a0, b0, sample_left;

				if (index >= packet_frames)
					break;
				a0 = samples[index] * (1.0f / 32768.0f);
				b0 = index < last ? samples[index + 1] * (1.0f / 32768.0f) : a0;
				sample_left = a0 + (b0 - a0) * fractions[k];
				output[(frame + k) * 2] += sample_left * left;
				output[(frame + k) * 2 + 1] += sample_left * right;
				left += ramp_left;
				right += ramp_right;
			}
		}
		else
		{
			for (k = 0; k < run; k++)
			{
				unsigned long index = run_indices[k];
				float a0, a1, b0, b1, sample_left, sample_right;

				if (index >= packet_frames)
					break;
				a0 = samples[index * 2] * (1.0f / 32768.0f);
				a1 = samples[index * 2 + 1] * (1.0f / 32768.0f);
				if (index < last)
				{
					b0 = samples[index * 2 + 2] * (1.0f / 32768.0f);
					b1 = samples[index * 2 + 3] * (1.0f / 32768.0f);
				}
				else
				{
					b0 = a0;
					b1 = a1;
				}
				sample_left = a0 + (b0 - a0) * fractions[k];
				sample_right = a1 + (b1 - a1) * fractions[k];
				output[(frame + k) * 2] += sample_left * left;
				output[(frame + k) * 2 + 1] += sample_right * right;
				left += ramp_left;
				right += ramp_right;
			}
		}
		stream->cursor = run_cursors[k];
		frame += k;
	}
	stream->current_left = target_left;
	stream->current_right = target_right;
}

/* one run of a voice inside one packet: up to run frames of output from
position (the packet frame, in 32.32 fixed point) on, stepping step a frame,
until a frame's sample index is past the packet; returns the frames mixed.
Each frame is the sample at its index linearly interpolated towards the
next by its fraction (the packet's last sample is held), times the gains,
which ramp by ramp_* a frame, as mix_voice_reference does.

Positions are whole numbers: the index is the position's high word and the
fraction its low word, converted to a float as the reference rounds its
double's fraction, so no floating point value is ever moved to an integer
register (on the Vita's Cortex-A9 each such move stalls the pipeline, and
the reference made one a frame). With NEON, four frames at a time: the
samples are gathered by lane loads (a mono frame's two, a stereo frame's
four in one load) and interpolated, scaled and added in vectors; the
gains of the four lanes step by four ramps at once, which may round them
differently from the reference's one at a time in their last bit. */
static unsigned long mix_run_lanes(const short *samples, unsigned long packet_frames, BOOL mono, uint64_t position,
	uint64_t step, aligned_float *output, unsigned long run, float *left_gain, float *right_gain, float ramp_left,
	float ramp_right)
{
	unsigned long k = 0, last = packet_frames - 1;
	float left = *left_gain, right = *right_gain;

#ifdef __ARM_NEON
	if (run >= 4 && (position + 3 * step) >> 32 < last)
	{
		uint32_t fraction = (uint32_t)position, fraction_step = (uint32_t)step;
		uint32_t fraction_lanes[4] = { fraction, fraction + fraction_step, fraction + 2 * fraction_step,
			fraction + 3 * fraction_step };
		float left_lanes[4], right_lanes[4];
		uint32x4_t fractions = vld1q_u32(fraction_lanes);
		uint32x4_t fraction_step4 = vdupq_n_u32(4 * fraction_step);
		float32x4_t lefts, rights, left_step4 = vdupq_n_f32(4.0f * ramp_left), right_step4 = vdupq_n_f32(4.0f * ramp_right);
		uint64_t step2 = 2 * step, step4 = 4 * step;
		int lane;

		for (lane = 0; lane < 4; lane++)
		{
			left_lanes[lane] = left;
			right_lanes[lane] = right;
			left += ramp_left;
			right += ramp_right;
		}
		lefts = vld1q_f32(left_lanes);
		rights = vld1q_f32(right_lanes);
		for (; k + 4 <= run; k += 4)
		{
			uint64_t position1 = position + step, position3 = position1 + step2;
			unsigned long index0 = (unsigned long)(position >> 32), index1 = (unsigned long)(position1 >> 32);
			unsigned long index2 = (unsigned long)((position + step2) >> 32), index3 = (unsigned long)(position3 >> 32);
			float32x4_t fraction_values = vcvtq_n_f32_u32(fractions, 32);
			float32x4x2_t mixed = vld2q_f32(output + k * 2);

			if (index3 >= last)
				break;
			if (mono)
			{
				int16x4_t a = vdup_n_s16(0), b = vdup_n_s16(0);
				float32x4_t a_values, b_values, values;

				a = vld1_lane_s16(samples + index0, a, 0);
				b = vld1_lane_s16(samples + index0 + 1, b, 0);
				a = vld1_lane_s16(samples + index1, a, 1);
				b = vld1_lane_s16(samples + index1 + 1, b, 1);
				a = vld1_lane_s16(samples + index2, a, 2);
				b = vld1_lane_s16(samples + index2 + 1, b, 2);
				a = vld1_lane_s16(samples + index3, a, 3);
				b = vld1_lane_s16(samples + index3 + 1, b, 3);
				a_values = vcvtq_n_f32_s32(vmovl_s16(a), 15);
				b_values = vcvtq_n_f32_s32(vmovl_s16(b), 15);
				values = vaddq_f32(a_values, vmulq_f32(vsubq_f32(b_values, a_values), fraction_values));
				mixed.val[0] = vaddq_f32(mixed.val[0], vmulq_f32(values, lefts));
				mixed.val[1] = vaddq_f32(mixed.val[1], vmulq_f32(values, rights));
			}
			else
			{
				/* (each frame's left, right, next left, next right) */
				int16x8_t frames01 = vcombine_s16(vld1_s16(samples + index0 * 2), vld1_s16(samples + index1 * 2));
				int16x8_t frames23 = vcombine_s16(vld1_s16(samples + index2 * 2), vld1_s16(samples + index3 * 2));
				int16x8x2_t sides = vuzpq_s16(frames01, frames23);
				int16x4x2_t lefts_ab = vuzp_s16(vget_low_s16(sides.val[0]), vget_high_s16(sides.val[0]));
				int16x4x2_t rights_ab = vuzp_s16(vget_low_s16(sides.val[1]), vget_high_s16(sides.val[1]));
				float32x4_t a_left = vcvtq_n_f32_s32(vmovl_s16(lefts_ab.val[0]), 15);
				float32x4_t b_left = vcvtq_n_f32_s32(vmovl_s16(lefts_ab.val[1]), 15);
				float32x4_t a_right = vcvtq_n_f32_s32(vmovl_s16(rights_ab.val[0]), 15);
				float32x4_t b_right = vcvtq_n_f32_s32(vmovl_s16(rights_ab.val[1]), 15);
				float32x4_t left_values = vaddq_f32(a_left, vmulq_f32(vsubq_f32(b_left, a_left), fraction_values));
				float32x4_t right_values = vaddq_f32(a_right, vmulq_f32(vsubq_f32(b_right, a_right), fraction_values));

				mixed.val[0] = vaddq_f32(mixed.val[0], vmulq_f32(left_values, lefts));
				mixed.val[1] = vaddq_f32(mixed.val[1], vmulq_f32(right_values, rights));
			}
			vst2q_f32(output + k * 2, mixed);
			fractions = vaddq_u32(fractions, fraction_step4);
			lefts = vaddq_f32(lefts, left_step4);
			rights = vaddq_f32(rights, right_step4);
			position += step4;
		}
		left = vgetq_lane_f32(lefts, 0);
		right = vgetq_lane_f32(rights, 0);
	}
#endif
	for (; k < run; k++)
	{
		unsigned long index = (unsigned long)(position >> 32);
		float fraction = (float)(uint32_t)position * (1.0f / 4294967296.0f);

		if (index >= packet_frames)
			break;
		if (mono)
		{
			float a0 = samples[index] * (1.0f / 32768.0f);
			float b0 = index < last ? samples[index + 1] * (1.0f / 32768.0f) : a0;
			float sample_left = a0 + (b0 - a0) * fraction;

			output[k * 2] += sample_left * left;
			output[k * 2 + 1] += sample_left * right;
		}
		else
		{
			float a0 = samples[index * 2] * (1.0f / 32768.0f);
			float a1 = samples[index * 2 + 1] * (1.0f / 32768.0f);
			float b0 = a0, b1 = a1;
			float sample_left, sample_right;

			if (index < last)
			{
				b0 = samples[index * 2 + 2] * (1.0f / 32768.0f);
				b1 = samples[index * 2 + 3] * (1.0f / 32768.0f);
			}
			sample_left = a0 + (b0 - a0) * fraction;
			sample_right = a1 + (b1 - a1) * fraction;
			output[k * 2] += sample_left * left;
			output[k * 2 + 1] += sample_right * right;
		}
		left += ramp_left;
		right += ramp_right;
		position += step;
	}
	*left_gain = left;
	*right_gain = right;
	return k;
}

/* HALO_MIX_NEON (perf/vita-mix-neon): 1 (default) mix_run_table, 0
mix_run_lanes (the loop before), 2 both from the same state every run, the
output mix_run_lanes' ("sound mixer NEON" lines count runs compared and
those that differ in any output bit, frames mixed or gains). Read again
every 64 mixes (@set in a test run). */
static int mix_neon = -1;
static unsigned long long mix_neon_compared, mix_neon_different, mix_neon_table_blocks, mix_neon_runs;

/* mix_run_lanes' output, bit for bit, with fewer instructions a frame. Its
loop held a 64-bit position for each of the four lanes, gathered the
samples by eight lane loads (each an address made in an integer register)
and spilled ~8 values a block on the Cortex-A9. Here, while the four
frames' samples all lie within the eight frames from the block's first
index (step at most 2, the block's first index at most last - 7: nearly
every block of the game's sounds), the block's eight frames are loaded at
once and the lanes' samples picked out of them by vtbl: each lane's offset
from the first index and its fraction come from the position's low word
alone (low word + the lane's j * step: its carry and its low word), so
only one position steps. The same samples meet the same vector operations
in the same order as in mix_run_lanes, so the sums are the same; blocks
past that (the packet's end, steps above 2) go on in mix_run_lanes' own
loop from where these stopped. */
static unsigned long mix_run_table(const short *samples, unsigned long packet_frames, BOOL mono, uint64_t position,
	uint64_t step, aligned_float *output, unsigned long run, float *left_gain, float *right_gain, float ramp_left,
	float ramp_right)
{
	unsigned long k = 0, last = packet_frames - 1;
	float left = *left_gain, right = *right_gain;

#ifdef __ARM_NEON
	if (run >= 4 && (position + 3 * step) >> 32 < last)
	{
		uint32_t fraction = (uint32_t)position, fraction_step = (uint32_t)step;
		uint32_t fraction_lanes[4] = { fraction, fraction + fraction_step, fraction + 2 * fraction_step,
			fraction + 3 * fraction_step };
		float left_lanes[4], right_lanes[4];
		uint32x4_t fractions;
		uint32x4_t fraction_step4 = vdupq_n_u32(4 * fraction_step);
		float32x4_t lefts, rights, left_step4 = vdupq_n_f32(4.0f * ramp_left), right_step4 = vdupq_n_f32(4.0f * ramp_right);
		uint64_t step2 = 2 * step, step4 = 4 * step;
		unsigned long blocks = 0;
		int lane;

		for (lane = 0; lane < 4; lane++)
		{
			left_lanes[lane] = left;
			right_lanes[lane] = right;
			left += ramp_left;
			right += ramp_right;
		}
		lefts = vld1q_f32(left_lanes);
		rights = vld1q_f32(right_lanes);
		/* (the blocks whose first index is at most last - 7: position + 4 i step below (last - 6) << 32) */
		if (step <= (2ull << 32) && last >= 7)
		{
			uint64_t end = (uint64_t)(last - 6) << 32;

			if (position < end)
			{
				blocks = run / 4;
				if (step && (end - 1 - position) / step4 + 1 < blocks)
					blocks = (unsigned long)((end - 1 - position) / step4 + 1);
			}
		}
		if (blocks)
		{
			/* (lane j's j * step: high word, low word) */
			uint32_t high_lanes[4] = { 0, (uint32_t)(step >> 32), (uint32_t)(step2 >> 32), (uint32_t)((step + step2) >> 32) };
			uint32x4_t lane_high = vld1q_u32(high_lanes), lane_low = vld1q_u32(fraction_lanes);
			unsigned long end_k = blocks * 4;

			lane_low = vsubq_u32(lane_low, vdupq_n_u32(fraction));
			mix_neon_table_blocks += blocks;
			if (mono)
			{
				/* (vtbl byte indices: a lane at offset r takes bytes 2r, 2r + 1, its next sample 2r + 2, 2r + 3) */
				const uint16x4_t a_bytes = vdup_n_u16(0x0100), next_bytes = vdup_n_u16(0x0202);

				for (; k < end_k; k += 4)
				{
					uint32x4_t low = vdupq_n_u32((uint32_t)position);
					uint32x4_t lane_fractions = vaddq_u32(low, lane_low);
					/* (a carry out of the low word: all ones, so subtracting it adds 1) */
					uint32x4_t offsets = vsubq_u32(lane_high, vcltq_u32(lane_fractions, low));
					uint16x4_t a_index = vmla_n_u16(a_bytes, vmovn_u32(offsets), 0x0202);
					int16x8_t frames = vld1q_s16(samples + (unsigned long)(position >> 32));
					uint8x8x2_t table = { { vreinterpret_u8_s16(vget_low_s16(frames)), vreinterpret_u8_s16(vget_high_s16(frames)) } };
					int16x4_t a = vreinterpret_s16_u8(vtbl2_u8(table, vreinterpret_u8_u16(a_index)));
					int16x4_t b = vreinterpret_s16_u8(vtbl2_u8(table, vreinterpret_u8_u16(vadd_u16(a_index, next_bytes))));
					float32x4_t fraction_values = vcvtq_n_f32_u32(lane_fractions, 32);
					float32x4x2_t mixed = vld2q_f32(output + k * 2);
					float32x4_t a_values = vcvtq_n_f32_s32(vmovl_s16(a), 15);
					float32x4_t b_values = vcvtq_n_f32_s32(vmovl_s16(b), 15);
					float32x4_t values = vaddq_f32(a_values, vmulq_f32(vsubq_f32(b_values, a_values), fraction_values));

					mixed.val[0] = vaddq_f32(mixed.val[0], vmulq_f32(values, lefts));
					mixed.val[1] = vaddq_f32(mixed.val[1], vmulq_f32(values, rights));
					vst2q_f32(output + k * 2, mixed);
					lefts = vaddq_f32(lefts, left_step4);
					rights = vaddq_f32(rights, right_step4);
					position += step4;
				}
			}
			else
			{
				/* (a frame at offset r: its left bytes 4r, 4r + 1, right 4r + 2, 4r + 3; the next frame's 4 on) */
				const uint16x4_t left_bytes = vdup_n_u16(0x0100), right_bytes = vdup_n_u16(0x0302);
				const uint16x4_t next_bytes = vdup_n_u16(0x0404);

				for (; k < end_k; k += 4)
				{
					uint32x4_t low = vdupq_n_u32((uint32_t)position);
					uint32x4_t lane_fractions = vaddq_u32(low, lane_low);
					uint32x4_t offsets = vsubq_u32(lane_high, vcltq_u32(lane_fractions, low));
					uint16x4_t offset4 = vmul_n_u16(vmovn_u32(offsets), 0x0404);
					uint16x4_t left_index = vadd_u16(offset4, left_bytes), right_index = vadd_u16(offset4, right_bytes);
					const short *base = samples + (unsigned long)(position >> 32) * 2;
					int16x8_t frames03 = vld1q_s16(base), frames47 = vld1q_s16(base + 8);
					uint8x8x4_t table = { { vreinterpret_u8_s16(vget_low_s16(frames03)), vreinterpret_u8_s16(vget_high_s16(frames03)),
						vreinterpret_u8_s16(vget_low_s16(frames47)), vreinterpret_u8_s16(vget_high_s16(frames47)) } };
					int16x4_t a_left16 = vreinterpret_s16_u8(vtbl4_u8(table, vreinterpret_u8_u16(left_index)));
					int16x4_t b_left16 = vreinterpret_s16_u8(vtbl4_u8(table, vreinterpret_u8_u16(vadd_u16(left_index, next_bytes))));
					int16x4_t a_right16 = vreinterpret_s16_u8(vtbl4_u8(table, vreinterpret_u8_u16(right_index)));
					int16x4_t b_right16 = vreinterpret_s16_u8(vtbl4_u8(table, vreinterpret_u8_u16(vadd_u16(right_index, next_bytes))));
					float32x4_t fraction_values = vcvtq_n_f32_u32(lane_fractions, 32);
					float32x4x2_t mixed = vld2q_f32(output + k * 2);
					float32x4_t a_left = vcvtq_n_f32_s32(vmovl_s16(a_left16), 15);
					float32x4_t b_left = vcvtq_n_f32_s32(vmovl_s16(b_left16), 15);
					float32x4_t a_right = vcvtq_n_f32_s32(vmovl_s16(a_right16), 15);
					float32x4_t b_right = vcvtq_n_f32_s32(vmovl_s16(b_right16), 15);
					float32x4_t left_values = vaddq_f32(a_left, vmulq_f32(vsubq_f32(b_left, a_left), fraction_values));
					float32x4_t right_values = vaddq_f32(a_right, vmulq_f32(vsubq_f32(b_right, a_right), fraction_values));

					mixed.val[0] = vaddq_f32(mixed.val[0], vmulq_f32(left_values, lefts));
					mixed.val[1] = vaddq_f32(mixed.val[1], vmulq_f32(right_values, rights));
					vst2q_f32(output + k * 2, mixed);
					lefts = vaddq_f32(lefts, left_step4);
					rights = vaddq_f32(rights, right_step4);
					position += step4;
				}
			}
		}
		/* (the rest: mix_run_lanes' loop, from this block's lanes) */
		fractions = vaddq_u32(vdupq_n_u32((uint32_t)position), vsubq_u32(vld1q_u32(fraction_lanes), vdupq_n_u32(fraction)));
		for (; k + 4 <= run; k += 4)
		{
			uint64_t position1 = position + step, position3 = position1 + step2;
			unsigned long index0 = (unsigned long)(position >> 32), index1 = (unsigned long)(position1 >> 32);
			unsigned long index2 = (unsigned long)((position + step2) >> 32), index3 = (unsigned long)(position3 >> 32);
			float32x4_t fraction_values = vcvtq_n_f32_u32(fractions, 32);
			float32x4x2_t mixed = vld2q_f32(output + k * 2);

			if (index3 >= last)
				break;
			if (mono)
			{
				int16x4_t a = vdup_n_s16(0), b = vdup_n_s16(0);
				float32x4_t a_values, b_values, values;

				a = vld1_lane_s16(samples + index0, a, 0);
				b = vld1_lane_s16(samples + index0 + 1, b, 0);
				a = vld1_lane_s16(samples + index1, a, 1);
				b = vld1_lane_s16(samples + index1 + 1, b, 1);
				a = vld1_lane_s16(samples + index2, a, 2);
				b = vld1_lane_s16(samples + index2 + 1, b, 2);
				a = vld1_lane_s16(samples + index3, a, 3);
				b = vld1_lane_s16(samples + index3 + 1, b, 3);
				a_values = vcvtq_n_f32_s32(vmovl_s16(a), 15);
				b_values = vcvtq_n_f32_s32(vmovl_s16(b), 15);
				values = vaddq_f32(a_values, vmulq_f32(vsubq_f32(b_values, a_values), fraction_values));
				mixed.val[0] = vaddq_f32(mixed.val[0], vmulq_f32(values, lefts));
				mixed.val[1] = vaddq_f32(mixed.val[1], vmulq_f32(values, rights));
			}
			else
			{
				int16x8_t frames01 = vcombine_s16(vld1_s16(samples + index0 * 2), vld1_s16(samples + index1 * 2));
				int16x8_t frames23 = vcombine_s16(vld1_s16(samples + index2 * 2), vld1_s16(samples + index3 * 2));
				int16x8x2_t sides = vuzpq_s16(frames01, frames23);
				int16x4x2_t lefts_ab = vuzp_s16(vget_low_s16(sides.val[0]), vget_high_s16(sides.val[0]));
				int16x4x2_t rights_ab = vuzp_s16(vget_low_s16(sides.val[1]), vget_high_s16(sides.val[1]));
				float32x4_t a_left = vcvtq_n_f32_s32(vmovl_s16(lefts_ab.val[0]), 15);
				float32x4_t b_left = vcvtq_n_f32_s32(vmovl_s16(lefts_ab.val[1]), 15);
				float32x4_t a_right = vcvtq_n_f32_s32(vmovl_s16(rights_ab.val[0]), 15);
				float32x4_t b_right = vcvtq_n_f32_s32(vmovl_s16(rights_ab.val[1]), 15);
				float32x4_t left_values = vaddq_f32(a_left, vmulq_f32(vsubq_f32(b_left, a_left), fraction_values));
				float32x4_t right_values = vaddq_f32(a_right, vmulq_f32(vsubq_f32(b_right, a_right), fraction_values));

				mixed.val[0] = vaddq_f32(mixed.val[0], vmulq_f32(left_values, lefts));
				mixed.val[1] = vaddq_f32(mixed.val[1], vmulq_f32(right_values, rights));
			}
			vst2q_f32(output + k * 2, mixed);
			fractions = vaddq_u32(fractions, fraction_step4);
			lefts = vaddq_f32(lefts, left_step4);
			rights = vaddq_f32(rights, right_step4);
			position += step4;
		}
		left = vgetq_lane_f32(lefts, 0);
		right = vgetq_lane_f32(rights, 0);
	}
#endif
	for (; k < run; k++)
	{
		unsigned long index = (unsigned long)(position >> 32);
		float fraction = (float)(uint32_t)position * (1.0f / 4294967296.0f);

		if (index >= packet_frames)
			break;
		if (mono)
		{
			float a0 = samples[index] * (1.0f / 32768.0f);
			float b0 = index < last ? samples[index + 1] * (1.0f / 32768.0f) : a0;
			float sample_left = a0 + (b0 - a0) * fraction;

			output[k * 2] += sample_left * left;
			output[k * 2 + 1] += sample_left * right;
		}
		else
		{
			float a0 = samples[index * 2] * (1.0f / 32768.0f);
			float a1 = samples[index * 2 + 1] * (1.0f / 32768.0f);
			float b0 = a0, b1 = a1;
			float sample_left, sample_right;

			if (index < last)
			{
				b0 = samples[index * 2 + 2] * (1.0f / 32768.0f);
				b1 = samples[index * 2 + 3] * (1.0f / 32768.0f);
			}
			sample_left = a0 + (b0 - a0) * fraction;
			sample_right = a1 + (b1 - a1) * fraction;
			output[k * 2] += sample_left * left;
			output[k * 2 + 1] += sample_right * right;
		}
		left += ramp_left;
		right += ramp_right;
		position += step;
	}
	*left_gain = left;
	*right_gain = right;
	return k;
}

static unsigned long mix_run(const short *samples, unsigned long packet_frames, BOOL mono, uint64_t position,
	uint64_t step, aligned_float *output, unsigned long run, float *left_gain, float *right_gain, float ramp_left,
	float ramp_right)
{
	mix_neon_runs++;
	if (mix_neon == 2 && run <= MIX_CHUNK_FRAMES)
	{
		/* (the mixer's lock held, as for the radio filter's buffer) */
		static aligned_float check[MIX_CHUNK_FRAMES * OUTPUT_CHANNELS];
		float check_left = *left_gain, check_right = *right_gain;
		unsigned long check_k, k;

		memcpy(check, output, run * OUTPUT_CHANNELS * sizeof(float));
		check_k = mix_run_table(samples, packet_frames, mono, position, step, check, run, &check_left, &check_right,
			ramp_left, ramp_right);
		k = mix_run_lanes(samples, packet_frames, mono, position, step, output, run, left_gain, right_gain, ramp_left,
			ramp_right);
		mix_neon_compared++;
		if (check_k != k || memcmp(check, output, run * OUTPUT_CHANNELS * sizeof(float)) ||
			memcmp(&check_left, left_gain, sizeof(float)) || memcmp(&check_right, right_gain, sizeof(float)))
		{
			mix_neon_different++;
		}
		return k;
	}
	if (mix_neon)
		return mix_run_table(samples, packet_frames, mono, position, step, output, run, left_gain, right_gain, ramp_left,
			ramp_right);
	return mix_run_lanes(samples, packet_frames, mono, position, step, output, run, left_gain, right_gain, ramp_left,
		ramp_right);
}

/* mixes one voice into output (frames of stereo float), a run of frames
(mix_run) for each packet it plays from. The cursor stays a double between
runs: each run starts from it in fixed point (32 fractional bits) and it
moves on by the run's length times the step, so the fixed point steps'
rounding never adds up past one run. */
static void mix_voice(struct sdl_stream *stream, const struct voice_mix_parameters *parameters, float *mix_output,
	unsigned long frames)
{
	aligned_float *output = (aligned_float *)mix_output;
	double step = parameters->step;
	uint64_t fixed_step;
	float left, right, ramp_left, ramp_right;
	unsigned long frame;

	if (!parameters->playing)
		return;
	if (!stream->gains_valid)
	{
		stream->current_left = parameters->target_left;
		stream->current_right = parameters->target_right;
		stream->gains_valid = TRUE;
	}
	left = stream->current_left;
	right = stream->current_right;
	ramp_left = (parameters->target_left - left) / (float)frames;
	ramp_right = (parameters->target_right - right) / (float)frames;
	fixed_step = (uint64_t)(step * 4294967296.0 + 0.5);

	frame = 0;
	while (frame < frames)
	{
		struct voice_packet *packet = mix_voice_packet(stream);
		double cursor = stream->cursor;
		uint32_t whole;
		uint64_t position;
		unsigned long mixed;

		if (!packet)
			break;
		whole = (uint32_t)cursor;
		position = ((uint64_t)whole << 32) | (uint32_t)((cursor - (double)whole) * 4294967296.0);
		/* (the frames this run can reach, and the next) */
		voice_packet_decoded(stream, packet, (unsigned long)((position + (uint64_t)(frames - frame) * fixed_step) >> 32) + 2);
		mixed = mix_run(packet->samples, packet->frames, stream->channels == 1, position, fixed_step, output + frame * 2,
			frames - frame, &left, &right, ramp_left, ramp_right);
		stream->cursor = cursor + (double)mixed * step;
		frame += mixed;
	}
	stream->current_left = parameters->target_left;
	stream->current_right = parameters->target_right;
}

/* (HALO_RENDER_PROFILE) the mixer's time and the game's waits for it,
reported by DirectSoundDoWork every 300 calls */
unsigned long long vita_host_time_us(void) __attribute__((weak));
static volatile unsigned long long statistics_mix_us, statistics_wait_us;
static volatile unsigned long statistics_mixes, statistics_voices, statistics_waits;
/* the device's calls for audio: the longest time between two, and how many
came over 25 ms apart (SDL asks for 512 frames, 10.7 ms: a gap past two of
those has let the device's queue run dry, heard as a crackle) */
static volatile unsigned long long statistics_callback_gap_us;
static volatile unsigned long statistics_callbacks_late;
/* (the run) device calls and those over 25 ms after the one before, by
HALO_FADE_DEFER as it was (perf/vita-audio-hw: tails made in the mixer's call) */
static unsigned long long calls_by_fade_mode[3], late_by_fade_mode[3];
static int fade_defer_now(void);

static unsigned long long statistics_now(void)
{
	return vita_host_time_us ? vita_host_time_us() : 0;
}

/* game threads waiting for mixer_lock: the mixer hands the lock over
between two voices when it sees one (mix) */
static volatile int game_lock_wanted;
/* the game's threads' waits for the mixer, for good (main.c's frame-hitch
line takes a frame's from it) */
volatile unsigned long long halo_mixer_game_wait_us;

/* mixer_lock taken by the game's threads: the time spent waiting for the
mixer is counted (a lock that is free costs no clock read) */
static void game_lock(void)
{
	unsigned long long started;

	if (!pthread_mutex_trylock(&mixer_lock))
		return;
	started = statistics_now();
	__atomic_add_fetch(&game_lock_wanted, 1, __ATOMIC_SEQ_CST);
	pthread_mutex_lock(&mixer_lock);
	__atomic_sub_fetch(&game_lock_wanted, 1, __ATOMIC_SEQ_CST);
	started = statistics_now() - started;
	statistics_wait_us += started;
	halo_mixer_game_wait_us += started;
	statistics_waits++;
}


/* (debug) HALO_AUDIO_VERIFY=1: every voice is mixed twice from the same
state and parameters, by mix_voice_reference and by mix_voice; the largest
difference between the two and any difference in where they left the voice
are reported with the mixer's statistics, and HALO_AUDIO_DUMP_REF=<file>
dumps the reference's whole mix as HALO_AUDIO_DUMP does mix_voice's. The
output is mix_voice's, which also moves the voice on */
#define VERIFY_FRAMES 2048
static int audio_verify = -1;
static float verify_mix[VERIFY_FRAMES * OUTPUT_CHANNELS];
static float verify_reference[VERIFY_FRAMES * OUTPUT_CHANNELS], verify_voice[VERIFY_FRAMES * OUTPUT_CHANNELS];
static volatile double verify_largest_difference, verify_largest_cursor_difference;
static volatile unsigned long verify_voices, verify_state_mismatches, verify_samples_different;

/* Halo 2's radio_default (sound\\global_fx, filter type "both", mono): the Xbox
voice filter's two at once, a DLS2 resonant low-pass and a parametric EQ, each
at 1000-1600 Hz and 13 dB; the bounds' middle, the EQ's width 1 taken as a Q of
1. The peak is 26 dB over the band: its level brought back by RADIO_LEVEL, a
guess no footage isolates (mission radio lines sit over music and gunfire) */
#define RADIO_FREQUENCY 1300.0f
#define RADIO_DECIBELS 13.0f
#define RADIO_LEVEL 0.25f
#define RADIO_CHUNK 1024

struct radio_section { float b0, b1, b2, a1, a2; };

static void radio_sections(struct radio_section sections[2])
{
	float w = 2.0f * 3.14159265f * RADIO_FREQUENCY / (float)OUTPUT_RATE, c = cosf(w), s = sinf(w);
	float q = powf(10.0f, RADIO_DECIBELS / 20.0f), alpha = s / (2.0f * q), a0 = 1.0f + alpha;
	float gain = powf(10.0f, RADIO_DECIBELS / 40.0f), eq_alpha = s / 2.0f;

	sections[0].b0 = (1.0f - c) * 0.5f / a0, sections[0].b1 = (1.0f - c) / a0, sections[0].b2 = sections[0].b0;
	sections[0].a1 = -2.0f * c / a0, sections[0].a2 = (1.0f - alpha) / a0;
	a0 = 1.0f + eq_alpha / gain;
	sections[1].b0 = (1.0f + eq_alpha * gain) / a0, sections[1].b1 = -2.0f * c / a0, sections[1].b2 = (1.0f - eq_alpha * gain) / a0;
	sections[1].a1 = -2.0f * c / a0, sections[1].a2 = (1.0f - eq_alpha / gain) / a0;
}

static void radio_filter(struct sdl_stream *stream, float *samples, unsigned long frames)
{
	static struct radio_section sections[2];
	static BOOL ready;
	unsigned long frame;
	int channel, section;

	if (!ready)
	{
		radio_sections(sections);
		ready = TRUE;
	}
	for (frame = 0; frame < frames; frame++)
	{
		for (channel = 0; channel < OUTPUT_CHANNELS; channel++)
		{
			float x = samples[frame * OUTPUT_CHANNELS + channel];

			for (section = 0; section < 2; section++)
			{
				struct radio_section const *q = &sections[section];
				float *z = stream->radio_state[channel][section];
				float y = q->b0 * x + z[0];

				z[0] = q->b1 * x - q->a1 * y + z[1];
				z[1] = q->b2 * x - q->a2 * y;
				x = y;
			}
			samples[frame * OUTPUT_CHANNELS + channel] = x * RADIO_LEVEL;
		}
	}
}

void dsound_sdl_stream_set_radio(LPDIRECTSOUNDSTREAM stream, int radio)
{
	struct sdl_stream *record = (struct sdl_stream *)stream;

	if (record && record->radio != (radio != 0))
	{
		record->radio = radio != 0;
		memset(record->radio_state, 0, sizeof(record->radio_state));
		if (getenv("HALO_H2_CINEMATIC_LOG"))
			platform_log("audio: stream %p radio filter %s", (void *)record, radio ? "on" : "off");
	}
}

static void mix_one_voice_with(struct sdl_stream *stream, struct voice_mix_parameters parameters, float *output,
	unsigned long frames);

static void mix_one_voice(struct sdl_stream *stream, float *output, unsigned long frames)
{
	struct voice_mix_parameters parameters;

	voice_mix_parameters(stream, &parameters);
	mix_one_voice_with(stream, parameters, output, frames);
}

/* (a fade tail made later: fade_job) the voice mixed with the parameters it had */
static void mix_one_voice_with(struct sdl_stream *stream, struct voice_mix_parameters parameters, float *output,
	unsigned long frames)
{
	if (stream->radio && !getenv("HALO_H2_NO_RADIO_FILTER"))
	{
		static float radio_voice[RADIO_CHUNK * OUTPUT_CHANNELS];

		while (frames)
		{
			unsigned long chunk = frames < RADIO_CHUNK ? frames : RADIO_CHUNK, k;

			memset(radio_voice, 0, chunk * OUTPUT_CHANNELS * sizeof(float));
			mix_voice(stream, &parameters, radio_voice, chunk);
			radio_filter(stream, radio_voice, chunk);
			for (k = 0; k < chunk * OUTPUT_CHANNELS; k++)
				output[k] += radio_voice[k];
			output += chunk * OUTPUT_CHANNELS;
			frames -= chunk;
		}
		return;
	}
	if (audio_verify <= 0 || frames > VERIFY_FRAMES)
	{
		mix_voice(stream, &parameters, output, frames);
		return;
	}
	{
		/* (what mix_voice changes in a voice, put back between the two:
		the parameters are the game's, set under their own lock) */
		double cursor = stream->cursor, reference_cursor;
		float previous[2] = { stream->previous[0], stream->previous[1] };
		float current_left = stream->current_left, current_right = stream->current_right;
		BOOL gains_valid = stream->gains_valid;
		BOOL finished[MAXIMUM_STREAM_PACKETS], reference_finished[MAXIMUM_STREAM_PACKETS];
		unsigned long index;

		for (index = 0; index < MAXIMUM_STREAM_PACKETS; index++)
			finished[index] = stream->packets[index].finished;
		memset(verify_reference, 0, frames * OUTPUT_CHANNELS * sizeof(float));
		memset(verify_voice, 0, frames * OUTPUT_CHANNELS * sizeof(float));
		mix_voice_reference(stream, &parameters, verify_reference, frames);
		reference_cursor = stream->cursor;
		for (index = 0; index < MAXIMUM_STREAM_PACKETS; index++)
		{
			reference_finished[index] = stream->packets[index].finished;
			stream->packets[index].finished = finished[index];
		}
		stream->cursor = cursor;
		stream->previous[0] = previous[0];
		stream->previous[1] = previous[1];
		stream->current_left = current_left;
		stream->current_right = current_right;
		stream->gains_valid = gains_valid;
		mix_voice(stream, &parameters, verify_voice, frames);
		for (index = 0; index < MAXIMUM_STREAM_PACKETS; index++)
			if (reference_finished[index] != stream->packets[index].finished)
				break;
		if (index < MAXIMUM_STREAM_PACKETS)
			verify_state_mismatches++;
		if (fabs(reference_cursor - stream->cursor) > verify_largest_cursor_difference)
			verify_largest_cursor_difference = fabs(reference_cursor - stream->cursor);
		for (index = 0; index < frames * OUTPUT_CHANNELS; index++)
		{
			double difference = fabs((double)verify_reference[index] - (double)verify_voice[index]);

			if (difference > verify_largest_difference)
				verify_largest_difference = difference;
			verify_samples_different += difference != 0.0;
			output[index] += verify_voice[index];
			verify_mix[index] += verify_reference[index];
		}
		verify_voices++;
	}
}

/* ---------- limiter (from OpenCE 5f388f78, Jeff Clark)

The game sets its mix bins' headroom to 0 (sound_dsound_xbox.c), so the voices
sum at their full level, as on the Xbox, and a pile of loud ones goes over
full scale. Clipping each sample, or bending it near full scale (the tanh soft
clipper before this: 23% harmonic distortion on a sine at twice full scale),
distorts the sound: dialogue over gunfire crackled. Instead the whole mix is
turned down for as long as it would go over, both channels alike. The output
is delayed LIMITER_LOOKAHEAD - 1 frames (1.3 ms), so that the gain comes down
smoothly before each peak: the smallest gain the frames ahead need, averaged
over the last LIMITER_LOOKAHEAD frames, is never more than a peak needs when
it plays. The gain comes back up over LIMITER_RELEASE_SECONDS.

(port) The smallest gain the frames ahead need is kept as a sliding minimum
(a queue of the frames whose needed gains rise, oldest first) instead of
scanning the look-ahead every frame: the same gains to the bit, at about a
twelfth of the cost (on a Pi 4 0.11-0.13% of a core against 1.39%;
triage/mpfix-status.md), which on the Vita's mixer core is the difference
between a few tenths of a millisecond a frame and two or three. */

#define LIMITER_CEILING 0.891f /* -1 dBFS */
#define LIMITER_LOOKAHEAD 64
#define LIMITER_RELEASE_SECONDS 0.1f

struct limiter
{
	/* the frames the output is delayed by */
	float delay[LIMITER_LOOKAHEAD][OUTPUT_CHANNELS];
	/* the gain held down to what the frames ahead need, coming back up */
	float held;
	/* its last LIMITER_LOOKAHEAD values, and their sum */
	float history[LIMITER_LOOKAHEAD];
	double history_sum;
	unsigned long position;
	/* the frames counted, and the sliding minimum of the gains they need:
	a queue (from head, count long) of frame numbers and their gains, the
	gains rising */
	unsigned long frame;
	unsigned long queue_frames[LIMITER_LOOKAHEAD];
	float queue_gains[LIMITER_LOOKAHEAD];
	unsigned long queue_head, queue_count;
	BOOL initialized;
};

/* the output's, and HALO_AUDIO_VERIFY's reference mix's */
static struct limiter output_limiter, verify_limiter;

static void limit_frames(struct limiter *limiter, float *output, unsigned long frames);

/* (perf/vita-audio-hw) The limiter at rest, the same to the bit at a
fraction of the cost. It rests when every frame of a mix needs no reduction
(no sample over the ceiling) and its state cannot move: the queue is one
entry needing 1, held is where its release no longer changes it (1, or -
after any limiting - the float just under 1 where (1 - held) * release
rounds away: it stays there for good), and the last LIMITER_LOOKAHEAD gains
all equal held. Then each frame of limit_frames pops and pushes the queue's
one slot (its gain 1 >= 1), keeps held, writes held over held into the gains
and adds held - held = 0 to their sum, so every frame's gain is the same
(float)(sum / LIMITER_LOOKAHEAD), and the output is the input
LIMITER_LOOKAHEAD - 1 frames late times that gain - as limit_rested makes
it, leaving the state as limit_frames would (the queue's slot holding the
last frame). On the dev Vita limit_frames took 179 us of each 10.7 ms mix
(1.7% of a core, whatever played): ~155 cycles a frame of float and double
chains, almost always at rest. HALO_LIMITER_FAST=0: limit_frames always;
=2: both from the same state every mix, the output limit_frames' ("limiter
fast path" lines count mixes, rests and differences) */
static int limiter_fast = -1;
static unsigned long limiter_compared, limiter_rested, limiter_different;

static float limiter_release(void)
{
	return 1.0f - expf(-1.0f / (LIMITER_RELEASE_SECONDS * OUTPUT_RATE));
}

/* the gain of every frame of the mix when the limiter rests through it, else 0 */
static float limiter_at_rest(const struct limiter *limiter, const float *output, unsigned long frames)
{
	float release = limiter_release(), held = limiter->held, moved = held;
	unsigned long index;

	if (!limiter->initialized || limiter->queue_count != 1 || limiter->queue_gains[limiter->queue_head] != 1.0f ||
		!(held <= 1.0f))
	{
		return 0.0f;
	}
	/* (limit_frames' own step from it, lowest being 1) */
	if (1.0f < moved)
		moved = 1.0f;
	else
		moved += (1.0f - moved) * release;
	if (moved != held)
		return 0.0f;
	for (index = 0; index < LIMITER_LOOKAHEAD; index++)
		if (limiter->history[index] != held)
			return 0.0f;
	{
		const aligned_float *samples = (const aligned_float *)output;
		int over = 0;

		/* (no early exit: a branch a sample cost more than the scan) */
		for (index = 0; index < frames * OUTPUT_CHANNELS; index++)
			over |= fabsf(samples[index]) > LIMITER_CEILING;
		if (over)
			return 0.0f;
	}
	return (float)(limiter->history_sum / LIMITER_LOOKAHEAD);
}

/* (at rest) the mix LIMITER_LOOKAHEAD - 1 frames late, times gain: frame k
is the delay's k-th oldest for k < LIMITER_LOOKAHEAD - 1, else the input's
frame k - (LIMITER_LOOKAHEAD - 1); the delay left holding the last inputs
where limit_frames would have written them (frame k at position + k). The
same multiplications, in another order. (aligned_float: the Vita build
moves plain float loads through integer registers) */
static void limit_rested(struct limiter *limiter, float *mix_output, unsigned long frames, float gain)
{
	enum { LATE = LIMITER_LOOKAHEAD - 1 };
	aligned_float *output = (aligned_float *)mix_output;
	aligned_float oldest[LATE * OUTPUT_CHANNELS];
	unsigned long position = limiter->position, k, first;

	if (!frames)
		return;
	/* the delay's oldest LATE frames, oldest first */
	for (k = 0; k < LATE; k++)
	{
		const aligned_float *slot = (const aligned_float *)limiter->delay[(position + 1 + k) % LIMITER_LOOKAHEAD];

		oldest[k * 2] = slot[0];
		oldest[k * 2 + 1] = slot[1];
	}
	/* the inputs the delay keeps: the last LIMITER_LOOKAHEAD at most */
	first = frames > LIMITER_LOOKAHEAD ? frames - LIMITER_LOOKAHEAD : 0;
	for (k = first; k < frames; k++)
	{
		aligned_float *slot = (aligned_float *)limiter->delay[(position + k) % LIMITER_LOOKAHEAD];

		slot[0] = output[k * 2];
		slot[1] = output[k * 2 + 1];
	}
	/* the output, from the end (in place: frame k reads the input's k - LATE) */
	for (k = frames; k-- > LATE;)
	{
		output[k * 2] = output[(k - LATE) * 2] * gain;
		output[k * 2 + 1] = output[(k - LATE) * 2 + 1] * gain;
	}
	for (k = 0; k < frames && k < LATE; k++)
	{
		output[k * 2] = oldest[k * 2] * gain;
		output[k * 2 + 1] = oldest[k * 2 + 1] * gain;
	}
	limiter->position = (position + frames) % LIMITER_LOOKAHEAD;
	limiter->frame += frames;
	limiter->queue_frames[limiter->queue_head] = limiter->frame - 1;
}

static void limit(struct limiter *limiter, float *output, unsigned long frames)
{
	float gain;

	static unsigned long calls;

	/* (read again every 64 mixes: @set HALO_LIMITER_FAST in a test run) */
	if (limiter_fast < 0 || !(++calls & 63))
	{
		limiter_fast = getenv("HALO_LIMITER_FAST") ? atoi(getenv("HALO_LIMITER_FAST")) : 1;
		if (limiter_fast < 0 || limiter_fast > 2)
			limiter_fast = 1;
	}
	if (limiter_fast == 2 && frames <= MIX_CHUNK_FRAMES)
	{
		static struct limiter copy;
		static float rested[MIX_CHUNK_FRAMES * OUTPUT_CHANNELS];

		gain = limiter_at_rest(limiter, output, frames);
		limiter_compared++;
		if (gain > 0.0f)
		{
			copy = *limiter;
			memcpy(rested, output, frames * OUTPUT_CHANNELS * sizeof(float));
			limit_rested(&copy, rested, frames, gain);
		}
		limit_frames(limiter, output, frames);
		if (gain > 0.0f)
		{
			limiter_rested++;
			if (memcmp(rested, output, frames * OUTPUT_CHANNELS * sizeof(float)) ||
				memcmp(&copy.delay, &limiter->delay, sizeof(copy.delay)) || copy.held != limiter->held ||
				memcmp(copy.history, limiter->history, sizeof(copy.history)) || copy.history_sum != limiter->history_sum ||
				copy.position != limiter->position || copy.frame != limiter->frame || copy.queue_head != limiter->queue_head ||
				copy.queue_count != limiter->queue_count ||
				copy.queue_frames[copy.queue_head] != limiter->queue_frames[limiter->queue_head] ||
				copy.queue_gains[copy.queue_head] != limiter->queue_gains[limiter->queue_head])
			{
				limiter_different++;
			}
		}
		return;
	}
	if (limiter_fast && (gain = limiter_at_rest(limiter, output, frames)) > 0.0f)
		limit_rested(limiter, output, frames, gain);
	else
		limit_frames(limiter, output, frames);
}

static void limit_frames(struct limiter *limiter, float *output, unsigned long frames)
{
	float release = limiter_release();
	unsigned long frame, index, channel;

	if (!limiter->initialized)
	{
		for (index = 0; index < LIMITER_LOOKAHEAD; index++)
			limiter->history[index] = 1.0f;
		limiter->held = 1.0f;
		limiter->history_sum = LIMITER_LOOKAHEAD;
		limiter->initialized = TRUE;
	}
	for (frame = 0; frame < frames; frame++)
	{
		float *sample = output + frame * OUTPUT_CHANNELS;
		unsigned long position = limiter->position;
		unsigned long oldest = (position + 1) % LIMITER_LOOKAHEAD;
		float peak = 0.0f, needed, lowest, gain;

		/* the new frame takes the slot of the oldest, which has played */
		for (channel = 0; channel < OUTPUT_CHANNELS; channel++)
		{
			if (fabsf(sample[channel]) > peak)
				peak = fabsf(sample[channel]);
			limiter->delay[position][channel] = sample[channel];
		}
		needed = peak > LIMITER_CEILING ? LIMITER_CEILING / peak : 1.0f;
		/* (the smallest of the last LIMITER_LOOKAHEAD frames' needs: those
		before the first frame needed 1) */
		while (limiter->queue_count &&
			limiter->queue_gains[(limiter->queue_head + limiter->queue_count - 1) % LIMITER_LOOKAHEAD] >= needed)
		{
			limiter->queue_count--;
		}
		index = (limiter->queue_head + limiter->queue_count) % LIMITER_LOOKAHEAD;
		limiter->queue_frames[index] = limiter->frame;
		limiter->queue_gains[index] = needed;
		limiter->queue_count++;
		if (limiter->frame - limiter->queue_frames[limiter->queue_head] >= LIMITER_LOOKAHEAD)
		{
			limiter->queue_head = (limiter->queue_head + 1) % LIMITER_LOOKAHEAD;
			limiter->queue_count--;
		}
		lowest = limiter->queue_gains[limiter->queue_head];
		limiter->frame++;
		if (lowest < limiter->held)
			limiter->held = lowest;
		else
			limiter->held += (lowest - limiter->held) * release;
		limiter->history_sum += limiter->held - limiter->history[position];
		limiter->history[position] = limiter->held;
		gain = (float)(limiter->history_sum / LIMITER_LOOKAHEAD);
		/* the frame LIMITER_LOOKAHEAD - 1 frames old plays */
		for (channel = 0; channel < OUTPUT_CHANNELS; channel++)
			sample[channel] = limiter->delay[oldest][channel] * gain;
		limiter->position = oldest;
	}
}

/* (debug) HALO_AUDIO_DUMP and HALO_AUDIO_DUMP_REF: a file for a mix, opened
at the first */
static void dump_mix(const char *setting, FILE **dump, int *checked, const float *output, unsigned long frames)
{
	if (!*checked)
	{
		const char *path = getenv(setting);

		*checked = 1;
		if (path && *path)
			*dump = fopen(path, "wb");
	}
	if (*dump)
		fwrite(output, sizeof(float) * OUTPUT_CHANNELS, frames, *dump);
}

/* stream_release and IDirectSound_CreateSoundStream change the stream list
while the mixer may be between two voices: a pass that sees the count move
starts over from the head and skips the voices it has mixed already */
static unsigned long stream_list_generation;
static unsigned long mix_pass;
static void mix_buffers(float *output, unsigned long frames);
static void fade_tails_mix(float *output, unsigned long frames);
static int frame_locked_mixing_now(void);
struct fade_job;
static struct fade_job *fade_jobs;
static void fade_jobs_make(void);

/* ---------- (Vita, HALO_VITA_NGS=1) the voices on the Vita's NGS audio engine

perf/vita-audio-hw: NGS's own processing does the resampling, the gains and
the sum of the voices it plays, off cores 0-2 (on the dev Vita, Nov 10: its
update's thread sleeps through most of it, and counting threads on cores
0-2 lose only that thread's own time; vita_ngs.c's bench: 20-54 ms of cores
0-2 a second of audio for 8-48 voices against this mixer's 50-197). What
stays here, NGS not doing it as this mixer does: decoding Xbox ADPCM (its
players read 16-bit PCM and Sony's own ADPCM only), Halo 2's radio lines
(their filter), the fade tails of stopped voices, the loading screen's
chant, and the limiter over the whole (NGS's master gives 16-bit samples,
clipped: the voices go to it NGS_HEADROOM down and come back up here, so
the limiter sees the sum as it would). A stream NGS cannot play (radio, more
than four packets, no voice free) is mixed here; one moves between the two
at a granule's start from where it is (HALO_VITA_NGS can change at any
time: @set HALO_VITA_NGS 0/1).

The mixer's thread runs NGS's update outside mixer_lock (it takes 1-3 ms,
mostly waiting): the game's threads never wait for it. So the packets'
samples NGS may be reading stay allocated until the update running when
they were completed has ended (ngs_graveyard), and a flushed or released
stream's voice is stopped at the next granule's start. Its progress (the
packets played out, the place in the one playing) is read at the start of
each granule, from the update before. */
#ifdef HALO_VITA
#define NGS_GRANULE 512
#define NGS_MAXIMUM_VOICES 64
#define NGS_HEADROOM 0.25f
#define NGS_GRAVEYARD 1024

int vita_ngs_open(int voices) __attribute__((weak));
int vita_ngs_voice_start(int voice, int channels, float frequency, const void *const data[4], const int bytes[4],
	const int next[4], int first, int start_bytes) __attribute__((weak));
int vita_ngs_voice_chain(int voice, int slot, const void *data, int bytes, int previous, float frequency) __attribute__((weak));
float vita_ngs_voice_frequency(int voice) __attribute__((weak));
int vita_ngs_voice_gains(int voice, int channels, float left, float right) __attribute__((weak));
void vita_ngs_voice_stop(int voice) __attribute__((weak));
void vita_ngs_voice_pause(int voice, int pause) __attribute__((weak));
int vita_ngs_voice_where(int voice, int *slot, int *byte_position) __attribute__((weak));
int vita_ngs_update(int16_t *output) __attribute__((weak));
void vita_ngs_statistics(unsigned long long *update_us, unsigned long long *updates) __attribute__((weak));
unsigned long long vita_ngs_thread_run_us(void) __attribute__((weak));

/* (the A/B: what a mix costs the mixer's thread with and without NGS) the
thread's own run time between two device calls - it blocks between them,
so its run clock is current at each call - put down to the state (NGS on or
off) and the voices playing of the call before, by how many voices; over
the whole run, so the two states are compared at the same voice counts
whatever the route did while either was on */
#define COST_BUCKETS 7
static const unsigned long cost_bucket_low[COST_BUCKETS] = { 0, 1, 4, 8, 12, 16, 24 };
static unsigned long long cost_us[2][COST_BUCKETS], cost_mixes[2][COST_BUCKETS];
static unsigned long last_mix_voices;
/* (wall, microseconds, the whole run) mix()'s stages: the voices, the
buffers and tails, NGS's update, the limiter (the thread's cost a mix less
these: SDL's and the device's part of a call) */
static unsigned long long stage_us[4], stage_mixes;
/* (the limiter's wall time a mix by HALO_LIMITER_FAST 0 1 2, the run) */
static unsigned long long limiter_mode_us[3], limiter_mode_mixes[3];
/* (the run, by HALO_MIX_NEON 0 1 2) the mixer thread's own us a mix by voices, and the voices stage's wall us a mix */
static unsigned long long cost_mode_us[3][COST_BUCKETS], cost_mode_mixes[3][COST_BUCKETS];
static unsigned long long voices_mode_us[3], voices_mode_mixes[3];
static int cost_previous_mode = -1;
/* (wall, the run) the device calls' own time, SDL_PutAudioStreamData's in it, and the calls */
static unsigned long long callback_us, put_us, callbacks;
/* the call before's: its state, voices, and the run clock at its start */
static int cost_previous_state = -1;
static unsigned long cost_previous_voices;
static unsigned long long cost_previous_run;

static void cost_call_ended(void);
static unsigned long long callback_started;

static int cost_bucket(unsigned long voices)
{
	int bucket = COST_BUCKETS - 1;

	while (bucket > 0 && voices < cost_bucket_low[bucket])
		bucket--;
	return bucket;
}

static struct
{
	/* voices NGS gave (0: not open; -1: it would not open) */
	int voices;
	/* HALO_VITA_NGS now; (HALO_VITA_NGS_AB) set instead of it, -1 not */
	int on, forced;
	unsigned long checked;
	struct sdl_stream *voice_stream[NGS_MAXIMUM_VOICES];
	BOOL voice_orphan[NGS_MAXIMUM_VOICES];
	/* the voices NGS mixes this granule */
	unsigned long active;
	/* the updates begun; the samples let go meanwhile, with the update then */
	unsigned long serial;
	void *graveyard[NGS_GRAVEYARD];
	unsigned long graveyard_serial[NGS_GRAVEYARD];
	unsigned long graveyard_count;
	int16_t output[NGS_GRANULE * OUTPUT_CHANNELS];
	/* (the sound mixer's line) voices a granule */
	unsigned long long voices_mixed;
} ngs = { .forced = -1 };

/* (the end of a device call) what it was, for the next to account */
static void cost_call_ended(void)
{
	cost_previous_state = ngs.on ? 1 : 0;
	cost_previous_mode = mix_neon >= 0 && mix_neon <= 2 ? mix_neon : -1;
	cost_previous_voices = last_mix_voices;
	if (callback_started)
	{
		callback_us += statistics_now() - callback_started;
		callbacks++;
	}
}

/* (mixer_lock held) samples NGS may read: freed once the update running now has ended */
static BOOL ngs_bury(void *samples)
{
	if (ngs.voices <= 0 || !samples)
		return FALSE;
	if (ngs.graveyard_count == NGS_GRAVEYARD)
	{
		/* (never seen: more packets completed in one update than this
		holds) the oldest kept a little longer rather than freed early */
		return FALSE;
	}
	ngs.graveyard[ngs.graveyard_count] = samples;
	ngs.graveyard_serial[ngs.graveyard_count] = ngs.serial;
	ngs.graveyard_count++;
	return TRUE;
}

/* (mixer_lock held) the samples let go before update `serial` ended */
static void ngs_graveyard_free(unsigned long serial)
{
	unsigned long index, kept = 0;

	for (index = 0; index < ngs.graveyard_count; index++)
	{
		if ((long)(ngs.graveyard_serial[index] - serial) <= 0)
			free(ngs.graveyard[index]);
		else
		{
			ngs.graveyard[kept] = ngs.graveyard[index];
			ngs.graveyard_serial[kept] = ngs.graveyard_serial[index];
			kept++;
		}
	}
	ngs.graveyard_count = kept;
}

static unsigned long ngs_frame_bytes(const struct sdl_stream *stream)
{
	return stream->channels * sizeof(short);
}

/* (mixer_lock held) a stream's packets as its voice has played them, from the update before */
static void ngs_progress(struct sdl_stream *stream)
{
	int slot = -1, byte_position = 0, playing;
	unsigned long position;

	if (stream->ngs_voice < 0 || !stream->ngs_playing)
		return;
	if (stream->ngs_flushes != stream->ngs_flushes_seen)
	{
		/* (flushed since: its packets are gone, its cursor 0) */
		vita_ngs_voice_stop(stream->ngs_voice);
		stream->ngs_playing = FALSE;
		stream->ngs_paused = FALSE;
		stream->ngs_flushes_seen = stream->ngs_flushes;
		for (position = 0; position < stream->packet_count; position++)
			stream->packets[(stream->packet_head + position) % MAXIMUM_STREAM_PACKETS].ngs_given = FALSE;
		return;
	}
	playing = vita_ngs_voice_where(stream->ngs_voice, &slot, &byte_position);
	for (position = 0; position < stream->packet_count; position++)
	{
		unsigned long ring = (stream->packet_head + position) % MAXIMUM_STREAM_PACKETS;
		struct voice_packet *packet = &stream->packets[ring];

		if (packet->finished || !packet->ngs_given)
			continue;
		if (playing && (int)(ring % 4) == slot)
		{
			stream->cursor = (double)((unsigned long)byte_position / ngs_frame_bytes(stream));
			break;
		}
		/* (played out: the chain is in the packets' order) */
		if (packet->frames)
		{
			unsigned long last = packet->frames - 1;

			stream->previous[0] = packet_sample(packet, last, 0, stream->channels);
			stream->previous[1] = packet_sample(packet, last, stream->channels - 1, stream->channels);
		}
		packet->finished = TRUE;
		stream->cursor = 0.0;
	}
	if (!playing)
	{
		stream->ngs_playing = FALSE;
		stream->ngs_paused = FALSE;
		stream->cursor = 0.0;
	}
}

/* (mixer_lock held) the stream's voice off NGS: the mixer here plays on from its place */
static void ngs_release_voice(struct sdl_stream *stream)
{
	unsigned long position;

	if (stream->ngs_voice < 0)
		return;
	if (stream->ngs_playing)
		vita_ngs_voice_stop(stream->ngs_voice);
	stream->ngs_playing = FALSE;
	stream->ngs_paused = FALSE;
	for (position = 0; position < stream->packet_count; position++)
		stream->packets[(stream->packet_head + position) % MAXIMUM_STREAM_PACKETS].ngs_given = FALSE;
	ngs.voice_stream[stream->ngs_voice] = NULL;
	stream->ngs_voice = -1;
}

/* (mixer_lock held) a packet's samples whole, for NGS; FALSE: none */
static BOOL ngs_packet_ready(struct sdl_stream *stream, struct voice_packet *packet)
{
	if (!packet->decoded)
		voice_packet_decode(stream, packet);
	if (!packet->samples || !packet->frames)
		return FALSE;
	if (stream->adpcm)
		voice_packet_decoded(stream, packet, packet->frames);
	return TRUE;
}

/* (mixer_lock held) one stream for this granule: NGS's or the mixer's here */
static void ngs_sync_stream(struct sdl_stream *stream)
{
	struct voice_mix_parameters parameters;
	unsigned long position;
	BOOL eligible;
	int voice;

	stream->ngs_active = FALSE;
	ngs_progress(stream);
	eligible = ngs.on && !stream->radio && stream->sample_rate && stream->packet_count <= 4 &&
		(stream->channels == 1 || stream->channels == 2);
	if (!eligible)
	{
		ngs_release_voice(stream);
		return;
	}
	if (stream->ngs_voice < 0)
	{
		if (!stream->packet_count)
			return;
		for (voice = 0; voice < ngs.voices; voice++)
			if (!ngs.voice_stream[voice] && !ngs.voice_orphan[voice])
				break;
		if (voice == ngs.voices)
			return;
		ngs.voice_stream[voice] = stream;
		stream->ngs_voice = voice;
		stream->ngs_playing = FALSE;
		stream->ngs_flushes_seen = stream->ngs_flushes;
	}
	voice = stream->ngs_voice;
	stream->ngs_active = TRUE;
	voice_mix_parameters(stream, &parameters);
	if (!parameters.playing)
	{
		/* (paused, or nothing queued) */
		if (stream->ngs_playing && stream->paused && !stream->ngs_paused)
		{
			vita_ngs_voice_pause(voice, 1);
			stream->ngs_paused = TRUE;
		}
		return;
	}
	if (stream->ngs_paused)
	{
		vita_ngs_voice_pause(voice, 0);
		stream->ngs_paused = FALSE;
	}
	{
		float frequency = (float)(parameters.step * OUTPUT_RATE);

		if (!stream->ngs_playing)
		{
			/* the chain from the first packet not played out, from the cursor in it */
			const void *data[4] = { NULL, NULL, NULL, NULL };
			int bytes[4] = { 0, 0, 0, 0 }, next[4] = { -1, -1, -1, -1 }, first = -1, previous = -1, start_bytes = 0;

			for (position = 0; position < stream->packet_count; position++)
			{
				unsigned long ring = (stream->packet_head + position) % MAXIMUM_STREAM_PACKETS;
				struct voice_packet *packet = &stream->packets[ring];
				int slot = (int)(ring % 4);

				if (packet->finished)
					continue;
				if (!ngs_packet_ready(stream, packet))
				{
					/* (no samples: played out at once, as mix_voice_packet does) */
					if (first < 0)
					{
						packet->finished = TRUE;
						stream->cursor = 0.0;
					}
					continue;
				}
				if (first < 0)
				{
					unsigned long whole = stream->cursor > 0.0 ? (unsigned long)stream->cursor : 0;

					if (whole >= packet->frames)
						whole = packet->frames - 1;
					first = slot;
					start_bytes = (int)(whole * ngs_frame_bytes(stream));
				}
				data[slot] = packet->samples;
				bytes[slot] = (int)(packet->frames * ngs_frame_bytes(stream));
				if (previous >= 0)
					next[previous] = slot;
				previous = slot;
				packet->ngs_given = TRUE;
			}
			if (first < 0)
			{
				stream->ngs_active = TRUE;
				return;
			}
			if (vita_ngs_voice_start(voice, (int)stream->channels, frequency, data, bytes, next, first, start_bytes) < 0)
			{
				ngs_release_voice(stream);
				return;
			}
			stream->ngs_playing = TRUE;
			stream->ngs_flushes_seen = stream->ngs_flushes;
		}
		else
		{
			/* packets queued since: onto the chain's end */
			int previous = -1;
			BOOL written = FALSE;

			for (position = 0; position < stream->packet_count; position++)
			{
				unsigned long ring = (stream->packet_head + position) % MAXIMUM_STREAM_PACKETS;
				struct voice_packet *packet = &stream->packets[ring];

				if (packet->ngs_given)
				{
					previous = (int)(ring % 4);
					continue;
				}
				if (packet->finished || !ngs_packet_ready(stream, packet))
					continue;
				vita_ngs_voice_chain(voice, (int)(ring % 4), packet->samples, (int)(packet->frames * ngs_frame_bytes(stream)),
					previous, frequency);
				packet->ngs_given = TRUE;
				previous = (int)(ring % 4);
				written = TRUE;
			}
			if (!written && frequency != vita_ngs_voice_frequency(voice))
				vita_ngs_voice_chain(voice, -1, NULL, 0, -1, frequency);
		}
		vita_ngs_voice_gains(voice, (int)stream->channels, parameters.target_left * NGS_HEADROOM,
			parameters.target_right * NGS_HEADROOM);
		/* (where a fade tail made here, or the mixer here taking over, starts its gains) */
		stream->current_left = parameters.target_left;
		stream->current_right = parameters.target_right;
		stream->gains_valid = TRUE;
		ngs.active++;
	}
}

/* (the mixer's thread, before mixer_lock: NGS's opening runs ~20 updates of
its own checks, which the game must not wait for) HALO_VITA_NGS looked at
every 50 granules */
static void ngs_setting(void)
{
	if (ngs.forced >= 0)
	{
		ngs.on = ngs.forced && ngs.voices > 0;
		return;
	}
	if (++ngs.checked % 50 == 1)
	{
		const char *setting = getenv("HALO_VITA_NGS");
		int on = setting && atoi(setting) != 0;

		if (on && !ngs.voices)
		{
			ngs.voices = vita_ngs_open ? vita_ngs_open(NGS_MAXIMUM_VOICES) : 0;
			if (ngs.voices <= 0)
			{
				ngs.voices = -1;
				platform_log("sound mixer: NGS not available: every voice mixed here");
			}
			else
				platform_log("sound mixer: NGS mixes the voices it can (%d voices)", ngs.voices);
		}
		if (on != ngs.on && ngs.voices > 0)
			platform_log("sound mixer: HALO_VITA_NGS %d", on);
		ngs.on = on && ngs.voices > 0;
	}
}

/* (mixer_lock held, the mixer's thread) every stream for this granule */
static void ngs_sync(void)
{
	struct sdl_stream *stream;
	int voice;

	ngs.active = 0;
	if (ngs.voices <= 0)
		return;
	for (voice = 0; voice < ngs.voices; voice++)
	{
		if (ngs.voice_orphan[voice])
		{
			vita_ngs_voice_stop(voice);
			ngs.voice_orphan[voice] = FALSE;
		}
	}
	for (stream = streams; stream; stream = stream->next)
		ngs_sync_stream(stream);
}

/* the game's stream let go (stream_release, mixer_lock held): its voice stopped at the next granule */
static void ngs_stream_gone(struct sdl_stream *stream)
{
	if (stream->ngs_voice < 0)
		return;
	ngs.voice_orphan[stream->ngs_voice] = TRUE;
	ngs.voice_stream[stream->ngs_voice] = NULL;
	stream->ngs_voice = -1;
}
#endif

static void mix(float *output, unsigned long frames)
{
	struct sdl_stream *stream;
	unsigned long generation, voices = 0;
	unsigned long long started = statistics_now();

	memset(output, 0, frames * OUTPUT_CHANNELS * sizeof(float));
	{
		static unsigned long neon_calls;

		if (mix_neon < 0 || !(++neon_calls & 63))
		{
			mix_neon = getenv("HALO_MIX_NEON") ? atoi(getenv("HALO_MIX_NEON")) : 1;
			if (mix_neon < 0 || mix_neon > 2)
				mix_neon = 1;
		}
	}
	if (audio_verify < 0)
		audio_verify = getenv("HALO_AUDIO_VERIFY") && atoi(getenv("HALO_AUDIO_VERIFY"));
	if (audio_verify > 0 && frames <= VERIFY_FRAMES)
		memset(verify_mix, 0, frames * OUTPUT_CHANNELS * sizeof(float));
	/* a game thread that wants the lock (to queue or complete packets)
	gets it between two voices, so it waits for one voice's mix at most
	rather than all of them: the mixer runs on its own thread at a higher
	priority than the game's, and with many voices playing (heavy combat
	on the Vita) a whole mix takes milliseconds that the sound update on
	the tick thread spent waiting. Letting go and taking the lock again
	at once is not enough (the mixer takes it back before the waiter
	wakes): the mixer waits, briefly, until the waiter has it */
#ifdef HALO_VITA
	if (frames == NGS_GRANULE && !frame_locked_mixing_now())
		ngs_setting();
#endif
	pthread_mutex_lock(&mixer_lock);
#ifdef HALO_VITA
	if (frames == NGS_GRANULE && !frame_locked_mixing_now())
		ngs_sync();
	else
		ngs.active = 0;
#endif
	/* (stopped voices' tails kept by the flush: made first, as at the stop) */
	if (fade_jobs)
		fade_jobs_make();
	mix_pass++;
	generation = stream_list_generation;
	stream = streams;
	while (stream)
	{
		struct sdl_stream *next;

		if (stream->mix_pass != mix_pass)
		{
			stream->mix_pass = mix_pass;
			if (stream->packet_count && !stream->paused)
				voices++;
#ifdef HALO_VITA
			/* (NGS's this granule: ngs_sync) */
			if (!(ngs.active && stream->ngs_active))
#endif
			mix_one_voice(stream, output, frames);
			next = stream->next;
			if (__atomic_load_n(&game_lock_wanted, __ATOMIC_SEQ_CST))
			{
				unsigned long spins = 0;

				pthread_mutex_unlock(&mixer_lock);
				/* (bounded: a waiter slow to wake costs the mixer at
				most this, never the audio) */
				while (__atomic_load_n(&game_lock_wanted, __ATOMIC_SEQ_CST) && ++spins < 20000)
					;
				pthread_mutex_lock(&mixer_lock);
				if (generation != stream_list_generation)
				{
					generation = stream_list_generation;
					next = streams;
				}
			}
		}
		else
		{
			next = stream->next;
		}
		stream = next;
	}
#ifdef HALO_VITA
	unsigned long long stage_mark = statistics_now();

	stage_us[0] += stage_mark - started;
	if (mix_neon >= 0 && mix_neon <= 2)
	{
		voices_mode_us[mix_neon] += stage_mark - started;
		voices_mode_mixes[mix_neon]++;
	}
#endif
	mix_buffers(output, frames);
	fade_tails_mix(output, frames);
#ifdef HALO_VITA
	stage_us[1] += statistics_now() - stage_mark;
	stage_mark = statistics_now();
	if (ngs.active)
	{
		/* NGS's granule, outside the lock (the game's threads never wait for
		it), then its voices added to the rest, back up from their headroom */
		unsigned long serial = ++ngs.serial, index;
		int result;

		ngs.voices_mixed += ngs.active;
		pthread_mutex_unlock(&mixer_lock);
		result = vita_ngs_update(ngs.output);
		pthread_mutex_lock(&mixer_lock);
		ngs_graveyard_free(serial);
		pthread_mutex_unlock(&mixer_lock);
		if (result >= 0)
			for (index = 0; index < NGS_GRANULE * OUTPUT_CHANNELS; index++)
				output[index] += (float)ngs.output[index] * (1.0f / (32768.0f * NGS_HEADROOM));
	}
	else
	{
		/* (no update to come: nothing reads what was let go) */
		if (ngs.graveyard_count)
			ngs_graveyard_free(ngs.serial + 1);
		pthread_mutex_unlock(&mixer_lock);
	}
#else
	pthread_mutex_unlock(&mixer_lock);
#endif
	statistics_mix_us += statistics_now() - started;
	statistics_mixes++;
	statistics_voices += voices;
#ifdef HALO_VITA
	last_mix_voices = voices;
	stage_us[2] += statistics_now() - stage_mark;
	stage_mark = statistics_now();
#endif
	limit(&output_limiter, output, frames);
#ifdef HALO_VITA
	stage_us[3] += statistics_now() - stage_mark;
	stage_mixes++;
	if (limiter_fast >= 0 && limiter_fast <= 2)
	{
		limiter_mode_us[limiter_fast] += statistics_now() - stage_mark;
		limiter_mode_mixes[limiter_fast]++;
	}
#endif
	{
		/* (debug) HALO_AUDIO_DUMP=<file>: the mix as it goes to the device,
		raw 32-bit float stereo at 48 kHz, for listening to and measuring
		the output without a device (e.g. sox -t f32 -r 48000 -c 2) */
		static FILE *dump, *reference_dump;
		static int dump_checked, reference_dump_checked;

		dump_mix("HALO_AUDIO_DUMP", &dump, &dump_checked, output, frames);
		if (audio_verify > 0 && frames <= VERIFY_FRAMES)
		{
			limit(&verify_limiter, verify_mix, frames);
			dump_mix("HALO_AUDIO_DUMP_REF", &reference_dump, &reference_dump_checked, verify_mix, frames);
		}
	}
}

/* ---------- output */

static SDL_AudioStream *audio_stream;
static BOOL audio_started = FALSE;
static BOOL frame_locked_mixing = FALSE;

/* (ngs_sync: NGS only for the device's mixes) */
static int frame_locked_mixing_now(void)
{
#ifdef HALO_VITA
	if (ngs.forced >= 0)
		return FALSE;
#endif
	return frame_locked_mixing || !audio_stream;
}

void vita_host_pin_current_thread(int core) __attribute__((weak));
#ifdef HALO_VITA
int vita_host_fourth_core_move(const char *role);
int vita_host_fourth_core_join(const char *role, int level);
int vita_host_fourth_core_step_aside(int aside);
void vita_host_thread_watch(const char *role);
#endif

/* the mixer moved to the fourth core (audio_callback) */
static int mixer_on_fourth_core;

/* The mixer late on the fourth core: off it for the rest of the run.
xal's insider.21 log (Oct 22, All async): with the fourth core busy - the
helpers at 11-15 ms a frame, the core 48-56% busy, after a network game and
at the menus - the device's calls came up to 50 ms apart, 47 and 49 of them
over 25 ms in ten seconds, and the menus' music crackled; with the core
under 40% busy, none. The mixer is the game's highest priority thread, but
the system's own work shares the fourth core. Two calls over 25 ms apart
within a second move it to cores 0-2, where it preempts a game thread for
well under a millisecond a mix (Audio's 0.5-0.9 ms); HALO_AUDIO_CORE=3
keeps it there whatever happens */
static int mixer_fourth_core_left;
static int mixer_fourth_core_forced;

static void mixer_fourth_core_late(unsigned long long now, unsigned long long gap)
{
	static unsigned long long last_late;

	if (!mixer_on_fourth_core || mixer_fourth_core_left || mixer_fourth_core_forced)
		return;
	if (last_late && now - last_late < 1000000ull)
	{
#ifdef HALO_VITA
		if (vita_host_fourth_core_step_aside(1) >= 0)
#endif
		{
			mixer_fourth_core_left = 1;
			platform_log("sound mixer: the device's calls came late on the fourth core (%.1f ms apart, twice in a second): "
				"the mixer on cores 0-2 from now on", (double)gap / 1000.0);
		}
	}
	last_late = now;
}

/* The loading screen's chant (DirectSound buffers, mix_buffers) on the
mixer's thread: while it plays, a mixer on the Vita's fourth core steps
aside to cores 0-2 - a map's load keeps the fourth core busy (the cache file
thread at 77-86% of it at Fourth core helpers All async, insider.20 and .21
testers' logs, while cores 0-2 idle under 20%) and the chant crackled
there: its mixes came late. Nothing played during a load before insider.21,
so late mixes were silent. When it stops, halo.log says how late the
device's calls came meanwhile */
static struct
{
	/* playing now (mix_buffers), and as the mixer last saw it */
	volatile int heard;
	int was_heard;
	int aside;
	unsigned long long started_us;
	unsigned long long longest_gap_us;
	unsigned long late;
	unsigned long mixes;
} chant;

static void chant_update(void)
{
	int heard = chant.heard;

	if (heard)
		chant.mixes++;
	if (heard == chant.was_heard)
		return;
	chant.was_heard = heard;
#ifdef HALO_VITA
	if (mixer_on_fourth_core && !mixer_fourth_core_left && heard != chant.aside)
	{
		vita_host_fourth_core_step_aside(heard);
		chant.aside = heard;
	}
#endif
	if (heard)
	{
		chant.started_us = statistics_now();
		chant.longest_gap_us = 0;
		chant.late = 0;
		chant.mixes = 0;
		return;
	}
	platform_log("sound mixer: the loading screen's chant played %.1f s (%lu mixes%s): device calls over 25 ms apart %lu, "
		"longest gap %.1f ms", (double)(statistics_now() - chant.started_us) / 1.0e6, chant.mixes,
		mixer_on_fourth_core ? ", the mixer off the fourth core meanwhile" : "", chant.late,
		(double)chant.longest_gap_us / 1000.0);
}

static void SDLCALL audio_callback_mix(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount)
{
	float buffer[MIX_CHUNK_FRAMES * OUTPUT_CHANNELS];
	static int pinned;

	(void)userdata;
	(void)total_amount;
#ifdef HALO_VITA
	callback_started = statistics_now();
	if (vita_ngs_thread_run_us)
	{
		unsigned long long run = vita_ngs_thread_run_us();

		if (cost_previous_state >= 0 && run >= cost_previous_run && run - cost_previous_run < 100000ull)
		{
			cost_us[cost_previous_state][cost_bucket(cost_previous_voices)] += run - cost_previous_run;
			cost_mixes[cost_previous_state][cost_bucket(cost_previous_voices)]++;
			if (cost_previous_mode >= 0)
			{
				cost_mode_us[cost_previous_mode][cost_bucket(cost_previous_voices)] += run - cost_previous_run;
				cost_mode_mixes[cost_previous_mode][cost_bucket(cost_previous_voices)]++;
			}
		}
		cost_previous_run = run;
	}
#endif
	if (!pinned)
	{
		/* (Vita) SDL starts its audio thread on any core, above the
		game's priority: wherever it lands it preempts that core's thread
		for the length of a mix, the tick's on the third core included.
		HALO_AUDIO_CORE=0-2 pins it (default -1: left to the system; on
		core 1, with the render worker, the user heard crackle in the b30
		fight, while unpinned it inflated the tick's sound time).
		HALO_AUDIO_CORE=3, or without HALO_AUDIO_CORE Fourth core helpers
		at Audio or All async: the Vita's fourth core, where the system
		allows it (vita_fourth_core.c; as in Bruno Santana's modified build.
		The game waits for the mixer's lock, and the system's processes
		there run too: the sound mixer's line says how late the device's
		calls came and how long the game waited) */
		pinned = 1;
		if (vita_host_pin_current_thread)
		{
			const char *setting = getenv("HALO_AUDIO_CORE");
			int core = setting ? atoi(setting) : -1;

			if (core >= 0 && core <= 2)
				vita_host_pin_current_thread(core);
#ifdef HALO_VITA
			if (core == 3)
			{
				mixer_on_fourth_core = vita_host_fourth_core_move("sound mixer") == 3;
				mixer_fourth_core_forced = 1;
			}
			else if (!setting)
				mixer_on_fourth_core = vita_host_fourth_core_join("sound mixer", 1) == 3;
			else
				vita_host_thread_watch("sound mixer");
#endif
		}
	}
	{
		static unsigned long long previous_call;
		unsigned long long now = statistics_now();

		if (previous_call && now > previous_call)
		{
			unsigned long long gap = now - previous_call;

			if (gap > statistics_callback_gap_us)
				statistics_callback_gap_us = gap;
			if (gap > 25000)
				statistics_callbacks_late++;
			{
				int mode = fade_defer_now();

				calls_by_fade_mode[mode]++;
				if (gap > 25000)
					late_by_fade_mode[mode]++;
			}
			if (gap > 25000)
				mixer_fourth_core_late(now, gap);
			if (chant.heard)
			{
				if (gap > chant.longest_gap_us)
					chant.longest_gap_us = gap;
				if (gap > 25000)
					chant.late++;
			}
		}
		previous_call = now;
	}
#ifdef HALO_VITA
	if (ngs.voices > 0 || getenv("HALO_VITA_NGS"))
	{
		/* (HALO_VITA_NGS) whole granules of NGS_GRANULE frames, what the
		device takes of one at a time, the rest kept for its next call */
		static float granule[NGS_GRANULE * OUTPUT_CHANNELS];
		static unsigned long granule_left, granule_at;

		while (additional_amount > 0)
		{
			unsigned long frames = (unsigned long)additional_amount / (OUTPUT_CHANNELS * sizeof(float));

			if (!frames)
				frames = 1;
			if (!granule_left)
			{
				mix(granule, NGS_GRANULE);
				granule_left = NGS_GRANULE;
				granule_at = 0;
			}
			if (frames > granule_left)
				frames = granule_left;
			{
				unsigned long long put_from = statistics_now();

				SDL_PutAudioStreamData(stream, granule + granule_at * OUTPUT_CHANNELS, (int)(frames * OUTPUT_CHANNELS * sizeof(float)));
				put_us += statistics_now() - put_from;
			}
			granule_at += frames;
			granule_left -= frames;
			additional_amount -= (int)(frames * OUTPUT_CHANNELS * sizeof(float));
		}
		chant_update();
		cost_call_ended();
		return;
	}
#endif
	while (additional_amount > 0)
	{
		unsigned long frames = (unsigned long)additional_amount / (OUTPUT_CHANNELS * sizeof(float));

		if (frames > MIX_CHUNK_FRAMES)
			frames = MIX_CHUNK_FRAMES;
		if (!frames)
			frames = 1;
		mix(buffer, frames);
#ifdef HALO_VITA
		{
			unsigned long long put_from = statistics_now();

			SDL_PutAudioStreamData(stream, buffer, (int)(frames * OUTPUT_CHANNELS * sizeof(float)));
			put_us += statistics_now() - put_from;
		}
#else
		SDL_PutAudioStreamData(stream, buffer, (int)(frames * OUTPUT_CHANNELS * sizeof(float)));
#endif
		additional_amount -= (int)(frames * OUTPUT_CHANNELS * sizeof(float));
	}
	chant_update();
#ifdef HALO_VITA
	cost_call_ended();
#endif
}

/* The process ending (vita_main.c vita_process_exit): the mixer stopped
before the process is torn down - it reads the game's sounds, which the
exiting thread no longer keeps in order. mixer_exit is set, then the exit
waits (bounded) until a mix in progress has left; a device call after it
returns at once (SDL plays silence). The flags are sequentially consistent
both ways (set, then look), so a mix either sees mixer_exit or is seen
inside. */
static volatile int mixer_exit, mixer_inside;

static void SDLCALL audio_callback(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount)
{
	if (__atomic_load_n(&mixer_exit, __ATOMIC_SEQ_CST))
		return;
	__atomic_store_n(&mixer_inside, 1, __ATOMIC_SEQ_CST);
	if (!__atomic_load_n(&mixer_exit, __ATOMIC_SEQ_CST))
		audio_callback_mix(userdata, stream, additional_amount, total_amount);
	__atomic_store_n(&mixer_inside, 0, __ATOMIC_SEQ_CST);
}

/* 1 if the mixer is out (or never ran); 0 if a mix was still in after
timeout_us */
int dsound_sdl_stop_mixer_for_exit(unsigned long timeout_us)
{
	unsigned long long from = statistics_now();

	__atomic_store_n(&mixer_exit, 1, __ATOMIC_SEQ_CST);
	while (__atomic_load_n(&mixer_inside, __ATOMIC_SEQ_CST))
	{
		if (statistics_now() - from >= timeout_us)
			return 0;
		SDL_Delay(1);
	}
	return 1;
}

/* without a device, drain voices in real time */
static void *silent_clock_thread(void *parameter)
{
	float buffer[480 * OUTPUT_CHANNELS];
	struct timespec next;

	(void)parameter;
	clock_gettime(CLOCK_MONOTONIC, &next);
	for (;;)
	{
		mix(buffer, 480);
		next.tv_nsec += 10000000L;
		if (next.tv_nsec >= 1000000000L)
		{
			next.tv_nsec -= 1000000000L;
			next.tv_sec++;
		}
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
	}
	return NULL;
}

static void audio_start(void)
{
	SDL_AudioSpec spec;

	if (audio_started)
		return;
	audio_started = TRUE;
	ima_build_tables();
	volumes_read();

	{
		/* (debug) HALO_FIXED_TICK: no device and no clock thread; the
		game's frames drive the mixer instead (DirectSoundDoWork), one
		tick's worth of audio each, so voices finish on the same frame in
		every run */
		const char *setting = getenv("HALO_FIXED_TICK");

		if (setting && atoi(setting))
		{
			frame_locked_mixing = TRUE;
			return;
		}
	}
	if (config_boolean("audio.enabled") && platform_sdl_initialize())
	{
		spec.format = SDL_AUDIO_F32;
		spec.channels = OUTPUT_CHANNELS;
		spec.freq = OUTPUT_RATE;
		SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
		audio_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, audio_callback, NULL);
		if (audio_stream)
		{
			SDL_ResumeAudioStreamDevice(audio_stream);
			return;
		}
		platform_log("cannot open an audio device (%s); sound is silent", SDL_GetError());
	}
	{
		pthread_t thread;

		pthread_create(&thread, NULL, silent_clock_thread, NULL);
		pthread_detach(thread);
	}
}

/* ---------- completion */

static void packet_release(struct voice_packet *entry)
{
#ifdef HALO_VITA
	/* (NGS may be reading them: ngs_bury) */
	if (!ngs_bury(entry->samples))
#endif
	free(entry->samples);
	entry->samples = NULL;
}

/* (debug) HALO_AUDIO_PACKET_TRACE=1: each packet the mixer played out, with
where its data was and the RMS of what it decoded of it
(run_ce_ogg_sound_test.sh: a Custom Edition Ogg Vorbis sound's Xbox ADPCM,
custom_edition_sounds.c, is played) */
static void packet_trace(const struct sdl_stream *stream, const struct voice_packet *entry)
{
	static int trace = -1;
	unsigned long frames, index, count;
	double sum = 0.0;

	if (trace < 0)
		trace = getenv("HALO_AUDIO_PACKET_TRACE") && atoi(getenv("HALO_AUDIO_PACKET_TRACE"));
	if (!trace || !entry->finished || !entry->samples)
		return;
	frames = stream->adpcm ? entry->decoded_frames : entry->frames;
	if (frames > entry->frames)
		frames = entry->frames;
	count = frames * stream->channels;
	for (index = 0; index < count; index++)
		sum += (double)entry->samples[index] * entry->samples[index];
	platform_log("mixer: played %lu frames of a %s %lu-channel packet at %p (%lu bytes), rms %.0f",
		frames, stream->adpcm ? "adpcm" : "pcm", stream->channels, entry->packet.pvBuffer,
		(unsigned long)entry->packet.dwMaxSize, count ? sqrt(sum / (double)count) : 0.0);
}

/* completes the head packet; called with the lock held, which the game's
callback runs without */
static void stream_complete_head(struct sdl_stream *stream, DWORD status, DWORD completed_size)
{
	struct voice_packet *entry = &stream->packets[stream->packet_head];
	XMEDIAPACKET packet = entry->packet;

	packet_trace(stream, entry);
	/* (one not played to its end, flushed: the cursor was its place, and the
	mixer may take the next while the lock is let go below) */
	if (!entry->finished)
		stream->cursor = 0.0;
	packet_release(entry);
	entry->finished = FALSE;
	stream->packet_head = (stream->packet_head + 1) % MAXIMUM_STREAM_PACKETS;
	stream->packet_count--;
	if (packet.pdwCompletedSize)
		*packet.pdwCompletedSize = completed_size;
	if (packet.pdwStatus)
		*packet.pdwStatus = status;
	if (stream->callback)
	{
		pthread_mutex_unlock(&mixer_lock);
		stream->callback(stream->context, packet.pContext, status);
		game_lock();
	}
	else if (packet.hCompletionEvent)
	{
		SetEvent(packet.hCompletionEvent);
	}
}

static void streams_complete_finished(void)
{
	struct sdl_stream *stream;

	game_lock();
	for (stream = streams; stream; stream = stream->next)
	{
		while (stream->packet_count && stream->packets[stream->packet_head].finished)
			stream_complete_head(stream, XMEDIAPACKET_STATUS_SUCCESS, stream->packets[stream->packet_head].packet.dwMaxSize);
	}
	pthread_mutex_unlock(&mixer_lock);
}

/* ---------- stream interface */

static struct sdl_stream *stream_from_interface(void *stream)
{
	return (struct sdl_stream *)stream;
}

static ULONG STDMETHODCALLTYPE stream_add_reference(IDirectSoundStream *object)
{
	struct sdl_stream *stream = stream_from_interface(object);
	ULONG count;

	game_lock();
	count = ++stream->reference_count;
	pthread_mutex_unlock(&mixer_lock);
	return count;
}

static HRESULT STDMETHODCALLTYPE stream_flush(IDirectSoundStream *object);

static ULONG STDMETHODCALLTYPE stream_release(IDirectSoundStream *object)
{
	struct sdl_stream *stream = stream_from_interface(object);
	struct sdl_stream **link;
	ULONG count;

	game_lock();
	count = --stream->reference_count;
	pthread_mutex_unlock(&mixer_lock);
	if (count)
		return count;

	stream_flush(object);
	game_lock();
	for (link = &streams; *link; link = &(*link)->next)
	{
		if (*link == stream)
		{
			*link = stream->next;
			break;
		}
	}
	stream_list_generation++;
#ifdef HALO_VITA
	ngs_stream_gone(stream);
#endif
	pthread_mutex_unlock(&mixer_lock);
	free(stream);
	return 0;
}

static HRESULT STDMETHODCALLTYPE stream_get_info(IDirectSoundStream *object, LPXMEDIAINFO information)
{
	struct sdl_stream *stream = stream_from_interface(object);

	memset(information, 0, sizeof(*information));
	information->dwFlags = XMO_STREAMF_FIXED_SAMPLE_SIZE | XMO_STREAMF_INPUT_ASYNC;
	information->dwInputSize = stream->adpcm ? XBOX_ADPCM_BLOCK_BYTES * stream->channels : 2 * stream->channels;
	return S_OK;
}

static HRESULT STDMETHODCALLTYPE stream_get_status(IDirectSoundStream *object, LPDWORD status)
{
	struct sdl_stream *stream = stream_from_interface(object);

	*status = __atomic_load_n(&stream->packet_count, __ATOMIC_ACQUIRE) < MAXIMUM_STREAM_PACKETS ? XMO_STATUSF_ACCEPT_INPUT_DATA : 0;
	return S_OK;
}

static HRESULT STDMETHODCALLTYPE stream_process(IDirectSoundStream *object, LPCXMEDIAPACKET input, LPCXMEDIAPACKET output)
{
	struct sdl_stream *stream = stream_from_interface(object);
	struct voice_packet *entry;
	unsigned long frames;

	(void)output;
	if (!input)
		return E_INVALIDARG;
	/* The packet is decoded when the mixer first reaches it
	(mix_voice_packet), not here: this is the game's thread, the tick's on
	the Vita, where a heavy fight queued tens of packets a frame. The
	packet's memory (the sound cache's) stays the game's to keep until the
	packet completes, which is after the mixer has played it. */
	frames = stream->adpcm ?
		input->dwMaxSize / (XBOX_ADPCM_BLOCK_BYTES * stream->channels) * XBOX_ADPCM_BLOCK_SAMPLES :
		input->dwMaxSize / (2 * stream->channels);
	game_lock();
	if (stream->packet_count == MAXIMUM_STREAM_PACKETS)
	{
		pthread_mutex_unlock(&mixer_lock);
		return E_OUTOFMEMORY;
	}
	entry = &stream->packets[(stream->packet_head + stream->packet_count) % MAXIMUM_STREAM_PACKETS];
	entry->packet = *input;
	entry->samples = NULL;
	entry->decoded = FALSE;
	entry->frames = frames;
	entry->finished = FALSE;
#ifdef HALO_VITA
	entry->ngs_given = FALSE;
#endif
	if (input->pdwStatus)
		*input->pdwStatus = XMEDIAPACKET_STATUS_PENDING;
	if (input->pdwCompletedSize)
		*input->pdwCompletedSize = 0;
	if (!stream->packet_count)
	{
		/* a stream that ran dry starts over */
		stream->cursor = 0.0;
		stream->gains_valid = FALSE;
	}
	stream->packet_count++;
	pthread_mutex_unlock(&mixer_lock);
	return S_OK;
}

static HRESULT STDMETHODCALLTYPE stream_discontinuity(IDirectSoundStream *object)
{
	(void)object;
	return S_OK;
}

/* port: a stopped voice faded out (sound_manager.c: a sound whose channel
another sound takes, on a Halo 2 level). The stop asks for it first
(dsound_fade_next_stop); the flush mixes the voice's next frames, from where
the mixer is, into a tail of its own, turned down over its length (a half
cosine), which the mixer adds to the next mixes - then the voice is flushed
as ever, and the new sound starts on it at once. A tail is the mix as it
was, so no packet outlives the flush. HALO_SOUND_TRACE=1 logs each tail's
start and end */
#define FADE_TAILS 8
#define FADE_TAIL_MAXIMUM_FRAMES (OUTPUT_RATE * 120 / 1000)

static struct fade_tail
{
	float *samples;           /* FADE_TAIL_MAXIMUM_FRAMES stereo frames (made at the first use) */
	unsigned long frames, position;
	char name[48];
} fade_tails[FADE_TAILS];
static unsigned long fade_next_stop_frames;
static char fade_next_stop_name[48];
static int fade_trace = -1;

void dsound_fade_next_stop(unsigned long milliseconds, char const *name)
{
	unsigned long frames = milliseconds * (OUTPUT_RATE / 1000);

	fade_next_stop_frames = frames > FADE_TAIL_MAXIMUM_FRAMES ? FADE_TAIL_MAXIMUM_FRAMES : frames;
	snprintf(fade_next_stop_name, sizeof(fade_next_stop_name), "%s", name ? name : "");
}

/* (mixer_lock held) */
static struct fade_tail *fade_tail_make(struct sdl_stream *stream, unsigned long frames,
	const struct voice_mix_parameters *parameters, const char *name)
{
	struct fade_tail *tail = NULL;
	unsigned long i;
	float peak = 0.0f;

	for (i = 0; i < FADE_TAILS && !tail; i++)
	{
		if (fade_tails[i].position >= fade_tails[i].frames)
			tail = &fade_tails[i];
	}
	if (!tail)
		return NULL;
	if (!tail->samples && !(tail->samples = malloc(FADE_TAIL_MAXIMUM_FRAMES * OUTPUT_CHANNELS * sizeof(float))))
		return NULL;
	memset(tail->samples, 0, frames * OUTPUT_CHANNELS * sizeof(float));
	mix_one_voice_with(stream, *parameters, tail->samples, frames);
	for (i = 0; i < frames; i++)
	{
		float gain = 0.5f + 0.5f * cosf(3.14159265f * (float)i / (float)frames);

		if (fabsf(tail->samples[OUTPUT_CHANNELS * i]) > peak)
			peak = fabsf(tail->samples[OUTPUT_CHANNELS * i]);
		tail->samples[OUTPUT_CHANNELS * i] *= gain;
		tail->samples[OUTPUT_CHANNELS * i + 1] *= gain;
	}
	snprintf(tail->name, sizeof(tail->name), "%s", name);
	tail->frames = frames;
	tail->position = 0;
	if (fade_trace < 0)
		fade_trace = getenv("HALO_SOUND_TRACE") && atoi(getenv("HALO_SOUND_TRACE"));
	if (fade_trace)
		platform_log("sound trace: fade start: %s out over %lu ms (its level %.3f at the stop)", tail->name,
			frames / (OUTPUT_RATE / 1000), peak);
	return tail;
}

/* ---------- (perf/vita-audio-hw) fade tails made on the mixer's thread

A stopped voice's tail (fade_tail_make: its next frames mixed, ~120 ms) was
made by the flush, on the thread that stops the sound - the tick's on the
Vita, inside sound_render: on a Halo 2 level each sound that takes a
playing channel cost the tick ~0.5 ms ("stops of taken channels" 0.6-2 ms a
call in Zanzibar's fights with 15 bots, dev Vita Nov 11). Now the flush
keeps what the tail is made from - a copy of the stream (its packets, its
place), the packets' samples handed over and their undecoded bytes copied
(the game may reuse its memory once the packets complete), and the gains
and pitch it had - and the mixer's thread makes the same tail with the same
code at the start of its next mix, before any tail is mixed: where the
tail made at the stop would have begun too. The stream itself moves on as
the tail's mixing would have moved it (fade_tail_advance: the packets the
tail plays through finish, so they complete as before - the game queues
more on a finished packet, not on a flushed one). HALO_FADE_DEFER=0: made
at the stop as before; =2: both, compared (the tail's samples and the
packets finished), the old one used; "fade tails" lines count them */

struct fade_job
{
	struct fade_job *next;
	struct sdl_stream snapshot;
	struct voice_mix_parameters parameters;
	unsigned long frames;
	char name[48];
	/* the packets whose samples are the job's, and copies of undecoded bytes */
	BOOL owned[MAXIMUM_STREAM_PACKETS];
	void *bytes[MAXIMUM_STREAM_PACKETS];
	/* (HALO_FADE_DEFER=2) the tail made at the stop */
	float *expected;
};

static struct fade_job **fade_jobs_end = &fade_jobs;
static int fade_defer = -1;
static unsigned long fade_deferred, fade_compared, fade_different, fade_state_different, fade_no_slot;
/* (the flushes that faded a voice: their wall time on the stopping thread, by HALO_FADE_DEFER) */
static unsigned long long fade_flush_us[3], fade_flushes[3];

static int fade_defer_now(void)
{
	return fade_defer >= 0 && fade_defer <= 2 ? fade_defer : 1;
}

/* the stream moved on as mix_voice would move it mixing frames frames with
parameters, without mixing or decoding: the frames a run takes from a
packet are those whose index (the position's high word, stepping in 32.32
fixed point) stays inside it, as mix_run counts them */
static void fade_tail_advance(struct sdl_stream *stream, const struct voice_mix_parameters *parameters, unsigned long frames)
{
	double step = parameters->step;
	uint64_t fixed_step;
	unsigned long frame = 0;

	if (!parameters->playing)
		return;
	fixed_step = (uint64_t)(step * 4294967296.0 + 0.5);
	while (frame < frames)
	{
		struct voice_packet *packet = NULL;
		unsigned long position_index, mixed, run = frames - frame;
		uint32_t whole;
		uint64_t position, end;
		double cursor;

		/* (mix_voice_packet: the first not played out, those passed finished) */
		for (;;)
		{
			unsigned long index;

			packet = NULL;
			for (index = 0; index < stream->packet_count; index++)
			{
				struct voice_packet *candidate = &stream->packets[(stream->packet_head + index) % MAXIMUM_STREAM_PACKETS];

				if (!candidate->finished)
				{
					packet = candidate;
					break;
				}
			}
			if (!packet || stream->cursor < (double)packet->frames)
				break;
			stream->cursor -= (double)packet->frames;
			packet->finished = TRUE;
		}
		if (!packet)
			break;
		cursor = stream->cursor;
		whole = (uint32_t)cursor;
		position = ((uint64_t)whole << 32) | (uint32_t)((cursor - (double)whole) * 4294967296.0);
		end = (uint64_t)packet->frames << 32;
		position_index = (unsigned long)(position >> 32);
		if (position_index >= packet->frames)
			mixed = 0;
		else if (!fixed_step)
			mixed = run;
		else
		{
			uint64_t inside = (end - position + fixed_step - 1) / fixed_step;

			mixed = inside < (uint64_t)run ? (unsigned long)inside : run;
		}
		stream->cursor = cursor + (double)mixed * step;
		frame += mixed;
		if (!mixed)
			break;
	}
}

/* (mixer_lock held, the flush) the tail kept for the mixer's thread; own:
the samples handed over (else the job decodes its own from copies of the
bytes, the stream keeping its samples: HALO_FADE_DEFER=2) */
static struct fade_job *fade_job_queue(struct sdl_stream *stream, unsigned long frames, const char *name, BOOL own)
{
	struct fade_job *job = calloc(1, sizeof(*job));
	unsigned long index;

	if (!job)
		return NULL;
	job->snapshot = *stream;
	job->snapshot.next = NULL;
	voice_mix_parameters(stream, &job->parameters);
	job->frames = frames;
	snprintf(job->name, sizeof(job->name), "%s", name);
	for (index = 0; index < stream->packet_count; index++)
	{
		unsigned long ring = (stream->packet_head + index) % MAXIMUM_STREAM_PACKETS;
		struct voice_packet *original = &stream->packets[ring], *copy = &job->snapshot.packets[ring];

		if (original->finished)
		{
			/* (never read: the tail starts past it) */
			copy->samples = NULL;
			continue;
		}
		job->owned[ring] = TRUE;
		if (own)
		{
			/* its samples the job's (the flush's completion frees nothing) */
			original->samples = NULL;
		}
		else
		{
			/* (decoded again by the job from the bytes) */
			copy->samples = NULL;
			copy->decoded = FALSE;
			copy->decoded_frames = 0;
		}
		if ((!copy->decoded || (stream->adpcm && copy->decoded_frames < copy->frames)) && copy->packet.pvBuffer &&
			copy->packet.dwMaxSize)
		{
			job->bytes[ring] = malloc(copy->packet.dwMaxSize);
			if (job->bytes[ring])
				memcpy(job->bytes[ring], copy->packet.pvBuffer, copy->packet.dwMaxSize);
			else if (!copy->decoded)
				copy->frames = 0;
			copy->packet.pvBuffer = job->bytes[ring];
		}
	}
	*fade_jobs_end = job;
	fade_jobs_end = &job->next;
	fade_deferred++;
	return job;
}

/* (mixer_lock held, mix()) the tails kept, made in their order */
static void fade_jobs_make(void)
{
	while (fade_jobs)
	{
		struct fade_job *job = fade_jobs;
		struct fade_tail *tail;
		unsigned long index;

		fade_jobs = job->next;
		if (!fade_jobs)
			fade_jobs_end = &fade_jobs;
		tail = fade_tail_make(&job->snapshot, job->frames, &job->parameters, job->name);
		if (job->expected)
		{
			fade_compared++;
			/* (=2 only: the tail made at the stop held a slot for a moment, so a
			later stop's could take the one this job finds free) */
			if (!tail)
				fade_no_slot++;
			else if (memcmp(tail->samples, job->expected, job->frames * OUTPUT_CHANNELS * sizeof(float)))
			{
				unsigned long first = 0, count = 0, sample;
				double largest = 0.0;

				for (sample = 0; sample < job->frames * OUTPUT_CHANNELS; sample++)
					if (memcmp(&tail->samples[sample], &job->expected[sample], sizeof(float)))
					{
						double difference = fabs((double)tail->samples[sample] - (double)job->expected[sample]);

						if (!count)
							first = sample;
						count++;
						if (difference > largest)
							largest = difference;
					}
				fade_different++;
				if (fade_different <= 5)
					platform_log("fade tails: DIFFERENT %s: %lu of %lu samples from %lu, largest %.3g (%s, %lu ch, radio %d, "
						"packets %lu, cursor %.3f, step %.4f)", job->name, count, job->frames * OUTPUT_CHANNELS, first, largest,
						job->snapshot.adpcm ? "adpcm" : "pcm", job->snapshot.channels, job->snapshot.radio,
						job->snapshot.packet_count, job->snapshot.cursor, job->parameters.step);
			}
			/* (=2: the tail made at the stop plays) */
			if (tail)
				memcpy(tail->samples, job->expected, job->frames * OUTPUT_CHANNELS * sizeof(float));
		}
		for (index = 0; index < MAXIMUM_STREAM_PACKETS; index++)
		{
			if (job->owned[index])
				free(job->snapshot.packets[index].samples);
			free(job->bytes[index]);
		}
		free(job->expected);
		free(job);
	}
}

/* (mixer_lock held) the tails added to the mix */
static void fade_tails_mix(float *output, unsigned long frames)
{
	unsigned long t;

	for (t = 0; t < FADE_TAILS; t++)
	{
		struct fade_tail *tail = &fade_tails[t];
		unsigned long count, i;

		if (tail->position >= tail->frames)
			continue;
		count = tail->frames - tail->position < frames ? tail->frames - tail->position : frames;
		for (i = 0; i < count * OUTPUT_CHANNELS; i++)
			output[i] += tail->samples[tail->position * OUTPUT_CHANNELS + i];
		tail->position += count;
		if (tail->position >= tail->frames && fade_trace > 0)
			platform_log("sound trace: fade end: %s silent", tail->name);
	}
}

static HRESULT STDMETHODCALLTYPE stream_flush(IDirectSoundStream *object)
{
	struct sdl_stream *stream = stream_from_interface(object);

	game_lock();
#ifdef HALO_VITA
	/* (its NGS voice stopped at the next granule: ngs_progress) */
	stream->ngs_flushes++;
#endif
	if (fade_next_stop_frames && stream->packet_count && !stream->paused)
	{
		struct voice_mix_parameters parameters;
		unsigned long long fade_from = statistics_now();

		static unsigned long flushes;

		/* (read again every 32 fades: @set HALO_FADE_DEFER in a test run) */
		if (fade_defer < 0 || !(++flushes & 31))
		{
			fade_defer = getenv("HALO_FADE_DEFER") ? atoi(getenv("HALO_FADE_DEFER")) : 1;
			if (fade_defer < 0 || fade_defer > 2)
				fade_defer = 1;
		}
		voice_mix_parameters(stream, &parameters);
		if (fade_defer == 1)
		{
			fade_job_queue(stream, fade_next_stop_frames, fade_next_stop_name, TRUE);
			fade_tail_advance(stream, &parameters, fade_next_stop_frames);
		}
		else if (fade_defer == 2)
		{
			/* both: the job from the stream as it is (its own decoding), the
			stream moved on by fade_tail_advance and by the tail made now (which
			plays), compared */
			static struct sdl_stream advanced;
			struct fade_job *job = fade_job_queue(stream, fade_next_stop_frames, fade_next_stop_name, FALSE);
			struct fade_tail *tail;
			unsigned long index;
			BOOL same = TRUE;

			advanced = *stream;
			fade_tail_advance(&advanced, &parameters, fade_next_stop_frames);
			tail = fade_tail_make(stream, fade_next_stop_frames, &parameters, fade_next_stop_name);
			if (job && tail && (job->expected = malloc(fade_next_stop_frames * OUTPUT_CHANNELS * sizeof(float))))
				memcpy(job->expected, tail->samples, fade_next_stop_frames * OUTPUT_CHANNELS * sizeof(float));
			/* (its slot free again: the job's tail, made first at the next mix, plays this one's samples) */
			if (tail && job && job->expected)
				tail->position = tail->frames;
			if (job && !job->expected)
				fade_compared++, fade_different++;
			for (index = 0; index < stream->packet_count; index++)
			{
				unsigned long ring = (stream->packet_head + index) % MAXIMUM_STREAM_PACKETS;

				if (advanced.packets[ring].finished != stream->packets[ring].finished)
					same = FALSE;
			}
			if (advanced.cursor != stream->cursor)
				same = FALSE;
			if (!same)
				fade_state_different++;
		}
		else
			fade_tail_make(stream, fade_next_stop_frames, &parameters, fade_next_stop_name);
		if (fade_defer >= 0 && fade_defer <= 2)
		{
			fade_flush_us[fade_defer] += statistics_now() - fade_from;
			fade_flushes[fade_defer]++;
		}
	}
	fade_next_stop_frames = 0;
	while (stream->packet_count)
	{
		struct voice_packet *head = &stream->packets[stream->packet_head];

		stream_complete_head(stream, head->finished ? XMEDIAPACKET_STATUS_SUCCESS : XMEDIAPACKET_STATUS_FLUSHED,
			head->finished ? head->packet.dwMaxSize : 0);
	}
	stream->cursor = 0.0;
	pthread_mutex_unlock(&mixer_lock);
	return S_OK;
}

static IDirectSoundStreamVtbl stream_vtable =
{
	stream_add_reference,
	stream_release,
	stream_get_info,
	stream_get_status,
	stream_process,
	stream_discontinuity,
	stream_flush,
};

/* ---------- the DirectSound object */

struct sdl_direct_sound
{
	ULONG reference_count;
};

static struct sdl_direct_sound direct_sound = { 0 };

HRESULT WINAPI DirectSoundCreate(LPGUID device_id, LPDIRECTSOUND *result, LPUNKNOWN outer)
{
	(void)device_id;
	(void)outer;
	audio_start();
	direct_sound.reference_count++;
	*result = (LPDIRECTSOUND)&direct_sound;
	return DS_OK;
}

ULONG WINAPI IDirectSound_Release(LPDIRECTSOUND sound)
{
	(void)sound;
	return direct_sound.reference_count ? --direct_sound.reference_count : 0;
}

VOID WINAPI DirectSoundDoWork(void)
{
	static int enabled = -1;
	static unsigned long calls;
	static unsigned long long last_report;

	if (frame_locked_mixing)
	{
		/* (HALO_FIXED_TICK_FRAMES: a tick's audio over that many frames) */
		int halo_fixed_tick_frames(void);
		static float buffer[(OUTPUT_RATE / 30) * OUTPUT_CHANNELS];

		mix(buffer, OUTPUT_RATE / 30 / halo_fixed_tick_frames());
	}
	streams_complete_finished();
	if (enabled < 0)
	{
		const char *setting = getenv("HALO_RENDER_PROFILE");

		enabled = setting && atoi(setting) != 0;
	}
	/* (every 300 calls, and at most a line a second: a map load calls this
	from its IO waits hundreds of times a second, and the line flooded the
	log, a line every 2 ms after "restart level" on the Vita; the counts run
	on until the line) */
	if (enabled && ++calls >= 300 && (!last_report || statistics_now() - last_report >= 1000000ull))
	{
		unsigned long mixes = statistics_mixes;
		unsigned long long now = statistics_now();
		double elapsed_us = last_report && now > last_report ? (double)(now - last_report) : 0.0;
		unsigned long frames = calls;

		last_report = now;
		platform_log("sound mixer: %.1f%% of a core (%.2f ms/mix, %.1f voices), game waits for the mixer %.2f ms/frame (%lu waits);"
			" device calls: longest gap %.1f ms, %lu over 25 ms",
			elapsed_us > 0.0 ? 100.0 * (double)statistics_mix_us / elapsed_us : 0.0,
			mixes ? (double)statistics_mix_us / 1000.0 / (double)mixes : 0.0,
			mixes ? (double)statistics_voices / (double)mixes : 0.0,
			(double)statistics_wait_us / 1000.0 / (double)frames, statistics_waits,
			(double)statistics_callback_gap_us / 1000.0, statistics_callbacks_late);
#ifdef HALO_VITA
		if (ngs.voices > 0 && vita_ngs_statistics)
		{
			/* (the mix's time above includes NGS's update, mostly its waiting:
			thread-times' "sound mixer" is the thread's own) */
			unsigned long long update_us = 0, updates = 0;

			vita_ngs_statistics(&update_us, &updates);
			platform_log("sound mixer: NGS %s: %.1f of the voices a mix, its update %.2f ms (wall) a mix, %llu updates",
				ngs.on ? "on" : "off", mixes ? (double)ngs.voices_mixed / (double)mixes : 0.0,
				updates ? (double)update_us / 1000.0 / (double)updates : 0.0, updates);
			ngs.voices_mixed = 0;
		}
		if (vita_ngs_thread_run_us)
		{
			/* (the run so far) the mixer thread's own microseconds a mix, by voices */
			char line[512];
			int n = 0, state, bucket;

			for (state = 0; state < 2; state++)
			{
				n += snprintf(line + n, sizeof(line) - n, "%s%s:", state ? " | " : "", state ? "NGS" : "CPU");
				for (bucket = 0; bucket < COST_BUCKETS; bucket++)
					if (cost_mixes[state][bucket])
						n += snprintf(line + n, sizeof(line) - n, " %lu+ %.0f (%llu)", cost_bucket_low[bucket],
							(double)cost_us[state][bucket] / (double)cost_mixes[state][bucket], cost_mixes[state][bucket]);
			}
			platform_log("sound mixer cost (its thread's us a mix by voices playing, mixes): %s", line);
			if (stage_mixes)
				platform_log("sound mixer stages (wall us a mix, the run): voices %.0f, buffers+tails %.0f, NGS update %.0f, "
					"limiter %.0f (%llu mixes)", (double)stage_us[0] / stage_mixes, (double)stage_us[1] / stage_mixes,
					(double)stage_us[2] / stage_mixes, (double)stage_us[3] / stage_mixes, stage_mixes);
			if (callbacks)
				platform_log("sound mixer: device calls (wall us a call, the run): %.0f, SDL_PutAudioStreamData %.0f of it (%llu calls)",
					(double)callback_us / callbacks, (double)put_us / callbacks, callbacks);
			{
				/* (perf/vita-mix-neon) the same, by HALO_MIX_NEON */
				char modes[1024];
				int mode, used = 0;

				for (mode = 0; mode < 3; mode++)
				{
					used += snprintf(modes + used, sizeof(modes) - used, "%s%d:", mode ? " | " : "", mode);
					for (bucket = 0; bucket < COST_BUCKETS; bucket++)
						if (cost_mode_mixes[mode][bucket])
							used += snprintf(modes + used, sizeof(modes) - used, " %lu+ %.0f (%llu)", cost_bucket_low[bucket],
								(double)cost_mode_us[mode][bucket] / (double)cost_mode_mixes[mode][bucket],
								cost_mode_mixes[mode][bucket]);
				}
				platform_log("sound mixer NEON cost (its thread's us a mix by voices playing, mixes, by HALO_MIX_NEON): %s", modes);
				platform_log("sound mixer NEON: voices stage wall us a mix by HALO_MIX_NEON: 0 %.1f (%llu) | 1 %.1f (%llu) | "
					"2 %.1f (%llu); runs %llu, vtbl blocks %llu; compared %llu, different %llu",
					voices_mode_mixes[0] ? (double)voices_mode_us[0] / voices_mode_mixes[0] : 0.0, voices_mode_mixes[0],
					voices_mode_mixes[1] ? (double)voices_mode_us[1] / voices_mode_mixes[1] : 0.0, voices_mode_mixes[1],
					voices_mode_mixes[2] ? (double)voices_mode_us[2] / voices_mode_mixes[2] : 0.0, voices_mode_mixes[2],
					mix_neon_runs, mix_neon_table_blocks, mix_neon_compared, mix_neon_different);
			}
			platform_log("limiter (wall us a mix, the run, by HALO_LIMITER_FAST): 0 %.1f (%llu) | 1 %.1f (%llu) | 2 %.1f (%llu)",
				limiter_mode_mixes[0] ? (double)limiter_mode_us[0] / limiter_mode_mixes[0] : 0.0, limiter_mode_mixes[0],
				limiter_mode_mixes[1] ? (double)limiter_mode_us[1] / limiter_mode_mixes[1] : 0.0, limiter_mode_mixes[1],
				limiter_mode_mixes[2] ? (double)limiter_mode_us[2] / limiter_mode_mixes[2] : 0.0, limiter_mode_mixes[2]);
		}
#endif
		calls = 0;
		statistics_callback_gap_us = 0;
		statistics_callbacks_late = 0;
		statistics_mix_us = statistics_wait_us = 0;
		statistics_mixes = statistics_voices = statistics_waits = 0;
		if (fade_deferred || fade_flushes[0])
		{
			platform_log("fade tails: %lu made on the mixer's thread; compared %lu, different %lu, no slot (=2 only) %lu, "
				"stream state different %lu", fade_deferred, fade_compared, fade_different, fade_no_slot, fade_state_different);
			platform_log("fade tails: the stopping thread's us a fading flush (the run), by HALO_FADE_DEFER: 0 %.0f (%llu) | "
				"1 %.0f (%llu) | 2 %.0f (%llu)", fade_flushes[0] ? (double)fade_flush_us[0] / fade_flushes[0] : 0.0, fade_flushes[0],
				fade_flushes[1] ? (double)fade_flush_us[1] / fade_flushes[1] : 0.0, fade_flushes[1],
				fade_flushes[2] ? (double)fade_flush_us[2] / fade_flushes[2] : 0.0, fade_flushes[2]);
			platform_log("fade tails: device calls over 25 ms late (the run), by HALO_FADE_DEFER: 0 %llu of %llu | 1 %llu of %llu "
				"| 2 %llu of %llu", late_by_fade_mode[0], calls_by_fade_mode[0], late_by_fade_mode[1], calls_by_fade_mode[1],
				late_by_fade_mode[2], calls_by_fade_mode[2]);
		}
		if (limiter_compared)
			platform_log("limiter fast path: %lu mixes compared, %lu at rest, %lu different", limiter_compared, limiter_rested,
				limiter_different);
		if (audio_verify > 0)
			platform_log("audio verify: %lu voice mixes, largest difference from the reference %.3g (%lu samples differ), "
				"cursor %.3g, %lu with packets finished differently", verify_voices, verify_largest_difference,
				verify_samples_different, verify_largest_cursor_difference, verify_state_mismatches);
	}
}

VOID WINAPI DirectSoundUseFullHRTF(void)
{
}

HRESULT WINAPI IDirectSound_GetCaps(LPDIRECTSOUND sound, LPDSCAPS caps)
{
	(void)sound;
	memset(caps, 0, sizeof(*caps));
	caps->dwFree2DBuffers = 64;
	caps->dwFree3DBuffers = 64;
	caps->dwFreeBufferSGEs = 2047;
	caps->dwMemoryAllocated = 0;
	return DS_OK;
}

HRESULT WINAPI IDirectSound_GetSpeakerConfig(LPDIRECTSOUND sound, LPDWORD speaker_config)
{
	(void)sound;
	*speaker_config = DSSPEAKER_STEREO;
	return DS_OK;
}

HRESULT WINAPI IDirectSound_DownloadEffectsImage(LPDIRECTSOUND sound, LPCVOID image, DWORD image_size,
	LPCDSEFFECTIMAGELOC image_location, LPDSEFFECTIMAGEDESC *image_description)
{
	(void)sound;
	(void)image;
	(void)image_size;
	(void)image_location;
	if (image_description)
		*image_description = NULL;
	return DS_OK;
}

HRESULT WINAPI IDirectSound_CommitDeferredSettings(LPDIRECTSOUND sound) { (void)sound; return DS_OK; }
HRESULT WINAPI IDirectSound_SetMixBinHeadroom(LPDIRECTSOUND sound, DWORD mix_bin_mask, DWORD headroom) { (void)sound; (void)mix_bin_mask; (void)headroom; return DS_OK; }
HRESULT WINAPI IDirectSound_SetI3DL2Listener(LPDIRECTSOUND sound, LPCDSI3DL2LISTENER listener_properties, DWORD apply) { (void)sound; (void)listener_properties; (void)apply; return DS_OK; }

HRESULT WINAPI IDirectSound_SetDistanceFactor(LPDIRECTSOUND sound, FLOAT factor, DWORD apply)
{
	(void)sound;
	(void)apply;
	pthread_mutex_lock(&parameter_lock);
	listener.distance_factor = factor > 0.0f ? factor : 1.0f;
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSound_SetRolloffFactor(LPDIRECTSOUND sound, FLOAT factor, DWORD apply)
{
	(void)sound;
	(void)apply;
	pthread_mutex_lock(&parameter_lock);
	listener.rolloff_factor = factor >= 0.0f ? factor : 1.0f;
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSound_SetPosition(LPDIRECTSOUND sound, FLOAT x, FLOAT y, FLOAT z, DWORD apply)
{
	(void)sound;
	(void)apply;
	pthread_mutex_lock(&parameter_lock);
	listener.position[0] = x;
	listener.position[1] = y;
	listener.position[2] = z;
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSound_SetVelocity(LPDIRECTSOUND sound, FLOAT x, FLOAT y, FLOAT z, DWORD apply) { (void)sound; (void)x; (void)y; (void)z; (void)apply; return DS_OK; }

static void normalize3(float *vector)
{
	float length = sqrtf(dot3(vector, vector));

	if (length > 1.0e-6f)
	{
		vector[0] /= length;
		vector[1] /= length;
		vector[2] /= length;
	}
}

HRESULT WINAPI IDirectSound_SetOrientation(LPDIRECTSOUND sound, FLOAT x_front, FLOAT y_front, FLOAT z_front,
	FLOAT x_top, FLOAT y_top, FLOAT z_top, DWORD apply)
{
	(void)sound;
	(void)apply;
	pthread_mutex_lock(&parameter_lock);
	listener.front[0] = x_front;
	listener.front[1] = y_front;
	listener.front[2] = z_front;
	listener.top[0] = x_top;
	listener.top[1] = y_top;
	listener.top[2] = z_top;
	normalize3(listener.front);
	normalize3(listener.top);
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSound_CreateSoundStream(LPDIRECTSOUND sound, LPCDSSTREAMDESC description,
	LPDIRECTSOUNDSTREAM *result, LPUNKNOWN outer)
{
	struct sdl_stream *stream = calloc(1, sizeof(*stream));
	const WAVEFORMATEX *format = description->lpwfxFormat;

	(void)sound;
	(void)outer;
	if (!stream)
		return E_OUTOFMEMORY;
	stream->object.lpVtbl = &stream_vtable;
	stream->reference_count = 1;
	stream->callback = description->lpfnCallback;
	stream->context = description->lpvContext;
	stream->adpcm = format && format->wFormatTag == WAVE_FORMAT_XBOX_ADPCM;
	stream->channels = format && format->nChannels == 2 ? 2 : 1;
	stream->sample_rate = format ? format->nSamplesPerSec : 0;
	stream->frequency = stream->sample_rate;
	stream->volume = 1.0f;
	/* DirectSound's default mix bins: a mono voice to both fronts, a
	stereo voice's channels to the front left and right */
	stream->mix_left = 1.0f;
	stream->mix_right = 1.0f;
	stream->has_3d = (description->dwFlags & DSSTREAMCAPS_CTRL3D) != 0;
	stream->mode = DS3DMODE_NORMAL;
	stream->minimum_distance = DS3D_DEFAULTMINDISTANCE;
	stream->maximum_distance = DS3D_DEFAULTMAXDISTANCE;
	stream->i3dl2_gain = 1.0f;
#ifdef HALO_VITA
	stream->ngs_voice = -1;
#endif
	game_lock();
	stream->next = streams;
	streams = stream;
	stream_list_generation++;
	pthread_mutex_unlock(&mixer_lock);
	*result = &stream->object;
	return DS_OK;
}

/* January-era DirectSound exports the game declares itself
(sound_dsound_xbox.c); the XDK 3911 headers no longer carry them */

void __stdcall DirectSoundStopStream(LPDIRECTSOUNDSTREAM stream)
{
	stream_flush(stream);
}

unsigned long __stdcall DirectSoundGetStreamVoiceStatus(LPDIRECTSOUNDSTREAM stream)
{
	struct sdl_stream *record = stream_from_interface(stream);
	unsigned long active;

	/* (a word the mixer never changes: packets are completed on the
	game's threads) */
	active = __atomic_load_n(&record->packet_count, __ATOMIC_ACQUIRE) != 0;
	return active;
}

#define STREAM_SETTER(body) \
	struct sdl_stream *record = stream_from_interface(stream); \
	pthread_mutex_lock(&parameter_lock); \
	body; \
	pthread_mutex_unlock(&parameter_lock); \
	return DS_OK;

HRESULT WINAPI IDirectSoundStream_SetFrequency(LPDIRECTSOUNDSTREAM stream, DWORD frequency)
{
	STREAM_SETTER(record->frequency = frequency ? frequency : record->sample_rate)
}

HRESULT WINAPI IDirectSoundStream_SetVolume(LPDIRECTSOUNDSTREAM stream, LONG volume)
{
	STREAM_SETTER(record->volume = gain_from_millibels(volume))
}

HRESULT WINAPI IDirectSoundStream_SetMixBins(LPDIRECTSOUNDSTREAM stream, DWORD mix_bin_mask)
{
	STREAM_SETTER(
		record->mix_left = (mix_bin_mask & DSMIXBIN_FRONT_LEFT) ? 1.0f : 0.0f;
		record->mix_right = (mix_bin_mask & DSMIXBIN_FRONT_RIGHT) ? 1.0f : 0.0f)
}

/* volumes come in the order of the set bits of the mask */
HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(LPDIRECTSOUNDSTREAM stream, DWORD mix_bin_mask, const LONG *volumes)
{
	struct sdl_stream *record = stream_from_interface(stream);
	unsigned long bit, index = 0;

	pthread_mutex_lock(&parameter_lock);
	for (bit = 0; bit < 32; bit++)
	{
		if (!(mix_bin_mask & (1UL << bit)))
			continue;
		if ((1UL << bit) == DSMIXBIN_FRONT_LEFT)
			record->mix_left = gain_from_millibels(volumes[index]);
		else if ((1UL << bit) == DSMIXBIN_FRONT_RIGHT)
			record->mix_right = gain_from_millibels(volumes[index]);
		index++;
	}
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSoundStream_SetMode(LPDIRECTSOUNDSTREAM stream, DWORD mode, DWORD apply)
{
	(void)apply;
	STREAM_SETTER(record->mode = mode)
}

HRESULT WINAPI IDirectSoundStream_SetPosition(LPDIRECTSOUNDSTREAM stream, FLOAT x, FLOAT y, FLOAT z, DWORD apply)
{
	(void)apply;
	STREAM_SETTER(record->position[0] = x; record->position[1] = y; record->position[2] = z)
}

HRESULT WINAPI IDirectSoundStream_SetMinDistance(LPDIRECTSOUNDSTREAM stream, FLOAT distance, DWORD apply)
{
	(void)apply;
	STREAM_SETTER(record->minimum_distance = distance)
}

HRESULT WINAPI IDirectSoundStream_SetMaxDistance(LPDIRECTSOUNDSTREAM stream, FLOAT distance, DWORD apply)
{
	(void)apply;
	STREAM_SETTER(record->maximum_distance = distance)
}

HRESULT WINAPI IDirectSoundStream_SetI3DL2Source(LPDIRECTSOUNDSTREAM stream, LPCDSI3DL2BUFFER source, DWORD apply)
{
	LONG direct;

	(void)apply;
	/* the low frequency part of the direct path */
	direct = source->lDirect +
		(LONG)(source->Obstruction.lHFLevel * source->Obstruction.flLFRatio) +
		(LONG)(source->Occlusion.lHFLevel * source->Occlusion.flLFRatio);
	if (direct > 0)
		direct = 0;
	{
		STREAM_SETTER(record->i3dl2_gain = gain_from_millibels(direct))
	}
}

HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM stream, DWORD pause)
{
	STREAM_SETTER(record->paused = pause == DSSTREAMPAUSE_PAUSE)
}

HRESULT WINAPI IDirectSoundStream_SetVelocity(LPDIRECTSOUNDSTREAM stream, FLOAT x, FLOAT y, FLOAT z, DWORD apply) { (void)stream; (void)x; (void)y; (void)z; (void)apply; return DS_OK; }
HRESULT WINAPI IDirectSoundStream_SetConeAngles(LPDIRECTSOUNDSTREAM stream, DWORD inside, DWORD outside, DWORD apply) { (void)stream; (void)inside; (void)outside; (void)apply; return DS_OK; }
HRESULT WINAPI IDirectSoundStream_SetConeOrientation(LPDIRECTSOUNDSTREAM stream, FLOAT x, FLOAT y, FLOAT z, DWORD apply) { (void)stream; (void)x; (void)y; (void)z; (void)apply; return DS_OK; }
HRESULT WINAPI IDirectSoundStream_SetConeOutsideVolume(LPDIRECTSOUNDSTREAM stream, LONG volume, DWORD apply) { (void)stream; (void)volume; (void)apply; return DS_OK; }

/* ---------- buffers

Two kinds: the sound system's silent looping PCM one that keeps the voice
processor busy (never mixed), and the loading screen's four looping Xbox
ADPCM voices of the monk chant (progress_bar_make_stuff_ready, from the
player's default.xbe), mixed: the whole buffer decoded once, resampled to
the output rate at its pitch (SetPitch: 4096ths of an octave from 48 kHz,
as the Xbox's), at its volume (millibels, ramped across a mix), to both
fronts. The loop region is the whole buffer, as the game sets it. */

struct sdl_buffer
{
	ULONG reference_count;
	struct sdl_buffer *next;
	LPVOID data;
	DWORD size;
	BOOL adpcm;
	unsigned long channels;
	DWORD sample_rate;
	/* the decoded mono (first channel) samples, ADPCM buffers only */
	short *samples;
	unsigned long frames;
	/* set by the game (parameter_lock) */
	BOOL playing;
	BOOL looping;
	double step;           /* source frames an output frame */
	float volume;
	/* the mixer's */
	double cursor;
	float current_volume;
};

static struct sdl_buffer *buffers;

/* (mixer_lock held) */
static void mix_buffers(float *output, unsigned long frames)
{
	struct sdl_buffer *buffer;
	int heard = 0;

	for (buffer = buffers; buffer; buffer = buffer->next)
	{
		BOOL playing, looping;
		double step;
		float volume, current, increment;
		unsigned long frame;

		pthread_mutex_lock(&parameter_lock);
		playing = buffer->playing;
		looping = buffer->looping;
		step = buffer->step;
		volume = buffer->volume * master_volume;
		pthread_mutex_unlock(&parameter_lock);
		if (!playing || !buffer->samples || buffer->frames < 2 || step <= 0.0)
			continue;
		heard = 1;
		current = buffer->current_volume;
		increment = (volume - current) / (float)frames;
		for (frame = 0; frame < frames; frame++)
		{
			unsigned long index = (unsigned long)buffer->cursor;
			double fraction = buffer->cursor - (double)index;
			unsigned long next_index = index + 1 < buffer->frames ? index + 1 : (looping ? 0 : index);
			float sample = (float)((buffer->samples[index] + (buffer->samples[next_index] - buffer->samples[index]) * fraction) /
				32768.0);

			current += increment;
			output[frame * OUTPUT_CHANNELS] += sample * current;
			output[frame * OUTPUT_CHANNELS + 1] += sample * current;
			buffer->cursor += step;
			if (buffer->cursor >= (double)buffer->frames)
			{
				if (!looping)
				{
					pthread_mutex_lock(&parameter_lock);
					buffer->playing = FALSE;
					pthread_mutex_unlock(&parameter_lock);
					buffer->cursor = 0.0;
					break;
				}
				buffer->cursor -= (double)buffer->frames * (double)(unsigned long)(buffer->cursor / (double)buffer->frames);
			}
		}
		buffer->current_volume = volume;
	}
	chant.heard = heard;
}

HRESULT WINAPI DirectSoundCreateBuffer(LPCDSBUFFERDESC description, LPDIRECTSOUNDBUFFER *result)
{
	struct sdl_buffer *buffer = calloc(1, sizeof(*buffer));
	const WAVEFORMATEX *format = description ? description->lpwfxFormat : NULL;

	if (!buffer)
		return E_OUTOFMEMORY;
	buffer->reference_count = 1;
	buffer->adpcm = format && format->wFormatTag == WAVE_FORMAT_XBOX_ADPCM;
	buffer->channels = format && format->nChannels == 2 ? 2 : 1;
	buffer->sample_rate = format ? format->nSamplesPerSec : 0;
	buffer->step = (double)buffer->sample_rate / OUTPUT_RATE;
	buffer->volume = 1.0f;
	game_lock();
	buffer->next = buffers;
	buffers = buffer;
	pthread_mutex_unlock(&mixer_lock);
	*result = (LPDIRECTSOUNDBUFFER)buffer;
	return DS_OK;
}

HRESULT WINAPI IDirectSound_CreateSoundBuffer(LPDIRECTSOUND sound, LPCDSBUFFERDESC description,
	LPDIRECTSOUNDBUFFER *result, LPUNKNOWN outer)
{
	(void)sound;
	(void)outer;
	return DirectSoundCreateBuffer(description, result);
}

ULONG WINAPI IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER buffer)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;
	ULONG count = --record->reference_count;

	if (!count)
	{
		struct sdl_buffer **link;

		game_lock();
		for (link = &buffers; *link; link = &(*link)->next)
		{
			if (*link == record)
			{
				*link = record->next;
				break;
			}
		}
		pthread_mutex_unlock(&mixer_lock);
		free(record->samples);
		free(record);
	}
	return count;
}

HRESULT WINAPI IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER buffer, LPVOID data, DWORD size)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;
	short *samples = NULL;
	unsigned long frames = 0;

	if (record->adpcm && data)
	{
		/* decoded here, on the game's thread, once: the chant is 511
		blocks (32704 samples) */
		unsigned long blocks = size / (XBOX_ADPCM_BLOCK_BYTES * record->channels);
		short *decoded = blocks ? malloc(blocks * XBOX_ADPCM_BLOCK_SAMPLES * record->channels * sizeof(short)) : NULL;

		if (decoded)
		{
			unsigned long frame;

			decode_adpcm_blocks(data, record->channels, decoded, 0, blocks);
			frames = blocks * XBOX_ADPCM_BLOCK_SAMPLES;
			/* (the first channel alone: both fronts play it) */
			for (frame = 0; record->channels > 1 && frame < frames; frame++)
				decoded[frame] = decoded[frame * record->channels];
			samples = decoded;
		}
	}
	game_lock();
	free(record->samples);
	record->samples = samples;
	record->frames = frames;
	record->cursor = 0.0;
	record->data = data;
	record->size = size;
	pthread_mutex_unlock(&mixer_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER buffer, DWORD reserved1, DWORD reserved2, DWORD flags)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;

	(void)reserved1;
	(void)reserved2;
	pthread_mutex_lock(&parameter_lock);
	record->looping = (flags & DSBPLAY_LOOPING) != 0;
	record->playing = TRUE;
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSoundBuffer_Stop(LPDIRECTSOUNDBUFFER buffer)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;

	pthread_mutex_lock(&parameter_lock);
	record->playing = FALSE;
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER buffer, DWORD play_cursor)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;

	game_lock();
	/* (a byte offset: whole ADPCM blocks of 64 samples) */
	record->cursor = record->adpcm ?
		(double)(play_cursor / (XBOX_ADPCM_BLOCK_BYTES * record->channels) * XBOX_ADPCM_BLOCK_SAMPLES) : 0.0;
	if (record->cursor >= (double)record->frames)
		record->cursor = 0.0;
	pthread_mutex_unlock(&mixer_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER buffer, DWORD loop_start, DWORD loop_length) { (void)buffer; (void)loop_start; (void)loop_length; return DS_OK; }

HRESULT WINAPI IDirectSoundBuffer_SetPitch(LPDIRECTSOUNDBUFFER buffer, LONG pitch)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;
	double frequency = 48000.0 * pow(2.0, (double)pitch / 4096.0);

	pthread_mutex_lock(&parameter_lock);
	record->step = frequency / OUTPUT_RATE;
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

HRESULT WINAPI IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER buffer, LONG volume)
{
	struct sdl_buffer *record = (struct sdl_buffer *)buffer;

	pthread_mutex_lock(&parameter_lock);
	record->volume = gain_from_millibels(volume);
	pthread_mutex_unlock(&parameter_lock);
	return DS_OK;
}

/* ---------- (perf/vita-audio-hw) HALO_VITA_NGS_BENCH: this mixer's cost

voices made-up Xbox ADPCM streams (mono, 22050 Hz, 3D, each its own pitch,
position and distance, as a fight's), mixed mixes times frames frames by
mix() exactly as the device's thread would, before any game stream exists
(vita_ngs.c, at the start, compares the Vita's NGS on the same load). The
wall and the thread's own run time (thread_us) of the mixes, and the
output's sum of magnitudes, so a silent mix shows */
static int bench_pcm_voices;

/* (bench) the decoder alone: blocks of the bench's ADPCM decoded `passes` times, wall us a block */
double dsound_sdl_bench_decode(int passes)
{
	static unsigned char adpcm[XBOX_ADPCM_BLOCK_BYTES * 256];
	static short samples[XBOX_ADPCM_BLOCK_SAMPLES * 256];
	unsigned long long from;
	unsigned long index;
	int pass;
	uint32_t seed = 12345;

	ima_build_tables();
	for (index = 0; index < sizeof(adpcm); index++)
	{
		seed = seed * 1103515245u + 12345u;
		adpcm[index] = (unsigned char)(seed >> 16);
		if (index % XBOX_ADPCM_BLOCK_BYTES == 2)
			adpcm[index] = (unsigned char)((seed >> 16) % 60);
		if (index % XBOX_ADPCM_BLOCK_BYTES == 3)
			adpcm[index] = 0;
	}
	from = statistics_now();
	for (pass = 0; pass < passes; pass++)
		decode_adpcm_blocks(adpcm, 1, samples, 0, 256);
	return (double)(statistics_now() - from) / ((double)passes * 256.0);
}

/* (bench) the same voices as 16-bit PCM instead of Xbox ADPCM (no decoding) */
void dsound_sdl_bench_pcm(int pcm)
{
	bench_pcm_voices = pcm;
}

void dsound_sdl_bench(int voices, int mixes, unsigned long frames, unsigned long long (*thread_us)(void),
	double *wall_ms, double *cpu_ms, double *magnitude)
{
	enum { BENCH_VOICES = 64 };
	static unsigned char adpcm[96 * 1024];
	static float buffer[MIX_CHUNK_FRAMES * OUTPUT_CHANNELS];
	LPDIRECTSOUNDSTREAM bench[BENCH_VOICES];
	unsigned long long wall, cpu;
	unsigned long index;
	int voice, pass;
	double sum = 0.0;

	ima_build_tables();
	if (voices > BENCH_VOICES)
		voices = BENCH_VOICES;
	if (frames > MIX_CHUNK_FRAMES)
		frames = MIX_CHUNK_FRAMES;
	{
		/* (blocks of an ADPCM whose header is a valid predictor/index and
		whose nibbles wander: what the decoder does is the same whatever
		they are) */
		uint32_t seed = 12345;

		for (index = 0; index < sizeof(adpcm); index++)
		{
			seed = seed * 1103515245u + 12345u;
			adpcm[index] = (unsigned char)(seed >> 16);
			if (index % XBOX_ADPCM_BLOCK_BYTES == 2)
				adpcm[index] = (unsigned char)((seed >> 16) % 60);
			if (index % XBOX_ADPCM_BLOCK_BYTES == 3)
				adpcm[index] = 0;
		}
	}
	for (voice = 0; voice < voices; voice++)
	{
		DSSTREAMDESC description;
		WAVEFORMATEX format;
		XMEDIAPACKET packet;

		memset(&description, 0, sizeof(description));
		memset(&format, 0, sizeof(format));
		format.wFormatTag = bench_pcm_voices ? WAVE_FORMAT_PCM : WAVE_FORMAT_XBOX_ADPCM;
		format.nChannels = 1;
		format.nSamplesPerSec = 22050;
		description.dwFlags = DSSTREAMCAPS_CTRL3D;
		description.lpwfxFormat = &format;
		bench[voice] = NULL;
		if (IDirectSound_CreateSoundStream(NULL, &description, &bench[voice], NULL) != DS_OK)
			continue;
		IDirectSoundStream_SetFrequency(bench[voice], 22050 + voice * 397 % 4000 - 2000);
		IDirectSoundStream_SetVolume(bench[voice], -(LONG)(voice * 37 % 1200));
		IDirectSoundStream_SetMinDistance(bench[voice], 1.0f, 0);
		IDirectSoundStream_SetMaxDistance(bench[voice], 40.0f, 0);
		IDirectSoundStream_SetPosition(bench[voice], (float)(voice % 7) - 3.0f, 0.5f, (float)(voice % 5) + 1.0f, 0);
		memset(&packet, 0, sizeof(packet));
		packet.pvBuffer = adpcm;
		packet.dwMaxSize = sizeof(adpcm) / XBOX_ADPCM_BLOCK_BYTES * XBOX_ADPCM_BLOCK_BYTES;
		stream_process(&((struct sdl_stream *)bench[voice])->object, &packet, NULL);
	}
	wall = statistics_now();
	cpu = thread_us ? thread_us() : 0;
	for (pass = 0; pass < mixes; pass++)
	{
		mix(buffer, frames);
		if (pass == mixes / 2)
			for (index = 0; index < frames * OUTPUT_CHANNELS; index++)
				sum += fabsf(buffer[index]);
	}
	*wall_ms = (double)(statistics_now() - wall) / 1000.0;
	*cpu_ms = thread_us ? (double)(thread_us() - cpu) / 1000.0 : 0.0;
	*magnitude = sum;
	for (voice = 0; voice < voices; voice++)
		if (bench[voice])
			stream_release(&((struct sdl_stream *)bench[voice])->object);
	/* (the limiter's state back to a fresh one for the game) */
	memset(&output_limiter, 0, sizeof(output_limiter));
	statistics_mix_us = 0;
	statistics_mixes = statistics_voices = 0;
}

#ifdef HALO_VITA
/* ---------- (perf/vita-audio-hw) HALO_VITA_NGS_AB=1: the same sound through
both, at the start

Six made-up streams, as the game's (16-bit PCM packets of 4096 frames, four
queued at most, completed as they play out): a 440 Hz tone at 22 kHz in the
middle, a 1 kHz one at 22 kHz going round the listener in 3D, a 44 kHz
stereo one (220 Hz left, 3 kHz right), a 7 kHz one at 22 kHz whose pitch
sweeps 0.8 to 1.25, a 44 kHz chirp 100 Hz to 15 kHz, a 2 kHz one at 22 kHz
fading in and out. Three seconds of them mixed here (HALO_VITA_NGS off),
then again by NGS from the same start; halo.log says how alike the two are
(the lag that matches them best, the level of NGS's against this mixer's,
the difference's level under the signal), and both are written to
<directory>/ngs-ab-cpu.f32 and ngs-ab-ngs.f32 (32-bit float stereo 48 kHz:
sox -t f32 -r 48000 -c 2). The ADPCM decoding is the same code either way,
so PCM shows what differs: the resampling, the gains, the sum. */

#define AB_STREAMS 6
#define AB_PACKET_FRAMES 4096
#define AB_GRANULES (3 * OUTPUT_RATE / NGS_GRANULE)

struct ab_stream
{
	LPDIRECTSOUNDSTREAM stream;
	DWORD rate;
	int channels;
	double phase[2];
	unsigned long frames_made;
	short *buffers[4];
	DWORD status[4];
	int next;
};

static double ab_tone(int index, int channel, double t)
{
	switch (index)
	{
	case 0: return 440.0;
	case 1: return 1000.0;
	case 2: return channel ? 3000.0 : 220.0;
	case 3: return 7000.0;
	case 4: return 100.0 * pow(150.0, t / 3.0);
	default: return 2000.0;
	}
}

/* a packet's worth of samples made and queued wherever a buffer is free */
static void ab_fill(struct ab_stream *ab, int index)
{
	int tries;

	for (tries = 0; tries < 4; tries++)
	{
		int slot = ab->next;
		XMEDIAPACKET packet;
		unsigned long frame;

		if (ab->status[slot] == XMEDIAPACKET_STATUS_PENDING)
			return;
		for (frame = 0; frame < AB_PACKET_FRAMES; frame++)
		{
			double t = (double)(ab->frames_made + frame) / (double)ab->rate;
			int channel;

			for (channel = 0; channel < ab->channels; channel++)
			{
				ab->phase[channel] += 2.0 * 3.14159265358979 * ab_tone(index, channel, t) / (double)ab->rate;
				ab->buffers[slot][frame * ab->channels + channel] = (short)(sin(ab->phase[channel]) * 0.15 * 32767.0);
			}
		}
		ab->frames_made += AB_PACKET_FRAMES;
		memset(&packet, 0, sizeof(packet));
		packet.pvBuffer = ab->buffers[slot];
		packet.dwMaxSize = AB_PACKET_FRAMES * ab->channels * sizeof(short);
		packet.pdwStatus = &ab->status[slot];
		stream_process(&((struct sdl_stream *)ab->stream)->object, &packet, NULL);
		ab->next = (slot + 1) % 4;
	}
}

static void ab_render(float *out, int use_ngs)
{
	static const DWORD rates[AB_STREAMS] = { 22050, 22050, 44100, 22050, 44100, 22050 };
	struct ab_stream ab[AB_STREAMS];
	int index, granule, slot;

	memset(ab, 0, sizeof(ab));
	memset(&output_limiter, 0, sizeof(output_limiter));
	IDirectSound_SetPosition(NULL, 0.0f, 0.0f, 0.0f, 0);
	IDirectSound_SetOrientation(NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0);
	for (index = 0; index < AB_STREAMS; index++)
	{
		DSSTREAMDESC description;
		WAVEFORMATEX format;

		memset(&description, 0, sizeof(description));
		memset(&format, 0, sizeof(format));
		format.wFormatTag = WAVE_FORMAT_PCM;
		format.nChannels = index == 2 ? 2 : 1;
		format.nSamplesPerSec = rates[index];
		description.dwFlags = index == 1 ? DSSTREAMCAPS_CTRL3D : 0;
		description.lpwfxFormat = &format;
		ab[index].rate = rates[index];
		ab[index].channels = format.nChannels;
		for (slot = 0; slot < 4; slot++)
		{
			ab[index].buffers[slot] = malloc(AB_PACKET_FRAMES * 2 * sizeof(short));
			ab[index].status[slot] = XMEDIAPACKET_STATUS_SUCCESS;
		}
		IDirectSound_CreateSoundStream(NULL, &description, &ab[index].stream, NULL);
		if (index == 1)
		{
			IDirectSoundStream_SetMinDistance(ab[index].stream, 1.0f, 0);
			IDirectSoundStream_SetMaxDistance(ab[index].stream, 40.0f, 0);
		}
		ab_fill(&ab[index], index);
	}
	ngs.forced = use_ngs;
	for (granule = 0; granule < AB_GRANULES; granule++)
	{
		double t = (double)granule * NGS_GRANULE / OUTPUT_RATE;
		double angle = t * 2.0 * 3.14159265358979 / 3.0;

		/* (the game's updates, a granule at a time) */
		IDirectSoundStream_SetPosition(ab[1].stream, (float)(4.0 * sin(angle)), 0.0f, (float)(4.0 * cos(angle)), 0);
		IDirectSoundStream_SetFrequency(ab[3].stream, (DWORD)(22050.0 * (0.8 + 0.45 * t / 3.0)));
		IDirectSoundStream_SetVolume(ab[5].stream, (LONG)(-3000.0 * (0.5 + 0.5 * cos(angle * 2.0))));
		mix(out + (size_t)granule * NGS_GRANULE * OUTPUT_CHANNELS, NGS_GRANULE);
		streams_complete_finished();
		for (index = 0; index < AB_STREAMS; index++)
			ab_fill(&ab[index], index);
	}
	for (index = 0; index < AB_STREAMS; index++)
	{
		stream_release(&((struct sdl_stream *)ab[index].stream)->object);
	}
	/* (the voices' samples NGS may hold go with the next mix's graveyard) */
	pthread_mutex_lock(&mixer_lock);
	ngs_graveyard_free(ngs.serial + 1);
	pthread_mutex_unlock(&mixer_lock);
	for (index = 0; index < AB_STREAMS; index++)
		for (slot = 0; slot < 4; slot++)
			free(ab[index].buffers[slot]);
	ngs.forced = -1;
	ngs.on = 0;
	ngs.checked = 0;
	memset(&output_limiter, 0, sizeof(output_limiter));
}

static void ab_write(const char *directory, const char *name, const float *samples, size_t count)
{
	char path[256];
	FILE *file;

	snprintf(path, sizeof(path), "%s/%s", directory, name);
	file = fopen(path, "wb");
	if (!file)
	{
		platform_log("ngs a/b: cannot write %s", path);
		return;
	}
	fwrite(samples, sizeof(float), count, file);
	fclose(file);
	platform_log("ngs a/b: %s written (%lu frames)", path, (unsigned long)(count / OUTPUT_CHANNELS));
}

void dsound_sdl_ngs_ab(const char *directory)
{
	size_t count = (size_t)AB_GRANULES * NGS_GRANULE * OUTPUT_CHANNELS, index;
	float *cpu = malloc(count * sizeof(float)), *ngs_out = malloc(count * sizeof(float));
	int lag, best_lag = 0, skip = OUTPUT_RATE / 10;
	double best = -1.0e30, signal = 0.0, error = 0.0, level = 0.0;

	if (!cpu || !ngs_out)
	{
		free(cpu);
		free(ngs_out);
		return;
	}
	ima_build_tables();
	if (!ngs.voices)
	{
		ngs.voices = vita_ngs_open ? vita_ngs_open(NGS_MAXIMUM_VOICES) : 0;
		if (ngs.voices <= 0)
			ngs.voices = -1;
	}
	ab_render(cpu, 0);
	ab_render(ngs_out, 1);
	if (ngs.voices <= 0)
	{
		platform_log("ngs a/b: NGS did not open: nothing to compare");
		free(cpu);
		free(ngs_out);
		return;
	}
	/* the lag (in frames) at which NGS's matches best, past the first tenth of a second */
	for (lag = -64; lag <= 64; lag++)
	{
		double sum = 0.0;
		size_t frame;

		for (frame = (size_t)skip; frame + 64 < count / OUTPUT_CHANNELS; frame += 3)
		{
			size_t other = (size_t)((long)frame + lag);

			sum += (double)cpu[frame * 2] * ngs_out[other * 2] + (double)cpu[frame * 2 + 1] * ngs_out[other * 2 + 1];
		}
		if (sum > best)
			best = sum, best_lag = lag;
	}
	for (index = (size_t)skip * 2; index + 128 * 2 < count; index++)
	{
		double a = cpu[index], b = ngs_out[(size_t)((long)index + best_lag * 2)];

		signal += a * a;
		level += b * b;
		error += (a - b) * (a - b);
	}
	platform_log("ngs a/b: 3 s of 6 voices: NGS's matches best %d frames %s, its level %+.2f dB against this mixer's, "
		"the difference %.1f dB under the signal", best_lag < 0 ? -best_lag : best_lag, best_lag < 0 ? "early" : "late",
		10.0 * log10(level / (signal > 0.0 ? signal : 1.0)), 10.0 * log10(signal / (error > 0.0 ? error : 1.0e-30)));
	ab_write(directory, "ngs-ab-cpu.f32", cpu, count);
	ab_write(directory, "ngs-ab-ngs.f32", ngs_out, count);
	free(cpu);
	free(ngs_out);
}
#endif
