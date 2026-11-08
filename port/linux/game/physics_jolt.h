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
	PHYSICS_JOLT_PROXY,			/* a thing the ragdolls alone meet, moved where the game puts it */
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
/* the level mesh kept for the next world of the same map (physics_jolt_add_mesh's, made again after a revert) let go: a
map left */
void physics_jolt_forget_meshes(void);
int physics_jolt_exists(void);

/* a static triangle mesh (vertices xyz, triangles' vertex indices counter-
clockwise seen from the front); the body's id, -1 failed */
int physics_jolt_add_mesh(float const *vertices, int vertex_count, int const *triangles, int triangle_count);
int physics_jolt_add_body(struct physics_jolt_body_desc const *desc);
/* a triangle mesh about its origin at position, turned by rotation, that only
the ragdolls meet, moved with physics_jolt_move_kinematic: a machine's part */
int physics_jolt_add_proxy_mesh(float const *vertices, int vertex_count, int const *triangles, int triangle_count,
	float const position[3], float const rotation[4]);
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

/* ---------- a Halo 2 prop's rigid body (ragdolls_props.c): its physics
model's shapes as they are, in the body's frame (the object's, metres) - a
sphere (radius about a), a pill (radius about the segment a..b), a box (half
extents half, its centre and rotation; radius rounds it outside, as Havok's
convex radius), a convex hull of points (radius outside it) -, each its own
friction and restitution (combined with what it meets as Havok does: the square
root of the product); the mass, centre of mass and inertia Halo 2's (kg m^2
about the centre, the body's axes). */
enum
{
	PHYSICS_JOLT_SHAPE_SPHERE = 0,
	PHYSICS_JOLT_SHAPE_PILL,
	PHYSICS_JOLT_SHAPE_BOX,
	PHYSICS_JOLT_SHAPE_HULL,
};

struct physics_jolt_shape
{
	int type;
	float radius;
	float a[3], b[3];
	float half[3], centre[3], rotation[4];
	float const *points;
	int point_count;
	float friction, restitution;
};

struct physics_jolt_prop_desc
{
	struct physics_jolt_shape const *shapes;
	int shape_count;
	float mass, centre[3], inertia[9];
	float position[3], rotation[4];
	float linear_damping, angular_damping;
};

int physics_jolt_add_prop(struct physics_jolt_prop_desc const *desc);
/* (the level's material as the props see it) */
void physics_jolt_prop_material(float friction, float restitution);

/* ---------- a vehicle's rigid hull (h2_jolt_hull.c)

A compound of convex hulls about the body's origin (the object's position,
metres), with the mass, centre of mass and inertia given (Halo 2's: kg m^2
about the centre, the body's axes), its contacts' friction and restitution
combined with the level's by physics_jolt_hull_material. slot (0..63) names it
in the contact notes. */
enum
{
	PHYSICS_JOLT_HULLS = 64,
	PHYSICS_JOLT_HULL_SHAPES = 8,
};

struct physics_jolt_hull_desc
{
	float const *vertices;
	int first[PHYSICS_JOLT_HULL_SHAPES], count[PHYSICS_JOLT_HULL_SHAPES];
	int shape_count;
	float convex_radius;
	float friction, restitution;
	float centre[3];
	float mass;
	float inertia[9];
	float position[3];
	float rotation[4];
	float linear_damping, angular_damping, gravity_factor;
	int slot;
};

/* a new contact of a hull, as the step found it: the speed its point closes
at along the contact's normal (metres a second, > 0 toward each other),
other the other hull's slot, else -1 (the level, a prop) */
struct physics_jolt_contact
{
	int slot, other;
	float speed;
	float point[3], normal[3];
};

int physics_jolt_add_hull(struct physics_jolt_hull_desc const *desc);
/* (the level's material as the hulls see it, and the hulls' contact tuning) */
void physics_jolt_hull_material(float friction, float restitution);
/* a torque's impulse (kg m^2 / s) */
void physics_jolt_add_angular_impulse(int body, float const impulse[3]);
/* (a test's) a ray against the level and everything in the world: the
fraction of it to the first hit, or -1 */
float physics_jolt_ray(float const origin[3], float const direction[3]);
/* the last step's new contacts (they are forgotten); how many */
int physics_jolt_take_contacts(struct physics_jolt_contact *contacts, int most);
/* whether the hull of a slot touched anything in the last step */
int physics_jolt_hull_touching(int slot);

/* ---------- ragdolls (only the picture: they meet the props as fixed)

A part per bone, parents first: its body's origin the joint at its top (the
node at the death), a capsule from there to end (its child's node), else a
sphere; the joint to its parent at its origin: a hinge about axis, bent from
reference (the bone above) toward direction (this bone) between minimum and
maximum radians, else a swing-twist cone of maximum radians about reference
(the bone's way in the default pose) for direction (its way now), twisting
twist radians either way. All in the world, metres. */
struct physics_jolt_ragdoll_part
{
	int parent;
	float position[3];
	int capsule;
	float end[3];
	float radius;
	float mass;
	int hinge;
	float axis[3];
	float reference[3];
	float direction[3];
	float minimum, maximum, twist;
	float velocity[3];
};

struct physics_jolt_ragdoll_tuning
{
	float friction, linear_damping, angular_damping, joint_friction;
	/* (a capsule's ends drawn in by this share of its radius; parts
	nearer than separation at the start never meet) */
	float capsule_inset, separation;
	/* (continuous collision for the parts: a fast limb cannot pass through
	a thin wall, at a cost) */
	int linear_cast;
};

int physics_jolt_ragdoll_create(struct physics_jolt_ragdoll_part const *parts, int count,
	struct physics_jolt_ragdoll_tuning const *tuning);
void physics_jolt_ragdoll_destroy(int ragdoll);
void physics_jolt_ragdoll_get_part(int ragdoll, int part, float position[3], float rotation[4]);
void physics_jolt_ragdoll_add_velocity(int ragdoll, int part, float const velocity[3]);
int physics_jolt_ragdoll_active(int ragdoll);
void physics_jolt_ragdoll_set_active(int ragdoll, int active);
/* (bumped by each physics_jolt_create: a ragdoll's number from an older
world is no longer its) */
unsigned long physics_jolt_generation(void);

/* ---------- a character's rigid ragdoll (h2_jolt_ragdoll.c): Halo 2's physics
model's bodies and joints as they are

A body a node, parents first: its origin and rotation the node's (metres,
quaternion x y z w, the world), its shape in its own frame - a pill from bottom
to top of radius, else a box of half extents at box_centre turned by
box_rotation -, its mass and inertia the tag's (kg m^2 about its centre of
mass, its own axes). Its joint to its parent is at the body's origin:
- limits[0..1] a hinge: axis + reference on the parent, axis + direction on
  this one, positive turning direction from reference about axis;
- limits[0..5] a ragdoll joint: twist about forward, swing about left, swing
  about up (toward left positive), radians, frame_parent and frame_child each
  forward, left.
friction a torque, N m. */
enum
{
	PHYSICS_JOLT_RIG_JOINT_NONE = 0,
	PHYSICS_JOLT_RIG_JOINT_HINGE,
	PHYSICS_JOLT_RIG_JOINT_RAGDOLL,
};

struct physics_jolt_rig_body
{
	int parent;
	int joint;
	float position[3], rotation[4], velocity[3];
	int box;
	float radius, bottom[3], top[3];
	float half[3], box_centre[3], box_rotation[4];
	float mass, inertia[9];
	float friction, restitution, linear_damping, angular_damping;
	/* (each a body's own axes; a hinge's: axis, reference on the parent, axis,
	direction on the body) */
	float parent_axes[6], axes[6];
	float limits[6], joint_friction;
	/* (continuous collision) */
	int linear_cast;
};

int physics_jolt_rig_create(struct physics_jolt_rig_body const *bodies, int count);
/* each joint's limits and friction times scale (Halo 2's settle schedule) */
void physics_jolt_rig_settle(int ragdoll, float scale);
/* (collision_steps <= 0: HALO_JOLT_STEPS, else the default) */
void physics_jolt_step(float dt, int collision_steps);
/* (frame_timing.c: a "jolt-timing:" line, the steps since the last) */
void halo_jolt_timing_report(void);
void physics_jolt_get_stats(struct physics_jolt_stats *stats);

#ifdef __cplusplus
}
#endif

#endif // __PHYSICS_JOLT_H
