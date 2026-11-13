/*
RAGDOLLS.C

Ragdolls (display.ragdolls, HALO_RAGDOLLS; the Vita's settings panel:
Graphics > Detail > Ragdolls): a character killed goes limp and falls as a
body falls - knocked by the blow that killed it, its arms and legs thrown
apart by a grenade's blast - and comes to rest on the ground, the steps or
the rocks it lands on, instead of its death animation's last pose laid onto
the ground (the game's own limp body, biped_limp_noodle.c).

Only the picture. A ragdoll is a pose drawn for a dead body: the body
itself - its place, its node matrices, its hit boxes and markers, what
projectiles meet - is the game's as ever, and nothing here is game state:
nothing goes over the network, into a checkpoint or a saved game, nothing
draws from the game's random numbers or its memory. Each machine of a
network game (co-op, multiplayer, crossplay) simulates its own. The tick
hash proves it: a run with ragdolls and one without keep the same game
state, tick for tick (the commit's message).

The idea is jojoxdk's "Halo 1 MCC Box3D Physics Mod" (MIT), which gives
MCC's Halo ragdolls with Erin Catto's Box3D: its joint types and limits come
from the animation graph's limp body nodes (ball and socket, hinge, no
movement, and their ranges), knees and elbows bend as far as its hinges let
them (150 and 145 degrees), hips 45 degrees, a body thrown by the blow that
killed it. Nothing of its code or its rig files is used (its rigs are taken
from the game's tags; these are made here, at run time, from each model's
own nodes). The solver is not Box3D but a small position-based one written
for the Vita: Box3D is some 60,000 lines of C, its SIMD for 64-bit ARM only
(the Vita's 32-bit A9 gets its scalar path), and would need the structure
BSP turned into a mesh of its own (the mod rebuilds one at every BSP switch
and breakable surface); a ragdoll here is a few dozen particles and
constraints, and meets the world through the game's own collision tests.

Which bodies: those the game itself lays limp, by their biped's own flag
(uses limp body physics): the marines, crewmen, the Master Chief, the
Covenant, the Flood's combat forms; not the cinematics' characters,
Cortana, the Monitor, sentinels, infection forms or the scripts' wounded
marines. A Custom Edition map's bipeds as their maker set them.

The rig, made when a body dies from its model's nodes (no game file or
data is shipped):
- a particle at each node that is not a finger, a gun, an eye or the like,
  and lies at least 2.5 cm (0.025 world units, a world unit 10 feet) from
  its nearest particle ancestor: the pelvis, spine, neck, head, clavicles,
  upper arms, forearms, hands, thighs, calves, feet of the game's
  characters (19 on the Master Chief and the marines, 21 on an Elite);
- the particles of a node with two or more particle children (the pelvis
  with the spine and thighs, the chest with the neck and clavicles) and its
  parent's are held rigid together by shape matching (the shape of the body
  at its death, found again every step with the rotation that best fits it:
  Mueller et al., "Meshless deformations based on shape matching" 2005,
  "A robust method to extract the rotational part of deformations" 2016);
- every other particle is held at its distance from its parent particle;
- every joint is limited as the mod limits it: the bone below a joint stays
  within a cone about its direction in the model's default pose, measured
  from the rigid part above it (the distances to that part's particles
  kept between those the cone allows), its half-angle the animation graph
  node's range (halved, 6 to 90 degrees) or the mod's for that joint;
- the knees, an Elite's and a Jackal's horselinks and the elbows are
  hinges: the bone below kept within 10 degrees of the plane square to the
  joint node's up axis (as it stood at the death, turned with the bone
  above) and bent only the way it bends - every character's dying pose
  bends a knee or an elbow toward its node's -up, a horselink toward +up -,
  straight at most (5 degrees over);
- a node's pose is its pose at death turned as its part has turned since
  (the rigid parts by their fitted rotation, a bone by the turn that takes
  its direction then to its direction now, carried from its parent's), and
  the nodes without a particle carried rigidly by their parents.

Each game tick (30 a second) a ragdoll is stepped twice, four rounds of
its constraints each (Verlet integration, the game's gravity), and its
particles meet the structure BSP: a particle that moved is tested with one
collision vector from where it stood at the tick's start to where it ends
(its radius further), and stopped at the surface with Coulomb friction; the
planes it met are kept to every step without a test while it touches them;
a particle put out of one surface into another (a corner) goes back to
where it stood. The particles of a rigid part near its centre (the hips by
the pelvis, the clavicles and neck by the chest) get a vector only once a
point test finds them in solid structure: the centre's sphere stands for
them.
The particles' radius is the animation graph's limp body node radius (3 cm
by default), one and a half that for the pelvis, chest and head.

The death: unit_died (not a feigned one) names the body; the next tick it
starts from its pose then, moving as the body moves (the game has already
thrown it with the blow's acceleration) but no faster than 6 m/s - Halo's
blasts throw a body at 15 m/s and more, 20 m and further, a ragdoll 3 or 4
m; a local player's own, which the camera follows, as the game threw it -,
and the blow that killed it
(object_damage_aftermath) adds to that: an explosion throws each particle
away from its centre, the nearest the most; a shot or a blow pushes the
particle nearest its line (at least 3.5 m/s) and the one that kills knocks
the whole body back (3.5 to 6 m/s); a melee blow (the damage category
melee: a punch, a rifle butt, a plasma sword) throws the whole body along it
at 12 m/s or more, a little upward, the part nearest the line hardest. A
body killed by a shot or a blow first follows its death animation, lightly,
for an eighth of a second, let go of a little more each tick, so the game's
death reactions still start the fall; one killed by an explosion
or a melee blow is thrown at once. Where the game
has the body (thrown further) does not bound the ragdoll: the render finds a
ragdoll in the cluster it lies in (render_ragdolls_find), not only in the
clusters the game has its body in; past 150 m from it, it is let go.

The budget, for the Vita's tick: four ragdolls awake at most
(HALO_RAGDOLLS_ACTIVE), twelve kept (asleep, their pose drawn as they came
to rest). A ragdoll falls asleep when no particle has moved more than 1.5
mm a tick for half a second, or after ten seconds awake, and costs nothing
more but the copy of its pose; a new death past four awake puts the one
awake longest to sleep; past twelve kept, the one not drawn for longest is
let go (its body drawn as the game lays it again). A blow that strikes a
sleeping ragdoll wakes it.

The threads: the ragdolls are stepped on the tick's thread after each game
tick (game_time.c), read only the game's state and write only their own.
The render draws them through the tick's poses (render_interpolation.c):
the tick copies each ragdoll's pose over its body's as it copies the poses
the next frame draws, so the frame drawn while the next tick runs draws
the pose of the tick it shows, with or without frame interpolation; a
frame drawn with no tick running (no thread steps the ragdolls then) reads
the pose here. A checkpoint revert, a saved game or a new map lets every
ragdoll go (halo_map_generation, ragdolls_reset).

HALO_RAGDOLLS_LOG=1: a line each time a ragdoll starts, sleeps, wakes or is
let go and why, and its cost every ten seconds while any is kept; =2 each
ragdoll's rig too; =3 every tenth tick of each awake one, its particle that
moved most. main.c's "@ragdoll ..." test commands
(port/vita/tests/run_ragdolls_test.sh): "boom [count] [range]" a grenade's
explosion beside the nearest living characters, "punch [count] [range]" a
melee blow from the player that kills each, "shoot [count] [range]" an
assault rifle bullet from the player that kills each, "kill [count] [range]"
kills them outright, "stats" and "check" log what the ragdolls are and cost,
"where" where each is.
*/

#include "cseries.h"
#include "real_math.h"
#include "objects/objects.h"
#include "objects/object_definitions.h"
#include "game/game.h"
#include "game/game_globals.h"
#include "objects/damage.h"
#include "objects/damage_effect_definitions.h"
#include "models/model_definitions.h"
#include "models/model_animation_definitions.h"
#include "units/units.h"
#include "units/bipeds.h"
#include "units/biped_definitions.h"
#include "physics/collisions.h"
#include "physics/collision_model_definitions.h"
#include "objects/damage_resistances.h"
#include "scenario/scenario.h"
#include "game/players.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_groups.h"
#include "cache/cache_files.h"
#include "render_epoch.h"
#include "ptick.h"
#ifdef HALO_LINUX
#include "h2_level_fast.h" /* (perf/ce-floor-2) the Halo 2 level tests inline */
#endif

#include "ragdolls.h"
#include "h2_render_nodes.h"
#include "ragdolls_solver.h"
#include "ragdolls_props.h"
#include "h2_ragdoll_rules.h"
#include "h2_jolt_ragdoll.h"
#ifdef HALO_JOLT
#include "physics_jolt.h"
#endif

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* port/linux/src/port_config.c */
int config_boolean(const char *name);
extern volatile unsigned long halo_settings_generation;
void platform_log(const char *format, ...);
/* the host's clock, microseconds */
unsigned long long vita_host_time_us(void);
/* physics.c: world units a tick, each tick */
extern real global_gravity;
/* models.c */
void model_get_node_matrices(struct model const *model, real_matrix4x3 *node_matrices, real_point3d const *origin,
	real_vector3d const *forward, real_vector3d const *up);
/* damage.c's */
void damage_kill_object_for_player(long object_index, long player_index);
/* h2_player_physics.c: a Halo 2 level is loaded */
boolean h2_player_physics_level(void);
/* (C99's, which the game's gnu89 headers leave undeclared; sinf, cosf, acosf and atan2f are
halo_math.h's, the same bits on every port) */
float sqrtf(float x);
float fabsf(float x);

/* ---------- constants */

enum
{
	/* bodies whose pose is a ragdoll's, awake or asleep */
	RAGDOLL_SLOTS = 12,
	/* awake at once, by default (HALO_RAGDOLLS_ACTIVE) */
	RAGDOLL_ACTIVE_DEFAULT = 4,
	RAGDOLL_MAXIMUM_NODES = MAXIMUM_NODES_PER_MODEL,
	RAGDOLL_MAXIMUM_PARTICLES = 24,
	RAGDOLL_MAXIMUM_CONSTRAINTS = 112,
	RAGDOLL_MAXIMUM_CLUSTERS = 6,
	RAGDOLL_CLUSTER_MEMBERS = 6,
	/* the particles of the rigid part above a joint its cone is kept from */
	RAGDOLL_MAXIMUM_SHELL = 4,
	RAGDOLL_PLANES = RAGDOLLS_SOLVER_PLANES,
	RAGDOLL_PENDING = 16,
	RAGDOLL_DAMAGE_NOTES = 16,
	RAGDOLL_SUBSTEPS = 2,
	RAGDOLL_ITERATIONS = 4,
	/* the fewest particles a rig may have (a sentinel's, an infection
	form's skeleton is no body) */
	RAGDOLL_MINIMUM_PARTICLES = 8,

	/* a body dead in a vehicle's seat waits this many ticks to fall out, or
	for room among the awake */
	RAGDOLL_PENDING_TICKS = 90,
	/* a blow is the death's if it came this many ticks before it */
	RAGDOLL_NOTE_TICKS = 3,
	/* (a Halo 2 body: how long a head shot counts for its start; how long a
	body waits for its death animation and the budget before it is left to
	the game's own) */
	RAGDOLL_HEAD_SHOT_TICKS = 150,
	RAGDOLL_RIG_PENDING_TICKS = 300,
	/* still this long, asleep (after at least the second) */
	RAGDOLL_SLEEP_TICKS = 15,
	RAGDOLL_SLEEP_AGE = 20,
	/* awake this long at most */
	RAGDOLL_AWAKE_TICKS = 300,
	/* the game's body still thrown about this long after the death: its
	moves are not the end of a ragdoll asleep */
	RAGDOLL_FLIGHT_TICKS = 150,
	/* ragdolls started a tick at most */
	RAGDOLL_STARTS_PER_TICK = 2,
	/* awake this long at least before put to sleep for another, and still
	this long */
	RAGDOLL_ROOM_TICKS = 30,
	RAGDOLL_ROOM_STILL_TICKS = 3,
	/* following the death animation (a shot's or a blow's death; short, so
	the shot's knock back shows) */
	RAGDOLL_FOLLOW_TICKS = 4,
	/* a remembered plane, kept this many ticks without touching it */
	RAGDOLL_PLANE_TICKS = RAGDOLLS_SOLVER_PLANE_TICKS,
	/* kept, not drawn for this many frames: let go first */
	RAGDOLL_UNSEEN_FRAMES = 30,
};

enum
{
	_ragdoll_free = 0,
	_ragdoll_awake,
	_ragdoll_asleep,
};

/* why a ragdoll was let go (the log's words) */
enum
{
	_ragdoll_released_gone,
	_ragdoll_released_alive,
	_ragdoll_released_attached,
	_ragdoll_released_changed,
	_ragdoll_released_setting,
	_ragdoll_released_map,
	_ragdoll_released_not_a_number,
	_ragdoll_released_far,
	_ragdoll_released_replaced,
	_ragdoll_released_body_moved,
	NUMBER_OF_RAGDOLL_RELEASE_REASONS
};

static char const *const ragdoll_release_names[NUMBER_OF_RAGDOLL_RELEASE_REASONS] =
{
	"gone", "alive again", "attached", "its model changed", "the setting off", "the game state replaced",
	"not a number", "too far from its body", "replaced", "its body moved",
};

/* animation graph nodes' joint flags (biped_limp_noodle.c's) */
enum
{
	_ragdoll_joint_ball_and_socket_bit = 0,
	_ragdoll_joint_hinge_bit,
	_ragdoll_joint_no_movement_bit,
};

/* the shortest bone a particle stands for (world units: 2.5 cm) */
#define RAGDOLL_MINIMUM_BONE 0.025f
/* the limp body node radius when the graph gives none, and its bounds */
#define RAGDOLL_DEFAULT_RADIUS 0.03f
#define RAGDOLL_MAXIMUM_RADIUS 0.07f
/* air drag a step (of 1: none; the game's bodies fly without any) */
#define RAGDOLL_DAMPING 0.999f
/* a hinge's child out of its plane by more than this share of its bone
(sin 10 degrees), and bent the wrong way past this share (sin 5) */
#define RAGDOLL_HINGE_SLACK 0.17f
#define RAGDOLL_HINGE_OVER 0.087f
/* the most a body's own motion starts its ragdoll with (6 m/s: thrown 3
or 4 m, the length of a body or two; Halo's blasts throw its bodies at 15
m/s and more, 20 m and further), world units a tick; a local player's
own body, which the camera follows, as the game threw it */
#define RAGDOLL_LAUNCH_SPEED (6.0f / 3.048f / TICKS_PER_SECOND)
/* friction against the world, static and kinetic (a body sticks on slopes
up to about 40 degrees) */
#define RAGDOLL_STATIC_FRICTION 0.85f
#define RAGDOLL_KINETIC_FRICTION 0.6f
/* moved less than this in a tick (1.5 mm): still */
#define RAGDOLL_STILL 0.0005f
/* moved less than this, against a plane met: not tested again */
#define RAGDOLL_RESTING 0.0008f
/* nearer a plane than its radius and this, a particle touches it */
#define RAGDOLL_TOUCHING 0.002f
/* a plane is forgotten once the particle is this far from where it met it */
#define RAGDOLL_PLANE_REACH 0.12f
/* how hard a body killed by a shot follows its death animation at first
(lightly: the shot's knock back shows) */
#define RAGDOLL_FOLLOW_STRENGTH 0.2f
/* a shot's least push (3.5 m/s; the mod's 1.7 barely moved a limb), world
units a tick */
#define RAGDOLL_SHOT_SPEED (3.5f / 3.048f / TICKS_PER_SECOND)
/* the shot that kills knocks the whole body back along it, a little
upward: at least 3.5 m/s, at most 6 (a shotgun's or a sniper's own push) */
#define RAGDOLL_SHOT_KNOCKBACK (3.5f / 3.048f / TICKS_PER_SECOND)
#define RAGDOLL_SHOT_KNOCKBACK_SCALE 0.5f
/* a melee blow's least push (12 m/s: a Spartan's punch throws a grunt
some way), world units a tick: the whole body thrown along it (the damage
category melee, ai.c's _damage_category_melee) */
#define RAGDOLL_MELEE_SPEED (12.0f / 3.048f / TICKS_PER_SECOND)
#define RAGDOLL_DAMAGE_CATEGORY_MELEE 6
/* the most an impulse adds to a particle (8 m/s; the mod's 12 throws the
whole body, which the game has already thrown here); a melee blow's whole
body throw, 14 */
#define RAGDOLL_MAXIMUM_IMPULSE (8.0f / 3.048f / TICKS_PER_SECOND)
#define RAGDOLL_MELEE_MAXIMUM (14.0f / 3.048f / TICKS_PER_SECOND)
/* a ragdoll this far from its body's root node is let go (world units:
150 m; a blast throws the game's body 40 m and more, its ragdoll a few:
only a body put elsewhere) */
#define RAGDOLL_TETHER 50.0f
/* asleep, its body moved this far by the game: let go (world units: 6 m) */
#define RAGDOLL_BODY_MOVED 2.0f
/* the drawn sphere: around the particles, this much more */
#define RAGDOLL_SPHERE_MARGIN 0.12f

/* the vector tests' surfaces: the structure, seen from the front, not its
invisible ones (player clipping) */
#define RAGDOLL_COLLISION_FLAGS \
	(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) | \
	FLAG(_collision_test_ignore_invisible_surfaces_bit))
#define RAGDOLL_SOLID_FLAGS FLAG(_collision_test_structure_bit)

#define RAGDOLL_DEGREES(d) ((d) * 0.017453292f)

/* ---------- structures */

/* biped_limp_noodle.c's: an animation graph's node, its joint's type and
range */
struct ragdoll_graph_node
{
	char name[TAG_STRING_LENGTH + 1];
	short next_sibling_node_index;
	short first_child_node_index;
	short parent_node_index;
	word pad;
	unsigned long flags;
	real_vector3d base_vector;
	real range;
	long pad1;
};

/* (struct ragdoll_rotation, ragdoll_plane, ragdoll_particle: ragdolls_solver.h) */

/* two particles' distance kept between minimum and maximum */
struct ragdoll_constraint
{
	unsigned char a, b;
	real minimum, maximum;
	/* a joint's cone (ragdoll_joint_add; cone 0: not one): its half-angle,
	the default angle at the joint between its bone and the particle above
	it, their lengths, and the distances as built (Halo 2's settle schedule
	loosens the cone: ragdoll_h2_settle) */
	real cone, beta, above_length, bone_length;
	real built_minimum, built_maximum;
};

/* particles held rigid in their shape at the death */
struct ragdoll_cluster
{
	short count;
	short centre;
	unsigned char members[RAGDOLL_CLUSTER_MEMBERS];
	real_vector3d rest[RAGDOLL_CLUSTER_MEMBERS];
	/* the rotation since the death (w, i, j, k), kept from step to step */
	real quaternion[4];
	boolean warm;
};

struct ragdoll
{
	long object_index;
	unsigned long map_generation;
	short state;
	short node_count, particle_count, constraint_count, cluster_count, hinge_count;
	short still_ticks;
	short follow_ticks;
	long age;
	long awake_ticks;
	/* the order it started in, and was last woken in (the oldest is put to
	sleep, the least seen let go) */
	unsigned long started;
	unsigned long woken;
	struct ragdoll_particle particles[RAGDOLL_MAXIMUM_PARTICLES];
	struct ragdoll_constraint constraints[RAGDOLL_MAXIMUM_CONSTRAINTS];
	struct ragdoll_cluster clusters[RAGDOLL_MAXIMUM_CLUSTERS];
	/* nodes, parents before children */
	short node_order[RAGDOLL_MAXIMUM_NODES];
	short node_parent[RAGDOLL_MAXIMUM_NODES];
	signed char node_particle[RAGDOLL_MAXIMUM_NODES];
	/* a particle's node: its matrix at the death; any other: its matrix in
	its parent's */
	real_matrix4x3 local[RAGDOLL_MAXIMUM_NODES];
	/* the pose drawn */
	real_matrix4x3 pose[RAGDOLL_MAXIMUM_NODES];
	real_point3d center;
	real radius;
	/* where its body was the last tick it was awake (or, the first five
	seconds, the last tick: the game's body thrown further than its own) */
	real_point3d body;
	/* the tick it started on (ragdoll_ticks) */
	unsigned long started_tick;
	/* the cluster its middle is in (NONE: none), the render's: it is
	drawn when that cluster is (ragdolls_drawn) */
	short drawn_cluster;
	/* self-collision: the torso a capsule from its pelvis particle to its
	neck's (NONE: none), its radius; the limbs' far particles kept out of
	it (knees, feet, elbows, hands), and the two legs' out of each other */
	short torso_low, torso_high;
	real torso_radius;
	short limb_count;
	signed char limbs[12];
	signed char limb_side[12];
	/* Halo 2's rules (a Halo 2 level's: ragdoll_h2_rules): its joints'
	limits' scale now (h2_ragdoll_settle_scale; 1 the tags') */
	boolean h2;
	real settle_scale;
	/* each particle's joint limit (ragdoll_joint_cone), radians */
	real cones[RAGDOLL_MAXIMUM_PARTICLES];
	/* (HALO_PHYSICS_ENGINE=jolt) its Jolt ragdoll - a part a particle -,
	NONE none, of the Jolt world of this generation */
	int jolt;
	unsigned long jolt_generation;
	/* (a Halo 2 character on Jolt: h2_jolt_ragdoll.c) its physics model's rig -
	a particle a body, in its order -, each body's turn at the death (x y z w) */
	struct h2_jolt_ragdoll_rig const *rig;
	float rig_turn[RAGDOLL_MAXIMUM_PARTICLES][4];
};

struct ragdoll_pending
{
	long object_index;
	unsigned long tick;
};

struct ragdoll_damage_note
{
	long object_index;
	unsigned long tick;
	boolean explosion;
	/* a melee blow (a punch, a rifle butt, a sword): the whole body thrown */
	boolean melee;
	real_point3d origin;
	real_vector3d direction;
	/* world units a tick */
	real speed;
};

/* ---------- globals */

static struct ragdoll ragdolls[RAGDOLL_SLOTS];
static boolean ragdoll_h2_rules(void);
static void ragdoll_h2_death_push(struct ragdoll *ragdoll, struct ragdoll_damage_note const *note);
/* by an object's absolute index, its ragdoll's slot plus one (0: none) */
static unsigned char ragdoll_slot_by_object[MAXIMUM_OBJECTS_PER_MAP];
static struct ragdoll_pending ragdoll_pending[RAGDOLL_PENDING];
static short ragdoll_pending_count;
static struct ragdoll_damage_note ragdoll_notes[RAGDOLL_DAMAGE_NOTES];
static short ragdoll_next_note;
/* (the last head shots that killed: objects, ticks) */
static struct
{
	long object_index;
	unsigned long tick;
} ragdoll_head_shots[RAGDOLL_DAMAGE_NOTES];
static short ragdoll_next_head_shot;
/* the ragdolls' own count of game ticks, and of ragdolls started */
static unsigned long ragdoll_ticks;
/* (Jolt: its world's step time on the ticks a Jolt ragdoll was awake, the
ragdolls awake those ticks; and on the ticks none was) */
static struct
{
	float last_total_ms, busy_ms, idle_ms;
	unsigned long busy_ticks, idle_ticks, awake_sum;
	short most_awake;
} ragdoll_jolt_cost;
static unsigned long ragdoll_sequence;
static unsigned long ragdoll_map_generation;
/* (the rig building's) the model's default pose */
static real_matrix4x3 ragdoll_bind[RAGDOLL_MAXIMUM_NODES];

static struct
{
	unsigned long started, rejected, slept, woken, released[NUMBER_OF_RAGDOLL_RELEASE_REASONS];
	unsigned long start_fixed, solid_reverts, not_a_number;
	/* the ticks with a ragdoll awake, their time, the most a tick, the
	collision vectors and point tests */
	unsigned long busy_ticks;
	unsigned long long busy_us, most_us;
	/* ragdolls stepped (one a tick each), and the starts' time */
	unsigned long steps;
	unsigned long long start_us;
	unsigned long rays, point_tests;
	/* the poses the render was given: copied over the body's with the
	tick's poses, and read with no tick running (racy counts, the render's
	and the tick's threads) */
	unsigned long copied, read_live;
	short most_awake, most_kept;
	/* (the log's window) */
	unsigned long window_ticks;
	unsigned long long window_us, window_most_us;
	unsigned long window_rays;
} ragdoll_stats;

/* ---------- the setting */

static boolean ragdolls_setting_read(
	char const *variable,
	char const *config_name)
{
	char const *setting = getenv(variable);

	/* (as port_config.c reads it: "0", "false", "no" and "off" are false) */
	if (setting && *setting)
	{
		return strcmp(setting, "0") && strcasecmp(setting, "false") && strcasecmp(setting, "no") &&
			strcasecmp(setting, "off");
	}
	return config_name ? config_boolean(config_name) != 0 : FALSE;
}

static int ragdolls_enabled_value = -1;
static short ragdolls_active_cap_value = RAGDOLL_ACTIVE_DEFAULT;

static void ragdolls_settings_update(
	void)
{
	static unsigned long settings_seen;

	/* (the environment first: the Vita's settings panel sets the variable,
	read again when it changes something - halo_settings_generation - so
	the row is live) */
	if (ragdolls_enabled_value < 0 || settings_seen != halo_settings_generation)
	{
		char const *active = getenv("HALO_RAGDOLLS_ACTIVE");

		settings_seen = halo_settings_generation;
#ifdef HALO_DEDICATED_SERVER
		ragdolls_enabled_value = FALSE;
#else
		ragdolls_enabled_value = ragdolls_setting_read("HALO_RAGDOLLS", "display.ragdolls");
#endif
		ragdolls_active_cap_value = RAGDOLL_ACTIVE_DEFAULT;
		if (active && *active)
		{
			int value = atoi(active);

			ragdolls_active_cap_value = (short)(value < 1 ? 1 : value > RAGDOLL_SLOTS ? RAGDOLL_SLOTS : value);
		}
	}
}

static boolean ragdolls_enabled(
	void)
{
	ragdolls_settings_update();
	return ragdolls_enabled_value != 0;
}

/* ---------- the log */

static int ragdolls_log_level(
	void)
{
	static int level = -1;

	if (level < 0)
	{
		char const *setting = getenv("HALO_RAGDOLLS_LOG");

		level = setting ? atoi(setting) : 0;
	}
	return level;
}

static char const *ragdoll_object_name(
	long object_index)
{
	struct object_datum *object = object_try_and_get(object_index);

	return object ? tag_name_strip_path(tag_get_name(object->definition_index)) : "none";
}

/* ---------- vectors */

static real ragdoll_dot(real_vector3d const *a, real_vector3d const *b)
{
	return a->i * b->i + a->j * b->j + a->k * b->k;
}

static void ragdoll_cross(real_vector3d const *a, real_vector3d const *b, real_vector3d *result)
{
	real_vector3d c;

	c.i = a->j * b->k - a->k * b->j;
	c.j = a->k * b->i - a->i * b->k;
	c.k = a->i * b->j - a->j * b->i;
	*result = c;
}

static void ragdoll_between(real_point3d const *from, real_point3d const *to, real_vector3d *result)
{
	result->i = to->x - from->x;
	result->j = to->y - from->y;
	result->k = to->z - from->z;
}

static real ragdoll_length(real_vector3d const *v)
{
	return sqrtf(ragdoll_dot(v, v));
}

static real ragdoll_distance(real_point3d const *a, real_point3d const *b)
{
	real_vector3d v;

	ragdoll_between(a, b, &v);
	return ragdoll_length(&v);
}

static real ragdoll_normalize(real_vector3d *v)
{
	real length = ragdoll_length(v);

	if (length > 1e-12f)
	{
		v->i /= length;
		v->j /= length;
		v->k /= length;
	}
	return length;
}

static void ragdoll_move(real_point3d *point, real_vector3d const *v, real scale)
{
	point->x += v->i * scale;
	point->y += v->j * scale;
	point->z += v->k * scale;
}

/* (neither infinite nor not a number: x - x is 0 only then) */
static boolean ragdoll_finite(real_point3d const *p)
{
	volatile real x = p->x, y = p->y, z = p->z;

	return x - x == 0.f && y - y == 0.f && z - z == 0.f;
}

/* ---------- rotations */

static void ragdoll_rotation_identity(
	struct ragdoll_rotation *r)
{
	memset(r, 0, sizeof(*r));
	r->axes[0].i = r->axes[1].j = r->axes[2].k = 1.f;
}

static void ragdoll_rotate(struct ragdoll_rotation const *r, real_vector3d const *v, real_vector3d *result)
{
	real_vector3d c;

	c.i = r->axes[0].i * v->i + r->axes[1].i * v->j + r->axes[2].i * v->k;
	c.j = r->axes[0].j * v->i + r->axes[1].j * v->j + r->axes[2].j * v->k;
	c.k = r->axes[0].k * v->i + r->axes[1].k * v->j + r->axes[2].k * v->k;
	*result = c;
}

/* a then b (b applied after a) */
static void ragdoll_rotation_multiply(
	struct ragdoll_rotation const *b,
	struct ragdoll_rotation const *a,
	struct ragdoll_rotation *result)
{
	struct ragdoll_rotation c;
	short axis;

	for (axis = 0; axis < 3; axis++)
		ragdoll_rotate(b, &a->axes[axis], &c.axes[axis]);
	*result = c;
}

/* the shortest turn taking unit vector from to unit vector to */
static void ragdoll_rotation_between(
	real_vector3d const *from,
	real_vector3d const *to,
	struct ragdoll_rotation *r)
{
	real c = ragdoll_dot(from, to);
	real_vector3d k;
	short axis;

	if (c < -0.9999f)
	{
		/* (half a turn about any axis square to from) */
		real_vector3d other = { 0.f, 0.f, 0.f };

		if (fabsf(from->i) < 0.9f)
			other.i = 1.f;
		else
			other.j = 1.f;
		ragdoll_cross(from, &other, &k);
		ragdoll_normalize(&k);
		for (axis = 0; axis < 3; axis++)
		{
			real_vector3d e = { 0.f, 0.f, 0.f };

			e.n[axis] = 1.f;
			/* (2 k k^T - I) e */
			r->axes[axis].i = 2.f * k.i * k.n[axis] - e.i;
			r->axes[axis].j = 2.f * k.j * k.n[axis] - e.j;
			r->axes[axis].k = 2.f * k.k * k.n[axis] - e.k;
		}
		return;
	}
	ragdoll_cross(from, to, &k);
	for (axis = 0; axis < 3; axis++)
	{
		real_vector3d e = { 0.f, 0.f, 0.f };
		real_vector3d k_cross_e;
		real scale = k.n[axis] / (1.f + c);

		e.n[axis] = 1.f;
		ragdoll_cross(&k, &e, &k_cross_e);
		/* c e + k x e + k (k . e) / (1 + c) */
		r->axes[axis].i = c * e.i + k_cross_e.i + k.i * scale;
		r->axes[axis].j = c * e.j + k_cross_e.j + k.j * scale;
		r->axes[axis].k = c * e.k + k_cross_e.k + k.k * scale;
	}
}

static void ragdoll_rotation_from_quaternion(
	real const q[4],
	struct ragdoll_rotation *r)
{
	real w = q[0], x = q[1], y = q[2], z = q[3];

	r->axes[0].i = 1.f - 2.f * (y * y + z * z);
	r->axes[0].j = 2.f * (x * y + w * z);
	r->axes[0].k = 2.f * (x * z - w * y);
	r->axes[1].i = 2.f * (x * y - w * z);
	r->axes[1].j = 1.f - 2.f * (x * x + z * z);
	r->axes[1].k = 2.f * (y * z + w * x);
	r->axes[2].i = 2.f * (x * z + w * y);
	r->axes[2].j = 2.f * (y * z - w * x);
	r->axes[2].k = 1.f - 2.f * (x * x + y * y);
}

/* the rotational part of a (its columns: the axes' images), from q on,
into q (Mueller, Bender, Chentanez, Macklin 2016) */
static void ragdoll_extract_rotation(
	real_vector3d const a[3],
	real q[4],
	short iterations)
{
	short iteration;

	for (iteration = 0; iteration < iterations; iteration++)
	{
		struct ragdoll_rotation r;
		real_vector3d omega = { 0.f, 0.f, 0.f };
		real denominator = 0.f;
		real angle;
		short axis;

		ragdoll_rotation_from_quaternion(q, &r);
		for (axis = 0; axis < 3; axis++)
		{
			real_vector3d c;

			ragdoll_cross(&r.axes[axis], &a[axis], &c);
			omega.i += c.i;
			omega.j += c.j;
			omega.k += c.k;
			denominator += ragdoll_dot(&r.axes[axis], &a[axis]);
		}
		denominator = fabsf(denominator) + 1e-9f;
		omega.i /= denominator;
		omega.j /= denominator;
		omega.k /= denominator;
		angle = ragdoll_length(&omega);
		if (angle < 1e-6f)
			break;
		{
			real half = 0.5f * angle;
			real s = sinf(half) / angle;
			real dq[4] = { cosf(half), omega.i * s, omega.j * s, omega.k * s };
			real n[4];
			real length;

			/* q = dq q */
			n[0] = dq[0] * q[0] - dq[1] * q[1] - dq[2] * q[2] - dq[3] * q[3];
			n[1] = dq[0] * q[1] + dq[1] * q[0] + dq[2] * q[3] - dq[3] * q[2];
			n[2] = dq[0] * q[2] - dq[1] * q[3] + dq[2] * q[0] + dq[3] * q[1];
			n[3] = dq[0] * q[3] + dq[1] * q[2] - dq[2] * q[1] + dq[3] * q[0];
			length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2] + n[3] * n[3]);
			if (!(length > 1e-9f))
				break;
			q[0] = n[0] / length;
			q[1] = n[1] / length;
			q[2] = n[2] / length;
			q[3] = n[3] / length;
		}
	}
}

/* ---------- the rig */

/* whether a node's name has part in it, whatever its case (the game's
characters name theirs "bip01 l thigh", "Bip01 Pelvis") */
static boolean ragdoll_name_has(
	char const *name,
	char const *part)
{
	char lower[TAG_STRING_LENGTH + 1];
	short index;

	for (index = 0; index < TAG_STRING_LENGTH && name[index]; index++)
		lower[index] = (char)(name[index] >= 'A' && name[index] <= 'Z' ? name[index] - 'A' + 'a' : name[index]);
	lower[index] = 0;
	return strstr(lower, part) != NULL;
}

/* a node no particle stands for: carried by its parent */
static boolean ragdoll_node_excluded(
	char const *name)
{
	static char const *const parts[] =
	{
		"finger", "thumb", "gun", "frame", "eye", "jaw", "mouth", "lid", "brow", "tongue", "toe", "nub",
		"dummy", "ponytail", "antenna", "mandible",
	};
	short index;

	for (index = 0; index < (short)NUMBEROF(parts); index++)
	{
		if (ragdoll_name_has(name, parts[index]))
			return TRUE;
	}
	return FALSE;
}

/* a joint of the body, a particle wherever it is */
static boolean ragdoll_node_major(
	char const *name)
{
	static char const *const parts[] =
	{
		"pelvis", "spine", "neck", "head", "clavicle", "upperarm", "forearm", "hand", "thigh", "calf", "horselink",
		"foot",
	};
	short index;

	for (index = 0; index < (short)NUMBEROF(parts); index++)
	{
		if (ragdoll_name_has(name, parts[index]))
			return TRUE;
	}
	return FALSE;
}

/* the half-angle of the cone the bone below a joint stays in (the joint's
node), and whether it is a hinge (the mod's limits, its graph's range) */
/* Halo 2's own joint limits, by node name (ragdolls_props.c reads them
from the characters' physics models: their limited hinges' ranges and
their ragdoll constraints' cones), degrees */
enum { RAGDOLL_H2_LIMITS = 48 };
static struct
{
	short count;
	struct { char name[32]; real degrees; } entries[RAGDOLL_H2_LIMITS];
} ragdoll_h2_limits;

void ragdolls_h2_limits_clear(
	void)
{
	ragdoll_h2_limits.count = 0;
}

void ragdolls_h2_limit_set(
	char const *node_name,
	real degrees)
{
	short index;

	for (index = 0; index < ragdoll_h2_limits.count; index++)
	{
		if (!strcmp(ragdoll_h2_limits.entries[index].name, node_name))
		{
			/* (two characters' alike: the wider) */
			ragdoll_h2_limits.entries[index].degrees = MAX(ragdoll_h2_limits.entries[index].degrees, degrees);
			return;
		}
	}
	if (ragdoll_h2_limits.count < RAGDOLL_H2_LIMITS)
	{
		snprintf(ragdoll_h2_limits.entries[ragdoll_h2_limits.count].name,
			sizeof(ragdoll_h2_limits.entries[0].name), "%s", node_name);
		ragdoll_h2_limits.entries[ragdoll_h2_limits.count++].degrees = degrees;
	}
}

/* (HALO_RAGDOLLS_CLASSIC=1: the ragdolls as before Halo 2's limits, the
self-collision and the ground's damping - a comparison) */
static boolean ragdolls_classic(
	void)
{
	static int classic = -1;

	if (classic < 0)
		classic = getenv("HALO_RAGDOLLS_CLASSIC") && atoi(getenv("HALO_RAGDOLLS_CLASSIC")) ? 1 : 0;
	return classic != 0;
}

static boolean ragdoll_h2_limit(
	char const *name,
	real *radians)
{
	short index;

	if (ragdolls_classic())
		return FALSE;
	for (index = 0; index < ragdoll_h2_limits.count; index++)
	{
		if (!strcmp(ragdoll_h2_limits.entries[index].name, name))
		{
			*radians = RAGDOLL_DEGREES(PIN(ragdoll_h2_limits.entries[index].degrees, 6.f, 150.f));
			return TRUE;
		}
	}
	return FALSE;
}

static real ragdoll_joint_cone(
	char const *name,
	struct ragdoll_graph_node const *graph_node)
{
	real cone;

	/* (a Halo 2 character: Halo 2's own limit for the joint above this node
	- a knee 80 degrees, an elbow 70, a hip 30, a shoulder 60, the neck 35) */
	if (ragdoll_h2_limit(name, &cone))
		return cone;

	/* (the hinges: the mod's knee, Elite's lower leg and elbow, bent
	either way here: a distance does not know which) */
	if (ragdoll_name_has(name, "calf") || ragdoll_name_has(name, "horselink"))
		return RAGDOLL_DEGREES(150.f);
	if (ragdoll_name_has(name, "forearm"))
		return RAGDOLL_DEGREES(145.f);
	if (graph_node && TEST_FLAG(graph_node->flags, _ragdoll_joint_no_movement_bit))
		return RAGDOLL_DEGREES(6.f);
	if (ragdoll_name_has(name, "thigh"))
		cone = RAGDOLL_DEGREES(45.f);
	else if (ragdoll_name_has(name, "upperarm"))
		cone = RAGDOLL_DEGREES(90.f);
	else if (ragdoll_name_has(name, "clavicle"))
		cone = RAGDOLL_DEGREES(15.f);
	else if (ragdoll_name_has(name, "spine") || ragdoll_name_has(name, "pelvis"))
		cone = RAGDOLL_DEGREES(12.f);
	else if (ragdoll_name_has(name, "neck") || ragdoll_name_has(name, "head"))
		cone = RAGDOLL_DEGREES(35.f);
	else if (ragdoll_name_has(name, "hand"))
		cone = RAGDOLL_DEGREES(50.f);
	else if (ragdoll_name_has(name, "foot"))
		cone = RAGDOLL_DEGREES(35.f);
	else if (graph_node && graph_node->range > 0.f && graph_node->range < 6.3f)
		cone = 0.5f * graph_node->range;
	else
		cone = RAGDOLL_DEGREES(30.f);
	if (cone < RAGDOLL_DEGREES(6.f))
		cone = RAGDOLL_DEGREES(6.f);
	if (cone > RAGDOLL_DEGREES(90.f))
		cone = RAGDOLL_DEGREES(90.f);
	return cone;
}

static struct ragdoll_graph_node const *ragdoll_graph_node_get(
	struct animation_graph const *graph,
	short node_index)
{
	if (!graph || !VALID_INDEX(node_index, graph->nodes.count))
		return NULL;
	return TAG_BLOCK_GET_ELEMENT(&graph->nodes, node_index, struct ragdoll_graph_node);
}

static boolean ragdoll_in_cluster_together(
	struct ragdoll const *ragdoll,
	short a,
	short b)
{
	short cluster_index;

	for (cluster_index = 0; cluster_index < ragdoll->cluster_count; cluster_index++)
	{
		struct ragdoll_cluster const *cluster = &ragdoll->clusters[cluster_index];
		boolean has_a = FALSE, has_b = FALSE;
		short member;

		for (member = 0; member < cluster->count; member++)
		{
			has_a |= cluster->members[member] == a;
			has_b |= cluster->members[member] == b;
		}
		if (has_a && has_b)
			return TRUE;
	}
	return FALSE;
}

static boolean ragdoll_constraint_add(
	struct ragdoll *ragdoll,
	short a,
	short b,
	real minimum,
	real maximum)
{
	struct ragdoll_constraint *constraint;

	if (ragdoll->constraint_count >= RAGDOLL_MAXIMUM_CONSTRAINTS || a == b)
		return FALSE;
	constraint = &ragdoll->constraints[ragdoll->constraint_count++];
	constraint->a = (unsigned char)a;
	constraint->b = (unsigned char)b;
	constraint->minimum = minimum;
	constraint->maximum = maximum;
	constraint->cone = 0.f;
	return TRUE;
}

/* the joint at particle j: the bone from j to its child c kept within the
cone of half-angle cone about its default direction, measured from the
particles h of the rigid part above it (each distance c-h kept within
what the cone allows, its default angles from the default pose, its
lengths from the pose at the death; widened to take that pose) */
static void ragdoll_joint_add(
	struct ragdoll *ragdoll,
	short j,
	short c,
	short const *shell,
	short shell_count,
	real cone)
{
	struct ragdoll_particle const *joint = &ragdoll->particles[j];
	struct ragdoll_particle const *child = &ragdoll->particles[c];
	real_vector3d axis;
	real length = ragdoll_distance(&joint->position, &child->position);
	short index;

	ragdoll_between(&ragdoll_bind[joint->node_index].position, &ragdoll_bind[child->node_index].position, &axis);
	if (ragdoll_normalize(&axis) < 1e-4f || length < 1e-4f)
		return;
	for (index = 0; index < shell_count; index++)
	{
		struct ragdoll_particle const *h = &ragdoll->particles[shell[index]];
		real_vector3d w;
		real w_length, beta, low, high, minimum, maximum, now;

		ragdoll_between(&ragdoll_bind[joint->node_index].position, &ragdoll_bind[h->node_index].position, &w);
		if (ragdoll_normalize(&w) < 1e-4f)
			continue;
		w_length = ragdoll_distance(&joint->position, &h->position);
		if (w_length < 0.005f)
			continue;
		beta = acosf(PIN(ragdoll_dot(&w, &axis), -1.f, 1.f));
		low = MAX(0.f, beta - cone);
		high = MIN(3.14159265f, beta + cone);
		minimum = sqrtf(MAX(0.f, w_length * w_length + length * length - 2.f * w_length * length * cosf(low)));
		maximum = sqrtf(MAX(0.f, w_length * w_length + length * length - 2.f * w_length * length * cosf(high)));
		now = ragdoll_distance(&child->position, &h->position);
		if (now < minimum)
			minimum = now * 0.98f;
		if (now > maximum)
			maximum = now * 1.02f;
		if (ragdoll_constraint_add(ragdoll, shell[index], c, minimum, maximum))
		{
			struct ragdoll_constraint *constraint = &ragdoll->constraints[ragdoll->constraint_count - 1];

			constraint->cone = cone;
			constraint->beta = beta;
			constraint->above_length = w_length;
			constraint->bone_length = length;
			constraint->built_minimum = minimum;
			constraint->built_maximum = maximum;
		}
	}
}

/* the particles a node's subtree starts from: its parent particle's
other children (the rigid part above a joint), its parent */
static short ragdoll_shell_find(
	struct ragdoll const *ragdoll,
	short j,
	short *shell,
	real const *cones)
{
	short p = ragdoll->particles[j].parent;
	short count = 0;
	short index;

	if (p == NONE)
		return 0;
	shell[count++] = p;
	for (index = 0; index < ragdoll->particle_count && count < RAGDOLL_MAXIMUM_SHELL; index++)
	{
		if (index != j && ragdoll->particles[index].parent == p)
			shell[count++] = index;
	}
	/* (a bone below a joint that hardly moves - the clavicle - is measured
	from the part above that too: the shoulder from the chest) */
	if (count < 3 && cones[p] <= RAGDOLL_DEGREES(25.f) && ragdoll->particles[p].parent != NONE)
	{
		short g = ragdoll->particles[p].parent;

		shell[count++] = g;
		for (index = 0; index < ragdoll->particle_count && count < RAGDOLL_MAXIMUM_SHELL; index++)
		{
			if (index != p && ragdoll->particles[index].parent == g)
				shell[count++] = index;
		}
	}
	return count;
}

static void ragdoll_log_rig(
	struct ragdoll const *ragdoll,
	struct model const *model,
	real const *cones)
{
	char line[1024];
	int length = 0;
	short index;

	for (index = 0; index < ragdoll->particle_count && length < (int)sizeof(line) - 64; index++)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[index];
		struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, particle->node_index, struct model_node);

		length += snprintf(line + length, sizeof(line) - length, "%s%s(%d<%d %.0f r%.3f)", index ? ", " : "",
			node->name, (int)index, (int)particle->parent, (double)(cones[index] * 57.29578f),
			(double)particle->radius);
	}
	platform_log("ragdolls: rig of %s: %d nodes, %d particles, %d constraints, %d clusters: %s",
		ragdoll_object_name(ragdoll->object_index), (int)ragdoll->node_count, (int)ragdoll->particle_count,
		(int)ragdoll->constraint_count, (int)ragdoll->cluster_count, line);
}

/* the rig of a dead body, from its model's nodes and its pose now (FALSE:
no body a ragdoll can be made of) */
/* (the Jolt ragdolls, later in the file) */
static boolean ragdoll_jolt_start(struct ragdoll *ragdoll, struct object_datum *object);
static struct h2_jolt_ragdoll_rig const *ragdoll_rig_for(struct object_datum const *object);
static boolean ragdoll_head_shot(long object_index, unsigned long within);
static boolean ragdoll_client_head_shot(struct object_datum const *object, real_vector3d *direction);
static boolean ragdoll_rig_ready(long object_index, struct object_datum *object);
static void ragdoll_rig_particles(struct ragdoll *ragdoll, struct h2_jolt_ragdoll_rig const *rig, struct object_datum *object);
static void ragdoll_jolt_release(struct ragdoll *ragdoll);
static boolean ragdoll_jolt_step(struct ragdoll *ragdoll, struct object_datum *object, short *reason);
static void ragdoll_jolt_kick(struct ragdoll *ragdoll, real_point3d const *before);

static boolean ragdoll_build(
	struct ragdoll *ragdoll,
	long object_index,
	struct object_datum *object)
{
	struct object_definition *definition = object_definition_get(object->definition_index);
	struct model const *model;
	struct animation_graph const *graph = NULL;
	real_matrix4x3 const *live;
	short node_count;
	short depth[RAGDOLL_MAXIMUM_NODES];
	short particle_of_ancestor[RAGDOLL_MAXIMUM_NODES];
	real cones[RAGDOLL_MAXIMUM_PARTICLES];
	real limp_radius = RAGDOLL_DEFAULT_RADIUS;
	short index, count, level;

	if (!definition || definition->object.model.index == NONE)
		return FALSE;
	/* (a body the game itself lays limp on the ground, its biped's own
	flag: the soldiers, Covenant, crewmen, Flood combat forms and the
	Master Chief; not the cinematics' characters, Cortana, the Monitor,
	sentinels, infection forms or the scripts' wounded) */
	if (object->object.type != _object_type_biped ||
		!TEST_FLAG(biped_definition_get(object->definition_index)->biped.flags, _biped_uses_limp_body_physics_bit))
	{
		return FALSE;
	}
	model = model_definition_get(definition->object.model.index);
	node_count = (short)(object->object.node_matrices.size / (short)sizeof(real_matrix4x3));
	if (!model || node_count < RAGDOLL_MINIMUM_PARTICLES || node_count > RAGDOLL_MAXIMUM_NODES ||
		model->nodes.count < node_count)
	{
		return FALSE;
	}
	if (definition->object.animation_graph.index != NONE)
	{
		graph = animation_graph_definition_get(definition->object.animation_graph.index);
		if (graph && graph->nodes.count < node_count)
			graph = NULL;
		if (graph && graph->limp_body_node_collision_radius > 0.f &&
			graph->limp_body_node_collision_radius <= RAGDOLL_MAXIMUM_RADIUS)
		{
			limp_radius = graph->limp_body_node_collision_radius;
		}
	}
	/* (perf/h2-render-nodes) its matrices whole: the render-only ones its
	last compute left to the render, made now (h2_render_nodes.c) */
	h2_render_nodes_complete(object_index);
	live = (real_matrix4x3 const *)object_header_block_get(object_index, &object->object.node_matrices);
	model_get_node_matrices(model, ragdoll_bind, NULL, NULL, NULL);

	memset(ragdoll, 0, sizeof(*ragdoll));
	ragdoll->object_index = object_index;
	ragdoll->node_count = node_count;
	ragdoll->jolt = NONE;

	/* (the nodes by depth: parents before children) */
	for (index = 0; index < node_count; index++)
	{
		struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, index, struct model_node);
		short parent = node->parent_node_index;
		short guard = 0;
		short at = index;

		ragdoll->node_parent[index] = VALID_INDEX(parent, node_count) && parent != index ? parent : NONE;
		if (index == 0)
			ragdoll->node_parent[index] = NONE;
		depth[index] = 0;
		while (at != 0 && guard++ < RAGDOLL_MAXIMUM_NODES)
		{
			short up = TAG_BLOCK_GET_ELEMENT(&model->nodes, at, struct model_node)->parent_node_index;

			if (!VALID_INDEX(up, node_count) || up == at)
				break;
			at = up;
			depth[index]++;
		}
		if (index != 0 && ragdoll->node_parent[index] == NONE)
			return FALSE;
	}
	count = 0;
	for (level = 0; level < RAGDOLL_MAXIMUM_NODES && count < node_count; level++)
	{
		for (index = 0; index < node_count; index++)
		{
			if (depth[index] == level)
				ragdoll->node_order[count++] = index;
		}
	}
	if (count != node_count)
		return FALSE;
	/* (a map's nodes whose parents run in a ring: no body) */
	for (count = 0; count < node_count; count++)
	{
		short parent = ragdoll->node_parent[ragdoll->node_order[count]];

		if (parent != NONE && depth[parent] != depth[ragdoll->node_order[count]] - 1)
			return FALSE;
	}

	/* (the particles: the nodes far enough from their particle ancestor) */
	for (count = 0; count < node_count; count++)
	{
		short node_index = ragdoll->node_order[count];
		struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, node_index, struct model_node);
		short parent = ragdoll->node_parent[node_index];
		short ancestor = parent == NONE ? NONE : (ragdoll->node_particle[parent] >= 0 ?
			ragdoll->node_particle[parent] : particle_of_ancestor[parent]);
		boolean wanted;

		particle_of_ancestor[node_index] = ancestor;
		ragdoll->node_particle[node_index] = -1;
		if (!ragdoll_finite(&live[node_index].position))
			return FALSE;
		if (parent == NONE)
			wanted = TRUE;
		else
		{
			/* (a joint of the body by its name - a grunt's hip is where its
			pelvis is -, any other node far enough from the one above) */
			wanted = ancestor != NONE && !ragdoll_node_excluded(node->name) &&
				(ragdoll_node_major(node->name) || ragdoll_distance(&live[node_index].position,
					&ragdoll->particles[ancestor].position) >= RAGDOLL_MINIMUM_BONE);
		}
		if (wanted && ragdoll->particle_count < RAGDOLL_MAXIMUM_PARTICLES)
		{
			short p = ragdoll->particle_count++;
			struct ragdoll_particle *particle = &ragdoll->particles[p];

			particle->node_index = node_index;
			particle->parent = ancestor;
			particle->child = NONE;
			particle->cluster = NONE;
			particle->position = live[node_index].position;
			particle->inverse_mass = 1.f;
			particle->radius = limp_radius;
			ragdoll->node_particle[node_index] = (signed char)p;
			cones[p] = ragdoll_joint_cone(node->name, ragdoll_graph_node_get(graph, node_index));
			if (ancestor != NONE)
			{
				struct ragdoll_particle *above = &ragdoll->particles[ancestor];

				above->child = above->child_count++ == 0 ? p : NONE;
			}
			if (ragdoll_name_has(node->name, "head"))
				particle->radius = limp_radius * 1.5f;
		}
	}
	if (ragdoll->particle_count < RAGDOLL_MINIMUM_PARTICLES)
		return FALSE;
	memcpy(ragdoll->cones, cones, sizeof(ragdoll->cones));

	/* (the rigid parts: a particle with two or more particle children, its
	children and its parent; heavier, and fatter) */
	for (index = 0; index < ragdoll->particle_count && ragdoll->cluster_count < RAGDOLL_MAXIMUM_CLUSTERS; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];
		struct ragdoll_cluster *cluster;
		real_point3d centroid = { 0.f, 0.f, 0.f };
		short member;

		if (particle->child_count < 2)
			continue;
		cluster = &ragdoll->clusters[ragdoll->cluster_count];
		cluster->count = 0;
		cluster->centre = index;
		cluster->members[cluster->count++] = (unsigned char)index;
		if (particle->parent != NONE)
			cluster->members[cluster->count++] = (unsigned char)particle->parent;
		for (member = 0; member < ragdoll->particle_count && cluster->count < RAGDOLL_CLUSTER_MEMBERS; member++)
		{
			if (ragdoll->particles[member].parent == index)
				cluster->members[cluster->count++] = (unsigned char)member;
		}
		for (member = 0; member < cluster->count; member++)
		{
			struct ragdoll_particle *m = &ragdoll->particles[cluster->members[member]];

			m->inverse_mass = 0.5f;
			if (m->radius < limp_radius * 1.5f)
				m->radius = limp_radius * 1.5f;
			centroid.x += m->position.x;
			centroid.y += m->position.y;
			centroid.z += m->position.z;
		}
		centroid.x /= cluster->count;
		centroid.y /= cluster->count;
		centroid.z /= cluster->count;
		for (member = 0; member < cluster->count; member++)
			ragdoll_between(&centroid, &ragdoll->particles[cluster->members[member]].position, &cluster->rest[member]);
		cluster->quaternion[0] = 1.f;
		particle->cluster = ragdoll->cluster_count++;
	}

	/* (the particles that meet the world with a vector each tick: all but
	those of a rigid part within two and a half radii of its centre - the
	hips by the pelvis, the clavicles and neck by the chest -, which its
	sphere stands for: those only once a point test finds them in solid
	structure) */
	for (index = 0; index < ragdoll->particle_count; index++)
		ragdoll->particles[index].collides = TRUE;
	for (index = 0; index < ragdoll->cluster_count; index++)
	{
		struct ragdoll_cluster const *cluster = &ragdoll->clusters[index];
		struct ragdoll_particle const *centre = &ragdoll->particles[cluster->centre];
		short member;

		for (member = 0; member < cluster->count; member++)
		{
			struct ragdoll_particle *particle = &ragdoll->particles[cluster->members[member]];

			if (cluster->members[member] != cluster->centre && particle->child_count > 0 &&
				ragdoll_distance(&particle->position, &centre->position) < 2.5f * centre->radius)
			{
				particle->collides = FALSE;
			}
		}
	}

	/* (the bones: each particle at its distance from its parent, unless a
	rigid part holds both) */
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];
		real length;

		if (particle->parent == NONE || ragdoll_in_cluster_together(ragdoll, index, particle->parent))
			continue;
		length = ragdoll_distance(&particle->position, &ragdoll->particles[particle->parent].position);
		ragdoll_constraint_add(ragdoll, particle->parent, index, length, length);
	}

	/* (the joints: the bone from each particle j to its child c, kept in
	its cone, unless a rigid part holds both) */
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		short c;

		for (c = 0; c < ragdoll->particle_count; c++)
		{
			short shell[RAGDOLL_MAXIMUM_SHELL];
			short shell_count;

			if (ragdoll->particles[c].parent != index || ragdoll_in_cluster_together(ragdoll, index, c))
				continue;
			shell_count = ragdoll_shell_find(ragdoll, index, shell, cones);
			ragdoll_joint_add(ragdoll, index, c, shell, shell_count, cones[index]);
		}
	}

	/* (the hinges: a knee, a horselink, an elbow - a bone with a bone
	above and one below - bends about its node's up axis, as every
	character's dying pose has it: a knee or an elbow its child toward
	-up's side, an Elite's or Jackal's horselink toward +up's; another
	hinge of the animation graph's the way it was bent at the death, if it
	was bent 10 degrees) */
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *joint = &ragdoll->particles[index];
		struct model_node const *node = TAG_BLOCK_GET_ELEMENT(&model->nodes, joint->node_index, struct model_node);
		struct ragdoll_graph_node const *graph_node = ragdoll_graph_node_get(graph, joint->node_index);
		real_vector3d above, below, bend;
		real sign = 0.f;
		short up;

		if (joint->parent == NONE || joint->child == NONE ||
			ragdoll_in_cluster_together(ragdoll, index, joint->child) ||
			ragdoll_in_cluster_together(ragdoll, index, joint->parent))
		{
			continue;
		}
		ragdoll_between(&ragdoll->particles[joint->parent].position, &joint->position, &above);
		ragdoll_between(&joint->position, &ragdoll->particles[joint->child].position, &below);
		if (ragdoll_normalize(&above) < 1e-4f || ragdoll_normalize(&below) < 1e-4f)
			continue;
		ragdoll_cross(&above, &below, &bend);
		if (ragdoll_name_has(node->name, "horselink"))
			sign = 1.f;
		else if (ragdoll_name_has(node->name, "calf") || ragdoll_name_has(node->name, "forearm"))
			sign = -1.f;
		else if (graph_node && TEST_FLAG(graph_node->flags, _ragdoll_joint_hinge_bit) &&
			ragdoll_length(&bend) > RAGDOLL_HINGE_SLACK)
		{
			sign = ragdoll_dot(&bend, &live[joint->node_index].up) > 0.f ? 1.f : -1.f;
		}
		if (sign == 0.f)
			continue;
		joint->hinge = TRUE;
		joint->hinge_axis.i = live[joint->node_index].up.i * sign;
		joint->hinge_axis.j = live[joint->node_index].up.j * sign;
		joint->hinge_axis.k = live[joint->node_index].up.k * sign;
		if (ragdoll_normalize(&joint->hinge_axis) < 1e-4f)
		{
			joint->hinge = FALSE;
			continue;
		}
		ragdoll->hinge_count++;
		/* (its parent's turn carries the axis: that particle's and its
		ancestors' up to a rigid part's centre are found as it steps) */
		for (up = joint->parent; up != NONE; up = ragdoll->particles[up].parent)
		{
			ragdoll->particles[up].turned = TRUE;
			if (ragdoll->particles[up].cluster != NONE)
				break;
		}
	}

	/* (each node's matrix at the death: a particle's in the world, any
	other's in its parent's) */
	for (index = 0; index < node_count; index++)
	{
		short parent = ragdoll->node_parent[index];

		if (ragdoll->node_particle[index] >= 0 || parent == NONE)
			ragdoll->local[index] = live[index];
		else
		{
			real_matrix4x3 inverse;

			matrix4x3_inverse(&live[parent], &inverse);
			matrix4x3_multiply(&inverse, &live[index], &ragdoll->local[index]);
		}
		ragdoll->pose[index] = live[index];
	}
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];

		ragdoll_rotation_identity(&particle->delta);
		if (particle->child != NONE)
		{
			ragdoll_between(&particle->position, &ragdoll->particles[particle->child].position,
				&particle->handoff_direction);
			ragdoll_normalize(&particle->handoff_direction);
		}
		particle->previous = particle->position;
		particle->start = particle->position;
		particle->animated = particle->position;
	}
	/* (self-collision: the torso's capsule and the limbs kept out of it) */
	ragdoll->torso_low = ragdoll->torso_high = NONE;
	ragdoll->limb_count = 0;
	ragdoll->torso_radius = 0.f;
	{
		short left_thigh = NONE, right_thigh = NONE;

		for (index = 0; index < ragdoll->particle_count; index++)
		{
			char const *name = TAG_BLOCK_GET_ELEMENT(&model->nodes, ragdoll->particles[index].node_index,
				struct model_node)->name;
			boolean left = ragdoll_name_has(name, "l_") || ragdoll_name_has(name, " l ");

			if (ragdoll_name_has(name, "pelvis"))
				ragdoll->torso_low = index;
			else if (ragdoll_name_has(name, "neck") || (ragdoll->torso_high == NONE && ragdoll_name_has(name, "spine1")))
				ragdoll->torso_high = index;
			else if (ragdoll_name_has(name, "thigh"))
			{
				if (left)
					left_thigh = index;
				else
					right_thigh = index;
			}
			else if ((ragdoll_name_has(name, "calf") || ragdoll_name_has(name, "foot") || ragdoll_name_has(name, "forearm") ||
					ragdoll_name_has(name, "hand") || ragdoll_name_has(name, "horselink")) &&
				ragdoll->limb_count < (short)NUMBEROF(ragdoll->limbs))
			{
				ragdoll->limb_side[ragdoll->limb_count] = (signed char)(ragdoll_name_has(name, "calf") ||
					ragdoll_name_has(name, "foot") || ragdoll_name_has(name, "horselink") ? (left ? 1 : 2) : 0);
				ragdoll->limbs[ragdoll->limb_count++] = (signed char)index;
			}
		}
		if (ragdoll->torso_low != NONE && ragdoll->torso_high != NONE && left_thigh != NONE && right_thigh != NONE)
		{
			ragdoll->torso_radius = PIN(0.45f * ragdoll_distance(&ragdoll->particles[left_thigh].position,
				&ragdoll->particles[right_thigh].position), 0.04f, 0.12f);
		}
		else
			ragdoll->torso_low = ragdoll->torso_high = NONE;
	}
	if (ragdolls_log_level() >= 2)
		ragdoll_log_rig(ragdoll, model, cones);
	return TRUE;
}

/* the limbs kept out of the torso's capsule, and the legs out of each
other: a knee or a hand that went into the body is put back on its
surface (the torso giving a fifth of the way) */
static void ragdoll_solve_self(
	struct ragdoll *ragdoll)
{
	short index, other;

	if (ragdoll->torso_low == NONE || ragdolls_classic())
		return;
	for (index = 0; index < ragdoll->limb_count; index++)
	{
		struct ragdoll_particle *limb = &ragdoll->particles[ragdoll->limbs[index]];
		struct ragdoll_particle *low = &ragdoll->particles[ragdoll->torso_low];
		struct ragdoll_particle *high = &ragdoll->particles[ragdoll->torso_high];
		real_vector3d axis, to, out;
		real length, along, distance, reach, depth;
		real_point3d nearest;

		ragdoll_between(&low->position, &high->position, &axis);
		length = ragdoll_normalize(&axis);
		ragdoll_between(&low->position, &limb->position, &to);
		along = PIN(ragdoll_dot(&to, &axis), 0.f, length);
		nearest = low->position;
		ragdoll_move(&nearest, &axis, along);
		ragdoll_between(&nearest, &limb->position, &out);
		distance = ragdoll_normalize(&out);
		reach = ragdoll->torso_radius + limb->radius;
		if (distance >= reach || distance < 1e-5f)
			continue;
		depth = reach - distance;
		ragdoll_move(&limb->position, &out, 0.8f * depth);
		ragdoll_move(&low->position, &out, -0.2f * depth * (1.f - along / MAX(length, 1e-4f)));
		ragdoll_move(&high->position, &out, -0.2f * depth * (along / MAX(length, 1e-4f)));
	}
	/* (a left leg's particle and a right leg's, no nearer than their radii) */
	for (index = 0; index < ragdoll->limb_count; index++)
	{
		if (ragdoll->limb_side[index] != 1)
			continue;
		for (other = 0; other < ragdoll->limb_count; other++)
		{
			struct ragdoll_particle *a = &ragdoll->particles[ragdoll->limbs[index]];
			struct ragdoll_particle *b = &ragdoll->particles[ragdoll->limbs[other]];
			real_vector3d apart;
			real distance, reach;

			if (ragdoll->limb_side[other] != 2)
				continue;
			ragdoll_between(&b->position, &a->position, &apart);
			distance = ragdoll_normalize(&apart);
			reach = 1.5f * (a->radius + b->radius);
			if (distance >= reach || distance < 1e-5f)
				continue;
			ragdoll_move(&a->position, &apart, 0.5f * (reach - distance));
			ragdoll_move(&b->position, &apart, -0.5f * (reach - distance));
		}
	}
}

/* ---------- impulses */

static struct ragdoll_damage_note const *ragdoll_note_find(
	long object_index)
{
	struct ragdoll_damage_note const *found = NULL;
	short index;

	for (index = 0; index < RAGDOLL_DAMAGE_NOTES; index++)
	{
		struct ragdoll_damage_note const *note = &ragdoll_notes[index];

		if (note->object_index == object_index && ragdoll_ticks - note->tick <= RAGDOLL_NOTE_TICKS &&
			(!found || note->tick >= found->tick))
		{
			found = note;
		}
	}
	return found;
}

static void ragdoll_push(
	struct ragdoll_particle *particle,
	real_vector3d const *direction,
	real speed)
{
	/* (the step's motion is the tick's split in substeps) */
	real per_step = MIN(speed, RAGDOLL_MELEE_MAXIMUM) / RAGDOLL_SUBSTEPS;

	particle->previous.x -= direction->i * per_step;
	particle->previous.y -= direction->j * per_step;
	particle->previous.z -= direction->k * per_step;
}

/* a blow: an explosion throws each particle from its centre, the nearest
the most, a little upward; a melee blow the whole body along it; a shot the
particle nearest its line, and its neighbours half as much, and the shot
that kills (killing) the whole body back too */
static void ragdoll_apply_note(
	struct ragdoll *ragdoll,
	struct ragdoll_damage_note const *note,
	boolean killing)
{
	short index;

	if (note->explosion)
	{
		real_vector3d pushes[RAGDOLL_MAXIMUM_PARTICLES];
		real_vector3d mean = { 0.f, 0.f, 0.f };
		real nearest = REAL_MAX, farthest = 0.f;

		for (index = 0; index < ragdoll->particle_count; index++)
		{
			real distance = ragdoll_distance(&note->origin, &ragdoll->particles[index].position);

			nearest = MIN(nearest, distance);
			farthest = MAX(farthest, distance);
		}
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			struct ragdoll_particle *particle = &ragdoll->particles[index];
			real_vector3d *push = &pushes[index];
			real distance = ragdoll_distance(&note->origin, &particle->position);
			real near = farthest > nearest ? 1.f - (distance - nearest) / (farthest - nearest) : 1.f;
			real speed = MIN(note->speed, RAGDOLL_MAXIMUM_IMPULSE) * (0.3f + 0.7f * near);

			ragdoll_between(&note->origin, &particle->position, push);
			if (ragdoll_normalize(push) < 1e-5f)
				*push = note->direction;
			push->k += 0.25f;
			ragdoll_normalize(push);
			push->i *= speed;
			push->j *= speed;
			push->k *= speed;
			mean.i += push->i / ragdoll->particle_count;
			mean.j += push->j / ragdoll->particle_count;
			mean.k += push->k / ragdoll->particle_count;
		}
		/* (the blast spreads the limbs, the nearest the most: the whole body
		is thrown as the game threw it, which its motion already has) */
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			real_vector3d spread;
			real speed;

			spread.i = pushes[index].i - mean.i;
			spread.j = pushes[index].j - mean.j;
			spread.k = pushes[index].k - mean.k;
			speed = ragdoll_normalize(&spread);
			ragdoll_push(&ragdoll->particles[index], &spread, speed);
		}
	}
	else
	{
		short nearest = NONE;
		real nearest_distance = REAL_MAX;
		real speed = note->melee ? MAX(note->speed, RAGDOLL_MELEE_SPEED) :
			MIN(MAX(note->speed, RAGDOLL_SHOT_SPEED), RAGDOLL_MAXIMUM_IMPULSE);

		for (index = 0; index < ragdoll->particle_count; index++)
		{
			real_vector3d to;
			real along, distance_squared;

			ragdoll_between(&note->origin, &ragdoll->particles[index].position, &to);
			along = ragdoll_dot(&to, &note->direction);
			distance_squared = ragdoll_dot(&to, &to) - along * along;
			if (distance_squared < nearest_distance)
			{
				nearest_distance = distance_squared;
				nearest = index;
			}
		}
		if (nearest == NONE)
			return;
		if (note->melee)
		{
			/* (a melee blow: the whole body thrown along it, a little
			upward, the part nearest its line a quarter harder, so it turns
			as it goes) */
			real_vector3d throw_direction = note->direction;

			throw_direction.k += 0.3f;
			ragdoll_normalize(&throw_direction);
			for (index = 0; index < ragdoll->particle_count; index++)
				ragdoll_push(&ragdoll->particles[index], &throw_direction, speed * 0.85f);
			ragdoll_push(&ragdoll->particles[nearest], &throw_direction, speed * 0.25f);
			return;
		}
		ragdoll_push(&ragdoll->particles[nearest], &note->direction, speed);
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			if (ragdoll->particles[index].parent == nearest || ragdoll->particles[nearest].parent == index)
				ragdoll_push(&ragdoll->particles[index], &note->direction, speed * 0.5f);
		}
		if (killing)
		{
			real_vector3d back = note->direction;
			real knockback = PIN(note->speed * RAGDOLL_SHOT_KNOCKBACK_SCALE, RAGDOLL_SHOT_KNOCKBACK,
				RAGDOLL_LAUNCH_SPEED);

			back.k += 0.25f;
			ragdoll_normalize(&back);
			for (index = 0; index < ragdoll->particle_count; index++)
				ragdoll_push(&ragdoll->particles[index], &back, knockback);
		}
	}
}

/* ---------- slots */

static void ragdoll_release(
	short slot,
	short reason)
{
	struct ragdoll *ragdoll = &ragdolls[slot];
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(ragdoll->object_index);

	if (ragdoll->state == _ragdoll_free)
		return;
	if (ragdolls_log_level())
	{
		platform_log("ragdolls: %08lx (%s) let go: %s (%ld ticks, %s)", (unsigned long)ragdoll->object_index,
			reason == _ragdoll_released_map ? "-" : ragdoll_object_name(ragdoll->object_index),
			ragdoll_release_names[reason], ragdoll->age, ragdoll->state == _ragdoll_awake ? "awake" : "asleep");
	}
	if (VALID_INDEX(absolute_index, MAXIMUM_OBJECTS_PER_MAP) && ragdoll_slot_by_object[absolute_index] == slot + 1)
		ragdoll_slot_by_object[absolute_index] = 0;
	ragdoll_jolt_release(ragdoll);
	/* (its body drawn by its animation again: woken, if Halo 2's object
	sleep had it asleep on the ragdoll's pose) */
	if (reason != _ragdoll_released_map && object_try_and_get(ragdoll->object_index))
	{
		extern void h2_object_sleep_wake(long object_index);

		h2_object_sleep_wake(ragdoll->object_index);
	}
	ragdoll->state = _ragdoll_free;
	ragdoll->object_index = NONE;
	ragdoll_stats.released[reason]++;
}

static void ragdolls_release_all(
	short reason)
{
	short slot;

	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
		ragdoll_release(slot, reason);
	ragdoll_pending_count = 0;
	memset(ragdoll_slot_by_object, 0, sizeof(ragdoll_slot_by_object));
}

static void ragdoll_sleep(
	struct ragdoll *ragdoll,
	char const *why)
{
	ragdoll->state = _ragdoll_asleep;
	ragdoll_stats.slept++;
#ifdef HALO_JOLT
	if (ragdoll->jolt != NONE && ragdoll->jolt_generation == physics_jolt_generation())
		physics_jolt_ragdoll_set_active(ragdoll->jolt, FALSE);
#endif
	if (ragdolls_log_level())
	{
		platform_log("ragdolls: %08lx (%s) asleep: %s (%ld ticks) at %.3f %.3f %.3f", (unsigned long)ragdoll->object_index,
			ragdoll_object_name(ragdoll->object_index), why, ragdoll->age, (double)ragdoll->particles[0].position.x,
			(double)ragdoll->particles[0].position.y, (double)ragdoll->particles[0].position.z);
	}
}

static struct ragdoll *ragdoll_of_object(
	long object_index)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	short slot;

	if (object_index == NONE || !VALID_INDEX(absolute_index, MAXIMUM_OBJECTS_PER_MAP))
		return NULL;
	slot = ragdoll_slot_by_object[absolute_index];
	if (!slot)
		return NULL;
	if (ragdolls[slot - 1].object_index != object_index || ragdolls[slot - 1].state == _ragdoll_free ||
		ragdolls[slot - 1].map_generation != halo_map_generation)
	{
		return NULL;
	}
	return &ragdolls[slot - 1];
}

/* a slot for a new ragdoll: a free one, else the one asleep and not drawn
for longest (the oldest of them), else the oldest asleep, else the oldest */
static short ragdoll_slot_new(
	void)
{
	short slot, chosen = NONE;
	short pass;

	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
	{
		if (ragdolls[slot].state == _ragdoll_free)
			return slot;
	}
	for (pass = 0; pass < 3 && chosen == NONE; pass++)
	{
		for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
		{
			struct ragdoll *ragdoll = &ragdolls[slot];

			if (pass < 2 && ragdoll->state != _ragdoll_asleep)
				continue;
			if (pass == 0 && object_drawn_within(ragdoll->object_index, RAGDOLL_UNSEEN_FRAMES))
				continue;
			if (chosen == NONE || ragdoll->started < ragdolls[chosen].started)
				chosen = slot;
		}
	}
	if (chosen != NONE)
		ragdoll_release(chosen, _ragdoll_released_replaced);
	return chosen;
}

/* the particles of a new ragdoll that its pose left in solid structure
(an arm through a wall it died against) brought out the way their parent
stands: FALSE when its root is in solid */
static boolean ragdoll_start_outside(
	struct ragdoll *ragdoll)
{
	short index;

	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];
		struct collision_result collision;
		real_vector3d vector;

		ragdoll_stats.point_tests++;
		if (!collision_test_point(RAGDOLL_SOLID_FLAGS, &particle->position, NONE))
			continue;
		if (particle->parent == NONE)
			return FALSE;
		ragdoll_between(&ragdoll->particles[particle->parent].position, &particle->position, &vector);
		ragdoll_stats.rays++;
		if (collision_test_vector(RAGDOLL_COLLISION_FLAGS, &ragdoll->particles[particle->parent].position, &vector,
			ragdoll->object_index, &collision))
		{
			particle->position = collision.point;
			ragdoll_move(&particle->position, &collision.plane.n, particle->radius);
		}
		else
			particle->position = ragdoll->particles[particle->parent].position;
		ragdoll_stats.point_tests++;
		if (collision_test_point(RAGDOLL_SOLID_FLAGS, &particle->position, NONE))
			particle->position = ragdoll->particles[particle->parent].position;
		particle->previous = particle->position;
		particle->start = particle->position;
		ragdoll_stats.start_fixed++;
	}
	return TRUE;
}

/* the body is a local player's own unit (its dead camera follows where
the game has it) */
static boolean ragdoll_local_player_body(
	long object_index)
{
	short local_player_index;

	for (local_player_index = 0; local_player_index < MAXIMUM_LOCAL_PLAYERS; local_player_index++)
	{
		long player_index = local_player_get_player_index(local_player_index);

		struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;

		/* (player_died has it as its dead unit) */
		if (player && (player->unit_index == object_index || player->dead_unit_index == object_index))
			return TRUE;
	}
	return FALSE;
}

/* the cluster a point is in (NONE: none, outside the structure) */
static short ragdoll_cluster_of(
	real_point3d const *point)
{
	struct location location;

	scenario_location_from_point(&location, point);
	return location.cluster_index;
}

/* a body whose pose is to be a ragdoll's from now (FALSE: none made) */
static boolean ragdoll_start(
	long object_index,
	struct object_datum *object)
{
	struct ragdoll_damage_note const *note = ragdoll_note_find(object_index);
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
	struct ragdoll *ragdoll;
	short slot;
	short index;
	real_vector3d velocity = object->object.translational_velocity;
	unsigned long long started_us;
	struct h2_jolt_ragdoll_rig const *rig;

	if (!VALID_INDEX(absolute_index, MAXIMUM_OBJECTS_PER_MAP) || ragdoll_of_object(object_index))
		return FALSE;
	started_us = vita_host_time_us();
	slot = ragdoll_slot_new();
	if (slot == NONE)
		return FALSE;
	ragdoll = &ragdolls[slot];
	rig = ragdoll_rig_for(object);
	if (!ragdoll_build(ragdoll, object_index, object) || (!rig && !ragdoll_start_outside(ragdoll)))
	{
		memset(ragdoll, 0, sizeof(*ragdoll));
		ragdoll->state = _ragdoll_free;
		ragdoll->object_index = NONE;
		ragdoll_stats.rejected++;
		if (ragdolls_log_level())
			platform_log("ragdolls: %08lx (%s) no ragdoll: no body to make one of", (unsigned long)object_index,
				ragdoll_object_name(object_index));
		return FALSE;
	}
	if (rig)
		ragdoll_rig_particles(ragdoll, rig, object);
	ragdoll->map_generation = halo_map_generation;
	ragdoll->state = _ragdoll_awake;
	ragdoll->started = ragdoll->woken = ++ragdoll_sequence;
	/* (the body's own motion, as the game threw it, a tick's in substeps;
	no faster than a blast plausibly throws a body, but a local player's
	own, which the camera follows) */
	if (!ragdoll_finite((real_point3d const *)&velocity))
		velocity = *global_zero_vector3d;
	if (!rig && !ragdoll_local_player_body(object_index))
	{
		real speed = ragdoll_length(&velocity);

		if (speed > RAGDOLL_LAUNCH_SPEED)
		{
			velocity.i *= RAGDOLL_LAUNCH_SPEED / speed;
			velocity.j *= RAGDOLL_LAUNCH_SPEED / speed;
			velocity.k *= RAGDOLL_LAUNCH_SPEED / speed;
		}
	}
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];

		particle->previous.x = particle->position.x - velocity.i / RAGDOLL_SUBSTEPS;
		particle->previous.y = particle->position.y - velocity.j / RAGDOLL_SUBSTEPS;
		particle->previous.z = particle->position.z - velocity.k / RAGDOLL_SUBSTEPS;
	}
	ragdoll->h2 = ragdoll_h2_rules();
	ragdoll->settle_scale = 1.f;
	/* (a Halo 2 body's push is a head shot's: the rest go limp late, the blow
	long gone: function_1ed430 keeps it for 0.1 seconds) */
	if (ragdoll->h2)
	{
		struct ragdoll_damage_note client_note;

		memset(&client_note, 0, sizeof(client_note));
		if (rig && ragdoll_client_head_shot(object, &client_note.direction))
		{
			client_note.origin = object->object.position;
			note = &client_note;
			ragdoll_h2_death_push(ragdoll, note);
			note = NULL;
		}
		else
			ragdoll_h2_death_push(ragdoll, rig && !ragdoll_head_shot(object_index, RAGDOLL_NOTE_TICKS) ? NULL : note);
	}
	else if (note)
		ragdoll_apply_note(ragdoll, note, TRUE);
	ragdoll->follow_ticks = note && (note->explosion || note->melee) ? 0 : RAGDOLL_FOLLOW_TICKS;
	/* (Jolt: its bodies from the particles, moving as they move) */
	if (ragdoll_jolt_start(ragdoll, object))
		ragdoll->follow_ticks = 0;
	ragdoll->center = object->object.bounding_sphere_center;
	ragdoll->radius = object->object.bounding_sphere_radius;
	ragdoll->body = object->object.position;
	ragdoll->started_tick = ragdoll_ticks;
	ragdoll->drawn_cluster = ragdoll_cluster_of(&ragdoll->center);
	ragdoll_slot_by_object[absolute_index] = (unsigned char)(slot + 1);
	ragdoll_stats.started++;
	ragdoll_stats.start_us += vita_host_time_us() - started_us;
	if (ragdolls_log_level())
	{
		platform_log("ragdolls: %08lx (%s) started in slot %d: %d particles, %d constraints, %d rigid parts, %d hinges; "
			"%s %.3f wu/tick, follows its death %d ticks", (unsigned long)object_index, ragdoll_object_name(object_index),
			(int)slot, (int)ragdoll->particle_count, (int)ragdoll->constraint_count, (int)ragdoll->cluster_count,
			(int)ragdoll->hinge_count,
			note ? (note->explosion ? "an explosion" : note->melee ? "a melee blow" : "a blow") : "no blow", note ? (double)note->speed : 0.0,
			(int)ragdoll->follow_ticks);
	}
	return TRUE;
}

/* ---------- the step */

static void ragdoll_solve_constraints(
	struct ragdoll *ragdoll)
{
	short index;

	for (index = 0; index < ragdoll->constraint_count; index++)
	{
		struct ragdoll_constraint const *constraint = &ragdoll->constraints[index];
		struct ragdoll_particle *a = &ragdoll->particles[constraint->a];
		struct ragdoll_particle *b = &ragdoll->particles[constraint->b];
		real_vector3d delta;
		real distance, target, weights, correction;

		ragdoll_between(&a->position, &b->position, &delta);
		distance = ragdoll_length(&delta);
		if (distance < 1e-6f)
			continue;
		if (distance < constraint->minimum)
			target = constraint->minimum;
		else if (distance > constraint->maximum)
			target = constraint->maximum;
		else
			continue;
		weights = a->inverse_mass + b->inverse_mass;
		correction = (distance - target) / (distance * weights);
		ragdoll_move(&a->position, &delta, a->inverse_mass * correction);
		ragdoll_move(&b->position, &delta, -b->inverse_mass * correction);
	}
}

static void ragdoll_solve_clusters(
	struct ragdoll *ragdoll)
{
	short index;

	for (index = 0; index < ragdoll->cluster_count; index++)
	{
		struct ragdoll_cluster *cluster = &ragdoll->clusters[index];
		real_point3d centre = { 0.f, 0.f, 0.f };
		real_vector3d a[3];
		struct ragdoll_rotation rotation;
		real mass = 0.f;
		short member;

		for (member = 0; member < cluster->count; member++)
		{
			struct ragdoll_particle const *particle = &ragdoll->particles[cluster->members[member]];
			real m = 1.f / particle->inverse_mass;

			centre.x += particle->position.x * m;
			centre.y += particle->position.y * m;
			centre.z += particle->position.z * m;
			mass += m;
		}
		centre.x /= mass;
		centre.y /= mass;
		centre.z /= mass;
		memset(a, 0, sizeof(a));
		for (member = 0; member < cluster->count; member++)
		{
			struct ragdoll_particle const *particle = &ragdoll->particles[cluster->members[member]];
			real_vector3d p;
			short axis;

			ragdoll_between(&centre, &particle->position, &p);
			for (axis = 0; axis < 3; axis++)
			{
				a[axis].i += p.i * cluster->rest[member].n[axis];
				a[axis].j += p.j * cluster->rest[member].n[axis];
				a[axis].k += p.k * cluster->rest[member].n[axis];
			}
		}
		ragdoll_extract_rotation(a, cluster->quaternion, cluster->warm ? 2 : 12);
		cluster->warm = TRUE;
		ragdoll_rotation_from_quaternion(cluster->quaternion, &rotation);
		for (member = 0; member < cluster->count; member++)
		{
			struct ragdoll_particle *particle = &ragdoll->particles[cluster->members[member]];
			real_vector3d offset;

			ragdoll_rotate(&rotation, &cluster->rest[member], &offset);
			particle->position = centre;
			ragdoll_move(&particle->position, &offset, 1.f);
		}
	}
}

/* a particle against a plane it met: out to its radius, no motion left
into it, and along it Coulomb's friction as position-based dynamics has it
(Macklin et al. 2014: a slide shorter than the static share of how far it
was pushed out is undone, a longer one shortened by the kinetic share);
TRUE: touching it */
static boolean ragdoll_plane_keep_with(
	struct ragdoll_particle *particle,
	real_vector3d const *normal,
	real d,
	real static_friction,
	real kinetic_friction)
{
	real distance = ragdoll_dot(normal, (real_vector3d const *)&particle->position) - d;
	real_vector3d motion, along;
	real depth, away, into, slide;

	if (distance >= particle->radius + RAGDOLL_TOUCHING)
		return FALSE;
	ragdoll_between(&particle->previous, &particle->position, &motion);
	/* (the step's rounds' pushes out of it are no motion away) */
	away = MAX(0.f, ragdoll_dot(&motion, normal) - particle->pushed);
	depth = MAX(0.f, particle->radius - distance);
	ragdoll_move(&particle->position, normal, depth);
	/* (and the step's rounds' pushes out of it) */
	depth += particle->pushed;
	if (depth <= 0.f)
		return TRUE;
	ragdoll_between(&particle->previous, &particle->position, &motion);
	into = ragdoll_dot(&motion, normal);
	along.i = motion.i - normal->i * into;
	along.j = motion.j - normal->j * into;
	along.k = motion.k - normal->k * into;
	slide = ragdoll_length(&along);
	if (slide <= static_friction * depth)
	{
		/* (it sticks) */
		ragdoll_move(&particle->position, &along, -1.f);
		along = *global_zero_vector3d;
	}
	else
	{
		real kept = 1.f - MIN(1.f, kinetic_friction * depth / slide);

		ragdoll_move(&particle->position, &along, kept - 1.f);
		along.i *= kept;
		along.j *= kept;
		along.k *= kept;
	}
	/* (what moved it away from the plane before it was pushed out, kept) */
	particle->previous.x = particle->position.x - along.i - normal->i * away;
	particle->previous.y = particle->position.y - along.j - normal->j * away;
	particle->previous.z = particle->position.z - along.k - normal->k * away;
	return TRUE;
}

/* (the ragdolls' own friction) */
static boolean ragdoll_plane_keep(
	struct ragdoll_particle *particle,
	real_vector3d const *normal,
	real d)
{
	return ragdoll_plane_keep_with(particle, normal, d, RAGDOLL_STATIC_FRICTION, RAGDOLL_KINETIC_FRICTION);
}

static void ragdoll_plane_remember(
	struct ragdoll_particle *particle,
	real_vector3d const *normal,
	real_point3d const *point)
{
	short index, chosen = 0;

	for (index = 0; index < RAGDOLL_PLANES; index++)
	{
		struct ragdoll_plane *plane = &particle->planes[index];

		/* (the same surface met again, or a free place, or the oldest) */
		if (plane->ticks > 0 && ragdoll_dot(&plane->normal, normal) > 0.99f)
		{
			chosen = index;
			break;
		}
		if (plane->ticks <= 0 || plane->ticks < particle->planes[chosen].ticks)
			chosen = index;
	}
	particle->planes[chosen].normal = *normal;
	particle->planes[chosen].d = ragdoll_dot(normal, (real_vector3d const *)point);
	particle->planes[chosen].at = particle->position;
	particle->planes[chosen].ticks = RAGDOLL_PLANE_TICKS;
}

/* a particle moved this tick met with the world (flags: the vector's
surfaces; ignore_object's own not): one vector from where it stood to where
it ends, its radius further; the object it met in object_met (NONE: the
structure or nothing); TRUE: it met something */
static boolean ragdoll_collide_particle(
	struct ragdoll_particle *particle,
	unsigned long flags,
	long ignore_object,
	real static_friction,
	real kinetic_friction,
	long *object_met)
{
	struct collision_result collision;
	real_vector3d move, vector;
	real length;
	boolean resting = FALSE;
	short plane;

	if (object_met)
		*object_met = NONE;
	for (plane = 0; plane < RAGDOLL_PLANES; plane++)
	{
		if (particle->planes[plane].ticks > 0)
		{
			resting = TRUE;
			if (--particle->planes[plane].ticks <= 0 ||
				ragdoll_distance(&particle->planes[plane].at, &particle->position) > RAGDOLL_PLANE_REACH)
			{
				particle->planes[plane].ticks = 0;
			}
		}
	}
	ragdoll_between(&particle->start, &particle->position, &move);
	length = ragdoll_length(&move);
	if (resting && length < RAGDOLL_RESTING)
		return FALSE;
	/* (one its rigid part's centre stands for: only a point test, the
	vector only when it went into solid structure all the same) */
	if (!particle->collides)
	{
		ragdoll_stats.point_tests++;
		if (!collision_test_point(RAGDOLL_SOLID_FLAGS, &particle->position, NONE))
			return FALSE;
	}
	if (length > 1e-6f)
	{
		vector = move;
		ragdoll_move((real_point3d *)&vector, &move, particle->radius / length);
	}
	else
	{
		vector.i = vector.j = 0.f;
		vector.k = -particle->radius - 0.01f;
	}
	ragdoll_stats.rays++;
	if (collision_test_vector(flags, &particle->start, &vector, ignore_object, &collision))
	{
		real_vector3d normal = collision.plane.n;

		if (object_met)
			*object_met = collision.object_index;
		if (ragdoll_dot(&normal, &vector) > 0.f)
		{
			normal.i = -normal.i;
			normal.j = -normal.j;
			normal.k = -normal.k;
		}
		ragdoll_plane_remember(particle, &normal, &collision.point);
		ragdoll_plane_keep_with(particle, &normal, ragdoll_dot(&normal, (real_vector3d const *)&collision.point),
			static_friction, kinetic_friction);
		/* (never left in solid structure - put out of one surface into
		another, in a corner -: back where it stood; a vector that met
		nothing ends where it started, in the open) */
		ragdoll_stats.point_tests++;
		if (collision_test_point(RAGDOLL_SOLID_FLAGS, &particle->position, NONE))
		{
			particle->position = particle->start;
			particle->previous = particle->start;
			ragdoll_stats.solid_reverts++;
		}
		return TRUE;
	}
	return FALSE;
}

/* the particles moved this tick met with the structure: one vector from
where each stood to where it ends, its radius further */
static void ragdoll_collide(
	struct ragdoll *ragdoll)
{
	short index;

	for (index = 0; index < ragdoll->particle_count; index++)
	{
		ragdoll_collide_particle(&ragdoll->particles[index], RAGDOLL_COLLISION_FLAGS, ragdoll->object_index,
			RAGDOLL_STATIC_FRICTION, RAGDOLL_KINETIC_FRICTION, NULL);
	}
}

/* the turn of a particle's part since the death (its parent's found
first): a rigid part's centre's by its fitted rotation, a bone's by the
turn taking its direction then, carried by its parent's, to its direction
now, any other's its parent's */
static void ragdoll_turn(
	struct ragdoll *ragdoll,
	short index)
{
	struct ragdoll_particle *particle = &ragdoll->particles[index];
	struct ragdoll_rotation parent_delta;

	if (particle->parent != NONE)
		parent_delta = ragdoll->particles[particle->parent].delta;
	else
		ragdoll_rotation_identity(&parent_delta);
	if (particle->cluster != NONE)
		ragdoll_rotation_from_quaternion(ragdoll->clusters[particle->cluster].quaternion, &particle->delta);
	else if (particle->child != NONE)
	{
		real_vector3d expected, now;
		struct ragdoll_rotation turn;

		ragdoll_rotate(&parent_delta, &particle->handoff_direction, &expected);
		ragdoll_between(&particle->position, &ragdoll->particles[particle->child].position, &now);
		if (ragdoll_normalize(&now) < 1e-6f || ragdoll_normalize(&expected) < 1e-6f)
			particle->delta = parent_delta;
		else
		{
			ragdoll_rotation_between(&expected, &now, &turn);
			ragdoll_rotation_multiply(&turn, &parent_delta, &particle->delta);
		}
	}
	else
		particle->delta = parent_delta;
}

/* the knees and elbows bent the way they bend: the child kept in the
plane square to the hinge's axis (within 10 degrees) and on its side of
the bone above (straight at most, 5 degrees over); its distance from the
joint as it was */
static void ragdoll_solve_hinges(
	struct ragdoll *ragdoll)
{
	static int enabled = -1;
	short index;

	/* (debug) HALO_RAGDOLLS_HINGES=0: knees and elbows bend either way, as
	before the hinges (their angle alone limited) */
	if (enabled < 0)
		enabled = !getenv("HALO_RAGDOLLS_HINGES") || atoi(getenv("HALO_RAGDOLLS_HINGES")) != 0;
	if (!ragdoll->hinge_count || !enabled)
		return;
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		if (ragdoll->particles[index].turned)
			ragdoll_turn(ragdoll, index);
	}
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle const *joint = &ragdoll->particles[index];
		struct ragdoll_particle *child;
		real_vector3d axis, above, below, side;
		real length, off, limit, along, bent, over;


		if (!joint->hinge)
			continue;
		child = &ragdoll->particles[joint->child];
		ragdoll_rotate(&ragdoll->particles[joint->parent].delta, &joint->hinge_axis, &axis);
		ragdoll_between(&ragdoll->particles[joint->parent].position, &joint->position, &above);
		ragdoll_between(&joint->position, &child->position, &below);
		length = ragdoll_length(&below);
		if (ragdoll_normalize(&above) < 1e-5f || length < 1e-5f)
			continue;
		/* (out of the plane: back to within 10 degrees of it) */
		off = ragdoll_dot(&below, &axis);
		limit = RAGDOLL_HINGE_SLACK * length;
		if (off > limit || off < -limit)
			ragdoll_move((real_point3d *)&below, &axis, (off > 0.f ? limit : -limit) - off);
		/* (bent the wrong way: straightened, 5 degrees over at most) */
		ragdoll_cross(&above, &below, &side);
		bent = ragdoll_dot(&side, &axis);
		/* (Halo 2's settle schedule loosens a hinge's range both ways) */
		over = RAGDOLL_HINGE_OVER * (ragdoll->h2 ? ragdoll->settle_scale : 1.f);
		if (bent < -over * length)
		{
			real_vector3d across;

			along = ragdoll_dot(&below, &above);
			ragdoll_cross(&axis, &above, &across);
			/* (along the bone above, a little over its line) */
			off = ragdoll_dot(&below, &axis);
			below.i = above.i * MAX(along, 0.f) + axis.i * off - across.i * over * length;
			below.j = above.j * MAX(along, 0.f) + axis.j * off - across.j * over * length;
			below.k = above.k * MAX(along, 0.f) + axis.k * off - across.k * over * length;
		}
		if (ragdoll_normalize(&below) < 1e-6f)
			continue;
		/* (the child and the joint moved toward it by their masses: a foot
		on the ground straightens a knee by the knee) */
		{
			real_point3d target = joint->position;
			real_vector3d correction;
			real weights = joint->inverse_mass + child->inverse_mass;
			struct ragdoll_particle *bent_joint = &ragdoll->particles[index];

			ragdoll_move(&target, &below, length);
			ragdoll_between(&child->position, &target, &correction);
			ragdoll_move(&child->position, &correction, child->inverse_mass / weights);
			ragdoll_move(&bent_joint->position, &correction, -bent_joint->inverse_mass / weights);
		}
	}
}

/* the planes a particle touches, kept to within a step's rounds: out to its
radius (its motion and friction the step's end's, ragdoll_plane_keep) */
static void ragdoll_solve_planes(
	struct ragdoll *ragdoll)
{
	short index, plane;

	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];

		for (plane = 0; plane < RAGDOLL_PLANES; plane++)
		{
			struct ragdoll_plane const *touched = &particle->planes[plane];
			real distance;

			if (touched->ticks <= 0)
				continue;
			distance = ragdoll_dot(&touched->normal, (real_vector3d const *)&particle->position) - touched->d;
			if (distance < particle->radius)
			{
				ragdoll_move(&particle->position, &touched->normal, particle->radius - distance);
				particle->pushed += particle->radius - distance;
			}
		}
	}
}

/* the turn of each particle's part since the death, and the pose drawn:
a particle's node at the particle, turned so; any other carried by its
parent */
static void ragdoll_pose(
	struct ragdoll *ragdoll)
{
	real_point3d low, high;
	short index;

	if (ragdoll->jolt == NONE)
	{
		for (index = 0; index < ragdoll->particle_count; index++)
			ragdoll_turn(ragdoll, index);
	}
	for (index = 0; index < ragdoll->node_count; index++)
	{
		short node_index = ragdoll->node_order[index];
		short p = ragdoll->node_particle[node_index];
		real_matrix4x3 *pose = &ragdoll->pose[node_index];

		if (p >= 0)
		{
			struct ragdoll_particle const *particle = &ragdoll->particles[p];
			real_matrix4x3 const *death = &ragdoll->local[node_index];

			pose->scale = death->scale;
			ragdoll_rotate(&particle->delta, &death->forward, &pose->forward);
			ragdoll_rotate(&particle->delta, &death->left, &pose->left);
			ragdoll_rotate(&particle->delta, &death->up, &pose->up);
			pose->position = particle->position;
		}
		else if (ragdoll->node_parent[node_index] != NONE)
			matrix4x3_multiply(&ragdoll->pose[ragdoll->node_parent[node_index]], &ragdoll->local[node_index], pose);
	}
	low = high = ragdoll->particles[0].position;
	for (index = 1; index < ragdoll->particle_count; index++)
	{
		real_point3d const *p = &ragdoll->particles[index].position;

		low.x = MIN(low.x, p->x);
		low.y = MIN(low.y, p->y);
		low.z = MIN(low.z, p->z);
		high.x = MAX(high.x, p->x);
		high.y = MAX(high.y, p->y);
		high.z = MAX(high.z, p->z);
	}
	ragdoll->center.x = 0.5f * (low.x + high.x);
	ragdoll->center.y = 0.5f * (low.y + high.y);
	ragdoll->center.z = 0.5f * (low.z + high.z);
	ragdoll->radius = 0.5f * ragdoll_distance(&low, &high) + RAGDOLL_SPHERE_MARGIN;
	ragdoll->drawn_cluster = ragdoll_cluster_of(&ragdoll->center);
}

/* (port) Halo 2's rules for a ragdoll (h2_ragdoll_rules.c) on its levels
(HALO_RAGDOLLS_CLASSIC=1 or HALO_H2_RAGDOLL_RULES=0: none, a comparison) */
static boolean ragdoll_h2_rules(
	void)
{
	/* (debug, a comparison: HALO_H2_RAGDOLL_RULES=0, the port's own push
	and fixed limits) */
	static int off = -1;

	if (off < 0)
		off = getenv("HALO_H2_RAGDOLL_RULES") && !atoi(getenv("HALO_H2_RAGDOLL_RULES"));
	return !off && h2_player_physics_level_fast() && !ragdolls_classic();
}

/* Halo 2's settle schedule (bipeds.cpp function_e0e00): its joints' limits
loosened 2 to 3 times as it goes limp, back to their tags' over 1.25
seconds - each joint's cone widened by the scale (the distances it keeps
made again), a hinge's range too (ragdoll_solve_hinges). (Halo 2 scales
its joints' friction with them: the Spartan's and the Elite's physics
models give every joint none - 0 at a ragdoll constraint's 0x90, a limited
hinge's 0x78 - so it changes nothing; Jolt's constraints would take it as
their friction torque.) */
static void ragdoll_h2_settle(
	struct ragdoll *ragdoll)
{
	real seconds = (real)(ragdoll_ticks - ragdoll->started_tick) / TICKS_PER_SECOND;
	real scale = h2_ragdoll_settle_scale(ragdoll->object_index, seconds);
	short index;

	if (!ragdoll->h2 || scale == ragdoll->settle_scale)
		return;
	ragdoll->settle_scale = scale;
	for (index = 0; index < ragdoll->constraint_count; index++)
	{
		struct ragdoll_constraint *constraint = &ragdoll->constraints[index];
		real cone, low, high, a, b;

		if (constraint->cone <= 0.f)
			continue;
		cone = constraint->cone * scale;
		low = MAX(0.f, constraint->beta - cone);
		high = MIN(3.14159265f, constraint->beta + cone);
		a = constraint->above_length;
		b = constraint->bone_length;
		constraint->minimum = MIN(constraint->built_minimum, sqrtf(MAX(0.f, a * a + b * b - 2.f * a * b * cosf(low))));
		constraint->maximum = MAX(constraint->built_maximum, sqrtf(MAX(0.f, a * a + b * b - 2.f * a * b * cosf(high))));
	}
}

/* (a deterministic number in [0, 1) for the death push: ragdolls draw none
of the game's random numbers) */
static real ragdoll_h2_random(
	void *context)
{
	unsigned long *seed = (unsigned long *)context;

	*seed = *seed * 1664525UL + 1013904223UL;
	return (real)((*seed >> 8) & 0xFFFFFF) / 16777216.f;
}

/* Halo 2's push of a body going limp (bipeds.cpp function_e0ef0: a spin
about its mass centre along the killing blow made square to the line to
the part hit, the part hit twice, a lift; none: 2 wu/s down on its root),
in place of ragdoll_apply_note's; its body's own motion (the blow's
impulse, damage.c) it has already */
static void ragdoll_h2_death_push(
	struct ragdoll *ragdoll,
	struct ragdoll_damage_note const *note)
{
	real_point3d positions[RAGDOLL_MAXIMUM_PARTICLES];
	real masses[RAGDOLL_MAXIMUM_PARTICLES];
	real_vector3d changes[RAGDOLL_MAXIMUM_PARTICLES];
	short root = NONE, hit = NONE, index;
	real best = REAL_MAX;
	/* (the object's own number: a joiner's copy draws the same as the host's) */
	unsigned long seed = (unsigned long)ragdoll->object_index * 2654435761UL;

	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[index];

		positions[index] = particle->position;
		/* (a rig's body: at its centre of mass, as Halo 2 has it) */
		if (ragdoll->rig)
		{
			real_point3d centre;

			centre.x = ragdoll->rig->bodies[index].centre[0];
			centre.y = ragdoll->rig->bodies[index].centre[1];
			centre.z = ragdoll->rig->bodies[index].centre[2];
			matrix4x3_transform_point(&ragdoll->local[particle->node_index], &centre, &positions[index]);
		}
		masses[index] = particle->inverse_mass > 0.f ? 1.f / particle->inverse_mass : 0.f;
		if (particle->parent == NONE && root == NONE)
			root = index;
		if (note)
		{
			/* (the part hit: an explosion's nearest its centre, a shot's or
			a blow's nearest its line) */
			real_vector3d to;
			real along, distance;

			ragdoll_between(&note->origin, &positions[index], &to);
			along = note->explosion ? 0.f : ragdoll_dot(&to, &note->direction);
			distance = ragdoll_dot(&to, &to) - along * along;
			/* (a head shot's rig: the head's body, or the neck's that holds it) */
			if (ragdoll->rig && (!strcmp(ragdoll->rig->bodies[index].node_name, "head") || !strcmp(ragdoll->rig->bodies[index].node_name, "neck")))
				distance = -1.f;
			if (distance < best)
			{
				best = distance;
				hit = index;
			}
		}
	}
	if (!h2_ragdoll_death_push(ragdoll->particle_count, positions, masses, root, hit, note ? &note->direction : NULL,
		H2_RAGDOLL_PUSH_SCALE_MAXIMUM, ragdoll_h2_random, &seed, changes))
	{
		return;
	}
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];
		real per_step = 1.f / (TICKS_PER_SECOND * RAGDOLL_SUBSTEPS);

		particle->previous.x -= changes[index].i * per_step;
		particle->previous.y -= changes[index].j * per_step;
		particle->previous.z -= changes[index].k * per_step;
	}
	if (ragdolls_log_level())
	{
		platform_log("ragdolls: %08lx Halo 2's push: %s, part %d hit, root change %.2f %.2f %.2f wu/s",
			(unsigned long)ragdoll->object_index, note ? (note->explosion ? "explosion" : note->melee ? "melee" : "shot") : "no blow",
			(int)hit, changes[root >= 0 ? root : 0].i, changes[root >= 0 ? root : 0].j, changes[root >= 0 ? root : 0].k);
	}
}

/* a tick of an awake ragdoll; FALSE: let go (why in reason) */
static boolean ragdoll_step(
	struct ragdoll *ragdoll,
	struct object_datum *object,
	short *reason)
{
	real_matrix4x3 const *live = (real_matrix4x3 const *)object_header_block_get(ragdoll->object_index,
		&object->object.node_matrices);
	real step_gravity = global_gravity / (RAGDOLL_SUBSTEPS * RAGDOLL_SUBSTEPS);
	real most = 0.f;
	short most_index = 0;
	short substep, iteration, index;

	ragdoll_h2_settle(ragdoll);
	for (index = 0; index < ragdoll->particle_count; index++)
		ragdoll->particles[index].start = ragdoll->particles[index].position;
	for (substep = 0; substep < RAGDOLL_SUBSTEPS; substep++)
	{
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			struct ragdoll_particle *particle = &ragdoll->particles[index];
			real_vector3d motion;

			ragdoll_between(&particle->previous, &particle->position, &motion);
			particle->previous = particle->position;
			ragdoll_move(&particle->position, &motion, RAGDOLL_DAMPING);
			particle->position.z -= step_gravity;
			particle->pushed = 0.f;
		}
		/* (a body killed by a shot or a blow follows its death animation
		at first, let go of a little more each tick: drawn toward where the
		animation has each node and how it moves it, nothing added) */
		if (ragdoll->follow_ticks > 0)
		{
			real strength = RAGDOLL_FOLLOW_STRENGTH * ragdoll->follow_ticks / RAGDOLL_FOLLOW_TICKS;
			real along = (real)(substep + 1) / RAGDOLL_SUBSTEPS;

			for (index = 0; index < ragdoll->particle_count; index++)
			{
				struct ragdoll_particle *particle = &ragdoll->particles[index];
				real_point3d const *now = &live[particle->node_index].position;
				real_point3d target;
				real_vector3d toward, motion, animated;

				ragdoll_between(&particle->animated, now, &animated);
				target = particle->animated;
				ragdoll_move(&target, &animated, along);
				ragdoll_between(&particle->position, &target, &toward);
				if (ragdoll_length(&toward) > 0.5f)
					continue;
				ragdoll_between(&particle->previous, &particle->position, &motion);
				ragdoll_move(&particle->position, &toward, strength);
				/* (the step's motion toward the animation's) */
				motion.i += (animated.i / RAGDOLL_SUBSTEPS - motion.i) * strength;
				motion.j += (animated.j / RAGDOLL_SUBSTEPS - motion.j) * strength;
				motion.k += (animated.k / RAGDOLL_SUBSTEPS - motion.k) * strength;
				particle->previous.x = particle->position.x - motion.i;
				particle->previous.y = particle->position.y - motion.j;
				particle->previous.z = particle->position.z - motion.k;
			}
		}
		for (iteration = 0; iteration < RAGDOLL_ITERATIONS; iteration++)
		{
			ragdoll_solve_constraints(ragdoll);
			ragdoll_solve_clusters(ragdoll);
			ragdoll_solve_self(ragdoll);
			/* (the hinges and the planes touched every second round: a
			foot on the ground straightens its knee by moving the knee,
			then the bones and the rigid parts take it up) */
			if (iteration & 1)
			{
				ragdoll_solve_hinges(ragdoll);
				ragdoll_solve_planes(ragdoll);
			}
		}
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			struct ragdoll_particle *particle = &ragdoll->particles[index];
			short plane;

			/* (a plane still touched is kept on: a body at rest stays on
			the ground without a test) */
			for (plane = 0; plane < RAGDOLL_PLANES; plane++)
			{
				if (particle->planes[plane].ticks > 0 &&
					ragdoll_plane_keep(particle, &particle->planes[plane].normal, particle->planes[plane].d))
				{
					particle->planes[plane].ticks = RAGDOLL_PLANE_TICKS;
					/* (on the ground: its motion damped, so a body lying there
					settles rather than shivers) */
					if (!ragdolls_classic())
					{
						real_vector3d motion;

						ragdoll_between(&particle->previous, &particle->position, &motion);
						ragdoll_move(&particle->previous, &motion, 0.08f);
					}
				}
			}
		}
	}
	if (ragdoll->follow_ticks > 0)
	{
		ragdoll->follow_ticks--;
		for (index = 0; index < ragdoll->particle_count; index++)
			ragdoll->particles[index].animated = live[ragdoll->particles[index].node_index].position;
	}
	ragdoll_collide(ragdoll);

	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[index];

		if (!ragdoll_finite(&particle->position) || !ragdoll_finite(&particle->previous))
		{
			ragdoll_stats.not_a_number++;
			*reason = _ragdoll_released_not_a_number;
			return FALSE;
		}
		if (ragdoll_distance(&particle->start, &particle->position) > most)
		{
			most = ragdoll_distance(&particle->start, &particle->position);
			most_index = index;
		}
	}
	if (ragdolls_log_level() >= 3 && ragdoll->age % 10 == 0)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[most_index];

		platform_log("ragdolls: %08lx age %ld: most moved %.5f, particle %d (node %d) at %.3f %.3f %.3f planes %d %d",
			(unsigned long)ragdoll->object_index, ragdoll->age, (double)most, (int)most_index, (int)particle->node_index,
			(double)particle->position.x, (double)particle->position.y, (double)particle->position.z,
			(int)particle->planes[0].ticks, (int)particle->planes[1].ticks);
	}
	/* (a rig's joints held? how far each body's origin lies from where its
	parent's turn would put it) */
	if (ragdoll->rig && ragdolls_log_level() >= 3 && ragdoll->age % 5 == 0)
	{
		char text[200];
		int used = 0;

		for (index = 1; index < ragdoll->particle_count; index++)
		{
			struct ragdoll_particle const *particle = &ragdoll->particles[index];
			struct ragdoll_particle const *parent = &ragdoll->particles[particle->parent];
			real_vector3d offset, turned;
			real_point3d at;

			ragdoll_between(&parent->start, &particle->start, &offset);
			ragdoll_rotate(&parent->delta, &offset, &turned);
			at = parent->position;
			ragdoll_move(&at, &turned, 1.f);
			used += snprintf(text + used, sizeof(text) - used, " %.3f", (double)ragdoll_distance(&at, &particle->position));
		}
		platform_log("ragdolls: %08lx age %ld joint gaps%s", (unsigned long)ragdoll->object_index, ragdoll->age, text);
	}
	if (ragdoll_distance(&ragdoll->particles[0].position, &live[ragdoll->particles[0].node_index].position) >
		RAGDOLL_TETHER)
	{
		if (ragdolls_log_level())
			platform_log("ragdolls: %08lx root at %.3f %.3f %.3f, its body's at %.3f %.3f %.3f", (unsigned long)ragdoll->object_index,
				(double)ragdoll->particles[0].position.x, (double)ragdoll->particles[0].position.y,
				(double)ragdoll->particles[0].position.z, (double)live[ragdoll->particles[0].node_index].position.x,
				(double)live[ragdoll->particles[0].node_index].position.y, (double)live[ragdoll->particles[0].node_index].position.z);
		*reason = _ragdoll_released_far;
		return FALSE;
	}
	ragdoll_pose(ragdoll);
	ragdoll->body = object->object.position;

	ragdoll->age++;
	ragdoll->awake_ticks++;
	ragdoll->still_ticks = most < RAGDOLL_STILL ? ragdoll->still_ticks + 1 : 0;
	if (ragdoll->still_ticks >= RAGDOLL_SLEEP_TICKS && ragdoll->age >= RAGDOLL_SLEEP_AGE)
		ragdoll_sleep(ragdoll, "at rest");
	else if (ragdoll->awake_ticks >= RAGDOLL_AWAKE_TICKS)
		ragdoll_sleep(ragdoll, "awake too long");
	return TRUE;
}

/* the body a ragdoll is of, while it is still a dead body (NULL: let go,
why in reason) */
static struct object_datum *ragdoll_body(
	struct ragdoll const *ragdoll,
	short *reason)
{
	struct object_datum *object = object_try_and_get(ragdoll->object_index);
	struct unit_datum const *unit = (struct unit_datum const *)object;

	if (!object || object->object.type != _object_type_biped)
	{
		*reason = _ragdoll_released_gone;
		return NULL;
	}
	if (!TEST_FLAG(object->object.damage_flags, _object_dead_bit) || unit->unit.feign_death_timer > 0)
	{
		*reason = _ragdoll_released_alive;
		return NULL;
	}
	if (object->object.parent_object_index != NONE)
	{
		*reason = _ragdoll_released_attached;
		return NULL;
	}
	if (object->object.node_matrices.size / (short)sizeof(real_matrix4x3) != ragdoll->node_count)
	{
		*reason = _ragdoll_released_changed;
		return NULL;
	}
	return object;
}

/* an awake ragdoll that may be put to sleep for a new one: one awake a
second at least and nearly at rest (one still falling, frozen, hung in the
air), the stillest of them (the longest still, then the one awake
longest); NONE: none */
static short ragdoll_room(
	void)
{
	short slot, chosen = NONE;

	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
	{
		struct ragdoll const *ragdoll = &ragdolls[slot];

		/* (not one still falling: frozen in the air while its body flies
		on) */
		if (ragdoll->state != _ragdoll_awake || ragdoll->awake_ticks < RAGDOLL_ROOM_TICKS ||
			ragdoll->still_ticks < RAGDOLL_ROOM_STILL_TICKS)
		{
			continue;
		}
		if (chosen == NONE || ragdoll->still_ticks > ragdolls[chosen].still_ticks ||
			(ragdoll->still_ticks == ragdolls[chosen].still_ticks && ragdoll->woken < ragdolls[chosen].woken))
		{
			chosen = slot;
		}
	}
	return chosen;
}

/* ---------- public code */

/* ---------- the Jolt ragdolls (HALO_PHYSICS_ENGINE=jolt: an evaluation; a Halo 2
character on its levels takes the rig below instead, built from its physics
model: h2_jolt_ragdoll.c)

The rig above made a Jolt Physics ragdoll (JPH::Ragdoll, in the props'
Jolt world: the level's mesh, the props, the vehicles): a body a particle,
its origin the particle's node at the death - a capsule to its one child
particle, else a sphere (the pelvis, the chest, the head, the hands and
feet) -, of the particle's radius; a joint to its parent's body at the node:
a knee, an elbow, a horselink a hinge about the rig's hinge axis, bent from
straight (5 degrees over) to its limit the way the dying pose bends it;
any other a swing-twist cone of the rig's limit (Halo 2's own, physics2's)
about the bone's way in the model's default pose. Parts joined, or nearer
than 2 cm at the start, never meet (Jolt's group filter); the rest do. The
particles' velocities at the start (the body's motion and the blow's) are
the parts'. Each tick the particles are put where Jolt has the parts, and
their turns are the parts'; the pose is made from them as before. Asleep
when Jolt puts every part to sleep; ten seconds awake at most. Only the
picture: it meets the props as if fixed (physics_jolt.cpp), never moving
them. */

#define RAGDOLL_JOLT_METRES 3.048f
/* world units a substep -> metres a second */
#define RAGDOLL_JOLT_SPEED (RAGDOLL_JOLT_METRES * TICKS_PER_SECOND * RAGDOLL_SUBSTEPS)

static boolean ragdoll_rig_start(struct ragdoll *ragdoll);

static boolean ragdoll_jolt_on(
	void)
{
	return ragdolls_props_jolt_world() && !getenv("HALO_RAGDOLL_ENGINE_PBD");
}

#ifdef HALO_JOLT
/* a node's bone direction at the death carried into the default pose's
frame of node and back out through its frame at the death: the direction
v has in the default pose, seen from where node is now */
static void ragdoll_jolt_default_way(real_matrix4x3 const *bind, real_matrix4x3 const *live, real_vector3d const *v,
	real_vector3d *result)
{
	real f = ragdoll_dot(v, &bind->forward), l = ragdoll_dot(v, &bind->left), u = ragdoll_dot(v, &bind->up);

	result->i = live->forward.i * f + live->left.i * l + live->up.i * u;
	result->j = live->forward.j * f + live->left.j * l + live->up.j * u;
	result->k = live->forward.k * f + live->left.k * l + live->up.k * u;
	ragdoll_normalize(result);
}

static void ragdoll_jolt_metres(real_point3d const *p, float out[3])
{
	out[0] = p->x * RAGDOLL_JOLT_METRES;
	out[1] = p->y * RAGDOLL_JOLT_METRES;
	out[2] = p->z * RAGDOLL_JOLT_METRES;
}

static void ragdoll_jolt_vector(real_vector3d const *v, float out[3])
{
	out[0] = v->i;
	out[1] = v->j;
	out[2] = v->k;
}
#endif

/* ---------- a Halo 2 character's rig (h2_jolt_ragdoll.c)

The rig's bodies stand where the particles stood: a particle a body, at its
node, nothing of the particles' constraints left. Each tick a body's turn since
the death is its particle's, so the pose is made as before: its node by its
body, a node with no body by the nearest ancestor that has one, as it stood from
it at the death. */

static struct h2_jolt_ragdoll_rig const *ragdoll_rig_for(
	struct object_datum const *object)
{
#ifdef HALO_JOLT
	if (!ragdoll_h2_rules() || !h2_jolt_ragdolls_enabled() || !ragdolls_props_hull_world())
		return NULL;
	return h2_jolt_ragdoll_rig_of(object->definition_index);
#else
	return NULL;
#endif
}

/* the object was killed by a head shot, a moment ago */
static boolean ragdoll_head_shot(
	long object_index,
	unsigned long within)
{
	short index;

	for (index = 0; index < RAGDOLL_DAMAGE_NOTES; index++)
	{
		if (ragdoll_head_shots[index].object_index == object_index && ragdoll_ticks - ragdoll_head_shots[index].tick <= within)
			return TRUE;
	}
	return FALSE;
}

/* (a joiner: no blow comes to it, the host's death animation does, by its name:
a hard kill on the head is the head shot's, and its label the blow's side.
Nothing new on the wire) */
static boolean ragdoll_client_head_shot(
	struct object_datum const *object,
	real_vector3d *direction)
{
	struct object_definition *definition = object_definition_get(object->definition_index);
	struct animation_graph const *graph;
	struct animation const *animation;
	real_vector3d left;

	if (game_connection() != _game_connection_network_client || definition->object.animation_graph.index == NONE)
		return FALSE;
	graph = animation_graph_definition_get(definition->object.animation_graph.index);
	if (!VALID_INDEX(object->object.animation.state.index, graph->animations.count))
		return FALSE;
	animation = TAG_BLOCK_GET_ELEMENT(&graph->animations, object->object.animation.state.index, struct animation);
	if (!strstr(animation->name, "h_kill") || !strstr(animation->name, "head"))
		return FALSE;
	ragdoll_cross(&object->object.up, &object->object.forward, &left);
	if (strstr(animation->name, ":back:"))
		*direction = object->object.forward;
	else if (strstr(animation->name, ":left:"))
	{
		direction->i = -left.i, direction->j = -left.j, direction->k = -left.k;
	}
	else if (strstr(animation->name, ":right:"))
		*direction = left;
	else
	{
		direction->i = -object->object.forward.i, direction->j = -object->object.forward.j, direction->k = -object->object.forward.k;
	}
	return TRUE;
}

/* Halo 2's rule for when a dead body goes limp (bipeds.cpp function_e0ef0, with
unit_animation_access.cpp function_10f720, unknown_0e4050.cpp, damage.cpp
function_dae60; seen in the tag build's strips, tag/sb, sh, nd): a head shot's at
once (Halo 2's unit flag 0x8000000, which function_ca0b0 sets for it); any
other's not before its death animation has passed its primary and secondary
keyframes, and not while it flies (0.18 seconds in the air, not at rest: a
blast's body keeps its pose in the air and goes limp where it lands). In the tag
build a sniper's body shot stood some 45 ticks and went limp: s_kill:front:gut:var0's
secondary keyframe is 46 of its 68 frames; h_kill:front:gut:var1's is 14 of 45. */
static boolean ragdoll_rig_ready(
	long object_index,
	struct object_datum *object)
{
	struct biped_datum const *biped = (struct biped_datum const *)object;
	struct object_definition *definition = object_definition_get(object->definition_index);

	real_vector3d unused;

	if (ragdoll_head_shot(object_index, RAGDOLL_HEAD_SHOT_TICKS) || ragdoll_client_head_shot(object, &unused))
		return TRUE;
	if (TEST_FLAG(biped->biped.flags, _biped_airborne_bit) && !TEST_FLAG(object->object.flags, _object_at_rest_bit) &&
		biped->biped.airborne_ticks >= 5)
	{
		return FALSE;
	}
	if (definition->object.animation_graph.index != NONE && object->object.animation.state.index != NONE)
	{
		struct animation_graph const *graph = animation_graph_definition_get(definition->object.animation_graph.index);
		short frame = object->object.animation.state.frame_index;

		if (VALID_INDEX(object->object.animation.state.index, graph->animations.count))
		{
			struct animation const *animation = TAG_BLOCK_GET_ELEMENT(&graph->animations,
				object->object.animation.state.index, struct animation);

			if (ragdolls_log_level() >= 3)
				platform_log("ragdolls: %08lx waits: animation %d '%s' frame %d of %d, keyframes %d %d", (unsigned long)object_index,
					(int)object->object.animation.state.index, animation->name, (int)frame, (int)animation->frame_count,
					(int)animation->private_key_frame_index, (int)animation->private_second_key_frame_index);
			if (animation->private_key_frame_index > frame || animation->private_second_key_frame_index > frame)
				return FALSE;
		}
	}
	return TRUE;
}

static void ragdoll_rig_particles(
	struct ragdoll *ragdoll,
	struct h2_jolt_ragdoll_rig const *rig,
	struct object_datum *object)
{
	struct object_definition *definition = object_definition_get(object->definition_index);
	struct model const *model = model_definition_get(definition->object.model.index);
	real_matrix4x3 const *live = (real_matrix4x3 const *)object_header_block_get(ragdoll->object_index, &object->object.node_matrices);
	short nodes[H2_JOLT_RAGDOLL_MAXIMUM_BODIES];
	short index, node;

	for (index = 0; index < rig->body_count; index++)
	{
		for (node = 0; node < ragdoll->node_count; node++)
		{
			if (!strcmp(TAG_BLOCK_GET_ELEMENT(&model->nodes, node, struct model_node)->name, rig->bodies[index].node_name))
				break;
		}
		if (node == ragdoll->node_count)
		{
			if (ragdolls_log_level())
				platform_log("ragdolls: %08lx: no node %s: the engine's ragdoll", (unsigned long)ragdoll->object_index, rig->bodies[index].node_name);
			return;
		}
		nodes[index] = node;
	}
	memset(ragdoll->node_particle, -1, sizeof(ragdoll->node_particle));
	ragdoll->rig = rig;
	ragdoll->particle_count = rig->body_count;
	ragdoll->constraint_count = ragdoll->cluster_count = ragdoll->hinge_count = 0;
	ragdoll->limb_count = 0;
	ragdoll->torso_low = ragdoll->torso_high = NONE;
	for (index = 0; index < rig->body_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];

		node = nodes[index];
		memset(particle, 0, sizeof(*particle));
		particle->node_index = node;
		particle->parent = rig->bodies[index].parent;
		particle->child = particle->cluster = NONE;
		particle->inverse_mass = 1.f / rig->bodies[index].mass;
		particle->radius = rig->bodies[index].radius;
		particle->position = particle->previous = particle->start = live[node].position;
		ragdoll_rotation_identity(&particle->delta);
		ragdoll->node_particle[node] = (signed char)index;
	}
	for (index = 0; index < ragdoll->node_count; index++)
	{
		short parent = ragdoll->node_parent[index];

		if (ragdoll->node_particle[index] >= 0 || parent == NONE)
			ragdoll->local[index] = live[index];
		else
		{
			real_matrix4x3 inverse;

			matrix4x3_inverse(&live[parent], &inverse);
			matrix4x3_multiply(&inverse, &live[index], &ragdoll->local[index]);
		}
	}
}

#ifdef HALO_JOLT
static void ragdoll_rig_copy(real const *in, float *out, int count, float scale)
{
	int c;

	for (c = 0; c < count; c++)
		out[c] = in[c] * scale;
}
#endif

static boolean ragdoll_rig_start(
	struct ragdoll *ragdoll)
{
#ifdef HALO_JOLT
	static struct physics_jolt_rig_body bodies[H2_JOLT_RAGDOLL_MAXIMUM_BODIES];
	struct h2_jolt_ragdoll_rig const *rig = ragdoll->rig;
	real const inertia_scale = RAGDOLL_JOLT_METRES * RAGDOLL_JOLT_METRES;
	short index;

	memset(bodies, 0, sizeof(bodies));
	for (index = 0; index < rig->body_count; index++)
	{
		struct h2_jolt_ragdoll_body const *body = &rig->bodies[index];
		struct physics_jolt_rig_body *out = &bodies[index];
		struct ragdoll_particle const *particle = &ragdoll->particles[index];
		real_matrix4x3 const *node = &ragdoll->local[particle->node_index];

		out->parent = body->parent;
		out->joint = body->joint;
		ragdoll_jolt_metres(&node->position, out->position);
		ragdolls_props_jolt_quaternion(&node->forward, &node->up, out->rotation);
		memcpy(ragdoll->rig_turn[index], out->rotation, sizeof(ragdoll->rig_turn[index]));
		out->velocity[0] = (particle->position.x - particle->previous.x) * RAGDOLL_JOLT_SPEED;
		out->velocity[1] = (particle->position.y - particle->previous.y) * RAGDOLL_JOLT_SPEED;
		out->velocity[2] = (particle->position.z - particle->previous.z) * RAGDOLL_JOLT_SPEED;
		out->box = body->box;
		out->radius = body->radius * RAGDOLL_JOLT_METRES;
		ragdoll_rig_copy(body->bottom, out->bottom, 3, RAGDOLL_JOLT_METRES);
		ragdoll_rig_copy(body->top, out->top, 3, RAGDOLL_JOLT_METRES);
		ragdoll_rig_copy(body->half, out->half, 3, RAGDOLL_JOLT_METRES);
		ragdoll_rig_copy(body->box_centre, out->box_centre, 3, RAGDOLL_JOLT_METRES);
		if (body->box)
		{
			real_vector3d i, k;

			i.i = body->box_axes[0], i.j = body->box_axes[1], i.k = body->box_axes[2];
			k.i = body->box_axes[6], k.j = body->box_axes[7], k.k = body->box_axes[8];
			ragdolls_props_jolt_quaternion(&i, &k, out->box_rotation);
		}
		out->mass = body->mass;
		ragdoll_rig_copy(body->inertia, out->inertia, 9, inertia_scale);
		out->friction = body->friction;
		out->restitution = body->restitution;
		out->linear_damping = body->linear_damping;
		out->angular_damping = body->angular_damping;
		ragdoll_rig_copy(body->parent_axes, out->parent_axes, 6, 1.f);
		ragdoll_rig_copy(body->axes, out->axes, 6, 1.f);
		ragdoll_rig_copy(body->limits, out->limits, 6, 1.f);
		out->joint_friction = body->joint_friction * inertia_scale;
		/* (continuous collision, the root and the bodies on it) */
		out->linear_cast = body->parent == NONE || bodies[body->parent].parent < 0;
	}
	ragdoll->jolt = physics_jolt_rig_create(bodies, rig->body_count);
	ragdoll->jolt_generation = physics_jolt_generation();
	if (ragdoll->jolt == NONE)
		return FALSE;
	physics_jolt_rig_settle(ragdoll->jolt, h2_ragdoll_settle_scale(ragdoll->object_index, 0.f));
	if (ragdolls_log_level())
		platform_log("ragdolls: %08lx rig %s: %d bodies", (unsigned long)ragdoll->object_index, rig->source, (int)rig->body_count);
	return TRUE;
#else
	return FALSE;
#endif
}

/* a tick's settle schedule (h2_ragdoll_rules.h) on the rig's joints */
static void ragdoll_rig_settle(
	struct ragdoll *ragdoll)
{
#ifdef HALO_JOLT
	real seconds = (real)(ragdoll_ticks - ragdoll->started_tick) / TICKS_PER_SECOND;
	real scale = h2_ragdoll_settle_scale(ragdoll->object_index, seconds);

	if (scale != ragdoll->settle_scale)
	{
		ragdoll->settle_scale = scale;
		physics_jolt_rig_settle(ragdoll->jolt, scale);
	}
#endif
}

static boolean ragdoll_jolt_start(
	struct ragdoll *ragdoll,
	struct object_datum *object)
{
#ifdef HALO_JOLT
	struct physics_jolt_ragdoll_part parts[RAGDOLL_MAXIMUM_PARTICLES];
	struct physics_jolt_ragdoll_tuning tuning;
	real_matrix4x3 const *live = (real_matrix4x3 const *)object_header_block_get(ragdoll->object_index,
		&object->object.node_matrices);
	real weights = 0.f, weight[RAGDOLL_MAXIMUM_PARTICLES];
	char const *setting = getenv("HALO_JOLT_RAGDOLL_MASS");
	real total_mass = setting ? (real)atof(setting) : 90.f;
	short index;

	ragdoll->jolt = NONE;
	if (ragdoll->rig)
		return ragdoll_rig_start(ragdoll);
	if (!ragdoll_jolt_on())
		return FALSE;
	memset(parts, 0, sizeof(parts));
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[index];

		weight[index] = particle->cluster != NONE || particle->inverse_mass < 1.f ? 2.f : 1.f;
		weights += weight[index];
	}
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[index];
		struct physics_jolt_ragdoll_part *part = &parts[index];
		real_vector3d way, velocity;
		short parent = particle->parent;

		part->parent = parent;
		ragdoll_jolt_metres(&particle->position, part->position);
		part->radius = particle->radius * RAGDOLL_JOLT_METRES;
		part->mass = total_mass * weight[index] / weights;
		/* (the bone: to its one child; a leaf's or a rigid part's centre's
		way, from its parent) */
		if (particle->child != NONE && particle->child_count == 1)
		{
			part->capsule = TRUE;
			ragdoll_jolt_metres(&ragdoll->particles[particle->child].position, part->end);
			ragdoll_between(&particle->position, &ragdoll->particles[particle->child].position, &way);
		}
		else if (parent != NONE)
			ragdoll_between(&ragdoll->particles[parent].position, &particle->position, &way);
		else
			way = *global_up3d;
		if (ragdoll_normalize(&way) < 1e-5f)
			way = *global_up3d;
		ragdoll_jolt_vector(&way, part->direction);
		/* (its velocity: the particle's, the body's motion and the blow's) */
		ragdoll_between(&particle->previous, &particle->position, &velocity);
		part->velocity[0] = velocity.i * RAGDOLL_JOLT_SPEED;
		part->velocity[1] = velocity.j * RAGDOLL_JOLT_SPEED;
		part->velocity[2] = velocity.k * RAGDOLL_JOLT_SPEED;
		if (parent == NONE)
			continue;
		if (particle->hinge)
		{
			/* (bent from the bone above toward this one about the axis:
			positive the way the dying pose bends it) */
			real_vector3d above, axis = particle->hinge_axis, cross;
			real bend;

			ragdoll_between(&ragdoll->particles[parent].position, &particle->position, &above);
			ragdoll_normalize(&above);
			ragdoll_cross(&above, &way, &cross);
			bend = ragdoll_dot(&cross, &axis);
			if (bend < -0.05f)
			{
				axis.i = -axis.i;
				axis.j = -axis.j;
				axis.k = -axis.k;
			}
			part->hinge = TRUE;
			ragdoll_jolt_vector(&axis, part->axis);
			ragdoll_jolt_vector(&above, part->reference);
			part->minimum = -RAGDOLL_DEGREES(5.f);
			part->maximum = ragdoll->cones[index];
		}
		else
		{
			/* (the cone about the bone's way in the default pose, seen from
			the part above as it stood at the death) */
			short node = particle->node_index, other;
			real_vector3d bind_way, reference;

			other = particle->child != NONE && particle->child_count == 1 ?
				ragdoll->particles[particle->child].node_index : NONE;
			if (other != NONE)
				ragdoll_between(&ragdoll_bind[node].position, &ragdoll_bind[other].position, &bind_way);
			else
				ragdoll_between(&ragdoll_bind[ragdoll->particles[parent].node_index].position, &ragdoll_bind[node].position,
					&bind_way);
			if (ragdoll_normalize(&bind_way) < 1e-5f)
				reference = way;
			else
				ragdoll_jolt_default_way(&ragdoll_bind[ragdoll->particles[parent].node_index],
					&live[ragdoll->particles[parent].node_index], &bind_way, &reference);
			ragdoll_jolt_vector(&reference, part->reference);
			part->maximum = ragdoll->cones[index];
			part->twist = RAGDOLL_DEGREES(25.f);
		}
	}
	memset(&tuning, 0, sizeof(tuning));
	tuning.friction = 0.8f;
	tuning.linear_damping = 0.1f;
	tuning.angular_damping = 0.6f;
	tuning.joint_friction = getenv("HALO_JOLT_JOINT_FRICTION") ? (float)atof(getenv("HALO_JOLT_JOINT_FRICTION")) : 2.f;
	tuning.capsule_inset = 0.5f;
	tuning.separation = 0.02f;
	tuning.linear_cast = getenv("HALO_JOLT_RAGDOLL_DISCRETE") == NULL;
	{
		struct physics_jolt_stats before, after;

		physics_jolt_get_stats(&before);
		ragdoll->jolt = physics_jolt_ragdoll_create(parts, ragdoll->particle_count, &tuning);
		physics_jolt_get_stats(&after);
		if (ragdolls_log_level())
			platform_log("ragdolls: jolt heap %+.1f KB for the ragdoll (%.2f MB in all, %.2f MB at most)",
				((double)after.bytes_now - (double)before.bytes_now) / 1024.0, (double)after.bytes_now / 1048576.0,
				(double)after.bytes_peak / 1048576.0);
	}
	ragdoll->jolt_generation = physics_jolt_generation();
	if (ragdolls_log_level())
		platform_log("ragdolls: %08lx jolt ragdoll %d: %d parts, %d hinges, %.0f kg", (unsigned long)ragdoll->object_index,
			ragdoll->jolt, (int)ragdoll->particle_count, (int)ragdoll->hinge_count, (double)total_mass);
	return ragdoll->jolt != NONE;
#else
	ragdoll->jolt = NONE;
	return FALSE;
#endif
}

static void ragdoll_jolt_release(
	struct ragdoll *ragdoll)
{
#ifdef HALO_JOLT
	if (ragdoll->jolt != NONE && ragdoll->jolt_generation == physics_jolt_generation())
		physics_jolt_ragdoll_destroy(ragdoll->jolt);
#endif
	ragdoll->jolt = NONE;
}

/* a blow: what it gave the particles (their motion since before) their
parts' velocities, the ragdoll awake */
static void ragdoll_jolt_kick(
	struct ragdoll *ragdoll,
	real_point3d const *before)
{
#ifdef HALO_JOLT
	short index;

	if (ragdoll->jolt_generation != physics_jolt_generation())
		return;
	physics_jolt_ragdoll_set_active(ragdoll->jolt, TRUE);
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];
		float velocity[3];

		velocity[0] = (before[index].x - particle->previous.x) * RAGDOLL_JOLT_SPEED;
		velocity[1] = (before[index].y - particle->previous.y) * RAGDOLL_JOLT_SPEED;
		velocity[2] = (before[index].z - particle->previous.z) * RAGDOLL_JOLT_SPEED;
		particle->previous = particle->position;
		if (velocity[0] != 0.f || velocity[1] != 0.f || velocity[2] != 0.f)
			physics_jolt_ragdoll_add_velocity(ragdoll->jolt, index, velocity);
	}
#endif
}

/* a tick: the particles where Jolt has the parts, the pose */
static boolean ragdoll_jolt_step(
	struct ragdoll *ragdoll,
	struct object_datum *object,
	short *reason)
{
#ifdef HALO_JOLT
	real_matrix4x3 const *live = (real_matrix4x3 const *)object_header_block_get(ragdoll->object_index,
		&object->object.node_matrices);
	real most = 0.f;
	short index, most_index = 0;

	if (ragdoll->jolt_generation != physics_jolt_generation())
	{
		*reason = _ragdoll_released_map;
		return FALSE;
	}
	if (ragdoll->rig)
		ragdoll_rig_settle(ragdoll);
	for (index = 0; index < ragdoll->particle_count; index++)
	{
		struct ragdoll_particle *particle = &ragdoll->particles[index];
		float position[3], q[4];
		real wijk[4];

		physics_jolt_ragdoll_get_part(ragdoll->jolt, index, position, q);
		particle->previous = particle->position;
		particle->position.x = position[0] / RAGDOLL_JOLT_METRES;
		particle->position.y = position[1] / RAGDOLL_JOLT_METRES;
		particle->position.z = position[2] / RAGDOLL_JOLT_METRES;
		if (!ragdoll_finite(&particle->position))
		{
			ragdoll_stats.not_a_number++;
			*reason = _ragdoll_released_not_a_number;
			return FALSE;
		}
		if (ragdoll_distance(&particle->previous, &particle->position) > most)
		{
			most = ragdoll_distance(&particle->previous, &particle->position);
			most_index = index;
		}
		if (ragdoll->rig)
		{
			/* (its turn since the death: now times the death's inverse) */
			float const *o = ragdoll->rig_turn[index];
			float x = -o[0], y = -o[1], z = -o[2], w = o[3];

			wijk[0] = q[3] * w - q[0] * x - q[1] * y - q[2] * z;
			wijk[1] = q[3] * x + q[0] * w + q[1] * z - q[2] * y;
			wijk[2] = q[3] * y - q[0] * z + q[1] * w + q[2] * x;
			wijk[3] = q[3] * z + q[0] * y - q[1] * x + q[2] * w;
		}
		else
		{
			wijk[0] = q[3];
			wijk[1] = q[0];
			wijk[2] = q[1];
			wijk[3] = q[2];
		}
		ragdoll_rotation_from_quaternion(wijk, &particle->delta);
	}
	/* (a rig's joints held? how far each body's origin lies from where its
	parent's turn would put it) */
	if (ragdoll->rig && ragdolls_log_level() >= 3 && ragdoll->age % 5 == 0)
	{
		char text[200];
		int used = 0;

		for (index = 1; index < ragdoll->particle_count; index++)
		{
			struct ragdoll_particle const *particle = &ragdoll->particles[index];
			struct ragdoll_particle const *parent = &ragdoll->particles[particle->parent];
			real_vector3d offset, turned;
			real_point3d at;

			ragdoll_between(&parent->start, &particle->start, &offset);
			ragdoll_rotate(&parent->delta, &offset, &turned);
			at = parent->position;
			ragdoll_move(&at, &turned, 1.f);
			used += snprintf(text + used, sizeof(text) - used, " %.3f", (double)ragdoll_distance(&at, &particle->position));
		}
		platform_log("ragdolls: %08lx age %ld joint gaps%s", (unsigned long)ragdoll->object_index, ragdoll->age, text);
	}
	if (ragdoll_distance(&ragdoll->particles[0].position, &live[ragdoll->particles[0].node_index].position) >
		RAGDOLL_TETHER)
	{
		*reason = _ragdoll_released_far;
		return FALSE;
	}
	ragdoll_pose(ragdoll);
	ragdoll->body = object->object.position;
	ragdoll->age++;
	ragdoll->awake_ticks++;
	/* (Jolt's sleep, or ours: no part moved 1.5 mm a tick for half a
	second - a body that shivers in a corner) */
	ragdoll->still_ticks = most < RAGDOLL_STILL ? ragdoll->still_ticks + 1 : 0;
	if (ragdolls_log_level() >= 3 && ragdoll->age % 10 == 0)
	{
		struct ragdoll_particle const *particle = &ragdoll->particles[most_index];

		platform_log("ragdolls: %08lx age %ld (jolt): most moved %.5f, particle %d (node %d) at %.3f %.3f %.3f",
			(unsigned long)ragdoll->object_index, ragdoll->age, (double)most, (int)most_index, (int)particle->node_index,
			(double)particle->position.x, (double)particle->position.y, (double)particle->position.z);
	}
	if (!physics_jolt_ragdoll_active(ragdoll->jolt))
		ragdoll_sleep(ragdoll, "at rest (jolt)");
	else if (ragdoll->still_ticks >= RAGDOLL_SLEEP_TICKS && ragdoll->age >= RAGDOLL_SLEEP_AGE)
		ragdoll_sleep(ragdoll, "at rest (still)");
	else if (ragdoll->awake_ticks >= RAGDOLL_AWAKE_TICKS)
		ragdoll_sleep(ragdoll, "awake too long");
	return TRUE;
#else
	*reason = _ragdoll_released_gone;
	return FALSE;
#endif
}

void ragdolls_reset(
	void)
{
	ragdolls_props_reset();
	short slot;

	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
	{
		if (ragdolls[slot].state != _ragdoll_free)
			ragdoll_stats.released[_ragdoll_released_map]++;
		ragdolls[slot].state = _ragdoll_free;
		ragdolls[slot].object_index = NONE;
	}
	ragdoll_pending_count = 0;
	memset(ragdoll_notes, 0, sizeof(ragdoll_notes));
	memset(ragdoll_slot_by_object, 0, sizeof(ragdoll_slot_by_object));
	ragdoll_map_generation = halo_map_generation;
}

void ragdolls_unit_died(
	long unit_index)
{
	/* (ptick.h) the ragdolls and props keep their own state, outside the game state a
	speculative update's snapshot puts back: such an update is not speculated */
	if (HALO_PTICK_GUARDED(_ptick_abort_other, "ragdoll unit died"))
		return;
	struct object_datum *object;

	if (!ragdolls_enabled())
		return;
	object = object_try_and_get(unit_index);
	/* (a body the game lays limp: ragdoll_build) */
	if (!object || object->object.type != _object_type_biped ||
		!TEST_FLAG(biped_definition_get(object->definition_index)->biped.flags, _biped_uses_limp_body_physics_bit))
	{
		return;
	}
	if (ragdoll_pending_count >= RAGDOLL_PENDING)
	{
		/* (the oldest forgotten) */
		memmove(ragdoll_pending, ragdoll_pending + 1, sizeof(ragdoll_pending[0]) * (RAGDOLL_PENDING - 1));
		ragdoll_pending_count--;
	}
	ragdoll_pending[ragdoll_pending_count].object_index = unit_index;
	ragdoll_pending[ragdoll_pending_count].tick = ragdoll_ticks;
	ragdoll_pending_count++;
}

void ragdolls_note_head_shot(
	long object_index)
{
	/* (ptick.h) the ragdolls and props keep their own state, outside the game state a
	speculative update's snapshot puts back: such an update is not speculated */
	if (HALO_PTICK_GUARDED(_ptick_abort_other, "ragdoll note head shot"))
		return;
	ragdoll_head_shots[ragdoll_next_head_shot].object_index = object_index;
	ragdoll_head_shots[ragdoll_next_head_shot].tick = ragdoll_ticks;
	ragdoll_next_head_shot = (short)((ragdoll_next_head_shot + 1) % RAGDOLL_DAMAGE_NOTES);
}

void ragdolls_note_damage(
	long object_index,
	struct damage_data const *damage)
{
	/* (ptick.h) the ragdolls and props keep their own state, outside the game state a
	speculative update's snapshot puts back: such an update is not speculated */
	if (HALO_PTICK_GUARDED(_ptick_abort_other, "ragdoll note damage"))
		return;
	struct object_datum *object;
	struct object_definition *definition;
	struct damage_effect_definition *effect;
	struct ragdoll_damage_note *note;
	struct ragdoll *ragdoll;
	short index;

	/* (a Halo 2 level's physics props: their own setting, ragdolls_props.c) */
	ragdolls_props_note_damage(object_index, damage);
	if (!damage || damage->definition_index == NONE || !ragdolls_enabled())
		return;
	object = object_try_and_get(object_index);
	if (!object || object->object.type != _object_type_biped)
		return;
	definition = object_definition_get(object->definition_index);
	effect = damage_effect_definition_get(damage->definition_index);
	if (!definition || !effect)
		return;
	note = &ragdoll_notes[ragdoll_next_note];
	ragdoll_next_note = (short)((ragdoll_next_note + 1) % RAGDOLL_DAMAGE_NOTES);
	note->object_index = object_index;
	note->tick = ragdoll_ticks;
	/* (a melee blow first: the weapons' melee effects have a small radius
	of their own, the assault rifle's for one, but are not explosions) */
	note->melee = effect->damage.category == RAGDOLL_DAMAGE_CATEGORY_MELEE;
	note->explosion = !note->melee && effect->cutoff_radius > 0.f;
	note->origin = damage->origin;
	note->direction = damage->direction;
	if (ragdoll_normalize(&note->direction) < 1e-5f)
	{
		note->direction = *global_zero_vector3d;
		note->direction.k = 1.f;
	}
	/* (object_damage_aftermath's acceleration, world units a tick; an
	explosion's by how near) */
	note->speed = MAX(0.f, effect->damage.instantaneous_acceleration) * definition->object.acceleration_scale /
		TICKS_PER_SECOND;
	if (note->explosion)
		note->speed *= PIN(damage->scale, 0.f, 1.f);
	if (!(note->speed >= 0.f) || !ragdoll_finite(&note->origin))
	{
		note->object_index = NONE;
		return;
	}
	/* (a ragdoll struck: thrown again, awake) */
	ragdoll = ragdoll_of_object(object_index);
	if (ragdoll && (note->explosion || note->melee || note->speed > 0.f))
	{
		real_point3d before[RAGDOLL_MAXIMUM_PARTICLES];

		/* (Jolt's: its particles still, what the blow gives them its parts'
		velocities, ragdoll_jolt_kick) */
		if (ragdoll->jolt != NONE)
		{
			for (index = 0; index < ragdoll->particle_count; index++)
				before[index] = ragdoll->particles[index].previous = ragdoll->particles[index].position;
		}
		if (ragdoll->state == _ragdoll_asleep)
		{
			ragdoll->state = _ragdoll_awake;
			ragdoll->still_ticks = 0;
			ragdoll->awake_ticks = 0;
			ragdoll->woken = ++ragdoll_sequence;
			ragdoll_stats.woken++;
			{
				extern void h2_object_sleep_wake(long object_index);

				h2_object_sleep_wake(object_index);
			}
			for (index = 0; index < ragdoll->particle_count; index++)
				ragdoll->particles[index].previous = ragdoll->particles[index].position;
			if (ragdolls_log_level())
				platform_log("ragdolls: %08lx (%s) woken by a blow", (unsigned long)object_index,
					ragdoll_object_name(object_index));
		}
		ragdoll_apply_note(ragdoll, note, FALSE);
		/* (the whole body thrown as object_damage_aftermath throws it -
		a little upward -, no faster than a body's launch) */
		{
			real_vector3d direction = note->direction;
			real speed = MIN(note->speed, RAGDOLL_LAUNCH_SPEED);

			direction.k += 0.45f;
			if (speed > 0.f && ragdoll_normalize(&direction) > 1e-5f)
			{
				for (index = 0; index < ragdoll->particle_count; index++)
				{
					ragdoll->particles[index].previous.x -= direction.i * speed / RAGDOLL_SUBSTEPS;
					ragdoll->particles[index].previous.y -= direction.j * speed / RAGDOLL_SUBSTEPS;
					ragdoll->particles[index].previous.z -= direction.k * speed / RAGDOLL_SUBSTEPS;
				}
			}
		}
		if (ragdoll->jolt != NONE)
			ragdoll_jolt_kick(ragdoll, before);
	}
}

void ragdolls_tick(
	void)
{
	unsigned long long started;
	short awake = 0, kept = 0;
	short slot, index, starts;
	short cap;

	ragdoll_ticks++;
	if (!ragdolls_enabled())
	{
		/* (set off: every body as the game lays it again) */
		for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
			ragdoll_release(slot, _ragdoll_released_setting);
		ragdoll_pending_count = 0;
		return;
	}
	/* (a revert, a saved game, a new map: the bodies are not these) */
	if (ragdoll_map_generation != halo_map_generation)
	{
		ragdolls_release_all(_ragdoll_released_map);
		ragdoll_map_generation = halo_map_generation;
	}
#ifdef HALO_JOLT
	/* (the world with the level in it made now, not at the first death: a
	level's mesh takes tens of milliseconds) */
	{
		static unsigned long world_generation;
		static short world_structure = NONE;

		if ((world_generation != halo_map_generation || world_structure != global_structure_bsp_index) &&
			ragdoll_h2_rules() && h2_jolt_ragdolls_enabled())
		{
			world_generation = halo_map_generation;
			world_structure = global_structure_bsp_index;
			ragdolls_props_hull_world();
			ragdolls_props_rigid_ragdolls_tick();
		}
	}
#endif
	/* (nothing to do: not even the clock read, a system call on the Vita) */
	for (slot = 0; slot < RAGDOLL_SLOTS && ragdolls[slot].state == _ragdoll_free; slot++)
		;
	if (slot == RAGDOLL_SLOTS && !ragdoll_pending_count)
		return;
	started = vita_host_time_us();
	cap = ragdolls_active_cap_value;

	/* (the cap lowered by the setting: the ones awake longest put to
	sleep) */
	for (;;)
	{
		short oldest = NONE;

		awake = 0;
		for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
		{
			if (ragdolls[slot].state != _ragdoll_awake)
				continue;
			awake++;
			if (oldest == NONE || ragdolls[slot].woken < ragdolls[oldest].woken)
				oldest = slot;
		}
		if (awake <= cap || oldest == NONE)
			break;
		ragdoll_sleep(&ragdolls[oldest], "too many awake");
	}

	/* (the bodies that died, in the order they died: each started once on
	its own, out of a seat, with room among the awake - made by putting to
	sleep one that has fallen a while, the stillest -, else it waits a
	while, its death animation playing, and is started from where that has
	it then) */
	for (index = 0, starts = 0; index < ragdoll_pending_count;)
	{
		struct ragdoll_pending *pending = &ragdoll_pending[index];
		struct object_datum *object = object_try_and_get(pending->object_index);
		struct unit_datum const *unit = (struct unit_datum const *)object;
		boolean done = TRUE;

		if (object && object->object.type == _object_type_biped &&
			TEST_FLAG(object->object.damage_flags, _object_dead_bit) && unit->unit.feign_death_timer <= 0)
		{
			short room;
			boolean rig = ragdoll_rig_for(object) != NULL;

			/* (a Halo 2 body waits as its death animation plays; Halo 2's
			budget, game_loop.cpp function_138fa0: three falling at most for a
			head shot's, two for any other's) */
			if (rig && (!ragdoll_rig_ready(pending->object_index, object) ||
				awake >= (ragdoll_head_shot(pending->object_index, RAGDOLL_HEAD_SHOT_TICKS) ? 3 : 2)))
			{
				if (ragdoll_ticks - pending->tick < RAGDOLL_RIG_PENDING_TICKS)
				{
					index++;
					continue;
				}
				done = TRUE;
				memmove(pending, pending + 1, sizeof(*pending) * (ragdoll_pending_count - index - 1));
				ragdoll_pending_count--;
				continue;
			}
			room = rig || awake < cap ? NONE : ragdoll_room();
			/* (two a tick at most: a grenade's four deaths at once start
			over two ticks, the tick's cost spread) */
			if (starts >= RAGDOLL_STARTS_PER_TICK)
				done = FALSE;
			else if (object->object.parent_object_index == NONE && (awake < cap || room != NONE))
			{
				starts++;
				if (room != NONE)
				{
					ragdoll_sleep(&ragdolls[room], "made room");
					awake--;
				}
				awake += ragdoll_start(pending->object_index, object);
			}
			else if (ragdoll_ticks - pending->tick < RAGDOLL_PENDING_TICKS)
				done = FALSE;
		}
		if (done)
		{
			memmove(pending, pending + 1, sizeof(*pending) * (ragdoll_pending_count - index - 1));
			ragdoll_pending_count--;
		}
		else
			index++;
	}

	/* (the Jolt world stepped this tick, if the props' tick did not) */
	ragdolls_props_jolt_step();
#ifdef HALO_JOLT
	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
	{
		if (ragdolls[slot].state != _ragdoll_free && ragdolls[slot].rig)
		{
			ragdolls_props_rigid_ragdolls_tick();
			ragdolls_props_hull_step();
			break;
		}
	}
#endif
	awake = 0;
	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
	{
		struct ragdoll *ragdoll = &ragdolls[slot];
		struct object_datum *object;
		short reason = _ragdoll_released_gone;

		if (ragdoll->state == _ragdoll_free)
			continue;
		object = ragdoll_body(ragdoll, &reason);
		if (!object)
		{
			ragdoll_release(slot, reason);
			continue;
		}
		/* (asleep, its body moved far by the game - pushed by a vehicle,
		put elsewhere by a script; a blast that strikes it wakes it, as it
		throws the body -: drawn as the game has it again; not while the
		game's body is still flying from the death, thrown further than the
		ragdoll) */
		if (ragdoll->state == _ragdoll_asleep && ragdoll_ticks - ragdoll->started_tick < RAGDOLL_FLIGHT_TICKS)
			ragdoll->body = object->object.position;
		else if (ragdoll->state == _ragdoll_asleep &&
			ragdoll_distance(&ragdoll->body, &object->object.position) > RAGDOLL_BODY_MOVED)
		{
			ragdoll_release(slot, _ragdoll_released_body_moved);
			continue;
		}
		kept++;
#ifdef HALO_JOLT
		/* (a rig asleep that something moving struck: Jolt woke it) */
		if (ragdoll->state == _ragdoll_asleep && ragdoll->jolt != NONE && ragdoll->rig &&
			ragdoll->jolt_generation == physics_jolt_generation() && physics_jolt_ragdoll_active(ragdoll->jolt))
		{
			ragdoll->state = _ragdoll_awake;
			ragdoll->still_ticks = 0;
			ragdoll->awake_ticks = 0;
			ragdoll->woken = ++ragdoll_sequence;
			ragdoll_stats.woken++;
			{
				extern void h2_object_sleep_wake(long object_index);

				h2_object_sleep_wake(ragdoll->object_index);
			}
			if (ragdolls_log_level())
				platform_log("ragdolls: %08lx woken by something moving", (unsigned long)ragdoll->object_index);
		}
#endif
		if (ragdoll->state != _ragdoll_awake)
			continue;
		awake++;
		ragdoll_stats.steps++;
		if (!(ragdoll->jolt != NONE ? ragdoll_jolt_step(ragdoll, object, &reason) : ragdoll_step(ragdoll, object, &reason)))
		{
			ragdoll_release(slot, reason);
			kept--;
		}
	}
	ragdoll_stats.most_awake = MAX(ragdoll_stats.most_awake, awake);
	ragdoll_stats.most_kept = MAX(ragdoll_stats.most_kept, kept);
#ifdef HALO_JOLT
	if (physics_jolt_exists())
	{
		struct physics_jolt_stats jolt;
		short jolt_awake = 0;
		float step_ms;

		for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
			jolt_awake += ragdolls[slot].state == _ragdoll_awake && ragdolls[slot].jolt != NONE;
		physics_jolt_get_stats(&jolt);
		step_ms = jolt.step_ms_total - ragdoll_jolt_cost.last_total_ms;
		ragdoll_jolt_cost.last_total_ms = jolt.step_ms_total;
		if (step_ms >= 0.f && step_ms < 100.f)
		{
			if (jolt_awake)
			{
				ragdoll_jolt_cost.busy_ms += step_ms;
				ragdoll_jolt_cost.busy_ticks++;
				ragdoll_jolt_cost.awake_sum += jolt_awake;
				ragdoll_jolt_cost.most_awake = MAX(ragdoll_jolt_cost.most_awake, jolt_awake);
			}
			else
			{
				ragdoll_jolt_cost.idle_ms += step_ms;
				ragdoll_jolt_cost.idle_ticks++;
			}
		}
	}
#endif
	if (awake)
	{
		unsigned long long elapsed = vita_host_time_us() - started;

		ragdoll_stats.busy_ticks++;
		ragdoll_stats.busy_us += elapsed;
		ragdoll_stats.most_us = MAX(ragdoll_stats.most_us, elapsed);
		ragdoll_stats.window_ticks++;
		ragdoll_stats.window_us += elapsed;
		ragdoll_stats.window_most_us = MAX(ragdoll_stats.window_most_us, elapsed);
	}
	/* (HALO_RAGDOLLS_LOG: the cost, every ten seconds while any is kept) */
	if (ragdolls_log_level() && ragdoll_ticks % (10 * TICKS_PER_SECOND) == 0 && (kept || ragdoll_stats.window_ticks))
	{
		platform_log("ragdolls: %d kept, %d awake; %lu ticks busy in 10 s, %.3f ms a tick on them, at most %.3f; "
			"%lu vectors", (int)kept, (int)awake, ragdoll_stats.window_ticks,
			ragdoll_stats.window_ticks ? (double)ragdoll_stats.window_us / ragdoll_stats.window_ticks / 1000.0 : 0.0,
			(double)ragdoll_stats.window_most_us / 1000.0, ragdoll_stats.rays - ragdoll_stats.window_rays);
		ragdoll_stats.window_ticks = 0;
		ragdoll_stats.window_us = ragdoll_stats.window_most_us = 0;
		ragdoll_stats.window_rays = ragdoll_stats.rays;
	}
}

/* ---------- the render's poses */

/* (h2_render_nodes.c) a body with a ragdoll of its own: O(1), for every
biped's node compute (ragdolls_object_has_pose's props part walks the
swinging props: a biped is never one) */
boolean ragdolls_object_ragdolled(
	long object_index)
{
	return ragdoll_of_object(object_index) != NULL;
}

boolean ragdolls_object_has_pose(
	long object_index)
{
	/* (a moving physics prop too: its poses copied, ragdolls_props.c) */
	return ragdoll_of_object(object_index) != NULL || ragdolls_props_object_moving(object_index);
}

/* (Halo 2's object sleep, h2_object_sleep.c: a dead biped is woken while
its havok bodies are active (0xbc5e0 clears physics_disabled) - here, while
its ragdoll is awake; a kept one asleep holds its pose with no update) */
boolean ragdolls_object_awake(
	long object_index)
{
	struct ragdoll const *ragdoll = ragdoll_of_object(object_index);

	return (ragdoll && ragdoll->state == _ragdoll_awake) || ragdolls_props_object_moving(object_index);
}

boolean ragdolls_pose_override(
	long object_index,
	real_matrix4x3 *matrices,
	short node_count,
	real_point3d *center,
	real *radius)
{
	struct ragdoll const *ragdoll = ragdoll_of_object(object_index);

	if (!ragdoll)
		return ragdolls_props_pose_override(object_index, matrices, node_count);
	if (ragdoll->node_count != node_count)
		return FALSE;
	ragdoll_stats.copied++;
	memcpy(matrices, ragdoll->pose, node_count * sizeof(real_matrix4x3));
	/* (the detail level, the lighting's and fog's centroid: the drawn
	body's) */
	*center = ragdoll->center;
	*radius = ragdoll->radius;
	return TRUE;
}

real_matrix4x3 *ragdolls_live_node_matrices(
	long object_index)
{
	struct ragdoll *ragdoll = ragdoll_of_object(object_index);

	if (!ragdoll)
		return ragdolls_props_live_node_matrices(object_index);
	ragdoll_stats.read_live++;
	return ragdoll->pose;
}

boolean ragdolls_live_bounding_sphere(
	long object_index,
	real_point3d *center,
	real *radius)
{
	struct ragdoll const *ragdoll = ragdoll_of_object(object_index);

	if (!ragdoll)
		return FALSE;
	*center = ragdoll->center;
	*radius = ragdoll->radius;
	return TRUE;
}

/* the ragdolls kept, their spheres and the clusters their middles are in
(the tick's thread copying the poses, or the render with no tick
running): the render draws one in a cluster it draws, wherever the game
has its body (render_interpolation.c) */
short ragdolls_drawn_list(
	long *objects,
	real_point3d *centers,
	real *radii,
	short *clusters,
	short maximum)
{
	short slot, count = 0;

	for (slot = 0; slot < RAGDOLL_SLOTS && count < maximum; slot++)
	{
		struct ragdoll const *ragdoll = &ragdolls[slot];

		if (ragdoll->state == _ragdoll_free || ragdoll->map_generation != halo_map_generation ||
			ragdoll->drawn_cluster == NONE)
		{
			continue;
		}
		objects[count] = ragdoll->object_index;
		centers[count] = ragdoll->center;
		radii[count] = ragdoll->radius;
		clusters[count] = ragdoll->drawn_cluster;
		count++;
	}
	return count;
}

/* ---------- tests */

/* the living characters nearest the first local player's unit, not a
player's, within range: at most count, nearest first */
static short ragdoll_test_targets(
	long *targets,
	short count,
	real range,
	long *player_index_reference)
{
	long player_index = local_player_get_player_index(0);
	struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
	struct object_datum *unit = player && player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;
	long candidates[64];
	real distances[64];
	struct object_iterator iterator;
	struct object_datum *object;
	short candidate_count = 0;
	short found;

	*player_index_reference = player_index;
	if (!unit || count <= 0)
		return 0;
	object_iterator_new(&iterator, _object_mask_biped, 0);
	while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL &&
		candidate_count < (short)NUMBEROF(candidates))
	{
		struct unit_datum const *other = (struct unit_datum const *)object;
		real distance = ragdoll_distance(&object->object.position, &unit->object.position);

		/* (other players' too on a Halo 2 level: its multiplayer has no
		characters but players and bots) */
		if (iterator.index == player->unit_index || (other->unit.player_index != NONE && !h2_player_physics_level_fast()) ||
			TEST_FLAG(object->object.damage_flags, _object_dead_bit) || object->object.parent_object_index != NONE ||
			distance > range)
		{
			continue;
		}
		candidates[candidate_count] = iterator.index;
		distances[candidate_count] = distance;
		candidate_count++;
	}
	/* (the nearest first) */
	for (found = 0; found < count && found < candidate_count; found++)
	{
		short nearest = found, index;

		for (index = (short)(found + 1); index < candidate_count; index++)
		{
			if (distances[index] < distances[nearest])
				nearest = index;
		}
		targets[found] = candidates[nearest];
		candidates[nearest] = candidates[found];
		distances[nearest] = distances[found];
	}
	return found;
}

static void ragdoll_test_check(
	void)
{
	short slot, index;
	short kept = 0, awake = 0, particles = 0, outside = 0, not_a_number = 0, hinges = 0, wrong = 0;
	real farthest = 0.f;

	for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
	{
		struct ragdoll const *ragdoll = &ragdolls[slot];
		struct object_datum *object;

		if (ragdoll->state == _ragdoll_free || !ragdoll_of_object(ragdoll->object_index))
			continue;
		kept++;
		awake += ragdoll->state == _ragdoll_awake;
		object = object_try_and_get(ragdoll->object_index);
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			real_point3d const *p = &ragdoll->particles[index].position;

			particles++;
			if (!ragdoll_finite(p))
			{
				not_a_number++;
				continue;
			}
			if (collision_test_point(RAGDOLL_SOLID_FLAGS, p, NONE))
			{
				outside++;
				platform_log("ragdolls check: solid: %08lx (%s) %s, %ld ticks: particle %d (node %d, %s) at %.3f %.3f %.3f",
					(unsigned long)ragdoll->object_index, ragdoll_object_name(ragdoll->object_index),
					ragdoll->state == _ragdoll_awake ? "awake" : "asleep", ragdoll->age, (int)index,
					(int)ragdoll->particles[index].node_index, ragdoll->particles[index].collides ? "tested" : "near its centre",
					(double)p->x, (double)p->y, (double)p->z);
			}
		}
		for (index = 0; index < ragdoll->node_count; index++)
		{
			if (!ragdoll_finite(&ragdoll->pose[index].position) || !ragdoll_finite((real_point3d const *)&ragdoll->pose[index].forward))
				not_a_number++;
		}
		/* (a hinge bent the wrong way more than 10 degrees, or 20 out of
		its plane) */
		for (index = 0; index < ragdoll->particle_count; index++)
		{
			struct ragdoll_particle const *joint = &ragdoll->particles[index];
			real_vector3d axis, above, below, side;

			if (!joint->hinge)
				continue;
			hinges++;
			ragdoll_rotate(&ragdoll->particles[joint->parent].delta, &joint->hinge_axis, &axis);
			ragdoll_between(&ragdoll->particles[joint->parent].position, &joint->position, &above);
			ragdoll_between(&joint->position, &ragdoll->particles[joint->child].position, &below);
			ragdoll_normalize(&above);
			ragdoll_normalize(&below);
			ragdoll_cross(&above, &below, &side);
			if (ragdoll_dot(&side, &axis) < -0.174f || ragdoll_dot(&below, &axis) > 0.342f ||
				ragdoll_dot(&below, &axis) < -0.342f)
			{
				wrong++;
				platform_log("ragdolls check: hinge: %08lx (%s) %s, %ld ticks: particle %d (node %d) bent %.3f, out of its plane %.3f",
					(unsigned long)ragdoll->object_index, ragdoll_object_name(ragdoll->object_index),
					ragdoll->state == _ragdoll_awake ? "awake" : "asleep", ragdoll->age, (int)index, (int)joint->node_index,
					(double)ragdoll_dot(&side, &axis), (double)ragdoll_dot(&below, &axis));
			}
		}
		if (object)
		{
			real_matrix4x3 const *live = (real_matrix4x3 const *)object_header_block_get(ragdoll->object_index,
				&object->object.node_matrices);
			real distance = ragdoll_distance(&ragdoll->particles[0].position, &live[ragdoll->particles[0].node_index].position);

			farthest = MAX(farthest, distance);
			if (distance > RAGDOLL_TETHER)
			{
				platform_log("ragdolls check: far: %08lx (%s) %s, %ld ticks: its root at %.3f %.3f %.3f, its body at %.3f %.3f %.3f",
					(unsigned long)ragdoll->object_index, ragdoll_object_name(ragdoll->object_index),
					ragdoll->state == _ragdoll_awake ? "awake" : "asleep", ragdoll->age,
					(double)ragdoll->particles[0].position.x, (double)ragdoll->particles[0].position.y,
					(double)ragdoll->particles[0].position.z, (double)object->object.position.x,
					(double)object->object.position.y, (double)object->object.position.z);
			}
		}
	}
	platform_log("ragdolls check: %d kept, %d awake, %d particles, %d in solid structure, %d not a number, "
		"farthest from its body's root %.3f, %d of %d hinges bent the wrong way", (int)kept, (int)awake, (int)particles,
		(int)outside, (int)not_a_number, (double)farthest, (int)wrong, (int)hinges);
}

/* (a test) the object's collision model's material with the head's flag */
static short ragdoll_test_head_material(
	struct object_datum const *object)
{
	struct object_definition const *definition = object_definition_get(object->definition_index);
	struct collision_model const *model;
	short index;

	if (definition->object.collision_model.index == NONE)
		return NONE;
	model = collision_model_definition_get(definition->object.collision_model.index);
	for (index = 0; index < model->resistance.materials.count; index++)
	{
		if (TEST_FLAG(TAG_BLOCK_GET_ELEMENT(&model->resistance.materials, index, struct damage_resistance_material)->flags, 0))
			return index;
	}
	return NONE;
}

/* (a test) the death animation whose name holds text put on the object from its
first frame */
static void ragdoll_test_death_animation(
	struct object_datum *object,
	char const *text)
{
	struct object_definition *definition = object_definition_get(object->definition_index);
	struct animation_graph const *graph;
	short index;

	if (definition->object.animation_graph.index == NONE)
		return;
	graph = animation_graph_definition_get(definition->object.animation_graph.index);
	for (index = 0; index < graph->animations.count; index++)
	{
		if (strstr(TAG_BLOCK_GET_ELEMENT(&graph->animations, index, struct animation)->name, text))
		{
			object->object.animation.state.index = index;
			object->object.animation.state.frame_index = 0;
			platform_log("ragdolls test: death animation %d '%s'", (int)index,
				TAG_BLOCK_GET_ELEMENT(&graph->animations, index, struct animation)->name);
			return;
		}
	}
	platform_log("ragdolls test: no animation '%s'", text);
}

void ragdolls_test_command(
	char const *arguments)
{
	char word[16] = "";
	int count = 3;
	float range = 10.f;
	/* ("shoot"/"headshot": the bullet's damage tag's name holds this) */
	char bullet[48] = "";
	/* ("soft": a kill by the bullet alone on a body nearly gone, a soft kill as
	a real one is; a 5th word: the death animation so named played, the tag
	build's pick) */
	char death[48] = "";
	boolean headshot, soft;

	if (!arguments)
		return;
	sscanf(arguments, " %15s %d %f %47s %47s", word, &count, &range, bullet, death);
	/* (a tag's name has spaces: + for them) */
	{
		char *space;

		while ((space = strchr(bullet, '+')) != NULL)
			*space = ' ';
	}
	headshot = !strcmp(word, "headshot");
	soft = !strcmp(word, "soft");
	if (headshot || soft)
		strcpy(word, "shoot");
	/* ("@ragdoll props ...": the physics props', ragdolls_props.c) */
	if (!strcmp(word, "props"))
	{
		ragdolls_props_test_command(strstr(arguments, "props") + 5);
		return;
	}
	/* ("slopes [ ] range": where the ground near the first local player slopes
	40-65 degrees, a body's test) */
	if (!strcmp(word, "slopes"))
	{
		long player_index = local_player_get_player_index(0);
		struct object_datum *unit = player_index != NONE ? object_try_and_get(player_get(player_index)->unit_index) : NULL;
		float x, y;

		if (!unit)
			return;
		for (x = -range; x <= range; x += 0.5f)
		{
			for (y = -range; y <= range; y += 0.5f)
			{
				real_point3d at = unit->object.position;
				real_vector3d down = { 0.f, 0.f, -60.f };
				struct collision_result collision;

				at.x += x;
				at.y += y;
				at.z += 30.f;
				if (collision_test_vector(RAGDOLL_COLLISION_FLAGS, &at, &down, NONE, &collision) &&
					collision.plane.n.k < 0.77f && collision.plane.n.k > 0.42f)
				{
					platform_log("ragdolls slope: %.2f %.2f %.2f: %.0f degrees", (double)collision.point.x, (double)collision.point.y,
						(double)collision.point.z, (double)(acosf(collision.plane.n.k) * 57.29578f));
				}
			}
		}
		return;
	}
	/* ("self": the first local player's unit killed, to see its look's body) */
	if (!strcmp(word, "self"))
	{
		long player_index = local_player_get_player_index(0);

		if (player_index != NONE && player_get(player_index)->unit_index != NONE)
			unit_kill(player_get(player_index)->unit_index);
		return;
	}
	if (!strcmp(word, "stats"))
	{
		short slot, kept = 0, awake = 0;
		unsigned long released = 0;

		if (ragdoll_jolt_cost.busy_ticks || ragdoll_jolt_cost.idle_ticks)
		{
			platform_log("ragdolls jolt: %lu ticks with Jolt ragdolls awake (%.2f awake on average, most %d): its world's "
				"step %.3f ms a tick; %lu ticks with none: %.3f ms", ragdoll_jolt_cost.busy_ticks,
				ragdoll_jolt_cost.busy_ticks ? (double)ragdoll_jolt_cost.awake_sum / ragdoll_jolt_cost.busy_ticks : 0.0,
				(int)ragdoll_jolt_cost.most_awake,
				ragdoll_jolt_cost.busy_ticks ? (double)ragdoll_jolt_cost.busy_ms / ragdoll_jolt_cost.busy_ticks : 0.0,
				ragdoll_jolt_cost.idle_ticks, ragdoll_jolt_cost.idle_ticks ?
					(double)ragdoll_jolt_cost.idle_ms / ragdoll_jolt_cost.idle_ticks : 0.0);
		}

		for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
		{
			if (ragdolls[slot].state == _ragdoll_free || !ragdoll_of_object(ragdolls[slot].object_index))
				continue;
			kept++;
			awake += ragdolls[slot].state == _ragdoll_awake;
		}
		for (slot = 0; slot < NUMBER_OF_RAGDOLL_RELEASE_REASONS; slot++)
			released += ragdoll_stats.released[slot];
		platform_log("ragdolls stats: %d kept, %d awake (most %d kept, %d awake, cap %d); %lu started, %lu not made, "
			"%lu asleep, %lu woken, %lu let go (%lu replaced, %lu game state replaced, %lu gone, %lu alive, "
			"%lu setting); %lu busy ticks, %.3f ms a tick, at most %.3f; %lu vectors, %lu point tests; "
			"%lu brought out of solid at the start, %lu back from solid, %lu not a number; "
			"poses drawn: %lu copied with the tick's, %lu read; %lu steps, %.3f ms a start",
			(int)kept, (int)awake, (int)ragdoll_stats.most_kept, (int)ragdoll_stats.most_awake,
			(int)ragdolls_active_cap_value, ragdoll_stats.started, ragdoll_stats.rejected, ragdoll_stats.slept,
			ragdoll_stats.woken, released, ragdoll_stats.released[_ragdoll_released_replaced],
			ragdoll_stats.released[_ragdoll_released_map], ragdoll_stats.released[_ragdoll_released_gone],
			ragdoll_stats.released[_ragdoll_released_alive], ragdoll_stats.released[_ragdoll_released_setting],
			ragdoll_stats.busy_ticks,
			ragdoll_stats.busy_ticks ? (double)ragdoll_stats.busy_us / ragdoll_stats.busy_ticks / 1000.0 : 0.0,
			(double)ragdoll_stats.most_us / 1000.0, ragdoll_stats.rays, ragdoll_stats.point_tests,
			ragdoll_stats.start_fixed, ragdoll_stats.solid_reverts, ragdoll_stats.not_a_number, ragdoll_stats.copied,
			ragdoll_stats.read_live, ragdoll_stats.steps,
			ragdoll_stats.started ? (double)ragdoll_stats.start_us / ragdoll_stats.started / 1000.0 : 0.0);
	}
	else if (!strcmp(word, "check"))
		ragdoll_test_check();
	/* (a ragdoll's pose, node by node, and its particles: slot count) */
	else if (!strcmp(word, "nodes") && VALID_INDEX(count, RAGDOLL_SLOTS) && ragdolls[count].state != _ragdoll_free)
	{
		struct ragdoll const *ragdoll = &ragdolls[count];
		short index;

		for (index = 0; index < ragdoll->node_count; index++)
		{
			real_matrix4x3 const *m = &ragdoll->pose[index];

			platform_log("ragdolls nodes: %08lx node %d (particle %d) at %.3f %.3f %.3f scale %.3f forward %.3f %.3f %.3f up %.3f %.3f %.3f",
				(unsigned long)ragdoll->object_index, (int)index, (int)ragdoll->node_particle[index], (double)m->position.x,
				(double)m->position.y, (double)m->position.z, (double)m->scale, (double)m->forward.i, (double)m->forward.j,
				(double)m->forward.k, (double)m->up.i, (double)m->up.j, (double)m->up.k);
		}
	}
	/* (where each is: a camera put to look at one, @camera) */
	else if (!strcmp(word, "where"))
	{
		short slot;

		for (slot = 0; slot < RAGDOLL_SLOTS; slot++)
		{
			struct ragdoll const *ragdoll = &ragdolls[slot];
			struct object_datum *object;

			if (ragdoll->state == _ragdoll_free || !ragdoll_of_object(ragdoll->object_index))
				continue;
			object = object_try_and_get(ragdoll->object_index);
			platform_log("ragdolls where: %08lx (%s) %s at %.3f %.3f %.3f, its body at %.3f %.3f %.3f (%s, %s)",
				(unsigned long)ragdoll->object_index, ragdoll_object_name(ragdoll->object_index),
				ragdoll->state == _ragdoll_awake ? "awake" : "asleep", (double)ragdoll->center.x,
				(double)ragdoll->center.y, (double)ragdoll->center.z, object ? (double)object->object.position.x : 0.0,
				object ? (double)object->object.position.y : 0.0, object ? (double)object->object.position.z : 0.0,
				TEST_FLAG(object_header_get(ragdoll->object_index)->flags, _object_header_active_bit) ? "active" : "inactive",
				object && TEST_FLAG(object->object.flags, _object_invisible_bit) ? "invisible" : "visible");
		}
	}
	else if (!strcmp(word, "boom") || !strcmp(word, "kill") || !strcmp(word, "punch") || !strcmp(word, "shoot"))
	{
		long targets[RAGDOLL_SLOTS * 2];
		long player_index;
		short found = ragdoll_test_targets(targets, (short)PIN(count, 0, (int)NUMBEROF(targets)), range,
			&player_index);
		long effect = NONE;
		short index;

		if (!strcmp(word, "punch"))
		{
			struct tag_iterator tags;
			long tag_index;

			/* (a melee damage effect: one named so first) */
			tag_iterator_new(&tags, DAMAGE_EFFECT_DEFINITION_TAG);
			while ((tag_index = tag_iterator_next(&tags)) != NONE)
			{
				if (damage_effect_definition_get(tag_index)->damage.category != RAGDOLL_DAMAGE_CATEGORY_MELEE)
					continue;
				if (strstr(tag_get_name(tag_index), "melee"))
				{
					effect = tag_index;
					break;
				}
				if (effect == NONE)
					effect = tag_index;
			}
		}
		else if (!strcmp(word, "shoot"))
		{
			struct tag_iterator tags;
			long tag_index;

			/* (an assault rifle bullet, else any bullet) */
			tag_iterator_new(&tags, DAMAGE_EFFECT_DEFINITION_TAG);
			while ((tag_index = tag_iterator_next(&tags)) != NONE)
			{
				char const *name = tag_get_name(tag_index);
				struct damage_effect_definition const *definition = damage_effect_definition_get(tag_index);

				if (bullet[0])
				{
					if (strstr(name, bullet) && (!(soft || headshot) || strstr(name, "bullet")) && (ragdoll_h2_rules() || (definition->damage.category != RAGDOLL_DAMAGE_CATEGORY_MELEE &&
						definition->cutoff_radius <= 0.f)))
					{
						effect = tag_index;
						break;
					}
					continue;
				}
				if (definition->damage.category == RAGDOLL_DAMAGE_CATEGORY_MELEE || definition->cutoff_radius > 0.f ||
					!strstr(name, "bullet"))
				{
					continue;
				}
				if (strstr(name, "assault rifle"))
				{
					effect = tag_index;
					break;
				}
				if (effect == NONE)
					effect = tag_index;
			}
		}
		else if (!strcmp(word, "boom"))
		{
			struct tag_iterator tags;
			long tag_index;

			/* (a frag grenade's explosion, else any explosion) */
			tag_iterator_new(&tags, DAMAGE_EFFECT_DEFINITION_TAG);
			while ((tag_index = tag_iterator_next(&tags)) != NONE)
			{
				char const *name = tag_get_name(tag_index);

				if (strstr(name, bullet[0] ? bullet : "frag grenade\\explosion"))
				{
					effect = tag_index;
					break;
				}
				if (effect == NONE && strstr(name, "explosion") &&
					damage_effect_definition_get(tag_index)->cutoff_radius > 0.f)
				{
					effect = tag_index;
				}
			}
		}
		for (index = 0; index < found; index++)
		{
			struct object_datum *target = object_try_and_get(targets[index]);

			if (!target)
				continue;
			if (effect != NONE && (!strcmp(word, "punch") || !strcmp(word, "shoot")))
			{
				struct damage_data damage;
				struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;
				struct object_datum *puncher = player && player->unit_index != NONE ?
					object_try_and_get(player->unit_index) : NULL;

				damage_data_new(&damage, effect);
				/* (at its chest - "headshot": its head -, from the player:
				lethal) */
				damage.origin = target->object.position;
				damage.origin.z += 0.2f;
				if (headshot)
				{
					struct object_marker marker;

					if (object_get_marker_by_name(targets[index], "head", &marker, 1) > 0)
						damage.origin = marker.matrix.position;
				}
				damage.epicenter = damage.origin;
				if (puncher)
				{
					damage.direction.i = target->object.position.x - puncher->object.position.x;
					damage.direction.j = target->object.position.y - puncher->object.position.y;
					damage.direction.k = 0.f;
					damage.owner_player_index = player_index;
					damage.owner_object_index = player->unit_index;
					damage.owner_team_index = (short)player->team_index;
				}
				else
				{
					damage.direction = *global_forward3d;
				}
				ragdoll_normalize(&damage.direction);
				scenario_location_from_point(&damage.location, &damage.origin);
				damage.scale = 1.f;
				damage.multiplier = 100.f;
				/* (the path a real shot takes: shields gone, a bullet's own
				damage, the head's material when it is on the head) */
				if (soft || headshot)
				{
					target->object.shield_vitality = 0.f;
					damage.multiplier = 1.f;
				}
				if (soft)
					target->object.body_vitality = 0.02f;
				platform_log("ragdolls test: %s %s %08lx (%s)", tag_get_name(effect),
					!strcmp(word, "punch") ? "punches" : "shoots", (unsigned long)targets[index],
					ragdoll_object_name(targets[index]));
				object_cause_damage(&damage, targets[index], NONE, NONE, headshot ? ragdoll_test_head_material(target) : NONE, NULL);
				if (death[0])
					ragdoll_test_death_animation(target, death);
			}
			else if (effect != NONE)
			{
				struct damage_data damage;
				struct player_datum *player = player_index != NONE ? player_get(player_index) : NULL;

				damage_data_new(&damage, effect);
				/* (Halo 2's shields: strong enough to kill) */
				if (ragdoll_h2_rules())
					damage.multiplier = 8.f;
				/* (at its feet, a little beside it) */
				damage.origin = target->object.position;
				damage.origin.x += ragdoll_h2_rules() ? 0.f : 0.15f;
				damage.origin.y += ragdoll_h2_rules() ? -1.f : 0.1f;
				damage.origin.z += ragdoll_h2_rules() ? 0.5f : 0.05f;
				damage.epicenter = damage.origin;
				scenario_location_from_point(&damage.location, &damage.origin);
				damage.scale = 1.f;
				if (player)
				{
					damage.owner_player_index = player_index;
					damage.owner_object_index = player->unit_index;
					damage.owner_team_index = (short)player->team_index;
				}
				platform_log("ragdolls test: %s at %.2f %.2f %.2f beside %08lx (%s)", tag_get_name(effect),
					(double)damage.origin.x, (double)damage.origin.y, (double)damage.origin.z,
					(unsigned long)targets[index], ragdoll_object_name(targets[index]));
				area_of_effect_cause_damage(&damage, NONE);
			}
			else
			{
				platform_log("ragdolls test: %08lx (%s) killed", (unsigned long)targets[index],
					ragdoll_object_name(targets[index]));
				damage_kill_object_for_player(targets[index], player_index);
			}
		}
		platform_log("ragdolls test: %s, %d of %d within %.1f", word, (int)found, count, (double)range);
	}
	else
		platform_log("ragdolls test: unknown \"%s\" (boom, punch, kill, stats, check, where)", arguments);
}

/* ---------- the solver lent to the physics props (ragdolls_solver.h,
ragdolls_props.c): the same particles, planes and rigid fit as the
ragdolls', each caller's own state */

void ragdolls_solver_extract_rotation(
	real_vector3d const a[3],
	real q[4],
	short iterations)
{
	ragdoll_extract_rotation(a, q, iterations);
}

void ragdolls_solver_rotation_from_quaternion(
	real const q[4],
	struct ragdoll_rotation *r)
{
	ragdoll_rotation_from_quaternion(q, r);
}

void ragdolls_solver_rotate(
	struct ragdoll_rotation const *r,
	real_vector3d const *v,
	real_vector3d *result)
{
	ragdoll_rotate(r, v, result);
}

boolean ragdolls_solver_plane_keep(
	struct ragdoll_particle *particle,
	real_vector3d const *normal,
	real d,
	struct ragdolls_solver_friction const *friction)
{
	return ragdoll_plane_keep_with(particle, normal, d, friction->static_share, friction->kinetic_share);
}

void ragdolls_solver_keep_planes(
	struct ragdoll_particle *particle,
	struct ragdolls_solver_friction const *friction)
{
	short plane;

	for (plane = 0; plane < RAGDOLL_PLANES; plane++)
	{
		if (particle->planes[plane].ticks > 0 &&
			ragdoll_plane_keep_with(particle, &particle->planes[plane].normal, particle->planes[plane].d,
				friction->static_share, friction->kinetic_share))
		{
			particle->planes[plane].ticks = RAGDOLL_PLANE_TICKS;
		}
	}
}

void ragdolls_solver_solve_planes(
	struct ragdoll_particle *particle)
{
	short plane;

	for (plane = 0; plane < RAGDOLL_PLANES; plane++)
	{
		struct ragdoll_plane const *touched = &particle->planes[plane];
		real distance;

		if (touched->ticks <= 0)
			continue;
		distance = ragdoll_dot(&touched->normal, (real_vector3d const *)&particle->position) - touched->d;
		if (distance < particle->radius)
		{
			ragdoll_move(&particle->position, &touched->normal, particle->radius - distance);
			particle->pushed += particle->radius - distance;
		}
	}
}

void ragdolls_solver_plane_remember(
	struct ragdoll_particle *particle,
	real_vector3d const *normal,
	real_point3d const *point)
{
	ragdoll_plane_remember(particle, normal, point);
}

boolean ragdolls_solver_collide_particle(
	struct ragdoll_particle *particle,
	unsigned long flags,
	long ignore_object,
	struct ragdolls_solver_friction const *friction,
	long *object_met)
{
	return ragdoll_collide_particle(particle, flags, ignore_object, friction->static_share, friction->kinetic_share,
		object_met);
}

/* ---------- Halo 2's area damage distance (damage.c) */

/* a point of the body's frame (its node's) in the world */
static void ragdoll_h2_node_point(
	real_matrix4x3 const *node,
	real const local[3],
	real_point3d *out)
{
	out->x = node->position.x + node->scale * (local[0] * node->forward.i + local[1] * node->left.i + local[2] * node->up.i);
	out->y = node->position.y + node->scale * (local[0] * node->forward.j + local[1] * node->left.j + local[2] * node->up.j);
	out->z = node->position.z + node->scale * (local[0] * node->forward.k + local[1] * node->left.k + local[2] * node->up.k);
}

boolean ragdolls_h2_closest_point(
	long object_index,
	real_point3d const *origin,
	real_point3d *point)
{
	struct object_datum *object = object_try_and_get_and_verify_type(object_index, _object_mask_biped);
	struct h2_jolt_ragdoll_rig const *rig;
	struct object_definition *definition;
	struct model const *model;
	real_matrix4x3 const *matrices;
	short node_count, index, node;
	real best = 0.f;
	boolean found = FALSE;

	if (!object || !ragdoll_h2_rules() || (rig = h2_jolt_ragdoll_rig_of(object->definition_index)) == NULL)
		return FALSE;
	definition = object_definition_get(object->definition_index);
	if (definition->object.model.index == NONE)
		return FALSE;
	model = model_definition_get(definition->object.model.index);
	matrices = (real_matrix4x3 const *)object_header_block_get(object_index, &object->object.node_matrices);
	node_count = (short)MIN(model->nodes.count, (long)(object->object.node_matrices.size / sizeof(real_matrix4x3)));
	if (!matrices)
		return FALSE;
	for (index = 0; index < rig->body_count; index++)
	{
		struct h2_jolt_ragdoll_body const *body = &rig->bodies[index];
		real_matrix4x3 const *matrix;
		real_point3d surface;
		real signed_distance;

		for (node = 0; node < node_count; node++)
		{
			if (!strcmp(TAG_BLOCK_GET_ELEMENT(&model->nodes, node, struct model_node)->name, body->node_name))
				break;
		}
		/* (a body of no node of ours: no shape here; the bounding centre) */
		if (node == node_count)
			return FALSE;
		matrix = &matrices[node];
		if (!body->box)
		{
			/* (a pill: the nearest point of its segment, then its surface that
			way - inside it too, as Havok's closest points give a penetration) */
			real_point3d bottom, top, nearest;
			real_vector3d axis, to_origin, out;
			real length_squared, along, length;

			ragdoll_h2_node_point(matrix, body->bottom, &bottom);
			ragdoll_h2_node_point(matrix, body->top, &top);
			vector_from_points3d(&bottom, &top, &axis);
			vector_from_points3d(&bottom, origin, &to_origin);
			length_squared = dot_product3d(&axis, &axis);
			along = length_squared > 0.f ? PIN(dot_product3d(&to_origin, &axis) / length_squared, 0.f, 1.f) : 0.f;
			nearest.x = bottom.x + axis.i * along;
			nearest.y = bottom.y + axis.j * along;
			nearest.z = bottom.z + axis.k * along;
			vector_from_points3d(&nearest, origin, &out);
			length = magnitude3d(&out);
			if (length > 0.0001f)
			{
				real r = body->radius * matrix->scale / length;

				surface.x = nearest.x + out.i * r;
				surface.y = nearest.y + out.j * r;
				surface.z = nearest.z + out.k * r;
			}
			else
			{
				surface = nearest;
				surface.z += body->radius * matrix->scale;
			}
			signed_distance = length - body->radius * matrix->scale;
		}
		else
		{
			/* (a box: the origin in its frame, held to its half extents; on
			the nearest face from inside) */
			real_vector3d relative;
			real local[3], d[3], clamped[3];
			real inside = 1.e9f;
			int a, nearest_face = 0;
			boolean is_inside = TRUE;
			real_point3d centre;

			ragdoll_h2_node_point(matrix, body->box_centre, &centre);
			vector_from_points3d(&centre, origin, &relative);
			/* (into the node's frame, then the box's axes) */
			local[0] = dot_product3d(&relative, &matrix->forward) / (matrix->scale > 0.f ? matrix->scale : 1.f);
			local[1] = dot_product3d(&relative, &matrix->left) / (matrix->scale > 0.f ? matrix->scale : 1.f);
			local[2] = dot_product3d(&relative, &matrix->up) / (matrix->scale > 0.f ? matrix->scale : 1.f);
			for (a = 0; a < 3; a++)
			{
				d[a] = local[0] * body->box_axes[3 * a] + local[1] * body->box_axes[3 * a + 1] + local[2] * body->box_axes[3 * a + 2];
				clamped[a] = PIN(d[a], -body->half[a], body->half[a]);
				if (clamped[a] != d[a])
					is_inside = FALSE;
				if (body->half[a] - fabsf(d[a]) < inside)
				{
					inside = body->half[a] - fabsf(d[a]);
					nearest_face = a;
				}
			}
			if (is_inside)
			{
				clamped[nearest_face] = d[nearest_face] < 0.f ? -body->half[nearest_face] : body->half[nearest_face];
				signed_distance = -inside * matrix->scale;
			}
			else
			{
				real squared = 0.f;

				for (a = 0; a < 3; a++)
					squared += (d[a] - clamped[a]) * (d[a] - clamped[a]);
				signed_distance = sqrtf(squared) * matrix->scale;
			}
			{
				real box_local[3];

				for (a = 0; a < 3; a++)
					box_local[a] = body->box_centre[a] + clamped[0] * body->box_axes[a] + clamped[1] * body->box_axes[3 + a] +
						clamped[2] * body->box_axes[6 + a];
				ragdoll_h2_node_point(matrix, box_local, &surface);
			}
		}
		/* (the body nearest - most within - wins, unknown_183910.cpp
		function_183910's least distance) */
		if (!found || signed_distance < best)
		{
			best = signed_distance;
			*point = surface;
			found = TRUE;
		}
	}
	return found;
}
