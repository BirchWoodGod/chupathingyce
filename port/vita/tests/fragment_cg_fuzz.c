/*
FRAGMENT_CG_FUZZ.C

Random combiner states through the Vita's fragment program generator
(port/vita/platform/nv2a_psh_cg.c), each program's Cg written as
<hash>.fp.cg (the hash the Vita keys its programs by: vita_shader_cache.c),
for the device's compiler to try: copied to Vita3K's memory card and given
to the Vita build with HALO_SHADER_PRECOMPILE (vita_gxm.c), which logs each
one that does not compile.

  fragment_cg_fuzz <directory> <count> <seed> [clamps 0|1]

The states are the kinds the game's shaders use: one to eight general
combiner stages whose inputs name any register with any mapping, their
outputs any register with any output mapping, dot products, the mux; the
final combiner's inputs, including its sum and product; 2D texture stages
(project or plain), fog, the alpha test.
*/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../platform/nv2a_psh_cg.c"

/* (port_config.c's: the debug dump settings, off) */
const char *config_string(const char *name)
{
	(void)name;
	return "";
}

int config_boolean(const char *name)
{
	(void)name;
	return 0;
}

static uint64_t seed_state;

static uint32_t next(void)
{
	seed_state = seed_state * 6364136223846793005ULL + 1442695040888963407ULL;
	return (uint32_t)(seed_state >> 33);
}

static unsigned pick(unsigned n)
{
	return next() % n;
}

/* a combiner input: a register, its alpha bit sometimes, a mapping */
static unsigned input_byte_ef(void);

static unsigned input_byte(int final)
{
	static const unsigned registers[] = { 0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13 };
	static const unsigned final_registers[] = { 0, 1, 2, 3, 4, 5, 8, 9, 10, 11, 12, 13, 14, 15 };
	unsigned reg = final ? final_registers[pick(14)] : registers[pick(12)];
	unsigned alpha = pick(5) == 0 ? 0x10 : 0;
	unsigned mapping = final ? (pick(3) == 0 ? 0x20 : 0) : pick(8) * 0x20;

	/* (inputs of zero are common: unused) */
	if (pick(4) == 0)
		return final ? (pick(2) ? 0x20 : 0) : pick(8) * 0x20;
	return reg | alpha | mapping;
}

/* (E and F: not the final combiner's own sum or product) */
static unsigned input_byte_ef(void)
{
	unsigned value;

	do
		value = input_byte(1);
	while ((value & 0x0f) >= 14);
	return value;
}

static unsigned destination(void)
{
	static const unsigned registers[] = { 0, 0, 0, 4, 5, 8, 9, 10, 11, 12, 12, 13, 13 };

	return registers[pick(13)];
}

static unsigned output_word(int alpha)
{
	static const unsigned mappings[] = { 0, 0, 0, 0x08, 0x10, 0x18, 0x20, 0x30 };
	unsigned flags = mappings[pick(8)];

	if (!alpha)
	{
		flags |= pick(6) == 0 ? 0x02 : 0;
		flags |= pick(6) == 0 ? 0x01 : 0;
		flags |= pick(10) == 0 ? 0x80 : 0;
		flags |= pick(10) == 0 ? 0x40 : 0;
	}
	flags |= pick(8) == 0 ? 0x04 : 0;
	return flags << 12 | destination() << 8 | destination() << 4 | destination();
}

int main(int argc, char **argv)
{
	int count, index, clamps;
	char path[512];

	if (argc < 4)
		return 2;
	count = atoi(argv[2]);
	seed_state = strtoull(argv[3], NULL, 0);
	clamps = argc > 4 ? atoi(argv[4]) : 1;
	setenv("HALO_FRAG_RANGE_CLAMPS", clamps ? "1" : "0", 1);
	for (index = 0; index < count; index++)
	{
		struct nv2a_pixel_shader_key key;
		unsigned stages = 1 + pick(8), stage;
		char *source;
		uint64_t hash;
		FILE *file;

		memset(&key, 0, sizeof(key));
		key.combiner_state[D3DRS_PSCOMBINERCOUNT] = stages | (pick(4) == 0 ? 0x100 : 0) |
			(pick(3) == 0 ? 0x1000 : 0) | (pick(3) == 0 ? 0x10000 : 0);
		for (stage = 0; stage < stages; stage++)
		{
			key.combiner_state[D3DRS_PSRGBINPUTS0 + stage] = input_byte(0) << 24 | input_byte(0) << 16 |
				input_byte(0) << 8 | input_byte(0);
			key.combiner_state[D3DRS_PSALPHAINPUTS0 + stage] = input_byte(0) << 24 | input_byte(0) << 16 |
				input_byte(0) << 8 | input_byte(0);
			key.combiner_state[D3DRS_PSRGBOUTPUTS0 + stage] = output_word(0);
			key.combiner_state[D3DRS_PSALPHAOUTPUTS0 + stage] = output_word(1);
		}
		if (pick(5))
		{
			key.combiner_state[D3DRS_PSFINALCOMBINERINPUTSABCD] = input_byte(1) << 24 | input_byte(1) << 16 |
				input_byte(1) << 8 | input_byte(1);
			key.combiner_state[D3DRS_PSFINALCOMBINERINPUTSEFG] = input_byte_ef() << 24 | input_byte_ef() << 16 |
				input_byte(1) << 8 | (pick(4) ? 0x80 : 0) | pick(2);
		}
		/* textures: mostly 2D; sometimes a cube map, a volume, a clip
		plane, bump environment maps and dot products on the later stages */
		for (stage = 0; stage < 4; stage++)
		{
			static const unsigned first_modes[] = { 0, 1, 1, 1, 2, 3, 4, 5 };
			static const unsigned later_modes[] = { 0, 1, 1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e,
				0x0f, 0x10, 0x11, 0x12 };
			unsigned mode = stage == 0 ? first_modes[pick(8)] : later_modes[pick(21)];

			if (!pick(3))
				continue;
			key.texture_modes |= mode << (5 * stage);
			key.sampler_type[stage] = mode == 3 || mode == 0x0c || mode == 0x0e || mode == 0x12 ? _xgpu_sampler_cube :
				mode == 0x0d || (mode == 2 && pick(3) == 0) ? _xgpu_sampler_3d : _xgpu_sampler_2d;
			if (key.sampler_type[stage] == _xgpu_sampler_3d && pick(2))
			{
				key.volume_slices_log2[stage] = (unsigned char)(1 + pick(4));
				key.volume_width_log2[stage] = (unsigned char)(3 + pick(5));
			}
			key.color_sign[stage] = pick(6) == 0 ? (unsigned char)pick(16) : 0;
			key.alpha_kill[stage] = pick(10) == 0;
		}
		if (stages > 1 || pick(2))
			key.combiner_state[D3DRS_PSINPUTTEXTURE] = pick(4) == 0 ? (pick(2) << 16 | pick(3) << 20) : 0;
		key.raw_coordinates = (unsigned char)(pick(2) ? pick(16) : 0);
		key.projective_coordinates = (unsigned char)(pick(4) == 0 ? pick(16) & ~key.raw_coordinates : 0);
		key.wrapped_coordinates = (unsigned char)(pick(6) == 0 ? key.raw_coordinates & pick(16) : 0);
		key.border_mask = (unsigned char)(pick(8) == 0 ? pick(16) : 0);
		key.blend_fold = (unsigned char)(pick(6) == 0);
		key.fog_enable = (unsigned char)pick(2);
		key.fog_table_mode = (unsigned char)pick(4);
		key.alpha_test_function = pick(3) == 0 ? 1 + pick(8) : 0;
		key.alpha_test_neutral = (unsigned char)(key.alpha_test_function ? pick(3) : 0);
		source = nv2a_pixel_shader_to_cg(&key);
		if (!source)
			continue;
		hash = 14695981039346656037ULL ^ 1;
		{
			const char *at;

			for (at = source; *at; at++)
				hash = (hash ^ (unsigned char)*at) * 1099511628211ULL;
		}
		snprintf(path, sizeof(path), "%s/%016llx.fp.cg", argv[1], (unsigned long long)hash);
		file = fopen(path, "w");
		if (file)
		{
			fputs(source, file);
			fclose(file);
		}
		free(source);
	}
	return 0;
}
