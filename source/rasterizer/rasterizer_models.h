/*
RASTERIZER_MODELS.H
*/

#ifndef __RASTERIZER_MODELS_H
#define __RASTERIZER_MODELS_H
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- structures */

struct model_geometry_part;
struct rasterizer_model_begin_parameters;
struct rasterizer_model_skinning;
struct render_sort_filth;
struct shader;
struct triangle_buffer;
struct vertex_buffer;
union real_point3d;

/* ---------- prototypes/RASTERIZER.C */

void rasterizer_model_begin(
	struct rasterizer_model_begin_parameters const *parameters,
	boolean is_dynamic);
void rasterizer_model_end(
	void);
void rasterizer_environment_shadow_model_begin(
	struct rasterizer_model_begin_parameters const *parameters);
void rasterizer_environment_shadow_model_end(
	void);
void rasterizer_model_draw(
	struct shader *shader,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index);
#ifdef HALO_LINUX
/* (port, RASTERIZER_XBOX_MODELS.C) the first-person weapon's opaque parts
held back while drawn with the objects, and drawn after the world
(rasterizer_scope_camera_*): TRUE if there were any */
void rasterizer_models_first_person_hold(
	boolean hold);
short rasterizer_models_first_person_held_count(
	void);
boolean rasterizer_models_first_person_draw(
	void);
#endif
void rasterizer_model_transparent_geometry_submit(
	struct shader *shader,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index,
	union real_point3d const *centroid,
	struct render_sort_filth *sort_filth);
void rasterizer_environment_shadow_model_draw(
	struct shader const *shader,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	struct vertex_buffer const *vertex_buffer);
void rasterizer_debug_model_vertices(
	long object_index,
	struct rasterizer_model_skinning const *skinning,
	struct model_geometry_part const *part);
#ifdef HALO_LINUX
/* (port) whether rasterizer_debug_model_vertices draws anything: its
callers skip the call while it is off (rasterizer.c) */
boolean rasterizer_debug_model_vertices_on(
	void);
#endif

#endif // __RASTERIZER_MODELS_H
