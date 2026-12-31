/*
H3_COLLISION_MODELS.H

A Halo 3 vehicle's own collision model, every piece of it solid.

Halo 3 splits a vehicle's collision model into regions (the Warthog's hull,
bumper, fenders and wheels; the Wraith's hatch, cockpit, front and rear
hull, rudders and wings), each with its permutations, each permutation with
its collision BSPs, and each BSP on a node of the model. A test walks every
region's current permutation and every BSP in it, and tests each in its
node's frame (Aaron Summers' Halo 3 decomp, summers-aaron/halo-3-xbox-360
f0728e3, tu/blamlibxbox/collision_models.cpp:
collision_model_bsp_iterator_new, collision_model_bsp_iterator_next,
collision_model_test_vector, collision_model_get_features_in_sphere).

This engine's collision node holds one region and picks one BSP of its
block by that region's permutation, so where several of Halo 3's regions
sit on one node (the Wraith's four on its hull) only one of them was solid.
The level's make (h3_vehicles.c, h3v_collision_write) puts every BSP of a
node's regions' first permutations in the node's block and marks the model
(H3_COLLISION_WHOLE_MARK in its first unused word); collision_models.c's
tests then come here for such a model, on a Halo 3 level only, and test
each BSP of each node.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef __H3_COLLISION_MODELS_H
#define __H3_COLLISION_MODELS_H

/* ---------- headers */

#include "math/real_math.h"

/* ---------- constants */

enum
{
	/* (a collision model's unused[0]: every BSP of each of its nodes solid) */
	H3_COLLISION_WHOLE_MARK = 0x68336377,
};

/* ---------- prototypes */

struct collision_model_instance;
struct collision_model_test_vector_result;
struct collision_model_test_pill_result;
struct collision_feature_list;

/* whether a collision model is tested here (a Halo 3 level's, marked) */
boolean h3_collision_model_whole(struct collision_model_instance const *instance);

boolean h3_collision_model_test_point(struct collision_model_instance const *instance, real_point3d const *point);
boolean h3_collision_model_test_vector(struct collision_model_instance const *instance, unsigned long flags, real_point3d const *point,
	real_vector3d const *vector, struct collision_model_test_vector_result *result);
boolean h3_collision_model_test_pill(struct collision_model_instance const *instance, real_point3d const *point, real_vector3d const *vector,
	real radius, struct collision_model_test_pill_result *result);
boolean h3_collision_model_get_features_in_sphere(struct collision_model_instance const *instance, real_point3d const *center, real radius,
	real height, real width, struct collision_feature_list *features);
void h3_collision_model_render_debug(struct collision_model_instance const *instance);

#endif
