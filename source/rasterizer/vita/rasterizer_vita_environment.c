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
self-illuminated shaders (its full tier's relief is native since
perf/h2-render-cost: HALO_NATIVE_H2_RELIEF), a self-illumination
map's far-reaching coordinates, the lightmap's bump off, an alpha test
other than GREATER, a stage whose texture is a render target or linear.
*/

/* ---------- headers */

#include "rasterizer/vita/rasterizer_vita_programs.h"

/* (the diffuse pass's variant: the merged pass's program takes it) */
struct vita_diffuse_variant
{
	short type, detail_function, micro_detail_function;
	unsigned long wrapped_stages;
};

/* ---------- the merged passes (1b, HALO_NATIVE_MERGED)

The lightmap pass and the diffuse texture pass drawn as one where nothing
draws on a surface between them. The lightmap pass's draws are held from
the worker (halo_native_hold_begin) and made as pairs - the lightmap draw,
and a copy that draws nothing. What draws on the structure between the two
passes - the objects' shadows (structure_render_shadow), the dynamic lights
(structure_render_diffuse_light), the light and alpha-tested decals (any:
every surface) - marks its surfaces (structure_render.c). At the diffuse
pass each run is split by its surfaces: the marked keep the lightmap draw
and get their diffuse draw as before; the others are drawn once by the copy
with the merged program - the lightmap's colour as the pass leaves it in the
8-bit target (rounded to 8 bits), times the diffuse program's colour as the
pass's blend takes it (rounded to 8 bits too: the blend's source in an
8-bit target) and multiplies (each product rounded to 8 bits) (DESTCOLOR, ZERO; a Halo 2 level's doubling DESTCOLOR,
SRCCOLOR), alpha likewise when the pass writes alpha, the lightmap's when
not. A hold the ring cannot take, or a run the diffuse pass would not draw
natively, stays as the two passes. */

#define VITA_MERGE_RUNS 1536
#define VITA_MERGE_INDICES (3 * 32768)

struct vita_merge_run
{
	unsigned long handles[2];
	long dynamic_triangle_buffer_index, first_triangle_index, triangle_count;
	struct shader const *shader;
	struct shader_environment_definition *shader_environment;
	short bitmap_index;
	short kind;
	boolean alpha_tested, bump_wrapped;
	struct vertex_buffer const *vertex_buffer;
	unsigned long packed_mask;
	struct halo_native_sampler samplers[4];
	unsigned long stage_mask;
	real lightmap_vertex[3][4];
	real lightmap_fragment[9][4];
	unsigned long lightmap_fragment_count;
	/* (the resolve's) */
	boolean merged;
	unsigned short const *touched_indices;
	long touched_index_count;
};

static struct
{
	boolean active;
	long run_count, diffuse_cursor;
	long indices_used;
	/* (statistics: runs merged whole, in part, kept, triangles merged) */
	unsigned long merged_runs, split_runs, kept_runs, merged_triangles, kept_triangles, frames;
	struct vita_merge_run runs[VITA_MERGE_RUNS];
	unsigned short indices[VITA_MERGE_INDICES];
	unsigned short scratch[VITA_MERGE_INDICES];
} vita_merge;

/* (rasterizer_xbox_draw_primitives.c, rasterizer_vita_draw_primitives.c) */
boolean rasterizer_vita_draw_dynamic_triangles_pair(struct halo_native_draw const *native,
	long dynamic_triangle_buffer_index, long first_triangle_index, long triangle_count,
	struct vertex_buffer const *vertex_buffer0, struct vertex_buffer const *vertex_buffer1, unsigned long handles[2]);


static struct vita_merge_run const *vita_merge_run_find(long dynamic_triangle_buffer_index, long first_triangle_index,
	long triangle_count);
/* (the drawing of the lightmap and diffuse runs: rasterizer_vita_draw_primitives.c) */
boolean rasterizer_vita_draw_triangle_list(struct halo_native_draw const *native, unsigned short const *indices,
	long index_count, struct vertex_buffer const *vertex_buffer0, struct vertex_buffer const *vertex_buffer1);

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
	/* (perf/h2-render-cost) a Halo 2 level's lightmap on the full tier, its
	relief (h2_material_lightmap_program's four combiners) */
	_vita_lightmap_halo2_relief,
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

/* the program's pieces, each written into text at *length: the vertex
program's inputs, its outputs (each ending ",\n"), its code after the
position; the fragment program's inputs and its code, which leaves the
colour (before the final saturate) in result. The lightmap pass's program
puts them together, and the merged pass's with the diffuse pass's */
static void vita_lightmap_vertex_inputs(char *text, int size, int *length, short kind, boolean alpha_tested)
{
	boolean bumped = kind != _vita_lightmap_halo2_cheap;

	if (bumped)
		*length += snprintf(text + *length, size - *length, "\tfloat4 v1_in,\n\tfloat4 v2_in,\n\tfloat4 v3_in,\n\tfloat4 v7_in,\n");
	if (bumped || alpha_tested)
		*length += snprintf(text + *length, size - *length, "\tfloat4 v4_in,\n");
	*length += snprintf(text + *length, size - *length, "\tfloat4 v8_in,\n");
}

static void vita_lightmap_vertex_outputs(char *text, int size, int *length, short kind, boolean alpha_tested)
{
	boolean bumped = kind != _vita_lightmap_halo2_cheap;

	if (bumped)
		*length += snprintf(text + *length, size - *length, "\tout float4 out_d0 : COLOR0,\n");
	if (bumped || alpha_tested)
		*length += snprintf(text + *length, size - *length, "\tout float2 out_t0 : TEXCOORD0,\n");
	if (kind == _vita_lightmap_self_illuminated)
		*length += snprintf(text + *length, size - *length, "\tout float2 out_t1 : TEXCOORD1,\n");
	*length += snprintf(text + *length, size - *length, "\tout float2 out_t2 : TEXCOORD2,\n");
	if (bumped)
		*length += snprintf(text + *length, size - *length, "\tout float3 out_t3 : TEXCOORD3,\n");
}

/* (the inputs' conversions, then the code after the position) */
static void vita_lightmap_vertex_conversions(char *text, int size, int *length, short kind, boolean alpha_tested,
	unsigned long packed)
{
	boolean bumped = kind != _vita_lightmap_halo2_cheap;

	if (bumped)
	{
		vita_native_input(text, size, length, 1, packed);
		vita_native_input(text, size, length, 2, packed);
		vita_native_input(text, size, length, 3, packed);
		vita_native_input(text, size, length, 7, packed);
	}
	if (bumped || alpha_tested)
		vita_native_input(text, size, length, 4, 0);
	vita_native_input(text, size, length, 8, 0);
}

static void vita_lightmap_vertex_body(char *text, int size, int *length, short kind, boolean alpha_tested)
{
	boolean bumped = kind != _vita_lightmap_halo2_cheap;

	if (bumped)
	{
		*length += snprintf(text + *length, size - *length,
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
	if (bumped || alpha_tested)
	{
		*length += snprintf(text + *length, size - *length,
			"\tfloat4 r5 = float4(0.0);\n"
			"\tr5.x = float4(dot(v4.xyz, cB[1].xyz) + cB[1].w).x;\n"
			"\tr5.y = float4(dot(v4.xyz, cB[2].xyz) + cB[2].w).y;\n"
			"\tout_t0 = (r5.xyzw * cB[0].xyyy).xy;\n");
		if (kind == _vita_lightmap_self_illuminated)
			*length += snprintf(text + *length, size - *length, "\tout_t1 = (r5.xyzw * cB[0].zzzz).xy;\n");
	}
	*length += snprintf(text + *length, size - *length, "\tout_t2 = v8.xy;\n");
}

static void vita_lightmap_fragment_inputs(char *text, int size, int *length, short kind, boolean alpha_tested)
{
	boolean bumped = kind != _vita_lightmap_halo2_cheap;
	boolean illuminated = kind == _vita_lightmap_self_illuminated;
	boolean reads_bump = bumped || alpha_tested;

	if (bumped)
		*length += snprintf(text + *length, size - *length, "\tfloat4 xD0 : COLOR0,\n");
	if (reads_bump)
		*length += snprintf(text + *length, size - *length, "\tfloat2 xT0 : TEXCOORD0,\n");
	if (illuminated)
		*length += snprintf(text + *length, size - *length, "\tfloat2 xT1 : TEXCOORD1,\n");
	*length += snprintf(text + *length, size - *length, "\tfloat2 xT2 : TEXCOORD2,\n");
	if (bumped)
		*length += snprintf(text + *length, size - *length, "\tfloat3 xT3 : TEXCOORD3,\n");
	if (reads_bump)
		*length += snprintf(text + *length, size - *length, "\tuniform sampler2D tex0,\n");
	if (illuminated)
		*length += snprintf(text + *length, size - *length, "\tuniform sampler2D tex1,\n");
	*length += snprintf(text + *length, size - *length, "\tuniform sampler2D tex2,\n");
	if (bumped)
		*length += snprintf(text + *length, size - *length, "\tuniform samplerCUBE tex3,\n");
}

static void vita_lightmap_fragment_body(char *fragment, int size, int *length, short kind, boolean alpha_tested,
	boolean bump_wrapped)
{
	boolean bumped = kind != _vita_lightmap_halo2_cheap;
	boolean illuminated = kind == _vita_lightmap_self_illuminated;
	boolean reads_bump = bumped || alpha_tested;
	char fetch[160];
	int f = *length;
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
	else if (kind == _vita_lightmap_halo2_relief)
	{
		/* (h2_material_lightmap_program, full tier: the device's translation
		of its four combiners - nv2a_psh_cg.c - with the terms the program
		makes zero or one left out) combiner 0: r1.rgb = clamp(dot(expand(t0),
		expand(t3))), r0.a = expand(t3.b); 1: r1.a = clamp(r1.b - r0.a); 2:
		r1.a = clamp(v0.a * r1.a * relief); 3: r0.rgb = clamp(t2 + t2 * r1.a);
		the final: clamp(r0, 0, 1) * c, alpha t0.a */
		int relief = h2_material_level_relief();

		f += snprintf(fragment + f, size - f,
			"\thalf4 v0 = xD0;\n"
			"\thalf4 t3 = texCUBE(tex3, (xT3).xyz);\n"
			"\thalf4 r0 = half4(0.0, 0.0, 0.0, t0.a);\n"
			"\thalf4 r1 = half4(0.0);\n"
			"\t{\n"
			"\t\thalf3 cA = (2.0h * t0.rgb - 1.0h);\n"
			"\t\thalf3 cB = (2.0h * t3.rgb - 1.0h);\n"
			"\t\thalf3 cAB = (half3)(dot(cA, cB));\n"
			"\t\tcAB = clamp((cAB), -1.0h, 1.0h);\n"
			"\t\thalf aA = (2.0h * t3.b - 1.0h);\n"
			"\t\thalf aB = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aAB = aA * aB;\n"
			"\t\tr1.rgb = cAB;\n"
			"\t\tr0.a = aAB;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf aA = (r1.b);\n"
			"\t\thalf aB = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aC = (-r0.a);\n"
			"\t\thalf aD = (1.0h - half4(0.0h).b);\n"
			"\t\thalf aAB = aA * aB;\n"
			"\t\thalf aCD = aC * aD;\n"
			"\t\thalf aSUM = aAB + aCD;\n"
			"\t\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
			"\t\tr1.a = aSUM;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf aA = (v0.a);\n"
			"\t\thalf aB = (r1.a);\n"
			"\t\thalf aAB = aA * aB;\n"
			"\t\taAB = clamp((%s), -1.0h, 1.0h);\n"
			"\t\tr1.a = aAB;\n"
			"\t}\n"
			"\t{\n"
			"\t\thalf3 cA = (t2.rgb);\n"
			"\t\thalf3 cB = (1.0h - half4(0.0h).rgb);\n"
			"\t\thalf3 cC = (t2.rgb);\n"
			"\t\thalf3 cD = ((float3)(r1.a));\n"
			"\t\thalf3 cAB = cA * cB;\n"
			"\t\thalf3 cCD = cC * cD;\n"
			"\t\thalf3 cSUM = cAB + cCD;\n"
			"\t\tcSUM = clamp((cSUM), -1.0h, 1.0h);\n"
			"\t\tr0.rgb = cSUM;\n"
			"\t}\n"
			"\thalf3 fA = clamp(r0.rgb, 0.0h, 1.0h);\n"
			"\thalf3 fB = (fuA[0].rgb);\n"
			"\thalf4 result = half4(fA * fB, (t0.a));\n",
			relief >= 4 ? "aAB * 4.0h" : relief >= 2 ? "aAB * 2.0h" : "aAB");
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
	*length = f;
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
	unsigned long program_packed = packed_mask & ((1UL << 1) | (1UL << 2) | (1UL << 3) | (1UL << 7));
	boolean illuminated = kind == _vita_lightmap_self_illuminated;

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
	vita_lightmap_vertex_inputs(vertex, size, &v, kind, alpha_tested);
	v += snprintf(vertex + v, size - v, "%s\tout float4 out_position : POSITION,\n", vita_native_vertex_uniforms);
	vita_lightmap_vertex_outputs(vertex, size, &v, kind, alpha_tested);
	if (v >= 2)
		v -= 2;
	v += snprintf(vertex + v, size - v, ")\n{\n");
	vita_native_input(vertex, size, &v, 0, 0);
	vita_lightmap_vertex_conversions(vertex, size, &v, kind, alpha_tested, program_packed);
	v += snprintf(vertex + v, size - v, "%s", vita_native_vertex_position);
	vita_lightmap_vertex_body(vertex, size, &v, kind, alpha_tested);
	v += snprintf(vertex + v, size - v, "%s}\n", vita_native_vertex_position_end);

	/* the fragment program */
	f += snprintf(fragment + f, size - f, "float4 main(\n");
	vita_lightmap_fragment_inputs(fragment, size, &f, kind, alpha_tested);
	f += snprintf(fragment + f, size - f, "\tuniform float4 fuA[%d] : BUFFER[0]) : COLOR\n{\n", illuminated ? 9 : 2);
	vita_lightmap_fragment_body(fragment, size, &f, kind, alpha_tested, bump_wrapped);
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
			kind == _vita_lightmap_halo1 ? "bumped" : illuminated ? "self-illuminated" : kind == _vita_lightmap_halo2_relief ? "halo2 relief" :
			"halo2 cheap", alpha_tested ? " alpha tested" : "",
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

/* (perf/h2-render-cost) HALO_NATIVE_H2_RELIEF: a Halo 2 level's full-tier
lightmap (its relief) drawn natively when the lightmap pass is (default 1) -
so the merged pass reaches Halo 2's levels at their default tier */
static boolean vita_native_h2_relief_enabled(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int on = -1;

	if (on < 0 || seen != halo_settings_generation)
	{
		char const *setting = getenv("HALO_NATIVE_H2_RELIEF");

		seen = halo_settings_generation;
		on = !setting || !*setting || atoi(setting) != 0;
	}
	return on > 0;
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
	boolean bump_wrapped;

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
		kind = h2_materials_tier() != _h2_materials_cheap && (h2_extension->flags & _h2_material_relative_bump_bit) ?
			_vita_lightmap_halo2_relief : _vita_lightmap_halo2_cheap;
		/* (HALO_NATIVE_H2_RELIEF=0: the full tier's relief the Direct3D way, as before) */
		if (kind == _vita_lightmap_halo2_relief && !vita_native_h2_relief_enabled())
			return FALSE;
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

	bump_wrapped = halo_native_wrap_stage(bump_extent) != 0;
	program = vita_lightmap_program(kind, alpha_tested, bump_wrapped, halo_native_declaration_packed_mask());
	if (!program || !halo_native_program_usable(program))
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

	{
		/* (the merged passes: the draw held as a pair, its run kept for the
		diffuse pass's resolve) */
		unsigned long handles[2];
		struct vita_merge_run *run = &vita_merge.runs[vita_merge.run_count];

		if (vita_merge.active && halo_native_hold_intact() && vita_merge.run_count < VITA_MERGE_RUNS &&
			rasterizer_vita_draw_dynamic_triangles_pair(&native, dynamic_triangle_buffer_index, first_triangle_index,
				triangle_count, vertex_buffer, vertex_buffer + 1, handles))
		{
			if (handles[0] && handles[1])
			{
				int stage;

				vita_merge.run_count++;
				run->handles[0] = handles[0];
				run->handles[1] = handles[1];
				run->dynamic_triangle_buffer_index = dynamic_triangle_buffer_index;
				run->first_triangle_index = first_triangle_index;
				run->triangle_count = triangle_count;
				run->shader = shader;
				run->shader_environment = shader_environment;
				run->bitmap_index = bitmap_index;
				run->kind = kind;
				run->alpha_tested = alpha_tested;
				run->bump_wrapped = bump_wrapped;
				run->vertex_buffer = vertex_buffer;
				run->packed_mask = program->packed_mask;
				run->stage_mask = native.stage_mask;
				for (stage = 0; stage < 4; stage++)
					run->samplers[stage] = native.samplers[stage];
				csmemcpy(run->lightmap_vertex, texture_transform_constants, sizeof(run->lightmap_vertex));
				csmemcpy(run->lightmap_fragment, fragment_values, sizeof(run->lightmap_fragment));
				run->lightmap_fragment_count = native.fragment_value_count;
				run->merged = FALSE;
				run->touched_indices = NULL;
				run->touched_index_count = 0;
			}
		}
		else
		{
			rasterizer_vita_draw_dynamic_triangles(
				&native,
				dynamic_triangle_buffer_index,
				first_triangle_index,
				triangle_count,
				vertex_buffer,
				vertex_buffer + 1);
		}
	}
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

/* the diffuse pass's pieces (as the lightmap pass's): the vertex code
after the position, its texture coordinates out_t<out>..out_t<out + 3> from
cB[cb]..cB[cb + 2]; the fragment code, its stages tex<offset>.. read through
xT<offset>.., leaving the colour in result */
static void vita_diffuse_vertex_body(char *text, int size, int *length, int cb, int out)
{
	*length += snprintf(text + *length, size - *length,
		"\tfloat4 r10 = float4(0.0);\n"
		"\tr10.x = float4(dot(v4.xyz, cB[%d].xyz) + cB[%d].w).x;\n"
		"\tr10.y = float4(dot(v4.xyz, cB[%d].xyz) + cB[%d].w).y;\n"
		"\tout_t%d = r10.xy;\n"
		"\tout_t%d = (r10.xyzw * cB[%d].xyyy).xy;\n"
		"\tout_t%d = (r10.xyzw * cB[%d].zwww).xy;\n"
		"\tout_t%d.x = (r10.xyzw * cB[%d].zzzz).x;\n"
		"\tout_t%d.y = (r10.xyzw * cB[%d].zzzz).y;\n",
		cb + 1, cb + 1, cb + 2, cb + 2, out, out + 1, cb, out + 2, cb, out + 3, cb + 1, out + 3, cb + 2);
}

static void vita_diffuse_fragment_body(char *fragment, int size, int *length, short type, short detail_function,
	short micro_detail_function, unsigned long wrapped_stages, int offset)
{
	char fetch[160];
	int f = *length, stage;
	/* stage 1's result may be negative (double biased add): stage 2 reads
	it through max(r0, 0) */
	boolean stage1_signed = detail_function == _detail_map_function_double_biased_add;
	char const *r0_input = stage1_signed ? "max(r0.rgb, 0.0h)" : "(r0.rgb)";

	for (stage = 0; stage < 4; stage++)
	{
		vita_native_fetch(fetch, sizeof(fetch), stage + offset, (wrapped_stages & (1UL << stage)) != 0);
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
	/* the final combiner: r0 (clamped to 0..1 where it can be negative),
	alpha r0.a */
	f += snprintf(fragment + f, size - f, "\thalf4 result = half4(%s, (r0.a));\n",
		micro_detail_function == _detail_map_function_double_biased_add ? "clamp(r0.rgb, 0.0h, 1.0h)" : "(r0.rgb)");
	*length = f;
}

static struct halo_native_program *vita_diffuse_program(
	short type,
	short detail_function,
	short micro_detail_function,
	unsigned long wrapped_stages)
{
	long variant = ((type * NUMBER_OF_DETAIL_MAP_FUNCTIONS + detail_function) * NUMBER_OF_DETAIL_MAP_FUNCTIONS +
		micro_detail_function) * 8 + (long)((wrapped_stages >> 1) & 7);
	char *vertex, *fragment;
	int v = 0, f = 0;
	int const size = 4096;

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
	v += snprintf(vertex + v, size - v, "%s", vita_native_vertex_position);
	vita_diffuse_vertex_body(vertex, size, &v, 0, 0);
	v += snprintf(vertex + v, size - v, "%s}\n", vita_native_vertex_position_end);

	/* the fragment program */
	f += snprintf(fragment + f, size - f,
		"float4 main(\n\tfloat2 xT0 : TEXCOORD0,\n\tfloat2 xT1 : TEXCOORD1,\n\tfloat2 xT2 : TEXCOORD2,\n"
		"\tfloat2 xT3 : TEXCOORD3,\n\tuniform sampler2D tex0,\n\tuniform sampler2D tex1,\n\tuniform sampler2D tex2,\n"
		"\tuniform sampler2D tex3) : COLOR\n{\n");
	vita_diffuse_fragment_body(fragment, size, &f, type, detail_function, micro_detail_function, wrapped_stages, 0);
	f += snprintf(fragment + f, size - f, "\treturn saturate(result);\n}\n");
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


/* the diffuse texture pass's draw made ready: the vertex declaration and
the stages' textures set on the device as the Direct3D draw sets them, the
program and the per-draw values (values) in native; FALSE when the draw is
not native (the Direct3D way) */
static boolean vita_diffuse_prepare(
	struct shader const *shader,
	struct shader_environment_definition *shader_environment,
	short bitmap_index,
	struct vertex_buffer const *vertex_buffer,
	struct halo_native_draw *native,
	real values[3][4],
	struct vita_diffuse_variant *variant)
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
	if (!program || !halo_native_program_usable(program))
		return FALSE;
	csmemcpy(values, texture_transform_constants, sizeof(texture_transform_constants));
	csmemset(native, 0, sizeof(*native));
	native->program = program;
	native->stage_mask = 0xF;
	for (stage = 0; stage < 4; stage++)
		vita_native_sampler(&native->samplers[stage], D3DTADDRESS_WRAP, D3DTEXF_LINEAR, FALSE);
	native->vertex_values = (float const (*)[4])values;
	native->vertex_value_count = 3;
	if (variant)
	{
		variant->type = type;
		variant->detail_function = detail_function;
		variant->micro_detail_function = micro_detail_function;
		variant->wrapped_stages = wrapped_stages;
	}
	return TRUE;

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
	struct halo_native_draw native;
	real values[3][4];
	/* (a run the merged pass drew: only its triangles that something drew
	on in between, rasterizer_vita_merge_resolve) */
	struct vita_merge_run const *run = vita_merge_run_find(dynamic_triangle_buffer_index, first_triangle_index, triangle_count);

	/* (a run merged whole: nothing left to draw, nothing to make ready) */
	if (run && run->merged && !run->touched_index_count)
		return TRUE;
	if (!vita_diffuse_prepare(shader, shader_environment, bitmap_index, vertex_buffer, &native, values, NULL))
	{
		/* (never for a merged run: its diffuse was made ready the same way
		at the resolve; were it not now, the merged draw has it) */
		return run && run->merged;
	}
	{
		if (run && run->merged)
		{
			if (run->touched_index_count)
				rasterizer_vita_draw_triangle_list(&native, run->touched_indices, run->touched_index_count, vertex_buffer, NULL);
		}
		else
		{
			rasterizer_vita_draw_dynamic_triangles(
				&native,
				dynamic_triangle_buffer_index,
				first_triangle_index,
				triangle_count,
				vertex_buffer,
				NULL);
		}
	}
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

static struct vita_merge_run const *vita_merge_run_find(
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count)
{
	long n;

	if (!vita_merge.run_count)
		return NULL;
	/* (the diffuse pass's runs come in the lightmap pass's order) */
	for (n = 0; n < vita_merge.run_count; n++)
	{
		long index = (vita_merge.diffuse_cursor + n) % vita_merge.run_count;
		struct vita_merge_run const *run = &vita_merge.runs[index];

		if (run->dynamic_triangle_buffer_index == dynamic_triangle_buffer_index &&
			run->first_triangle_index == first_triangle_index && run->triangle_count == triangle_count)
		{
			vita_merge.diffuse_cursor = index + 1;
			return run;
		}
	}
	return NULL;
}

/* (render.c render_window) the window is the primary target's: the merged
passes draw nowhere else (a mirror's or a texture camera's window keeps the
two passes) */
int halo_render_window_primary = 1;

static void vita_native_all_variants(void);

/* (structure_render_lightmaps, before its pass) */
void rasterizer_vita_merge_begin(
	void)
{
	vita_native_all_variants();
	vita_merge.run_count = 0;
	vita_merge.diffuse_cursor = 0;
	vita_merge.indices_used = 0;
	vita_merge.active = halo_render_window_primary && halo_native_pass_enabled(_halo_native_environment_merged) &&
		halo_native_pass_enabled(_halo_native_environment_lightmap) &&
		halo_native_pass_enabled(_halo_native_environment_diffuse) &&
		rasterizer_debug_options.drawing_mode == _rasterizer_drawing_mode_normal &&
		rasterizer_debug_options.draw_environment_lightmaps && rasterizer_debug_options.draw_environment_textures;
	if (vita_merge.active)
		halo_native_hold_begin();
}

/* the merged program for a lightmap and a diffuse variant */
struct vita_merged_key
{
	short kind;
	boolean alpha_tested, bump_wrapped, overbright, alpha_written;
	unsigned long packed;
	struct vita_diffuse_variant diffuse;
};

#define VITA_MERGED_PROGRAMS 512

static struct
{
	long count;
	struct vita_merged_key keys[VITA_MERGED_PROGRAMS];
	struct halo_native_program *programs[VITA_MERGED_PROGRAMS];
} vita_merged_programs;

static struct halo_native_program *vita_merged_program(
	struct vita_merged_key const *key)
{
	char *vertex, *fragment;
	int v = 0, f = 0, stage;
	int const size = 12288;
	boolean illuminated = key->kind == _vita_lightmap_self_illuminated;
	boolean lightmap_reads_texcoord = key->kind != _vita_lightmap_halo2_cheap || key->alpha_tested;
	long index;

	for (index = 0; index < vita_merged_programs.count; index++)
		if (!memcmp(&vita_merged_programs.keys[index], key, sizeof(*key)))
			return vita_merged_programs.programs[index];
	if (vita_merged_programs.count >= VITA_MERGED_PROGRAMS)
		return NULL;
	vertex = (char *)malloc(size);
	fragment = (char *)malloc(size);
	if (!vertex || !fragment)
	{
		free(vertex);
		free(fragment);
		return NULL;
	}
	/* the vertex program: the lightmap pass's, and the diffuse pass's
	coordinates out_t4..out_t7 from its values cB[3..5] */
	v += snprintf(vertex + v, size - v, "%svoid main(\n\tfloat4 v0_in,\n", vita_native_vertex_header);
	vita_lightmap_vertex_inputs(vertex, size, &v, key->kind, key->alpha_tested);
	if (!lightmap_reads_texcoord)
		v += snprintf(vertex + v, size - v, "\tfloat4 v4_in,\n");
	v += snprintf(vertex + v, size - v,
		"\tuniform float4 cA[12] : BUFFER[0],\n\tuniform float4 vm[3] : BUFFER[1],\n\tuniform float4 cB[6] : BUFFER[2],\n"
		"\tuniform float4 cC2[32] : BUFFER[4],\n\tout float4 out_position : POSITION,\n");
	vita_lightmap_vertex_outputs(vertex, size, &v, key->kind, key->alpha_tested);
	v += snprintf(vertex + v, size - v, "\tout float2 out_t4 : TEXCOORD4,\n\tout float2 out_t5 : TEXCOORD5,\n"
		"\tout float2 out_t6 : TEXCOORD6,\n\tout float2 out_t7 : TEXCOORD7)\n{\n");
	vita_native_input(vertex, size, &v, 0, 0);
	vita_lightmap_vertex_conversions(vertex, size, &v, key->kind, key->alpha_tested, key->packed);
	if (!lightmap_reads_texcoord)
		vita_native_input(vertex, size, &v, 4, 0);
	v += snprintf(vertex + v, size - v, "%s", vita_native_vertex_position);
	vita_lightmap_vertex_body(vertex, size, &v, key->kind, key->alpha_tested);
	vita_diffuse_vertex_body(vertex, size, &v, 3, 4);
	v += snprintf(vertex + v, size - v, "%s}\n", vita_native_vertex_position_end);

	/* the fragment program */
	f += snprintf(fragment + f, size - f, "float4 main(\n");
	vita_lightmap_fragment_inputs(fragment, size, &f, key->kind, key->alpha_tested);
	for (stage = 4; stage < 8; stage++)
		f += snprintf(fragment + f, size - f, "\tfloat2 xT%d : TEXCOORD%d,\n", stage, stage);
	for (stage = 4; stage < 8; stage++)
		f += snprintf(fragment + f, size - f, "\tuniform sampler2D tex%d,\n", stage);
	f += snprintf(fragment + f, size - f, "\tuniform float4 fuA[%d] : BUFFER[0]) : COLOR\n{\n\thalf4 lm;\n\t{\n",
		illuminated ? 9 : 2);
	vita_lightmap_fragment_body(fragment, size, &f, key->kind, key->alpha_tested, key->bump_wrapped);
	f += snprintf(fragment + f, size - f, "\tlm = result;\n\t}\n");
	if (key->alpha_tested)
		f += snprintf(fragment + f, size - f, "\tif (!(floor(saturate((float)lm.a) * 255.0 + 0.5) > fuA[%d].x)) discard;\n",
			illuminated ? 8 : 1);
	f += snprintf(fragment + f, size - f, "\thalf4 df;\n\t{\n");
	vita_diffuse_fragment_body(fragment, size, &f, key->diffuse.type, key->diffuse.detail_function,
		key->diffuse.micro_detail_function, key->diffuse.wrapped_stages, 4);
	/* the lightmap pass's colour as its 8-bit target keeps it, times the
	diffuse pass's as its blend does (doubled: a Halo 2 level's overbright
	pass, its alpha - the specular mask - multiplied once, as the device's
	blend_alpha_single blends it) */
	f += snprintf(fragment + f, size - f,
		"\tdf = result;\n\t}\n"
		"\tfloat4 dst = floor(saturate((float4)lm) * 255.0 + 0.5) / 255.0;\n"
		"\tfloat4 src = floor(saturate((float4)df) * 255.0 + 0.5) / 255.0;\n"
		"\tfloat4 o;\n"
		"\to.rgb = %s;\n"
		"\to.a = %s;\n"
		"\treturn %s;\n}\n",
		key->overbright ? "floor(src.rgb * dst.rgb * 255.0 + 0.5) / 255.0 * 2.0" : "src.rgb * dst.rgb",
		!key->alpha_written ? "dst.a" : "src.a * dst.a",
		key->overbright ? "saturate(o)" : "o");
	if (v >= size - 1 || f >= size - 1)
	{
		free(vertex);
		free(fragment);
		return NULL;
	}
	{
		static char names[VITA_MERGED_PROGRAMS][96];

		snprintf(names[vita_merged_programs.count], sizeof(names[0]), "merged %s%s%s + diffuse %d/%d/%d/%lx%s%s",
			key->kind == _vita_lightmap_halo1 ? "bumped" : illuminated ? "self-illuminated" :
				key->kind == _vita_lightmap_halo2_relief ? "halo2 relief" : "halo2 cheap",
			key->alpha_tested ? " alpha tested" : "", key->bump_wrapped ? " wrapped" : "", key->diffuse.type,
			key->diffuse.detail_function, key->diffuse.micro_detail_function, key->diffuse.wrapped_stages,
			key->overbright ? " doubled" : "", key->alpha_written ? "" : " (rgb)");
		vita_merged_programs.programs[vita_merged_programs.count] =
			vita_native_program_make(names[vita_merged_programs.count], vertex, fragment, key->packed);
	}
	if (!vita_merged_programs.programs[vita_merged_programs.count])
	{
		free(vertex);
		free(fragment);
		return NULL;
	}
	vita_merged_programs.keys[vita_merged_programs.count] = *key;
	return vita_merged_programs.programs[vita_merged_programs.count++];
}

/* (the gxm-null harness, for the pack: HALO_NATIVE_ALL_VARIANTS=1) every
variant of the pass-1 programs asked for once - the lightmap's kinds, alpha
test, wrapped bump and packed normals (none, Halo CE's compressed vertices'),
the diffuse pass's types, functions and wrapped stages, the fog's - and the
merged pass's for unwrapped coordinates, so HALO_SHADER_COLLECT has them
all, not only those a tour draws */
static void vita_native_all_variants(
	void)
{
	static int done = -1;
	short kind, type, detail, micro;
	int alpha, wrapped, packed;
	unsigned long stages;

	if (done < 0)
		done = !(getenv("HALO_NATIVE_ALL_VARIANTS") && atoi(getenv("HALO_NATIVE_ALL_VARIANTS")) != 0);
	if (done)
		return;
	done = 1;
	for (kind = 0; kind < NUMBER_OF_VITA_LIGHTMAP_KINDS; kind++)
		for (alpha = 0; alpha < 2; alpha++)
			for (wrapped = 0; wrapped < 2; wrapped++)
				for (packed = 0; packed < 2; packed++)
				{
					struct halo_native_program *program = vita_lightmap_program(kind, alpha, wrapped, packed ? 0x8eUL : 0);

					if (program)
						halo_native_program_usable(program);
				}
	for (type = 0; type < NUMBER_OF_SHADER_ENVIRONMENT_TYPES; type++)
		for (detail = 0; detail < NUMBER_OF_DETAIL_MAP_FUNCTIONS; detail++)
			for (micro = 0; micro < NUMBER_OF_DETAIL_MAP_FUNCTIONS; micro++)
			{
				for (stages = 0; stages < 16; stages += 2)
				{
					struct halo_native_program *program = vita_diffuse_program(type, detail, micro, stages);

					if (program)
						halo_native_program_usable(program);
				}
				for (kind = 0; kind < NUMBER_OF_VITA_LIGHTMAP_KINDS; kind++)
					for (alpha = 0; alpha < 2; alpha++)
						for (packed = 0; packed < 2; packed++)
						{
							struct vita_merged_key key;
							struct halo_native_program *program;

							csmemset(&key, 0, sizeof(key));
							key.kind = kind;
							key.alpha_tested = alpha;
							key.packed = packed ? 0x8eUL : 0;
							key.overbright = kind == _vita_lightmap_halo2_cheap || kind == _vita_lightmap_halo2_relief;
							key.alpha_written = rasterizer_debug_options.environment_specular_mask_enabled;
							key.diffuse.type = type;
							key.diffuse.detail_function = detail;
							key.diffuse.micro_detail_function = micro;
							if ((program = vita_merged_program(&key)) != NULL)
								halo_native_program_usable(program);
						}
			}
}

/* (structure_render_diffuse_texture, before its pass) the held runs split
and merged; partition writes a run's triangles' indices (three each) into
touched or untouched by whether something drew on its surface */
void rasterizer_vita_merge_resolve(
	void (*partition)(long first_triangle_index, long triangle_count, unsigned short *touched, long *touched_count,
		unsigned short *untouched, long *untouched_count))
{
	long run_index;
	boolean overbright = h2_lighting_overbright();
	boolean alpha_written = rasterizer_debug_options.environment_specular_mask_enabled;

	void halo_render_subphase_begin(int id, const char *name);
	void halo_render_subphase_end(int id);

	if (!vita_merge.active)
		return;
	halo_render_subphase_begin(47, "merge_resolve");
	vita_merge.frames++;
	for (run_index = 0; run_index < vita_merge.run_count; run_index++)
	{
		struct vita_merge_run *run = &vita_merge.runs[run_index];
		struct halo_native_draw diffuse, merged;
		real diffuse_values[3][4];
		real merged_vertex[6][4];
		struct vita_diffuse_variant variant;
		struct vita_merged_key key;
		struct halo_native_program *program;
		unsigned short *touched = vita_merge.indices + vita_merge.indices_used;
		long touched_count = 0, untouched_count = 0;
		int stage;

		run->merged = FALSE;
		if (!halo_native_hold_intact() || !run->handles[1] ||
			vita_merge.indices_used + run->triangle_count * 3 > VITA_MERGE_INDICES)
		{
			vita_merge.kept_runs++;
			continue;
		}
		{
			void structure_render_merge_run_buffer(long dynamic_triangle_buffer_index);

			structure_render_merge_run_buffer(run->dynamic_triangle_buffer_index);
		}
		partition(run->first_triangle_index, run->triangle_count, touched, &touched_count, vita_merge.scratch,
			&untouched_count);
		/* (untouched_count without the lists: the run untouched whole - its
		own indices, nothing copied) */
		if (!untouched_count)
		{
			vita_merge.kept_runs++;
			vita_merge.kept_triangles += run->triangle_count;
			continue;
		}
		if (!vita_diffuse_prepare(run->shader, run->shader_environment, run->bitmap_index, run->vertex_buffer, &diffuse,
			diffuse_values, &variant))
		{
			vita_merge.kept_runs++;
			continue;
		}
		csmemset(&key, 0, sizeof(key));
		key.kind = run->kind;
		key.alpha_tested = run->alpha_tested;
		key.bump_wrapped = run->bump_wrapped;
		key.overbright = overbright;
		key.alpha_written = alpha_written;
		key.packed = run->packed_mask;
		key.diffuse = variant;
		program = vita_merged_program(&key);
		if (!program || !halo_native_program_usable(program))
		{
			vita_merge.kept_runs++;
			continue;
		}
		csmemset(&merged, 0, sizeof(merged));
		merged.program = program;
		merged.stage_mask = run->stage_mask | 0xF0;
		for (stage = 0; stage < 4; stage++)
		{
			merged.samplers[stage] = run->samplers[stage];
			merged.samplers[stage + 4] = diffuse.samplers[stage];
		}
		csmemcpy(merged_vertex[0], run->lightmap_vertex, sizeof(run->lightmap_vertex));
		csmemcpy(merged_vertex[3], diffuse_values, sizeof(diffuse_values));
		merged.vertex_values = (float const (*)[4])merged_vertex;
		merged.vertex_value_count = 6;
		merged.fragment_values = (float const (*)[4])run->lightmap_fragment;
		merged.fragment_value_count = run->lightmap_fragment_count;
		/* the copy draws the untouched triangles merged, the lightmap draw
		the touched (none: nothing) */
		if (!halo_native_patch(run->handles[1], &merged, TRUE, touched_count ? vita_merge.scratch : NULL,
			(unsigned long)untouched_count * 3))
		{
			vita_merge.kept_runs++;
			continue;
		}
		if (!halo_native_patch(run->handles[0], NULL, FALSE, touched, (unsigned long)touched_count * 3))
		{
			/* (the copy back to nothing: the two passes as they were) */
			halo_native_patch(run->handles[1], NULL, FALSE, touched, 0);
			vita_merge.kept_runs++;
			continue;
		}
		run->merged = TRUE;
		run->touched_indices = touched;
		run->touched_index_count = touched_count * 3;
		vita_merge.indices_used += touched_count * 3;
		vita_merge.merged_triangles += untouched_count;
		vita_merge.kept_triangles += touched_count;
		if (touched_count)
			vita_merge.split_runs++;
		else
			vita_merge.merged_runs++;
	}
	halo_native_hold_end();
	halo_render_subphase_end(47);
	if (vita_merge.frames >= 300)
	{
		void platform_log(char const *format, ...);

		platform_log("native renderer: merged passes per frame: %.1f runs merged whole, %.1f in part, %.1f kept; "
			"%.0f triangles merged, %.0f kept", vita_merge.merged_runs / (double)vita_merge.frames,
			vita_merge.split_runs / (double)vita_merge.frames, vita_merge.kept_runs / (double)vita_merge.frames,
			vita_merge.merged_triangles / (double)vita_merge.frames, vita_merge.kept_triangles / (double)vita_merge.frames);
		vita_merge.frames = vita_merge.merged_runs = vita_merge.split_runs = vita_merge.kept_runs = 0;
		vita_merge.merged_triangles = vita_merge.kept_triangles = 0;
	}
}

/* (the diffuse pass done: no runs until the next lightmap pass) */
void rasterizer_vita_merge_end(
	void)
{
	if (vita_merge.active && halo_native_hold_intact())
		halo_native_hold_end();
	vita_merge.active = FALSE;
	vita_merge.run_count = 0;
}
