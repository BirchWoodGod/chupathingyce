/*
H2_MATERIALS_RENDER.C

(port) The renderer's side of Halo 2's materials (h2_materials.h): the
quality tier, a shader's extension, and the register combiner programs of
Halo 2's own lightmap passes (H2EK tags\shaders\shader_passes\lightmap\
lightmap_tex_detail.shader_pass, its per-pixel implementation) written for
this engine's environment passes (rasterizer_xbox_environment.c calls
them). They are NV2A combiner programs as the engine's own are, so the
desktop's GLSL and the Vita's translation (nv2a_psh.c, nv2a_psh_cg.c) run
them as they run Halo CE's.

The lightmap pass (its textures: t0 the bump map, t2 the lightmap, t3 the
normalization cube of the incident direction in tangent space; v0.a the
incident direction's squared length, written as Halo 2's accuracy a):

    c' = c + c * a(N.L - Lz)        (Halo 2: R0 = T3 + T3*SIGNED(D1a))

The specular lightmap pass (t0 the bump map, t1 the lightmap, t2 the eye
vector's cube, t3 the incident direction's), added over the diffuse pass
times its alpha (the specular mask):

    R = 2(N.L)(N.E) - L.E
    s = 8 * c * specular colour * R^8 (dull R^4, shiny 2R^8 - 1) * brightness
    (4 * c here: this engine's lightmaps are twice Halo 2's)

Costs (each pixel of a Halo 2 surface, the desktop's tier): the lightmap
pass 4 combiner stages instead of 2, one more texture read (the bump map);
the specular pass a fifth full-screen-ish pass of 7 stages, 4 reads.
*/

/* ---------- headers */

#include "cseries.h"
#include "h2_materials.h"
#include "rasterizer/xbox/rasterizer_xbox_pixel_shader.h"
#include <stdlib.h>
#include <string.h>

const char *config_string(const char *name);
void platform_log(char const *format, ...);

/* ---------- constants */

/* combiner inputs: a register and a mapping */
enum
{
	IN_ZERO = 0x00,
	IN_C0 = 0x01,
	IN_V0 = 0x04,
	IN_T0 = 0x08,
	IN_T1 = 0x09,
	IN_T2 = 0x0A,
	IN_T3 = 0x0B,
	IN_R0 = 0x0C,
	IN_R1 = 0x0D,
	IN_ALPHA = 0x10,
	MAP_UNSIGNED = 0x00,
	MAP_INVERT = 0x20,
	MAP_EXPAND = 0x40,
	MAP_HALF_BIAS_NEGATE = 0xA0,
	MAP_SIGNED = 0xC0,
	MAP_SIGNED_NEGATE = 0xE0,
	IN_ONE = IN_ZERO | MAP_INVERT,
	IN_MINUS_ONE = IN_ZERO | MAP_EXPAND,
	IN_HALF = IN_ZERO | MAP_HALF_BIAS_NEGATE,
};

/* combiner outputs */
enum
{
	OUT_AB_DOT = 0x2000,
	OUT_CD_DOT = 0x1000,
	OUT_SCALE_2 = 0x10000,
	OUT_SCALE_4 = 0x20000,
};

#define INPUTS(a, b, c, d) (((unsigned long)(a) << 24) | ((unsigned long)(b) << 16) | ((unsigned long)(c) << 8) | (unsigned long)(d))
#define OUT_AB(r) ((unsigned long)(r) << 4)
#define OUT_CD(r) ((unsigned long)(r))
#define OUT_SUM(r) ((unsigned long)(r) << 8)

/* Halo 2's $lightmap_specular_brightness (an extern of its passes, not in
any tag the H2EK has): chosen against MCC's Zanzibar (HALO_H2_SPECULAR) */
#define H2_SPECULAR_BRIGHTNESS 0.12f

/* ---------- private code */

static unsigned long grey_pixel32(float value)
{
	long v = (long)(value * 255.0f + 0.5f);

	if (v < 0)
		v = 0;
	if (v > 255)
		v = 255;
	return ((unsigned long)v << 16) | ((unsigned long)v << 8) | (unsigned long)v | ((unsigned long)v << 24);
}

/* ---------- public code */

enum h2_materials_tier h2_materials_tier(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen;
	static int tier = -1;

	if (tier < 0 || settings_seen != halo_settings_generation)
	{
		char const *setting = getenv("HALO_H2_MATERIALS");

		settings_seen = halo_settings_generation;
		if (!setting || !*setting)
			setting = config_string("graphics.h2_materials");
		if (setting && !strcmp(setting, "full"))
			tier = _h2_materials_full;
		else if (setting && !strcmp(setting, "cheap"))
			tier = _h2_materials_cheap;
		else
		{
#ifdef HALO_VITA
			tier = _h2_materials_cheap;
#else
			tier = _h2_materials_full;
#endif
		}
	}
	return (enum h2_materials_tier)tier;
}

struct h2_material_extension const *h2_material_extension_get(
	void const *shader_environment)
{
	struct h2_material_extension const *extension;

	if (!shader_environment)
		return NULL;
	extension = (struct h2_material_extension const *)
		((unsigned char const *)shader_environment + H2_MATERIAL_EXTENSION_OFFSET);
	if (extension->magic != H2_MATERIAL_MAGIC || extension->version != H2_MATERIAL_VERSION)
		return NULL;
	/* (a test: HALO_H2_MATERIALS_TRACE logs the first shader found with one -
	never on a Halo CE map) */
	{
		static int trace = -1;

		if (trace < 0)
			trace = getenv("HALO_H2_MATERIALS_TRACE") != NULL;
		if (trace == 1)
		{
			platform_log("h2 materials: a shader with the extension drawn (flags %04x)", extension->flags);
			trace = 2;
		}
	}
	return extension;
}

/* the lightmap pass's program (lightmap present, no self-illumination) for a
shader with the extension: TRUE written to pixel_shader; material_color its
colour (the final combiner's constant 0) */
boolean h2_material_lightmap_program(
	struct h2_material_extension const *extension,
	void *pixel_shader,
	unsigned long material_color,
	boolean alpha_tested)
{
	struct pixel_shader_definition *ps = (struct pixel_shader_definition *)pixel_shader;

	if (!extension)
		return FALSE;
	memset(ps, 0, sizeof(*ps));
	if (h2_materials_tier() == _h2_materials_cheap || !(extension->flags & _h2_material_relative_bump_bit))
	{
		/* (the lightmap as it is: no bump, the incident direction unused; an
		alpha tested shader's bump map read for its alpha, the test's, as
		this engine's own pass reads it) */
		ps->texture_modes = alpha_tested ? 0x00000401 : 0x00000400;
		ps->combiner_count = 1;
		ps->final_combiner_inputs_abcd = INPUTS(IN_T2, IN_C0, IN_ZERO, IN_ZERO);
		ps->final_combiner_inputs_efg = INPUTS(IN_ZERO, IN_ZERO, alpha_tested ? IN_T0 | IN_ALPHA : IN_ONE, IN_ZERO);
		ps->final_combiner_constant_0 = material_color;
		return TRUE;
	}
	ps->texture_modes = 0x00018401;
	ps->combiner_count = 4;
	/* r1 = N.L; r0.a = Lz */
	ps->rgb_inputs[0] = INPUTS(IN_T0 | MAP_EXPAND, IN_T3 | MAP_EXPAND, IN_ZERO, IN_ZERO);
	ps->rgb_outputs[0] = OUT_AB_DOT | OUT_AB(IN_R1);
	ps->alpha_inputs[0] = INPUTS(IN_T3 | MAP_EXPAND, IN_ONE, IN_ZERO, IN_ZERO);
	ps->alpha_outputs[0] = OUT_AB(IN_R0);
	/* r1.a = N.L - Lz */
	ps->alpha_inputs[1] = INPUTS(IN_R1 | MAP_SIGNED, IN_ONE, IN_R0 | IN_ALPHA | MAP_SIGNED_NEGATE, IN_ONE);
	ps->alpha_outputs[1] = OUT_SUM(IN_R1);
	/* r1.a = a(N.L - Lz) */
	ps->alpha_inputs[2] = INPUTS(IN_V0 | IN_ALPHA, IN_R1 | IN_ALPHA | MAP_SIGNED, IN_ZERO, IN_ZERO);
	ps->alpha_outputs[2] = OUT_AB(IN_R1);
	/* r0 = c + c a(N.L - Lz) */
	ps->rgb_inputs[3] = INPUTS(IN_T2, IN_ONE, IN_T2, IN_R1 | IN_ALPHA | MAP_SIGNED);
	ps->rgb_outputs[3] = OUT_SUM(IN_R0);
	ps->final_combiner_inputs_abcd = INPUTS(IN_R0, IN_C0, IN_ZERO, IN_ZERO);
	ps->final_combiner_inputs_efg = INPUTS(IN_ZERO, IN_ZERO, IN_T0 | IN_ALPHA, IN_ZERO);
	ps->final_combiner_constant_0 = material_color;
	return TRUE;
}

/* whether the specular lightmap pass draws Halo 2's specular for this
shader (the desktop's tier, a specular colour) */
boolean h2_material_specular_wanted(
	struct h2_material_extension const *extension)
{
	return extension && (extension->flags & _h2_material_specular_bit) &&
		extension->lightmap_type != _h2_lightmap_type_none && h2_materials_tier() == _h2_materials_full;
}

/* the specular lightmap pass's program for it */
void h2_material_specular_program(
	struct h2_material_extension const *extension,
	void *pixel_shader)
{
	struct pixel_shader_definition *ps = (struct pixel_shader_definition *)pixel_shader;
	static float brightness = -1.0f;

	if (brightness < 0.0f)
	{
		char const *setting = getenv("HALO_H2_SPECULAR");

		brightness = setting ? (float)atof(setting) : H2_SPECULAR_BRIGHTNESS;
	}
	memset(ps, 0, sizeof(*ps));
	ps->texture_modes = 0x00018C21;
	ps->combiner_count = 7 | 0x1000;
	/* r0 = N.L, r1 = N.E */
	ps->rgb_inputs[0] = INPUTS(IN_T0 | MAP_EXPAND, IN_T3 | MAP_EXPAND, IN_T0 | MAP_EXPAND, IN_T2 | MAP_EXPAND);
	ps->rgb_outputs[0] = OUT_AB_DOT | OUT_CD_DOT | OUT_AB(IN_R0) | OUT_CD(IN_R1);
	/* t3 = L.E; r0.a = (N.L)(N.E) */
	ps->rgb_inputs[1] = INPUTS(IN_T3 | MAP_EXPAND, IN_T2 | MAP_EXPAND, IN_ZERO, IN_ZERO);
	ps->rgb_outputs[1] = OUT_AB_DOT | OUT_AB(IN_T3);
	ps->alpha_inputs[1] = INPUTS(IN_R0 | MAP_SIGNED, IN_R1 | MAP_SIGNED, IN_ZERO, IN_ZERO);
	ps->alpha_outputs[1] = OUT_AB(IN_R0);
	/* r1.a = R = 2((N.L)(N.E) - L.E / 2) */
	ps->alpha_inputs[2] = INPUTS(IN_R0 | IN_ALPHA | MAP_SIGNED, IN_ONE, IN_T3 | MAP_SIGNED_NEGATE, IN_HALF);
	ps->alpha_outputs[2] = OUT_SUM(IN_R1) | OUT_SCALE_2;
	/* r1.a = R^2 (R below 0: none); r0 = 2 c (specular colour): Halo 2's
	4, over a lightmap twice this engine's (Halo 2's diffuse is 2 c T, this
	engine's c T) */
	ps->alpha_inputs[3] = INPUTS(IN_R1 | IN_ALPHA, IN_R1 | IN_ALPHA, IN_ZERO, IN_ZERO);
	ps->alpha_outputs[3] = OUT_AB(IN_R1);
	ps->rgb_inputs[3] = INPUTS(IN_T1, IN_C0, IN_ZERO, IN_ZERO);
	ps->rgb_outputs[3] = OUT_AB(IN_R0) | OUT_SCALE_2;
	ps->constant_0[3] = extension->specular_color;
	/* R^4 */
	ps->alpha_inputs[4] = INPUTS(IN_R1 | IN_ALPHA, IN_R1 | IN_ALPHA, IN_ZERO, IN_ZERO);
	ps->alpha_outputs[4] = OUT_AB(IN_R1);
	/* R^8 (dull: R^4; shiny: 2R^8 - 1) */
	switch (extension->lightmap_type)
	{
	case _h2_lightmap_type_dull:
		break;
	case _h2_lightmap_type_shiny:
		ps->alpha_inputs[5] = INPUTS(IN_R1 | IN_ALPHA, IN_R1 | IN_ALPHA, IN_HALF, IN_MINUS_ONE);
		ps->alpha_outputs[5] = OUT_SUM(IN_R1) | OUT_SCALE_2;
		break;
	default:
		ps->alpha_inputs[5] = INPUTS(IN_R1 | IN_ALPHA, IN_R1 | IN_ALPHA, IN_ZERO, IN_ZERO);
		ps->alpha_outputs[5] = OUT_AB(IN_R1);
		break;
	}
	/* r0 = 2 r0 R^n */
	ps->rgb_inputs[6] = INPUTS(IN_R0, IN_R1 | IN_ALPHA, IN_ZERO, IN_ZERO);
	ps->rgb_outputs[6] = OUT_AB(IN_R0) | OUT_SCALE_2;
	/* (times the brightness; its alpha R^n: nothing drawn where it is 0) */
	ps->final_combiner_inputs_abcd = INPUTS(IN_R0, IN_C0, IN_ZERO, IN_ZERO);
	ps->final_combiner_inputs_efg = INPUTS(IN_ZERO, IN_ZERO, IN_R1 | IN_ALPHA, IN_ZERO);
	ps->final_combiner_constant_0 = grey_pixel32(brightness);
}
