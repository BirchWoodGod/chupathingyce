/*
PHYSICS_JOLT.H

A small C face on Jolt Physics (port/third_party/jolt, MIT; physics_jolt.cpp),
for the physics props' second engine (ragdolls_props.c, HALO_PHYSICS_ENGINE=jolt;
built only with HALO_JOLT). Units are the caller's (the props hand it metres);
rotations are quaternions x y z w. One world at a time, stepped on the game's
thread.
*/

#ifndef __PHYSICS_JOLT_H
#define __PHYSICS_JOLT_H

#ifdef __cplusplus
extern "C" {
#endif

enum
{
	PHYSICS_JOLT_STATIC = 0,	/* the level: never moves */
	PHYSICS_JOLT_DYNAMIC,		/* a prop */
	PHYSICS_JOLT_KINEMATIC,		/* a unit: moved to where the game puts it */
};

struct physics_jolt_body_desc
{
	int motion;					/* PHYSICS_JOLT_... */
	/* the shape: a convex hull of points (point_count >= 4), else a cylinder
	(radius, half_height > 0) about axis 0/1/2 through centre, else a capsule
	(radius, half_height) upright */
	float const *points;
	int point_count;
	float convex_radius;
	int cylinder_axis;			/* -1: a capsule if radius > 0 */
	float radius, half_height;
	float centre[3];
	float position[3];
	float rotation[4];
	float mass;					/* <= 0: from the shape at density 1000 */
	float friction, restitution;
	float linear_damping, angular_damping;
	int start_active;
};

struct physics_jolt_stats
{
	unsigned long bytes_now, bytes_peak, allocations;
	int bodies, active_bodies;
	/* (no 64-bit fields: the game's units are built with -malign-double,
	this one without) */
	float step_ms_total;
	unsigned long steps;
};

/* a world for at most this many bodies; 0: failed */
int physics_jolt_create(int maximum_bodies, float const gravity[3]);
void physics_jolt_destroy(void);
int physics_jolt_exists(void);

/* a static triangle mesh (vertices xyz, triangles' vertex indices counter-
clockwise seen from the front); the body's id, -1 failed */
int physics_jolt_add_mesh(float const *vertices, int vertex_count, int const *triangles, int triangle_count);
int physics_jolt_add_body(struct physics_jolt_body_desc const *desc);
void physics_jolt_remove_body(int body);

/* after adding the level */
void physics_jolt_optimize(void);

void physics_jolt_set_transform(int body, float const position[3], float const rotation[4], int activate);
void physics_jolt_move_kinematic(int body, float const position[3], float const rotation[4], float dt);
void physics_jolt_get_transform(int body, float position[3], float rotation[4]);
void physics_jolt_get_velocity(int body, float linear[3], float angular[3]);
void physics_jolt_set_velocity(int body, float const linear[3], float const angular[3]);
/* an impulse (mass x velocity) at a point (NULL: the centre of mass) */
void physics_jolt_add_impulse(int body, float const impulse[3], float const point[3]);
float physics_jolt_mass(int body);
void physics_jolt_activate(int body);
void physics_jolt_deactivate(int body);
int physics_jolt_active(int body);
/* the body's collision on or off (a kinematic unit out of play) */
void physics_jolt_set_enabled(int body, int enabled);

void physics_jolt_step(float dt, int collision_steps);
void physics_jolt_get_stats(struct physics_jolt_stats *stats);

#ifdef __cplusplus
}
#endif

#endif // __PHYSICS_JOLT_H
