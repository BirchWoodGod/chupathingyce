/*
RASTERIZER_VITA_ENVIRONMENT.C

(port) The structure's lightmap and diffuse texture passes drawn natively on
the Vita's GPU (port/vita/include/vita_native.h): their GPU programs written
here for each kind of Halo shader_environment, rather than the register
combiner and vertex programs the Xbox code sets through Direct3D, which the
device translates into Cg at run time (port/vita/platform/nv2a_psh_cg.c,
nv2a_vsh_cg.c). rasterizer_xbox_environment.c includes this file on the Vita
and the gxm-null harness: its draws hand a draw here first, and draw it as
before when this returns FALSE (a variant not written here, or the pass's
switch off: HALO_NATIVE_LIGHTMAPS, HALO_NATIVE_DIFFUSE, HALO_NATIVE).

The fog pass is rasterizer_vita_environment_fog.c's.

The picture is the Direct3D path's: each program does the arithmetic of the
combiner program the Xbox code sets (the same operations, in the same
order and precision as the device's translation of it with its range
clamps on), leaving out what the variant makes zero or one, and its vertex
program computes the position exactly as the translated programs do (the
later passes test depth EQUAL against the lightmap pass's) and only the
texture coordinates its fragment program reads. The Direct3D state the
pass's begin set (depth, stencil, blend, colour writes, cull) is the
draws' (the device reads it); the textures are bound on the device's
stages as the Direct3D draw binds them; no other Direct3D state is changed.

Not native (drawn the Direct3D way): the debug drawing modes, the lightmap
modes other than normal, a missing lightmap, a Halo 2 level's
self-illuminated shaders and its full tier's relief, a self-illumination
map's far-reaching coordinates, the lightmap's bump off, an alpha test
other than GREATER, a stage whose texture is a render target or linear.
*/

/* ---------- headers */

#include "rasterizer/vita/rasterizer_vita_programs.h"

/* ---------- the lightmap pass

Its variants: Halo CE's bumped lightmap (rgb_inputs[0] 0x484B0A01: the bump
map's normal dotted with the incident direction's, mixed towards 1 by the
incident vector's squared length, v0.a), and a Halo 2 level's lightmap on
the cheap tier (h2_materials_render.c h2_material_lightmap_program: the
lightmap times the material colour, no bump), and Halo CE's bumped
lightmap with a self-illumination map (the six combiners' program: the
map's primary, secondary and plasma channels, each with its animated
colours, added over the lit lightmap); each alpha tested or not (the bump
map's alpha, GREATER the reference). */

enum
{
	_vita_lightmap_halo1 = 0,
	_vita_lightmap_halo2_cheap,
	_vita_lightmap_self_illuminated,
	NUMBER_OF_VITA_LIGHTMAP_KINDS
};

#define VITA_LIGHTMAP_VARIANTS (NUMBER_OF_VITA_LIGHTMAP_KINDS * 2 * 2 * 16)

static struct halo_native_program *vita_lightmap_programs[VITA_LIGHTMAP_VARIANTS];
static boolean vita_lightmap_program_failed[VITA_LIGHTMAP_VARIANTS];

/* (packed: the declaration's NORMPACKED3 inputs among v1, v2, v3 and v7,
bits 0..3 of the variant) */
static unsigned long vita_lightmap_packed_bits(unsigned long packed_mask)
{
	return ((packed_mask >> 1) & 7) | (((packed_mask >> 7) & 1) << 3);
}

static struct halo_native_program *vita_lightmap_program(
	short kind,
	boolean alpha_tested,
	boolean bump_wrapped,
	unsigned long packed_mask)
{
	unsigned long packed_bits = vita_lightmap_packed_bits(packed_mask);
	long variant = ((kind * 2 + (alpha_tested ? 1 : 0)) * 2 + (bump_wrapped ? 1 : 0)) * 16 + (long)packed_bits;
	char *vertex, *fragment;
	int v = 0, f = 0;
	int const size = 4096;
	char fetch[160];
	unsigned long program_packed = packed_mask & ((1UL << 1) | (1UL << 2) | (1UL << 3) | (1UL << 7));
	boolean bumped = kind != _vita_lightmap_halo2_cheap;
	boolean illuminated = kind == _vita_lightmap_self_illuminated;
	boolean reads_bump = bumped || alpha_tested;

	if (vita_lightmap_programs[variant] || vita_lightmap_program_failed[variant])
		return vita_lightmap_programs[variant];
	vertex = (char *)malloc(size);
	fragment = (char *)malloc(size);
	if (!vertex || !fragment)
	{
		free(vertex);
		free(fragment);
		vita_lightmap_program_failed[variant] = TRUE;
		return NULL;
	}

	/* the vertex program: environment vertex shader 16's position and the
	coordinates the fragment program reads - oT0 the bump map's (the
	texture transform cB[1], cB[2] times its scale cB[0].xy), oT2 the
	lightmap's (v8), oT3 the incident direction (v7) in the tangent space
	(v3, v2, v1) normalised, oD0.a its squared length */
	v += snprintf(vertex + v, size - v, "%svoid main(\n\tfloat4 v0_in,\n", vita_native_vertex_header);
	if (bumped)
		v += snprintf(vertex + v, size - v, "\tfloat4 v1_in,\n\tfloat4 v2_in,\n\tfloat4 v3_in,\n\tfloat4 v7_in,\n");
	if (reads_bump)
		v += snprintf(vertex + v, size - v, "\tfloat4 v4_in,\n");
	v += snprintf(vertex + v, size - v, "\tfloat4 v8_in,\n%s\tout float4 out_position : POSITION,\n", vita_native_vertex_uniforms);
	if (bumped)
		v += snprintf(vertex + v, size - v, "\tout float4 out_d0 : COLOR0,\n");
	if (reads_bump)
		v += snprintf(vertex + v, size - v, "\tout float2 out_t0 : TEXCOORD0,\n");
	if (illuminated)
		v += snprintf(vertex + v, size - v, "\tout float2 out_t1 : TEXCOORD1,\n");
	if (bumped)
		v += snprintf(vertex + v, size - v, "\tout float2 out_t2 : TEXCOORD2,\n\tout float3 out_t3 : TEXCOORD3)\n{\n");
	else
		v += snprintf(vertex + v, size - v, "\tout float2 out_t2 : TEXCOORD2)\n{\n");
	vita_native_input(vertex, size, &v, 0, 0);
	if (bumped)
	{
		vita_native_input(vertex, size, &v, 1, program_packed);
		vita_native_input(vertex, size, &v, 2, program_packed);
		vita_native_input(vertex, size, &v, 3, program_packed);
		vita_native_input(vertex, size, &v, 7, program_packed);
	}
	if (reads_bump)
		vita_native_input(vertex, size, &v, 4, 0);
	vita_native_input(vertex, size, &v, 8, 0);
	v += snprintf(vertex + v, size - v, "%s", vita_native_vertex_position);
	if (bumped)
	{
		v += snprintf(vertex + v, size - v,
			"\tfloat4 r2 = float4(0.0), r3 = float4(0.0), r4 = float4(0.0);\n"
			"\tr2.xyz = v7.xyz;\n"
			"\tr3.x = float4(dot(r2.xyz, v3.xyz)).x;\n"
			"\tr3.y = float4(dot(r2.xyz, v2.xyz)).y;\n"
			"\tr3.z = float4(dot(r2.xyz, v1.xyz)).z;\n"
			"\tr4.w = float4(dot(r2.xyz, r2.xyz)).w;\n"
			"\tr1.w = float4(rsqrt(abs(r4.w))).w;\n"
			"\tout_t3 = (r1.wwww * r3.xyzw).xyz;\n"
			"\tout_d0 = saturate(float4(0.0, 0.0, 0.0, r4.w));\n");
	}
	if (reads_bump)
	{
		v += snprintf(vertex + v, size - v,
			"\tfloat4 r5 = float4(0.0);\n"
			"\tr5.x = float4(dot(v4.xyz, cB[1].xyz) + cB[1].w).x;\n"
			"\tr5.y = float4(dot(v4.xyz, cB[2].xyz) + cB[2].w).y;\n"
			"\tout_t0 = (r5.xyzw * cB[0].xyyy).xy;\n");
		if (illuminated)
			v += snprintf(vertex + v, size - v, "\tout_t1 = (r5.xyzw * cB[0].zzzz).xy;\n");
	}
	v += snprintf(vertex + v, size - v, "\tout_t2 = v8.xy;\n%s}\n", vita_native_vertex_position_end);

	/* the fragment program */
	f += snprintf(fragment + f, size - f, "float4 main(\n");
	if (bumped)
		f += snprintf(fragment + f, size - f, "\tfloat4 xD0 : COLOR0,\n");
	if (reads_bump)
		f += snprintf(fragment + f, size - f, "\tfloat2 xT0 : TEXCOORD0,\n");
	if (illuminated)
		f += snprintf(fragment + f, size - f, "\tfloat2 xT1 : TEXCOORD1,\n");
	f += snprintf(fragment + f, size - f, "\tfloat2 xT2 : TEXCOORD2,\n");
	if (bumped)
		f += snprintf(fragment + f, size - f, "\tfloat3 xT3 : TEXCOORD3,\n");
	if (reads_bump)
		f += snprintf(fragment + f, size - f, "\tuniform sampler2D tex0,\n");
	if (illuminated)
		f += snprintf(fragment + f, size - f, "\tuniform sampler2D tex1,\n");
	f += snprintf(fragment + f, size - f, "\tuniform sampler2D tex2,\n");
	if (bumped)
		f += snprintf(fragment + f, size - f, "\tuniform samplerCUBE tex3,\n");
	f += snprintf(fragment + f, size - f, "\tuniform float4 fuA[%d] : BUFFER[0]) : COLOR\n{\n", illuminated ? 9 : 2);
	if (reads_bump)
	{
		vita_native_fetch(fetch, sizeof(fetch), 0, bump_wrapped);
		f += snprintf(fragment + f, size - f, "\thalf4 t0 = %s;\n", fetch);
	}
	f += snprintf(fragment + f, size - f, "\thalf4 t2 = tex2D(tex2, xT2.xy);\n");
	if (illuminated)
	{
		/* (the program _rasterizer_environment_lightmap_draw sets with a
		self-illumination map: six combiners, unique constants per stage -
		here fuA[0] stage 0's c0 (the plasma's value), fuA[1], fuA[2] stage
		2's (red, green), fuA[3], fuA[4] stage 3's (the primary and
		secondary colours), fuA[5], fuA[6] stage 4's (the plasma's on and
		off colours), fuA[7] the final's (the material colour), fuA[8].x the
		alpha reference; the multiplexes on r0.a's top bit) */
		f += snprintf(fragment + f, size - f,
			"\thalf4 t1 = tex2D(tex1, xT1.xy);\n"
			"\thalf4 v0 = xD0;\n"
			"\thalf4 t3 = texCUBE(tex3, (xT3).xyz);\n"
			"\thalf4 r0 = half4(0.0, 0.0, 0.0, t0.a);\n"
			"\thalf4 r1 = half4(0.0);\n"
			"\t{\n"
			"\t\thalf3 cA = ((float3)(t1.a));\n"
			"\t\thalf3 cB = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cC = (0.5h - (float3)(fuA[0].a));\n"
			"\t\thalf3 cD = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\thalf aA = (fuA[0].a);\n"
			"\t\thalf aB = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aC = (0.5h - t1.a);\n"
			"\t\thalf aD = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aSUM = aA * aB + aC * aD;\n"
			"\t\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t\tr0.a = aSUM;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf3 cA = (2.0h * t0.rgb - 1.0h);\n"
			"\t\thalf3 cB = (2.0h * t3.rgb - 1.0h);\n"
			"\t\thalf3 cAB = (half3)(dot(cA, cB));\n"
			"\t\tcAB = clamp((cAB), -1.0h, 1.0h);\n"
			"\t\thalf aA = (r0.a);\n"
			"\t\thalf aB = (r0.a);\n"
			"\t\thalf aC = (r0.b);\n"
			"\t\thalf aD = (r0.b);\n"
			"\t\thalf aAB = aA * aB;\n"
			"\t\thalf aCD = aC * aD;\n"
			"\t\thalf aSUM = r0.a >= 0.5h ? aCD : aAB;\n"
			"\t\taSUM = clamp((aSUM * 4.0h), -1.0h, 1.0h);\n"
			"\t\tt0.rgb = cAB;\n"
			"\t\tr0.a = aSUM;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf3 cA = (t1.rgb);\n"
			"\t\thalf3 cB = (fuA[1].rgb);\n"
			"\t\thalf3 cC = (t1.rgb);\n"
			"\t\thalf3 cD = (fuA[2].rgb);\n"
			"\t\thalf3 cAB = (half3)(dot(cA, cB));\n"
			"\t\thalf3 cCD = (half3)(dot(cC, cD));\n"
			"\t\tcAB = clamp((cAB), -1.0h, 1.0h);\n"
			"\t\tcCD = clamp((cCD), -1.0h, 1.0h);\n"
			"\t\thalf aA = max(r0.a, 0.0h);\n"
			"\t\thalf aB = max(r0.a, 0.0h);\n"
			"\t\thalf aC = (t1.b);\n"
			"\t\thalf aD = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aAB = aA * aB;\n"
			"\t\thalf aCD = aC * aD;\n"
			"\t\tr0.rgb = cAB;\n"
			"\t\tr1.rgb = cCD;\n"
			"\t\tr0.a = aAB;\n"
			"\t\tt1.a = aCD;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf3 cA = (r0.rgb);\n"
			"\t\thalf3 cB = (fuA[3].rgb);\n"
			"\t\thalf3 cC = (r1.rgb);\n"
			"\t\thalf3 cD = (fuA[4].rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\thalf aA = (half4(0.0h).b);\n"
			"\t\thalf aB = (half4(0.0h).b);\n"
			"\t\thalf aC = (2.0h * r0.a - 1.0h);\n"
			"\t\thalf aD = (2.0h * r0.a - 1.0h);\n"
			"\t\thalf aAB = aA * aB;\n"
			"\t\thalf aCD = aC * aD;\n"
			"\t\thalf aSUM = r0.a >= 0.5h ? aCD : aAB;\n"
			"\t\tr1.rgb = cSUM;\n"
			"\t\tr0.a = aSUM;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf3 cA = (fuA[5].rgb);\n"
			"\t\thalf3 cB = max((float3)(r0.a), 0.0h);\n"
			"\t\thalf3 cC = (fuA[6].rgb);\n"
			"\t\thalf3 cD = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\thalf aA = (1.0h - v0.a);\n"
			"\t\thalf aB = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aC = (v0.a);\n"
			"\t\thalf aD = max(t0.b, 0.0h);\n"
			"\t\thalf aSUM = aA * aB + aC * aD;\n"
			"\t\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t\tr0.a = aSUM;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf3 cA = (r0.rgb);\n"
			"\t\thalf3 cB = ((float3)(t1.a));\n"
			"\t\thalf3 cC = (r1.rgb);\n"
			"\t\thalf3 cD = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t}\n"
			"\thalf4 ef_product = half4(((float3)(r0.a)) * (fuA[7].rgb), 0.0h);\n"
			"\thalf3 fA = (t2.rgb);\n"
			"\thalf3 fB = (ef_product.rgb);\n"
			"\thalf3 fD = (r0.rgb);\n"
			"\thalf4 result = half4(fA * fB + fD, (t0.a));\n");
	}
	else if (bumped)
	{
		/* combiner 0: t0.rgb = clamp(dot(expand(t0), expand(t3))) (r0.rgb =
		t2 * c0, c0 zero: left out); combiner 1: r0.a = clamp((1 - v0.a) * 1
		+ v0.a * max(t0.b, 0)); the final: t2 * (r0.a * c), alpha t0.a */
		f += snprintf(fragment + f, size - f,
			"\thalf4 v0 = xD0;\n"
			"\thalf4 t3 = texCUBE(tex3, (xT3).xyz);\n"
			"\thalf3 cA = (2.0h * t0.rgb - 1.0h);\n"
			"\thalf3 cB = (2.0h * t3.rgb - 1.0h);\n"
			"\thalf3 cAB = (half3)(dot(cA, cB));\n"
			"\tcAB = clamp((cAB), -1.0h, 1.0h);\n"
			"\thalf aA = (1.0h - v0.a);\n"
			"\thalf aC = (v0.a);\n"
			"\thalf aD = max(cAB.b, 0.0h);\n"
			"\thalf aCD = aC * aD;\n"
			"\thalf aSUM = aA + aCD;\n"
			"\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
			"\thalf4 ef_product = half4(((float3)(aSUM)) * (fuA[0].rgb), 0.0h);\n"
			"\thalf3 fA = (t2.rgb);\n"
			"\thalf3 fB = (ef_product.rgb);\n"
			"\thalf4 result = half4(fA * fB, t0.a);\n");
	}
	else
	{
		/* the final combiner alone: t2 * c, alpha t0.a (alpha tested) or 1 */
		f += snprintf(fragment + f, size - f,
			"\thalf3 fA = (t2.rgb);\n"
			"\thalf3 fB = (fuA[0].rgb);\n"
			"\thalf4 result = half4(fA * fB, %s);\n",
			alpha_tested ? "(t0.a)" : "1.0h");
	}
	if (alpha_tested)
		f += snprintf(fragment + f, size - f, "\tif (!(floor(saturate((float)result.a) * 255.0 + 0.5) > fuA[%d].x)) discard;\n",
			illuminated ? 8 : 1);
	f += snprintf(fragment + f, size - f, "\treturn saturate(result);\n}\n");
	if (v >= size - 1 || f >= size - 1)
	{
		free(vertex);
		free(fragment);
		vita_lightmap_program_failed[variant] = TRUE;
		return NULL;
	}
	{
		static char names[VITA_LIGHTMAP_VARIANTS][80];

		snprintf(names[variant], sizeof(names[variant]), "lightmap %s%s%s packed %lx",
			kind == _vita_lightmap_halo1 ? "bumped" : illuminated ? "self-illuminated" : "halo2 cheap", alpha_tested ? " alpha tested" : "",
			bump_wrapped ? " wrapped" : "", program_packed);
		vita_lightmap_programs[variant] = vita_native_program_make(names[variant], vertex, fragment, program_packed);
	}
	if (!vita_lightmap_programs[variant])
	{
		free(vertex);
		free(fragment);
		vita_lightmap_program_failed[variant] = TRUE;
	}
	return vita_lightmap_programs[variant];
}

/* the lightmap pass's draw (_rasterizer_environment_lightmap_draw's normal
mode), natively: FALSE to draw it the Direct3D way */
static boolean rasterizer_vita_environment_lightmap_draw(
	struct shader const *shader,
	struct shader_environment_definition *shader_environment,
	short bitmap_index,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer)
{
	struct shader_environment_self_illumination_properties const *illumination =
		&shader_environment->environment.self_illumination;
	struct h2_material_extension const *h2_extension;
	boolean alpha_tested;
	short kind;
	union point2d const *bump_map_size;
	float bump_extent;
	real_vector4d texture_transform_constants[3];
	real fragment_values[9][4];
	unsigned long fragment_colors[8];
	int value;
	struct halo_native_draw native;
	struct halo_native_program *program;
	unsigned long material_color;
	union point2d const *illumination_map_size;
	boolean illuminated = illumination->map.index != NONE;

	if (!halo_native_pass_enabled(_halo_native_environment_lightmap) ||
		rasterizer_debug_options.drawing_mode != _rasterizer_drawing_mode_normal ||
		rasterizer_globals.lightmap_mode != _rasterizer_lightmap_mode_normal ||
		!rasterizer_debug_options.lightmap_bump_enabled ||
		rasterizer_environment_globals.lightmap_missing)
	{
		return FALSE;
	}
	alpha_tested = TEST_FLAG(shader_environment->environment.flags, _shader_environment_alpha_tested_bit) &&
		rasterizer_debug_options.alpha_testing_enabled;
	if (alpha_tested && !halo_native_alpha_test_greater())
		return FALSE;
	h2_extension = h2_material_extension_get(shader_environment);
	if (illuminated)
	{
		/* (a Halo 2 level's self-illuminated shader changes the program:
		drawn the Direct3D way) */
		if (h2_extension)
			return FALSE;
		kind = _vita_lightmap_self_illuminated;
	}
	else if (h2_extension)
	{
		/* (h2_material_lightmap_program: the cheap tier's program alone) */
		if (h2_materials_tier() != _h2_materials_cheap && (h2_extension->flags & _h2_material_relative_bump_bit))
			return FALSE;
		kind = _vita_lightmap_halo2_cheap;
	}
	else
		kind = _vita_lightmap_halo1;

	/* the vertex declaration and the stages' textures, as the Direct3D draw
	sets them (stage 2's lightmap and stage 3's normalisation cube are the
	begin's) */
	rasterizer_set_vertex_shader_permutation(16, vertex_buffer->type, shader_get_vertex_shader_permutation(shader));
	bump_map_size = rasterizer_set_texture(
		0,
		0,
		3,
		TEST_FLAG(shader_environment->environment.flags, _shader_environment_bump_map_is_specular_mask_bit)
			? NONE
			: shader_environment->environment.diffuse.bump_map.index,
		bitmap_index);
	illumination_map_size = rasterizer_set_texture(1, 0, 0, illumination->map.index, bitmap_index);
	if (!halo_native_stage_plain(0, FALSE) || !halo_native_stage_plain(2, FALSE) ||
		(kind != _vita_lightmap_halo2_cheap && !halo_native_stage_plain(3, TRUE)) ||
		(illuminated && !halo_native_stage_plain(1, FALSE)))
	{
		return FALSE;
	}

	texture_transform_constants[0].i = shader_environment->environment.diffuse.runtime_bump_map_scale.i;
	texture_transform_constants[0].j = shader_environment->environment.diffuse.runtime_bump_map_scale.j;
	texture_transform_constants[0].k = illumination->map_scale;
	texture_transform_constants[0].l = 1.0f;
	texture_transform_constants[1].i = 1.0f;
	texture_transform_constants[1].j = 0.0f;
	texture_transform_constants[1].k = 0.0f;
	texture_transform_constants[1].l = 0.0f;
	texture_transform_constants[2].i = 0.0f;
	texture_transform_constants[2].j = 1.0f;
	texture_transform_constants[2].k = 0.0f;
	texture_transform_constants[2].l = 0.0f;
	shader_environment_texture_animation_evaluate(
		shader,
		global_frame_parameters.game_time_sec,
		&texture_transform_constants[1].l,
		&texture_transform_constants[2].l);
	bump_extent = environment_texcoord_extent(texture_transform_constants[0].i,
		texture_transform_constants[0].j, bump_map_size);
	/* (a self-illumination map's far-reaching coordinates: the Direct3D way) */
	if (illuminated && halo_native_wrap_stage(environment_texcoord_extent(texture_transform_constants[0].k,
		texture_transform_constants[0].k, illumination_map_size)))
	{
		return FALSE;
	}

	program = vita_lightmap_program(kind, alpha_tested, halo_native_wrap_stage(bump_extent) != 0,
		halo_native_declaration_packed_mask());
	if (!program || program->state < 0)
		return FALSE;

	/* the constants as the pixel32 the Direct3D path sets (each byte /
	255): fuA[0] the final combiner's constant 0 (the material colour),
	fuA[1].x the alpha test's reference; a self-illuminated shader's as its
	program says (vita_lightmap_program) */
	material_color = real_rgb_color_to_pixel32(&shader_environment->environment.diffuse.material_color);
	if (illuminated)
	{
		real primary_value, secondary_value, plasma_value;
		real_rgb_color primary_color, secondary_color;

		primary_value = periodic_function_evaluate(illumination->primary_animation_function,
			(global_frame_parameters.game_time_sec + illumination->primary_animation_phase) /
				illumination->primary_animation_period);
		secondary_value = periodic_function_evaluate(illumination->secondary_animation_function,
			(global_frame_parameters.game_time_sec + illumination->secondary_animation_phase) /
				illumination->secondary_animation_period);
		plasma_value = periodic_function_evaluate(illumination->plasma_animation_function,
			(global_frame_parameters.game_time_sec + illumination->plasma_animation_phase) /
				illumination->plasma_animation_period);
		scale_vector3d((real_vector3d const *)&illumination->primary_off_color, 1.0f - primary_value,
			(real_vector3d *)&primary_color);
		scale_vector3d((real_vector3d const *)&illumination->secondary_off_color, 1.0f - secondary_value,
			(real_vector3d *)&secondary_color);
		point_from_line3d((real_point3d const *)&primary_color, (real_vector3d const *)&illumination->primary_on_color,
			primary_value, (real_point3d *)&primary_color);
		point_from_line3d((real_point3d const *)&secondary_color, (real_vector3d const *)&illumination->secondary_on_color,
			secondary_value, (real_point3d *)&secondary_color);
		fragment_colors[0] = real_alpha_to_pixel32(plasma_value);
		fragment_colors[1] = 0x00FF0000;
		fragment_colors[2] = 0x0000FF00;
		fragment_colors[3] = real_rgb_color_to_pixel32(&primary_color);
		fragment_colors[4] = real_rgb_color_to_pixel32(&secondary_color);
		fragment_colors[5] = real_rgb_color_to_pixel32(&illumination->plasma_on_color);
		fragment_colors[6] = real_rgb_color_to_pixel32(&illumination->plasma_off_color);
		fragment_colors[7] = material_color;
		value = 8;
	}
	else
	{
		fragment_colors[0] = material_color;
		value = 1;
	}
	{
		int index;

		for (index = 0; index < value; index++)
		{
			fragment_values[index][0] = (float)((fragment_colors[index] >> 16) & 0xff) / 255.0f;
			fragment_values[index][1] = (float)((fragment_colors[index] >> 8) & 0xff) / 255.0f;
			fragment_values[index][2] = (float)(fragment_colors[index] & 0xff) / 255.0f;
			fragment_values[index][3] = (float)((fragment_colors[index] >> 24) & 0xff) / 255.0f;
		}
	}
	fragment_values[value][0] = (float)(D3D__RenderState[D3DRS_ALPHAREF] & 0xff);
	fragment_values[value][1] = fragment_values[value][2] = fragment_values[value][3] = 0.0f;

	csmemset(&native, 0, sizeof(native));
	native.program = program;
	native.stage_mask = (kind != _vita_lightmap_halo2_cheap || alpha_tested ? 0x1 : 0) | (illuminated ? 0x2 : 0) | 0x4 |
		(kind != _vita_lightmap_halo2_cheap ? 0x8 : 0);
	vita_native_sampler(&native.samplers[0], D3DTADDRESS_WRAP, D3DTEXF_LINEAR, FALSE);
	vita_native_sampler(&native.samplers[1], D3DTADDRESS_WRAP,
		TEST_FLAG(illumination->flags, _shader_environment_self_illumination_unfiltered_bit) ? D3DTEXF_POINT : D3DTEXF_LINEAR,
		FALSE);
	vita_native_sampler(&native.samplers[2], D3DTADDRESS_CLAMP,
		(unsigned char)((rasterizer_debug_options.lightmap_filtering != FALSE) + 1), FALSE);
	vita_native_sampler(&native.samplers[3], D3DTADDRESS_CLAMP, D3DTEXF_LINEAR, TRUE);
	native.vertex_values = (float const (*)[4])texture_transform_constants;
	native.vertex_value_count = 3;
	native.fragment_values = (float const (*)[4])fragment_values;
	native.fragment_value_count = (unsigned long)value + 1;

	rasterizer_vita_draw_dynamic_triangles(
		&native,
		dynamic_triangle_buffer_index,
		first_triangle_index,
		triangle_count,
		vertex_buffer,
		vertex_buffer + 1);
	if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_enabled)
	{
		rasterizer_frame_statistics.lightmap_dynamic_draw_count++;
		rasterizer_frame_statistics.lightmap_dynamic_triangle_count += triangle_count;
		rasterizer_frame_statistics.lightmap_dynamic_vertex_count +=
			rasterizer_frame_statistics_count_dynamic_vertices(
				dynamic_triangle_buffer_index,
				first_triangle_index,
				triangle_count);
	}
	return TRUE;
}

/* ---------- the diffuse texture pass

The base map (t0) times the detail maps (t1, t2: mixed by the secondary
detail map's alpha, normal type, or the base map's, the blended types) by
the detail function, then by the micro detail map (t3) by its function;
alpha the specular mask (the colour writes keep it when
environment_specular_mask_enabled). Blended into the lightmap pass's
light by the pass's blend (DESTCOLOR, ZERO; a Halo 2 level's DESTCOLOR,
SRCCOLOR). Each variant: type (3) x detail function (3) x micro detail
function (3) x the far-reaching stages 1..3 (8) x 4 more in reserve. */

#define VITA_DIFFUSE_VARIANTS (NUMBER_OF_SHADER_ENVIRONMENT_TYPES * NUMBER_OF_DETAIL_MAP_FUNCTIONS * \
	NUMBER_OF_DETAIL_MAP_FUNCTIONS * 8)

static struct halo_native_program *vita_diffuse_programs[VITA_DIFFUSE_VARIANTS];
static boolean vita_diffuse_program_failed[VITA_DIFFUSE_VARIANTS];

static struct halo_native_program *vita_diffuse_program(
	short type,
	short detail_function,
	short micro_detail_function,
	unsigned long wrapped_stages)
{
	long variant = ((type * NUMBER_OF_DETAIL_MAP_FUNCTIONS + detail_function) * NUMBER_OF_DETAIL_MAP_FUNCTIONS +
		micro_detail_function) * 8 + (long)((wrapped_stages >> 1) & 7);
	char *vertex, *fragment;
	int v = 0, f = 0, stage;
	int const size = 4096;
	char fetch[160];
	/* stage 1's result may be negative (double biased add): stage 2 reads
	it through max(r0, 0) */
	boolean stage1_signed = detail_function == _detail_map_function_double_biased_add;
	char const *r0_input = stage1_signed ? "max(r0.rgb, 0.0h)" : "(r0.rgb)";

	if (vita_diffuse_programs[variant] || vita_diffuse_program_failed[variant])
		return vita_diffuse_programs[variant];
	vertex = (char *)malloc(size);
	fragment = (char *)malloc(size);
	if (!vertex || !fragment)
	{
		free(vertex);
		free(fragment);
		vita_diffuse_program_failed[variant] = TRUE;
		return NULL;
	}

	/* the vertex program: environment vertex shader 40's (the texture
	transform cB[1], cB[2]; the detail maps' scales cB[0].xy, cB[0].zw, the
	micro detail map's cB[1].z, cB[2].z) */
	v += snprintf(vertex + v, size - v,
		"%svoid main(\n\tfloat4 v0_in,\n\tfloat4 v4_in,\n%s\tout float4 out_position : POSITION,\n"
		"\tout float2 out_t0 : TEXCOORD0,\n\tout float2 out_t1 : TEXCOORD1,\n\tout float2 out_t2 : TEXCOORD2,\n"
		"\tout float2 out_t3 : TEXCOORD3)\n{\n",
		vita_native_vertex_header, vita_native_vertex_uniforms);
	vita_native_input(vertex, size, &v, 0, 0);
	vita_native_input(vertex, size, &v, 4, 0);
	v += snprintf(vertex + v, size - v,
		"%s"
		"\tfloat4 r10 = float4(0.0);\n"
		"\tr10.x = float4(dot(v4.xyz, cB[1].xyz) + cB[1].w).x;\n"
		"\tr10.y = float4(dot(v4.xyz, cB[2].xyz) + cB[2].w).y;\n"
		"\tout_t0 = r10.xy;\n"
		"\tout_t1 = (r10.xyzw * cB[0].xyyy).xy;\n"
		"\tout_t2 = (r10.xyzw * cB[0].zwww).xy;\n"
		"\tout_t3.x = (r10.xyzw * cB[1].zzzz).x;\n"
		"\tout_t3.y = (r10.xyzw * cB[2].zzzz).y;\n"
		"%s}\n",
		vita_native_vertex_position, vita_native_vertex_position_end);

	/* the fragment program */
	f += snprintf(fragment + f, size - f,
		"float4 main(\n\tfloat2 xT0 : TEXCOORD0,\n\tfloat2 xT1 : TEXCOORD1,\n\tfloat2 xT2 : TEXCOORD2,\n"
		"\tfloat2 xT3 : TEXCOORD3,\n\tuniform sampler2D tex0,\n\tuniform sampler2D tex1,\n\tuniform sampler2D tex2,\n"
		"\tuniform sampler2D tex3) : COLOR\n{\n");
	for (stage = 0; stage < 4; stage++)
	{
		vita_native_fetch(fetch, sizeof(fetch), stage, (wrapped_stages & (1UL << stage)) != 0);
		f += snprintf(fragment + f, size - f, "\thalf4 t%d = %s;\n", stage, fetch);
	}
	f += snprintf(fragment + f, size - f, "\thalf4 r0 = half4(0.0, 0.0, 0.0, t0.a);\n");
	/* combiner 0: the detail maps mixed */
	switch (type)
	{
	case _shader_environment_type_normal:
		f += snprintf(fragment + f, size - f,
			"\t{\n"
			"\t\thalf3 cA = (1.0h - (float3)(t2.a));\n"
			"\t\thalf3 cB = (t2.rgb);\n"
			"\t\thalf3 cC = ((float3)(t2.a));\n"
			"\t\thalf3 cD = (t1.rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\thalf aA = (1.0h - t2.a);\n"
			"\t\thalf aB = (t2.a);\n"
			"\t\thalf aC = (t2.a);\n"
			"\t\thalf aD = (t1.a);\n"
			"\t\thalf aSUM = aA * aB + aC * aD;\n"
			"\t\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t\tr0.a = aSUM;\n"
			"\t}\n");
		break;
	case _shader_environment_type_blended:
		f += snprintf(fragment + f, size - f,
			"\t{\n"
			"\t\thalf3 cA = (1.0h - (float3)(t0.a));\n"
			"\t\thalf3 cB = (t2.rgb);\n"
			"\t\thalf3 cC = ((float3)(t0.a));\n"
			"\t\thalf3 cD = (t1.rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\thalf aA = (1.0h - t0.a);\n"
			"\t\thalf aB = (t2.a);\n"
			"\t\thalf aC = (t0.a);\n"
			"\t\thalf aD = (t1.a);\n"
			"\t\thalf aSUM = aA * aB + aC * aD;\n"
			"\t\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t\tr0.a = aSUM;\n"
			"\t}\n");
		break;
	default:
		f += snprintf(fragment + f, size - f,
			"\t{\n"
			"\t\thalf3 cA = (1.0h - (float3)(t0.a));\n"
			"\t\thalf3 cB = (t2.rgb);\n"
			"\t\thalf3 cC = ((float3)(t0.a));\n"
			"\t\thalf3 cD = (t1.rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\thalf aA = (t0.a);\n"
			"\t\thalf aB = (1.0h - half4(0.0h).b);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t\tr0.a = aA * aB;\n"
			"\t}\n");
		break;
	}
	/* combiner 1: the base map by the detail function (and the normal
	type's alpha times the base map's) */
	switch (detail_function)
	{
	case _detail_map_function_double_biased_multiply:
		f += snprintf(fragment + f, size - f,
			"\t{\n\t\thalf3 cA = (t0.rgb);\n\t\thalf3 cB = (r0.rgb);\n\t\thalf3 cC = (t0.rgb);\n\t\thalf3 cD = (r0.rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n");
		break;
	case _detail_map_function_multiply:
		f += snprintf(fragment + f, size - f,
			"\t{\n\t\thalf3 cA = (t0.rgb);\n\t\thalf3 cB = (r0.rgb);\n\t\thalf3 cSUM = cA * cB;\n");
		break;
	default:
		f += snprintf(fragment + f, size - f,
			"\t{\n\t\thalf3 cA = (t0.rgb);\n\t\thalf3 cB = (1.0h - half4(0.0h).rgb);\n\t\thalf3 cC = (2.0h * r0.rgb - 1.0h);\n"
			"\t\thalf3 cD = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n");
		break;
	}
	if (type == _shader_environment_type_normal)
		f += snprintf(fragment + f, size - f, "\t\thalf aA = (t0.a);\n\t\thalf aB = (r0.a);\n\t\tr0.a = aA * aB;\n");
	f += snprintf(fragment + f, size - f, "\t\tr0.rgb = cSUM;\n\t}\n");
	/* combiner 2: by the micro detail map's function; alpha times its */
	switch (micro_detail_function)
	{
	case _detail_map_function_double_biased_multiply:
		f += snprintf(fragment + f, size - f,
			"\t{\n\t\thalf3 cA = %s;\n\t\thalf3 cB = (t3.rgb);\n\t\thalf3 cC = %s;\n\t\thalf3 cD = (t3.rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n",
			r0_input, r0_input);
		break;
	case _detail_map_function_multiply:
		f += snprintf(fragment + f, size - f,
			"\t{\n\t\thalf3 cA = %s;\n\t\thalf3 cB = (t3.rgb);\n\t\thalf3 cSUM = cA * cB;\n", r0_input);
		break;
	default:
		f += snprintf(fragment + f, size - f,
			"\t{\n\t\thalf3 cA = %s;\n\t\thalf3 cB = (1.0h - half4(0.0h).rgb);\n\t\thalf3 cC = (2.0h * t3.rgb - 1.0h);\n"
			"\t\thalf3 cD = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cSUM = cA * cB + cC * cD;\n\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n",
			r0_input);
		break;
	}
	f += snprintf(fragment + f, size - f,
		"\t\thalf aA = (r0.a);\n\t\thalf aB = (t3.a);\n\t\tr0.a = aA * aB;\n\t\tr0.rgb = cSUM;\n\t}\n");
	/* the final combiner: r0 (clamped to 0..1 where it can be negative),
	alpha r0.a */
	f += snprintf(fragment + f, size - f, "\thalf4 result = half4(%s, (r0.a));\n\treturn saturate(result);\n}\n",
		micro_detail_function == _detail_map_function_double_biased_add ? "clamp(r0.rgb, 0.0h, 1.0h)" : "(r0.rgb)");
	if (v >= size - 1 || f >= size - 1)
	{
		free(vertex);
		free(fragment);
		vita_diffuse_program_failed[variant] = TRUE;
		return NULL;
	}
	{
		static char names[VITA_DIFFUSE_VARIANTS][48];

		snprintf(names[variant], sizeof(names[variant]), "diffuse type %d detail %d micro %d wrapped %lx",
			type, detail_function, micro_detail_function, wrapped_stages);
		vita_diffuse_programs[variant] = vita_native_program_make(names[variant], vertex, fragment, 0);
	}
	if (!vita_diffuse_programs[variant])
	{
		free(vertex);
		free(fragment);
		vita_diffuse_program_failed[variant] = TRUE;
	}
	return vita_diffuse_programs[variant];
}

/* the diffuse texture pass's draw (_rasterizer_environment_diffuse_texture_draw's
normal mode), natively: FALSE to draw it the Direct3D way */
static boolean rasterizer_vita_environment_diffuse_texture_draw(
	struct shader const *shader,
	struct shader_environment_definition *shader_environment,
	short bitmap_index,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer)
{
	union point2d base_map_size;
	union point2d primary_detail_map_size;
	union point2d secondary_detail_map_size;
	union point2d micro_detail_map_size;
	union point2d const *size;
	real_vector4d texture_transform_constants[3];
	real_vector2d primary_detail_map_scale;
	real_vector2d secondary_detail_map_scale;
	real_vector2d micro_detail_map_scale;
	struct halo_native_draw native;
	struct halo_native_program *program;
	unsigned long wrapped_stages = 0;
	short type = shader_environment->environment.type;
	short detail_function = shader_environment->environment.diffuse.detail_map_function;
	short micro_detail_function = shader_environment->environment.diffuse.micro_detail_map_function;
	int stage;

	if (!halo_native_pass_enabled(_halo_native_environment_diffuse) ||
		rasterizer_debug_options.drawing_mode != _rasterizer_drawing_mode_normal ||
		type < 0 || type >= NUMBER_OF_SHADER_ENVIRONMENT_TYPES ||
		detail_function < 0 || detail_function >= NUMBER_OF_DETAIL_MAP_FUNCTIONS ||
		micro_detail_function < 0 || micro_detail_function >= NUMBER_OF_DETAIL_MAP_FUNCTIONS)
	{
		return FALSE;
	}

	rasterizer_set_vertex_shader_permutation(40, vertex_buffer->type, shader_get_vertex_shader_permutation(shader));
	/* (a size NULL - no texture, not even the default - is drawn the
	Direct3D way, which reads it as the Xbox code does) */
	if (!(size = rasterizer_set_texture(0, 0, 1, shader_environment->environment.diffuse.base_map.index, bitmap_index)))
		return FALSE;
	base_map_size = *size;
	if (!(size = rasterizer_set_texture(1, 0, 2, shader_environment->environment.diffuse.primary_detail_map.index, bitmap_index)))
		return FALSE;
	primary_detail_map_size = *size;
	if (!(size = rasterizer_set_texture(2, 0, 2, shader_environment->environment.diffuse.secondary_detail_map.index, bitmap_index)))
		return FALSE;
	secondary_detail_map_size = *size;
	if (!(size = rasterizer_set_texture(3, 0, 2, shader_environment->environment.diffuse.micro_detail_map.index, bitmap_index)))
		return FALSE;
	micro_detail_map_size = *size;
	for (stage = 0; stage < 4; stage++)
		if (!halo_native_stage_plain(stage, FALSE))
			return FALSE;

	if (TEST_FLAG(shader_environment->environment.diffuse.flags, _shader_environment_diffuse_rescale_detail_maps_bit))
	{
		primary_detail_map_scale.i = (real)base_map_size.x / (real)primary_detail_map_size.x;
		primary_detail_map_scale.j = (real)base_map_size.y / (real)primary_detail_map_size.y;
		secondary_detail_map_scale.i = (real)base_map_size.x / (real)secondary_detail_map_size.x;
		secondary_detail_map_scale.j = (real)base_map_size.y / (real)secondary_detail_map_size.y;
		micro_detail_map_scale.i = (real)base_map_size.x / (real)micro_detail_map_size.x;
		micro_detail_map_scale.j = (real)base_map_size.y / (real)micro_detail_map_size.y;
	}
	else
	{
		primary_detail_map_scale.i =
			primary_detail_map_scale.j =
			secondary_detail_map_scale.i =
			secondary_detail_map_scale.j =
			micro_detail_map_scale.i =
			micro_detail_map_scale.j = 1.0f;
	}
	texture_transform_constants[0].i =
		primary_detail_map_scale.i * shader_environment->environment.diffuse.primary_detail_map_scale;
	texture_transform_constants[0].j =
		primary_detail_map_scale.j * shader_environment->environment.diffuse.primary_detail_map_scale;
	texture_transform_constants[0].k =
		secondary_detail_map_scale.i * shader_environment->environment.diffuse.secondary_detail_map_scale;
	texture_transform_constants[0].l =
		secondary_detail_map_scale.j * shader_environment->environment.diffuse.secondary_detail_map_scale;
	texture_transform_constants[1].i = 1.0f;
	texture_transform_constants[1].j = 0.0f;
	texture_transform_constants[1].k =
		micro_detail_map_scale.i * shader_environment->environment.diffuse.micro_detail_map_scale;
	texture_transform_constants[1].l = 0.0f;
	texture_transform_constants[2].i = 0.0f;
	texture_transform_constants[2].j = 1.0f;
	texture_transform_constants[2].k =
		micro_detail_map_scale.j * shader_environment->environment.diffuse.micro_detail_map_scale;
	texture_transform_constants[2].l = 0.0f;
	{
		struct h2_material_extension const *h2_extension = h2_material_extension_get(shader_environment);

		if (h2_extension && (h2_extension->flags & _h2_material_detail_aspect_bit))
		{
			texture_transform_constants[0].j *= h2_extension->detail_aspect[0];
			texture_transform_constants[0].l *= h2_extension->detail_aspect[1];
		}
	}
	shader_environment_texture_animation_evaluate(
		shader,
		global_frame_parameters.game_time_sec,
		&texture_transform_constants[1].l,
		&texture_transform_constants[2].l);
	if (halo_native_wrap_stage(environment_texcoord_extent(texture_transform_constants[0].i,
		texture_transform_constants[0].j, &primary_detail_map_size)))
	{
		wrapped_stages |= 1UL << 1;
	}
	if (halo_native_wrap_stage(environment_texcoord_extent(texture_transform_constants[0].k,
		texture_transform_constants[0].l, &secondary_detail_map_size)))
	{
		wrapped_stages |= 1UL << 2;
	}
	if (halo_native_wrap_stage(environment_texcoord_extent(texture_transform_constants[1].k,
		texture_transform_constants[2].k, &micro_detail_map_size)))
	{
		wrapped_stages |= 1UL << 3;
	}

	program = vita_diffuse_program(type, detail_function, micro_detail_function, wrapped_stages);
	if (!program || program->state < 0)
		return FALSE;

	csmemset(&native, 0, sizeof(native));
	native.program = program;
	native.stage_mask = 0xF;
	for (stage = 0; stage < 4; stage++)
		vita_native_sampler(&native.samplers[stage], D3DTADDRESS_WRAP, D3DTEXF_LINEAR, FALSE);
	native.vertex_values = (float const (*)[4])texture_transform_constants;
	native.vertex_value_count = 3;

	rasterizer_vita_draw_dynamic_triangles(
		&native,
		dynamic_triangle_buffer_index,
		first_triangle_index,
		triangle_count,
		vertex_buffer,
		NULL);
	if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_enabled)
	{
		rasterizer_frame_statistics.diffuse_texture_dynamic_draw_count++;
		rasterizer_frame_statistics.diffuse_texture_dynamic_triangle_count += triangle_count;
		rasterizer_frame_statistics.diffuse_texture_dynamic_vertex_count +=
			rasterizer_frame_statistics_count_dynamic_vertices(
				dynamic_triangle_buffer_index,
				first_triangle_index,
				triangle_count);
	}
	return TRUE;
}
