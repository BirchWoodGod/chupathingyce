/*
RASTERIZER_VITA_ENVIRONMENT_FOG.C

(port) The structure's fog pass drawn natively on the Vita's GPU
(port/vita/include/vita_native.h; rasterizer_vita_environment.c says how):
rasterizer_xbox_environment_fog.c includes this file on the Vita and the
gxm-null harness, and its draw hands each draw here first
(HALO_NATIVE_FOG, HALO_NATIVE).

The pass's program is the combiner program _rasterizer_environment_fog_begin
sets (texture modes 0x21, two stages with constants of their own): the
atmospheric fog's density texture (t0, by the distance along the view, cA[8])
and the planar fog's (t1, by its depth and distance, cA[10], cA[9]) blended
over the structure, ONE / INVSRCALPHA, where the fog's alpha is above the
reference (0: as the device's neutral alpha test, a failing fragment adds
nothing). Its constants are the ones the begin set on the device
(D3DRS_PSCONSTANT0_0/1_0/0_1/1_1), read as the Direct3D draw reads them.
*/

/* ---------- headers */

#include "rasterizer/vita/rasterizer_vita_programs.h"

/* ---------- the program */

static struct halo_native_program *vita_fog_program;
static boolean vita_fog_program_failed;

static struct halo_native_program *vita_environment_fog_program(
	void)
{
	char *vertex, *fragment;
	int v = 0, f = 0;
	int const size = 4096;

	if (vita_fog_program || vita_fog_program_failed)
		return vita_fog_program;
	vertex = (char *)malloc(size);
	fragment = (char *)malloc(size);
	if (!vertex || !fragment)
	{
		free(vertex);
		free(fragment);
		vita_fog_program_failed = TRUE;
		return NULL;
	}
	/* environment vertex shader 6's: oT0.x the atmospheric density's
	coordinate (oT0.y its default 0), oT1 the planar fog's (x cA[10], y cA[9]) */
	v += snprintf(vertex + v, size - v,
		"%svoid main(\n\tfloat4 v0_in,\n%s\tout float4 out_position : POSITION,\n"
		"\tout float2 out_t0 : TEXCOORD0,\n\tout float2 out_t1 : TEXCOORD1)\n{\n",
		vita_native_vertex_header, vita_native_vertex_uniforms);
	vita_native_input(vertex, size, &v, 0, 0);
	v += snprintf(vertex + v, size - v,
		"%s"
		"\tout_t0 = float2(float4(dot(v0.xyz, cA[8].xyz) + cA[8].w).x, 0.0);\n"
		"\tout_t1.y = float4(dot(v0.xyz, cA[9].xyz) + cA[9].w).y;\n"
		"\tout_t1.x = float4(dot(v0.xyz, cA[10].xyz) + cA[10].w).x;\n"
		"%s}\n",
		vita_native_vertex_position, vita_native_vertex_position_end);
	/* the combiners (fuA[0] c0 and fuA[1] c1 of stage 0, fuA[2] and fuA[3]
	stage 1's, fuA[4].x the alpha reference):
	  0: v0.rgb = c0.a t0.a; t0.rgb = c0.rgb t0.a; r0.a = clamp(c1.b t1.a + c1.a t1.b)
	  1: r0.rgb = c0' t0; r1.rgb = c1' r0.a; r0.a = (1 - t0.b)(1 - r0.a); r1.a = (1 - c0'.a) r0.a
	  final: r0 (1 - r1.a) + r1 (1 - v0), alpha 1 - r0.a */
	f += snprintf(fragment + f, size - f,
		"float4 main(\n\tfloat2 xT0 : TEXCOORD0,\n\tfloat2 xT1 : TEXCOORD1,\n\tuniform sampler2D tex0,\n"
		"\tuniform sampler2D tex1,\n\tuniform float4 fuA[5] : BUFFER[0]) : COLOR\n{\n"
		"\thalf4 t0 = tex2D(tex0, xT0.xy);\n"
		"\thalf4 t1 = tex2D(tex1, xT1.xy);\n"
		"\thalf3 v0;\n"
		"\thalf4 r0, r1;\n"
		"\t{\n"
		"\t\thalf3 cA = ((float3)(fuA[0].a));\n"
		"\t\thalf3 cB = ((float3)(t0.a));\n"
		"\t\thalf3 cC = (fuA[0].rgb);\n"
		"\t\thalf3 cD = ((float3)(t0.a));\n"
		"\t\thalf3 cAB = cA * cB;\n"
		"\t\thalf3 cCD = cC * cD;\n"
		"\t\thalf aA = (fuA[1].b);\n"
		"\t\thalf aB = (t1.a);\n"
		"\t\thalf aC = (fuA[1].a);\n"
		"\t\thalf aD = (t1.b);\n"
		"\t\thalf aSUM = aA * aB + aC * aD;\n"
		"\t\taSUM = clamp((aSUM), -1.0h, 1.0h);\n"
		"\t\tv0 = cAB;\n"
		"\t\tt0.rgb = cCD;\n"
		"\t\tr0.a = aSUM;\n"
		"\t}\n"
		"\t{\n"
		"\t\thalf3 cA = (fuA[2].rgb);\n"
		"\t\thalf3 cB = (t0.rgb);\n"
		"\t\thalf3 cC = (fuA[3].rgb);\n"
		"\t\thalf3 cD = ((float3)(r0.a));\n"
		"\t\thalf aA = (1.0h - t0.b);\n"
		"\t\thalf aB = (1.0h - r0.a);\n"
		"\t\thalf aC = (1.0h - fuA[2].a);\n"
		"\t\thalf aD = (r0.a);\n"
		"\t\tr0.rgb = cA * cB;\n"
		"\t\tr1.rgb = cC * cD;\n"
		"\t\tr0.a = aA * aB;\n"
		"\t\tr1.a = aC * aD;\n"
		"\t}\n"
		"\thalf4 ef_product = half4((r1.rgb) * (1.0h - v0.rgb), 0.0h);\n"
		"\thalf3 fA = (r0.rgb);\n"
		"\thalf3 fB = (1.0h - (float3)(r1.a));\n"
		"\thalf3 fD = (ef_product.rgb);\n"
		"\thalf fG = (1.0h - r0.a);\n"
		"\thalf4 result = half4(fA * fB + fD, fG);\n"
		"\tif (!(floor(saturate((float)result.a) * 255.0 + 0.5) > fuA[4].x)) result = half4(0.0);\n"
		"\treturn saturate(result);\n}\n");
	if (v >= size - 1 || f >= size - 1 ||
		!(vita_fog_program = vita_native_program_make("fog", vertex, fragment, 0)))
	{
		free(vertex);
		free(fragment);
		vita_fog_program_failed = TRUE;
		return NULL;
	}
	return vita_fog_program;
}

/* ---------- the draw */

static void vita_pixel32_to_float4(
	unsigned long color,
	real *out)
{
	out[0] = (float)((color >> 16) & 0xff) / 255.0f;
	out[1] = (float)((color >> 8) & 0xff) / 255.0f;
	out[2] = (float)(color & 0xff) / 255.0f;
	out[3] = (float)((color >> 24) & 0xff) / 255.0f;
}

/* the fog pass's draw (_rasterizer_environment_fog_draw's normal mode),
natively: FALSE to draw it the Direct3D way */
static boolean rasterizer_vita_environment_fog_draw(
	struct shader const *shader,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer)
{
	struct halo_native_draw native;
	struct halo_native_program *program;
	real fragment_values[5][4];

	/* (the program the begin set: its combiners as the native program's,
	and the alpha test GREATER the reference) */
	if (!halo_native_pass_enabled(_halo_native_environment_fog) ||
		D3D__RenderState[D3DRS_PSTEXTUREMODES] != 0x21 || D3D__RenderState[D3DRS_PSCOMBINERCOUNT] != 0x11002 ||
		D3D__RenderState[D3DRS_PSFINALCOMBINERINPUTSABCD] != 0x0C3D000F ||
		D3D__RenderState[D3DRS_PSFINALCOMBINERINPUTSEFG] != 0x0D243C00 ||
		!D3D__RenderState[D3DRS_ALPHATESTENABLE] || !halo_native_alpha_test_greater())
	{
		return FALSE;
	}
	rasterizer_set_vertex_shader_permutation(
		_rasterizer_vertex_shader_environment_fog,
		vertex_buffer->type,
		shader_get_vertex_shader_permutation(shader));
	if (!halo_native_stage_plain(0, FALSE) || !halo_native_stage_plain(1, FALSE))
		return FALSE;
	program = vita_environment_fog_program();
	if (!program || !halo_native_program_usable(program))
		return FALSE;

	vita_pixel32_to_float4(D3D__RenderState[D3DRS_PSCONSTANT0_0], fragment_values[0]);
	vita_pixel32_to_float4(D3D__RenderState[D3DRS_PSCONSTANT1_0], fragment_values[1]);
	vita_pixel32_to_float4(D3D__RenderState[D3DRS_PSCONSTANT0_1], fragment_values[2]);
	vita_pixel32_to_float4(D3D__RenderState[D3DRS_PSCONSTANT1_1], fragment_values[3]);
	fragment_values[4][0] = (float)(D3D__RenderState[D3DRS_ALPHAREF] & 0xff);
	fragment_values[4][1] = fragment_values[4][2] = fragment_values[4][3] = 0.0f;

	csmemset(&native, 0, sizeof(native));
	native.program = program;
	native.stage_mask = 0x3;
	vita_native_sampler(&native.samplers[0], D3DTADDRESS_CLAMP, D3DTEXF_LINEAR, FALSE);
	vita_native_sampler(&native.samplers[1], D3DTADDRESS_CLAMP, D3DTEXF_LINEAR, FALSE);
	native.fragment_values = (float const (*)[4])fragment_values;
	native.fragment_value_count = 5;

	rasterizer_vita_draw_dynamic_triangles(
		&native,
		dynamic_triangle_buffer_index,
		first_triangle_index,
		triangle_count,
		vertex_buffer,
		NULL);
	if (rasterizer_debug_options.statistics_mode == _rasterizer_statistics_mode_enabled)
	{
		rasterizer_frame_statistics.environment_fog_dynamic_draw_count++;
		rasterizer_frame_statistics.environment_fog_dynamic_triangle_count += triangle_count;
		rasterizer_frame_statistics.environment_fog_dynamic_vertex_count +=
			rasterizer_frame_statistics_count_dynamic_vertices(
				dynamic_triangle_buffer_index,
				first_triangle_index,
				triangle_count);
	}
	return TRUE;
}
