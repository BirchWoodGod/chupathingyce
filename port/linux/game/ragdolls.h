/*
RAGDOLLS.H

Ragdolls (ragdolls.c; display.ragdolls, HALO_RAGDOLLS): a dead body's pose
made by a small physics simulation of its own skeleton, drawn in place of
the game's. Only the picture: nothing here is game state, nothing goes over
the network or into a saved game.
*/

#ifndef __RAGDOLLS_H
#define __RAGDOLLS_H

#include "cseries.h"
#include "real_math.h"

struct damage_data;

/* ---------- the tick's side (the tick's thread, or the game's thread with
the tick joined) */

/* units.c's unit_died, not feigned: a body that may go limp */
void ragdolls_unit_died(long unit_index);
/* damage.c's object_damage_aftermath: the blow, for the impulse of a death
that follows it, or to wake a ragdoll it strikes */
void ragdolls_note_damage(long object_index, struct damage_data const *damage);
/* damage.c: the blow was a head shot that kills (a Halo 2 body goes limp at
once, and takes its push) */
void ragdolls_note_head_shot(long object_index);

/* (damage.c, a Halo 2 level's area damage) the point of a Halo 2
character's physics model's bodies - its pills and boxes on its nodes as
they stand - nearest origin: Halo 2's damage.cpp function_d74e0 measures an
area damage's distance to it (function_baff0, unknown_183910.cpp
function_183910: Havok's closest point of the object's rigid bodies, the
most within when inside). FALSE: none (not a Halo 2 character with a
physics model: the bounding centre, as Halo 2 without one) */
boolean ragdolls_h2_closest_point(long object_index, real_point3d const *origin, real_point3d *point);
/* game_time.c, after each game tick: the ragdolls simulated a tick */
void ragdolls_tick(void);
/* objects_initialize_for_new_map: none left (a new map's objects are not
the old map's) */
void ragdolls_reset(void);

/* ---------- the render's poses (render_interpolation.c) */

/* the tick's thread, copying the poses the render draws: the object has a
ragdoll's pose (copied even while the game keeps it inactive) */
boolean ragdolls_object_has_pose(long object_index);
/* ... the ragdoll's pose over the game's copy of node_count matrices, and
the sphere around it; FALSE: none */
boolean ragdolls_pose_override(long object_index, real_matrix4x3 *matrices, short node_count,
	real_point3d *center, real *radius);
/* the render with no tick running (no thread writes the ragdolls then):
the pose, or NULL */
real_matrix4x3 *ragdolls_live_node_matrices(long object_index);
boolean ragdolls_live_bounding_sphere(long object_index, real_point3d *center, real *radius);
/* the ragdolls kept, their spheres and the clusters their middles are in
(the tick's thread, or the render with no tick running) */
enum { RAGDOLLS_DRAWN_MAXIMUM = 12 };
short ragdolls_drawn_list(long *objects, real_point3d *centers, real *radii, short *clusters, short maximum);

/* (ragdolls_props.c, as a Halo 2 level loads) Halo 2's characters' joint
limits by node name, degrees: a node's cone (a hinge's bend) */
void ragdolls_h2_limits_clear(void);
void ragdolls_h2_limit_set(char const *node_name, real degrees);

/* ---------- tests (main.c's "@ragdoll ...", at the top of the main loop,
the tick joined) */
void ragdolls_test_command(char const *arguments);

#endif // __RAGDOLLS_H
