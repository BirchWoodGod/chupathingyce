/*
COLLISION_BSP.C

symbols in this file:
00136C00 0060:
	_collision_surface_edge_count (0000)
00136C60 00e0:
	_collision_surface_polygon (0000)
00136D40 0030:
	_add_feature (0000)
00136D70 0050:
	_render_debug_collision_vertex (0000)
00136DC0 0080:
	_render_debug_collision_edge (0000)
00136E40 0070:
	_render_debug_collision_surface (0000)
00136EB0 0040:
	_render_debug_collision_bsp (0000)
00136EF0 0070:
	_collision_edge_length (0000)
00136F60 00e0:
	_collision_surface_perimeter (0000)
00137040 01a0:
	_collision_surface_area (0000)
001371E0 0050:
	_collision_surface_project_point2d (0000)
00137230 0100:
	_collision_surface_test_point2d (0000)
00137330 0230:
	_collision_surface_find_closest_point2d (0000)
00137560 01c0:
	_collision_surface_test_line2d (0000)
00137720 0370:
	_collision_surface_test_sphere (0000)
00137A90 0130:
	_code_00137a90 (0000)
00137BC0 00d0:
	_code_00137bc0 (0000)
00137C90 02a0:
	_code_00137c90 (0000)
00137F30 00a0:
	_bsp2d_test_sphere_recursive (0000)
00137FD0 0190:
	_code_00137fd0 (0000)
00138160 0210:
	_code_00138160 (0000)
00138370 0070:
	_collision_bsp_test_pill_new (0000)
001383E0 0320:
	_bsp3d_test_sphere_recursive (0000)
00138700 0320:
	_code_00138700 (0000)
00138A20 01e0:
	_code_00138a20 (0000)
00138C00 00d0:
	_collision_bsp_test_sphere (0000)
00138CD0 00f0:
	_collision_bsp_test_vector (0000)
00138DC0 0110:
	_code_00138dc0 (0000)
00138ED0 05e0:
	_code_00138ed0 (0000)
001394B0 0080:
	_collision_bsp_test_pill (0000)
0028AFF8 0033:
	??_C@_0DD@MEMDNOLF@point_count?$DMMAXIMUM_VERTICES_PER@ (0000)
0028B02C 0027:
	??_C@_0CH@BOKFNJDK@c?3?2halo?2SOURCE?2physics?2collision@ (0000)
0028B054 003e:
	??_C@_0DO@KILIPDDJ@data?9?$DOstack_depth?$DO?$DN0?5?$CG?$CG?5data?9?$DOst@ (0000)
0028B094 0004:
	__real@39000000 (0000)
00456EB0 0010:
	_collision_bsp_usage_times (0000)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/errors.h" /* port: collision_bsp_valid_surface_index */
#include "collision_bsp.h"
#include "collision_bsp_definitions.h"
#include "collision_usage.h"
#include "collisions.h"
#include "render/render_debug.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_BSP3D_DEPTH = 128,
};

enum collision_surface_flags
{
	_collision_surface_two_sided_bit,
	_collision_surface_invisible_bit,
	_collision_surface_climbable_bit,
	_collision_surface_breakable_bit,
};

enum collision_leaf_flags
{
	_collision_leaf_contains_two_sided_bit,
};

enum contents
{
	_contents_unknown,
	_contents_empty,
	_contents_semi_empty,
	_contents_solid,
};

/* ---------- macros */

#define BSP3D_TEST_PILL_EPSILON (1.f/4096.f)
#define BSP2D_TEST_PILL_EPSILON (1.f/8192.f)

/* ---------- structures */

#ifdef HALO_LINUX
/* (perf/vita-collision-flat) a collision bsp's surfaces flattened: each
surface's ring of edges and their vertices copied into one record (below,
collision_bsp_flat_surfaces), read by the surface tests in the ring's order
with the ring's values - so the same answers - from one run of memory
instead of a surface, its edges and their vertices scattered over three
blocks (on the Vita two cache misses an edge). NULL: the tag's blocks */
struct collision_flat_vertex
{
	real_point3d point;
	long vertex_index;
	long edge_index;
};

struct collision_flat_surface
{
	long plane_designator;
	long first_edge_index;
	byte flags;
	byte breakable_surface_index;
	short material_index;
	long count;
	struct collision_flat_vertex vertices[1];
};

struct collision_flat_surfaces
{
	long surface_count;
	/* (a surface's record's byte offset in records, or FLAT_NONE) */
	unsigned long const *offsets;
	byte const *records;
};
#define FLAT_NONE (~0UL)

static struct collision_flat_surfaces const *collision_bsp_flat_lookup(
	struct collision_bsp const *bsp);
static int collision_flat_mode(void);

static __inline__ struct collision_flat_surface const *collision_flat_surface_get(
	struct collision_flat_surfaces const *flat,
	long surface_index)
{
	unsigned long offset;

	if (!flat || surface_index < 0 || surface_index >= flat->surface_count)
		return NULL;
	offset = flat->offsets[surface_index];
	if (offset == FLAT_NONE)
		return NULL;
	return (struct collision_flat_surface const *)(flat->records + offset);
}
#endif

struct collision_bsp_test_pill_new_context
{
	struct collision_bsp const *bsp;
	short breakable_surface_count;
	short pad;
	byte const *breakable_surface_flags;
	real_point3d const *point;
	real_vector3d const *vector;
	real radius;
	real *t;
	real_vector3d *normal;
	long last_leaf_index;
	byte last_contents;
	byte pad2[3];
	long last_plane_designator;
#ifdef HALO_LINUX
	/* (perf/vita-collision-flat: collision_bsp_packed_nodes; NULL: the tag's) */
	struct collision_bsp_packed_node const *packed;
#endif
};

#ifndef HALO_LINUX
typedef char collision_bsp_test_pill_new_context_size_assert[
	sizeof(struct collision_bsp_test_pill_new_context) == 0x2C ? 1 : -1];
#endif

struct collision_bsp_test_pill_context
{
	struct collision_bsp const *bsp;
	real_point3d const *point;
	real_vector3d const *vector;
	real radius;
	struct collision_bsp_test_pill_result *result;
	long stack_depth;
	long plane_stack[MAXIMUM_BSP3D_DEPTH];
	short projection_axis;
	boolean projection_sign;
	byte pad;
	real_point2d point2d;
	real_vector2d vector2d;
#ifdef HALO_LINUX
	/* (perf/vita-collision-flat: the packed nodes and the flat surfaces;
	NULL: the tag's) */
	struct collision_bsp_packed_node const *packed;
	struct collision_flat_surfaces const *flat;
#endif
};

#ifndef HALO_LINUX
typedef char collision_bsp_test_pill_context_size_assert[
	sizeof(struct collision_bsp_test_pill_context) == 0x22C ? 1 : -1];
#endif

struct collision_bsp_test_sphere_context
{
	struct collision_bsp const *bsp;
	short breakable_surface_count;
	short pad;
	byte const *breakable_surface_flags;
	real_point3d const *center;
	real radius;
	struct collision_bsp_test_sphere_result *result;
	long stack_depth;
	long plane_stack[MAXIMUM_BSP3D_DEPTH];
	short projection_axis;
	boolean projection_sign;
	byte pad2;
	real_point2d center2d;
#ifdef HALO_LINUX
	/* (perf/cairo-30fps-2: collision_bsp_packed_nodes; NULL: the tag's) */
	struct collision_bsp_packed_node const *packed;
	/* (perf/vita-collision-flat; NULL: the tag's) */
	struct collision_flat_surfaces const *flat;
#endif
};

#ifndef HALO_LINUX
typedef char collision_bsp_test_sphere_context_size_assert[
	sizeof(struct collision_bsp_test_sphere_context) == 0x228 ? 1 : -1];
#endif
typedef char collision_bsp_test_sphere_context_plane_stack_offset_assert[
	offsetof(struct collision_bsp_test_sphere_context, plane_stack) == 0x1C ? 1 : -1];
typedef char collision_bsp_test_sphere_context_projection_axis_offset_assert[
	offsetof(struct collision_bsp_test_sphere_context, projection_axis) == 0x21C ? 1 : -1];
typedef char collision_bsp_test_sphere_context_center2d_offset_assert[
	offsetof(struct collision_bsp_test_sphere_context, center2d) == 0x220 ? 1 : -1];

struct collision_leaf
{
	word flags;
	short bsp2d_reference_count;
	long first_bsp2d_reference_index;
};

struct bsp2d_reference
{
	long plane_designator;
	long root_index;
};

typedef char collision_leaf_size_assert[
	sizeof(struct collision_leaf) == 0x08 ? 1 : -1];
typedef char bsp2d_reference_size_assert[
	sizeof(struct bsp2d_reference) == 0x08 ? 1 : -1];

struct collision_bsp_test_vector_context
{
	unsigned long flags;
	struct collision_bsp const *bsp;
	short breakable_surface_count;
	short pad;
	byte const *breakable_surface_flags;
	real_point3d const *point;
	real_vector3d const *vector;
	struct collision_bsp_test_vector_result *result;
	long last_leaf_index;
	byte last_contents;
	byte pad2[3];
	long last_plane_index;
#ifdef HALO_LINUX
	/* (port, perf/cairo-30fps-2) the level's nodes with their planes, one
	cache line each (collision_bsp_packed_nodes, below); NULL: the tag's */
	struct collision_bsp_packed_node const *packed;
	/* (perf/vita-collision-flat; NULL: the tag's) */
	struct collision_flat_surfaces const *flat;
#endif
};

typedef char collision_bsp_test_vector_context_size_assert[
	offsetof(struct collision_bsp_test_vector_context, last_plane_index) == 0x24 ? 1 : -1];
#ifdef HALO_LINUX
static struct collision_bsp_packed_node const *collision_bsp_packed_nodes(
	struct collision_bsp const *bsp);
static int packed_bsp_mode(void);
#include <string.h>
#include "render_epoch.h"
void platform_log(const char *format, ...);
unsigned long long vita_host_time_us(void) __attribute__((weak));

/* (HALO_PACKED_BSP_CHECK=1) the walk run first - packed and the tag's in
turn, on the same question, the second warmed by the first - timed: by
kind (lines, spheres), bsp (the level's, a model's) and walk (packed, the
tag's) */
static unsigned long long packed_timing_us[2][2][2];
static unsigned long packed_timing_count[2][2][2];

static void packed_timing_add(int kind, int level, int packed, unsigned long long us)
{
	packed_timing_us[kind][level][packed] += us;
	packed_timing_count[kind][level][packed]++;
}

static void packed_timing_log(void)
{
	int kind, level;

	for (kind = 0; kind < 2; kind++)
		for (level = 0; level < 2; level++)
			platform_log("packed bsp timing: %s, %s bsp: packed %.2f us (%lu), the tag's %.2f us (%lu)",
				kind ? "spheres" : "lines", level ? "the level's" : "models'",
				packed_timing_count[kind][level][1] ? (double)packed_timing_us[kind][level][1] / packed_timing_count[kind][level][1] : 0.0,
				packed_timing_count[kind][level][1],
				packed_timing_count[kind][level][0] ? (double)packed_timing_us[kind][level][0] / packed_timing_count[kind][level][0] : 0.0,
				packed_timing_count[kind][level][0]);
}
#define PACKED_NOW() (vita_host_time_us ? vita_host_time_us() : 0ULL)
#endif

struct collision_bsp_usage_times
{
	LARGE_INTEGER vector;
	LARGE_INTEGER sphere;
};

/* ---------- prototypes */

static boolean collision_surface_test_point(
	struct collision_bsp const *bsp,
#ifdef HALO_LINUX
	struct collision_flat_surfaces const *flat,
#endif
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	long surface_index,
	short projection,
	boolean sign,
	real_point2d const *point);
static boolean collision_bsp_test_pill_new_recursive(
	struct collision_bsp_test_pill_new_context *data,
	long node_index,
	real t0,
	real t1);
static long collision_leaf_test_vector(
	struct collision_bsp const *bsp,
#ifdef HALO_LINUX
	struct collision_flat_surfaces const *flat,
#endif
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	real_point3d const *point,
	real_vector3d const *vector,
	long leaf_index,
	long plane_index,
	real t,
	boolean test_surface);
static boolean collision_bsp_test_vector_recursive(
	struct collision_bsp_test_vector_context *data,
	long node_index,
	real t0,
	real t1);
static boolean sphere_test_vector(
	real_point3d const *center,
	real radius,
	real_point3d const *point,
	real_vector3d const *vector,
	real *t);
static boolean pill_test_vector(
	real_point3d const *base,
	real_vector3d const *edge,
	real radius,
	real_point3d const *point,
	real_vector3d const *vector,
	real *t,
	real *edge_t);
static boolean collision_surface_test_pill(
	struct collision_bsp_test_pill_context *data,
	long surface_index);
static boolean bsp2d_test_pill_recursive(
	struct collision_bsp_test_pill_context *data,
	long child_index);
static boolean bsp3d_test_pill_recursive(
	struct collision_bsp_test_pill_context *data,
	long node_index);
static void add_feature(
	long *count,
	long *indices,
	long index);
static void collision_surface_test_sphere(
	struct collision_bsp_test_sphere_context *data,
	long surface_index);
static void bsp2d_test_sphere_recursive(
	struct collision_bsp_test_sphere_context *data,
	long child_index);
static void bsp3d_test_sphere_recursive(
	struct collision_bsp_test_sphere_context *data,
	long node_index);
void render_debug_collision_edge(
	struct collision_bsp *bsp,
	long edge_index,
	real_matrix4x3 const *matrix,
	real_argb_color const *color);

/* ---------- globals */

static struct collision_bsp_usage_times collision_bsp_usage_times = { 0 };

/* ---------- public code */

/* port (from OpenCE, MrBruh's "Validate map tags before loading"): whether
a surface's ring of edges (from the map) goes on to edge_index after
edge_count of its edges, and whether a surface index names one of the bsp's
(FALSE, reported once, if not), for the code outside the collision tests
that walks a bsp's surfaces and edges. The collision tests themselves walk
bsps the validator has checked as they loaded (tag_schema_collision.c,
collision_bsp_graph_check: their 3d and 2d trees, leaves and edge rings),
and are not slowed by checking again */
static boolean warned_about_collision_surface_edges;
static boolean warned_about_collision_surface_index;

boolean collision_surface_edge_ring_continues(
	struct collision_bsp const *bsp,
	long edge_index,
	short edge_count)
{
	if (edge_index >= 0 &&
		edge_index < bsp->edges.count &&
		edge_count < MAXIMUM_EDGES_PER_COLLISION_SURFACE)
	{
		return TRUE;
	}

	if (!warned_about_collision_surface_edges)
	{
		error(_error_silent, "a collision surface's edges are not a ring of at most %d of the bsp's",
			MAXIMUM_EDGES_PER_COLLISION_SURFACE);
		warned_about_collision_surface_edges = TRUE;
	}

	return FALSE;
}

boolean collision_bsp_valid_surface_index(
	struct collision_bsp const *bsp,
	long surface_index)
{
	if (surface_index >= 0 && surface_index < bsp->surfaces.count)
	{
		return TRUE;
	}

	if (!warned_about_collision_surface_index)
	{
		error(_error_silent, "collision surface #%ld is not one of the bsp's %ld",
			surface_index,
			bsp->surfaces.count);
		warned_about_collision_surface_index = TRUE;
	}

	return FALSE;
}

short collision_surface_edge_count(
	struct collision_bsp const *bsp,
	long surface_index)
{
	short edge_count = 0;
	struct collision_surface const *surface;
	long first_edge_index;
	long edge_index;

	surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	first_edge_index = surface->first_edge_index;
	edge_index = first_edge_index;

	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;

		edge_count++;
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	return edge_count;
}

short collision_surface_polygon(
	struct collision_bsp const *bsp,
	long surface_index,
	real_point3d *points)
{
	short point_count = 0;
	struct collision_surface const *surface;
	long first_edge_index;
	long edge_index;

	surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	first_edge_index = surface->first_edge_index;
	edge_index = first_edge_index;

#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the surface's record: the same points in
	the ring's order (mode 2: the ring walked too, compared) */
	{
		struct collision_flat_surface const *flat = collision_flat_surface_get(collision_bsp_flat_lookup(bsp), surface_index);

		if (flat)
		{
			long index;

			for (index = 0; index < flat->count && index < MAXIMUM_VERTICES_PER_COLLISION_SURFACE; index++)
				points[index] = flat->vertices[index].point;
			point_count = (short)index;
			if (collision_flat_mode() != 2 || !halo_epoch_mutator_alone_inline())
				return point_count;
			{
				static unsigned long checks, differ;
				real_point3d ring[MAXIMUM_VERTICES_PER_COLLISION_SURFACE];
				short ring_count = 0;

				do
				{
					struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, struct collision_edge);
					boolean const reverse = edge->surface_indices[1] == surface_index;

					if (ring_count >= MAXIMUM_VERTICES_PER_COLLISION_SURFACE)
						break;
					ring[ring_count++] = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, edge->vertex_indices[reverse], struct collision_vertex)->point;
					edge_index = edge->edge_indices[reverse];
				}
				while (edge_index != first_edge_index);
				checks++;
				if (ring_count != point_count || memcmp(ring, points, point_count * sizeof(points[0])))
				{
					if (differ++ < 8)
						platform_log("collision flat check: a polygon differs (%lu of %lu)", differ, checks);
				}
				if (checks % 20000 == 0)
					platform_log("collision flat check: %lu polygons, %lu differ", checks, differ);
			}
			return point_count;
		}
	}
#endif
	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);

		match_assert(
			"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
			0xe1,
			point_count<MAXIMUM_VERTICES_PER_COLLISION_SURFACE);

		points[point_count++] = vertex->point;
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	return point_count;
}

void render_debug_collision_vertex(
	struct collision_bsp *bsp,
	long vertex_index,
	real_matrix4x3 const *matrix,
	real scale,
	real_argb_color const *color)
{
	struct collision_vertex const *vertex;
	real_point3d const *point;
	real_point3d transformed_point;

	vertex = TAG_BLOCK_GET_ELEMENT(
		&bsp->vertices,
		vertex_index,
		struct collision_vertex);
	point = &vertex->point;

	if (matrix)
	{
		point = matrix4x3_transform_point(
			matrix,
			point,
			&transformed_point);
	}

	render_debug_point(TRUE, point, scale, color);

	return;
}

void render_debug_collision_edge(
	struct collision_bsp *bsp,
	long edge_index,
	real_matrix4x3 const *matrix,
	real_argb_color const *color)
{
	struct collision_edge const *edge;
	struct collision_vertex const *vertex0;
	struct collision_vertex const *vertex1;
	real_point3d const *point0;
	real_point3d const *point1;
	real_point3d transformed_point0;
	real_point3d transformed_point1;

	edge = TAG_BLOCK_GET_ELEMENT(
		&bsp->edges,
		edge_index,
		struct collision_edge);
	vertex0 = TAG_BLOCK_GET_ELEMENT(
		&bsp->vertices,
		edge->vertex_indices[0],
		struct collision_vertex);
	vertex1 = TAG_BLOCK_GET_ELEMENT(
		&bsp->vertices,
		edge->vertex_indices[1],
		struct collision_vertex);
	point0 = &vertex0->point;
	point1 = &vertex1->point;

	if (matrix)
	{
		point0 = matrix4x3_transform_point(
			matrix,
			point0,
			&transformed_point0);
		point1 = matrix4x3_transform_point(
			matrix,
			point1,
			&transformed_point1);
	}

	render_debug_line(TRUE, point0, point1, color);

	return;
}

void render_debug_collision_surface(
	struct collision_bsp *bsp,
	long surface_index,
	real_matrix4x3 const *matrix,
	real_argb_color const *color)
{
	struct collision_surface const *surface;
	long first_edge_index;
	long edge_index;

	surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	first_edge_index = surface->first_edge_index;
	edge_index = first_edge_index;

	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;

		render_debug_collision_edge(
			bsp,
			edge_index,
			matrix,
			color);
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	return;
}

void render_debug_collision_bsp(
	struct collision_bsp *bsp,
	real_matrix4x3 const *matrix)
{
	long edge_index;

	for (edge_index = 0; edge_index < bsp->edges.count; edge_index++)
	{
		render_debug_collision_edge(
			bsp,
			edge_index,
			matrix,
			global_real_argb_green);
	}

	return;
}

real collision_edge_length(
	struct collision_bsp const *bsp,
	long edge_index)
{
	struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
		&bsp->edges,
		edge_index,
		struct collision_edge);
	struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
		&bsp->vertices,
		edge->vertex_indices[0],
		struct collision_vertex);
	struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
		&bsp->vertices,
		edge->vertex_indices[1],
		struct collision_vertex);

	return distance3d(&vertex0->point, &vertex1->point);
}

real collision_surface_perimeter(
	struct collision_bsp const *bsp,
	long surface_index)
{
	real perimeter = 0.f;
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	long const first_edge_index = surface->first_edge_index;
	long edge_index = first_edge_index;

	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);

		perimeter += distance3d(&vertex0->point, &vertex1->point);
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	return perimeter;
}

real collision_surface_area(
	struct collision_bsp const *bsp,
	long surface_index)
{
	real_plane3d plane;
	real_vector3d p_vector;
	real_vector3d q_vector;
	real_vector3d cross;
	struct collision_vertex const *anchor;
	struct collision_vertex const *p;
	struct collision_vertex const *q;
	struct collision_surface const *surface;
	struct collision_edge const *edge;
	boolean reverse;
	boolean owner;
	real area = 0.f;

	surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	edge = TAG_BLOCK_GET_ELEMENT(
		&bsp->edges,
		surface->first_edge_index,
		struct collision_edge);
	reverse = edge->surface_indices[1] == surface_index;
	anchor = TAG_BLOCK_GET_ELEMENT(
		&bsp->vertices,
		edge->vertex_indices[reverse],
		struct collision_vertex);
	bsp3d_get_plane_from_designator(
		&bsp->bsp3d,
		surface->plane_designator,
		&plane);
	edge = TAG_BLOCK_GET_ELEMENT(
		&bsp->edges,
		edge->edge_indices[reverse],
		struct collision_edge);
	owner = edge->surface_indices[1] == surface_index;
	reverse = owner;

	if (edge->edge_indices[reverse] != surface->first_edge_index)
	{
		do
		{
			p = TAG_BLOCK_GET_ELEMENT(
				&bsp->vertices,
				edge->vertex_indices[reverse],
				struct collision_vertex);
			q = TAG_BLOCK_GET_ELEMENT(
				&bsp->vertices,
				edge->vertex_indices[!owner],
				struct collision_vertex);
			vector_from_points3d(&anchor->point, &p->point, &p_vector);
			vector_from_points3d(&anchor->point, &q->point, &q_vector);
			cross_product3d(&p_vector, &q_vector, &cross);
			area += dot_product3d(&cross, &plane.n);

			edge = TAG_BLOCK_GET_ELEMENT(
				&bsp->edges,
				edge->edge_indices[reverse],
				struct collision_edge);
			owner = edge->surface_indices[1] == surface_index;
			reverse = owner;
		}
		while (edge->edge_indices[reverse] != surface->first_edge_index);

		if (area > 0.f)
		{
			return area;
		}
	}

	return 0.f;
}

real_point3d *collision_surface_project_point2d(
	struct collision_bsp const *bsp,
	long surface_index,
	short projection,
	boolean sign,
	real_point2d const *point,
	real_point3d *result)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
		&bsp->bsp3d.planes,
		surface->plane_designator & LONG_MAX,
		real_plane3d);

	project_point2d(point, plane, projection, sign, result);
	return result;
}

boolean collision_surface_test_point2d(
	struct collision_bsp const *bsp,
	long surface_index,
	short projection,
	boolean sign,
	real_point2d const *point)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	long const first_edge_index = surface->first_edge_index;
	long edge_index = first_edge_index;

	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);
		real_point2d point0;
		real_point2d point1;
		real_vector2d vector0;
		real_vector2d vector1;

		project_point3d(&vertex0->point, projection, sign, &point0);
		project_point3d(&vertex1->point, projection, sign, &point1);
		vector_from_points2d(&point0, point, &vector0);
		vector_from_points2d(&point1, point, &vector1);

		if (cross_product2d(&vector0, &vector1) > 0.f)
		{
			return FALSE;
		}

		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	return TRUE;
}

boolean collision_surface_find_closest_point2d(
	struct collision_bsp const *bsp,
	long surface_index,
	short projection,
	boolean sign,
	real_point2d const *point,
	real_point2d *result)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	long first_edge_index = surface->first_edge_index;
	long edge_index = first_edge_index;
	boolean previous_before;
	boolean previous_after;
	boolean first_before;
	boolean first_after;
	boolean before;
	boolean after;

	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *origin = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);
		struct collision_vertex const *target = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);
		real_point2d origin2d;
		real_point2d target2d;
		real_vector2d edge_vector;
		real_vector2d point_vector;
		real dot;

		before = FALSE;
		after = FALSE;
		project_point3d(&origin->point, projection, sign, &origin2d);
		project_point3d(&target->point, projection, sign, &target2d);
		vector_from_points2d(&origin2d, point, &point_vector);
		vector_from_points2d(&origin2d, &target2d, &edge_vector);

		if (cross_product2d(&point_vector, &edge_vector) > 0.f)
		{
			dot = dot_product2d(&point_vector, &edge_vector);
			if (dot < 0.f)
			{
				before = TRUE;
			}
			else
			{
				real length_squared = magnitude_squared2d(&edge_vector);

				if (dot > length_squared)
				{
					after = TRUE;
				}
				else
				{
					point_from_line2d(
						&origin2d,
						&edge_vector,
						dot/length_squared,
						result);
					return FALSE;
				}
			}
		}

		if (edge_index != first_edge_index)
		{
			if ((previous_after && (before || !after)) ||
				(before && (previous_after || !previous_before)))
			{
				*result = origin2d;
				return FALSE;
			}
		}
		else
		{
			first_before = before;
			first_after = after;
		}

		previous_before = before;
		previous_after = after;
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	if ((after && (first_before || !first_after)) ||
		(first_before && (after || !before)))
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *origin = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);

		project_point3d(&origin->point, projection, sign, result);
		return FALSE;
	}

	*result = *point;
	return TRUE;
}

boolean collision_surface_test_line2d(
	struct collision_bsp const *bsp,
	long surface_index,
	short projection,
	boolean sign,
	real_point2d const *point,
	real_vector2d const *direction,
	struct collision_surface_test_line2d_result *result)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	long const first_edge_index = surface->first_edge_index;
	long edge_index = first_edge_index;

	result->enter_t = REAL_MIN;
	result->enter_edge_index = NONE;
	result->enter_surface_index = NONE;
	result->exit_t = REAL_MAX;
	result->exit_edge_index = NONE;
	result->exit_surface_index = NONE;

	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[0],
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[1],
			struct collision_vertex);
		real_vector2d edge_vector;
		real_vector2d point_vector;
		volatile real edge_cross;
		real point_cross;

		edge_vector.i = vertex1->point.x-vertex0->point.x;
		edge_vector.j = vertex1->point.y-vertex0->point.y;
		point_vector.i = point->x-vertex0->point.x;
		point_vector.j = point->y-vertex0->point.y;
		edge_cross = cross_product2d(direction, &edge_vector);
		point_cross = cross_product2d(&edge_vector, &point_vector);

		if (edge_cross != 0.f)
		{
			point_cross /= edge_cross;
			if ((edge_cross < 0.f) != reverse)
			{
				if (point_cross > result->enter_t)
				{
					result->enter_t = point_cross;
					result->enter_edge_index = edge_index;
					result->enter_surface_index = edge->surface_indices[!reverse];
				}
			}
			else if (point_cross < result->exit_t)
			{
				result->exit_t = point_cross;
				result->exit_edge_index = edge_index;
				result->exit_surface_index = edge->surface_indices[!reverse];
			}
		}
		else if ((point_cross < 0.f) != reverse)
		{
			result->enter_t = REAL_MAX;
			result->enter_edge_index = edge_index;
			result->enter_surface_index = edge->surface_indices[!reverse];
			result->exit_t = REAL_MIN;
			result->exit_edge_index = edge_index;
			result->exit_surface_index = edge->surface_indices[!reverse];
		}

		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);

	return result->enter_t > result->exit_t;
}

boolean collision_bsp_test_pill_new(
	struct collision_bsp const *bsp,
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	real_point3d const *point,
	real_vector3d const *vector,
	real radius,
	real *t,
	real_vector3d *normal)
{
	struct collision_bsp_test_pill_new_context context;

	context.bsp = bsp;
	context.breakable_surface_count = breakable_surface_count;
	context.breakable_surface_flags = breakable_surface_flags;
	context.point = point;
	context.vector = vector;
	context.radius = radius;
	context.t = t;
	context.normal = normal;
	context.last_leaf_index = NONE;
	context.last_contents = _contents_unknown;
	context.last_plane_designator = NONE;
	*t = REAL_MAX;

#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the packed nodes; mode 2: the tag's walk
	beside, compared */
	context.packed = collision_flat_mode() ? collision_bsp_packed_nodes(bsp) : NULL;
	if (context.packed && collision_flat_mode() == 2 && halo_epoch_mutator_alone_inline())
	{
		static unsigned long checks, differ;
		struct collision_bsp_test_pill_new_context tag_context = context;
		real tag_t = REAL_MAX;
		real_vector3d tag_normal;
		boolean hit, tag_hit;

		tag_context.packed = NULL;
		tag_context.t = &tag_t;
		tag_context.normal = &tag_normal;
		hit = collision_bsp_test_pill_new_recursive(&context, 0, 0.f, 1.f);
		tag_hit = collision_bsp_test_pill_new_recursive(&tag_context, 0, 0.f, 1.f);
		checks++;
		if (hit != tag_hit || memcmp(t, &tag_t, sizeof(*t)) ||
			(hit && memcmp(normal, &tag_normal, sizeof(*normal))))
		{
			if (differ++ < 8)
				platform_log("collision flat check: a new pill's answer differs (%lu of %lu)", differ, checks);
		}
		if (checks % 500 == 0)
			platform_log("collision flat check: %lu new pills, %lu differ", checks, differ);
		return hit;
	}
#endif
	return collision_bsp_test_pill_new_recursive(&context, 0, 0.f, 1.f);
}

boolean collision_bsp_test_pill(
	struct collision_bsp const *bsp,
	real_point3d const *point,
	real_vector3d const *vector,
	real radius,
	real maximum_t,
	struct collision_bsp_test_pill_result *result)
{
	struct collision_bsp_test_pill_context context;

	context.bsp = bsp;
	context.point = point;
	context.vector = vector;
	context.radius = radius;
	context.result = result;
	context.stack_depth = 0;
	result->t = maximum_t < 0.f ? 0.f : maximum_t;
	result->leaf_count = 0;

#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the packed nodes and the flat surfaces;
	mode 2: the tag's walk beside, compared */
	context.packed = collision_flat_mode() ? collision_bsp_packed_nodes(bsp) : NULL;
	context.flat = context.packed ? collision_bsp_flat_lookup(bsp) : NULL;
	if ((context.packed || context.flat) && collision_flat_mode() == 2 && halo_epoch_mutator_alone_inline())
	{
		static unsigned long checks, differ;
		static struct collision_bsp_test_pill_result tag_result;
		struct collision_bsp_test_pill_context tag_context = context;
		boolean hit, tag_hit;

		tag_context.packed = NULL;
		tag_context.flat = NULL;
		tag_context.result = &tag_result;
		tag_result.t = result->t;
		tag_result.leaf_count = 0;
		hit = bsp3d_test_pill_recursive(&context, 0);
		tag_hit = bsp3d_test_pill_recursive(&tag_context, 0);
		checks++;
		if (hit != tag_hit || memcmp(&tag_result.t, &result->t, sizeof(real)) || tag_result.leaf_count != result->leaf_count ||
			memcmp(tag_result.leaf_indices, result->leaf_indices, MIN(result->leaf_count, 256) * sizeof(long)) ||
			(hit && (memcmp(&tag_result.plane, &result->plane, sizeof(result->plane)) ||
				tag_result.surface_index != result->surface_index || tag_result.material_index != result->material_index)))
		{
			if (differ++ < 8)
				platform_log("collision flat check: a pill's answer differs (%lu of %lu)", differ, checks);
		}
		if (checks % 500 == 0)
			platform_log("collision flat check: %lu pills, %lu differ", checks, differ);
		return hit;
	}
#endif
	return bsp3d_test_pill_recursive(&context, 0);
}

boolean collision_bsp_test_sphere(
	struct collision_bsp const *bsp,
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	real_point3d const *center,
	real radius,
	struct collision_bsp_test_sphere_result *result)
{
	struct collision_bsp_test_sphere_context context;
	short collision_function = 6 + (bsp == global_collision_bsp);

	collision_log_usage(collision_function);
	collision_log_start_time(&collision_bsp_usage_times.sphere);

	context.bsp = bsp;
	context.breakable_surface_count = breakable_surface_count;
	context.breakable_surface_flags = breakable_surface_flags;
	context.center = center;
	context.radius = radius;
	context.result = result;
	context.stack_depth = 0;
#ifdef HALO_LINUX
	context.packed = collision_bsp_packed_nodes(bsp);
	context.flat = context.packed ? collision_bsp_flat_lookup(bsp) : NULL;
#endif
	result->leaf_count = 0;
	result->surface_count = 0;
	result->edge_count = 0;
	result->vertex_count = 0;

#ifdef HALO_LINUX
	if (context.flat && collision_flat_mode() == 2 && halo_epoch_mutator_alone_inline())
	{
		/* (perf/vita-collision-flat, mode 2: the tag's surfaces beside, compared) */
		static unsigned long checks, differ;
		static struct collision_bsp_test_sphere_result tag_result;
		struct collision_bsp_test_sphere_context tag_context = context;

		tag_result.leaf_count = tag_result.surface_count = tag_result.edge_count = tag_result.vertex_count = 0;
		tag_context.result = &tag_result;
		tag_context.flat = NULL;
		tag_context.stack_depth = 0;
		bsp3d_test_sphere_recursive(&context, 0);
		bsp3d_test_sphere_recursive(&tag_context, 0);
		checks++;
#define SPHERE_LIST_DIFFERS(count, list) (tag_result.count != result->count || \
	memcmp(tag_result.list, result->list, MIN(result->count, 256) * sizeof(long)))
		if (SPHERE_LIST_DIFFERS(leaf_count, leaf_indices) || SPHERE_LIST_DIFFERS(surface_count, surface_indices) ||
			SPHERE_LIST_DIFFERS(edge_count, edge_indices) || SPHERE_LIST_DIFFERS(vertex_count, vertex_indices))
		{
			if (differ++ < 8)
				platform_log("collision flat check: a sphere's answer differs (%lu of %lu)", differ, checks);
		}
#undef SPHERE_LIST_DIFFERS
		if (checks % 20000 == 0)
			platform_log("collision flat check: %lu spheres, %lu differ", checks, differ);
	}
	else if (context.packed && packed_bsp_mode() == 2 && halo_epoch_mutator_alone_inline())
	{
		/* (HALO_PACKED_BSP_CHECK=1: the tag's walk beside, compared) */
		static unsigned long checks, differ;
		static struct collision_bsp_test_sphere_result tag_result;
		struct collision_bsp_test_sphere_context tag_context = context;
		unsigned long long from, to;
		int level = bsp == global_collision_bsp;

		tag_result.leaf_count = tag_result.surface_count = tag_result.edge_count = tag_result.vertex_count = 0;
		tag_context.result = &tag_result;
		tag_context.packed = NULL;
		tag_context.flat = NULL;
		tag_context.stack_depth = 0;
		if (checks & 1)
		{
			from = PACKED_NOW();
			bsp3d_test_sphere_recursive(&context, 0);
			to = PACKED_NOW();
			bsp3d_test_sphere_recursive(&tag_context, 0);
			packed_timing_add(1, level, 1, to - from);
		}
		else
		{
			from = PACKED_NOW();
			bsp3d_test_sphere_recursive(&tag_context, 0);
			to = PACKED_NOW();
			bsp3d_test_sphere_recursive(&context, 0);
			packed_timing_add(1, level, 0, to - from);
		}
		checks++;
#define SPHERE_LIST_DIFFERS(count, list) (tag_result.count != result->count || \
	memcmp(tag_result.list, result->list, MIN(result->count, 256) * sizeof(long)))
		if (SPHERE_LIST_DIFFERS(leaf_count, leaf_indices) || SPHERE_LIST_DIFFERS(surface_count, surface_indices) ||
			SPHERE_LIST_DIFFERS(edge_count, edge_indices) || SPHERE_LIST_DIFFERS(vertex_count, vertex_indices))
		{
			if (differ++ < 8)
				platform_log("packed bsp check: a sphere's answer differs (%lu of %lu)", differ, checks);
		}
#undef SPHERE_LIST_DIFFERS
		if (checks % 20000 == 0)
			platform_log("packed bsp check: %lu spheres, %lu differ", checks, differ);
	}
	else
#endif
	bsp3d_test_sphere_recursive(&context, 0);
	collision_log_end_time(
		collision_function,
		collision_bsp_usage_times.sphere.QuadPart);

	return result->surface_count > 0 || result->edge_count > 0;
}

#ifdef HALO_LINUX
/* (port, perf/cairo-30fps-2) the level's collision nodes packed with their
planes: a line's walk (collision_bsp_test_vector_recursive) reads a node and
then its plane, two cache misses a node on the Vita (a Halo 2 level's bsp:
tens of thousands of nodes, ~40 a line of sight, seldom cached when the AI
looks). Here each node is one 32-byte line holding the node's plane's four
values, its children and its plane's index - copies of the tag's values,
read by the same arithmetic in the same order, so the walk is the same
(HALO_PACKED_BSP=0: the tag's nodes; HALO_PACKED_BSP_CHECK=1: both walks,
their answers compared). Made for the global collision bsp at its first line
in a map (another bsp - a switch - makes its own), freed with the map. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "render_epoch.h"

void platform_log(const char *format, ...);

struct collision_bsp_packed_node
{
	real n_i, n_j, n_k, d;
	long children[2];
	long plane_designator;
	long pad;
};

typedef char collision_bsp_packed_node_size_assert[
	sizeof(struct collision_bsp_packed_node) == 32 ? 1 : -1];

/* (a table by bsp: the level's own allocation; the objects' collision
models' bsps from one arena - a bsp it has no room for left unpacked) */
#define PACKED_BSP_SLOTS 2048
#define PACKED_BSP_ARENA_NODES 32768
#define PACKED_BSP_MINIMUM_NODES 8

static struct
{
	/* (published last, with release: a reader that sees it sees the rest) */
	struct collision_bsp const *volatile bsp;
	void const *nodes_address;
	long node_count;
	void const *planes_address;
	/* (NULL: not packed) */
	struct collision_bsp_packed_node const *nodes;
	/* (a model's bsp: whether every line it can stop lies in the sphere
	below - collision_bsp_vector_bound) */
	signed char bounded;
	real_point3d bound_center;
	real bound_radius;
	/* (perf/vita-collision-flat) the bsp's surfaces flattened (records
	NULL: not) */
	struct collision_flat_surfaces flat;
} packed_bsp_slots[PACKED_BSP_SLOTS];
static unsigned long packed_bsp_generation = ~0UL;
static volatile int packed_bsp_lock;
static void *packed_bsp_level_allocation[4];
static int packed_bsp_level_block[4];
static unsigned long packed_bsp_level_bytes[4];
static void *packed_bsp_arena_allocation;
static struct collision_bsp_packed_node *packed_bsp_arena;
static long packed_bsp_arena_used;
static long packed_bsp_count, packed_bsp_nodes, packed_bsp_bounded;
/* (perf/vita-collision-flat) the models' flat surfaces, from one arena */
#define FLAT_MODEL_ARENA_BYTES (1536 * 1024)
static void *flat_model_arena_allocation;
static int flat_model_arena_block = -1;
static byte *flat_model_arena;
static long flat_model_arena_used;
static long flat_count, flat_surfaces, flat_bytes, flat_left_out;

/* (perf/vita-collision-flat) the level's packed nodes and flat surfaces
live in a memory block of their own on the Vita (vita_host_block_alloc:
user RAM outside the C heap, which a Halo 2 level's HUD fills to within
3 MB; the C heap when the system has no block to give), the C heap's
malloc elsewhere */
#ifdef HALO_VITA
void *vita_host_block_alloc(const char *name, unsigned long size, int *uid);
void vita_host_block_free(int uid);
#endif

static void *packed_memory_alloc(const char *name, unsigned long bytes, int *uid)
{
	void *memory = NULL;

	*uid = -1;
#ifdef HALO_VITA
	memory = vita_host_block_alloc(name, (bytes + 4095UL) & ~4095UL, uid);
#else
	(void)name;
#endif
	if (!memory)
	{
		*uid = -1;
		memory = (malloc)(bytes);
	}
	return memory;
}

static void packed_memory_free(void *memory, int uid)
{
#ifdef HALO_VITA
	if (uid >= 0)
	{
		vita_host_block_free(uid);
		return;
	}
#else
	(void)uid;
#endif
	if (memory)
		(free)(memory);
}

extern int halo_line_ab_off;

/* (perf/ce-floor-3: the kept value read inline, as collision_flat_mode) */
static unsigned long packed_bsp_mode_seen = ~0UL;
static int packed_bsp_mode_value = -1;

static __attribute__((noinline)) int packed_bsp_mode_refresh(void)
{
	/* (read again at each "@set": a run's A/B, the same fight both ways) */
	extern volatile unsigned long halo_settings_generation;

	if (packed_bsp_mode_value < 0 || packed_bsp_mode_seen != halo_settings_generation)
	{
		packed_bsp_mode_seen = halo_settings_generation;
		const char *setting = getenv("HALO_PACKED_BSP");
		const char *check = getenv("HALO_PACKED_BSP_CHECK");

		packed_bsp_mode_value = setting && atoi(setting) == 0 ? 0 : (check && atoi(check) ? 2 : 1);
	}
	return packed_bsp_mode_value;
}

static __inline__ int packed_bsp_mode(void)
{
	extern volatile unsigned long halo_settings_generation;

	if ((halo_line_ab_off & 1) && halo_epoch_mutator_alone_inline())
		return 0;
	if (__builtin_expect(packed_bsp_mode_value >= 0 && packed_bsp_mode_seen == halo_settings_generation, 1))
		return packed_bsp_mode_value;
	return packed_bsp_mode_refresh();
}

/* (perf/cairo-30fps-2) a model's bsp's bound for lines: a line can stop
only where it enters or leaves the solid space (a solid leaf's cell: the
walk's NONE leaves) or on a two-sided surface (its polygon: the surface
test). Each solid cell is found here as a box holding it - the box of a
node's space split by its plane, exactly as the box's part on either side
(its corners and the crossings of its edges), in double - inside the box of
the bsp's vertices (which holds every surface), widened by a margin for the
float walk: then every point a line stops at lies in that box, and a line
that misses the sphere around it stops nowhere in the bsp. A solid cell
that reaches past it (an open mesh's unbounded solid side), or a bsp
without vertices, deeper than the walk's stack, or with a plane out of its
block: no bound. */
struct bound_box
{
	double low[3], high[3];
};

static boolean bound_box_split(
	struct bound_box const *box,
	real_plane3d const *plane,
	boolean front,
	struct bound_box *part)
{
	double corners[8][3], side[8];
	static const unsigned char edges[12][2] = {
		{ 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 },
	};
	int corner, axis, edge;
	boolean any = FALSE;

	for (corner = 0; corner < 8; corner++)
	{
		for (axis = 0; axis < 3; axis++)
			corners[corner][axis] = (corner >> axis) & 1 ? box->high[axis] : box->low[axis];
		side[corner] = corners[corner][0] * plane->n.i + corners[corner][1] * plane->n.j + corners[corner][2] * plane->n.k -
			plane->d;
	}
#define BOUND_TAKE(point) do { for (axis = 0; axis < 3; axis++) { \
	if (!any || (point)[axis] < part->low[axis]) part->low[axis] = (point)[axis]; \
	if (!any || (point)[axis] > part->high[axis]) part->high[axis] = (point)[axis]; } any = TRUE; } while (0)
	for (corner = 0; corner < 8; corner++)
		if (front ? side[corner] >= 0.0 : side[corner] <= 0.0)
			BOUND_TAKE(corners[corner]);
	for (edge = 0; edge < 12; edge++)
	{
		double a = side[edges[edge][0]], b = side[edges[edge][1]];

		if ((a < 0.0 && b > 0.0) || (a > 0.0 && b < 0.0))
		{
			double t = a / (a - b), crossing[3];

			for (axis = 0; axis < 3; axis++)
				crossing[axis] = corners[edges[edge][0]][axis] +
					(corners[edges[edge][1]][axis] - corners[edges[edge][0]][axis]) * t;
			BOUND_TAKE(crossing);
		}
	}
#undef BOUND_TAKE
	return any;
}

static boolean bound_solid_cells_inside(
	struct collision_bsp const *bsp,
	long node_index,
	struct bound_box const *box,
	struct bound_box const *limit,
	int depth)
{
	struct bsp3d_node const *node;
	struct bound_box part;
	int axis;

	if (node_index & LONG_MIN)
	{
		if (node_index != NONE)
			return TRUE;
		for (axis = 0; axis < 3; axis++)
			if (box->low[axis] < limit->low[axis] || box->high[axis] > limit->high[axis])
				return FALSE;
		return TRUE;
	}
	if (depth >= 256 || node_index >= bsp->bsp3d.nodes.count)
		return FALSE;
	node = TAG_BLOCK_GET_ELEMENT(&bsp->bsp3d.nodes, node_index, struct bsp3d_node);
	if (node->plane_designator < 0 || node->plane_designator >= bsp->bsp3d.planes.count)
		return FALSE;
	{
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(&bsp->bsp3d.planes, node->plane_designator, real_plane3d);

		/* (children[0] behind the plane, [1] in front: the walks') */
		if (bound_box_split(box, plane, FALSE, &part) &&
			!bound_solid_cells_inside(bsp, node->children[0], &part, limit, depth + 1))
		{
			return FALSE;
		}
		if (bound_box_split(box, plane, TRUE, &part) &&
			!bound_solid_cells_inside(bsp, node->children[1], &part, limit, depth + 1))
		{
			return FALSE;
		}
	}
	return TRUE;
}

/* (0: no bound; 1: the vertices' sphere - every feature a sphere test can
report lies in it; 2: lines' too - every point a line can stop at) */
static int collision_bsp_bound_make(
	struct collision_bsp const *bsp,
	real_point3d *center,
	real *radius)
{
	boolean lines;
	struct bound_box limit, start;
	double extent = 0.0, margin;
	long index;
	int axis;

	if (bsp->vertices.count <= 0 || !bsp->vertices.address)
		return FALSE;
	for (index = 0; index < bsp->vertices.count; index++)
	{
		struct collision_vertex const *vertex = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, index, struct collision_vertex);
		double point[3];

		point[0] = vertex->point.x;
		point[1] = vertex->point.y;
		point[2] = vertex->point.z;
		for (axis = 0; axis < 3; axis++)
		{
			if (!(point[axis] == point[axis]) || point[axis] > 1.0e6 || point[axis] < -1.0e6)
				return FALSE;
			if (!index || point[axis] < limit.low[axis])
				limit.low[axis] = point[axis];
			if (!index || point[axis] > limit.high[axis])
				limit.high[axis] = point[axis];
		}
	}
	for (axis = 0; axis < 3; axis++)
		if (limit.high[axis] - limit.low[axis] > extent)
			extent = limit.high[axis] - limit.low[axis];
	margin = extent * 1.0e-3 + 1.0e-3;
	for (axis = 0; axis < 3; axis++)
	{
		limit.low[axis] -= margin;
		limit.high[axis] += margin;
		start.low[axis] = limit.low[axis] - 10.0 * extent - 100.0;
		start.high[axis] = limit.high[axis] + 10.0 * extent + 100.0;
	}
	lines = bound_solid_cells_inside(bsp, 0, &start, &limit, 0);
	center->x = (real)((limit.low[0] + limit.high[0]) * 0.5);
	center->y = (real)((limit.low[1] + limit.high[1]) * 0.5);
	center->z = (real)((limit.low[2] + limit.high[2]) * 0.5);
	{
		double half[3], radius_squared = 0.0;

		for (axis = 0; axis < 3; axis++)
		{
			half[axis] = (limit.high[axis] - limit.low[axis]) * 0.5;
			radius_squared += half[axis] * half[axis];
		}
		*radius = (real)(sqrt(radius_squared) * (1.0 + 1.0e-4) + margin);
	}
	return lines ? 2 : 1;
}

static unsigned long packed_bsp_slot(struct collision_bsp const *bsp)
{
	unsigned long key = (unsigned long)(size_t)bsp;

	key = (key >> 3) * 2654435761UL;
	return (key ^ (key >> 15)) % PACKED_BSP_SLOTS;
}

/* (perf/vita-collision-flat) HALO_COLLISION_FLAT (native_switch.h: 0 the
tag's blocks, 1 the flat surfaces and the pill walks on the packed nodes, 2
both, compared; HALO_NATIVE_TICK=0 off) */
#include "native_switch.h"

/* (perf/ce-floor-3) the switch's kept value read inline while the settings
are unchanged (~1.3k asks a tick from the line tests: each a call far away
in the text, a cold line on the Cortex-A9); a change read as before */
static int collision_flat_mode_value = -1;
static unsigned long collision_flat_mode_seen;

static __attribute__((noinline)) int collision_flat_mode_refresh(void)
{
	halo_native_switch("HALO_COLLISION_FLAT", &collision_flat_mode_value, &collision_flat_mode_seen);
	return collision_flat_mode_value;
}

static __inline__ int collision_flat_mode(void)
{
	extern volatile unsigned long halo_settings_generation;

	if (__builtin_expect(collision_flat_mode_value >= 0 && collision_flat_mode_seen == halo_settings_generation, 1))
		return collision_flat_mode_value;
	return collision_flat_mode_refresh();
}

/* a surface's ring of edges (from the map) walked as the surface tests
walk it - the edge's vertex on the surface's side first, on to the edge
after it on that side - its vertices' points and the vertex and edge indices
written to `vertices` (when given); the ring's length, or NONE for a ring
the tests may not read the same way from a record: one that leaves the
bsp's blocks, does not close within a surface's most edges, has fewer than
three edges, or whose edges' far vertices are not the next edge's near one
(a record holds each vertex once: the test's vertex1 is the next entry) */
static long collision_flat_surface_ring(
	struct collision_bsp const *bsp,
	long surface_index,
	struct collision_flat_vertex *vertices)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, surface_index, struct collision_surface);
	long first_edge_index = surface->first_edge_index;
	long edge_index = first_edge_index;
	long count = 0, first_vertex = NONE, previous_far = NONE;

	do
	{
		struct collision_edge const *edge;
		long near_vertex, far_vertex;
		boolean reverse;

		if (edge_index < 0 || edge_index >= bsp->edges.count || count >= MAXIMUM_EDGES_PER_COLLISION_SURFACE)
			return NONE;
		edge = TAG_BLOCK_GET_ELEMENT(&bsp->edges, edge_index, struct collision_edge);
		reverse = edge->surface_indices[1] == surface_index;
		near_vertex = edge->vertex_indices[reverse];
		far_vertex = edge->vertex_indices[!reverse];
		if (near_vertex < 0 || near_vertex >= bsp->vertices.count || far_vertex < 0 || far_vertex >= bsp->vertices.count)
			return NONE;
		if (count == 0)
			first_vertex = near_vertex;
		else if (near_vertex != previous_far)
			return NONE;
		if (vertices)
		{
			vertices[count].point = TAG_BLOCK_GET_ELEMENT(&bsp->vertices, near_vertex, struct collision_vertex)->point;
			vertices[count].vertex_index = near_vertex;
			vertices[count].edge_index = edge_index;
		}
		previous_far = far_vertex;
		count++;
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != first_edge_index);
	if (count < 3 || previous_far != first_vertex)
		return NONE;
	return count;
}

#define FLAT_RECORD_BYTES(count) ((long)offsetof(struct collision_flat_surface, vertices) + (count) * (long)sizeof(struct collision_flat_vertex))

/* the bytes the bsp's flat surfaces take (the offsets table and the
records), 0 for a bsp with none to flatten */
static long collision_flat_surfaces_size(
	struct collision_bsp const *bsp)
{
	long surface_index, bytes;

	if (bsp->surfaces.count <= 0 || !bsp->surfaces.address || !bsp->edges.address || !bsp->vertices.address ||
		bsp->surfaces.count > MAXIMUM_SURFACES_PER_COLLISION_BSP)
	{
		return 0;
	}
	bytes = ((long)bsp->surfaces.count * (long)sizeof(unsigned long) + 31) & ~31L;
	for (surface_index = 0; surface_index < bsp->surfaces.count; surface_index++)
	{
		long count = collision_flat_surface_ring(bsp, surface_index, NULL);

		if (count != NONE)
			bytes += (FLAT_RECORD_BYTES(count) + 3) & ~3L;
	}
	return bytes;
}

/* the bsp's flat surfaces made in `memory` (collision_flat_surfaces_size
bytes of it, 32-byte aligned); FALSE when the map changed under it */
static boolean collision_flat_surfaces_make(
	struct collision_bsp const *bsp,
	byte *memory,
	long bytes,
	struct collision_flat_surfaces *flat)
{
	unsigned long *offsets = (unsigned long *)memory;
	long surface_index, used;

	used = ((long)bsp->surfaces.count * (long)sizeof(unsigned long) + 31) & ~31L;
	for (surface_index = 0; surface_index < bsp->surfaces.count; surface_index++)
	{
		struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(&bsp->surfaces, surface_index, struct collision_surface);
		struct collision_flat_surface *record = (struct collision_flat_surface *)(memory + used);
		long count;

		offsets[surface_index] = FLAT_NONE;
		if (used + FLAT_RECORD_BYTES(MAXIMUM_EDGES_PER_COLLISION_SURFACE) > bytes)
		{
			count = collision_flat_surface_ring(bsp, surface_index, NULL);
			if (count == NONE)
				continue;
			if (used + FLAT_RECORD_BYTES(count) > bytes)
				return FALSE;
		}
		count = collision_flat_surface_ring(bsp, surface_index, record->vertices);
		if (count == NONE)
			continue;
		record->plane_designator = surface->plane_designator;
		record->first_edge_index = surface->first_edge_index;
		record->flags = surface->flags;
		record->breakable_surface_index = surface->breakable_surface_index;
		record->material_index = surface->material_index;
		record->count = count;
		offsets[surface_index] = (unsigned long)used;
		used += (FLAT_RECORD_BYTES(count) + 3) & ~3L;
	}
	flat->surface_count = bsp->surfaces.count;
	flat->offsets = offsets;
	flat->records = memory;
	return TRUE;
}

/* the flat surfaces of a packed bsp (looked up, never made: after
collision_bsp_packed_nodes), NULL when it has none or the switch is off */
static __attribute__((noinline)) struct collision_flat_surfaces const *collision_bsp_flat_lookup_slow(
	struct collision_bsp const *bsp)
{
	unsigned long slot, probe;

	if (!bsp || !collision_flat_mode() ||
		__atomic_load_n(&packed_bsp_generation, __ATOMIC_ACQUIRE) != halo_map_generation)
	{
		return NULL;
	}
	slot = packed_bsp_slot(bsp);
	for (probe = 0; probe < PACKED_BSP_SLOTS; probe++, slot = (slot + 1) % PACKED_BSP_SLOTS)
	{
		struct collision_bsp const *kept = __atomic_load_n(&packed_bsp_slots[slot].bsp, __ATOMIC_ACQUIRE);

		if (kept == bsp)
		{
			if (packed_bsp_slots[slot].flat.records && packed_bsp_slots[slot].nodes &&
				packed_bsp_slots[slot].nodes_address == bsp->bsp3d.nodes.address &&
				packed_bsp_slots[slot].node_count == bsp->bsp3d.nodes.count &&
				packed_bsp_slots[slot].flat.surface_count == bsp->surfaces.count)
			{
				return &packed_bsp_slots[slot].flat;
			}
			return NULL;
		}
		if (!kept)
			break;
	}
	return NULL;
}

/* (perf/ce-floor-3: its usual answer inline - a bsp kept in its first slot -
as collision_bsp_packed_nodes; anything else the function above) */
static __inline__ struct collision_flat_surfaces const *collision_bsp_flat_lookup(
	struct collision_bsp const *bsp)
{
	unsigned long slot;

	if (!bsp || !collision_flat_mode() ||
		__atomic_load_n(&packed_bsp_generation, __ATOMIC_ACQUIRE) != halo_map_generation)
	{
		return NULL;
	}
	slot = packed_bsp_slot(bsp);
	if (__builtin_expect(__atomic_load_n(&packed_bsp_slots[slot].bsp, __ATOMIC_ACQUIRE) == bsp, 1))
	{
		if (packed_bsp_slots[slot].flat.records && packed_bsp_slots[slot].nodes &&
			packed_bsp_slots[slot].nodes_address == bsp->bsp3d.nodes.address &&
			packed_bsp_slots[slot].node_count == bsp->bsp3d.nodes.count &&
			packed_bsp_slots[slot].flat.surface_count == bsp->surfaces.count)
		{
			return &packed_bsp_slots[slot].flat;
		}
		return NULL;
	}
	return collision_bsp_flat_lookup_slow(bsp);
}

/* the packed nodes of the bsp, NULL when it has none (yet) */
static __attribute__((noinline)) struct collision_bsp_packed_node const *collision_bsp_packed_nodes_slow(
	struct collision_bsp const *bsp)
{
	unsigned long slot, probe;
	long index, plane_count, node_count;
	struct collision_bsp_packed_node *nodes;
	void *allocation = NULL;
	int allocation_block = -1;
	boolean level, flat_wanted;
	long flat_size;
	byte *flat_memory = NULL;

	if (!bsp || (node_count = bsp->bsp3d.nodes.count) < PACKED_BSP_MINIMUM_NODES || !packed_bsp_mode())
		return NULL;
	slot = packed_bsp_slot(bsp);
	if (__atomic_load_n(&packed_bsp_generation, __ATOMIC_ACQUIRE) == halo_map_generation)
	{
		for (probe = 0; probe < PACKED_BSP_SLOTS; probe++, slot = (slot + 1) % PACKED_BSP_SLOTS)
		{
			struct collision_bsp const *kept = __atomic_load_n(&packed_bsp_slots[slot].bsp, __ATOMIC_ACQUIRE);

			if (kept == bsp)
			{
				if (packed_bsp_slots[slot].nodes_address == bsp->bsp3d.nodes.address &&
					packed_bsp_slots[slot].node_count == node_count &&
					packed_bsp_slots[slot].planes_address == bsp->bsp3d.planes.address)
				{
					return packed_bsp_slots[slot].nodes;
				}
				return NULL;
			}
			if (!kept)
				break;
		}
		if (probe == PACKED_BSP_SLOTS)
			return NULL;
	}
	/* (made by the tick alone, one at a time; another thread meanwhile
	walks the tag's nodes) */
	if (!halo_epoch_mutator_alone_inline() || __atomic_exchange_n(&packed_bsp_lock, 1, __ATOMIC_ACQUIRE))
		return NULL;
	if (packed_bsp_generation != halo_map_generation)
	{
		/* (a new map: the last one's freed - nothing walks them now; the
		C library's free, not cseries.h's tracked one, whose list the main
		thread may be changing) */
		for (index = 0; index < PACKED_BSP_SLOTS; index++)
			__atomic_store_n(&packed_bsp_slots[index].bsp, NULL, __ATOMIC_RELEASE);
		for (index = 0; index < (long)NUMBEROF(packed_bsp_level_allocation); index++)
		{
			if (packed_bsp_level_allocation[index])
				packed_memory_free(packed_bsp_level_allocation[index], packed_bsp_level_block[index]);
			packed_bsp_level_allocation[index] = NULL;
			packed_bsp_level_block[index] = -1;
		}
		packed_bsp_arena_used = 0;
		packed_bsp_count = packed_bsp_nodes = 0;
		flat_model_arena_used = 0;
		flat_count = flat_surfaces = flat_bytes = flat_left_out = 0;
		__atomic_store_n(&packed_bsp_generation, halo_map_generation, __ATOMIC_RELEASE);
	}
	slot = packed_bsp_slot(bsp);
	for (probe = 0; probe < PACKED_BSP_SLOTS && packed_bsp_slots[slot].bsp && packed_bsp_slots[slot].bsp != bsp; probe++)
		slot = (slot + 1) % PACKED_BSP_SLOTS;
	if (probe == PACKED_BSP_SLOTS || packed_bsp_slots[slot].bsp || probe >= PACKED_BSP_SLOTS / 2)
	{
		/* (the table full, or kept meanwhile) */
		__atomic_store_n(&packed_bsp_lock, 0, __ATOMIC_RELEASE);
		return NULL;
	}
	nodes = NULL;
	plane_count = bsp->bsp3d.planes.count;
	level = bsp == global_collision_bsp;
	flat_wanted = collision_flat_mode() != 0;
	flat_size = flat_wanted ? collision_flat_surfaces_size(bsp) : 0;
	if (level)
	{
		for (index = 0; index < (long)NUMBEROF(packed_bsp_level_allocation) && packed_bsp_level_allocation[index]; index++)
			;
		if (index < (long)NUMBEROF(packed_bsp_level_allocation) && bsp->bsp3d.nodes.address &&
			(allocation = packed_memory_alloc("halo collision flat", (unsigned long)node_count * sizeof(*nodes) + 32 + flat_size + 32,
				&allocation_block)) != NULL)
		{
			nodes = (struct collision_bsp_packed_node *)(((unsigned long)(size_t)allocation + 31) & ~31UL);
			flat_memory = (byte *)(((unsigned long)(size_t)(nodes + node_count) + 31) & ~31UL);
		}
	}
	else
	{
		if (!packed_bsp_arena_allocation &&
			(packed_bsp_arena_allocation = (malloc)(PACKED_BSP_ARENA_NODES * sizeof(*nodes) + 32)) != NULL)
		{
			packed_bsp_arena = (struct collision_bsp_packed_node *)(((unsigned long)(size_t)packed_bsp_arena_allocation + 31) & ~31UL);
		}
		if (packed_bsp_arena && bsp->bsp3d.nodes.address && packed_bsp_arena_used + node_count <= PACKED_BSP_ARENA_NODES)
			nodes = packed_bsp_arena + packed_bsp_arena_used;
	}
	if (nodes)
	{
		for (index = 0; index < node_count; index++)
		{
			struct bsp3d_node const *node = TAG_BLOCK_GET_ELEMENT(&bsp->bsp3d.nodes, index, struct bsp3d_node);
			real_plane3d const *plane;

			if (node->plane_designator < 0 || node->plane_designator >= plane_count)
				break;
			plane = TAG_BLOCK_GET_ELEMENT(&bsp->bsp3d.planes, node->plane_designator, real_plane3d);
			nodes[index].n_i = plane->n.i;
			nodes[index].n_j = plane->n.j;
			nodes[index].n_k = plane->n.k;
			nodes[index].d = plane->d;
			nodes[index].children[0] = node->children[0];
			nodes[index].children[1] = node->children[1];
			nodes[index].plane_designator = node->plane_designator;
			nodes[index].pad = 0;
		}
		if (index < node_count)
		{
			/* (a plane index out of the block: the tag's walk, as before) */
			nodes = NULL;
			if (allocation)
				packed_memory_free(allocation, allocation_block);
			flat_memory = NULL;
		}
		else if (level)
		{
			long free_index;

			for (free_index = 0; packed_bsp_level_allocation[free_index]; free_index++)
				;
			packed_bsp_level_allocation[free_index] = allocation;
			packed_bsp_level_block[free_index] = allocation_block;
			packed_bsp_level_bytes[free_index] = (unsigned long)node_count * sizeof(*nodes) + 32 + flat_size + 32;
			platform_log("collision: the level's bsp packed (%ld nodes, %ld KB; HALO_PACKED_BSP=0 off)",
				node_count, (long)(node_count * (long)sizeof(*nodes) / 1024));
		}
		else
			packed_bsp_arena_used += node_count;
		if (nodes)
		{
			packed_bsp_count++;
			packed_bsp_nodes += node_count;
		}
	}
	/* (perf/vita-collision-flat) the flat surfaces beside the nodes: the
	level's in its block, a model's from the arena (one it has no room for
	left as the tag's) */
	packed_bsp_slots[slot].flat.surface_count = 0;
	packed_bsp_slots[slot].flat.offsets = NULL;
	packed_bsp_slots[slot].flat.records = NULL;
	if (nodes && flat_size > 0)
	{
		if (!level)
		{
			if (!flat_model_arena_allocation &&
				(flat_model_arena_allocation = packed_memory_alloc("halo collision flat models", FLAT_MODEL_ARENA_BYTES + 32,
					&flat_model_arena_block)) != NULL)
			{
				flat_model_arena = (byte *)(((unsigned long)(size_t)flat_model_arena_allocation + 31) & ~31UL);
			}
			flat_memory = NULL;
			if (flat_model_arena && flat_model_arena_used + flat_size <= FLAT_MODEL_ARENA_BYTES)
				flat_memory = flat_model_arena + flat_model_arena_used;
		}
		if (flat_memory && collision_flat_surfaces_make(bsp, flat_memory, flat_size, &packed_bsp_slots[slot].flat))
		{
			if (!level)
				flat_model_arena_used += (flat_size + 31) & ~31L;
			flat_count++;
			flat_surfaces += bsp->surfaces.count;
			flat_bytes += flat_size;
			if (level)
				platform_log("collision: the level's surfaces flattened (%ld surfaces, %ld KB; HALO_COLLISION_FLAT=0 off)",
					(long)bsp->surfaces.count, flat_size / 1024);
		}
		else
			flat_left_out++;
		if (!level && collision_flat_mode() == 2)
			platform_log("collision flat: %ld bsps flattened (%ld surfaces, %ld KB), %ld left out; arena %ld of %ld KB",
				flat_count, flat_surfaces, flat_bytes / 1024, flat_left_out, flat_model_arena_used / 1024,
				(long)(FLAT_MODEL_ARENA_BYTES / 1024));
	}
	/* (a model's: its lines' bound) */
	packed_bsp_slots[slot].bounded = (signed char)(!level && nodes ?
		collision_bsp_bound_make(bsp, &packed_bsp_slots[slot].bound_center, &packed_bsp_slots[slot].bound_radius) : 0);
	if (packed_bsp_slots[slot].bounded == 2)
		packed_bsp_bounded++;
	if (!level && nodes && packed_bsp_mode() == 2)
	{
		static long sphere_only;

		sphere_only += packed_bsp_slots[slot].bounded == 1;
		platform_log("packed bsp bounds: %ld bsps packed (%ld nodes), %ld bound for lines, %ld for spheres only; this one %ld nodes: %d",
			packed_bsp_count, packed_bsp_nodes, packed_bsp_bounded, sphere_only, node_count, packed_bsp_slots[slot].bounded);
	}
	/* (kept either way: a bsp left unpacked is not tried again) */
	packed_bsp_slots[slot].nodes_address = bsp->bsp3d.nodes.address;
	packed_bsp_slots[slot].node_count = node_count;
	packed_bsp_slots[slot].planes_address = bsp->bsp3d.planes.address;
	packed_bsp_slots[slot].nodes = nodes;
	__atomic_store_n(&packed_bsp_slots[slot].bsp, bsp, __ATOMIC_RELEASE);
	__atomic_store_n(&packed_bsp_lock, 0, __ATOMIC_RELEASE);
	return nodes;
}

/* (perf/ce-floor-3) the usual answer inline: a bsp kept in its first slot
(the probe's first step) answered as collision_bsp_packed_nodes_slow
answers it; anything else (another slot, none yet, a new map) that function,
which asks again from the start. Every line test asks (~1.1k a tick in Halo
CE's fights): the call into the 1.7 KB function that also makes the nodes
was a cold line each time */
static __inline__ struct collision_bsp_packed_node const *collision_bsp_packed_nodes(
	struct collision_bsp const *bsp)
{
	long node_count;

	if (!bsp || (node_count = bsp->bsp3d.nodes.count) < PACKED_BSP_MINIMUM_NODES || !packed_bsp_mode())
		return NULL;
	if (__builtin_expect(__atomic_load_n(&packed_bsp_generation, __ATOMIC_ACQUIRE) == halo_map_generation, 1))
	{
		unsigned long slot = packed_bsp_slot(bsp);

		if (__builtin_expect(__atomic_load_n(&packed_bsp_slots[slot].bsp, __ATOMIC_ACQUIRE) == bsp, 1))
		{
			if (packed_bsp_slots[slot].nodes_address == bsp->bsp3d.nodes.address &&
				packed_bsp_slots[slot].node_count == node_count &&
				packed_bsp_slots[slot].planes_address == bsp->bsp3d.planes.address)
			{
				return packed_bsp_slots[slot].nodes;
			}
			return NULL;
		}
	}
	return collision_bsp_packed_nodes_slow(bsp);
}

/* (perf/cairo-30fps-2) a model's bsp's sphere outside which no line stops
(collision_bsp_bound_make); FALSE when it has none (yet) */
static boolean collision_bsp_bound_get(
	struct collision_bsp const *bsp,
	int needed,
	real_point3d *center,
	real *radius);

boolean collision_bsp_vector_bound(
	struct collision_bsp const *bsp,
	real_point3d *center,
	real *radius)
{
	return collision_bsp_bound_get(bsp, 2, center, radius);
}

/* (a model's bsp's sphere outside which a sphere test reports no feature) */
boolean collision_bsp_sphere_bound(
	struct collision_bsp const *bsp,
	real_point3d *center,
	real *radius)
{
	return collision_bsp_bound_get(bsp, 1, center, radius);
}

static boolean collision_bsp_bound_get(
	struct collision_bsp const *bsp,
	int needed,
	real_point3d *center,
	real *radius)
{
	unsigned long slot, probe;

	if (!collision_bsp_packed_nodes(bsp))
		return FALSE;
	slot = packed_bsp_slot(bsp);
	for (probe = 0; probe < PACKED_BSP_SLOTS; probe++, slot = (slot + 1) % PACKED_BSP_SLOTS)
	{
		struct collision_bsp const *kept = __atomic_load_n(&packed_bsp_slots[slot].bsp, __ATOMIC_ACQUIRE);

		if (kept == bsp)
		{
			if (packed_bsp_slots[slot].bounded < needed)
				return FALSE;
			*center = packed_bsp_slots[slot].bound_center;
			*radius = packed_bsp_slots[slot].bound_radius;
			return TRUE;
		}
		if (!kept)
			break;
	}
	return FALSE;
}

/* (perf/cairo-30fps-2) the packed nodes of a bsp3d that is a packed
collision bsp's own (its first field), NULL otherwise - looked up, never
made: bsp3d.c's point tests on the level's bsp */
void const *collision_bsp_packed_lookup(void const *bsp3d)
{
	unsigned long slot, probe;

	if (!bsp3d || !packed_bsp_mode() ||
		__atomic_load_n(&packed_bsp_generation, __ATOMIC_ACQUIRE) != halo_map_generation)
	{
		return NULL;
	}
	slot = packed_bsp_slot((struct collision_bsp const *)bsp3d);
	for (probe = 0; probe < PACKED_BSP_SLOTS; probe++, slot = (slot + 1) % PACKED_BSP_SLOTS)
	{
		struct collision_bsp const *kept = __atomic_load_n(&packed_bsp_slots[slot].bsp, __ATOMIC_ACQUIRE);

		if ((void const *)kept == bsp3d)
		{
			struct collision_bsp const *bsp = kept;

			if (packed_bsp_slots[slot].nodes && packed_bsp_slots[slot].nodes_address == bsp->bsp3d.nodes.address &&
				packed_bsp_slots[slot].node_count == bsp->bsp3d.nodes.count &&
				packed_bsp_slots[slot].planes_address == bsp->bsp3d.planes.address)
			{
				return packed_bsp_slots[slot].nodes;
			}
			return NULL;
		}
		if (!kept)
			break;
	}
	return NULL;
}

/* (the two below) every packed and flattened copy let go, under the lock
taken once (the tick packing meanwhile: nothing let go, the next map's
first packing frees them as before); arenas_too: the models' two arenas
as well, as a map goes */
static void packed_bsp_let_go(int arenas_too)
{
	unsigned long freed = 0, arenas = 0;
	long index, level_copies = 0;

	if (__atomic_exchange_n(&packed_bsp_lock, 1, __ATOMIC_ACQUIRE))
		return;
	/* (every lookup misses from here: collision_bsp_packed_nodes' reset
	finds nothing more to free) */
	__atomic_store_n(&packed_bsp_generation, ~0UL, __ATOMIC_RELEASE);
	for (index = 0; index < PACKED_BSP_SLOTS; index++)
		__atomic_store_n(&packed_bsp_slots[index].bsp, NULL, __ATOMIC_RELEASE);
	for (index = 0; index < (long)NUMBEROF(packed_bsp_level_allocation); index++)
	{
		if (packed_bsp_level_allocation[index])
		{
			packed_memory_free(packed_bsp_level_allocation[index], packed_bsp_level_block[index]);
			freed += packed_bsp_level_bytes[index];
			level_copies++;
		}
		packed_bsp_level_allocation[index] = NULL;
		packed_bsp_level_block[index] = -1;
		packed_bsp_level_bytes[index] = 0;
	}
	packed_bsp_arena_used = 0;
	packed_bsp_count = packed_bsp_nodes = 0;
	flat_model_arena_used = 0;
	flat_count = flat_surfaces = flat_bytes = flat_left_out = 0;
	if (arenas_too)
	{
		if (packed_bsp_arena_allocation)
		{
			(free)(packed_bsp_arena_allocation);
			arenas += PACKED_BSP_ARENA_NODES * sizeof(struct collision_bsp_packed_node) + 32;
		}
		packed_bsp_arena_allocation = NULL;
		packed_bsp_arena = NULL;
		if (flat_model_arena_allocation)
		{
			packed_memory_free(flat_model_arena_allocation, flat_model_arena_block);
			arenas += FLAT_MODEL_ARENA_BYTES + 32;
		}
		flat_model_arena_allocation = NULL;
		flat_model_arena_block = -1;
		flat_model_arena = NULL;
	}
	__atomic_store_n(&packed_bsp_lock, 0, __ATOMIC_RELEASE);
	if (arenas_too && (level_copies || arenas))
		platform_log("collision: the packed and flat copies let go with the map (%ld level copies, %lu KB; the models' arenas, %lu KB)",
			level_copies, freed / 1024, arenas / 1024);
	else if (level_copies)
		platform_log("collision: the structure bsps' packed and flat copies let go for the switch (%ld, %lu KB)", level_copies,
			freed / 1024);
}

/* (scenario.c, a structure BSP switch: the old BSP let go, before the next
one is read) every packed and flattened copy let go - the level's BSPs' (a
block each, 1955 KB for Cairo's BSP 0: kept through the level, all four
slots filled by Cairo's BSP 4, while the switch's world read had 4 MB of
user RAM - the dev Vita's Quality run, Nov 11) and the models' (their arena
kept, filled again); the loaded BSP and the models are packed again as the
tick first tests them, as after a new map. Nothing walks them now: the tick
is in the switch or between ticks, the frame's render waited for */
void collision_bsp_packed_structure_bsp_released(void)
{
	packed_bsp_let_go(FALSE);
}

/* (scenario.c, a map unloaded: its tags about to go) as a switch, and the
models' two arenas too - the packed nodes' (1 MB of the C heap) and the
flat surfaces' (1.5 MB, user RAM on the Vita) - which a switch keeps for its
next BSP. Before, all of it waited for the next map's first packing, after
that map's make: a second Halo 2 multiplayer map in one launch was made with
the last one's copies held (a Vita tester's Zanzibar after Turf; the dev
Vita's 25-map chain stopped at the 8th, "out of memory by the gathers").
Made again, the same, as the next map's tick first tests them */
void collision_bsp_packed_map_unloaded(void)
{
	packed_bsp_let_go(TRUE);
}

int collision_bsp_packed_mode(void)
{
	return packed_bsp_mode();
}
#endif

boolean collision_bsp_test_vector(
	unsigned long flags,
	struct collision_bsp const *bsp,
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	real_point3d const *point,
	real_vector3d const *vector,
	real maximum_t,
	struct collision_bsp_test_vector_result *result)
{
	struct collision_bsp_test_vector_context context;
	short collision_function = 4 + (bsp == global_collision_bsp);
	boolean return_value;
	real t;

	collision_log_usage(collision_function);
	collision_log_start_time(&collision_bsp_usage_times.vector);

	context.flags = flags;
	context.bsp = bsp;
	context.breakable_surface_count = breakable_surface_count;
	context.breakable_surface_flags = breakable_surface_flags;
	context.point = point;
	context.vector = vector;
	context.result = result;
	result->t = maximum_t < 0.f ? 0.f : maximum_t;
	context.last_leaf_index = NONE;
	context.last_plane_index = NONE;
	result->leaf_count = 0;
	context.last_contents = _contents_unknown;

	t = PIN(maximum_t, 0.f, 1.f);
#ifdef HALO_LINUX
	context.packed = collision_bsp_packed_nodes(bsp);
	context.flat = context.packed ? collision_bsp_flat_lookup(bsp) : NULL;
	if (context.flat && collision_flat_mode() == 2 && halo_epoch_mutator_alone_inline())
	{
		/* (perf/vita-collision-flat, mode 2: the tag's surfaces beside, compared) */
		static unsigned long checks, differ;
		static struct collision_bsp_test_vector_result tag_result;
		struct collision_bsp_test_vector_context tag_context = context;
		boolean tag_return;

		tag_result.t = result->t;
		tag_result.leaf_count = 0;
		tag_context.result = &tag_result;
		tag_context.flat = NULL;
		return_value = collision_bsp_test_vector_recursive(&context, 0, 0.f, t);
		tag_return = collision_bsp_test_vector_recursive(&tag_context, 0, 0.f, t);
		checks++;
		if (tag_return != return_value || memcmp(&tag_result.t, &result->t, sizeof(real)) || tag_result.leaf_count != result->leaf_count ||
			memcmp(tag_result.leaf_indices, result->leaf_indices, MIN(result->leaf_count, 256) * sizeof(long)) ||
			tag_context.last_plane_index != context.last_plane_index ||
			(return_value && (tag_result.plane != result->plane || tag_result.surface_index != result->surface_index ||
				tag_result.plane_designator != result->plane_designator || tag_result.flags != result->flags ||
				tag_result.breakable_surface_index != result->breakable_surface_index ||
				tag_result.material_index != result->material_index)))
		{
			if (differ++ < 8)
				platform_log("collision flat check: a line's answer differs (%lu of %lu)", differ, checks);
		}
		if (checks % 20000 == 0)
			platform_log("collision flat check: %lu lines, %lu differ", checks, differ);
		collision_log_end_time(collision_function, collision_bsp_usage_times.vector.QuadPart);
		return return_value;
	}
	if (context.packed && packed_bsp_mode() == 2)
	{
		/* (HALO_PACKED_BSP_CHECK=1: the tag's walk beside, compared) */
		static unsigned long checks, differ;
		static struct collision_bsp_test_vector_result tag_result;
		struct collision_bsp_test_vector_context tag_context = context;
		boolean tag_return;

		if (halo_epoch_mutator_alone_inline())
		{
			tag_result.t = result->t;
			tag_result.leaf_count = 0;
			tag_context.result = &tag_result;
			tag_context.packed = NULL;
			tag_context.flat = NULL;
			{
				unsigned long long from, to;
				int level = bsp == global_collision_bsp;

				if (checks & 1)
				{
					from = PACKED_NOW();
					return_value = collision_bsp_test_vector_recursive(&context, 0, 0.f, t);
					to = PACKED_NOW();
					tag_return = collision_bsp_test_vector_recursive(&tag_context, 0, 0.f, t);
					packed_timing_add(0, level, 1, to - from);
				}
				else
				{
					from = PACKED_NOW();
					tag_return = collision_bsp_test_vector_recursive(&tag_context, 0, 0.f, t);
					to = PACKED_NOW();
					return_value = collision_bsp_test_vector_recursive(&context, 0, 0.f, t);
					packed_timing_add(0, level, 0, to - from);
				}
			}
			checks++;
			if (tag_return != return_value || tag_result.t != result->t || tag_result.leaf_count != result->leaf_count ||
				memcmp(tag_result.leaf_indices, result->leaf_indices, MIN(result->leaf_count, 256) * sizeof(long)) ||
				tag_context.last_plane_index != context.last_plane_index ||
				(return_value && (tag_result.plane != result->plane || tag_result.surface_index != result->surface_index ||
					tag_result.plane_designator != result->plane_designator || tag_result.flags != result->flags ||
					tag_result.breakable_surface_index != result->breakable_surface_index ||
					tag_result.material_index != result->material_index)))
			{
				if (differ++ < 8)
					platform_log("packed bsp check: a line's answer differs (%lu of %lu)", differ, checks);
			}
			if (checks % 20000 == 0)
			{
				platform_log("packed bsp check: %lu lines, %lu differ", checks, differ);
				packed_timing_log();
			}
			collision_log_end_time(collision_function, collision_bsp_usage_times.vector.QuadPart);
			return return_value;
		}
	}
#endif
	return_value = collision_bsp_test_vector_recursive(&context, 0, 0.f, t);
	collision_log_end_time(
		collision_function,
		collision_bsp_usage_times.vector.QuadPart);

	return return_value;
}

/* ---------- private code */

#ifdef HALO_LINUX
/* (port) real_math.c's fast_vector_intersects_sphere, the same arithmetic
in the same order, inline in the surface walk */
static __inline__ boolean collision_vector_intersects_sphere(
	real_point3d const *point,
	real_vector3d const *vector,
	real_point3d const *center,
	real radius)
{
	real_point3d p = {point->x-center->x, point->y-center->y, point->z - center->z};
	real c = (p.x*p.x) + (p.y*p.y) + (p.z*p.z) - (radius*radius);
	real b, a, disc, neg_a_minus_b;

	if (c < 0.f)
		return TRUE;
	b = vector->i*p.x + vector->j*p.y + vector->k*p.z;
	if (b >= 0.f)
		return FALSE;
	a = vector->i*vector->i + vector->j*vector->j + vector->k*vector->k;
	disc = b * b - a * c;
	if (disc <= 0.f)
		return FALSE;
	neg_a_minus_b = -a - b;
	if (neg_a_minus_b < 0.f)
		return TRUE;
	return neg_a_minus_b * neg_a_minus_b < disc;
}
#endif

static void add_feature(
	long *count,
	long *indices,
	long index)
{
	short feature_index;

	for (feature_index = 0; feature_index < *count; feature_index++)
	{
		if (indices[feature_index] == index)
			return;
	}

	if (*count < 256)
	{
		indices[*count] = index;
		(*count)++;
	}

	return;
}

static void collision_surface_test_sphere(
	struct collision_bsp_test_sphere_context *data,
	long surface_index)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&data->bsp->surfaces,
		surface_index,
		struct collision_surface);
	byte breakable_surface_index;
	long edge_index;
	real radius_squared;
	boolean hit_feature = FALSE;

	if (TEST_FLAG(surface->flags, _collision_surface_breakable_bit))
	{
		breakable_surface_index = surface->breakable_surface_index;
		if (breakable_surface_index < data->breakable_surface_count &&
			!BIT_VECTOR_TEST_FLAG(
				(long const *)data->breakable_surface_flags,
				breakable_surface_index))
		{
			return;
		}
	}

	radius_squared = data->radius * data->radius;
#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the surface's record: the ring's vertices
	in its order, the next entry the edge's far vertex (the first after the
	last), the same arithmetic */
	{
		struct collision_flat_surface const *flat = collision_flat_surface_get(data->flat, surface_index);

		if (flat)
		{
			struct collision_flat_vertex const *vertices = flat->vertices;
			long count = flat->count, index;

			for (index = 0; index < count; index++)
			{
				struct collision_flat_vertex const *vertex0 = &vertices[index];
				struct collision_flat_vertex const *vertex1 = &vertices[index + 1 < count ? index + 1 : 0];
				real delta_x = vertex0->point.x - data->center->x;
				real delta_y = vertex0->point.y - data->center->y;
				real delta_z = vertex0->point.z - data->center->z;
				real distance_squared =
					delta_x * delta_x +
					delta_y * delta_y +
					delta_z * delta_z;
				real_vector3d edge_vector;

				if (distance_squared <= radius_squared)
				{
					add_feature(
						&data->result->vertex_count,
						data->result->vertex_indices,
						vertex0->vertex_index);
					hit_feature = TRUE;
				}
				vector_from_points3d(&vertex0->point, &vertex1->point, &edge_vector);
				if (collision_vector_intersects_sphere(
					&vertex0->point,
					&edge_vector,
					data->center,
					data->radius))
				{
					add_feature(
						&data->result->edge_count,
						data->result->edge_indices,
						vertex0->edge_index);
					hit_feature = TRUE;
				}
			}
			if (!hit_feature)
			{
				for (index = 0; index < count; index++)
				{
					struct collision_flat_vertex const *vertex0 = &vertices[index];
					struct collision_flat_vertex const *vertex1 = &vertices[index + 1 < count ? index + 1 : 0];
					real_point2d point0;
					real_point2d point1;
					real_vector2d vector0;
					real_vector2d vector1;

					project_point3d(
						&vertex0->point,
						data->projection_axis,
						data->projection_sign,
						&point0);
					project_point3d(
						&vertex1->point,
						data->projection_axis,
						data->projection_sign,
						&point1);
					vector_from_points2d(&data->center2d, &point0, &vector0);
					vector_from_points2d(&data->center2d, &point1, &vector1);
					if (cross_product2d(&vector0, &vector1) < 0.f)
						return;
				}
			}
			add_feature(
				&data->result->surface_count,
				data->result->surface_indices,
				surface_index);
			return;
		}
	}
	/* (port) the vertex and the edge tests in one walk round the surface:
	the vertices go to their list and the edges to theirs in the same order
	as two walks put them, with the same values; the edge test is
	fast_vector_intersects_sphere's, inline */
	edge_index = surface->first_edge_index;
	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->edges,
			edge_index,
			struct collision_edge);
		boolean reverse = edge->surface_indices[1] == surface_index;
		long vertex_index = edge->vertex_indices[reverse];
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			vertex_index,
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);
		real delta_x = vertex0->point.x - data->center->x;
		real delta_y = vertex0->point.y - data->center->y;
		real delta_z = vertex0->point.z - data->center->z;
		real distance_squared =
			delta_x * delta_x +
			delta_y * delta_y +
			delta_z * delta_z;
		real_vector3d edge_vector;

		if (distance_squared <= radius_squared)
		{
			add_feature(
				&data->result->vertex_count,
				data->result->vertex_indices,
				vertex_index);
			hit_feature = TRUE;
		}
		vector_from_points3d(&vertex0->point, &vertex1->point, &edge_vector);
		if (collision_vector_intersects_sphere(
			&vertex0->point,
			&edge_vector,
			data->center,
			data->radius))
		{
			add_feature(
				&data->result->edge_count,
				data->result->edge_indices,
				edge_index);
			hit_feature = TRUE;
		}

		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != surface->first_edge_index);
#else
	edge_index = surface->first_edge_index;
	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->edges,
			edge_index,
			struct collision_edge);
		boolean reverse = edge->surface_indices[1] == surface_index;
		long vertex_index = edge->vertex_indices[reverse];
		struct collision_vertex const *vertex = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			vertex_index,
			struct collision_vertex);
		real delta_x = vertex->point.x - data->center->x;
		real delta_y = vertex->point.y - data->center->y;
		real delta_z = vertex->point.z - data->center->z;
		real distance_squared =
			delta_x * delta_x +
			delta_y * delta_y +
			delta_z * delta_z;

		if (distance_squared <= radius_squared)
		{
			add_feature(
				&data->result->vertex_count,
				data->result->vertex_indices,
				vertex_index);
			hit_feature = TRUE;
		}

		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != surface->first_edge_index);

	edge_index = surface->first_edge_index;
	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->edges,
			edge_index,
			struct collision_edge);
		boolean reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);
		real_vector3d edge_vector;

		vector_from_points3d(&vertex0->point, &vertex1->point, &edge_vector);
		if (fast_vector_intersects_sphere(
			&vertex0->point,
			&edge_vector,
			data->center,
			data->radius))
		{
			add_feature(
				&data->result->edge_count,
				data->result->edge_indices,
				edge_index);
			hit_feature = TRUE;
		}

		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != surface->first_edge_index);
#endif

	if (!hit_feature)
	{
		edge_index = surface->first_edge_index;
		do
		{
			struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
				&data->bsp->edges,
				edge_index,
				struct collision_edge);
			boolean reverse = edge->surface_indices[1] == surface_index;
			struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
				&data->bsp->vertices,
				edge->vertex_indices[reverse],
				struct collision_vertex);
			struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
				&data->bsp->vertices,
				edge->vertex_indices[!reverse],
				struct collision_vertex);
			real_point2d point0;
			real_point2d point1;
			real_vector2d vector0;
			real_vector2d vector1;

			project_point3d(
				&vertex0->point,
				data->projection_axis,
				data->projection_sign,
				&point0);
			project_point3d(
				&vertex1->point,
				data->projection_axis,
				data->projection_sign,
				&point1);
			vector_from_points2d(&data->center2d, &point0, &vector0);
			vector_from_points2d(&data->center2d, &point1, &vector1);
			if (cross_product2d(&vector0, &vector1) < 0.f)
				return;

			edge_index = edge->edge_indices[reverse];
		}
		while (edge_index != surface->first_edge_index);
	}

	add_feature(
		&data->result->surface_count,
		data->result->surface_indices,
		surface_index);

	return;
}

static boolean collision_surface_test_point(
	struct collision_bsp const *bsp,
#ifdef HALO_LINUX
	struct collision_flat_surfaces const *flat_surfaces,
#endif
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	long surface_index,
	short projection,
	boolean sign,
	real_point2d const *point)
{
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&bsp->surfaces,
		surface_index,
		struct collision_surface);
	long edge_index;

	if (TEST_FLAG(surface->flags, _collision_surface_breakable_bit))
	{
		byte breakable_surface_index = surface->breakable_surface_index;

		if (breakable_surface_index < breakable_surface_count &&
			!BIT_VECTOR_TEST_FLAG(
				(long const *)breakable_surface_flags,
				breakable_surface_index))
		{
			return FALSE;
		}
	}

#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the surface's record (above) */
	{
		struct collision_flat_surface const *flat = collision_flat_surface_get(flat_surfaces, surface_index);

		if (flat)
		{
			long count = flat->count, index;

			for (index = 0; index < count; index++)
			{
				struct collision_flat_vertex const *vertex0 = &flat->vertices[index];
				struct collision_flat_vertex const *vertex1 = &flat->vertices[index + 1 < count ? index + 1 : 0];
				real_point2d point0;
				real_point2d point1;
				real_vector2d vector0;
				real_vector2d vector1;

				project_point3d(&vertex0->point, projection, sign, &point0);
				project_point3d(&vertex1->point, projection, sign, &point1);
				vector_from_points2d(&point0, point, &vector0);
				vector_from_points2d(&point0, &point1, &vector1);

				if (cross_product2d(&vector0, &vector1) > 0.f)
				{
					return FALSE;
				}
			}
			return TRUE;
		}
	}
#endif
	edge_index = surface->first_edge_index;
	do
	{
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);
		real_point2d point0;
		real_point2d point1;
		real_vector2d vector0;
		real_vector2d vector1;

		project_point3d(&vertex0->point, projection, sign, &point0);
		project_point3d(&vertex1->point, projection, sign, &point1);
		vector_from_points2d(&point0, point, &vector0);
		vector_from_points2d(&point0, &point1, &vector1);

		if (cross_product2d(&vector0, &vector1) > 0.f)
		{
			return FALSE;
		}

		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != surface->first_edge_index);

	return TRUE;
}

static boolean sphere_test_vector(
	real_point3d const *center,
	real radius,
	real_point3d const *point,
	real_vector3d const *vector,
	real *t)
{
	real_vector3d delta;
	real outside;
	real projection;
	real length_squared;
	real discriminant;
	real hit_t;

	vector_from_points3d(point, center, &delta);
	outside = magnitude_squared3d(&delta) - radius*radius;
	if (outside <= 0.f)
	{
		*t = 0.f;
		return TRUE;
	}

	projection = dot_product3d(&delta, vector);
	if (projection > 0.f)
	{
		length_squared = magnitude_squared3d(vector);
		discriminant = projection*projection - length_squared*outside;
		if (discriminant >= 0.f)
		{
			hit_t = (projection - square_root(discriminant))/length_squared;
			if (hit_t <= 1.f)
			{
				*t = hit_t;
				return TRUE;
			}
		}
	}

	return FALSE;
}

static boolean collision_bsp_test_pill_new_recursive(
	struct collision_bsp_test_pill_new_context *data,
	long node_index,
	real t0,
	real t1)
{
#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the packed nodes, as bsp3d_test_pill_recursive */
	struct collision_bsp_packed_node const *packed = data->packed;
#endif

	while (!(node_index & LONG_MIN))
	{
#ifdef HALO_LINUX
		/* (the node's values read into locals: the packed node's or the
		tag's, the walk below the same) */
		struct { long plane_designator; long children[2]; } node_value, const *node = &node_value;
		real distance, dot;

		if (packed)
		{
			struct collision_bsp_packed_node const *packed_node = &packed[node_index];
			real_point3d const *point = data->point;
			real_vector3d const *vector = data->vector;

			node_value.plane_designator = packed_node->plane_designator;
			node_value.children[0] = packed_node->children[0];
			node_value.children[1] = packed_node->children[1];
			distance = (point->x*packed_node->n_i + point->y*packed_node->n_j + point->z*packed_node->n_k) - packed_node->d;
			dot = vector->i*packed_node->n_i + vector->j*packed_node->n_j + vector->k*packed_node->n_k;
		}
		else
		{
			struct bsp3d_node const *tag_node = TAG_BLOCK_GET_ELEMENT(&data->bsp->bsp3d.nodes, node_index, struct bsp3d_node);
			real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(&data->bsp->bsp3d.planes, tag_node->plane_designator, real_plane3d);

			node_value.plane_designator = tag_node->plane_designator;
			node_value.children[0] = tag_node->children[0];
			node_value.children[1] = tag_node->children[1];
			distance = plane3d_distance_to_point(plane, data->point);
			dot = dot_product3d(data->vector, &plane->n);
		}
#else
		struct bsp3d_node const *node = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.nodes,
			node_index,
			struct bsp3d_node);
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.planes,
			node->plane_designator,
			real_plane3d);
		real distance = plane3d_distance_to_point(plane, data->point);
		real dot = dot_product3d(data->vector, &plane->n);
#endif
		real distance0 = dot*t0 + distance;
		real distance1 = dot*t1 + distance;
		boolean reaches_back =
			distance0 < data->radius || distance1 < data->radius;
		boolean reaches_front =
			distance0 > -data->radius || distance1 > -data->radius;

		if (reaches_back && reaches_front)
		{
			boolean front = dot > 0.f;
			real near_t;
			real far_t;
			boolean near_hit;

			if (dot != 0.f)
			{
				real inverse = 1.f/dot;
				real back_t = -((distance + data->radius)*inverse);
				real front_t = -((distance - data->radius)*inverse);

				near_t = MAX(back_t, front_t);
				far_t = MIN(back_t, front_t);
				near_t = PIN(near_t, t0, t1);
				far_t = PIN(far_t, t0, t1);
			}
			else
			{
				near_t = t1;
				far_t = t0;
			}

			near_hit = collision_bsp_test_pill_new_recursive(
				data,
				node->children[!front],
				t0,
				near_t);
			if (near_hit)
			{
				if (far_t >= *data->t)
				{
					return TRUE;
				}
				t1 = *data->t;
			}
			data->last_plane_designator = front ?
				(node->plane_designator | LONG_MIN) :
				(node->plane_designator & LONG_MAX);

			near_hit |= collision_bsp_test_pill_new_recursive(
				data,
				node->children[front],
				far_t,
				t1);

			return near_hit;
		}

		node_index = node->children[reaches_front];
	}

	if (node_index == NONE && data->last_plane_designator != NONE)
	{
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.planes,
			data->last_plane_designator & LONG_MAX,
			real_plane3d);

		*data->t = t0;
		if (data->last_plane_designator & LONG_MIN)
		{
			negate_vector3d(&plane->n, data->normal);
		}
		else
		{
			*data->normal = plane->n;
		}

		return TRUE;
	}

	return FALSE;
}

static void bsp2d_test_sphere_recursive(
	struct collision_bsp_test_sphere_context *data,
	long child_index)
{
	while (!(child_index & LONG_MIN))
	{
		struct bsp2d_node const *node = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp2d.nodes,
			child_index,
			struct bsp2d_node);
		real distance;
		boolean reaches_first_child, reaches_second_child;

#ifdef HALO_LINUX
		/* (perf/vita-collision-flat) a hint: a child that is a node asked
		for, a child that is a surface its record */
		{
			long child;

			for (child = 0; child < 2; child++)
			{
				long index = node->child_indices[child];

				if (!(index & LONG_MIN))
					__builtin_prefetch(TAG_BLOCK_GET_ELEMENT(&data->bsp->bsp2d.nodes, index, struct bsp2d_node));
				else if (index != NONE && data->flat)
					__builtin_prefetch(collision_flat_surface_get(data->flat, index & LONG_MAX));
			}
		}
#endif
		distance = plane2d_distance_to_point(&node->plane, &data->center2d);
		reaches_first_child = distance <= data->radius;
		reaches_second_child = distance >= -data->radius;

		if (reaches_first_child)
			bsp2d_test_sphere_recursive(data, node->child_indices[0]);
		if (!reaches_second_child)
			return;

		child_index = node->child_indices[1];
	}

	collision_surface_test_sphere(data, child_index & LONG_MAX);

	return;
}

static long collision_leaf_test_vector(
	struct collision_bsp const *bsp,
#ifdef HALO_LINUX
	struct collision_flat_surfaces const *flat,
#endif
	short breakable_surface_count,
	byte const *breakable_surface_flags,
	real_point3d const *point,
	real_vector3d const *vector,
	long leaf_index,
	long plane_index,
	real t,
	boolean test_surface)
{
	struct collision_leaf const *leaf = TAG_BLOCK_GET_ELEMENT(
		&bsp->leaves,
		leaf_index,
		struct collision_leaf);
	long reference_index;

	for (
		reference_index = leaf->first_bsp2d_reference_index;
		reference_index <
			leaf->first_bsp2d_reference_index + leaf->bsp2d_reference_count;
		reference_index++)
	{
		struct bsp2d_reference const *reference = TAG_BLOCK_GET_ELEMENT(
			&bsp->bsp2d_references,
			reference_index,
			struct bsp2d_reference);

		if ((reference->plane_designator & LONG_MAX) == plane_index)
		{
			real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
				&bsp->bsp3d.planes,
				plane_index,
				real_plane3d);
			real absolute_i = fabs(plane->n.i);
			real absolute_j = fabs(plane->n.j);
			real absolute_k = fabs(plane->n.k);
			short projection;
			boolean projection_sign;
			real_point3d hit_point;
			real_point2d point2d;
			long surface_index;

			if (absolute_k >= absolute_j && absolute_k >= absolute_i)
				projection = _z;
			else
				projection = absolute_j >= absolute_i ? _y : _x;
			projection_sign =
				projection_sign_from_vector3d(&plane->n, projection) !=
				(reference->plane_designator & LONG_MIN ? TRUE : FALSE);
			hit_point.x = vector->i*t + point->x;
			hit_point.y = vector->j*t + point->y;
			hit_point.z = vector->k*t + point->z;
			project_point3d(&hit_point, projection, projection_sign, &point2d);
			surface_index = bsp2d_test_point(
				&bsp->bsp2d.nodes,
				&point2d,
				reference->root_index);
			if (!test_surface ||
				collision_surface_test_point(
					bsp,
#ifdef HALO_LINUX
					flat,
#endif
					breakable_surface_count,
					breakable_surface_flags,
					surface_index,
					projection,
					projection_sign,
					&point2d))
			{
				return surface_index;
			}
		}
	}

	return NONE;
}

static boolean pill_test_vector(
	real_point3d const *base,
	real_vector3d const *edge,
	real radius,
	real_point3d const *point,
	real_vector3d const *vector,
	real *t,
	real *edge_t)
{
	real_vector3d delta;
	real edge_length_squared;
	real edge_dot_vector;
	real vector_length_squared;
	real denominator;
	real delta_dot_edge;
	real delta_dot_vector;
	real linear_coefficient;
	real constant_coefficient;
	real discriminant;
	real root;
	real inverse;
	real t0;
	real t1;
	real hit_t;
	real edge_projection;

	vector_from_points3d(base, point, &delta);
	edge_length_squared = magnitude_squared3d(edge);
	edge_dot_vector = dot_product3d(edge, vector);
	vector_length_squared = magnitude_squared3d(vector);
	denominator = vector_length_squared*edge_length_squared -
		edge_dot_vector*edge_dot_vector;
	if (denominator != 0.f)
	{
		delta_dot_edge = dot_product3d(&delta, edge);
		delta_dot_vector = dot_product3d(&delta, vector);
		linear_coefficient = delta_dot_edge*edge_dot_vector -
			delta_dot_vector*edge_length_squared;
		constant_coefficient =
			(magnitude_squared3d(&delta) - radius*radius)*edge_length_squared -
			delta_dot_edge*delta_dot_edge;
		discriminant = linear_coefficient*linear_coefficient -
			constant_coefficient*denominator;
		if (discriminant >= 0.f)
		{
			root = square_root(discriminant);
			inverse = 1.f/denominator;
			t0 = -((root + linear_coefficient)*inverse);
			if (t0 <= 1.f)
			{
				t1 = -((linear_coefficient - root)*inverse);
				if (t1 >= 0.f)
				{
					hit_t = FLOOR(t0, 0.f);
					edge_projection = edge_dot_vector*hit_t + delta_dot_edge;
					if (edge_projection < 0.f)
					{
						if (sphere_test_vector(base, radius, point, vector, t))
						{
							*edge_t = 0.f;
							return TRUE;
						}
					}
					else if (edge_projection > edge_length_squared)
					{
						real_point3d end;

						end.x = base->x + edge->i;
						end.y = base->y + edge->j;
						end.z = base->z + edge->k;
						if (sphere_test_vector(&end, radius, point, vector, t))
						{
							*edge_t = 1.f;
							return TRUE;
						}
					}
					else
					{
						*t = hit_t;
						*edge_t = edge_projection/edge_length_squared;
						return TRUE;
					}
				}
			}
		}
	}

	return FALSE;
}

static void bsp3d_test_sphere_recursive(
	struct collision_bsp_test_sphere_context *data,
	long node_index)
{
#ifdef HALO_LINUX
	/* (perf/cairo-30fps-2) the packed nodes: the same walk, each node and
	its plane in one line (collision_bsp_packed_nodes) */
	struct collision_bsp_packed_node const *packed = data->packed;

	while (packed && !(node_index & LONG_MIN))
	{
		struct collision_bsp_packed_node const *node = &packed[node_index];
		real_point3d const *center = data->center;
		real distance;
		boolean reaches_second_child, child_index;

		/* (perf/vita-collision-flat) the children asked for while the plane
		is measured (a hint: the vector walk's) */
		if (node->children[0] >= 0)
			__builtin_prefetch(&packed[node->children[0]]);
		if (node->children[1] >= 0)
			__builtin_prefetch(&packed[node->children[1]]);
		distance = (center->x*node->n_i + center->y*node->n_j + center->z*node->n_k) - node->d;
		reaches_second_child = distance < data->radius;
		child_index = distance > -data->radius;

		if (child_index && reaches_second_child)
		{
			match_assert(
				"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
				0x206,
				data->stack_depth>=0 && data->stack_depth<MAXIMUM_BSP3D_DEPTH);
			data->plane_stack[data->stack_depth++] =
				node->plane_designator | LONG_MIN;
			bsp3d_test_sphere_recursive(data, node->children[0]);

			data->stack_depth--;
			match_assert(
				"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
				0x210,
				data->stack_depth>=0 && data->stack_depth<MAXIMUM_BSP3D_DEPTH);
			data->plane_stack[data->stack_depth++] =
				node->plane_designator & LONG_MAX;
			bsp3d_test_sphere_recursive(data, node->children[1]);
			data->stack_depth--;

			return;
		}

		node_index = node->children[child_index];
	}
#endif
	while (!(node_index & LONG_MIN))
	{
		struct bsp3d_node const *node = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.nodes,
			node_index,
			struct bsp3d_node);
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.planes,
			node->plane_designator,
			real_plane3d);
		real distance = plane3d_distance_to_point(plane, data->center);
		boolean reaches_second_child = distance < data->radius;
		boolean child_index = distance > -data->radius;

		if (child_index && reaches_second_child)
		{
			match_assert(
				"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
				0x206,
				data->stack_depth>=0 && data->stack_depth<MAXIMUM_BSP3D_DEPTH);
			data->plane_stack[data->stack_depth++] =
				node->plane_designator | LONG_MIN;
			bsp3d_test_sphere_recursive(data, node->children[0]);

			data->stack_depth--;
			match_assert(
				"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
				0x210,
				data->stack_depth>=0 && data->stack_depth<MAXIMUM_BSP3D_DEPTH);
			data->plane_stack[data->stack_depth++] =
				node->plane_designator & LONG_MAX;
			bsp3d_test_sphere_recursive(data, node->children[1]);
			data->stack_depth--;

			return;
		}

		node_index = node->children[child_index];
	}

	if (node_index != NONE)
	{
		long leaf_index = node_index & LONG_MAX;
		struct collision_leaf const *leaf = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->leaves,
			leaf_index,
			struct collision_leaf);
		long reference_index;

		if (data->result->leaf_count < 256)
		{
			data->result->leaf_indices[data->result->leaf_count] = leaf_index;
			data->result->leaf_count++;
		}

		for (
			reference_index = leaf->first_bsp2d_reference_index;
			reference_index <
				leaf->first_bsp2d_reference_index + leaf->bsp2d_reference_count;
			reference_index++)
		{
			struct bsp2d_reference const *reference = TAG_BLOCK_GET_ELEMENT(
				&data->bsp->bsp2d_references,
				reference_index,
				struct bsp2d_reference);
			short stack_index;

			for (stack_index = 0; stack_index < data->stack_depth; stack_index++)
			{
				if (data->plane_stack[stack_index] == reference->plane_designator)
				{
					real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
						&data->bsp->bsp3d.planes,
						reference->plane_designator & LONG_MAX,
						real_plane3d);
					real plane_distance = -plane3d_distance_to_point(plane, data->center);
					real_point3d projected_center;
					real absolute_i;
					real absolute_j;
					real absolute_k;
					short projection;

					projected_center.x =
						plane->n.i * plane_distance + data->center->x;
					projected_center.y =
						plane->n.j * plane_distance + data->center->y;
					projected_center.z =
						plane->n.k * plane_distance + data->center->z;
					absolute_i = fabs(plane->n.i);
					absolute_j = fabs(plane->n.j);
					absolute_k = fabs(plane->n.k);
					if (absolute_k >= absolute_j && absolute_k >= absolute_i)
						projection = _z;
					else
						projection = absolute_j >= absolute_i ? _y : _x;
					data->projection_axis = projection;
					data->projection_sign =
						projection_sign_from_vector3d(&plane->n, projection) !=
						(reference->plane_designator & LONG_MIN ? TRUE : FALSE);
					project_point3d(
						&projected_center,
						data->projection_axis,
						data->projection_sign,
						&data->center2d);
					bsp2d_test_sphere_recursive(data, reference->root_index);
					break;
				}
			}
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port) the vector walk's node, its children that are nodes asked for
(__builtin_prefetch, a hint) while the walk reads and measures its plane: the
next turn reads one of them. A large bsp's nodes and planes are seldom still
cached when the AI looks (b30: 12,071 nodes, 4,616 planes, ~40 nodes a line
of sight), each node a cache miss and its plane another behind it */
static __inline__ struct bsp3d_node const *collision_bsp_vector_node(
	struct tag_block const *nodes,
	long node_index)
{
	struct bsp3d_node const *node = TAG_BLOCK_GET_ELEMENT(nodes, node_index, struct bsp3d_node);

	if (node->children[0] >= 0)
	{
		__builtin_prefetch(TAG_BLOCK_GET_ELEMENT(nodes, node->children[0], struct bsp3d_node));
	}
	if (node->children[1] >= 0)
	{
		__builtin_prefetch(TAG_BLOCK_GET_ELEMENT(nodes, node->children[1], struct bsp3d_node));
	}

	return node;
}
#endif

static boolean collision_bsp_test_vector_recursive(
	struct collision_bsp_test_vector_context *data,
	long node_index,
	real t0,
	real t1)
{
#ifdef HALO_LINUX
	/* (port) the calls in tail position (the one child a node's span
	reaches, and the far child after the near one) made as the loop's next
	turn: the same nodes in the same order, with the same values. The point,
	the vector and the bsp's node and plane blocks read once a call, where
	each node read them again through the context (a store in the loop - the
	split's last plane, the call - keeping the compiler from holding them):
	nothing the walk writes is any of them, and the plane's distance and dot
	product are plane3d_distance_to_point's and dot_product3d's operations in
	their order (a product's operands in either order are the same product) */
	real const point_x = data->point->x;
	real const point_y = data->point->y;
	real const point_z = data->point->z;
	real const vector_i = data->vector->i;
	real const vector_j = data->vector->j;
	real const vector_k = data->vector->k;
	struct tag_block const nodes = data->bsp->bsp3d.nodes;
	struct tag_block const planes = data->bsp->bsp3d.planes;
	struct collision_bsp_packed_node const *packed = data->packed;

	/* (perf/cairo-30fps-2) the packed nodes: the same walk, each node and
	its plane in one line (collision_bsp_packed_nodes) */
	while (packed && !(node_index & LONG_MIN))
	{
		struct collision_bsp_packed_node const *node = &packed[node_index];
		real distance, dot, distance0, distance1;
		boolean reaches_back, reaches_front;

		if (node->children[0] >= 0)
			__builtin_prefetch(&packed[node->children[0]]);
		if (node->children[1] >= 0)
			__builtin_prefetch(&packed[node->children[1]]);
		distance = (point_x*node->n_i + point_y*node->n_j + point_z*node->n_k) - node->d;
		dot = vector_i*node->n_i + vector_j*node->n_j + vector_k*node->n_k;
		distance0 = dot*t0 + distance;
		distance1 = dot*t1 + distance;
		reaches_back = distance0 < 0.f || distance1 < 0.f;
		reaches_front = distance0 >= 0.f || distance1 >= 0.f;

		if (reaches_back && reaches_front)
		{
			boolean front = dot > 0.f;
			real t = -(distance/dot);

			if (collision_bsp_test_vector_recursive(
				data,
				node->children[!front],
				t0,
				t))
			{
				return TRUE;
			}
			if (data->result->t <= t)
			{
				return FALSE;
			}
			data->last_plane_index = node->plane_designator;
			node_index = node->children[front];
			t0 = t;
		}
		else
		{
			node_index = node->children[reaches_front];
		}
	}
	while (!(node_index & LONG_MIN))
	{
		struct bsp3d_node const *node = collision_bsp_vector_node(&nodes, node_index);
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
			&planes,
			node->plane_designator,
			real_plane3d);
		real distance = (point_x*plane->n.i + point_y*plane->n.j + point_z*plane->n.k) - plane->d;
		real dot = vector_i*plane->n.i + vector_j*plane->n.j + vector_k*plane->n.k;
		real distance0 = dot*t0 + distance;
		real distance1 = dot*t1 + distance;
		boolean reaches_back = distance0 < 0.f || distance1 < 0.f;
		boolean reaches_front = distance0 >= 0.f || distance1 >= 0.f;

		if (reaches_back && reaches_front)
		{
			boolean front = dot > 0.f;
			real t = -(distance/dot);

			if (collision_bsp_test_vector_recursive(
				data,
				node->children[!front],
				t0,
				t))
			{
				return TRUE;
			}
			if (data->result->t <= t)
			{
				return FALSE;
			}
			data->last_plane_index = node->plane_designator;
			node_index = node->children[front];
			t0 = t;
		}
		else
		{
			node_index = node->children[reaches_front];
		}
	}
	/* (node_index is a leaf here: the leaf's branch below) */
	if (FALSE)
#else
	if (!(node_index & LONG_MIN))
#endif
	{
		struct bsp3d_node const *node = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.nodes,
			node_index,
			struct bsp3d_node);
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.planes,
			node->plane_designator,
			real_plane3d);
		real distance = plane3d_distance_to_point(plane, data->point);
		real dot = dot_product3d(data->vector, &plane->n);
		real distance0 = dot*t0 + distance;
		real distance1 = dot*t1 + distance;
		boolean reaches_back = distance0 < 0.f || distance1 < 0.f;
		boolean reaches_front = distance0 >= 0.f || distance1 >= 0.f;

		if (reaches_back && reaches_front)
		{
			boolean front = dot > 0.f;
			real t = -(distance/dot);

			if (collision_bsp_test_vector_recursive(
				data,
				node->children[!front],
				t0,
				t))
			{
				return TRUE;
			}
			if (data->result->t <= t)
			{
				return FALSE;
			}
			data->last_plane_index = node->plane_designator;
			if (collision_bsp_test_vector_recursive(
				data,
				node->children[front],
				t,
				t1))
			{
				return TRUE;
			}
		}
		else if (collision_bsp_test_vector_recursive(
			data,
			node->children[reaches_front],
			t0,
			t1))
		{
			return TRUE;
		}
	}
	else
	{
		long leaf_index = NONE;
		byte contents = _contents_solid;
		boolean test_surface = FALSE;
		long test_leaf_index;

		if (node_index != NONE)
		{
			leaf_index = node_index & LONG_MAX;
			contents = TEST_FLAG(
				TAG_BLOCK_GET_ELEMENT(
					&data->bsp->leaves,
					leaf_index,
					struct collision_leaf)->flags,
				_collision_leaf_contains_two_sided_bit) ?
				_contents_semi_empty : _contents_empty;
		}

		if (TEST_FLAG(data->flags, _collision_test_front_facing_surfaces_bit) &&
			(data->last_contents == _contents_empty ||
				data->last_contents == _contents_semi_empty) &&
			contents == _contents_solid)
		{
			test_leaf_index = data->last_leaf_index;
		}
		else if (TEST_FLAG(data->flags, _collision_test_back_facing_surfaces_bit) &&
			data->last_contents == _contents_solid &&
			(contents == _contents_empty || contents == _contents_semi_empty))
		{
			test_leaf_index = leaf_index;
		}
		else if (!TEST_FLAG(data->flags, _collision_test_ignore_two_sided_surfaces_bit) &&
			data->last_contents == _contents_semi_empty &&
			contents == _contents_semi_empty)
		{
			test_leaf_index =
				TEST_FLAG(data->flags, _collision_test_front_facing_surfaces_bit) ?
				data->last_leaf_index : leaf_index;
			test_surface = TRUE;
		}
		else
		{
			test_leaf_index = NONE;
		}

		if (test_leaf_index != NONE)
		{
			long surface_index = collision_leaf_test_vector(
				data->bsp,
#ifdef HALO_LINUX
				data->flat,
#endif
				data->breakable_surface_count,
				data->breakable_surface_flags,
				data->point,
				data->vector,
				test_leaf_index,
				data->last_plane_index,
				t0,
				test_surface);

			if (surface_index != NONE)
			{
				struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
					&data->bsp->surfaces,
					surface_index,
					struct collision_surface);

				if ((!TEST_FLAG(surface->flags, _collision_surface_invisible_bit) ||
						!TEST_FLAG(data->flags, _collision_test_ignore_invisible_surfaces_bit)) &&
					(!TEST_FLAG(surface->flags, _collision_surface_breakable_bit) ||
						!TEST_FLAG(data->flags, _collision_test_ignore_breakable_surfaces_bit)))
				{
					data->result->t = t0;
					data->result->plane = TAG_BLOCK_GET_ELEMENT(
						&data->bsp->bsp3d.planes,
						data->last_plane_index,
						real_plane3d);
					data->result->surface_index = surface_index;
					data->result->plane_designator = surface->plane_designator;
					data->result->flags = surface->flags;
					data->result->breakable_surface_index =
						surface->breakable_surface_index;
					data->result->material_index = surface->material_index;

					return TRUE;
				}
			}
		}

		if (leaf_index != NONE)
		{
			if (data->result->leaf_count < 256)
			{
				data->result->leaf_indices[data->result->leaf_count] = leaf_index;
				data->result->leaf_count++;
			}
			else
			{
				data->result->leaf_indices[255] = leaf_index;
			}
		}
		data->last_leaf_index = leaf_index;
		data->last_contents = contents;
	}

	return FALSE;
}

static boolean collision_surface_test_pill(
	struct collision_bsp_test_pill_context *data,
	long surface_index)
{
	boolean hit = FALSE;
	struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
		&data->bsp->surfaces,
		surface_index,
		struct collision_surface);
	long edge_index = surface->first_edge_index;
#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the surface's record (above): each entry's
	edge tested as the ring's edge would be, with its values; the ring's
	walk (below) when the surface has no record. The loop is the ring's
	do-while: with a record, edge_index counts the record's entries and the
	walk ends after the last */
	struct collision_flat_surface const *flat = collision_flat_surface_get(data->flat, surface_index);
	long flat_index = 0;
#endif

	do
	{
#ifdef HALO_LINUX
		struct collision_edge const *edge = NULL;
		boolean reverse = FALSE;
		real_point3d const *point0, *point1;

		if (flat)
		{
			point0 = &flat->vertices[flat_index].point;
			point1 = &flat->vertices[flat_index + 1 < flat->count ? flat_index + 1 : 0].point;
		}
		else
		{
			edge = TAG_BLOCK_GET_ELEMENT(&data->bsp->edges, edge_index, struct collision_edge);
			reverse = edge->surface_indices[1] == surface_index;
			point0 = &TAG_BLOCK_GET_ELEMENT(&data->bsp->vertices, edge->vertex_indices[reverse], struct collision_vertex)->point;
			point1 = &TAG_BLOCK_GET_ELEMENT(&data->bsp->vertices, edge->vertex_indices[!reverse], struct collision_vertex)->point;
		}
#else
		struct collision_edge const *edge = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->edges,
			edge_index,
			struct collision_edge);
		boolean const reverse = edge->surface_indices[1] == surface_index;
		struct collision_vertex const *vertex0 = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			edge->vertex_indices[reverse],
			struct collision_vertex);
		struct collision_vertex const *vertex1 = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->vertices,
			edge->vertex_indices[!reverse],
			struct collision_vertex);
		real_point3d const *point0 = point0, *point1 = point1;
#endif
		real_vector3d edge_vector;
		real t;
		real edge_t;

		vector_from_points3d(point0, point1, &edge_vector);
		if (pill_test_vector(
				point0,
				&edge_vector,
				data->radius,
				data->point,
				data->vector,
				&t,
				&edge_t) &&
			data->result->t > t)
		{
			real_point3d edge_point;
			real_point3d pill_point;

			data->result->t = t;
			edge_point.x = edge_vector.i*edge_t + point0->x;
			edge_point.y = edge_vector.j*edge_t + point0->y;
			edge_point.z = edge_vector.k*edge_t + point0->z;
			pill_point.x = data->vector->i*t + data->point->x;
			pill_point.y = data->vector->j*t + data->point->y;
			pill_point.z = data->vector->k*t + data->point->z;
			vector_from_points3d(&edge_point, &pill_point, &data->result->plane.n);
			{
				real_vector3d *normal = &data->result->plane.n;
				real magnitude = square_root(
					normal->i*normal->i +
					normal->j*normal->j +
					normal->k*normal->k);

				if (!(_real_epsilon > fabs(magnitude)))
				{
					real inverse_magnitude = 1.f/magnitude;

					normal->i = inverse_magnitude*normal->i;
					normal->j = inverse_magnitude*normal->j;
					normal->k = inverse_magnitude*normal->k;
				}
			}
			data->result->plane.d = REAL_MAX;
			data->result->surface_index = surface_index;
			data->result->material_index = surface->material_index;
			hit = TRUE;
		}

#ifdef HALO_LINUX
		if (flat)
		{
			/* (the next entry; the loop's test below ends the walk after the
			last: edge_index left at the ring's first) */
			if (++flat_index >= flat->count)
				break;
			continue;
		}
#endif
		edge_index = edge->edge_indices[reverse];
	}
	while (edge_index != surface->first_edge_index
#ifdef HALO_LINUX
		|| flat
#endif
		);

	return hit;
}

static boolean bsp2d_test_pill_recursive(
	struct collision_bsp_test_pill_context *data,
	long child_index)
{
	boolean hit = FALSE;

	if (!(child_index & LONG_MIN))
	{
		struct bsp2d_node const *node = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp2d.nodes,
			child_index,
			struct bsp2d_node);
		real distance0 = plane2d_distance_to_point(&node->plane, &data->point2d);
		real distance1 =
			node->plane.n.i*data->vector2d.i +
			node->plane.n.j*data->vector2d.j +
			distance0;
		boolean reaches_back =
			distance0 <= data->radius + BSP2D_TEST_PILL_EPSILON ||
			distance1 <= data->radius + BSP2D_TEST_PILL_EPSILON;
		boolean reaches_front =
			distance0 >= -data->radius - BSP2D_TEST_PILL_EPSILON ||
			distance1 >= -data->radius - BSP2D_TEST_PILL_EPSILON;

		if ((reaches_back &&
				bsp2d_test_pill_recursive(data, node->child_indices[0])) ||
			(reaches_front &&
				bsp2d_test_pill_recursive(data, node->child_indices[1])))
		{
			hit = TRUE;
		}
	}
	else if (collision_surface_test_pill(data, child_index & LONG_MAX))
	{
		hit = TRUE;
	}

	return hit;
}

static boolean bsp3d_test_pill_recursive(
	struct collision_bsp_test_pill_context *data,
	long node_index)
{
	boolean hit = FALSE;

#ifdef HALO_LINUX
	/* (perf/vita-collision-flat) the packed nodes (collision_bsp_packed_nodes):
	the same walk, each node and its plane in one line, the distance and the
	dot product plane3d_distance_to_point's and dot_product3d's operations in
	their order; the one child a node's reach stays on taken as the loop's
	next turn */
	struct collision_bsp_packed_node const *packed = data->packed;

	while (packed && !(node_index & LONG_MIN))
	{
		struct collision_bsp_packed_node const *node = &packed[node_index];
		real_point3d const *point = data->point;
		real_vector3d const *vector = data->vector;
		real distance0, dot, distance1;
		boolean reaches_back, reaches_front;

		if (node->children[0] >= 0)
			__builtin_prefetch(&packed[node->children[0]]);
		if (node->children[1] >= 0)
			__builtin_prefetch(&packed[node->children[1]]);
		distance0 = (point->x*node->n_i + point->y*node->n_j + point->z*node->n_k) - node->d;
		dot = vector->i*node->n_i + vector->j*node->n_j + vector->k*node->n_k;
		distance1 = dot + distance0;
		reaches_back =
			distance0 <= data->radius + BSP3D_TEST_PILL_EPSILON ||
			distance1 <= data->radius + BSP3D_TEST_PILL_EPSILON;
		reaches_front =
			distance0 >= -data->radius - BSP3D_TEST_PILL_EPSILON ||
			distance1 >= -data->radius - BSP3D_TEST_PILL_EPSILON;

		if (reaches_back && reaches_front)
		{
			boolean front = dot > 0.f;

			match_assert(
				"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
				0x498,
				data->stack_depth>=0 && data->stack_depth<MAXIMUM_BSP3D_DEPTH);
			data->plane_stack[data->stack_depth++] = front ?
				(node->plane_designator | LONG_MIN) :
				(node->plane_designator & LONG_MAX);
			if (bsp3d_test_pill_recursive(data, node->children[!front]))
			{
				hit = TRUE;
			}
			data->stack_depth--;
			if (bsp3d_test_pill_recursive(data, node->children[front]))
			{
				hit = TRUE;
			}
			return hit;
		}
		node_index = node->children[reaches_front];
	}
#endif
	if (!(node_index & LONG_MIN))
	{
		struct bsp3d_node const *node = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.nodes,
			node_index,
			struct bsp3d_node);
		real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->bsp3d.planes,
			node->plane_designator,
			real_plane3d);
		real distance0 = plane3d_distance_to_point(plane, data->point);
		real dot = dot_product3d(data->vector, &plane->n);
		real distance1 = dot + distance0;
		boolean reaches_back =
			distance0 <= data->radius + BSP3D_TEST_PILL_EPSILON ||
			distance1 <= data->radius + BSP3D_TEST_PILL_EPSILON;
		boolean reaches_front =
			distance0 >= -data->radius - BSP3D_TEST_PILL_EPSILON ||
			distance1 >= -data->radius - BSP3D_TEST_PILL_EPSILON;

		if (reaches_back && reaches_front)
		{
			boolean front = dot > 0.f;

			match_assert(
				"c:\\halo\\SOURCE\\physics\\collision_bsp.c",
				0x498,
				data->stack_depth>=0 && data->stack_depth<MAXIMUM_BSP3D_DEPTH);
			data->plane_stack[data->stack_depth++] = front ?
				(node->plane_designator | LONG_MIN) :
				(node->plane_designator & LONG_MAX);
			if (bsp3d_test_pill_recursive(data, node->children[!front]))
			{
				hit = TRUE;
			}
			data->stack_depth--;
			if (bsp3d_test_pill_recursive(data, node->children[front]))
			{
				hit = TRUE;
			}
		}
		else if (bsp3d_test_pill_recursive(data, node->children[reaches_front]))
		{
			hit = TRUE;
		}
	}
	else if (node_index != NONE)
	{
		long leaf_index = node_index & LONG_MAX;
		struct collision_leaf const *leaf = TAG_BLOCK_GET_ELEMENT(
			&data->bsp->leaves,
			leaf_index,
			struct collision_leaf);
		long reference_index;

		for (
			reference_index = leaf->first_bsp2d_reference_index;
			reference_index <
				leaf->first_bsp2d_reference_index + leaf->bsp2d_reference_count;
			reference_index++)
		{
			struct bsp2d_reference const *reference = TAG_BLOCK_GET_ELEMENT(
				&data->bsp->bsp2d_references,
				reference_index,
				struct bsp2d_reference);
			short stack_index;

			for (stack_index = 0; stack_index < data->stack_depth; stack_index++)
			{
				if (data->plane_stack[stack_index] == reference->plane_designator)
				{
					real_plane3d const *plane = TAG_BLOCK_GET_ELEMENT(
						&data->bsp->bsp3d.planes,
						reference->plane_designator & LONG_MAX,
						real_plane3d);
					real distance0 = plane3d_distance_to_point(plane, data->point);
					real dot = dot_product3d(data->vector, &plane->n);
					real t = 0.f;

					if (dot != 0.f)
					{
						real inverse = 1.f/dot;

						t = -(inverse*distance0) - fabs(inverse)*data->radius;
						t = PIN(t, 0.f, 1.f);
					}

					if (data->result->t > t)
					{
						real absolute_i = fabs(plane->n.i);
						real absolute_j = fabs(plane->n.j);
						real absolute_k = fabs(plane->n.k);
						short projection;
						real_point3d pill_point;
						real plane_distance;
						real_point2d point2d;
						long surface_index;
						real_point3d start_point;
						real_point3d sweep_point;
						real negative_distance;
						real negative_dot;

						if (absolute_k >= absolute_j && absolute_k >= absolute_i)
							projection = _z;
						else
							projection = absolute_j >= absolute_i ? _y : _x;
						data->projection_axis = projection;
						data->projection_sign =
							projection_sign_from_vector3d(&plane->n, projection) !=
							(reference->plane_designator & LONG_MIN ? TRUE : FALSE);
						pill_point.x = data->vector->i*t + data->point->x;
						pill_point.y = data->vector->j*t + data->point->y;
						pill_point.z = data->vector->k*t + data->point->z;
						plane_distance = -plane3d_distance_to_point(plane, &pill_point);
						pill_point.x = plane->n.i*plane_distance + pill_point.x;
						pill_point.y = plane->n.j*plane_distance + pill_point.y;
						pill_point.z = plane->n.k*plane_distance + pill_point.z;
						project_point3d(
							&pill_point,
							data->projection_axis,
							data->projection_sign,
							&point2d);
						surface_index = bsp2d_test_point(
							&data->bsp->bsp2d.nodes,
							&point2d,
							reference->root_index);
						if (collision_surface_test_point(
							data->bsp,
#ifdef HALO_LINUX
							data->flat,
#endif
							0,
							NULL,
							surface_index,
							data->projection_axis,
							data->projection_sign,
							&point2d))
						{
							struct collision_surface const *surface = TAG_BLOCK_GET_ELEMENT(
								&data->bsp->surfaces,
								surface_index,
								struct collision_surface);

							data->result->t = t;
							if (reference->plane_designator & LONG_MIN)
							{
								real_plane3d *result_plane = &data->result->plane;

								result_plane->n.i = -plane->n.i;
								result_plane->n.j = -plane->n.j;
								result_plane->n.k = -plane->n.k;
								result_plane->d = -plane->d;
							}
							else
							{
								data->result->plane = *plane;
							}
							data->result->surface_index = surface_index;
							data->result->material_index = surface->material_index;
							hit = TRUE;
						}

						negative_distance = -distance0;
						start_point.x = plane->n.i*negative_distance + data->point->x;
						start_point.y = plane->n.j*negative_distance + data->point->y;
						start_point.z = plane->n.k*negative_distance + data->point->z;
						project_point3d(
							&start_point,
							data->projection_axis,
							data->projection_sign,
							&data->point2d);
						negative_dot = -dot;
						sweep_point.x = plane->n.i*negative_dot + data->vector->i;
						sweep_point.y = plane->n.j*negative_dot + data->vector->j;
						sweep_point.z = plane->n.k*negative_dot + data->vector->k;
						project_point3d(
							&sweep_point,
							data->projection_axis,
							data->projection_sign,
							(real_point2d *)&data->vector2d);
						if (bsp2d_test_pill_recursive(data, reference->root_index))
						{
							hit = TRUE;
						}
					}

					break;
				}
			}
		}

		if (data->result->leaf_count < 256)
		{
			data->result->leaf_indices[data->result->leaf_count] = leaf_index;
			data->result->leaf_count++;
		}
		else
		{
			data->result->leaf_indices[255] = leaf_index;
		}
	}

	return hit;
}
