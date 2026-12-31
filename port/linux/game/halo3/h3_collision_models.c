/*
H3_COLLISION_MODELS.C

A Halo 3 vehicle's own collision model, every piece of it solid
(h3_collision_models.h).

Each test walks the model's nodes as collision_models.c's do and, where that
one tests the single BSP its region's permutation picks, tests every BSP in
the node's block, in the node's frame, as Halo 3's tests walk every BSP of
every region's current permutation (Aaron Summers' Halo 3 decomp,
summers-aaron/halo-3-xbox-360 f0728e3, tu/blamlibxbox/collision_models.cpp:
collision_model_bsp_iterator_next, collision_model_test_vector,
collision_model_get_features_in_sphere). Halo 3's tests pass no broken
surfaces, and neither do these.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* ---------- headers */

#include "cseries.h"
#include "h3_collision_models.h"
#include "math/matrix_math.h"
#include "objects/object_types.h"
#include "physics/collisions.h"
#include "physics/collision_bsp.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/collision_features.h"
#include "physics/collision_model_definitions.h"
#include "physics/collision_models.h"
#include "tag_files/tag_groups.h"

#include <float.h>

boolean h3_level_direct_loaded(void);

/* ---------- private code */

/* the node's BSP block, or NULL when the node tests nothing (no region, or
one outside the object's: collision_models.c's collision_node_region_valid) */
static struct tag_block const *h3_collision_node_bsps(struct collision_model_instance const *instance, short node_index)
{
	struct collision_node const *node = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, node_index, struct collision_node);

	return node->region_index >= 0 && node->region_index < MAXIMUM_REGIONS_PER_OBJECT && node->bsps.count > 0 ? &node->bsps : NULL;
}

/* ---------- public code */

boolean h3_collision_model_whole(struct collision_model_instance const *instance)
{
	return h3_level_direct_loaded() && instance->model->unused[0] == (long)H3_COLLISION_WHOLE_MARK;
}

boolean h3_collision_model_test_point(struct collision_model_instance const *instance, real_point3d const *point)
{
	short node_index;

	for (node_index = 0; node_index < instance->node_count; node_index++)
	{
		struct tag_block const *bsps = h3_collision_node_bsps(instance, node_index);
		real_point3d local;
		long k;

		if (!bsps)
			continue;
		matrix4x3_inverse_transform_point(&instance->matrices[node_index], point, &local);
		for (k = 0; k < bsps->count; k++)
		{
			struct collision_bsp const *bsp = TAG_BLOCK_GET_ELEMENT(bsps, k, struct collision_bsp);

			if (bsp->bsp3d.nodes.count > 0 && bsp3d_test_point(&bsp->bsp3d, 0, &local) == NONE)
				return TRUE;
		}
	}
	return FALSE;
}

boolean h3_collision_model_test_vector(struct collision_model_instance const *instance, unsigned long flags, real_point3d const *point,
	real_vector3d const *vector, struct collision_model_test_vector_result *result)
{
	boolean hit = FALSE;
	short node_index;

	result->bsp_result.t = FLT_MAX;
	for (node_index = 0; node_index < instance->node_count; node_index++)
	{
		struct tag_block const *bsps = h3_collision_node_bsps(instance, node_index);
		real_matrix4x3 inverse;
		real_point3d local_point;
		real_vector3d local_vector;
		long k;

		if (!bsps)
			continue;
		matrix4x3_inverse(&instance->matrices[node_index], &inverse);
		matrix4x3_transform_point(&inverse, point, &local_point);
		matrix4x3_transform_vector(&inverse, vector, &local_vector);
		for (k = 0; k < bsps->count; k++)
		{
			struct collision_bsp const *bsp = TAG_BLOCK_GET_ELEMENT(bsps, k, struct collision_bsp);

			if (bsp->bsp3d.nodes.count > 0 &&
				collision_bsp_test_vector(flags, bsp, 0, NULL, &local_point, &local_vector, result->bsp_result.t, &result->bsp_result))
			{
				result->node_index = node_index;
				result->region_index = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, node_index, struct collision_node)->region_index;
				result->bsp_index = (short)k;
				hit = TRUE;
			}
		}
	}
	return hit;
}

boolean h3_collision_model_test_pill(struct collision_model_instance const *instance, real_point3d const *point, real_vector3d const *vector,
	real radius, struct collision_model_test_pill_result *result)
{
	boolean hit = FALSE;
	short node_index;

	result->bsp_result.t = FLT_MAX;
	for (node_index = 0; node_index < instance->node_count; node_index++)
	{
		struct tag_block const *bsps = h3_collision_node_bsps(instance, node_index);
		real_matrix4x3 inverse;
		real_point3d local_point;
		real_vector3d local_vector;
		long k;

		if (!bsps)
			continue;
		matrix4x3_inverse(&instance->matrices[node_index], &inverse);
		matrix4x3_transform_point(&inverse, point, &local_point);
		matrix4x3_transform_vector(&inverse, vector, &local_vector);
		for (k = 0; k < bsps->count; k++)
		{
			struct collision_bsp const *bsp = TAG_BLOCK_GET_ELEMENT(bsps, k, struct collision_bsp);

			if (bsp->bsp3d.nodes.count > 0 &&
				collision_bsp_test_pill(bsp, &local_point, &local_vector, inverse.scale * radius, result->bsp_result.t, &result->bsp_result))
			{
				result->node_index = node_index;
				result->region_index = TAG_BLOCK_GET_ELEMENT(&instance->model->nodes, node_index, struct collision_node)->region_index;
				result->bsp_index = (short)k;
				hit = TRUE;
			}
		}
	}
	return hit;
}

boolean h3_collision_model_get_features_in_sphere(struct collision_model_instance const *instance, real_point3d const *center, real radius,
	real height, real width, struct collision_feature_list *features)
{
	boolean found = FALSE;
	short node_index;

	for (node_index = 0; node_index < instance->node_count; node_index++)
	{
		struct tag_block const *bsps = h3_collision_node_bsps(instance, node_index);
		real_matrix4x3 const *matrix = &instance->matrices[node_index];
		real_matrix4x3 inverse;
		real_point3d local_center;
		long k;

		if (!bsps)
			continue;
		matrix4x3_inverse(matrix, &inverse);
		matrix4x3_transform_point(&inverse, center, &local_center);
		for (k = 0; k < bsps->count; k++)
		{
			struct collision_bsp const *bsp = TAG_BLOCK_GET_ELEMENT(bsps, k, struct collision_bsp);
			struct collision_bsp_test_sphere_result sphere;

			if (bsp->bsp3d.nodes.count > 0 && collision_bsp_test_sphere(bsp, 0, NULL, &local_center, inverse.scale * radius, &sphere))
			{
				collision_bsp_get_features_in_sphere(bsp, &sphere, matrix, height, width, instance->object_index, features);
				found = TRUE;
			}
		}
	}
	return found;
}

void h3_collision_model_render_debug(struct collision_model_instance const *instance)
{
	short node_index;

	for (node_index = 0; node_index < instance->node_count; node_index++)
	{
		struct tag_block const *bsps = h3_collision_node_bsps(instance, node_index);
		long k;

		for (k = 0; bsps && k < bsps->count; k++)
		{
			struct collision_bsp *bsp = TAG_BLOCK_GET_ELEMENT(bsps, k, struct collision_bsp);

			if (bsp->surfaces.count > 0 && bsp->edges.count > 0 && bsp->vertices.count > 0)
				render_debug_collision_bsp(bsp, &instance->matrices[node_index]);
		}
	}
}
