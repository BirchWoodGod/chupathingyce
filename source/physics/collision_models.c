/*
COLLISION_MODELS.C
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries/errors.h" /* port: error */
#include "collisions.h"

#include "collision_bsp.h"
#include "collision_bsp_definitions.h"
#include "collision_model_definitions.h"
#include "collision_models.h"
#ifdef HALO_LINUX
#include <math.h>
#include <stdlib.h>
#include "collision_bsp.h"
#include "render_epoch.h"
#endif
#include "breakable_surfaces.h" /* port: Halo 2 instances' panes */
#include "collision_usage.h"

#include "objects/object_definitions.h" /* port: MAXIMUM_REGIONS_PER_OBJECT */
#include "objects/object_types.h"
#include "objects/objects.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

/* ---------- macros */

/* ---------- structures */

/* ---------- prototypes */

long bsp3d_test_point(const struct bsp3d *bsp, long node_index, const real_point3d *point);
boolean collision_bsp_test_vector(
		unsigned long flags,
		const struct collision_bsp *bsp,
		short breakable_surface_count,
		const byte *breakable_surface_flags,
		const real_point3d *point,
		const real_vector3d *vector,
		real maximum_t,
		struct collision_bsp_test_vector_result *result);
boolean collision_bsp_test_pill(
		const struct collision_bsp *bsp,
		const real_point3d *point,
		const real_vector3d *vector,
		real radius,
		real maximum_t,
		struct collision_bsp_test_pill_result *result);
void collision_bsp_get_features_in_sphere(
		const struct collision_bsp *bsp,
		const struct collision_bsp_test_sphere_result *result,
		const real_matrix4x3 *matrix,
		real height,
		real width,
		long object_index,
		struct collision_feature_list *features);
void render_debug_collision_bsp(struct collision_bsp *bsp, const real_matrix4x3 *matrix);
static boolean collision_node_region_valid(
	struct collision_node const *collision_node);

/* ---------- globals */

/* port: whether a map's malformed collision model was reported (once each) */
static boolean warned_about_collision_model_nodes;
static boolean warned_about_collision_model_regions;

/* port: the permutation an object shows of a region - its datum's for the
first MAXIMUM_REGIONS_PER_OBJECT, the side table's past them (objects.h: the
Enforcer's right shield generator and thruster, regions 8 and 9) */
static byte collision_instance_region_permutation(
	struct collision_model_instance const *instance,
	short region_index)
{
	if (region_index < MAXIMUM_REGIONS_PER_OBJECT)
		return instance->region_permutation_indices[region_index];
	return object_region_permutation_get(instance->object_index, region_index);
}

/* ---------- public code */

boolean collision_model_instance_new(
	struct collision_model_instance *instance,
	long object_index)
{
	boolean result = FALSE;

	struct object_datum *object = object_get(object_index);
	struct object_definition *object_definition = object_definition_get(object->definition_index);

	if (object_definition->object.collision_model.index != NONE)
	{
		long node_count;

		instance->object_index = object_index;
		instance->model = collision_model_definition_get(object_definition->object.collision_model.index);
		instance->region_permutation_indices = object->object.region_permutations;
		instance->matrices = object_get_node_matrices(object_index);

		/* port: a collision model (from the map) with more nodes than its
		object has node matrices (its model's nodes: the retail collision
		models have no more) tests only those the object has */
		node_count = object->object.node_matrices.size / (long)sizeof(real_matrix4x3);
		if (instance->model->nodes.count > node_count)
		{
			if (!warned_about_collision_model_nodes)
			{
				error(_error_silent, "collision model %s has %ld nodes, its object %ld",
					tag_get_name(object_definition->object.collision_model.index),
					(long)instance->model->nodes.count,
					node_count);
				warned_about_collision_model_nodes = TRUE;
			}
		}
		else
		{
			node_count = instance->model->nodes.count;
		}
		instance->node_count = (short)MAX(node_count, 0);

		result = TRUE;
	}

	return result;
}

boolean collision_model_test_sphere(
	struct collision_model_instance const *instance,
	real_point3d const *center,
	real radius)
{
	const struct collision_node *collision_node;
	struct collision_bsp *collision_bsp;
	short node_index;
	short perm;
	real_point3d transformed_center;
	real_matrix4x3 inverted_matrix;

	/* port: (instance->node_count, collision_node_region_valid) */
	for (node_index = 0; node_index < instance->node_count; ++node_index)
	{
		collision_node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, node_index, struct collision_node);

		if (collision_node_region_valid(collision_node))
		{
			perm = collision_instance_region_permutation(instance, collision_node->region_index);

			if (perm != NONE && collision_node->bsps.count > 0)
			{
				perm = PIN(perm, 0, collision_node->bsps.count - 1);

				collision_bsp = TAG_BLOCK_GET_ELEMENT(&collision_node->bsps, perm, struct collision_bsp);

				if (collision_bsp->bsp3d.nodes.count > 0)
				{
					matrix4x3_inverse(&instance->matrices[node_index], &inverted_matrix);
					matrix4x3_transform_point(&inverted_matrix, center, &transformed_center);
				}
			}
		}
	}

	return FALSE;
}

boolean collision_model_test_point(
	struct collision_model_instance const *instance,
	real_point3d const *point)
{
	const struct collision_node *collision_node;
	struct collision_bsp *collision_bsp;
	short i;
	short perm;
	real_point3d transformed_point;

	/* port: (instance->node_count, collision_node_region_valid) */
	for (i = 0; i < instance->node_count; i++)
	{
		collision_node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, i, struct collision_node);

		if (collision_node_region_valid(collision_node))
		{
			perm = collision_instance_region_permutation(instance, collision_node->region_index);

			if (perm != NONE && collision_node->bsps.count > 0)
			{
				perm = PIN(perm, 0, collision_node->bsps.count - 1);

				collision_bsp = TAG_BLOCK_GET_ELEMENT(&collision_node->bsps, perm, struct collision_bsp);

				if (collision_bsp->bsp3d.nodes.count > 0)
				{
					matrix4x3_inverse_transform_point(&instance->matrices[i], point, &transformed_point);

					if (bsp3d_test_point(&collision_bsp->bsp3d, 0, &transformed_point) == NONE)
					{
						return TRUE;
					}
				}
			}
		}
	}

	return FALSE;
}

static LARGE_INTEGER collision_model_test_vector_time;

#ifdef HALO_LINUX
/* (perf/cairo-30fps-2) a line misses a node's bsp when it misses the
sphere its bsp's lines can stop in (collision_bsp_vector_bound), carried to
the world by the node's matrix (its center by the matrix, its radius by the
scale and the basis' stretch: 1 for an orthonormal basis, else the basis'
Frobenius norm, which bounds any stretch), widened by a part in a thousand:
the bsp's test is then left out, with its inverse - no line it could stop
(HALO_MODEL_LINE_BOUNDS=0: every node tested as before; HALO_PACKED_BSP_CHECK
tests them anyway and logs a line that stopped) */
void platform_log(const char *format, ...);

extern int halo_line_ab_off;

static boolean model_line_bounds_on(void)
{
	if ((halo_line_ab_off & 2) && halo_epoch_mutator_alone_inline())
		return FALSE;
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int on = -1;

	if (on < 0 || seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_MODEL_LINE_BOUNDS");

		seen = halo_settings_generation;
		on = !(setting && atoi(setting) == 0);
	}
	return on > 0;
}

/* a bsp's local sphere carried to the world by a node's matrix; FALSE
when the matrix is not finite */
static boolean model_bound_world(
	real_matrix4x3 const *matrix,
	real_point3d const *local_center,
	real local_radius,
	real_point3d *center,
	real *radius)
{
	real_vector3d const *f = &matrix->forward, *l = &matrix->left, *u = &matrix->up;
	real ff, ll, uu, fl, fu, lu, stretch;

	ff = f->i*f->i + f->j*f->j + f->k*f->k;
	ll = l->i*l->i + l->j*l->j + l->k*l->k;
	uu = u->i*u->i + u->j*u->j + u->k*u->k;
	fl = f->i*l->i + f->j*l->j + f->k*l->k;
	fu = f->i*u->i + f->j*u->j + f->k*u->k;
	lu = l->i*u->i + l->j*u->j + l->k*u->k;
	if (!(ff == ff && ll == ll && uu == uu && fl == fl && fu == fu && lu == lu) || !(matrix->scale == matrix->scale) ||
		ff > 1.0e6f || ll > 1.0e6f || uu > 1.0e6f)
		return FALSE;
	if (fabs(ff - 1.0f) < 1.0e-3f && fabs(ll - 1.0f) < 1.0e-3f && fabs(uu - 1.0f) < 1.0e-3f &&
		fabs(fl) < 1.0e-3f && fabs(fu) < 1.0e-3f && fabs(lu) < 1.0e-3f)
		stretch = 1.01f;
	else
		stretch = (real)sqrt((double)(ff + ll + uu)) * 1.01f;
	matrix4x3_transform_point(matrix, local_center, center);
	if (!(center->x == center->x && center->y == center->y && center->z == center->z))
		return FALSE;
	*radius = local_radius * (real)fabs(matrix->scale) * stretch * 1.001f + 1.0e-3f;
	return TRUE;
}

static boolean model_line_misses_bound(
	real_matrix4x3 const *matrix,
	struct collision_bsp const *bsp,
	real_point3d const *point,
	real_vector3d const *vector,
	real maximum_t)
{
	real_point3d local_center, center;
	real local_radius, radius, along, length_squared, t;
	real_vector3d to_center, closest;

	if (!model_line_bounds_on() || !collision_bsp_vector_bound(bsp, &local_center, &local_radius) ||
		!model_bound_world(matrix, &local_center, local_radius, &center, &radius))
		return FALSE;
	/* (the point of the line nearest the center, t in [0, the most]: past
	it no stop counts) */
	if (!(maximum_t >= 0.0f))
		return FALSE;
	if (maximum_t > 1.0f)
		maximum_t = 1.0f;
	to_center.i = center.x - point->x;
	to_center.j = center.y - point->y;
	to_center.k = center.z - point->z;
	length_squared = vector->i*vector->i + vector->j*vector->j + vector->k*vector->k;
	along = to_center.i*vector->i + to_center.j*vector->j + to_center.k*vector->k;
	t = length_squared > 0.0f ? along / length_squared : 0.0f;
	if (!(t == t))
		return FALSE;
	if (t < 0.0f)
		t = 0.0f;
	else if (t > maximum_t)
		t = maximum_t;
	closest.i = to_center.i - vector->i*t;
	closest.j = to_center.j - vector->j*t;
	closest.k = to_center.k - vector->k*t;
	{
		real distance_squared = closest.i*closest.i + closest.j*closest.j + closest.k*closest.k;

		return distance_squared == distance_squared && distance_squared > radius*radius;
	}
}

/* (the same for a sphere test: every feature it reports - a vertex, an edge
or a surface point within its radius - lies in the bsp's vertices' box, so
a sphere apart from the box's sphere reports none: the node passed over) */
static boolean model_sphere_misses_bound(
	real_matrix4x3 const *matrix,
	struct collision_bsp const *bsp,
	real_point3d const *sphere_center,
	real sphere_radius)
{
	real_point3d local_center, center;
	real local_radius, radius, dx, dy, dz, reach;

	if (!model_line_bounds_on() || ((halo_line_ab_off & 4) && halo_epoch_mutator_alone_inline()) ||
		!collision_bsp_sphere_bound(bsp, &local_center, &local_radius) ||
		!model_bound_world(matrix, &local_center, local_radius, &center, &radius) || !(sphere_radius >= 0.0f))
		return FALSE;
	dx = center.x - sphere_center->x;
	dy = center.y - sphere_center->y;
	dz = center.z - sphere_center->z;
	reach = (radius + sphere_radius) * 1.001f + 1.0e-3f;
	{
		real distance_squared = dx*dx + dy*dy + dz*dz;

		return distance_squared == distance_squared && distance_squared > reach*reach;
	}
}
#endif

#ifdef HALO_LINUX
static boolean collision_model_test_vector_internal(
		struct collision_model_instance const *instance,
		unsigned long flags,
		real_point3d const *point,
		real_vector3d const *vector,
		real maximum_t,
		struct collision_model_test_vector_result *result);

boolean collision_model_test_vector(
		struct collision_model_instance const *instance,
		unsigned long flags,
		real_point3d const *point,
		real_vector3d const *vector,
		struct collision_model_test_vector_result *result)
{
	return collision_model_test_vector_internal(instance, flags, point, vector, FLT_MAX, result);
}

/* (perf/cairo-30fps-2) the test for a line whose caller keeps only a stop
nearer than `maximum_t` (object_test_vector: the nearest so far; its own
test `collision->t > t`): a node whose bound the line misses before then is
passed over, and the walks go no further than it - each walk visits its
nodes in the line's order and gives the first stop, so a stop before
`maximum_t` is the one the whole line's walk finds first, the same values
(HALO_MODEL_LINE_CAP=0: the whole line, as before; HALO_PACKED_BSP_CHECK: both,
the kept stop compared) */
static boolean model_line_cap_on(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int on = -1;

	if ((halo_line_ab_off & 8) && halo_epoch_mutator_alone_inline())
		return FALSE;
	if (on < 0 || seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_MODEL_LINE_CAP");

		seen = halo_settings_generation;
		on = !(setting && atoi(setting) == 0);
	}
	return on > 0;
}

boolean collision_model_test_vector_before(
		struct collision_model_instance const *instance,
		unsigned long flags,
		real_point3d const *point,
		real_vector3d const *vector,
		real maximum_t,
		struct collision_model_test_vector_result *result)
{
	boolean hit;

	if (!model_line_cap_on())
		return collision_model_test_vector_internal(instance, flags, point, vector, FLT_MAX, result);
	hit = collision_model_test_vector_internal(instance, flags, point, vector, maximum_t, result);
	if (collision_bsp_packed_mode() == 2 && halo_epoch_mutator_alone_inline())
	{
		static unsigned long checks, differ;
		struct collision_model_test_vector_result whole;
		boolean whole_hit = collision_model_test_vector_internal(instance, flags, point, vector, FLT_MAX, &whole);
		boolean kept = hit && maximum_t > result->bsp_result.t, whole_kept = whole_hit && maximum_t > whole.bsp_result.t;

		checks++;
		if (kept != whole_kept || (kept && (whole.bsp_result.t != result->bsp_result.t || whole.node_index != result->node_index ||
			whole.region_index != result->region_index || whole.bsp_index != result->bsp_index ||
			whole.bsp_result.plane != result->bsp_result.plane || whole.bsp_result.surface_index != result->bsp_result.surface_index ||
			whole.bsp_result.plane_designator != result->bsp_result.plane_designator ||
			whole.bsp_result.flags != result->bsp_result.flags || whole.bsp_result.material_index != result->bsp_result.material_index ||
			whole.bsp_result.breakable_surface_index != result->bsp_result.breakable_surface_index)))
		{
			if (differ++ < 8)
				platform_log("model line cap check: a capped line's kept stop differs (%lu of %lu)", differ, checks);
		}
		if (checks % 100000 == 0)
			platform_log("model line cap check: %lu object lines, %lu differ", checks, differ);
	}
	return hit;
}

static boolean collision_model_test_vector_internal(
		struct collision_model_instance const *instance,
		unsigned long flags,
		real_point3d const *point,
		real_vector3d const *vector,
		real maximum_t,
		struct collision_model_test_vector_result *result)
#else
boolean collision_model_test_vector(
		struct collision_model_instance const *instance,
		unsigned long flags,
		real_point3d const *point,
		real_vector3d const *vector,
		struct collision_model_test_vector_result *result)
#endif
{
	short node_index;
	boolean return_value = FALSE;
#ifdef HALO_LINUX
	/* port: a Halo 2 instance's broken panes let through
	(breakable_surface_port_object_flags) */
	byte pane_flags[MAXIMUM_BREAKABLE_SURFACES_PER_MAP / 8];
	short pane_count = breakable_surface_port_object_flags(instance->object_index, pane_flags, (short)sizeof(pane_flags));
#else
	short pane_count = 0;
	byte *pane_flags = NULL;
#endif

	collision_log_usage(3);
	collision_log_start_time(&collision_model_test_vector_time);

#ifdef HALO_LINUX
	result->bsp_result.t = maximum_t;
#else
	result->bsp_result.t = FLT_MAX;
#endif

	/* port: (instance->node_count, collision_node_region_valid) */
	for (node_index = 0; node_index < instance->node_count; ++node_index)
	{
		struct collision_node const *collision_node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, node_index, struct collision_node);

		if (collision_node_region_valid(collision_node))
		{
			short perm = collision_instance_region_permutation(instance, collision_node->region_index);

			if (perm != NONE && collision_node->bsps.count > 0)
			{
				struct collision_bsp *collision_bsp;

				perm = PIN(perm, 0, collision_node->bsps.count - 1);

				collision_bsp = TAG_BLOCK_GET_ELEMENT(&collision_node->bsps, perm, struct collision_bsp);

				if (collision_bsp->bsp3d.nodes.count > 0)
				{
					real_matrix4x3 inverted_matrix;
					real_point3d transformed_point;
					real_vector3d transformed_vector;
#ifdef HALO_LINUX
					boolean outside = model_line_misses_bound(&instance->matrices[node_index], collision_bsp, point, vector,
						result->bsp_result.t);

					if (collision_bsp_packed_mode() == 2)
					{
						static unsigned long lines, outside_lines;

						lines++;
						outside_lines += outside;
						if (lines % 100000 == 0)
							platform_log("model line bounds check: %lu node lines, %lu outside their bound", lines, outside_lines);
					}

					if (outside && collision_bsp_packed_mode() != 2)
						continue;
#endif

					matrix4x3_inverse(&instance->matrices[node_index], &inverted_matrix);
					matrix4x3_transform_point(&inverted_matrix, point, &transformed_point);
					matrix4x3_transform_vector(&inverted_matrix, vector, &transformed_vector);

					if (collision_bsp_test_vector(flags, collision_bsp, pane_count, pane_count ? pane_flags : NULL, &transformed_point, &transformed_vector, result->bsp_result.t, &result->bsp_result))
					{
#ifdef HALO_LINUX
						if (outside)
						{
							/* (HALO_PACKED_BSP_CHECK=1: a line the bound passed over
							that stopped in the bsp) */
							static unsigned long differ;

							if (differ++ < 8)
								platform_log("model line bounds check: a line outside a bound stopped in its bsp (%lu)", differ);
						}
#endif
						result->node_index = node_index;
						result->region_index = collision_node->region_index;
						result->bsp_index = perm;

						return_value = TRUE;
					}
				}
			}
		}
	}

	collision_log_end_time(3, collision_model_test_vector_time.QuadPart);

	return return_value;
}

boolean collision_model_test_pill(
		struct collision_model_instance const *instance,
		real_point3d const *point,
		real_vector3d const *vector,
		real radius,
		struct collision_model_test_pill_result *result)
{
	const struct collision_node *collision_node;
	struct collision_bsp *collision_bsp;
	short i;
	short perm;
	real_point3d transformed_point;
	real_matrix4x3 inverted_matrix;
	real_vector3d transformed_vector;
	boolean return_val;
	real scaled_radius;

	result->bsp_result.t = FLT_MAX;

	return_val = FALSE;

	/* port: (instance->node_count, collision_node_region_valid) */
	for (i = 0; i < instance->node_count; i++)
	{
		collision_node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, i, struct collision_node);

		if (collision_node_region_valid(collision_node))
		{
			perm = collision_instance_region_permutation(instance, collision_node->region_index);

			if (perm != NONE && collision_node->bsps.count > 0)
			{
				perm = PIN(perm, 0, collision_node->bsps.count - 1);

				collision_bsp = TAG_BLOCK_GET_ELEMENT(&collision_node->bsps, perm, struct collision_bsp);

				if (collision_bsp->bsp3d.nodes.count > 0)
				{
					matrix4x3_inverse(&instance->matrices[i], &inverted_matrix);
					matrix4x3_transform_point(&inverted_matrix, point, &transformed_point);
					matrix4x3_transform_vector(&inverted_matrix, vector, &transformed_vector);

					scaled_radius = inverted_matrix.scale * radius;

					if (collision_bsp_test_pill(
						collision_bsp,
						&transformed_point,
						&transformed_vector,
						scaled_radius,
						result->bsp_result.t,
						&result->bsp_result))
					{
						result->node_index = i;
						result->region_index = collision_node->region_index;
						result->bsp_index = perm;

						return_val = TRUE;
					}
				}
			}
		}
	}

	return return_val;
}

boolean collision_model_get_features_in_sphere(
		const struct collision_model_instance *instance,
		const real_point3d *center,
		real radius,
		real height,
		real width,
		struct collision_feature_list *features)
{
	const struct collision_node *collision_node;
	struct collision_bsp *collision_bsp;
	short i;
	short perm;
	real_point3d transformed_center;
	real_matrix4x3 inverted_matrix;
	boolean return_val;
	struct collision_bsp_test_sphere_result result;
	real scaled_radius;
	const real_matrix4x3 *matrix;
#ifdef HALO_LINUX
	/* port: (collision_model_test_vector's) */
	byte pane_flags[MAXIMUM_BREAKABLE_SURFACES_PER_MAP / 8];
	short pane_count = breakable_surface_port_object_flags(instance->object_index, pane_flags, (short)sizeof(pane_flags));
#else
	short pane_count = 0;
	byte *pane_flags = NULL;
#endif

	return_val = FALSE;

	/* port: (instance->node_count, collision_node_region_valid) */
	for (i = 0; i < instance->node_count; i++)
	{
		collision_node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, i, struct collision_node);

		if (collision_node_region_valid(collision_node))
		{
			perm = collision_instance_region_permutation(instance, collision_node->region_index);

			if (perm != NONE && collision_node->bsps.count > 0)
			{
				perm = PIN(perm, 0, collision_node->bsps.count - 1);

				collision_bsp = TAG_BLOCK_GET_ELEMENT(&collision_node->bsps, perm, struct collision_bsp);

				if (collision_bsp->bsp3d.nodes.count > 0)
				{
#ifdef HALO_LINUX
					boolean apart = model_sphere_misses_bound(&instance->matrices[i], collision_bsp, center, radius);

					if (collision_bsp_packed_mode() == 2)
					{
						static unsigned long spheres, apart_spheres;

						spheres++;
						apart_spheres += apart;
						if (spheres % 100000 == 0)
							platform_log("model sphere bounds check: %lu node spheres, %lu apart from their bound", spheres, apart_spheres);
					}

					if (apart && collision_bsp_packed_mode() != 2)
						continue;
#endif
					matrix = &instance->matrices[i];
					matrix4x3_inverse(matrix, &inverted_matrix);
					matrix4x3_transform_point(&inverted_matrix, center, &transformed_center);

					scaled_radius = inverted_matrix.scale * radius;

					if (collision_bsp_test_sphere(
						collision_bsp,
						pane_count,
						pane_count ? pane_flags : NULL,
						&transformed_center,
						scaled_radius,
						&result))
					{
#ifdef HALO_LINUX
						if (apart)
						{
							/* (HALO_PACKED_BSP_CHECK=1: a sphere the bound passed over
							that found features) */
							static unsigned long differ;

							if (differ++ < 8)
								platform_log("model sphere bounds check: a sphere apart from a bound found features (%lu)", differ);
						}
#endif
						collision_bsp_get_features_in_sphere(
							collision_bsp,
							&result,
							matrix,
							height,
							width,
							instance->object_index,
							features);

						return_val = TRUE;
					}
				}
			}
		}
	}

	return return_val;
}

void render_debug_collision_model(
	struct collision_model_instance const *instance)
{
	const struct collision_node *collision_node;
	struct collision_bsp *collision_bsp;
	short i;
	short perm;

	/* port: (instance->node_count, collision_node_region_valid) */
	for (i = 0; i < instance->node_count; i++)
	{
		collision_node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, i, struct collision_node);

		if (collision_node_region_valid(collision_node))
		{
			perm = collision_instance_region_permutation(instance, collision_node->region_index);

			if (perm != NONE && collision_node->bsps.count > 0)
			{
				perm = PIN(perm, 0, collision_node->bsps.count - 1);

				collision_bsp = TAG_BLOCK_GET_ELEMENT(&collision_node->bsps, perm, struct collision_bsp);

				if (collision_bsp->surfaces.count > 0 && collision_bsp->edges.count > 0 && collision_bsp->vertices.count > 0)
				{
					render_debug_collision_bsp(collision_bsp, &instance->matrices[i]);
				}
			}
		}
	}
}

/* ---------- private code */

/* port: whether a collision node is tested: one of no region (NONE) is
not, as before, nor is one whose region (from the map) is none of an
object's OBJECT_REGIONS_WITH_STATE (its datum's 8 and a side table's,
objects.h; the retail ones are at most 4) */
static boolean collision_node_region_valid(
	struct collision_node const *collision_node)
{
	if (collision_node->region_index == NONE)
	{
		return FALSE;
	}
	if (collision_node->region_index < 0 ||
		collision_node->region_index >= OBJECT_REGIONS_WITH_STATE)
	{
		if (!warned_about_collision_model_regions)
		{
			error(_error_silent, "a collision node's region #%d is not one of an object's %d",
				collision_node->region_index,
				OBJECT_REGIONS_WITH_STATE);
			warned_about_collision_model_regions = TRUE;
		}
		return FALSE;
	}

	return TRUE;
}
