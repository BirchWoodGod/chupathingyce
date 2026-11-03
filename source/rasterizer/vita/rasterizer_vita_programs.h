/*
RASTERIZER_VITA_PROGRAMS.H

(port) What the native renderer's programs share (source/rasterizer/vita):
the vertex programs' common Cg - the position as every translated program
computes it, so the depths the passes test EQUAL are the same to the bit -
and the helpers that write a program's text and its samplers. Included by
the native renderer's files, each into the Xbox unit that includes it.
*/

#ifndef __RASTERIZER_VITA_PROGRAMS_H
#define __RASTERIZER_VITA_PROGRAMS_H

#include "../../../port/vita/include/vita_native.h"
#include <stdio.h>
#include <stdlib.h>

/* rasterizer_xbox_draw_primitives.c (rasterizer_vita_draw_primitives.c) */
boolean rasterizer_vita_draw_dynamic_triangles(
	struct halo_native_draw const *native,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer0,
	struct vertex_buffer const *vertex_buffer1);

/* (verbatim nv2a_vsh_cg.c's: the same functions give the same values) */
static __attribute__((unused)) char const vita_native_vertex_header[] =
	"float4 unpack_normpacked3(float4 b)\n"
	"{\n"
	"\tfloat x = b.x + fmod(b.y, 8.0) * 256.0;\n"
	"\tfloat y = floor(b.y / 8.0) + fmod(b.z, 64.0) * 32.0;\n"
	"\tfloat z = floor(b.z / 64.0) + b.w * 4.0;\n"
	"\tx = x >= 1024.0 ? x - 2048.0 : x;\n"
	"\ty = y >= 1024.0 ? y - 2048.0 : y;\n"
	"\tz = z >= 512.0 ? z - 1024.0 : z;\n"
	"\treturn float4(x / 1023.0, y / 1023.0, z / 511.0, 1.0);\n"
	"}\n"
	"float4 nv2a_rcc(float x)\n"
	"{\n"
	"\tfloat r = 1.0 / x;\n"
	"\tr = r > 0.0 ? clamp(r, 5.42101e-20, 1.884467e+19) : clamp(r, -1.884467e+19, -5.42101e-20);\n"
	"\treturn float4(r);\n"
	"}\n";

/* the position: the view's transform (cA[0..3], the Xbox program's first
instructions), the viewport's (cC2[30], cC2[31]) and the device's mapping
back to clip space - as every translated program computes it, so the depth
the passes test EQUAL against is the same to the bit */
static __attribute__((unused)) char const vita_native_vertex_position[] =
	"\tfloat4 oPos = float4(0.0, 0.0, 0.0, 1.0);\n"
	"\tfloat4 r1 = float4(0.0);\n"
	"\toPos.x = float4(dot(v0.xyz, cA[0].xyz) + cA[0].w).x;\n"
	"\toPos.y = float4(dot(v0.xyz, cA[1].xyz) + cA[1].w).y;\n"
	"\toPos.z = float4(dot(v0.xyz, cA[2].xyz) + cA[2].w).z;\n"
	"\toPos.w = float4(dot(v0.xyz, cA[3].xyz) + cA[3].w).w;\n";

static __attribute__((unused)) char const vita_native_vertex_position_end[] =
	"\toPos.xyz = (oPos.xyzw * cC2[30].xyzw).xyz;\n"
	"\tr1.x = nv2a_rcc(oPos.w).x;\n"
	"\toPos.xyz = (oPos.xyzw * r1.xxxx + cC2[31].xyzw).xyz;\n"
	"\tfloat3 scale = float3(vm[0].x != 0.0 ? vm[0].x : 1.0,\n"
	"\t\tvm[0].y != 0.0 ? vm[0].y : 1.0,\n"
	"\t\tvm[0].z != 0.0 ? vm[0].z : 1.0);\n"
	"\tfloat3 ndc = (float3(oPos.xy + float2(0.5 + vm[2].y, 0.5), oPos.z) - vm[1].xyz) / scale;\n"
	"\tout_position = float4(ndc * oPos.w, oPos.w);\n";

static __attribute__((unused)) char const vita_native_vertex_uniforms[] =
	"\tuniform float4 cA[12] : BUFFER[0],\n"
	"\tuniform float4 vm[3] : BUFFER[1],\n"
	"\tuniform float4 cB[3] : BUFFER[2],\n"
	"\tuniform float4 cC2[32] : BUFFER[4],\n";

/* an input register as the program reads it: unpacked when its
declaration feeds it as NORMPACKED3 */
static __attribute__((unused)) void vita_native_input(char *text, int size, int *length, int reg, unsigned long packed_mask)
{
	*length += snprintf(text + *length, size - *length,
		(packed_mask & (1UL << reg)) ? "\tfloat4 v%d = unpack_normpacked3(v%d_in);\n" : "\tfloat4 v%d = v%d_in;\n", reg, reg);
}

/* a 2D fetch of a stage from its varying, as nv2a_psh_cg.c's raw one; a
stage whose coordinates reach far (halo_d3d_texcoord_extent) fetches the
fraction with the varying's own derivatives */
static __attribute__((unused)) int vita_native_fetch(char *text, int size, int stage, boolean wrapped)
{
	if (wrapped)
		return snprintf(text, size, "tex2D(tex%d, xT%d.xy - floor(xT%d.xy), ddx(xT%d.xy), ddy(xT%d.xy))",
			stage, stage, stage, stage, stage);
	return snprintf(text, size, "tex2D(tex%d, xT%d.xy)", stage, stage);
}

static __attribute__((unused)) struct halo_native_program *vita_native_program_make(
	char const *name,
	char *vertex_source,
	char *fragment_source,
	unsigned long packed_mask)
{
	struct halo_native_program *program = (struct halo_native_program *)calloc(1, sizeof(*program));

	if (!program)
		return NULL;
	program->vertex_source = vertex_source;
	program->fragment_source = fragment_source;
	program->vertex_chunks = HALO_NATIVE_CHUNK_A | HALO_NATIVE_CHUNK_C2;
	program->packed_mask = packed_mask;
	program->name = name;
	return program;
}

static __attribute__((unused)) void vita_native_sampler(
	struct halo_native_sampler *sampler,
	unsigned char address,
	unsigned char filter,
	boolean cube)
{
	sampler->min_filter = sampler->mag_filter = sampler->mip_filter = filter;
	sampler->address_u = sampler->address_v = address;
	sampler->cube = cube ? 1 : 0;
	sampler->pad[0] = sampler->pad[1] = 0;
}

#endif
