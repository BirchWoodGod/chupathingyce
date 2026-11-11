/*
RASTERIZER_XBOX_DRAW_PRIMITIVES.H
*/

#ifndef __RASTERIZER_XBOX_DRAW_PRIMITIVES_H
#define __RASTERIZER_XBOX_DRAW_PRIMITIVES_H
#pragma once

/* ---------- headers */

#include "cseries.h"

/* ---------- structures */

struct triangle_buffer;
struct vertex_buffer;

/* ---------- prototypes/RASTERIZER_XBOX_DRAW_PRIMITIVES.C */

boolean rasterizer_dynamic_geometry_initialize(
	void);
void rasterizer_dynamic_geometry_begin(
	void);
void rasterizer_dynamic_geometry_end(
	void);
void rasterizer_dynamic_geometry_dispose(
	void);
long _rasterizer_dynamic_triangles_new(
	long count);
short *_rasterizer_dynamic_triangles_lock(
	long dynamic_triangle_buffer_index);
void _rasterizer_dynamic_triangles_unlock(
	long dynamic_triangle_buffer_index);
void _rasterizer_dynamic_triangles_delete(
	long dynamic_triangle_buffer_index);
long _rasterizer_dynamic_vertices_new(
	short type,
	long count);
short _rasterizer_dynamic_vertices_get_type(
	long dynamic_vertex_buffer_index);
void *_rasterizer_dynamic_vertices_lock(
	long dynamic_vertex_buffer_index);
void _rasterizer_dynamic_vertices_unlock(
	long dynamic_vertex_buffer_index);
void _rasterizer_dynamic_vertices_delete(
	long dynamic_vertex_buffer_index);
void rasterizer_draw_dynamic_vertices(
	long first_primitive_index,
	long primitive_count,
	long dynamic_vertex_buffer_index,
	short vertices_per_primitive);
void rasterizer_draw_dynamic_triangles_dynamic_vertices(
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	long dynamic_vertex_buffer_index);
void rasterizer_draw_dynamic_triangles_static_vertices(
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer);
void rasterizer_draw_dynamic_triangles_static_vertices2(
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer0,
	struct vertex_buffer const *vertex_buffer1);
void rasterizer_draw_static_triangles_dynamic_vertices(
	struct triangle_buffer const *triangle_buffer,
	long first_triangle_index,
	long triangle_count,
	long dynamic_vertex_buffer_index);
void rasterizer_draw_static_triangles_static_vertices(
	struct triangle_buffer const *triangle_buffer,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer);
void rasterizer_draw(
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long first_triangle_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index);

#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
/* (port) the structure's static draws replayed from the Vita's precomputed
draws (rasterizer_vita_precomputed.c): TRUE when the draw was replayed and
the caller is to touch no Direct3D state; FALSE: draw as before (the draw
is baked for the next time, unless volatile) */
enum
{
	_precomputed_pass_lightmap = 1,
	_precomputed_pass_diffuse,
	_precomputed_pass_specular,
	_precomputed_pass_fog,
};
unsigned long long rasterizer_precomputed_key(unsigned long pass, void const *shader, long bitmap_index,
	void const *vertex_buffer, unsigned long extra);
boolean rasterizer_precomputed_dynamic_triangles(unsigned long long key, boolean volatile_draw,
	long dynamic_triangle_buffer_index, long first_triangle_index, long triangle_count,
	struct vertex_buffer const *vertex_buffer0, struct vertex_buffer const *vertex_buffer1);
void rasterizer_precomputed_draw_done(void);
#endif

#endif // __RASTERIZER_XBOX_DRAW_PRIMITIVES_H
