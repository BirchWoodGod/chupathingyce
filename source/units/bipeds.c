/*
BIPEDS.C

symbols in this file:
0018FFD0 0010:
	_animation_left_foot_frame_index (0000)
0018FFE0 0010:
	_animation_right_foot_frame_index (0000)
0018FFF0 0010:
	_bipeds_initialize (0000)
00190000 0010:
	_bipeds_initialize_for_new_map (0000)
00190010 0010:
	_bipeds_dispose_from_old_map (0000)
00190020 0010:
	_bipeds_dispose (0000)
00190030 0030:
	_biped_place (0000)
00190060 0010:
	_biped_delete (0000)
00190070 0060:
	_biped_reset (0000)
001900D0 0030:
	_biped_disconnect_from_structure_bsp (0000)
00190100 00c0:
	_biped_get_physics_pill (0000)
001901C0 0020:
	_biped_stop_melee_attack (0000)
001901E0 0080:
	_biped_start_limp_body_physics (0000)
00190260 0050:
	_biped_stop_limp_body_physics (0000)
001902B0 00f0:
	_code_001902b0 (0000)
001903A0 00b0:
	_code_001903a0 (0000)
00190450 01d0:
	_code_00190450 (0000)
00190620 0050:
	_biped_flying_through_air (0000)
00190670 0110:
	_code_00190670 (0000)
00190780 0110:
	_code_00190780 (0000)
00190890 0060:
	_biped_adjust_placement (0000)
001908F0 00c0:
	_biped_export_function_values (0000)
001909B0 01a0:
	_biped_get_sight_position (0000)
00190B50 0150:
	_biped_get_autoaim_pill (0000)
00190CA0 04d0:
	_biped_fix_position (0000)
00191170 0110:
	_biped_render_debug (0000)
00191280 0180:
	_biped_find_ground_surface (0000)
00191400 0030:
	_biped_approximate_surface_index (0000)
00191430 01c0:
	_biped_find_pathfinding_surface_index (0000)
001915F0 00f0:
	_biped_exit_seat_end (0000)
001916E0 0140:
	_code_001916e0 (0000)
00191820 01b0:
	_code_00191820 (0000)
001919D0 0130:
	_code_001919d0 (0000)
00191B00 01b0:
	_code_00191b00 (0000)
00191CB0 01a0:
	_code_00191cb0 (0000)
00191E50 0220:
	_biped_find_nearby_support_surface (0000)
00192070 0100:
	_biped_verify_object_vectors (0000)
00192170 0160:
	_code_00192170 (0000)
001922D0 00b0:
	_code_001922d0 (0000)
00192380 0080:
	_code_00192380 (0000)
00192400 0200:
	_code_00192400 (0000)
00192600 01b0:
	_biped_build_flying_axes (0000)
001927B0 1500:
	_code_001927b0 (0000)
00193CB0 0550:
	_biped_snap_facing (0000)
00194200 00c0:
	_biped_new (0000)
001942C0 0020:
	_biped_preprocess_node_orientations (0000)
001942E0 01e0:
	_biped_accelerate (0000)
001944C0 06b0:
	_code_001944c0 (0000)
00194B70 0ff0:
	_code_00194b70 (0000)
00195B60 00d0:
	_code_00195b60 (0000)
00195C30 0460:
	_biped_update (0000)
002A30B0 0144:
	_rdata_002a30b0 (0000)
002A31F4 000d:
	??_C@_0N@HOJCMADM@biped_update?$AA@ (0000)
002A3208 0043:
	??_C@_0ED@IAGIKAMA@WARNING?3?5biped?5?$CFs?5?$CI?$CFs?$CJ?5is?5in?5a?5b@ (0000)
002A324C 0004:
	__real@c4fa0000 (0000)
002A3250 0039:
	??_C@_0DJ@HLOPCOPC@WARNING?3?5biped?5?$CFs?5?$CI?$CFs?$CJ?5fell?5outs@ (0000)
002A328C 001e:
	??_C@_0BO@EMCOEGJH@c?3?2halo?2SOURCE?2units?2bipeds?4c?$AA@ (0000)
002A32AC 0025:
	??_C@_0CF@NNLMJPLM@desired_facing?5?$CG?$CG?5desired_gun_of@ (0000)
002A32D8 004b:
	??_C@_0EL@JGLDGCHJ@?$CIestimate_mode?5?$CB?$DN?5_unit_estimate@ (0000)
002A3328 004c:
	??_C@_0EM@DCHFFGOM@?$CIestimate_mode?5?$DN?$DN?5_unit_estimate@ (0000)
002A3374 0023:
	??_C@_0CD@INFHIELC@fixed_location?4cluster_index?$CB?$DNNO@ (0000)
002A3398 0021:
	??_C@_0CB@NBHLJDN@final_position?5?$HM?$HM?5?$CBdont_teleport@ (0000)
002A33BC 0012:
	??_C@_0BC@BGKMEKLE@pathfinding_point?$AA@ (0000)
002A33D0 003f:
	??_C@_0DP@JMJFKKMO@couldn?8t?5teleport?5the?5biped?5out?5@ (0000)
002A3410 0004:
	__real@44e10000 (0000)
002A3414 0004:
	__real@42700000 (0000)
002A3418 0042:
	??_C@_0EC@JBODJGAG@biped?5?$CFs?5?$CI?$CFs?$CFs?$CFs?$CJ?3?5?$CFs?5vector?5fai@ (0000)
002A345C 0006:
	??_C@_05MNHFFADL@climb?$AA@ (0000)
002A3464 000f:
	??_C@_0P@MMKEDIOE@player?9physics?$AA@ (0000)
002A3474 0006:
	??_C@_05JAAJDALH@?1dead?$AA@ (0000)
002A347C 0009:
	??_C@_08LOLHEFGJ@?1limping?$AA@ (0000)
002A3488 000e:
	??_C@_0O@HAMEHAGE@post?9airborne?$AA@ (0000)
002A3498 0033:
	??_C@_0DD@FLLKBPKC@TEST_FLAG?$CIbiped?9?$DObiped?4flags?0?5_b@ (0000)
002A34CC 000d:
	??_C@_0N@CBHHKMKF@post?9landing?$AA@ (0000)
002A34DC 000e:
	??_C@_0O@MGELMNBM@post?9slipping?$AA@ (0000)
002A34EC 0004:
	__real@3f36db6e (0000)
002A34F0 0053:
	??_C@_0FD@MEMEKANL@?$CFs?0?5?$CFs?0?5?$CFs?3?5assert_valid_real_ve@ (0000)
002A3544 000f:
	??_C@_0P@EFHIAMDK@forward_vector?$AA@ (0000)
002A3554 000c:
	??_C@_0M@MGINPDCA@left_vector?$AA@ (0000)
002A3560 000a:
	??_C@_09MDHMCNCN@up_vector?$AA@ (0000)
002A356C 002b:
	??_C@_0CL@JEOBBAMK@forward_vector?5?$CG?$CG?5left_vector?5?$CG?$CG@ (0000)
002A3598 0017:
	??_C@_0BH@LOKJEHJA@?$CGphysics?9?$DOnew_velocity?$AA@ (0000)
002A35B0 0017:
	??_C@_0BH@NMIMKOHN@?$CGphysics?9?$DOnew_position?$AA@ (0000)
002A35C8 0004:
	__real@322bcc76 (0000)
002A35CC 0004:
	__real@3d5a740e (0000)
002A35D0 0013:
	??_C@_0BD@LFOFBHEC@?$CGphysics?9?$DOvelocity?$AA@ (0000)
002A35E4 0013:
	??_C@_0BD@NHMAPOKP@?$CGphysics?9?$DOposition?$AA@ (0000)
002A35F8 0017:
	??_C@_0BH@OMEJIIDE@post?9normal?9snapfacing?$AA@ (0000)
002A3610 001a:
	??_C@_0BK@LJFJPFOM@post?9deadplane?9snapfacing?$AA@ (0000)
002A362C 0019:
	??_C@_0BJ@LPEPIIHF@pre?9deadplane?9snapfacing?$AA@ (0000)
002A3648 0016:
	??_C@_0BG@BILNKKA@post?9climb?9snapfacing?$AA@ (0000)
002A3660 0015:
	??_C@_0BF@BJAPGJCB@post?9bank?9snapfacing?$AA@ (0000)
002A3678 0017:
	??_C@_0BH@HMDDCPPK@?$CGbiped?9?$DOobject?4forward?$AA@ (0000)
002A3690 0011:
	??_C@_0BB@HNGPOHPO@preprocess?9nodes?$AA@ (0000)
002A36A4 000b:
	??_C@_0L@LGBFNPNE@post?9accel?$AA@ (0000)
002A36B0 000a:
	??_C@_09LBPFKLCO@pre?9accel?$AA@ (0000)
002A36BC 0011:
	??_C@_0BB@EHADHKAI@post?9moving?9turn?$AA@ (0000)
002A36D0 0013:
	??_C@_0BD@LNBPGJPJ@post?9standing?9turn?$AA@ (0000)
002A36E4 000e:
	??_C@_0O@NMGDOCHP@post?9fly?9turn?$AA@ (0000)
002A36F4 0004:
	__real@35b5b61c (0000)
002A36F8 0004:
	__real@3bef2eb7 (0000)
002A36FC 000b:
	??_C@_0L@EMJEBHAK@post?9dying?$AA@ (0000)
002A3708 0014:
	??_C@_0BE@OBCJD@post?9dying?9airborne?$AA@ (0000)
002A371C 0011:
	??_C@_0BB@JBPNJIHD@post?9limp?9noodle?$AA@ (0000)
002A3730 000c:
	??_C@_0M@KACGONJH@post?9update?$AA@ (0000)
002A373C 0018:
	??_C@_0BI@KEKHPNBM@post?9dead?1air?1land?1slip?$AA@ (0000)
002A3754 000c:
	??_C@_0M@PKIECHFJ@post?9moving?$AA@ (0000)
002A3760 000d:
	??_C@_0N@CDBMOEKH@post?9turning?$AA@ (0000)
002A3770 000c:
	??_C@_0M@JKCHFPFF@pre?9turning?$AA@ (0000)
002A377C 000b:
	??_C@_0L@PNEJBGOB@pre?9update?$AA@ (0000)
00314F50 0600:
	_rider_ejection (0000)
004CCB10 0004:
	_debug_biped_physics (0000)
	_debug_biped_skip_update (0001)
	_debug_biped_skip_collision (0002)
	_debug_biped_limp_body_disable (0003)
*/

/* ---------- headers */

#define REAL_MATH_EXTERNAL_POINT_FROM_LINE3D
#define REAL_MATH_EXTERNAL_REAL_RANDOM_RANGE
#include "cseries.h"
#ifdef HALO_LINUX
#include "../../port/linux/game/h2_level_fast.h" /* (perf/ce-floor-2) the Halo 2 level tests inline */
#endif
#ifdef HALO_LINUX
#include "render_epoch.h"
#else
#define halo_epoch_threaded 0
#endif
#include "ai/ai_communication.h"
#include "ai/ai_debug.h"
#include "ai/ai_runtime.h"
#include "ai/actors.h"
#include "cseries/errors.h"
#include "cseries/profile.h"
#include "cutscene/cinematics.h"
#include "cutscene/recorded_animations.h"
#include "devices/device_definitions.h"
#include "devices/devices.h"
#include "effects/material_effects.h"
#include "game/cheats.h"
#include "game/game.h"
#include "game/game_allegiance.h"
#include "game/game_engine.h"
#include "game/game_globals.h"
#include "game/player_rumble.h"
#include "game/players.h"
#include "interface/first_person_weapons.h"
#include "items/weapons.h"
#include "items/weapon_definitions.h"
#include "models/model_animation_definitions.h"
#include "models/model_definitions.h"
#include "objects/damage.h"
#include "units/biped_limp_noodle.h"
#include "units/biped_definitions.h"
#include "units/bipeds.h"
#include "units/vehicle_definitions.h"
#include "units/vehicles.h"
#include "physics/breakable_surfaces.h"
#include "physics/collision_bsp.h"
#include "physics/collision_bsp_definitions.h"
#include "physics/collision_debug.h"
#include "physics/collision_features.h"
#include "physics/collision_models.h"
#include "physics/collisions.h"
#include "physics/collision_usage.h"
#include "physics/physics.h"
#include "render/render_debug.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"
#include "network_coop.h" /* port: port/linux/game/network_coop.c */
#ifdef HALO_LINUX
/* (HALO_TICK_PROFILE=2) objects_update's phases: objects_phases.h */
#include "objects_phases.h"
#else
#define HALO_OBJECTS_PHASE_PUSH(phase) ((void)0)
#define HALO_OBJECTS_PHASE_POP() ((void)0)
#endif

/* port: port/linux/game/network_objects.c's (a client deletes the host's
objects on the host's word alone) */
boolean network_objects_may_delete(long object_index);

#ifdef HALO_LINUX
/* (HALO_TICK_PROFILE=3) the biped update's stages timed (tick_detail.c) */
unsigned long long halo_tick_detail_begin(void);
extern int halo_tick_detail_state; /* (perf/ce-floor) 0: no detail timing - no call */
void halo_tick_detail_end(const char *name, unsigned long long started);
#define HALO_DETAIL_BEGIN() unsigned long long halo_detail_started = (halo_tick_detail_state ? halo_tick_detail_begin() : 0ULL)
#define HALO_DETAIL_END(name) (halo_tick_detail_state ? halo_tick_detail_end(name, halo_detail_started) : (void)0)
#else
#define HALO_DETAIL_BEGIN() ((void)0)
#define HALO_DETAIL_END(name) ((void)0)
#endif

/* port: an unarmed player's melee's length, in ticks (a weapon's is about
this: its first person melee animation, sped up a quarter; OpenCE's) */
#define UNARMED_MELEE_TICKS 16

#ifdef HALO_LINUX
/* port: a body drawn in none of the last this many render frames is not
relaxed onto the ground (biped_update_dead) */
#define BIPED_LIMP_BODY_DRAWN_FRAMES 4
#endif

/* port: whether a player with no weapon may melee: in a game whose PC
options give a custom loadout (game_variant_options: a PC host's, whose
loadout may be none; OpenCE's, c9ee319a). The Xbox game, and the legacy
wire's games, never let one. */
static boolean biped_unarmed_melee_allowed(
	void)
{
	return game_variant_options_get()->loadout == _loadout_custom;
}

/* ---------- constants */

enum
{
	_material_effect_biped_walk = 0,
	_material_effect_biped_run,
	_material_effect_biped_sliding,
	_material_effect_biped_shuffle,
	_material_effect_biped_jump,
	_material_effect_biped_jump_land,
};

enum
{
	_unit_animation_action_melee = 7,
};

enum
{
	biped_state_idle = 0,
	biped_state_moving,
	biped_state_unknown,
	NUMBER_OF_BIPED_STATES,
};

enum
{
	_biped_physics_in_airborne_bit = 0,
	_biped_physics_in_slipping_bit,
	_biped_physics_in_crouched_bit,
	_biped_physics_in_trying_to_stand_bit,
	_biped_physics_in_flying_bit,
	_biped_physics_in_absolute_movement_bit,
	_biped_physics_in_no_collision_bit,
	_biped_physics_in_dead_bit,
	_biped_physics_in_pass_through_bipeds_bit,
	_biped_physics_in_climb_anything_bit,
	/* port: a player's, in a co-op game without player collisions: the other
	players' bipeds are not in its way (network_coop_player_collisions;
	OpenCE's, 62fa7e13) */
	_biped_physics_in_pass_through_players_bit,
	/* port: Halo 2's melee move (character physics mode 6:
	biped_melee_move_update): movement_desired is the velocity itself, in
	the world's frame, a tick's - set, not reached by acceleration, no
	gravity - and the collisions still apply */
	_biped_physics_in_melee_move_bit,
};

enum
{
	_biped_physics_out_airborne_bit = 0,
	_biped_physics_out_slipping_bit,
	_biped_physics_out_cannot_stand_bit,
	_biped_physics_out_splatter_bit,
	_biped_physics_out_volatile_collision_bit,
};

enum
{
	_unit_melee_attack_none = 0,
	_unit_melee_attack_starting,
	_unit_melee_attack_dangerous,
	_unit_melee_attack_impact,
	_unit_melee_attack_continuous,
};

enum
{
	_animation_frame_info_none = 0,
	_animation_frame_info_xy_translation,
	_animation_frame_info_xy_translation_yaw_rotation,
	_animation_frame_info_xyz_translation_yaw_rotation,
	NUMBER_OF_ANIMATION_FRAME_INFO_TYPES,
};

enum
{
	_collision_surface_two_sided_bit = 0,
	_collision_surface_invisible_bit,
	_collision_surface_climbable_bit,
	_collision_surface_breakable_bit,
};

/* ---------- macros */

#define BIPED_CLIMBING_SNAP_ANGLE ((real)(10.0*M_PI/180.0))
#define MINIMUM_SLIPPING_FOOTSTEP_VELOCITY_SQUARED (1.f/900.f)
/* port: Halo 2's (function_1f2e60) */
#define BIPED_H2_GROUND_SNAP_DISTANCE 0.2f
/* (no snap rising faster than 1 world unit a second: thrown, not walking) */
#define BIPED_H2_GROUND_SNAP_MAXIMUM_RISE (1.f / TICKS_PER_SECOND)

/* ---------- structures */

struct biped_contact_point
{
	byte unused[32];
	char marker_name[32];
};

struct game_globals_falling_damage
{
	long falling_unused[2];
	real falling_distance_lower_bound;
	real falling_distance_upper_bound;
	struct tag_reference falling_damage;
	long terminal_velocity_unused[2];
	real maximum_distance;
	struct tag_reference maximum_distance_damage;
	struct tag_reference vehicle_hit_environment_damage_effect;
	struct tag_reference vehicle_killed_unit_damage_effect;
	struct tag_reference vehicle_collision_damage;
	struct tag_reference flaming_death_damage;
	long unused7c[4];
	real runtime_maximum_falling_velocity;
	real runtime_minimum_damage_velocity;
	real runtime_maximum_damage_velocity;
};

struct biped_physics
{
	long biped_index;
	word in_flags;
	word pad6;
	real_point3d position;
	real_vector3d forward;
	real_vector3d aiming;
	real_vector3d velocity;
	real crouch_velocity;
	real_vector3d movement_desired;
	real movement_penalty;
	real acceleration_maximum;
	real airborne_acceleration_maximum;
	real height;
	real width;
	real ground_tangential_velocity_max;
	real ground_tangential_angle;
	real minimum_normal_k;
	real downhill_k0;
	real downhill_k1;
	real downhill_velocity_scale;
	real uphill_k0;
	real uphill_k1;
	real uphill_velocity_scale;
	real_plane3d ground_plane;
	long existing_support_surface_index;
	real gravity;
	long bumped_object_index;
	long elevator_object_index;
	word out_flags;
	word padA2;
	long support_surface_index;
	long stick_surface_index;
	real_point3d new_position;
	real_vector3d new_velocity;
	real landing_velocity;
	real collision_velocity;
	/* port: Halo 2's ground tolerance (unknown_1f03e0.cpp function_1f2e60):
	a biped that stood keeps standing on ground this far below its pill (0:
	none; biped_update_moving) */
	real ground_snap_distance;
#ifdef HALO_LINUX
	/* (port, biped_far_cut.c) ticks this move covers: 1, or 2 when the tick
	before it was left out (the move swept twice as far, the velocity one
	tick's) */
	short move_ticks;
#endif
};

struct animation_frame_info_dx_dy
{
	real dx;
	real dy;
};

struct animation_frame_info_dx_dy_dyaw
{
	real dx;
	real dy;
	real dyaw;
};

struct animation_frame_info_dx_dy_dz_dyaw
{
	real dx;
	real dy;
	real dz;
	real dyaw;
};

struct vehicle_runtime_datum
{
	long definition_index;
	struct _object_datum object;
	struct _unit_datum unit;
	struct
	{
		word flags;
		short reserved;
		byte airborne_ticks;
	} vehicle;
};

struct unit_animation_update_data
{
	char state_desired;
	boolean crouching;
};

struct scenario_object_datum
{
	short palette_entry_index;
	short name_index;
	word placement_flags;
	short variant_number;
	real_point3d position;
	real_euler_angles3d rotation;
	word on_bsp_flags;
	word misc_flags;
	unsigned long unused;
};

struct scenario_object_permutation
{
	unsigned long change_colors[4];
	byte region_permutations[8];
	unsigned long unused[2];
};

struct scenario_unit_datum
{
	real body_vitality;
	unsigned long flags;
};

struct scenario_biped_datum
{
	struct scenario_object_datum object;
	struct scenario_object_permutation permutation;
	struct scenario_unit_datum unit;
};

/* ---------- prototypes */

/* port: (Halo 2's weapons, items/weapon_definitions.h _weapon_h2_melee_bit
and _weapon_melee_lunges_bit) a player's melee as Halo 2's
(unknown_14b560.cpp's input, unknown_0a76b0.cpp function_e9a20 and
unit_action_melee_attack_update):
- a strike is one of the strikes its weapon's first-person graph has
(melee_strike_1, 2...: Halo 2 picks one at random; here by the tick and the
biped, the same on every machine), its first-person and third-person
animations that strike's, its length that animation's (its end - the
secondary key frame - when it has one: Halo 2 lets the next melee start
there) and its hit at the animation's key frame, not sped up as this
engine's are;
- a melee-only weapon's (the sword's) primary trigger lunges at its aim
assist's target - an enemy within its autoaim angle and range, the
target's autoaim level full - farther than 0.9 world units (Halo 2's
0.81 squared): the dash (melee_dash, airborne melee_dash_airborne) while
Halo 2's melee move carries the biped at it (12 world units a second:
biped_melee_move_*), then the lunge (melee_lunge, melee_lunge_airborne),
its hit the weapon's lunge damage at that animation's key frame, the biped
aimed at the target; nearer, or with no target, or by the melee button, it
strikes - and a strike with a target in its window (a player's, seen)
slides it there at 8. After a lunge it may not melee for 1.1 seconds (33
ticks).
Every machine runs the same (the lockstep's ticks): the state is not saved. */
enum
{
	MAXIMUM_BIPED_MELEES = 64,
	BIPED_LUNGE_COOLDOWN_TICKS = 33,
	/* (Halo 2's lunge action lasts no more than 2 seconds: its dash) */
	BIPED_LUNGE_MAXIMUM_DASH_TICKS = 60,
	/* (player_melee_ticks is a char: the dash and the strike within it) */
	BIPED_LUNGE_MAXIMUM_STRIKE_TICKS = 60,
};
#define BIPED_LUNGE_MINIMUM_DISTANCE 0.9f
#define BIPED_LUNGE_REACH 0.35f

/* (TU-local, as items/weapons.c's: an animation graph's first-person
weapon animations) */
struct animation_graph_first_person_weapon_animations
{
	long unused1[4];
	struct tag_block animations;
};

enum
{
	_biped_melee_strike = 0,
	_biped_melee_dash,
	_biped_melee_lunge,
};

/* port: Halo 2's melee move (bipeds.cpp function_dee60, the biped's
character physics mode 6 and its planner, unknown_1eb8a0.cpp function_1eb8a0:
Bungie's own code, no Havok): a normal melee with a target slides the biped
to it at up to 8 world units a second, the sword's lunge at up to 12. Its
planner's state, world units and seconds - nothing of this engine's in it,
so another character controller (Jolt's) can run it as it is: */
struct biped_melee_move
{
	long ticks_left;
	long counter;
	long duration;
	boolean fast;
	boolean active;
	boolean limited;
	boolean settled;
	real_point3d start;
	real_vector3d impulse;
	real alignment;
	real distance;
	real_point3d target;
	real_vector3d direction;
	/* (none: 0) */
	real limit;
	real settle_distance;
	real settle_minimum;
};

static struct
{
	long biped_index;
	long target_index;
	short phase;
	boolean airborne;
	short variant;
	/* (the dash's end: player_melee_ticks then) */
	short lunge_at_ticks;
	long cooldown_until;
	/* port: Halo 2's melee move (mode 6, biped_melee_move_begin): whether
	the biped is in it, its target (NONE: none, or gone), the aim it began
	with, its planner, whether its planner says it is done, whether it
	crouches the biped (a lunge from standing), and the melee's end
	(player_melee_ticks at its end frame; NONE: none) */
	boolean moving;
	boolean move_done;
	boolean move_crouches;
	long move_target_index;
	real_vector3d move_start_aim;
	struct biped_melee_move move;
	short end_at_ticks;
	/* (a Halo 2 melee's: carried by the melee move, not biped_lunge_update) */
	boolean h2;
} biped_melees[MAXIMUM_BIPED_MELEES];

static long biped_melee_slot(
	long biped_index)
{
	return DATUM_INDEX_TO_ABSOLUTE_INDEX(biped_index) & (MAXIMUM_BIPED_MELEES - 1);
}

static boolean biped_lunge_weapon(
	long biped_index)
{
	long weapon_index = unit_inventory_get_weapon(biped_index, unit_get(biped_index)->unit.current_weapon_index);

	return weapon_index!=NONE &&
		TEST_FLAG(weapon_definition_get(weapon_get(weapon_index)->definition_index)->weapon.flags, _weapon_melee_lunges_bit);
}

/* ---------- Halo 2's melee move (character physics mode 6) */

#define MELEE_MOVE_SECONDS_PER_TICK (1.0f / (real)TICKS_PER_SECOND)

/* (the planner's cruise: a tick's distance, 3/8 of the way, no more than 8
- 12 lunging - world units a second) */
static real melee_move_cruise(
	real distance,
	boolean fast)
{
	real speed = fast ? 12.0f : 8.0f;
	real t = distance * 0.375f;
	real cap = MELEE_MOVE_SECONDS_PER_TICK * speed;

	if (0.001f > t)
		return 0.001f;
	return t > cap ? cap : t;
}

/* (its ticks: the distance less the ramps', at the cruise, and six) */
static real melee_move_ticks(
	real distance,
	real cruise)
{
	real third = cruise * 0.33333334f;
	real rest = distance - cruise * 4.0f * 0.5f - (cruise - third) * 3.0f * 0.5f;

	if (rest < 0.0f)
		rest = 0.0f;
	return cruise > 0.001f ? rest / cruise + 6.0f : 6.0f;
}

static real melee_move_normalize(
	real_vector3d *v)
{
	real length = (real)sqrt(v->i * v->i + v->j * v->j + v->k * v->k);

	if (length == 0.0f)
		return 0.0f;
	v->i /= length;
	v->j /= length;
	v->k /= length;
	return length;
}

static real melee_move_pin(
	real x,
	real lo,
	real hi)
{
	return x < lo ? lo : (x > hi ? hi : x);
}

/* the planner, a tick (function_1eb6f0 and function_1eb8a0): `update`
whether the target was measured this tick - `gap` the gap between the two
bodies, `target_point` its centre, `target_velocity` its velocity (world
units a second, as the attacker's ground sees it, held to 2.5); `aim` the
attacker's aim, `velocity` and `position` its own. Its velocity for the tick
in *result (world units a second); TRUE when it is done (Halo 2's move flag
4). The trapezoid: from rest it speeds up a third of its cruise a tick for
three ticks, cruises, and brakes once what is left is its braking distance
(or four ticks are); it leads a moving target; its direction never more than
30 degrees from the aim. */
static boolean melee_move_plan(
	struct biped_melee_move *s,
	boolean update,
	real_vector3d const *target_velocity_in,
	real_point3d const *target_point,
	real gap,
	real_vector3d const *aim,
	real_vector3d const *velocity,
	real_point3d const *position,
	real_vector3d *result)
{
	real const rate = MELEE_MOVE_SECONDS_PER_TICK;
	real const ticks = (real)TICKS_PER_SECOND;
	real_vector3d a = *target_velocity_in;
	real_vector3d q = *velocity;
	boolean fail = FALSE;

	{
		real squared = a.i * a.i + a.j * a.j + a.k * a.k;

		if (squared > 6.25f)
		{
			real scale = 2.5f / (real)sqrt(squared);

			a.i *= scale;
			a.j *= scale;
			a.k *= scale;
		}
	}
	if (update)
	{
		if (!s->active && gap > 0.001f)
		{
			real step = s->limit != 0.0f && gap > s->limit ? s->limit : gap;
			real n = melee_move_ticks(step, melee_move_cruise(step, s->fast));
			real lead;
			real_vector3d delta;
			real length, length2, length3, n2;

			s->alignment = aim->i * a.i + aim->j * a.j + aim->k * a.k;
			lead = melee_move_pin(s->alignment * 1.5f, 0.0f, 2.5f) * 0.4f;
			delta.i = target_point->x - position->x;
			delta.j = target_point->y - position->y;
			delta.k = target_point->z - position->z;
			length = (real)sqrt(delta.i * delta.i + delta.j * delta.j + delta.k * delta.k);
			if (length > 0.001f)
			{
				real scale = gap / length;

				delta.i *= scale;
				delta.j *= scale;
				delta.k *= scale;
			}
			s->impulse.i = a.i * rate * n * lead;
			s->impulse.j = a.j * rate * n * lead;
			s->impulse.k = a.k * rate * n * lead;
			delta.i += s->impulse.i;
			delta.j += s->impulse.j;
			delta.k += s->impulse.k;
			length2 = (real)sqrt(delta.i * delta.i + delta.j * delta.j + delta.k * delta.k);
			length3 = s->limit != 0.0f && length2 > s->limit ? s->limit : length2;
			n2 = melee_move_ticks(length3, melee_move_cruise(length3, s->fast));
			s->limited = s->limit != 0.0f && length2 > s->limit;
			s->start = *position;
			s->distance = s->limited ? s->limit : length2;
			s->active = TRUE;
			s->duration = (long)((s->fast ? 7.0f : 1.0f) + n2);
			if (length2 > 0.001f)
			{
				real r = s->distance / length2;

				s->target.x = delta.i * r + position->x;
				s->target.y = delta.j * r + position->y;
				s->target.z = delta.k * r + position->z;
			}
			else
			{
				s->target = *position;
			}
			s->direction.i = s->target.x - position->x;
			s->direction.j = s->target.y - position->y;
			s->direction.k = s->target.z - position->z;
			if (melee_move_normalize(&s->direction) == 0.0f)
				s->direction = *aim;
		}
		if (s->active)
		{
			/* (a target not yet reached: its point re-led each tick, the gap
			ahead and a fifth of the target's speed along the aim) */
			if (!s->limited)
			{
				real w = melee_move_pin(s->alignment, 0.0f, 2.5f) * 0.2f;

				s->target.x = s->direction.i * gap + position->x + s->direction.i * w;
				s->target.y = s->direction.j * gap + position->y + s->direction.j * w;
				s->target.z = s->direction.k * gap + position->z + s->direction.k * w;
			}
			s->direction.i = s->target.x - position->x;
			s->direction.j = s->target.y - position->y;
			s->direction.k = s->target.z - position->z;
			if (melee_move_normalize(&s->direction) == 0.0f)
				s->direction = *aim;
		}
		/* (no more than 30 degrees from the aim) */
		if (0.8660254f > s->direction.i * aim->i + s->direction.j * aim->j + s->direction.k * aim->k)
			s->direction = *aim;
	}
	*result = q;
	if (s->active)
	{
		real e = melee_move_cruise(s->distance, s->fast);
		real count = (real)s->counter;
		real w = (s->direction.i * q.i + s->direction.j * q.j + s->direction.k * q.k) * rate;
		real third = e * 0.33333334f;
		real low, high, distance;
		real_vector3d qr, to_target;

		if (s->counter == 0)
			q.i = q.j = q.k = 0.0f;
		qr.i = q.i * rate;
		qr.j = q.j * rate;
		qr.k = q.k * rate;
		low = (w - third) * 3.0f * 0.5f;
		high = (e - third) * 3.0f * 0.5f;
		if (low < 0.0f)
			low = 0.0f;
		to_target.i = s->target.x - position->x;
		to_target.j = s->target.y - position->y;
		to_target.k = s->target.z - position->z;
		distance = (real)sqrt(to_target.i * to_target.i + to_target.j * to_target.j + to_target.k * to_target.k);
		if (e > 0.001f)
		{
			if (!s->settled && !(low > distance) && 4.0f < (real)(s->duration - s->counter))
			{
				if (5.0f > count)
				{
					/* (speeding up: a third of the cruise a tick) */
					real w0 = w > 0.0f ? w : 0.0f;
					real f = e - w0 > 0.0f ? e - w0 : 0.0f;

					f = f < third ? f : third;
					result->i = (s->direction.i * f + qr.i) * ticks;
					result->j = (s->direction.j * f + qr.j) * ticks;
					result->k = (s->direction.k * f + qr.k) * ticks;
					s->ticks_left = (long)((distance - (((3.0f - count) - 0.5f) * e * 0.5f + high)) / e + (3.0f - count) + 3.0f + 0.5f);
				}
				else
				{
					/* (cruising) */
					result->i = qr.i * ticks;
					result->j = qr.j * ticks;
					result->k = qr.k * ticks;
					s->ticks_left = (long)((distance - high) / e + 3.0f - 0.5f);
				}
				goto done;
			}
			{
				/* (braking) */
				real brake = rate * melee_move_pin(s->alignment * 1.5f, 0.75f, 3.5f);
				real_vector3d nq = qr;
				real length = (real)sqrt(qr.i * qr.i + qr.j * qr.j + qr.k * qr.k);
				real nlength = melee_move_normalize(&nq);
				real along;

				if (!s->settled)
				{
					s->settled = TRUE;
					s->settle_distance = brake > length - brake ? brake : length - brake;
					s->settle_minimum = distance > 0.001f ? distance : 0.001f;
				}
				along = aim->i * nq.i + aim->j * nq.j + aim->k * nq.k;
				if (along > length * 0.087155744f && nlength != 0.0f)
				{
					real m = s->settle_distance * 0.25f;

					if (length > 0.001f)
					{
						real slow = m < length ? m : length;

						result->i = (qr.i - nq.i * slow) * ticks;
						result->j = (qr.j - nq.j * slow) * ticks;
						result->k = (qr.k - nq.k * slow) * ticks;
						s->ticks_left = (long)(s->settle_minimum / high - 0.5f);
						goto done;
					}
				}
				else
				{
					real m = (s->settle_distance + brake) * 0.33333334f;
					real slow = m < length ? m : length;

					/* (as Halo 2: this one is left a tick's) */
					result->i = qr.i - nq.i * slow;
					result->j = qr.j - nq.j * slow;
					result->k = qr.k - nq.k * slow;
					if (!(brake > length - m + 0.001f))
						goto done;
				}
			}
		}
		else
		{
			s->settled = TRUE;
		}
		fail = TRUE;
		s->ticks_left = 0;
	}
done:
	s->counter++;
	return fail || s->ticks_left <= 0 || s->counter >= s->duration + 6;
}

/* (function_e5d50) a target measured from the biped's eye against a
reference aim: the yaw and pitch of the way to it (radians) and the gap
between their bodies (no less than 0); the nearest height of its body to
the eye's */
static void biped_melee_measure(
	long biped_index,
	long target_index,
	real_vector3d const *reference,
	real *yaw,
	real *pitch,
	real *gap)
{
	struct biped_definition *definition = biped_definition_get(biped_get(biped_index)->definition_index);
	struct object_marker marker;
	real_point3d eye, base, target;
	real_vector3d direction, forward, up, left;
	real height, radius = 0.0f, target_radius = 0.0f, distance;

	object_get_marker_by_name(biped_index, "head", &marker, 1);
	eye = marker.matrix.position;
	if (object_try_and_get_and_verify_type(target_index, _object_mask_biped))
	{
		biped_get_physics_pill(target_index, &base, &height, &target_radius);
		target = base;
		target.z = melee_move_pin(eye.z, base.z, base.z + height);
	}
	else
	{
		target = object_get(target_index)->object.bounding_sphere_center;
	}
	radius = definition->biped.collision_radius;
	vector_from_points3d(&eye, &target, &direction);
	distance = melee_move_normalize(&direction);
	if (fabs(distance) < 0.0001f)
	{
		*gap = 0.0f;
		*yaw = _pi;
		*pitch = 0.0f;
		return;
	}
	*gap = distance - (target_radius + radius);
	if (*gap < 0.0f)
		*gap = 0.0f;
	/* (the reference's frame: its up the world's up made square to it) */
	forward = *reference;
	up.i = -forward.k * forward.i;
	up.j = -forward.k * forward.j;
	up.k = 1.0f - forward.k * forward.k;
	if (melee_move_normalize(&up) == 0.0f)
	{
		up.i = -forward.i;
		up.j = -forward.j;
		up.k = 0.0f;
		melee_move_normalize(&up);
	}
	cross_product3d(&up, &forward, &left);
	{
		real f = dot_product3d(&direction, &forward);
		real u = dot_product3d(&direction, &up);
		real l = dot_product3d(&direction, &left);

		*yaw = (real)atan2(l, f);
		*pitch = (real)atan2(u, sqrt(l * l + f * f));
	}
}

/* (function_e63b0) whether a measurement is in the melee's window: a gap
under 1.2 (2.0 with a melee-only weapon - the sword), the yaw within 50
degrees at no gap narrowing to 15 at 1.2 (1/1.2 for the sword too: its
window closes about 1.71 out), the pitch within 30 */
static boolean biped_melee_in_window(
	real yaw,
	real pitch,
	real gap,
	boolean melee_only)
{
	real distance = gap < 0.0f ? 0.0f : gap;

	if (distance < (melee_only ? 2.0f : 1.2f))
	{
		real t = distance * 0.8333333f;
		real limit = (1.0f - t) * 0.87266463f + t * 0.2617994f;

		return yaw >= -limit && yaw <= limit && pitch >= -0.5235988f && pitch <= 0.5235988f;
	}
	return FALSE;
}

/* (unknown_1502e0.cpp function_1515e0, function_e5bc0) the player's melee
target: the living enemy bipeds in its window from its aim; of two, when
both are within 0.6 the one nearer its aim, else the nearer */
static long biped_melee_find_target(
	long biped_index,
	boolean melee_only)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct object_iterator iterator;
	struct object_datum *object;
	long best_index = NONE;
	real best_yaw = 0.0f, best_gap = 0.0f;
	/* (Halo 2's candidates: every biped the object search finds round the player's unit - its bounding radius + 3.4 -,
	of an enemy team: unknown_1502e0.cpp, the caller of 0x1515e0 (function_bb050, type 0), whose team test is
	function_1df560. An actor's biped as much as a player's: the tag test's player slides 0.9 to 1.1 wu to a
	braindead Elite 1.25 and 1.5 wu away and hits it. This engine looked at the other players' bipeds only, so in the
	campaign a melee never slid. HALO_H2_MELEE_PLAYERS_ONLY=1: as before) */
	boolean players_only = HALO_ENV_ONCE("HALO_H2_MELEE_PLAYERS_ONLY") != NULL;

	object_iterator_new(&iterator, _object_mask_biped, 0);
	while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
	{
		long candidate_index = iterator.index;
		struct unit_datum *target = (struct unit_datum *)object;
		real yaw, pitch, gap;

		if (candidate_index==biped_index || (players_only && target->unit.player_index==NONE))
			continue;
		if (TEST_FLAG(target->object.damage_flags, _object_dead_bit) ||
			target->object.parent_object_index!=NONE ||
			!game_team_is_enemy(biped->object.owner_team_index, target->object.owner_team_index))
		{
			continue;
		}
		if (distance_squared3d(&biped->object.position, &target->object.position) > 6.0f * 6.0f)
			continue;
		biped_melee_measure(biped_index, candidate_index, &biped->unit.aiming_vector, &yaw, &pitch, &gap);
		if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
		{
			void platform_log(char const *format, ...);

			platform_log("melee target: biped %08lx: %08lx yaw %.1f pitch %.1f gap %.3f%s", (unsigned long)biped_index,
				(unsigned long)candidate_index, RADIANS_TO_DEGREES(yaw), RADIANS_TO_DEGREES(pitch), gap,
				biped_melee_in_window(yaw, pitch, gap, melee_only) ? " in the window" : "");
		}
		if (!biped_melee_in_window(yaw, pitch, gap, melee_only))
			continue;
		if (best_index==NONE ||
			(gap<0.6f && best_gap<0.6f ? fabs(yaw)<fabs(best_yaw) : gap<best_gap))
		{
			best_index = candidate_index;
			best_yaw = yaw;
			best_gap = gap;
		}
	}
	return best_index;
}

/* (function_de9d0) a player's normal melee slides only to a target its
eye sees: its body's bottom, middle or top, past the structure and the
objects that block sight */
static boolean biped_melee_sees(
	long biped_index,
	long target_index)
{
	struct object_marker marker;
	real_point3d eye, base;
	real height, radius;
	short k;

	if (!object_try_and_get_and_verify_type(target_index, _object_mask_biped))
		return TRUE;
	object_get_marker_by_name(biped_index, "head", &marker, 1);
	eye = marker.matrix.position;
	biped_get_physics_pill(target_index, &base, &height, &radius);
	for (k = 0; k < 3; k++)
	{
		real_point3d point = base;
		real_vector3d vector;
		struct collision_result collision;

		point.z += height * 0.5f * (real)k;
		vector_from_points3d(&eye, &point, &vector);
		if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
			FLAG(_collision_test_objects_bit) | _collision_test_objects_sight_blocking_flags,
			&eye, &vector, biped_index, &collision))
		{
			return TRUE;
		}
	}
	return FALSE;
}

/* (function_dee60) the biped into its melee move at a target: `fast` a
lunge (12 world units a second, crouched if it stood), else a melee's
slide (8) */
static void biped_melee_move_begin(
	long biped_index,
	long target_index,
	boolean fast)
{
	struct biped_datum *biped = biped_get(biped_index);
	long slot = biped_melee_slot(biped_index);

	if (target_index==NONE || biped_melees[slot].moving)
		return;
	/* (debug, a comparison: HALO_H2_NO_MELEE_SLIDE=1, a melee does not
	slide - the lunge still moves) */
	if (!fast && HALO_ENV_ONCE("HALO_H2_NO_MELEE_SLIDE"))
		return;
	csmemset(&biped_melees[slot].move, 0, sizeof(biped_melees[slot].move));
	biped_melees[slot].move.fast = fast;
	biped_melees[slot].moving = TRUE;
	biped_melees[slot].move_done = FALSE;
	biped_melees[slot].move_target_index = target_index;
	biped_melees[slot].move_start_aim = biped->unit.aiming_vector;
	biped_melees[slot].move_crouches = fast && biped->unit.animation.base_seat_index!=_unit_base_seat_crouch;
}

static void biped_melee_move_end(
	long biped_index)
{
	long slot = biped_melee_slot(biped_index);

	if (biped_melees[slot].biped_index==biped_index)
	{
		biped_melees[slot].moving = FALSE;
		biped_melees[slot].move_crouches = FALSE;
		biped_melees[slot].move_target_index = NONE;
	}
}

static boolean biped_melee_moving(
	long biped_index)
{
	long slot = biped_melee_slot(biped_index);

	return biped_melees[slot].biped_index==biped_index && biped_melees[slot].moving;
}

/* (function_e01d0's end) while it moves at a target in its window - from
the aim it began with and from its aim now - it turns to it, up to 3 pi
radians a second: a melee's yaw, a lunge's pitch too */
static void biped_melee_move_turn(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	long slot = biped_melee_slot(biped_index);
	long target_index = biped_melees[slot].move_target_index;
	boolean melee_only = biped_lunge_weapon(biped_index);
	real limit = MELEE_MOVE_SECONDS_PER_TICK * 9.424778f;
	real yaw, pitch, gap;
	real_vector3d aim, up, left;

	if (!biped_melee_moving(biped_index) || target_index==NONE ||
		!object_try_and_get_and_verify_type(target_index, _object_mask_unit))
	{
		return;
	}
	biped_melee_measure(biped_index, target_index, &biped_melees[slot].move_start_aim, &yaw, &pitch, &gap);
	if (!biped_melee_in_window(yaw, pitch, gap, melee_only))
		return;
	biped_melee_measure(biped_index, target_index, &biped->unit.aiming_vector, &yaw, &pitch, &gap);
	if (!biped_melee_in_window(yaw, pitch, gap, melee_only))
		return;
	aim = biped->unit.aiming_vector;
	up.i = -aim.k * aim.i;
	up.j = -aim.k * aim.j;
	up.k = 1.0f - aim.k * aim.k;
	if (melee_move_normalize(&up) == 0.0f)
		return;
	cross_product3d(&up, &aim, &left);
	yaw = melee_move_pin(yaw, -limit, limit);
	{
		real c = (real)cos(yaw), s = (real)sin(yaw);

		aim.i = aim.i * c + left.i * s;
		aim.j = aim.j * c + left.j * s;
		aim.k = aim.k * c + left.k * s;
	}
	if (biped_melees[slot].move.fast)
	{
		real p = melee_move_pin(pitch, -limit, limit);
		real c = (real)cos(p), s = (real)sin(p);

		aim.i = aim.i * c + up.i * s;
		aim.j = aim.j * c + up.j * s;
		aim.k = aim.k * c + up.k * s;
	}
	if (melee_move_normalize(&aim) == 0.0f)
		return;
	biped->unit.aiming_vector = aim;
	biped->unit.desired_aiming_vector = aim;
	biped->unit.looking_vector = aim;
	biped->unit.desired_looking_vector = aim;
	biped->unit.desired_facing_vector = aim;
	/* (a local player's view turns with it: its next input carries it) */
	{
		short local_player_index = biped->unit.player_index!=NONE ?
			player_get(biped->unit.player_index)->local_player_index : NONE;

		if (local_player_index!=NONE)
		{
			void player_control_set_facing(short local_player_index, real_vector3d const *facing_direction);

			player_control_set_facing(local_player_index, &aim);
		}
	}
}

/* (function_dc5c0 case 6, function_1e55d0 case 6) the move's velocity this
tick, a tick's (this engine's units), in *velocity; TRUE while it moves */
/* (perf/ce-floor-2) noinline: not part of biped_update_moving's code (every
biped's move, every level; Halo 2's melee move only, its first test FALSE
otherwise) - I-cache */
__attribute__((noinline)) static boolean biped_melee_move_velocity(
	long biped_index,
	real_vector3d *velocity)
{
	struct biped_datum *biped = biped_get(biped_index);
	long slot = biped_melee_slot(biped_index);
	long target_index = biped_melees[slot].move_target_index;
	real_point3d position, target_point;
	real_vector3d target_velocity = { 0.0f, 0.0f, 0.0f };
	real_vector3d current, result;
	real gap = 0.0f;
	boolean measured = FALSE;

	if (!biped_melee_moving(biped_index))
		return FALSE;
	if (target_index!=NONE && !object_try_and_get_and_verify_type(target_index, _object_mask_unit))
		biped_melees[slot].move_target_index = target_index = NONE;
	object_get_origin(biped_index, &position);
	target_point = position;
	if (target_index!=NONE)
	{
		struct object_datum *target = object_get(target_index);
		long root_index = target_index;
		real_point3d base, target_base;
		real height, radius, target_radius;
		real dx, dy;

		while (object_get(root_index)->object.parent_object_index!=NONE)
			root_index = object_get(root_index)->object.parent_object_index;
		object_get_origin(target_index, &target_point);
		scale_vector3d(&object_get(root_index)->object.translational_velocity, (real)TICKS_PER_SECOND, &target_velocity);
		/* (the gap: across, between the nearest points of the two bodies) */
		biped_get_physics_pill(biped_index, &base, &height, &radius);
		if (object_try_and_get_and_verify_type(target_index, _object_mask_biped))
			biped_get_physics_pill(target_index, &target_base, &height, &target_radius);
		else
		{
			target_base = target->object.bounding_sphere_center;
			target_radius = target->object.bounding_sphere_radius;
		}
		dx = target_base.x - base.x;
		dy = target_base.y - base.y;
		gap = (real)sqrt(dx * dx + dy * dy) - radius - target_radius;
		if (!(gap > 0.0f))
			gap = 0.0f;
		measured = TRUE;
	}
	else if (!biped_melees[slot].move.active)
	{
		/* (no target: 0.3 ahead, no further) */
		target_point.x += biped->unit.aiming_vector.i * 0.3f;
		target_point.y += biped->unit.aiming_vector.j * 0.3f;
		target_point.z += biped->unit.aiming_vector.k * 0.3f;
		biped_melees[slot].move.limit = 0.3f;
		gap = 0.3f;
		measured = TRUE;
	}
	scale_vector3d(&biped->object.translational_velocity, (real)TICKS_PER_SECOND, &current);
	biped_melees[slot].move_done = melee_move_plan(&biped_melees[slot].move, measured, &target_velocity, &target_point, gap,
		&biped->unit.aiming_vector, &current, &position, &result);
	scale_vector3d(&result, MELEE_MOVE_SECONDS_PER_TICK, velocity);
	if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
	{
		void platform_log(char const *format, ...);

		platform_log("melee move: biped %08lx tick %ld: %s gap %.3f speed %.2f wu/s (%.3f a tick) counter %ld ticks left %ld duration %ld%s",
			(unsigned long)biped_index, (long)game_time_get(), biped_melees[slot].move.fast ? "lunge" : "slide", gap,
			magnitude3d(&result), magnitude3d(velocity), biped_melees[slot].move.counter, biped_melees[slot].move.ticks_left,
			biped_melees[slot].move.duration, biped_melees[slot].move_done ? " done" : "");
	}
	return TRUE;
}

/* (function_e24f0's mode 6 end) the move over: its planner done, unless
its melee is before its end frame */
/* (perf/ce-floor-2) noinline: not part of biped_update_moving's code (every
biped's move, every level; Halo 2's melee move only, its first test FALSE
otherwise) - I-cache */
__attribute__((noinline)) static void biped_melee_move_finish(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	long slot = biped_melee_slot(biped_index);

	if (!biped_melee_moving(biped_index))
		return;
	if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit) || biped->object.parent_object_index!=NONE)
	{
		biped_melee_move_end(biped_index);
		return;
	}
	if (!biped_melees[slot].move_done)
		return;
	if (biped->biped.player_melee_ticks>0 && biped_melees[slot].end_at_ticks!=NONE &&
		biped->biped.player_melee_ticks>=biped_melees[slot].end_at_ticks)
	{
		return;
	}
	if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
	{
		void platform_log(char const *format, ...);

		platform_log("melee move: biped %08lx tick %ld: over", (unsigned long)biped_index, (long)game_time_get());
	}
	biped_melee_move_end(biped_index);
}

/* the weapon's first-person animation in slot `slot`, its `variant`th
(wrapping; *count its variants), NULL none */
static struct animation *biped_melee_first_person_animation(
	long weapon_index,
	short slot,
	short variant,
	short *count)
{
	struct weapon_definition *weapon_definition = weapon_definition_get(weapon_get(weapon_index)->definition_index);
	struct animation_graph *graph;
	struct animation_graph_first_person_weapon_animations *animations;
	short first, index, k;

	if (count)
		*count = 0;
	if (weapon_definition->weapon.interface_definition.first_person_animations.index==NONE)
		return NULL;
	graph = animation_graph_definition_get(weapon_definition->weapon.interface_definition.first_person_animations.index);
	if (!graph->first_person_weapon_animations.count)
		return NULL;
	animations = TAG_BLOCK_GET_ELEMENT(&graph->first_person_weapon_animations, 0, struct animation_graph_first_person_weapon_animations);
	if (slot<0 || slot>=animations->animations.count)
		return NULL;
	first = animation_graph_animation_index_get(&animations->animations)[slot].animation_index;
	if (first<0 || first>=graph->animations.count)
		return NULL;
	for (index = first, k = 0; index>=0 && index<graph->animations.count && k<16;
		index = TAG_BLOCK_GET_ELEMENT(&graph->animations, index, struct animation)->next_animation_index)
	{
		k++;
	}
	if (count)
		*count = k;
	for (index = first, variant = (short)(variant>0 ? variant % k : 0); variant>0; variant--)
		index = TAG_BLOCK_GET_ELEMENT(&graph->animations, index, struct animation)->next_animation_index;
	return TAG_BLOCK_GET_ELEMENT(&graph->animations, index, struct animation);
}

/* the unit a sword's lunge goes at, NONE none; *distance its distance
(between the units' positions). Halo 2 (unknown_14b560.cpp, 0x14f820, a
player's input): the unit's aim assist target (unit +0x1c8) when its
autoaim level (unit +0x1e4) is full (>= 1) and it is a unit (function_bae20
mask 3: biped or vehicle) - any unit the aim assist picks, AI included. A
local player's is its player control's (local_player_aim_assist, the same
target and level its shots use). A player whose aim assist is not run here
(a remote one on a host) gets the nearest living enemy unit inside the full
level's reach: half the autoaim range and angle (aim_assist.c
compute_attenuation), measured to the nearest point of its body - feet to
head - from the aim */
static long biped_lunge_find_target(
	long biped_index,
	struct weapon_definition const *weapon_definition,
	real *distance_out)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct object_iterator iterator;
	struct unit_datum *target;
	struct object_marker marker;
	real_point3d eye;
	long best_index = NONE;
	real best_distance = 0.0f;
	short local_player_index = unit_get_local_player_index(biped_index);

	if (local_player_index!=NONE)
	{
		long target_index = player_control_get_target_object_index(local_player_index);

		if (target_index!=NONE && target_index!=biped_index &&
			player_control_get_autoaim_level(local_player_index)>=1.0f &&
			TEST_FLAG(_object_mask_unit, object_get(target_index)->object.type))
		{
			best_index = target_index;
		}
	}
	else
	{
		object_get_marker_by_name(biped_index, "head", &marker, 1);
		eye = marker.matrix.position;
		object_iterator_new(&iterator, _object_mask_unit, 0);
		while ((target = (struct unit_datum *)object_iterator_next(&iterator)) != NULL)
		{
			real_point3d feet, head, nearest;
			real_vector3d body, to_target;
			real along, length, distance;

			if (iterator.index==biped_index)
				continue;
			if (TEST_FLAG(target->object.damage_flags, _object_dead_bit) ||
				target->object.parent_object_index!=NONE ||
				!game_team_is_enemy(biped->object.owner_team_index, target->object.owner_team_index))
			{
				continue;
			}
			/* (its body: its origin to as far above its centre) */
			feet = target->object.position;
			head = target->object.bounding_sphere_center;
			head.z += target->object.bounding_sphere_center.z - feet.z;
			vector_from_points3d(&feet, &head, &body);
			length = magnitude_squared3d(&body);
			/* (the body's point nearest the aim's line) */
			vector_from_points3d(&eye, &feet, &to_target);
			along = 0.0f;
			if (length>0.0f)
			{
				real_vector3d w;
				real a = dot_product3d(&body, &biped->unit.aiming_vector);
				real denominator = length - a * a;

				w = to_target;
				if (denominator>0.0001f)
					along = (a * dot_product3d(&w, &biped->unit.aiming_vector) - dot_product3d(&w, &body)) / denominator;
				along = along<0.0f ? 0.0f : (along>1.0f ? 1.0f : along);
			}
			nearest.x = feet.x + body.i * along;
			nearest.y = feet.y + body.j * along;
			nearest.z = feet.z + body.k * along;
			vector_from_points3d(&eye, &nearest, &to_target);
			distance = magnitude3d(&to_target);
			/* (the autoaim level is full inside half its range and half its angle,
			aim_assist.c compute_attenuation; Halo 2's lunge asks for level >= 1,
			unknown_14b560.cpp, unit +0x1e4. The tag test's real engine, range 6:
			dash to 3.00 wu, none at 3.08) */
			if (distance<0.001f || distance>weapon_definition->weapon.port_lunge_range*0.5f ||
				dot_product3d(&to_target, &biped->unit.aiming_vector)<distance*cosf(weapon_definition->weapon.port_lunge_angle*0.5f))
			{
				continue;
			}
			if (best_index==NONE || distance<best_distance)
			{
				best_index = iterator.index;
				best_distance = distance;
			}
		}
	}
	if (best_index!=NONE)
	{
		real_vector3d between;

		/* (Halo 2's lunge distance: between the units' positions) */
		vector_from_points3d(&biped->object.position, &object_get(best_index)->object.position, &between);
		best_distance = magnitude3d(&between);
	}
	*distance_out = best_distance;
	return best_index;
}

/* the old lunge (a lunging weapon without _weapon_h2_melee_bit): the
nearest living enemy player in its lunge range and angle, carried at it
until the strike */
static void biped_lunge_begin(
	long biped_index,
	long weapon_index)
{
	struct weapon_definition *weapon_definition;
	long slot = biped_melee_slot(biped_index);
	real distance;
	long target_index;

	if (biped_melees[slot].biped_index==biped_index)
	{
		biped_melees[slot].target_index = NONE;
		biped_melees[slot].phase = _biped_melee_strike;
		biped_melees[slot].variant = NONE;
	}
	if (weapon_index==NONE)
		return;
	weapon_definition = weapon_definition_get(weapon_get(weapon_index)->definition_index);
	if (!TEST_FLAG(weapon_definition->weapon.flags, _weapon_melee_lunges_bit) || weapon_definition->weapon.port_lunge_range<=0.0f)
		return;
	target_index = biped_lunge_find_target(biped_index, weapon_definition, &distance);
	if (target_index!=NONE)
	{
		if (biped_melees[slot].biped_index!=biped_index)
		{
			biped_melees[slot].cooldown_until = 0;
			biped_melees[slot].moving = FALSE;
		}
		biped_melees[slot].biped_index = biped_index;
		biped_melees[slot].h2 = FALSE;
		biped_melees[slot].target_index = target_index;
		biped_melees[slot].phase = _biped_melee_lunge;
		biped_melees[slot].variant = NONE;
		biped_melees[slot].airborne = FALSE;
	}
	if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
	{
		void platform_log(char const *format, ...);

		platform_log("lunge: biped %08lx tick %ld: %s (%.2f units, range %.2f)", (unsigned long)biped_index, (long)game_time_get(),
			target_index!=NONE ? "at an enemy" : "none in range", distance, weapon_definition->weapon.port_lunge_range);
	}
}

/* Halo 2's melee's start (above): its phase, target, animations and timing;
FALSE when it may not melee (a lunging weapon's cooldown) */
static boolean biped_h2_melee_begin(
	long biped_index,
	long weapon_index,
	boolean trigger)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct weapon_definition *weapon_definition = weapon_definition_get(weapon_get(weapon_index)->definition_index);
	long slot = biped_melee_slot(biped_index);
	boolean lunges = TEST_FLAG(weapon_definition->weapon.flags, _weapon_melee_lunges_bit);
	long target_index = NONE;
	real distance = 0.0f;
	struct animation *animation;
	short ticks, attack, count;

	if (biped_melees[slot].biped_index!=biped_index)
	{
		biped_melees[slot].biped_index = biped_index;
		biped_melees[slot].cooldown_until = 0;
		biped_melees[slot].moving = FALSE;
	}
	if (lunges && game_time_get()<biped_melees[slot].cooldown_until)
		return FALSE;
	biped_melees[slot].target_index = NONE;
	biped_melees[slot].phase = _biped_melee_strike;
	biped_melees[slot].variant = NONE;
	biped_melees[slot].lunge_at_ticks = NONE;
	biped_melees[slot].airborne = TEST_FLAG(biped->biped.flags, _biped_airborne_bit);
	if (lunges && trigger && weapon_definition->weapon.port_lunge_range>0.0f)
	{
		target_index = biped_lunge_find_target(biped_index, weapon_definition, &distance);
		if (target_index!=NONE && distance<=BIPED_LUNGE_MINIMUM_DISTANCE)
			target_index = NONE;
		if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
		{
			void platform_log(char const *format, ...);
			short local_player_index = unit_get_local_player_index(biped_index);

			platform_log("lunge: biped %08lx tick %ld: %s %08lx (%.2f units; aim assist target %08lx, autoaim level %.2f)",
				(unsigned long)biped_index, (long)game_time_get(), target_index!=NONE ? "at" : "none",
				(unsigned long)target_index, distance,
				(unsigned long)(local_player_index!=NONE ? player_control_get_target_object_index(local_player_index) : NONE),
				local_player_index!=NONE ? player_control_get_autoaim_level(local_player_index) : 0.0f);
		}
	}
	biped_melees[slot].h2 = TRUE;
	biped_melees[slot].end_at_ticks = NONE;
	if (target_index!=NONE &&
		(animation = biped_melee_first_person_animation(weapon_index, biped_melees[slot].airborne ?
			_first_person_weapon_animation_melee_lunge_airborne : _first_person_weapon_animation_melee_lunge, 0, NULL)) != NULL)
	{
		/* (Halo 2's lunge, unknown_0a76b0.cpp function_e9a20 mode 2: the
		dash, up to 2 seconds, carried at the target by the melee move
		(biped_melee_move_update) until its planner has 4 ticks left (7
		airborne: Halo 2's 0.15 / 0.22 s, rounded as it does), then the
		lunge's strike, its hit at its key frame) */
		short key = animation->private_key_frame_index>0 ? animation->private_key_frame_index : animation->frame_count / 2;
		short frames = animation->frame_count>2 ? animation->frame_count : 2;

		frames = frames>BIPED_LUNGE_MAXIMUM_STRIKE_TICKS ? BIPED_LUNGE_MAXIMUM_STRIKE_TICKS : frames;
		key = key>=frames ? frames - 1 : key;
		ticks = (short)(BIPED_LUNGE_MAXIMUM_DASH_TICKS + frames);
		attack = (short)(frames - key);
		attack = attack<1 ? 1 : attack;
		biped_melees[slot].target_index = target_index;
		biped_melees[slot].phase = _biped_melee_dash;
		biped_melees[slot].lunge_at_ticks = frames;
		if (animation->private_second_key_frame_index>key && animation->private_second_key_frame_index<frames)
			biped_melees[slot].end_at_ticks = (short)(frames - animation->private_second_key_frame_index);
		biped_melees[slot].cooldown_until = game_time_get() + BIPED_LUNGE_COOLDOWN_TICKS;
		biped_melee_move_begin(biped_index, target_index, TRUE);
	}
	else
	{
		animation = biped_melee_first_person_animation(weapon_index, _first_person_weapon_animation_melee, 0, &count);
		if (count>1)
		{
			biped_melees[slot].variant = (short)((game_time_get() + DATUM_INDEX_TO_ABSOLUTE_INDEX(biped_index) * 7) % count);
			animation = biped_melee_first_person_animation(weapon_index, _first_person_weapon_animation_melee,
				biped_melees[slot].variant, NULL);
		}
		if (!animation)
			return FALSE;
		ticks = animation->frame_count;
		if (animation->private_second_key_frame_index>animation->private_key_frame_index &&
			animation->private_second_key_frame_index<ticks)
		{
			ticks = animation->private_second_key_frame_index;
		}
		ticks = ticks>120 ? 120 : (ticks<2 ? 2 : ticks);
		attack = (short)(ticks - animation->private_key_frame_index);
		attack = attack<1 ? 1 : (attack>=ticks ? ticks - 1 : attack);
		/* (Halo 2's melee with a target - the one in its window, a
		player's seen - slides it there: function_e9a20 mode 1, dee60; its
		end frame is this strike's end) */
		biped_melees[slot].end_at_ticks = 0;
		{
			long melee_target_index = biped_melee_find_target(biped_index, lunges);

			if (melee_target_index!=NONE && (biped->unit.player_index==NONE || biped_melee_sees(biped_index, melee_target_index)))
			{
				biped_melee_move_begin(biped_index, melee_target_index, FALSE);
				target_index = melee_target_index;
			}
		}
	}
	biped->biped.player_melee_ticks = (char)ticks;
	biped->biped.player_melee_attack_tick = (char)attack;
	if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
	{
		void platform_log(char const *format, ...);

		platform_log("melee: biped %08lx tick %ld: %s%s, variant %d, %d ticks, hit at %d left%s (%.2f units)",
			(unsigned long)biped_index, (long)game_time_get(),
			biped_melees[slot].phase==_biped_melee_dash ? "dash" : biped_melees[slot].phase==_biped_melee_lunge ? "lunge" : "strike",
			biped_melees[slot].airborne ? " airborne" : "", (int)biped_melees[slot].variant, (int)ticks, (int)attack,
			target_index!=NONE ? " at an enemy" : "", distance);
	}
	return TRUE;
}

static long biped_lunge_target(
	long biped_index)
{
	long slot = biped_melee_slot(biped_index);
	long target_index = biped_melees[slot].biped_index==biped_index ? biped_melees[slot].target_index : NONE;

	if (target_index!=NONE && (!object_try_and_get_and_verify_type(target_index, _object_mask_unit) ||
		TEST_FLAG(object_get(target_index)->object.damage_flags, _object_dead_bit)))
	{
		biped_melees[slot].target_index = NONE;
		target_index = NONE;
	}
	return target_index;
}

static void biped_lunge_update(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	long slot = biped_melee_slot(biped_index);
	long target_index = biped_lunge_target(biped_index);
	real_vector3d to_target;
	real distance;
	short ticks_left;

	/* (Halo 2's dash over - its melee move 4 ticks from its end, 7
	airborne, or over: unknown_0a76b0.cpp unit_action_melee_attack_update -
	the lunge's strike, its animations) */
	if (biped_melees[slot].biped_index==biped_index && biped_melees[slot].phase==_biped_melee_dash)
	{
		long close_ticks = biped_melees[slot].airborne ? 7 : 4;

		if (biped->biped.player_melee_ticks>biped_melees[slot].lunge_at_ticks &&
			(!biped_melees[slot].moving || biped_melees[slot].move.ticks_left<0 ||
				(biped_melees[slot].move.counter>0 && biped_melees[slot].move.ticks_left<=close_ticks)))
		{
			biped->biped.player_melee_ticks = (char)(biped_melees[slot].lunge_at_ticks + 1);
		}
		if (biped->biped.player_melee_ticks<=biped_melees[slot].lunge_at_ticks + 1)
		{
			biped_melees[slot].phase = _biped_melee_lunge;
			first_person_weapon_message_from_unit(biped_index, _first_person_weapon_message_melee);
			unit_animation_start_action(biped_index, _unit_animation_action_melee);
		}
	}
	if (biped_melees[slot].biped_index==biped_index && biped_melees[slot].h2)
		return;
	if (target_index==NONE)
		return;
	vector_from_points3d(&biped->object.bounding_sphere_center, &object_get(target_index)->object.bounding_sphere_center, &to_target);
	distance = magnitude3d(&to_target);
	ticks_left = (short)(biped->biped.player_melee_ticks-biped->biped.player_melee_attack_tick);
	/* (to a strike's reach of it by the strike) */
	if (distance>0.4f && ticks_left>0)
	{
		real speed = (distance-BIPED_LUNGE_REACH)/(real)ticks_left;

		scale_vector3d(&to_target, speed/distance, &biped->object.translational_velocity);
	}
}

static void biped_lunge_strike(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	long slot = biped_melee_slot(biped_index);
	long target_index = biped_lunge_target(biped_index);
	boolean lunge = biped_melees[slot].biped_index==biped_index && biped_melees[slot].phase!=_biped_melee_strike;

	if (target_index!=NONE)
	{
		real_vector3d aiming = biped->unit.aiming_vector;
		real_vector3d to_target;

		vector_from_points3d(&biped->object.bounding_sphere_center, &object_get(target_index)->object.bounding_sphere_center, &to_target);
		if (normalize3d(&to_target)>0.0f)
			biped->unit.aiming_vector = to_target;
		unit_cause_player_melee_damage_lunge(biped_index, lunge);
		biped->unit.aiming_vector = aiming;
		biped_melees[slot].target_index = NONE;
	}
	else
	{
		unit_cause_player_melee_damage_lunge(biped_index, lunge);
	}
}

/* (units.c, first_person_weapons.c) the animations of a player's Halo 2
melee: its first-person animation's slot (NONE: the melee's) and the
third-person weapon class's (NONE: this engine's), and the strike's
variant (NONE: any) */
short biped_melee_animation(
	long unit_index,
	boolean first_person,
	short *variant)
{
	long slot = biped_melee_slot(unit_index);
	struct biped_datum *biped;
	boolean airborne;

	*variant = NONE;
	if (!object_try_and_get_and_verify_type(unit_index, _object_mask_biped) || biped_melees[slot].biped_index!=unit_index)
		return NONE;
	biped = biped_get(unit_index);
	if (!biped->biped.player_melee_ticks)
		return NONE;
	airborne = biped_melees[slot].airborne;
	switch (biped_melees[slot].phase)
	{
	case _biped_melee_dash:
		return first_person ?
			(airborne ? _first_person_weapon_animation_melee_dash_airborne : _first_person_weapon_animation_melee_dash) :
			(airborne ? _unit_weapon_class_animation_leap_airborne : _unit_weapon_class_animation_leap_start);
	case _biped_melee_lunge:
		return first_person ?
			(airborne ? _first_person_weapon_animation_melee_lunge_airborne : _first_person_weapon_animation_melee_lunge) :
			(airborne ? _unit_weapon_class_animation_melee_continuous : _unit_weapon_class_animation_leap_melee);
	}
	*variant = biped_melees[slot].variant;
	return NONE;
}


static void biped_make_footstep(
	long biped_index,
	short event_index,
	short contact_point_index);
static void biped_bumped_object(
	long biped_index,
	long object_index,
	real_vector3d const *old_velocity);
#ifdef HALO_LINUX
extern boolean h2_player_physics_level(void);
#endif

#ifdef HALO_LINUX
/* port: Halo 2's AI moves by its animations' root motion - a Grunt's combat
run 1.26 wu/s, a Jackal's 2.91, an Elite's 2.22, a patrol walk 0.4-0.5 -;
only a player moves at the globals' speeds. This engine makes Halo 2's
bipeds on the stock multiplayer biped, which uses player physics: every AI
ran at the player's 2.25 / 2.0 wu/s (and walked at its walking speed). Test
range, 05a's landing zone, the H2EK tag test: Grunts 1.24-1.36 wu/s,
Jackals 2.79-2.83, Elites 2.17-2.33 - each its animation's root motion; ours
2.0-2.2 for all three (AUDIT h2audit2-runs). An actor's biped on a Halo 2
level whose animation now carries root motion moves by it, as Halo CE's
own non-player bipeds do; one without it (a graph's move with no frame
info) keeps the player's speeds. HALO_H2_AI_PLAYER_SPEEDS=1: the old rule */
static boolean biped_h2_ai_root_motion(
	struct biped_datum const *biped,
	struct animation const *animation)
{
	static int old = -1;

	if (old < 0)
		old = getenv("HALO_H2_AI_PLAYER_SPEEDS") != NULL;
	return !old && animation != NULL && animation->frame_info_type != _animation_frame_info_none &&
		biped->unit.player_index == NONE && biped->unit.actor_index != NONE && h2_player_physics_level_fast();
}
#endif

#ifdef HALO_LINUX
static int biped_trace_jump(void)
{
	static int trace = -1;

	if (trace < 0)
		trace = getenv("HALO_TRACE_JUMP") ? MAX(1, atoi(getenv("HALO_TRACE_JUMP"))) : 0;
	return trace;
}
#endif

#ifdef HALO_LINUX
/* port: Halo 2's jump's counters, a biped's (bipeds.cpp +0x39c, +0x39e):
the ticks since it last jumped and how long its jump has been held; every
machine counts the same (the lockstep's ticks), not saved */
struct biped_h2_jump
{
	long biped_index;
	char since_jump;
	char held;
};

static struct biped_h2_jump biped_h2_jumps[64];

static struct biped_h2_jump *biped_h2_jump_get(
	long biped_index)
{
	struct biped_h2_jump *jump = &biped_h2_jumps[DATUM_INDEX_TO_ABSOLUTE_INDEX(biped_index) & 63];

	if (jump->biped_index != biped_index)
	{
		jump->biped_index = biped_index;
		jump->since_jump = SCHAR_MAX;
		jump->held = 0;
	}
	return jump;
}
#endif

static void biped_falling_damage(
	long biped_index,
	real collision_velocity);
static void biped_start_landing(
	long biped_index,
	real landing_velocity);
static void biped_update_jumping(
	long biped_index,
	struct unit_animation_update_data *animation);
#ifdef HALO_LINUX
#include <stdlib.h>
struct biped_physics;
boolean biped_far_cut_skip(long biped_index, struct biped_physics *physics);
#endif
static void biped_update_physics(
	struct biped_physics *physics);
static void biped_snap_facing(
	long biped_index);

/* ---------- globals */

boolean debug_biped_physics = FALSE;
boolean debug_biped_skip_update = FALSE;
boolean debug_biped_skip_collision = FALSE;
boolean debug_biped_limp_body_disable = FALSE;
boolean rider_ejection = TRUE;
/* port, tests: the unit whose melee "@melee" presses next tick (main.c),
and whether by its primary trigger (the sword's lunge) */
long biped_test_melee_unit_index = NONE;
boolean biped_test_melee_trigger = FALSE;

static struct profile_section biped_update_section = {"biped_update", NONE, TRUE};

extern boolean debug_objects_biped_autoaim_pills;
extern boolean debug_objects_biped_physics_pills;

static real_vector3d const fudge_vectors[27] =
{
	{ { 0.f, 0.f, 0.f } },
	{ { 1.f, 0.f, 0.f } },
	{ { 0.f, 0.f, 1.f } },
	{ { 0.70710677f, 0.f, 0.70710677f } },
	{ { 0.57735026f, 0.57735026f, 0.57735026f } },
	{ { 0.57735026f, -0.57735026f, 0.57735026f } },
	{ { 0.70710677f, 0.70710677f, 0.f } },
	{ { 0.70710677f, -0.70710677f, 0.f } },
	{ { 0.f, 0.70710677f, 0.70710677f } },
	{ { 0.f, -0.70710677f, 0.70710677f } },
	{ { -1.f, 0.f, 0.f } },
	{ { 0.f, 1.f, 0.f } },
	{ { 0.f, -1.f, 0.f } },
	{ { -0.70710677f, -0.70710677f, 0.f } },
	{ { -0.70710677f, 0.70710677f, 0.f } },
	{ { -0.70710677f, 0.f, 0.70710677f } },
	{ { -0.57735026f, -0.57735026f, 0.57735026f } },
	{ { -0.57735026f, 0.57735026f, 0.57735026f } },
	{ { 0.f, 0.f, -1.f } },
	{ { 0.70710677f, 0.f, -0.70710677f } },
	{ { -0.70710677f, 0.f, -0.70710677f } },
	{ { 0.f, 0.70710677f, -0.70710677f } },
	{ { 0.f, -0.70710677f, -0.70710677f } },
	{ { 0.57735026f, 0.57735026f, -0.57735026f } },
	{ { 0.57735026f, -0.57735026f, -0.57735026f } },
	{ { -0.57735026f, -0.57735026f, -0.57735026f } },
	{ { -0.57735026f, 0.57735026f, -0.57735026f } },
};

/* ---------- public code */

char animation_left_foot_frame_index(
	struct animation const *animation)
{
	return animation->private_left_foot_frame_index;
}

char animation_right_foot_frame_index(
	struct animation const *animation)
{
	return animation->private_right_foot_frame_index;
}

void bipeds_initialize(
	void)
{
	return;
}
void bipeds_initialize_for_new_map(
	void)
{
	return;
}

void bipeds_dispose_from_old_map(
	void)
{
	return;
}

void bipeds_dispose(
	void)
{
	return;
}

void biped_place(
	long biped_index,
	struct scenario_object_datum *scenario_object)
{
	struct scenario_biped_datum *scenario_biped = (struct scenario_biped_datum *)scenario_object;

	unit_place(biped_index, &scenario_biped->unit);
	object_add_scenario_permutation(biped_index, &scenario_biped->permutation);

	return;
}

void biped_delete(
	long biped_index)
{
	return;
}

void biped_reset(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	csmemset(&biped->biped, 0, sizeof(biped->biped));
	biped->biped.ground_plane = depths_of_hell;
	biped->biped.last_falling_communication_time = NONE;

	return;
}

void biped_disconnect_from_structure_bsp(
	long biped_index)
{
	struct biped_datum *biped;

	biped = biped_get(biped_index);
	biped->biped.support_surface_index = NONE;
	biped->biped.pathfinding_surface_index = NONE;
	biped->biped.last_pathfinding_surface_index = NONE;

	return;
}

void biped_get_physics_pill(
	long biped_index,
	real_point3d *base,
	real *height,
	real *width)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	object_get_origin(biped_index, base);
	if (!TEST_FLAG(definition->biped.flags, _biped_pill_centered_at_origin_bit))
		base->z += definition->biped.collision_radius;

	if (!TEST_FLAG(definition->biped.flags, _biped_spherical_bit) &&
		(biped->unit.player_index!=NONE ||
		TEST_FLAG(biped->object.flags, _object_movie_star_bit)))
	{
		*height = definition->biped.collision_height_standing +
			(definition->biped.collision_height_crouching -
			definition->biped.collision_height_standing)*biped->biped.crouch -
			2.f*definition->biped.collision_radius;
	}
	else
	{
		*height = 0.f;
	}
	*width = definition->biped.collision_radius;

	return;
}

void biped_stop_melee_attack(
	long biped_index)
{
	struct biped_datum *biped;

	biped = biped_try_and_get(biped_index);
	if (biped)
		biped->biped.player_melee_ticks = 0;

	return;
}

void biped_start_limp_body_physics(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	boolean uses_limp_body_physics = TEST_FLAG(
		biped_definition_get(biped->definition_index)->biped.flags,
		_biped_uses_limp_body_physics_bit);

	if (!debug_biped_limp_body_disable &&
		uses_limp_body_physics &&
		TEST_FLAG(biped->object.flags, _object_at_rest_bit) &&
		!TEST_FLAG(biped->biped.flags, _biped_airborne_bit) &&
		!TEST_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit))
	{
#ifdef HALO_LINUX
		/* (perf/h2-render-nodes) the limp body moves every node from the
		matrices as they are: the render-only ones the last compute left to
		the render made now (port/linux/game/h2_render_nodes.c) */
		{
			extern void h2_render_nodes_complete(long object_index);
			h2_render_nodes_complete(biped_index);
		}
#endif
		biped->biped.limp_body_current_relaxation_iterations = 0;
		biped->biped.limp_body_max_relaxation_iterations =
			(byte)biped_limp_noodle_get_max_relaxation_iterations(biped_index);
		SET_FLAG(biped->object.flags, _object_do_not_recompute_node_matrices_bit, TRUE);
		SET_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit, TRUE);
	}

	return;
}

void biped_stop_limp_body_physics(
	long biped_index)
{
	struct biped_datum *biped;
	struct biped_definition *definition;

	biped = biped_get(biped_index);
	definition = biped_definition_get(biped->definition_index);
	if (TEST_FLAG(definition->biped.flags, _biped_uses_limp_body_physics_bit) &&
		TEST_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit))
	{
		SET_FLAG(biped->object.flags, _object_do_not_recompute_node_matrices_bit, FALSE);
		SET_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit, FALSE);
	}

	return;
}

static void biped_bumped_object(
	long biped_index,
	long object_index,
	real_vector3d const *old_velocity)
{
	struct biped_datum *biped = biped_get(biped_index);
	char bump_ticks;

	biped_definition_get(biped->definition_index);
	bump_ticks = biped->biped.bump_ticks;
	if (bump_ticks < 0)
	{
		if (object_index == NONE)
			biped->biped.bump_ticks = bump_ticks + 1;
		else
			biped->biped.bump_ticks = -15;
	}
	else if (object_index != NONE)
	{
		struct object_datum *object = object_get(object_index);

		ai_handle_bump(biped_index, object_index, old_velocity);
		if (biped->unit.player_index != NONE ||
			recorded_animation_controlling_unit(biped_index))
		{
			if (biped->biped.bump_object_index != object_index)
			{
				biped->biped.bump_object_index = object_index;
				biped->biped.bump_ticks = 0;
			}
			else
			{
				biped->biped.bump_ticks++;
				if (biped->biped.bump_ticks > 3)
				{
					if (object->object.type == _object_type_biped && cheat.bump_possession)
					{
						short local_player_index = unit_get_local_player_index(biped_index);

						if (local_player_index != NONE)
						{
							((struct biped_datum *)object)->biped.bump_ticks = -15;
							players_set_local_player_unit(local_player_index, object_index);
						}
					}
					biped->biped.bump_ticks = -15;
				}
			}
		}
	}

	return;
}

static void biped_falling_damage(
	long biped_index,
	real collision_velocity)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	struct game_globals_falling_damage *falling_damage;
	boolean immune;
	real falling_velocity;

#ifdef HALO_LINUX
	/* port: a map whose globals have no falling damage takes none (ui.map:
	the Halo 3 menus' characters stand in its scenes, menu_scene_objects.c) */
	if (scenario_get_game_globals()->falling_damage.count < 1)
		return;
#endif
	falling_damage = TAG_BLOCK_GET_ELEMENT(
		&scenario_get_game_globals()->falling_damage,
		0,
		struct game_globals_falling_damage);
#ifdef HALO_LINUX
	if (biped_trace_jump() && collision_velocity > 0.05f)
		platform_log("fall trace: biped %d player %d speed %.5f (a fall of %.2f) damage from %.5f to %.5f deadly %.5f",
			(int)DATUM_INDEX_TO_ABSOLUTE_INDEX(biped_index), (int)DATUM_INDEX_TO_ABSOLUTE_INDEX(biped->unit.player_index),
			collision_velocity, collision_velocity * collision_velocity / (2.f * global_gravity),
			falling_damage->runtime_minimum_damage_velocity, falling_damage->runtime_maximum_damage_velocity,
			falling_damage->runtime_maximum_falling_velocity);
#endif
	immune =
		TEST_FLAG(biped->unit.flags, _unit_no_falling_damage_bit) ||
		TEST_FLAG(definition->biped.flags, _biped_immune_to_falling_damage_bit);
	falling_velocity = biped->object.translational_velocity.k;
#ifdef HALO_LINUX
	/* port: a Halo 2 level's player is not hurt by falling while a
	cutscene plays or he is outside the loaded BSP (04a's C04_intro moves the
	level to a cinematic BSP his unit is outside of: it fell 80 ticks and
	died of falling at maximum velocity, the cutscene reverted and was
	skipped); the out-of-world rule in h2_scripts.c handles a real fall */
	{
		boolean h2_scripts_level(void);

		if (biped->unit.player_index != NONE && h2_scripts_level_fast() &&
			(cinematic_in_progress() || biped->object.location.cluster_index == NONE))
		{
			immune = TRUE;
		}
	}
#endif

	if (!cheat.jetpack || biped->unit.player_index == NONE)
	{
		if (collision_velocity > falling_damage->runtime_minimum_damage_velocity)
		{
			if (!immune)
			{
				struct damage_data damage;

				damage_data_new(&damage, falling_damage->falling_damage.index);
				damage.scale =
					(collision_velocity - falling_damage->runtime_minimum_damage_velocity) /
					(falling_damage->runtime_maximum_damage_velocity -
						falling_damage->runtime_minimum_damage_velocity);
				damage.scale = PIN(
					damage.scale,
					0.f,
					1.f);
				object_cause_damage(&damage, biped_index, NONE, NONE, NONE, NULL);
			}
		}
		else if (!TEST_FLAG(definition->biped.flags, _biped_flying_bit) &&
			falling_velocity <
				-falling_damage->runtime_maximum_falling_velocity)
		{
			if (!immune && !TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
			{
				struct damage_data damage;

				damage_data_new(&damage, falling_damage->maximum_distance_damage.index);
				object_cause_damage(&damage, biped_index, NONE, NONE, NONE, NULL);
			}

			/* (port: not the host's biped on a client, which the host erases:
			the delete was refused, and logged as done) */
			if (!game_engine_running() &&
				TEST_FLAG(biped->object.flags, _object_outside_of_map_bit) &&
				player_index_from_unit_index(biped_index) == NONE &&
				network_objects_may_delete(biped_index))
			{
				long actor_index = biped->unit.swarm_actor_index;

				if (actor_index == NONE)
					actor_index = biped->unit.actor_index;
				error(
					_error_silent,
					"WARNING: biped %s (%s) fell outside world and was erased",
					tag_name_strip_path(tag_get_name(biped->definition_index)),
					ai_debug_describe_actor(
						actor_index,
						biped_index,
						TRUE,
						temporary,
						256));
				object_delete(biped_index);
			}
		}
	}

	return;
}

boolean biped_flying_through_air(
	long biped_index)
{
	struct biped_datum *biped;
	struct biped_definition *definition;

	biped = biped_get(biped_index);
	definition = biped_definition_get(biped->definition_index);

	return biped->biped.airborne_ticks>3 &&
		(!TEST_FLAG(definition->biped.flags, _biped_flying_bit) ||
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit));
}

static void biped_start_landing(
	long biped_index,
	real landing_velocity)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	real minimum_soft_landing_velocity =
		definition->biped.minimum_soft_landing_velocity * (1.f / TICKS_PER_SECOND);
	real minimum_hard_landing_velocity =
		definition->biped.minimum_hard_landing_velocity * (1.f / TICKS_PER_SECOND);

	short landing_type;
	real velocity;
	real velocity_range;
	real recovery_time;

	if (landing_velocity < minimum_soft_landing_velocity)
		return;

	if (landing_velocity < minimum_hard_landing_velocity)
	{
		velocity = landing_velocity - minimum_soft_landing_velocity;
		velocity_range =
			minimum_hard_landing_velocity - minimum_soft_landing_velocity;
		recovery_time = definition->biped.maximum_soft_landing_time;
		landing_type = 0;
	}
	else
	{
		velocity = landing_velocity;
		velocity_range =
			definition->biped.maximum_hard_landing_velocity *
				(1.f / TICKS_PER_SECOND) - minimum_hard_landing_velocity;
		recovery_time = definition->biped.maximum_hard_landing_time;
		landing_type = 1;
	}

	recovery_time *= TICKS_PER_SECOND;
#ifdef HALO_LINUX
	/* port: Halo 2's (bipeds.cpp function_e4330, on its levels): the same
	formulas - the hard one not less its minimum, as both games - its time
	rounded to ticks, not cut, and none at all under half a tick */
	if (h2_player_physics_level_fast())
	{
		if (velocity_range > 0.f)
		{
			long ticks = (long)floorf(recovery_time * PIN(velocity / velocity_range, 0.f, 1.f) + 0.5f);

			if (ticks > 0)
			{
				biped->biped.landing = landing_type;
				biped->biped.landing_recovery_counter = 0;
				biped->biped.landing_recovery_time = (char)MIN(ticks, SCHAR_MAX);
			}
		}
		return;
	}
#endif
	if (velocity_range > 0.f)
	{
		velocity /= velocity_range;
		velocity = PIN(velocity, 0.f, 1.f);
		biped->biped.landing = landing_type;
		biped->biped.landing_recovery_counter = 0;
		biped->biped.landing_recovery_time =
			(char)(long)(recovery_time * velocity);
	}

	return;
}

void biped_adjust_placement(
	long biped_index,
	struct object_placement_data *data)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	unsigned long flags = definition->biped.flags;

	if (TEST_FLAG(flags, _biped_pill_centered_at_origin_bit) &&
		!TEST_FLAG(flags, _biped_flying_bit))
	{
		real height_offset = definition->biped.collision_radius;

		data->position.x += data->up.i*height_offset;
		data->position.y += data->up.j*height_offset;
		data->position.z += data->up.k*height_offset;
	}

	return;
}

void biped_export_function_values(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *biped_definition = biped_definition_get(biped->definition_index);
	real *function_values = biped->object.incoming_function_values;
	short *function_modes = biped_definition->biped.function_modes;
	long function_index;

	for (function_index = NUMBER_OF_INCOMING_OBJECT_FUNCTIONS; function_index; --function_index, ++function_modes, ++function_values)
	{
		if (*function_modes!=_biped_function_none)
		{
			real function_value = 0.0f;

			switch (*function_modes)
			{
			case _biped_function_flying_speed:
				function_value = magnitude3d(&biped->object.translational_velocity)/(biped_definition->biped.flying_velocity/(real)TICKS_PER_SECOND);
				function_value = PIN(function_value, 0.0f, 1.0f);
				break;
			}

			*function_values = function_value;
		}
	}

	return;
}

void biped_get_sight_position(
	long biped_index,
	short estimate_mode,
	real_point3d const *estimated_body_position,
	real_vector3d *desired_facing,
	real_vector3d const *desired_gun_offset,
	real_point3d *sight_position)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 759,
		(estimate_mode == _unit_estimate_none) ||
		(estimated_body_position != NULL));
	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 760,
		(estimate_mode != _unit_estimate_gun_position) ||
		(desired_facing != NULL));

	if (estimate_mode==_unit_estimate_none)
		object_get_origin(biped_index, sight_position);
	else
		*sight_position = *estimated_body_position;

	if (estimate_mode==_unit_estimate_gun_position)
	{
		real_vector3d left;

		match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 775, desired_facing && desired_gun_offset);

		left.i = -desired_facing->j;
		left.j = desired_facing->i;
		left.k = 0.f;

		{
			real forward_distance = desired_gun_offset->i;

			sight_position->x += desired_facing->i*forward_distance;
			sight_position->y += desired_facing->j*forward_distance;
			sight_position->z += desired_facing->k*forward_distance;
			{
				real sideways_distance = desired_gun_offset->j;

				sight_position->x += left.i*sideways_distance;
				sight_position->y += left.j*sideways_distance;
				sight_position->z += left.k*sideways_distance;
			}
		}
		sight_position->z += desired_gun_offset->k;
	}
	else
	{
		real crouch;

		switch (estimate_mode)
		{
		case _unit_estimate_head_standing:
			crouch = 0.f;
			break;

		case _unit_estimate_head_crouching:
			crouch = 1.f;
			break;

		default:
			crouch = biped->biped.crouch;
			break;
		}

		sight_position->z += (1.f-crouch)*definition->biped.standing_camera_height +
			crouch*definition->biped.crouching_camera_height;
	}

	return;
}

void biped_get_autoaim_pill(
	long biped_index,
	real_point3d *base,
	real_vector3d *height,
	real *width)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	short pelvis_node_index = definition->biped.runtime_pelvis_node_index;

	if (pelvis_node_index!=NONE &&
		definition->biped.runtime_head_node_index!=NONE)
	{
		real_matrix4x3 *pelvis_matrix = object_get_node_matrix(biped_index, pelvis_node_index);
		real_matrix4x3 *head_matrix = object_get_node_matrix(
			biped_index,
			definition->biped.runtime_head_node_index);

		if (TEST_FLAG(definition->biped.flags, _biped_spherical_bit))
		{
			midpoint3d(&pelvis_matrix->position, &head_matrix->position, base);
			*height = *global_zero_vector3d;
		}
		else
		{
			*base = pelvis_matrix->position;
			vector_from_points3d(&pelvis_matrix->position, &head_matrix->position, height);
		}

		*width = definition->biped.autoaim_width;
	}
	else
	{
		real pill_height;
		real pill_width;

		biped_get_physics_pill(biped_index, base, &pill_height, &pill_width);
		base->z += pill_height*0.5f;
		scale_vector3d(global_up3d, pill_height*0.5f, height);
		*width = definition->biped.autoaim_width;
	}

	return;
}

boolean biped_fix_position(
	long biped_index,
	long line_of_sight_object_index,
	real_point3d const *new_position,
	real_point3d *final_position,
	real maximum_radius_fudge_factor,
	boolean fix_below_new_position,
	boolean dont_teleport,
	boolean use_radius_as_multiplier)
{
	boolean fixed = FALSE;

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 893,
		final_position || !dont_teleport);
	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 895,
		(HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)));
	if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] =
		_collision_user_bipeds;

	if (biped_index != NONE || line_of_sight_object_index != NONE)
	{
		boolean line_of_sight_only;
		real_point3d line_of_sight_position;
		struct biped_datum *biped;
		unsigned long collision_flags;
		real_point3d position;
		real pill_height;
		real pill_width;
		struct collision_model_instance line_of_sight_instance;
		short maximum_fudge_vector_count;

		if (line_of_sight_object_index != NONE)
		{
			real unused_radius;

			object_get_bounding_sphere(
				line_of_sight_object_index,
				&line_of_sight_position,
				&unused_radius);
		}

		line_of_sight_only = FALSE;
		if (biped_index == NONE)
		{
			biped_index = line_of_sight_object_index;
			line_of_sight_only = TRUE;
		}

		biped = biped_get(biped_index);
		{
			struct biped_definition *definition =
				biped_definition_get(biped->definition_index);

			collision_flags = TEST_FLAG(
				definition->biped.flags,
				_biped_passes_through_bipeds_bit) ?
				_collision_test_for_bipeds_passthrough_living_flags :
				_collision_test_for_bipeds_living_flags;
#ifdef HALO_LINUX
			/* port: (where it fits among the other players, as it moves:
			_biped_physics_in_pass_through_players_bit) */
			if (biped->unit.player_index != NONE && !network_coop_player_collisions())
				collision_flags |= FLAG(_collision_test_skip_player_bipeds_bit);
#endif
		}

		if (new_position)
		{
			real_point3d unused_pill_base;

			position = *new_position;
			biped_get_physics_pill(
				biped_index,
				&unused_pill_base,
				&pill_height,
				&pill_width);
		}
		else
		{
			biped_get_physics_pill(
				biped_index,
				&position,
				&pill_height,
				&pill_width);
		}

		if (line_of_sight_only)
			biped_index = NONE;

		maximum_fudge_vector_count = NUMBEROF(fudge_vectors) -
			(fix_below_new_position ? 0 : 9);
		if (line_of_sight_object_index != NONE)
		{
			collision_model_instance_new(
				&line_of_sight_instance,
				line_of_sight_object_index);
		}

		{
			real_vector3d left;
			real_vector3d pill_vector;
			short fudge_vector_index;

			cross_product3d(&biped->object.forward, &biped->object.up, &left);
			normalize3d(&left);
			scale_vector3d(global_up3d, pill_height, &pill_vector);
			if (use_radius_as_multiplier)
				maximum_radius_fudge_factor *= pill_width;

			for (fudge_vector_index = 0;
				!fixed && fudge_vector_index < maximum_fudge_vector_count;
				++fudge_vector_index)
			{
				real_point3d fixed_position;
				long cluster_index;
				struct collision_result pill_collision;
				struct collision_result line_collision;
				struct collision_model_test_pill_result model_pill_collision;

				if (fix_below_new_position)
				{
					real distance =
						maximum_radius_fudge_factor*fudge_vectors[fudge_vector_index].i;

					fixed_position.x = biped->object.forward.i*distance + position.x;
					fixed_position.y = biped->object.forward.j*distance + position.y;
					fixed_position.z = biped->object.forward.k*distance + position.z;
					distance = maximum_radius_fudge_factor*fudge_vectors[fudge_vector_index].j;
					fixed_position.x += left.i*distance;
					fixed_position.y += left.j*distance;
					fixed_position.z += left.k*distance;
					distance = maximum_radius_fudge_factor*fudge_vectors[fudge_vector_index].k;
					fixed_position.x += biped->object.up.i*distance;
					fixed_position.y += biped->object.up.j*distance;
					fixed_position.z += biped->object.up.k*distance;
				}
				else
				{
					real_vector3d const *fudge_vector =
						&fudge_vectors[fudge_vector_index];

					fixed_position.x =
						maximum_radius_fudge_factor*fudge_vector->i + position.x;
					fixed_position.y =
						maximum_radius_fudge_factor*fudge_vector->j + position.y;
					fixed_position.z =
						maximum_radius_fudge_factor*fudge_vector->k + position.z;
				}

				cluster_index = scenario_leaf_index_from_point(&fixed_position) == NONE ?
					NONE :
					TAG_BLOCK_GET_ELEMENT(
						&global_structure_bsp_get()->leaves,
						scenario_leaf_index_from_point(&fixed_position) & LONG_MAX,
						struct structure_leaf)->cluster_index;
				if (cluster_index != NONE &&
					collision_fix_pill(
						collision_flags,
						&fixed_position,
						pill_width*2.f,
						pill_height,
						pill_width,
						biped_index,
						&fixed_position) &&
					!collision_test_pill(
						collision_flags,
						&fixed_position,
						&pill_vector,
						pill_width,
						biped_index,
						&pill_collision) &&
					(line_of_sight_object_index == NONE ||
						(!collision_model_test_pill(
							&line_of_sight_instance,
							&fixed_position,
							&pill_vector,
							pill_width,
							&model_pill_collision) &&
						(!collision_test_line(
							collision_flags,
							&fixed_position,
							&line_of_sight_position,
							biped_index,
							&line_collision) ||
							line_collision.object_index == line_of_sight_object_index) &&
						(!collision_test_line(
							collision_flags,
							&line_of_sight_position,
							&fixed_position,
							line_of_sight_object_index,
							&line_collision) ||
							line_collision.object_index == biped_index))))
				{
					struct biped_definition *definition =
						biped_definition_get(biped->definition_index);
					struct location fixed_location;

					scenario_location_from_point(&fixed_location, &fixed_position);
					match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 1054,
						fixed_location.cluster_index!=NONE);
					if (!TEST_FLAG(
						definition->biped.flags,
						_biped_pill_centered_at_origin_bit))
					{
						fixed_position.z -= definition->biped.collision_radius;
					}

					if (biped_index != NONE && !dont_teleport)
					{
						biped->object.position = fixed_position;
						object_compute_node_matrices_recursive(biped_index);
						object_translate(
							biped_index,
							&fixed_position,
							&fixed_location);
					}

					if (final_position)
						*final_position = fixed_position;
					fixed = TRUE;
				}
			}
		}
	}

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 1080,
		(HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
	if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;

	return fixed;
}

void biped_exit_seat_end(
	long biped_index,
	long seat_object_index)
{
	struct biped_datum *biped = biped_get(biped_index);

	biped_definition_get(biped->definition_index);

	biped->object.forward.k = 0.f;
	if (normalize3d(&biped->object.forward)==0.f)
		biped->object.forward = *global_forward3d;
	biped->object.up = *global_up3d;
	SET_FLAG(biped->biped.flags, _biped_airborne_bit, TRUE);

	if (!biped_fix_position(biped_index, seat_object_index, NULL, 0, 2.f, TRUE, FALSE, TRUE))
	{
		real_point3d center;
		real radius;

		object_get_bounding_sphere(seat_object_index, &center, &radius);
		if (!biped_fix_position(biped_index, seat_object_index, &center, 0, radius, TRUE, FALSE, FALSE))
			error(_error_silent, "couldn't teleport the biped out far enough from the vehicle...");
	}

	return;
}

static void biped_apply_rotation(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	real_vector3d axis = biped->object.angular_velocity;
	real angle = normalize3d(&axis);
	real cosine = (real)cos(angle);
	real sine = (real)sin(angle);

	rotate_vector_about_axis(&biped->object.forward, &axis, sine, cosine);
	normalize3d(&biped->object.forward);
	{
		real_vector3d rotated_up = biped->object.up;
		real_vector3d left;

		rotate_vector_about_axis(&rotated_up, &axis, sine, cosine);
		cross_product3d(&biped->object.forward, &rotated_up, &left);
		cross_product3d(&left, &biped->object.forward, &biped->object.up);
		if (normalize3d(&biped->object.up)==0.f)
		{
			biped->object.forward = *global_forward3d;
			biped->object.up = *global_up3d;
		}
	}

	return;
}

void biped_render_debug(
	long biped_index)
{
	real_point3d base;
	real_vector3d height_vector;
	real height;
	real width;

	if (debug_objects_biped_physics_pills)
	{
		biped_get_physics_pill(biped_index, &base, &height, &width);
		if (height>0.f)
		{
			scale_vector3d(global_up3d, height, &height_vector);
			render_debug_pill(TRUE, &base, &height_vector, width, global_real_argb_white);
		}
		else
		{
			render_debug_sphere(TRUE, &base, width, global_real_argb_white);
		}
	}

	if (debug_objects_biped_autoaim_pills)
	{
		biped_get_autoaim_pill(biped_index, &base, &height_vector, &width);
		if (magnitude_squared3d(&height_vector)>0.f)
			render_debug_pill(TRUE, &base, &height_vector, width, global_real_argb_red);
		else
			render_debug_sphere(TRUE, &base, width, global_real_argb_red);
	}

	return;
}

void biped_build_flying_axes(
	real_vector3d const *forward_vector,
	real_vector3d *left_vector,
	real_vector3d *up_vector)
{
	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 2993, forward_vector && left_vector && up_vector);

	*up_vector = *global_up3d;
	cross_product3d(up_vector, forward_vector, left_vector);
	if (normalize3d(left_vector)==0.f)
	{
		*up_vector = *global_forward3d;
		cross_product3d(up_vector, forward_vector, left_vector);
		normalize3d(left_vector);
	}

	cross_product3d(forward_vector, left_vector, up_vector);
	normalize3d(up_vector);

	match_vassert("c:\\halo\\SOURCE\\units\\bipeds.c", 3008,
		valid_real_vector3d_axes3(forward_vector, left_vector, up_vector),
		csprintf(
			temporary,
			"%s, %s, %s: assert_valid_real_vector3d_axes3(%f, %f, %f / %f, %f, %f / %f, %f, %f)",
			"forward_vector",
			"left_vector",
			"up_vector",
			forward_vector->i, forward_vector->j, forward_vector->k,
			up_vector->i, up_vector->j, up_vector->k,
			left_vector->i, left_vector->j, left_vector->k));

	return;
}

/* ---------- private code */

static long biped_find_ground_surface(
	long object_index,
	real_vector3d const *direction,
	real distance,
	real_point3d *point,
	real_vector3d *normal)
{
	struct biped_datum *biped = biped_get(object_index);
	struct collision_bsp *collision_bsp = global_collision_bsp_get();
	long surface_index = NONE;
	real_vector3d vector;
	real_point3d origin;
	struct collision_bsp_test_vector_result result;

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 1146, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)));
	if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] = _collision_user_bipeds;

	object_get_origin(object_index, &origin);
	/* Preserve January's inline schedule without owning point_from_line3d here. */
	origin.x = global_up3d->i*0.4f + origin.x;
	origin.y = global_up3d->j*0.4f + origin.y;
	origin.z = global_up3d->k*0.4f + origin.z;
	scale_vector3d(direction, distance, &vector);

	if (collision_bsp_test_vector(
		FLAG(_collision_test_front_facing_surfaces_bit),
		collision_bsp,
		0,
		NULL,
		&origin,
		&vector,
		REAL_MAX,
		&result))
	{
		surface_index = result.surface_index;
		if (point)
		{
			real_point3d const *line_point = &origin;
			real_vector3d const *line_vector = &vector;
			real line_t = result.t;

			point->x = line_vector->i*line_t + line_point->x;
			point->y = line_vector->j*line_t + line_point->y;
			point->z = line_vector->k*line_t + line_point->z;
		}
		if (normal)
			*normal = result.plane->n;
	}

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 1168, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
	if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;

	return surface_index;
}

long biped_approximate_surface_index(
	long biped_index,
	real_point3d *point)
{
	return biped_find_ground_surface(biped_index, global_down3d, 2.f, point, NULL);
}

long biped_find_pathfinding_surface_index(
	long biped_index,
	real_point3d *pathfinding_point)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	if (TEST_FLAG(definition->biped.flags, _biped_flying_bit) &&
		!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		biped->biped.pathfinding_surface_index = NONE;
		object_get_origin(biped_index, pathfinding_point);
	}
	else if (biped->biped.pathfinding_surface_index==NONE)
	{
		long time = game_time_get();

		if (time>biped->biped.last_pathfinding_attempt_time)
		{
			struct collision_bsp *collision_bsp = global_collision_bsp_get();
			real_point3d point = biped->biped.pathfinding_point;

			biped->biped.last_pathfinding_attempt_time = time;
			if (biped->biped.support_surface_index!=NONE)
			{
				real_point2d closest_point;

				collision_surface_find_closest_point2d(
					collision_bsp,
					biped->biped.support_surface_index,
					_z,
					TRUE,
					(real_point2d const *)&biped->biped.pathfinding_point,
					&closest_point);
				collision_surface_project_point2d(
					collision_bsp,
					biped->biped.support_surface_index,
					_z,
					TRUE,
					&closest_point,
					&point);
				biped->biped.pathfinding_surface_index = biped->biped.support_surface_index;
			}
			else if (biped->biped.last_pathfinding_surface_index!=NONE &&
				collision_surface_test_point2d(
					collision_bsp,
					biped->biped.last_pathfinding_surface_index,
					_z,
					TRUE,
					(real_point2d const *)&biped->biped.pathfinding_point))
			{
				biped->biped.pathfinding_surface_index = biped->biped.last_pathfinding_surface_index;
				collision_surface_project_point2d(
					collision_bsp,
					biped->biped.last_pathfinding_surface_index,
					_z,
					TRUE,
					(real_point2d const *)&biped->biped.pathfinding_point,
					&point);
				biped->biped.pathfinding_surface_index = biped->biped.last_pathfinding_surface_index;
			}

			if (biped->biped.pathfinding_surface_index==NONE)
				biped->biped.pathfinding_surface_index = biped_find_ground_surface(biped_index, global_down3d, 2.f, &point, NULL);
#ifdef HALO_LINUX
			/* port: on a Halo 2 level a floor of its instanced geometry (an
			object here, h2_level.c: 03a's crashed Pelican, rubble) is walked
			on by Halo 2's pathfinding; this engine's paths only the
			structure's surfaces, so the structure's floor a little further
			below stands in for it (the actor stood still, pathless) */
			if (biped->biped.pathfinding_surface_index==NONE && h2_player_physics_level_fast())
				biped->biped.pathfinding_surface_index = biped_find_ground_surface(biped_index, global_down3d, 4.f, &point, NULL);
#endif

			if (biped->biped.pathfinding_surface_index!=NONE)
			{
				biped->biped.pathfinding_point = point;
				biped->biped.last_pathfinding_surface_index = biped->biped.pathfinding_surface_index;
			}
		}
	}

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 1255, pathfinding_point);
	*pathfinding_point = biped->biped.pathfinding_point;

	return biped->biped.pathfinding_surface_index;
}

static void biped_verify_object_vectors(
	long biped_index,
	char const *state)
{
	struct biped_datum *biped = biped_get(biped_index);

	if (!valid_real_vector3d_axes2(&biped->object.forward, &biped->object.up))
	{
		struct biped_definition *definition = biped_definition_get(biped->definition_index);

		match_vassert("c:\\halo\\SOURCE\\units\\bipeds.c", 1373, FALSE,
			csprintf(
				temporary,
				"biped %s (%s%s%s): %s vector failure: (%f, %f, %f) / (%f, %f, %f)",
				tag_name_strip_path(tag_get_name(biped->definition_index)),
				TEST_FLAG(definition->biped.flags, _biped_flying_bit)
					? "flying"
					: TEST_FLAG(definition->biped.flags, _biped_uses_player_physics_bit)
						? "player-physics"
						: TEST_FLAG(definition->biped.flags, _biped_climbs_anything_bit)
							? "climb"
							: "normal",
				TEST_FLAG(biped->object.damage_flags, _object_dead_bit) ? "/dead" : "",
				TEST_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit) ? "/limping" : "",
				state,
				biped->object.forward.i, biped->object.forward.j, biped->object.forward.k,
				biped->object.up.i, biped->object.up.j, biped->object.up.k));
	}

	return;
}

void biped_preprocess_node_orientations(
	long biped_index,
	struct real_orientation *node_orientations)
{
	biped_verify_object_vectors(biped_index, "preprocess-nodes");

	return;
}

void biped_accelerate(
	long biped_index,
	real_vector3d *acceleration)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	if (!TEST_FLAG(definition->unit.flags, _unit_is_special_bit))
	{
		biped_verify_object_vectors(biped_index, "pre-accel");

		if (!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		{
			acceleration->i *= 0.5f;
			acceleration->j *= 0.5f;
			acceleration->k *= 0.5f;
		}

		if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
			biped_stop_limp_body_physics(biped_index);

		add_vectors3d(
			&biped->object.translational_velocity,
			acceleration,
			&biped->object.translational_velocity);
		SET_FLAG(biped->object.flags, _object_at_rest_bit, FALSE);
		SET_FLAG(biped->biped.flags, _biped_airborne_bit, TRUE);
		SET_FLAG(biped->biped.flags, _biped_slipping_bit, TRUE);

		if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit) ||
			TEST_FLAG(definition->biped.flags, _biped_flying_bit) ||
			TEST_FLAG(definition->biped.flags, _biped_climbs_anything_bit))
		{
			real_vector3d axis;
			real scale;

			cross_product3d(global_up3d, acceleration, &axis);
			normalize3d(&axis);
			scale = real_random()*magnitude3d(acceleration)*(_pi/2);
			biped->object.angular_velocity.i += axis.i*scale;
			biped->object.angular_velocity.j += axis.j*scale;
			biped->object.angular_velocity.k += axis.k*scale;
		}

		if (biped->object.parent_object_index==NONE)
		{
			real_vector3d forward = *acceleration;

			if (normalize3d(&forward)>0.f)
			{
				biped->object.forward = forward;
				biped_snap_facing(biped_index);
				biped_verify_object_vectors(biped_index, "post-accel");
			}
		}
	}

	return;
}

/* port: (bipeds.cpp function_de620) Halo 2's biped struck by a damage's
impulse: a living one takes half of it; it slips (gravity while its
acceleration is limited) and, past 1.4 world units a second (the whole
impulse), leaves the ground; a dead or a flying one is spun about the
level line square to it (up to its speed x 90 degrees a second), and a dead
one is moved only by a strong one; one no player controls turns along a
strong one. (Halo CE's biped_accelerate made every blow airborne and turned
players too.) */
void biped_damage_impulse(
	long biped_index,
	real_vector3d const *impulse)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	boolean dead = TEST_FLAG(biped->object.damage_flags, _object_dead_bit);
	real const strong_speed = 1.4f / TICKS_PER_SECOND;
	boolean strong = magnitude_squared3d(impulse) > strong_speed * strong_speed;
	boolean spinning = FALSE;
	real_vector3d velocity = *impulse;
	real_vector3d spin = { 0.f, 0.f, 0.f };

	if (TEST_FLAG(definition->unit.flags, _unit_is_special_bit))
		return;
	if (!dead)
		scale_vector3d(&velocity, 0.5f, &velocity);
	SET_FLAG(biped->biped.flags, _biped_slipping_bit, TRUE);
	if (dead || TEST_FLAG(definition->biped.flags, _biped_flying_bit) ||
		TEST_FLAG(definition->biped.flags, _biped_climbs_anything_bit))
	{
		real_vector3d axis;

		cross_product3d(global_up3d, &velocity, &axis);
		normalize3d(&axis);
		scale_vector3d(&axis, real_random() * magnitude3d(&velocity) * (_pi / 2.f), &spin);
		spinning = strong || !dead;
	}
	if (strong)
	{
		SET_FLAG(biped->biped.flags, _biped_airborne_bit, TRUE);
		if (dead)
			biped_stop_limp_body_physics(biped_index);
	}
	if (!dead || strong || spinning)
	{
		if (!dead || strong)
		{
			add_vectors3d(&biped->object.translational_velocity, &velocity, &biped->object.translational_velocity);
			SET_FLAG(biped->object.flags, _object_at_rest_bit, FALSE);
		}
		if (spinning)
			add_vectors3d(&biped->object.angular_velocity, &spin, &biped->object.angular_velocity);
	}
	if (strong && biped->object.parent_object_index == NONE && biped->unit.player_index == NONE)
	{
		real_vector3d away;

		away.i = impulse->i;
		away.j = impulse->j;
		away.k = 0.f;
		if (normalize3d(&away) > 0.f)
		{
			biped->object.forward = away;
			biped_snap_facing(biped_index);
		}
	}
	biped_verify_object_vectors(biped_index, "post-impulse");
}

static void biped_falling_danger(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	if (!TEST_FLAG(biped->object.damage_flags, _object_dead_bit) &&
		!(definition->biped.flags &
			(FLAG(_biped_flying_bit) | FLAG(_biped_immune_to_falling_damage_bit))) &&
		!TEST_FLAG(biped->unit.flags, _unit_no_falling_damage_bit) &&
		biped->unit.actor_index!=NONE &&
		biped->unit.animation.state!=_unit_state_ai_impulse)
	{
		long game_time = game_time_get();

		if (biped->biped.airborne_ticks>30 &&
			(biped->biped.last_falling_communication_time==NONE ||
			biped->biped.last_falling_communication_time+15<game_time))
		{
			struct game_globals_falling_damage *falling_damage = TAG_BLOCK_GET_ELEMENT(
				&scenario_get_game_globals()->falling_damage,
				0,
				struct game_globals_falling_damage);
			boolean dangerous = TRUE;
			real_point3d ground_point;

			biped->biped.last_falling_communication_time = game_time;
			if (biped_find_ground_surface(
				biped_index,
				global_down3d,
				6.f,
				&ground_point,
				NULL)!=NONE)
			{
				real_point3d origin;

				object_get_origin(biped_index, &origin);
				if (biped->object.translational_velocity.k>0.f ||
					(origin.z-ground_point.z)*global_gravity*2.f +
					biped->object.translational_velocity.k*
					biped->object.translational_velocity.k <
					falling_damage->runtime_maximum_damage_velocity*
					falling_damage->runtime_maximum_damage_velocity)
				{
					dangerous = FALSE;
				}
			}

			if (dangerous)
				unit_scream(biped_index, _unit_scream_falling);
		}
	}

	return;
}

static void biped_vehicle_speech(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct vehicle_runtime_datum *vehicle = vehicle_runtime_get(
		biped->object.parent_object_index);
	struct unit_definition *vehicle_definition = vehicle_definition_get(
		vehicle->definition_index);

	if (TEST_FLAG(vehicle_definition->unit.flags, _unit_causes_passenger_dialogue_bit) &&
		biped->unit.actor_index!=NONE &&
		biped->unit.animation.state!=_unit_state_ai_impulse &&
		biped->unit.gunner_inactive_ticks>120)
	{
		long game_time = game_time_get();

		if (vehicle->vehicle.airborne_ticks>30 &&
			(biped->biped.last_falling_communication_time==NONE ||
			biped->biped.last_falling_communication_time+15<game_time))
		{
			boolean falling = FALSE;

			biped->biped.last_falling_communication_time = game_time;
			if (biped_find_ground_surface(
				biped_index,
				global_down3d,
				8.f,
				NULL,
				NULL)==NONE)
			{
				real_vector3d predicted_direction;

				falling = TRUE;
				predicted_direction.i = vehicle->object.translational_velocity.i*60.f;
				predicted_direction.j = vehicle->object.translational_velocity.j*60.f;
				predicted_direction.k = vehicle->object.translational_velocity.k*60.f -
					global_gravity*1800.f;
				if (normalize3d(&predicted_direction)>0.f)
				{
					real_vector3d landing_normal;

					if (biped_find_ground_surface(
						biped_index,
						&predicted_direction,
						8.f,
						NULL,
						&landing_normal)!=NONE)
					{
						if (landing_normal.k>0.3f)
							falling = FALSE;
					}
				}
			}

			if (falling)
			{
				ai_communication_event(
					_ai_communication_vehicle_falling,
					biped_index,
					NONE,
					NONE,
					NONE,
					NONE,
					NULL);
			}
			else if (vehicle->object.up.k>0.6f &&
				magnitude3d(&vehicle->object.angular_velocity)<0.052359879f)
			{
				ai_communication_event(
					_ai_communication_vehicle_woohoo,
					biped_index,
					NONE,
					NONE,
					NONE,
					NONE,
					NULL);
			}
			else
			{
				ai_communication_event(
					_ai_communication_vehicle_scared,
					biped_index,
					NONE,
					NONE,
					NONE,
					NONE,
					NULL);
			}
		}
	}

	return;
}

static boolean biped_jump(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	boolean jumped = FALSE;

	if (!TEST_FLAG(biped->biped.flags, _biped_airborne_bit) &&
		biped->biped.landing!=1)
	{
		long actor_index;
		real_vector3d jump_velocity;
		real jump_magnitude;

		jumped = TRUE;
		jump_magnitude = definition->biped.jump_velocity;
		if (biped->unit.player_index!=NONE)
		{
			struct game_globals_player_information *player_information =
				TAG_BLOCK_GET_ELEMENT(
					&scenario_get_game_globals()->player_information,
					0,
					struct game_globals_player_information);

			jump_magnitude *=
				1.f - biped->unit.body_stun*player_information->stun_turning_penalty;
		}
		if (cheat.super_jump && biped->unit.player_index!=NONE)
			jump_magnitude *= 4.f;

		jump_velocity = biped->object.translational_velocity;
		{
			real upward_velocity =
				jump_velocity.i*biped->object.up.i +
				(jump_velocity.k*biped->object.up.k +
				jump_velocity.j*biped->object.up.j);

			if (upward_velocity<jump_magnitude)
			{
				real velocity_delta = jump_magnitude-upward_velocity;

				jump_velocity.i += biped->object.up.i*velocity_delta;
				jump_velocity.j += biped->object.up.j*velocity_delta;
				jump_velocity.k += biped->object.up.k*velocity_delta;
			}
		}

		actor_index = biped->unit.swarm_actor_index;
		if (actor_index==NONE)
			actor_index = biped->unit.actor_index;
		if (actor_index!=NONE)
		{
			boolean leap = biped->unit.animation.state==_unit_state_leap_start ||
				biped->unit.animation.state==_unit_state_leap_airborne;

			jumped = actor_aim_jump(
				actor_index,
				biped_index,
				leap,
				jump_magnitude,
				&jump_velocity);
		}

		if (jumped)
		{
			biped->object.translational_velocity = jump_velocity;
			SET_FLAG(biped->biped.flags, _biped_airborne_bit, TRUE);
			biped->biped.jump_recovery_timer = 0;
			biped->biped.support_surface_index = NONE;
			biped_make_footstep(biped_index, _material_effect_biped_jump, 0);
			biped_make_footstep(biped_index, _material_effect_biped_jump, 1);
		}
	}

	return jumped;
}

static void biped_update_dead(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

#ifdef HALO_LINUX
	/* (port) A body's relaxation onto the ground (20 ticks of collision
	tests on every node, from when its dying animation ends at rest) only
	changes how the body lies: in a multiplayer game, a body the render has
	not drawn in the last few frames keeps its dying animation's last pose
	instead (its relaxation counted done; a body in view relaxes as
	before). A big game's client relaxed every body anywhere on the map,
	5000 collision tests a death, mostly out of sight. */
	if (TEST_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit) &&
		biped->biped.limp_body_current_relaxation_iterations <
			biped->biped.limp_body_max_relaxation_iterations &&
		game_engine_running() &&
		!object_drawn_within(biped_index, BIPED_LIMP_BODY_DRAWN_FRAMES))
	{
		biped->biped.limp_body_current_relaxation_iterations =
			biped->biped.limp_body_max_relaxation_iterations;
	}
#endif
	if (TEST_FLAG(biped->biped.flags, _biped_limp_body_physics_active_bit) &&
		biped->biped.limp_body_current_relaxation_iterations <
			biped->biped.limp_body_max_relaxation_iterations)
	{
#ifdef HALO_LINUX
		/* (port) On a Halo 2 level, a few bodies relax a tick and the rest
		wait their turn (each still gets its iterations, in update order):
		Cairo Station places 19 dead Marines, and all of them relaxing at
		once took the Vita 170 ms a tick over its cutscene's first second
		(9570 collision tests a tick). HALO_CORPSE_RELAX_PER_TICK, 4; 0 as
		before */
		{
			static long tick = NONE, relaxed;
			static int cap = -1;
			boolean h2_scripts_level(void);

			if (cap < 0)
				cap = getenv("HALO_CORPSE_RELAX_PER_TICK") ? atoi(getenv("HALO_CORPSE_RELAX_PER_TICK")) : 4;
			/* (ptick.h) the budget is one per-tick count across bodies, taken in
			update order: a speculation would take it out of that order - a
			body under the budget's rule is updated serially */
			if (cap > 0 && h2_scripts_level_fast() && HALO_PTICK_GUARDED(_ptick_abort_other, "corpse relax budget"))
			{
				animation->crouching = FALSE;
				return;
			}
			if (tick != game_time_get())
				tick = game_time_get(), relaxed = 0;
			if (cap > 0 && h2_scripts_level_fast() && relaxed >= cap)
			{
				animation->crouching = FALSE;
				return;
			}
			relaxed++;
		}
#endif
#ifdef HALO_LINUX
		/* (ptick.h) the relaxation's scratch (biped_limp_noodle.c: the feature
		list, the last positions, the remembered tests) is one set: a helper
		speculating a body leaves it to the serial run on the tick's thread */
		if (halo_ptick_speculating && halo_ptick_guard_on_helper(_ptick_abort_other, "limp body"))
			return;
#endif
		if (!debug_biped_limp_body_disable)
			biped_limp_noodle_relax_nodes_onto_environment(biped_index);
		biped_verify_object_vectors(biped_index, "post-limp-noodle");
		animation->crouching = FALSE;

		return;
	}

	if (biped->biped.airborne_ticks>=3 &&
		!TEST_FLAG(definition->biped.flags, _biped_has_no_dying_airborne_bit))
	{
		if (biped->unit.animation.state==_unit_state_dying_airborne)
			biped_apply_rotation(biped_index);
		animation->state_desired = _unit_state_dying_airborne;
		biped_verify_object_vectors(biped_index, "post-dying-airborne");
	}
	else
	{
		if (biped->unit.animation.state==_unit_state_dying_airborne)
		{
			biped->biped.bank = 0.f;
			biped_snap_facing(biped_index);
		}
		animation->state_desired = _unit_state_dying;
		biped_verify_object_vectors(biped_index, "post-dying");
	}

	animation->crouching = FALSE;

	return;
}

static void biped_make_footstep(
	long biped_index,
	short event_index,
	short contact_point_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 3965, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)));
	if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] = _collision_user_bipeds;

	if (contact_point_index<definition->biped.contact_points.count &&
		definition->biped.material_effects.index!=NONE &&
		material_effect_visible(&biped->object.bounding_sphere_center))
	{
		struct biped_contact_point *contact_point = TAG_BLOCK_GET_ELEMENT(
			&definition->biped.contact_points,
			contact_point_index,
			struct biped_contact_point);
		struct object_marker marker;

		if (object_get_marker_by_name(biped_index, contact_point->marker_name, &marker, 1))
		{
			material_effect_new_from_point(
				definition->biped.material_effects.index,
				event_index,
				&marker.matrix.position,
				0.f);
		}
	}

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 3982, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
	if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;

	return;
}

static void biped_try_to_make_footsteps(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	boolean air_contact;
	boolean moving;

	biped_definition_get(biped->definition_index);
	moving = FALSE;
	air_contact = FALSE;

	switch (biped->unit.animation.state)
	{
	case _unit_state_turn_left:
	case _unit_state_turn_right:
		air_contact = TRUE;
		break;

	case _unit_state_move_front:
	case _unit_state_move_back:
	case _unit_state_move_left:
	case _unit_state_move_right:
		if (magnitude_squared3d(&biped->unit.throttle)>0.25f)
			moving = TRUE;
		break;
	}

	if (biped->object.animation.state.index!=NONE)
	{
		struct animation_graph *animation_graph = animation_graph_definition_get(
			biped->object.animation.animation_graph_index);
		struct animation *animation = TAG_BLOCK_GET_ELEMENT(
			&animation_graph->animations,
			biped->object.animation.state.index,
			struct animation);

		if (air_contact)
		{
			if (biped->object.animation.state.frame_index==0)
			{
				biped_make_footstep(biped_index, _material_effect_biped_shuffle, 0);
				biped_make_footstep(biped_index, _material_effect_biped_shuffle, 1);
			}
		}
		else if (moving &&
			(animation->private_left_foot_frame_index ||
			animation->private_right_foot_frame_index))
		{
			short frame_index = biped->object.animation.state.frame_index;
			boolean right_foot;

			if (frame_index==animation->private_left_foot_frame_index)
				right_foot = FALSE;
			else if (frame_index==animation->private_right_foot_frame_index)
				right_foot = TRUE;
			else
				goto no_footstep;

			biped_make_footstep(
				biped_index,
				biped->unit.animation.base_seat_index==_unit_base_seat_stand,
				right_foot!=FALSE);
		}
	}

no_footstep:
	switch (biped->biped.state)
	{
	case biped_state_idle:
		if (biped->biped.stop_ticks>0)
		{
			if (++biped->biped.stop_ticks>3)
			{
				biped_make_footstep(biped_index, _material_effect_biped_shuffle, 0);
				biped_make_footstep(biped_index, _material_effect_biped_shuffle, 1);
				biped->biped.stop_ticks = 0;
			}
		}
		break;

	case biped_state_moving:
		biped->biped.stop_ticks = 1;
		break;

	default:
		biped->biped.stop_ticks = 0;
		break;
	}

	return;
}

static void biped_update_airborne(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	boolean flying = FALSE;

	if (biped_flying_through_air(biped_index))
	{
		flying = TRUE;
		if (TEST_FLAG(definition->biped.flags, _biped_rotate_while_airborne_bit))
		{
			if (biped->unit.animation.state!=_unit_state_melee_airborne &&
				biped->unit.animation.state!=_unit_state_leap_melee)
			{
				real impulse = real_seed_random_range(
					get_global_random_seed_address(),
					0.052359879f,
					0.08726646f);
				real_vector3d axis;

				if (biped->object.up.k<0.8f)
				{
					cross_product3d(&biped->object.up, global_up3d, &axis);
					if (normalize3d(&axis)>0.f)
						goto axis_ready;
				}

				{
					vector3d_from_angle(&axis, real_random_range(0.f, 2.f*_pi));
				}

			axis_ready:
				point_from_line3d(
					(real_point3d *)&biped->object.angular_velocity,
					&axis,
					impulse,
					(real_point3d *)&biped->object.angular_velocity);
			}

			biped_apply_rotation(biped_index);
		}
	}

	match_assert(
		"c:\\halo\\SOURCE\\units\\bipeds.c",
		2687,
		TEST_FLAG(biped->biped.flags, _biped_airborne_bit));

	if (biped->unit.animation.state==_unit_state_leap_start ||
		biped->unit.animation.state==_unit_state_leap_airborne)
	{
		animation->state_desired = _unit_state_leap_airborne;
	}
	else if (biped->unit.animation.state==_unit_state_airborne || flying)
	{
		animation->state_desired = _unit_state_airborne;
	}

	biped_verify_object_vectors(biped_index, "post-airborne");

	return;
}

static void biped_update_landing(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_datum *biped = biped_get(biped_index);

	biped_definition_get(biped->definition_index);

	if (++biped->biped.landing_recovery_counter>=biped->biped.landing_recovery_time)
		biped->biped.landing = NONE;
#ifdef HALO_LINUX
	/* port: Halo 2's soft landing (bipeds.cpp function_e4450, on its
	levels) is over halfway through for a biped that moves on */
	if (h2_player_physics_level_fast() && biped->biped.landing == 0 &&
		animation->state_desired >= _unit_state_move_front && animation->state_desired <= _unit_state_move_right &&
		biped->biped.landing_recovery_counter >= (biped->biped.landing_recovery_time >> 1))
	{
		biped->biped.landing = NONE;
	}
#endif

	if (!cinematic_in_progress() &&
		(biped->biped.landing_recovery_counter==2 ||
		(biped->biped.landing==NONE &&
		biped->biped.landing_recovery_time<2)))
	{
		biped_make_footstep(biped_index, _material_effect_biped_jump_land, 0);
		biped_make_footstep(biped_index, _material_effect_biped_jump_land, 1);
	}

	animation->state_desired = biped->biped.landing==1
		? _unit_state_land_hard
		: _unit_state_land_soft;

	biped_verify_object_vectors(biped_index, "post-landing");

	return;
}

static void biped_update_slipping(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_datum *biped = biped_get(biped_index);

	biped_definition_get(biped->definition_index);

	if (biped->biped.slipping_ticks>3 &&
		magnitude_squared3d(&biped->object.translational_velocity)>MINIMUM_SLIPPING_FOOTSTEP_VELOCITY_SQUARED)
	{
		biped_make_footstep(biped_index, _material_effect_biped_sliding, 0);
		biped_make_footstep(biped_index, _material_effect_biped_sliding, 1);
	}

	biped_verify_object_vectors(biped_index, "post-slipping");

	return;
}

static void biped_update_jumping(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_datum *biped = biped_get(biped_index);

	biped_definition_get(biped->definition_index);
#ifdef HALO_LINUX
	/* port, debug: HALO_TRACE_JUMP=1 logs each player biped's height, vertical
	speed (a tick's) and whether it is airborne, every tick (the jump's
	height and air time, measured) */
	{
		if (biped_trace_jump() && biped->unit.player_index != NONE)
		{
			real_point3d origin;

			object_get_origin(biped_index, &origin);
			platform_log("jump trace: p %d t %ld z %.4f vz %.5f air %d landing %d gravity %.7f", (int)DATUM_INDEX_TO_ABSOLUTE_INDEX(biped->unit.player_index),
				game_time_get(), origin.z, biped->object.translational_velocity.k,
				TEST_FLAG(biped->biped.flags, _biped_airborne_bit) ? 1 : 0, (int)biped->biped.landing, global_gravity);
		}
	}
#endif
#ifdef HALO_LINUX
	/* port: Halo 2's jump (bipeds.cpp function_e4680), on its levels: the
	time since the last jump counts in the air too (jumping again needs
	0.16 s of it, so a jump the moment it lands); a player's press jumps
	within 0.3 s of it (9 ticks: pressed in the air just before landing, it
	jumps on landing), and once it has jumped not again until it is let go
	(held, it does not hop again) */
	if (h2_player_physics_level_fast())
	{
		struct biped_h2_jump *jump = biped_h2_jump_get(biped_index);

		if (jump->since_jump < SCHAR_MAX)
			jump->since_jump++;
		if (TEST_FLAG(biped->unit.control_flags, _unit_control_jump_bit))
		{
			char const buffer = (char)(TICKS_PER_SECOND * 3 / 10);

			if ((biped->unit.player_index == NONE || jump->held < buffer) &&
				(real)jump->since_jump / (real)TICKS_PER_SECOND > 0.16f &&
				!TEST_FLAG(biped->biped.flags, _biped_airborne_bit) &&
				biped->biped.landing != 1 &&
				biped_jump(biped_index))
			{
				jump->held = buffer;
				jump->since_jump = 0;
			}
			if (jump->held < SCHAR_MAX)
				jump->held++;
		}
		else
		{
			jump->held = 0;
		}
	}
	else
#endif
	if (!TEST_FLAG(biped->biped.flags, _biped_airborne_bit) &&
		biped->biped.landing != 1)
	{
		if (biped->biped.jump_recovery_timer < SCHAR_MAX)
			++biped->biped.jump_recovery_timer;

		if (TEST_FLAG(biped->unit.control_flags, _unit_control_jump_bit) &&
			biped->biped.jump_recovery_timer > 5)
		{
			biped_jump(biped_index);
		}
	}

	if (cheat.jetpack && biped->unit.player_index != NONE)
	{
		struct player_datum *player = player_get(biped->unit.player_index);
		boolean impulse = FALSE;

		if (TEST_FLAG(biped->unit.control_flags, _unit_control_weapon_primary_trigger_bit) &&
			TEST_FLAG(biped->unit.control_flags, _unit_control_throw_grenade_bit))
		{
			real forward_velocity = MAX(
				0.f,
				dot_product3d(
					&biped->object.translational_velocity,
					&biped->unit.aiming_vector));
			real acceleration_scale = PIN(forward_velocity * 0.71428573f, 0.f, 1.f);
			real_vector3d lateral_velocity;

			point_from_line3d(
				(real_point3d *)&biped->object.translational_velocity,
				&biped->unit.aiming_vector,
				-forward_velocity,
				(real_point3d *)&lateral_velocity);
			point_from_line3d(
				(real_point3d *)&biped->object.translational_velocity,
				&lateral_velocity,
				0.8f - 1.f,
				(real_point3d *)&biped->object.translational_velocity);
			point_from_line3d(
				(real_point3d *)&biped->object.translational_velocity,
				&biped->unit.aiming_vector,
				acceleration_scale * 0.04f -
					acceleration_scale * acceleration_scale * 0.05f + 0.01f,
				(real_point3d *)&biped->object.translational_velocity);
			SET_FLAG(biped->biped.flags, _biped_airborne_bit, TRUE);
			impulse = TRUE;
		}

		if (!impulse &&
			TEST_FLAG(biped->unit.control_flags, _unit_control_crouch_modifier_bit) &&
			TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
		{
			real_vector3d *velocity = &biped->object.translational_velocity;

			scale_vector3d(velocity, 0.8f - 1.f, velocity);
		}

		if (player->local_player_index != NONE && impulse)
		{
			struct rumble_definition rumble;

			csmemset(&rumble, 0, sizeof(rumble));
			rumble.motors[0].scale = 1.f;
			rumble.motors[0].duration = 0.3f;
			rumble.motors[0].transition_function = 3;
			rumble_player_impulse(player->local_player_index, &rumble, 1.f, 1.f);
		}
	}

	return;
}

static void biped_find_nearby_support_surface(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct collision_bsp *collision_bsp = global_collision_bsp_get();
	real_point3d base;
	real height;
	real width;
	struct collision_bsp_test_sphere_result result;

	biped_get_physics_pill(biped_index, &base, &height, &width);

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 3999, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH)));
	if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] = _collision_user_bipeds;

	if (collision_bsp_test_sphere(
		collision_bsp,
		MAXIMUM_BREAKABLE_SURFACES_PER_MAP,
		breakable_surface_flags_get(),
		&base,
		width+0.05f,
		&result))
	{
		long support_surface_index = NONE;
		real closest_distance = REAL_MAX;
		real_plane3d support_plane;
		short surface_index;

		for (surface_index = 0; surface_index<result.surface_count; ++surface_index)
		{
			struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(
				&collision_bsp->surfaces,
				result.surface_indices[surface_index],
				struct collision_surface);
			real_plane3d surface_plane;
			real distance;

			bsp3d_get_plane_from_designator(
				&collision_bsp->bsp3d,
				surface->plane_designator,
				&surface_plane);
			distance = plane3d_distance_to_point(&surface_plane, &base);
			if (distance<closest_distance)
			{
				closest_distance = distance;
				support_surface_index = result.surface_indices[surface_index];
				support_plane = surface_plane;
			}
		}

		if (support_surface_index!=NONE)
		{
			biped->biped.support_surface_index = support_surface_index;
			biped->biped.ground_plane = support_plane;
			biped->object.up = support_plane.n;
		}
	}

	match_assert("c:\\halo\\SOURCE\\units\\bipeds.c", 4034, (HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
	if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;

	return;
}

#ifdef HALO_LINUX
/* (port, perf/ce-fights-30: a Quality-preset cut, owner Nov 11 "Quality at
30 with cuts") HALO_BIPED_FAR_CUT=<world units>, 0 (the default) off. A
biped moves every other tick when ALL of: no player owns it, it rides
nothing, stands on the ground (not airborne, slipping, flying, climbing, in a
melee move, on an elevator), its actor is not in combat, the render has not
drawn it (or what it is attached to) in the last frames, and every player's
unit is farther than that distance (campaign only, not network co-op).
HALO_BIPED_FAR_CUT_COMBAT=1 lets actors in combat in too (their AI and
aiming still run every tick: only the body's move is every other tick). The
tick it is left out it keeps its place and its velocity; the next tick it
moves both ticks' worth in one swept move (collision_move_pill with twice
the velocity: it slides and stops as one move would, never through a wall
or floor). A biped that stops qualifying after a left-out tick still makes
its catch-up move. Read again when a setting changes (@set) */
static struct { short identifier; unsigned char skipped; } biped_far_cut_state[MAXIMUM_OBJECTS_PER_MAP];
unsigned long biped_far_cut_census[3]; /* asked, left out, catch-up moves */
unsigned long biped_far_cut_why[4]; /* refused for: state/ride/ground, combat, drawn, near a player */
boolean render_objects_drawn_recently(long object_index, long frames);
boolean network_coop_active(void);

boolean biped_far_cut_skip(long biped_index, struct biped_physics *physics)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long generation = (unsigned long)-1;
	static real distance;
	static int combat;
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(biped_index);
	struct biped_datum *biped = biped_get(biped_index);
	boolean was_skipped;
	boolean eligible;

	if (generation != halo_settings_generation)
	{
		char const *setting = getenv("HALO_BIPED_FAR_CUT");

		generation = halo_settings_generation;
		distance = setting ? (real)atof(setting) : 0.f;
		setting = getenv("HALO_BIPED_FAR_CUT_COMBAT");
		combat = setting && atoi(setting) != 0;
	}
	if (absolute_index < 0 || absolute_index >= MAXIMUM_OBJECTS_PER_MAP)
		return FALSE;
	was_skipped = biped_far_cut_state[absolute_index].skipped &&
		biped_far_cut_state[absolute_index].identifier == DATUM_INDEX_TO_IDENTIFIER(biped_index);
	biped_far_cut_state[absolute_index].skipped = 0;
	biped_far_cut_state[absolute_index].identifier = DATUM_INDEX_TO_IDENTIFIER(biped_index);
	if (was_skipped)
	{
		/* (the catch-up move, whatever happens now) */
		physics->move_ticks = 2;
		biped_far_cut_census[2]++;
		return FALSE;
	}
	if (distance <= 0.f)
		return FALSE;
	if (++biped_far_cut_census[0] % 4096 == 0)
	{
		void platform_log(const char *format, ...);

		platform_log("biped far cut (%.1f): %lu biped moves asked, %lu left out, %lu catch-up moves; refused: %lu state, %lu combat, %lu drawn, %lu near", distance,
			biped_far_cut_census[0], biped_far_cut_census[1], biped_far_cut_census[2], biped_far_cut_why[0], biped_far_cut_why[1],
			biped_far_cut_why[2], biped_far_cut_why[3]);
	}
	eligible = biped->unit.player_index == NONE &&
		biped->object.parent_object_index == NONE &&
		biped->biped.elevator_object_index == NONE &&
		!TEST_FLAG(biped->unit.flags, _unit_suspended_bit) &&
		!(physics->in_flags & (FLAG(_biped_physics_in_airborne_bit) | FLAG(_biped_physics_in_slipping_bit) |
			FLAG(_biped_physics_in_flying_bit) | FLAG(_biped_physics_in_melee_move_bit) |
			FLAG(_biped_physics_in_absolute_movement_bit) | FLAG(_biped_physics_in_climb_anything_bit))) &&
		!game_engine_running() && !network_coop_active();
	if (!eligible)
		biped_far_cut_why[0]++;
	if (eligible && biped->unit.actor_index != NONE)
	{
		struct actor_datum *actor = actor_get(biped->unit.actor_index);

		/* (asleep 0, alert 1, combat 2: actions.c global_actor_mode_names) */
		eligible = actor->state.mode < 2 || combat;
		if (!eligible)
			biped_far_cut_why[1]++;
	}
	if (eligible)
	{
		eligible = !render_objects_drawn_recently(biped_index, 4);
		if (!eligible)
			biped_far_cut_why[2]++;
	}
	if (eligible)
	{
		struct data_iterator iterator;
		struct player_datum *player;
		real limit = distance * distance;

		data_iterator_new(&iterator, player_data);
		while (eligible && (player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			struct object_datum *unit = player->unit_index != NONE ? object_try_and_get(player->unit_index) : NULL;

			if (unit && distance_squared3d(&unit->object.position, &biped->object.position) <= limit)
				eligible = FALSE;
		}
		if (!eligible)
			biped_far_cut_why[3]++;
	}
	if (!eligible)
		return FALSE;
	biped_far_cut_state[absolute_index].skipped = 1;
	biped_far_cut_census[1]++;
	return TRUE;
}
#endif

static void biped_update_physics(
	struct biped_physics *physics)
{
	HALO_OBJECTS_PHASE_PUSH(_objects_phase_physics);
	real_vector2d facing = { 0.f, 0.f };
	boolean climbing = TEST_FLAG(physics->in_flags, _biped_physics_in_climb_anything_bit);
	word in_flags;
	real_point3d position;
	real_vector3d velocity;
	real_point3d clipped_position;
	real_vector3d clipped_velocity;
#ifdef HALO_LINUX
	real_vector3d machine_left_velocity = { 0.0f, 0.0f, 0.0f };
#endif
	struct collision_plane collisions[16];
	short collision_count;
	unsigned long collision_flags;

	match_assert_valid_real_point3d("c:\\halo\\SOURCE\\units\\bipeds.c", 0xBCC, &physics->position);
	match_assert_valid_real_vector3d("c:\\halo\\SOURCE\\units\\bipeds.c", 0xBCD, &physics->velocity);

	in_flags = physics->in_flags;
	physics->out_flags = 0;
	if (TEST_FLAG(in_flags, _biped_physics_in_flying_bit))
	{
		real_vector3d up;
		real_vector3d left;
		real_vector3d desired_velocity;
		real_vector3d acceleration;
		real_vector3d direction;
		real_vector3d velocity_change;

		biped_build_flying_axes(&physics->forward, &left, &up);
		desired_velocity.i = physics->forward.i * physics->movement_desired.i +
			left.i * physics->movement_desired.j +
			up.i * physics->movement_desired.k;
		desired_velocity.j = physics->forward.j * physics->movement_desired.i +
			left.j * physics->movement_desired.j +
			up.j * physics->movement_desired.k;
		desired_velocity.k = physics->forward.k * physics->movement_desired.i +
			left.k * physics->movement_desired.j +
			up.k * physics->movement_desired.k;
		scale_vector3d(&desired_velocity, 1.f - physics->movement_penalty, &desired_velocity);
		acceleration.i = desired_velocity.i - physics->velocity.i;
		acceleration.j = desired_velocity.j - physics->velocity.j;
		acceleration.k = desired_velocity.k - physics->velocity.k;
		direction = acceleration;
		if (normalize3d(&direction) > physics->acceleration_maximum)
			scale_vector3d(&direction, physics->acceleration_maximum, &velocity_change);
		else
			velocity_change = acceleration;
		add_vectors3d(&velocity_change, &physics->velocity, &physics->new_velocity);
		SET_FLAG(physics->out_flags, _biped_physics_out_airborne_bit, TRUE);
		SET_FLAG(physics->out_flags, _biped_physics_out_slipping_bit, FALSE);
	}
	else if (TEST_FLAG(in_flags, _biped_physics_in_melee_move_bit))
	{
		physics->new_velocity = physics->movement_desired;
		facing.i = physics->movement_desired.i;
		facing.j = physics->movement_desired.j;
	}
	else if (TEST_FLAG(in_flags, _biped_physics_in_absolute_movement_bit))
	{
		physics->new_velocity.k = physics->movement_desired.k;
		facing.i = physics->new_velocity.i =
			physics->movement_desired.i * physics->forward.i -
			physics->forward.j * physics->movement_desired.j;
		facing.j = physics->new_velocity.j =
			physics->movement_desired.j * physics->forward.i +
			physics->movement_desired.i * physics->forward.j;
	}
	else if (TEST_FLAG(in_flags, _biped_physics_in_airborne_bit))
	{
		real_vector2d desired_velocity;
		real_vector2d acceleration;
		real_vector2d direction;
		real_vector2d velocity_change;

		desired_velocity.i = physics->movement_desired.i * physics->forward.i -
			physics->forward.j * physics->movement_desired.j;
		desired_velocity.j = physics->movement_desired.j * physics->forward.i +
			physics->movement_desired.i * physics->forward.j;
		scale_vector2d(&desired_velocity, 1.f - physics->movement_penalty, &desired_velocity);
		acceleration.i = desired_velocity.i - physics->velocity.i;
		acceleration.j = desired_velocity.j - physics->velocity.j;
		direction = acceleration;
		if (normalize2d(&direction) > physics->airborne_acceleration_maximum)
			scale_vector2d(&direction, physics->airborne_acceleration_maximum, &velocity_change);
		else
			velocity_change = acceleration;
		physics->new_velocity.i = velocity_change.i + physics->velocity.i;
		physics->new_velocity.j = velocity_change.j + physics->velocity.j;
		physics->new_velocity.k = physics->velocity.k - global_gravity;
		physics->out_flags = TEST_FLAG(in_flags, _biped_physics_in_slipping_bit) ?
			FLAG(_biped_physics_out_slipping_bit) : 0;
	}
	else
	{
		real speed = magnitude3d(&physics->movement_desired);
		real_vector3d const *ground_normal = &physics->ground_plane.n;
		real_vector3d move_direction;

		if (TEST_FLAG(in_flags, _biped_physics_in_climb_anything_bit))
		{
			real_vector3d forward = physics->aiming;
			real_vector3d left;

			cross_product3d(ground_normal, &forward, &left);
			if (normalize3d(&left) == 0.f)
			{
				cross_product3d(ground_normal, global_up3d, &left);
				if (normalize3d(&left) == 0.f)
				{
					cross_product3d(ground_normal, global_forward3d, &left);
					normalize3d(&left);
				}
			}
			cross_product3d(&left, ground_normal, &forward);
			normalize3d(&forward);

			move_direction.i = forward.i * physics->movement_desired.i +
				left.i * physics->movement_desired.j;
			move_direction.j = forward.j * physics->movement_desired.i +
				left.j * physics->movement_desired.j;
			move_direction.k = forward.k * physics->movement_desired.i +
				left.k * physics->movement_desired.j +
				physics->movement_desired.k;
			normalize3d(&move_direction);
		}
		else if (ground_normal->k > _real_epsilon)
		{
			move_direction.i = facing.i =
				physics->movement_desired.i * physics->forward.i -
				physics->forward.j * physics->movement_desired.j;
			move_direction.j = facing.j =
				physics->movement_desired.j * physics->forward.i +
				physics->movement_desired.i * physics->forward.j;
			move_direction.k = physics->movement_desired.k -
				(move_direction.j * ground_normal->j + move_direction.i * ground_normal->i) /
				ground_normal->k;
			normalize3d(&move_direction);
		}
		else
		{
			real_vector3d forward = physics->aiming;
			real_vector3d left;

			cross_product3d(global_up3d, &physics->aiming, &left);
			normalize3d(&left);
			point_from_line3d(
				(real_point3d *)&forward,
				ground_normal,
				-dot_product3d(&forward, ground_normal),
				(real_point3d *)&forward);
			point_from_line3d(
				(real_point3d *)&left,
				ground_normal,
				-dot_product3d(&left, ground_normal),
				(real_point3d *)&left);
			facing.i = physics->movement_desired.i * physics->forward.i -
				physics->forward.j * physics->movement_desired.j;
			facing.j = physics->movement_desired.j * physics->forward.i +
				physics->movement_desired.i * physics->forward.j;
			move_direction.i = forward.i * physics->movement_desired.i +
				left.i * physics->movement_desired.j;
			move_direction.j = forward.j * physics->movement_desired.i +
				left.j * physics->movement_desired.j;
			move_direction.k = forward.k * physics->movement_desired.i +
				left.k * physics->movement_desired.j +
				physics->movement_desired.k;
			if (!climbing)
				move_direction.k *= 5.f;
			normalize3d(&move_direction);
		}

		if (!TEST_FLAG(in_flags, _biped_physics_in_climb_anything_bit))
		{
			if (move_direction.k <= physics->downhill_k1)
			{
				speed *= physics->downhill_velocity_scale;
			}
			else if (move_direction.k < physics->downhill_k0)
			{
				speed *= (move_direction.k - physics->downhill_k0) *
					(physics->downhill_velocity_scale - 1.f) /
					(physics->downhill_k1 - physics->downhill_k0) + 1.f;
			}
			else if (move_direction.k >= physics->uphill_k1)
			{
				speed *= physics->uphill_velocity_scale;
			}
			else if (move_direction.k > physics->uphill_k0)
			{
				speed *= (move_direction.k - physics->uphill_k0) *
					(physics->uphill_velocity_scale - 1.f) /
					(physics->uphill_k1 - physics->uphill_k0) + 1.f;
			}
		}

		{
			real_vector3d desired_velocity;
			real_vector3d acceleration;
			real_vector3d direction;
			real_vector3d velocity_change;
			boolean slipping = FALSE;

			scale_vector3d(&move_direction, speed * (1.f - physics->movement_penalty), &desired_velocity);
			acceleration.i = desired_velocity.i - physics->velocity.i;
			acceleration.j = desired_velocity.j - physics->velocity.j;
			acceleration.k = desired_velocity.k - physics->velocity.k;
			direction = acceleration;
			if (normalize3d(&direction) > physics->acceleration_maximum)
			{
				if (!TEST_FLAG(in_flags, _biped_physics_in_climb_anything_bit))
					slipping = TEST_FLAG(in_flags, _biped_physics_in_slipping_bit);
				scale_vector3d(&direction, physics->acceleration_maximum, &velocity_change);
			}
			else
			{
				velocity_change = acceleration;
			}

			velocity_change.i -= ground_normal->i * (1.f / 128.f);
			velocity_change.j -= ground_normal->j * (1.f / 128.f);
			velocity_change.k -= ground_normal->k * (1.f / 128.f);
			physics->out_flags = slipping ? FLAG(_biped_physics_out_slipping_bit) : 0;
			add_vectors3d(&velocity_change, &physics->velocity, &physics->new_velocity);
			if (TEST_FLAG(physics->out_flags, _biped_physics_out_slipping_bit))
				physics->new_velocity.k -= global_gravity;
		}
	}

	if (TEST_FLAG(physics->in_flags, _biped_physics_in_no_collision_bit))
	{
		collision_flags = 0;
	}
	else if (TEST_FLAG(physics->in_flags, _biped_physics_in_dead_bit))
	{
		collision_flags = _collision_test_for_bipeds_dead_flags;
	}
	else
	{
		collision_flags = TEST_FLAG(physics->in_flags, _biped_physics_in_pass_through_bipeds_bit) ?
			_collision_test_for_bipeds_passthrough_living_flags :
			_collision_test_for_bipeds_living_flags;
		if (TEST_FLAG(physics->in_flags, _biped_physics_in_pass_through_players_bit))
			collision_flags |= FLAG(_collision_test_skip_player_bipeds_bit);
	}

	position = physics->position;
	velocity = physics->new_velocity;
	velocity.k += physics->crouch_velocity;
	if (debug_biped_skip_collision)
	{
		collisions[0].t = 0.f;
		collisions[0].point = physics->position;
		collisions[0].plane.n = *global_up3d;
		collisions[0].plane.d = -position.z;
		collisions[0].object_index = physics->biped_index;
		collisions[0].surface_index = NONE;
		collisions[0].flags = 0;
		collisions[0].breakable_surface_index = 0;
		collisions[0].material_index = NONE;
		clipped_velocity = velocity;
		clipped_position.x = position.x + clipped_velocity.i;
		clipped_position.y = position.y + clipped_velocity.j;
		clipped_position.z = position.z;
		clipped_velocity.k = 0.f;
		collision_count = 1;
	}
	else
	{
#ifdef HALO_LINUX
		real_vector3d move = velocity;

		if (physics->move_ticks > 1)
			scale_vector3d(&move, (real)physics->move_ticks, &move);
#endif
		collision_count = collision_move_pill(
			collision_flags,
			&position,
#ifdef HALO_LINUX
			&move,
#else
			&velocity,
#endif
			physics->height,
			physics->width,
			physics->biped_index,
			&clipped_position,
			&clipped_velocity,
			16,
			collisions);
#ifdef HALO_LINUX
		/* (a swept catch-up move: the velocity kept as one tick's) */
		if (physics->move_ticks > 1)
			scale_vector3d(&clipped_velocity, 1.f / (real)physics->move_ticks, &clipped_velocity);
#endif
	}

	if (debug_biped_physics &&
		object_get(physics->biped_index)->object.owner_player_index != NONE)
	{
		collision_debug_repeat = TRUE;
		collision_debug_point = position;
		collision_debug_vector = velocity;
		collision_debug_length = 1.0f;
		collision_debug_width = physics->width;
		collision_debug_height = physics->height;
	}

	SET_FLAG(physics->out_flags, _biped_physics_out_splatter_bit, collision_count >= 16);
#ifdef HALO_LINUX
	/* port, debug: HALO_TRACE_JUMP=2 logs a player's pill move each tick */
	if (biped_trace_jump() >= 2 && object_get(physics->biped_index)->object.owner_player_index != NONE)
	{
		short c;

		platform_log("pill trace: in %x v %.4f %.4f %.4f move %.4f %.4f %.4f at %.3f %.3f %.3f -> %.3f %.3f %.3f clipped %.4f %.4f %.4f, %d hits",
			(unsigned)physics->in_flags, physics->velocity.i, physics->velocity.j, physics->velocity.k, velocity.i, velocity.j, velocity.k,
			position.x, position.y, position.z, clipped_position.x, clipped_position.y, clipped_position.z,
			clipped_velocity.i, clipped_velocity.j, clipped_velocity.k, (int)collision_count);
		for (c = 0; c < collision_count && c < 4; c++)
			platform_log("pill trace:   hit %d n %.2f %.2f %.2f d %.3f surface %ld object %lx flags %x", (int)c, collisions[c].plane.n.i, collisions[c].plane.n.j,
				collisions[c].plane.n.k, collisions[c].plane.d, collisions[c].surface_index, (unsigned long)collisions[c].object_index, (unsigned)collisions[c].flags);
	}
#endif
	physics->stick_surface_index = NONE;
	if (!collision_count && physics->existing_support_surface_index != NONE)
	{
		struct collision_bsp *bsp = global_collision_bsp_get();
		long best_surface_index = NONE;
		real best_distance_squared = REAL_MAX;

		if (VALID_INDEX(physics->existing_support_surface_index, bsp->surfaces.count))
		{
			struct collision_surface *surface = TAG_BLOCK_GET_ELEMENT(
				&bsp->surfaces,
				physics->existing_support_surface_index,
				struct collision_surface);
			long edge_index = surface->first_edge_index;
			short edge_count = 0;
			real_plane3d plane;
			real_plane3d best_plane;
			real best_velocity_dot;
			real_point3d point;
			real distance;

			bsp3d_get_plane_from_designator(&bsp->bsp3d, surface->plane_designator, &plane);
			distance = -(plane.n.i * clipped_position.x +
				plane.n.j * clipped_position.y +
				plane.n.k * clipped_position.z -
				plane.d);
			point.x = plane.n.i * distance + clipped_position.x;
			point.y = plane.n.j * distance + clipped_position.y;
			point.z = plane.n.k * distance + clipped_position.z;

			do
			{
				struct collision_edge *edge;
				boolean reverse;
				long neighbor_surface_index;

				/* port: the surface's ring of edges ends as
				collision_surface_edge_ring_continues says, or at an edge
				whose vertices aren't the bsp's (a map's indices; the
				retail rings all close within 3 to 8 edges) */
				if (!collision_surface_edge_ring_continues(bsp, edge_index, edge_count++))
				{
					break;
				}
				edge = TAG_BLOCK_GET_ELEMENT(
					&bsp->edges,
					edge_index,
					struct collision_edge);
				if (!VALID_INDEX(edge->vertex_indices[0], bsp->vertices.count) ||
					!VALID_INDEX(edge->vertex_indices[1], bsp->vertices.count))
				{
					static boolean reported = FALSE;

					if (!reported)
					{
						reported = TRUE;
						error(_error_silent, "collision edge #%ld's vertices are not the bsp's", edge_index);
					}
					break;
				}
				reverse = physics->existing_support_surface_index == edge->surface_indices[1];
				neighbor_surface_index = edge->surface_indices[!reverse];

				/* port: (and a neighbor that is no surface of the bsp's is
				none) */
				if (neighbor_surface_index != NONE &&
					collision_bsp_valid_surface_index(bsp, neighbor_surface_index))
				{
					struct collision_surface *neighbor_surface = TAG_BLOCK_GET_ELEMENT(
						&bsp->surfaces,
						neighbor_surface_index,
						struct collision_surface);

					if (TEST_FLAG(physics->in_flags, _biped_physics_in_climb_anything_bit) ||
						TEST_FLAG(neighbor_surface->flags, _collision_surface_climbable_bit))
					{
						real velocity_dot;

						bsp3d_get_plane_from_designator(
							&bsp->bsp3d,
							neighbor_surface->plane_designator,
							&plane);
						velocity_dot = dot_product3d(&plane.n, &clipped_velocity);
						if (velocity_dot > 0.f &&
							plane.n.i * clipped_position.x +
								plane.n.j * clipped_position.y +
								plane.n.k * clipped_position.z -
								plane.d > physics->width * -0.5f)
						{
							struct collision_vertex *vertex0 = TAG_BLOCK_GET_ELEMENT(
								&bsp->vertices,
								edge->vertex_indices[0],
								struct collision_vertex);
							struct collision_vertex *vertex1 = TAG_BLOCK_GET_ELEMENT(
								&bsp->vertices,
								edge->vertex_indices[1],
								struct collision_vertex);
							real_vector3d edge_vector;
							real_point3d closest_point;
							real t;
							real distance_squared;

							vector_from_points3d(&vertex0->point, &vertex1->point, &edge_vector);
							t = ((point.x - vertex0->point.x) * edge_vector.i +
								(point.y - vertex0->point.y) * edge_vector.j +
								(point.z - vertex0->point.z) * edge_vector.k) /
								magnitude_squared3d(&edge_vector);
							if (t < 0.f)
								closest_point = vertex0->point;
							else if (t > 1.f)
								closest_point = vertex1->point;
							else
								point_from_line3d(&vertex0->point, &edge_vector, t, &closest_point);

							distance_squared = distance_squared3d(&point, &closest_point);
							if (distance_squared < best_distance_squared)
							{
								best_distance_squared = distance_squared;
								best_surface_index = neighbor_surface_index;
								best_plane = plane;
								best_velocity_dot = velocity_dot;
							}
						}
					}
				}

				edge_index = edge->edge_indices[reverse];
			}
			while (edge_index != surface->first_edge_index);

			if (best_surface_index != NONE &&
				best_distance_squared <= (physics->width * 2.f) * (physics->width * 2.f) &&
				best_velocity_dot <= 1.6f / TICKS_PER_SECOND)
			{
				distance = best_plane.n.i * clipped_position.x +
					best_plane.n.j * clipped_position.y +
					best_plane.n.k * clipped_position.z -
					(best_plane.d + physics->width);
				if (!(fabs(distance) > physics->width * 0.5f))
				{
					real new_velocity_dot = dot_product3d(&best_plane.n, &clipped_velocity);

					clipped_position.x = best_plane.n.i * -distance + clipped_position.x;
					clipped_position.y = best_plane.n.j * -distance + clipped_position.y;
					clipped_position.z = best_plane.n.k * -distance + clipped_position.z;
					if (new_velocity_dot > -1.f / TICKS_PER_SECOND)
					{
						point_from_line3d(
							(real_point3d *)&clipped_velocity,
							&best_plane.n,
							-(new_velocity_dot + 1.f / TICKS_PER_SECOND),
							(real_point3d *)&clipped_velocity);
					}

					collisions[0].t = 0.f;
					collisions[0].point.x = best_plane.n.i * -physics->width + clipped_position.x;
					collisions[0].point.y = best_plane.n.j * -physics->width + clipped_position.y;
					collisions[0].point.z = best_plane.n.k * -physics->width + clipped_position.z;
					collisions[0].plane = best_plane;
					collisions[0].object_index = NONE;
					collisions[0].surface_index = best_surface_index;
					collisions[0].flags = 0;
					collisions[0].breakable_surface_index = 0;
					collisions[0].material_index = NONE;
					collision_count = 1;
					physics->stick_surface_index = best_surface_index;
				}
			}
		}
	}

	{
		real magnitude_squared = facing.j * facing.j + facing.i * facing.i;

		if (magnitude_squared > _real_epsilon * _real_epsilon)
		{
			real inverse_magnitude = 1.0 / square_root(magnitude_squared);

			facing.i *= inverse_magnitude;
			facing.j *= inverse_magnitude;
		}
	}

	{
		short best_collision_index = NONE;
		boolean best_walkable = FALSE;
		boolean best_stuck = FALSE;
		real best_normal_k = -REAL_MAX;
		real best_velocity_dot = -REAL_MAX;

		if (!TEST_FLAG(physics->in_flags, _biped_physics_in_flying_bit))
		{
			short collision_index;

			for (collision_index = 0; collision_index < collision_count; collision_index++)
			{
				struct collision_plane *collision = &collisions[collision_index];
				boolean walkable =
					!TEST_FLAG(physics->in_flags, _biped_physics_in_dead_bit) &&
					(climbing || TEST_FLAG(collision->flags, _collision_surface_climbable_bit));
				boolean stuck =
					physics->stick_surface_index != NONE &&
					best_collision_index != NONE &&
					collisions[best_collision_index].surface_index == physics->stick_surface_index;
				real velocity_dot = -dot_product3d(&collision->plane.n, &physics->new_velocity);
				boolean better;

				if (walkable)
				{
					if (!climbing && collision->plane.n.i * facing.i + collision->plane.n.j * facing.j > 0.5f)
						better = FALSE;
					else if (!best_walkable || stuck)
						better = TRUE;
					else if (best_stuck)
						better = FALSE;
					else
						better = velocity_dot > best_velocity_dot;
				}
				else
				{
					better = !best_walkable && collision->plane.n.k > best_normal_k;
				}

				if (better)
				{
					best_velocity_dot = velocity_dot;
					best_walkable = walkable;
					best_collision_index = collision_index;
					best_stuck = stuck;
					best_normal_k = collision->plane.n.k;
				}

				if (!TEST_FLAG(physics->out_flags, _biped_physics_out_volatile_collision_bit) &&
					(TEST_FLAG(collision->flags, _collision_surface_breakable_bit) ||
					(collision->object_index != NONE &&
					!TEST_FLAG(_object_mask_scenery, object_get_type(collision->object_index)))))
				{
					SET_FLAG(physics->out_flags, _biped_physics_out_volatile_collision_bit, TRUE);
				}
			}
		}

		if (best_collision_index != NONE)
		{
			struct collision_plane *collision = &collisions[best_collision_index];
			real_plane3d plane = collision->plane;
			boolean supported = TRUE;
			real velocity_dot = -dot_product3d(&plane.n, &velocity);

			if (!best_walkable && !best_stuck)
			{
				if (best_normal_k < physics->minimum_normal_k)
				{
					supported = FALSE;
				}
				else if (TEST_FLAG(physics->in_flags, _biped_physics_in_airborne_bit) &&
					physics->ground_tangential_velocity_max < REAL_MAX)
				{
					real_vector3d tangential_velocity;
					real maximum = physics->ground_tangential_velocity_max;

					point_from_line3d(
						(real_point3d *)&velocity,
						&plane.n,
						velocity_dot,
						(real_point3d *)&tangential_velocity);
					if (magnitude_squared3d(&tangential_velocity) > maximum * maximum &&
						velocity_dot / magnitude3d(&velocity) < physics->ground_tangential_angle)
					{
						supported = FALSE;
					}
				}
			}

			if (supported)
			{
				SET_FLAG(physics->out_flags, _biped_physics_out_airborne_bit, FALSE);
				physics->ground_plane = collision->plane;
				physics->support_surface_index = collision->surface_index;
				if (physics->support_surface_index == NONE ||
					physics->support_surface_index != physics->stick_surface_index)
				{
					physics->landing_velocity = -dot_product3d(&velocity, &physics->ground_plane.n);
				}
				else
				{
					physics->landing_velocity = 0.f;
				}
			}
			else
			{
				SET_FLAG(physics->out_flags, _biped_physics_out_airborne_bit, TRUE);
				physics->ground_plane = depths_of_hell;
				physics->support_surface_index = NONE;
				physics->landing_velocity = 0.f;
			}
		}
		else
		{
			SET_FLAG(physics->out_flags, _biped_physics_out_airborne_bit, TRUE);
			physics->ground_plane = depths_of_hell;
			physics->support_surface_index = NONE;
			physics->landing_velocity = 0.f;
		}
	}

	/* port: (Halo 2's levels) a contact counts as the ground under a pill
	up to 0.2 below it (function_1f2e60: the gap from its bottom sphere,
	-0.1 (-0.25 moving) to +0.2): a biped that stood and is not going up
	keeps standing - put on that ground - where this engine had it step off
	into the air for a few ticks (stairs and small ledges going down, the
	top of a slope); not one thrown up (Halo 2 makes that one airborne:
	bipeds.cpp function_de620) */
	if (physics->ground_snap_distance > 0.f &&
		TEST_FLAG(physics->out_flags, _biped_physics_out_airborne_bit) &&
		!TEST_FLAG(physics->in_flags, _biped_physics_in_airborne_bit) &&
		!TEST_FLAG(physics->in_flags, _biped_physics_in_flying_bit) &&
		!TEST_FLAG(physics->in_flags, _biped_physics_in_melee_move_bit) &&
		clipped_velocity.k < BIPED_H2_GROUND_SNAP_MAXIMUM_RISE)
	{
		real_vector3d down = { 0.f, 0.f, -physics->ground_snap_distance };
		real_point3d snapped_position;
		real_vector3d snapped_velocity;
		struct collision_plane snaps[4];
		short snap_count = collision_move_pill(collision_flags, &clipped_position, &down, physics->height, physics->width,
			physics->biped_index, &snapped_position, &snapped_velocity, 4, snaps);
		short snap_index;

		for (snap_index = 0; snap_index < snap_count; snap_index++)
		{
			if (snaps[snap_index].plane.n.k >= physics->minimum_normal_k)
			{
				real into = dot_product3d(&clipped_velocity, &snaps[snap_index].plane.n);

				clipped_position = snapped_position;
				if (into < 0.f)
				{
					clipped_velocity.i -= snaps[snap_index].plane.n.i * into;
					clipped_velocity.j -= snaps[snap_index].plane.n.j * into;
					clipped_velocity.k -= snaps[snap_index].plane.n.k * into;
				}
				SET_FLAG(physics->out_flags, _biped_physics_out_airborne_bit, FALSE);
				physics->ground_plane = snaps[snap_index].plane;
				physics->support_surface_index = snaps[snap_index].surface_index;
				physics->landing_velocity = 0.f;
				break;
			}
		}
	}

	{
		long bumped_object_index = NONE;
		short bumped_object_type;
		real bumped_speed_squared;
		short collision_index;

		for (collision_index = 0; collision_index < collision_count; collision_index++)
		{
			long object_index = collisions[collision_index].object_index;

			if (object_index != NONE)
			{
				struct object_datum *object = object_get(object_index);
				real_vector3d relative_velocity;
				real speed_squared;
				boolean bump;

				relative_velocity.i = object->object.translational_velocity.i - clipped_velocity.i;
				relative_velocity.j = object->object.translational_velocity.j - clipped_velocity.j;
				relative_velocity.k = object->object.translational_velocity.k - clipped_velocity.k;
				speed_squared = magnitude_squared3d(&relative_velocity);
				if (bumped_object_index == NONE)
					bump = TRUE;
				else if (bumped_object_type == _object_type_vehicle)
					bump = object->object.type == _object_type_vehicle && speed_squared > bumped_speed_squared;
				else
					bump = object->object.type == _object_type_vehicle || speed_squared > bumped_speed_squared;

				if (bump)
				{
					bumped_object_type = object->object.type;
					bumped_speed_squared = speed_squared;
					bumped_object_index = object_index;
				}
			}
		}
		physics->bumped_object_index = bumped_object_index;
	}

	physics->elevator_object_index = NONE;
	{
		short collision_index;

		for (collision_index = 0; collision_index < collision_count; collision_index++)
		{
			long object_index = collisions[collision_index].object_index;

			if (object_index != NONE)
			{
				struct object_datum *machine = object_try_and_get_and_verify_type(
					object_index,
					_object_mask_machine);

				if (machine)
				{
					struct machine_definition *machine_definition =
						machine_definition_get(machine->definition_index);

					if (TEST_FLAG(machine_definition->machine.flags, _machine_never_appears_locked_bit) &&
						machine_definition->machine.elevator_node_index != NONE)
					{
						physics->elevator_object_index = object_index;
					}
				}
			}
		}
	}
#ifdef HALO_LINUX
	/* (port) a Halo 2 level's machine stood on (a surface facing up): the
	biped rides the node it touches (h2_machine_riders.c) */
	{
		extern void h2_machine_rider_contact(long biped_index, long machine_index, real_point3d const *point, real_vector3d const *normal);
		extern void h2_machine_rider_no_contact(long biped_index, real_vector3d *velocity);
		short collision_index;
		boolean riding = FALSE;

		for (collision_index = 0; collision_index < collision_count && !riding; collision_index++)
		{
			long object_index = collisions[collision_index].object_index;

			if (object_index != NONE && collisions[collision_index].plane.n.k > 0.5f &&
				object_try_and_get_and_verify_type(object_index, _object_mask_machine))
			{
				h2_machine_rider_contact(physics->biped_index, object_index, &collisions[collision_index].point,
					&collisions[collision_index].plane.n);
				riding = TRUE;
			}
		}
		set_real_vector3d(&machine_left_velocity, 0.0f, 0.0f, 0.0f);
		if (!riding)
			h2_machine_rider_no_contact(physics->biped_index, &machine_left_velocity);
	}
#endif

	physics->new_position = clipped_position;
	physics->new_velocity = clipped_velocity;
	{
		real_vector3d velocity_delta;

		velocity_delta.i = clipped_velocity.i - velocity.i;
		velocity_delta.j = clipped_velocity.j - velocity.j;
		velocity_delta.k = clipped_velocity.k - velocity.k;
		physics->collision_velocity = magnitude3d(&velocity_delta);
	}
#ifdef HALO_LINUX
	/* (a machine's rider that left it this tick keeps its move: not a
	collision's change of velocity) */
	physics->new_velocity.i += machine_left_velocity.i;
	physics->new_velocity.j += machine_left_velocity.j;
	physics->new_velocity.k += machine_left_velocity.k;
#endif
	physics->new_velocity.k -= physics->crouch_velocity;

	if (TEST_FLAG(physics->in_flags, _biped_physics_in_crouched_bit) &&
		TEST_FLAG(physics->in_flags, _biped_physics_in_trying_to_stand_bit))
	{
		struct biped_datum *biped = biped_get(physics->biped_index);

		if (biped->unit.player_index != NONE)
		{
			struct biped_definition *definition = biped_definition_get(biped->definition_index);

			if (!TEST_FLAG(definition->biped.flags, _biped_pill_centered_at_origin_bit) &&
				!TEST_FLAG(definition->biped.flags, _biped_spherical_bit))
			{
				real radius = definition->biped.collision_height_standing * 0.5f;
				real_point3d center = physics->new_position;
				struct collision_feature_list features;

				center.z += radius;
				if (collision_get_features_in_sphere(
					TEST_FLAG(physics->in_flags, _biped_physics_in_dead_bit) ?
						_collision_test_for_bipeds_dead_flags :
						_collision_test_for_bipeds_living_flags,
					&center,
					radius,
					0.f,
					definition->biped.collision_radius,
					physics->biped_index,
					&features))
				{
					real_vector3d standing_vector;
					struct collision_plane collision;

					scale_vector3d(
						global_up3d,
						definition->biped.collision_height_standing -
							2.f * definition->biped.collision_radius,
						&standing_vector);
					if (collision_features_test_vector(
						&features,
						&physics->new_position,
						&standing_vector,
						&collision))
					{
						SET_FLAG(physics->out_flags, _biped_physics_out_cannot_stand_bit, TRUE);
					}
				}
			}
		}
	}

	match_assert_valid_real_point3d("c:\\halo\\SOURCE\\units\\bipeds.c", 0xF10, &physics->new_position);
	match_assert_valid_real_vector3d("c:\\halo\\SOURCE\\units\\bipeds.c", 0xF11, &physics->new_velocity);

	HALO_OBJECTS_PHASE_POP();
	return;
}

static void biped_snap_facing(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	if (TEST_FLAG(definition->biped.flags, _biped_flying_bit) &&
		!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		real_vector3d left;
		real_vector3d up;
		real sine;
		real cosine;

		match_assert_valid_real_normal3d("c:\\halo\\SOURCE\\units\\bipeds.c", 4051, &biped->object.forward);

		cross_product3d(&biped->object.forward, global_up3d, &left);
		cross_product3d(&left, &biped->object.forward, &up);
		if (normalize3d(&up)==0.f)
		{
			up = *global_forward3d;
			left = *global_left3d;
		}

		cosine = (real)cos(biped->biped.bank);
		sine = (real)sin(biped->biped.bank);
		up.i *= cosine;
		up.j *= cosine;
		up.k *= cosine;
		normalize3d(&left);
		biped->object.up.i = left.i*sine + up.i;
		biped->object.up.j = left.j*sine + up.j;
		biped->object.up.k = left.k*sine + up.k;

		biped_verify_object_vectors(biped_index, "post-bank-snapfacing");
	}
	else if (TEST_FLAG(definition->biped.flags, _biped_climbs_anything_bit) &&
		!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		real_vector3d normal;
		real_vector3d vector;
		real_vector3d axis;
		real_vector3d forward;

		if (biped->biped.support_surface_index==NONE)
		{
			normal = biped->object.up;
		}
		else
		{
			boolean tilt_toward_surface = TRUE;

			normal = biped->biped.ground_plane.n;
			cross_product3d(&biped->object.up, &normal, &axis);
			if (normalize3d(&axis)==0.f)
			{
				if (dot_product3d(&normal, &biped->object.up)>0.f)
					tilt_toward_surface = FALSE;
				else
					axis = biped->object.forward;
			}

			if (tilt_toward_surface)
			{
				real_vector3d tilted_up = biped->object.up;

				rotate_vector_about_axis(
					&tilted_up,
					&axis,
					(real)sin(BIPED_CLIMBING_SNAP_ANGLE),
					(real)cos(BIPED_CLIMBING_SNAP_ANGLE));
				cross_product3d(&tilted_up, &normal, &vector);
				if (dot_product3d(&axis, &vector)>0.f)
					normal = tilted_up;
			}
		}

		cross_product3d(&biped->object.forward, &normal, &vector);
		cross_product3d(&normal, &vector, &forward);
		if (normalize3d(&forward)==0.f)
		{
			cross_product3d(&normal, &biped->object.up, &vector);
			cross_product3d(&normal, &vector, &forward);
			if (normalize3d(&forward)==0.f)
			{
				normal = *global_up3d;
				forward = *global_forward3d;
			}
		}

		biped->object.forward = forward;
		biped->object.up = normal;

		biped_verify_object_vectors(biped_index, "post-climb-snapfacing");
	}
	else if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit) &&
		!TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
	{
		real cosine_of_angle;

		biped_verify_object_vectors(biped_index, "pre-deadplane-snapfacing");

		cosine_of_angle = dot_product3d(&biped->object.up, &biped->biped.ground_plane.n);
		if (!(fabs(cosine_of_angle - 1.f)<_real_epsilon))
		{
			real angle = (real)acos(cosine_of_angle);

			if (angle!=0.f)
			{
				real_vector3d axis;

				cross_product3d(&biped->object.up, &biped->biped.ground_plane.n, &axis);
				if (normalize3d(&axis)!=0.f)
				{
					real cosine = (real)cos(angle);
					real sine = (real)sin(angle);

					rotate_vector_about_axis(&biped->object.up, &axis, sine, cosine);
					rotate_vector_about_axis(&biped->object.forward, &axis, sine, cosine);
					normalize3d(&biped->object.up);
					normalize3d(&biped->object.forward);
				}
			}
		}

		biped_verify_object_vectors(biped_index, "post-deadplane-snapfacing");
	}
	else
	{
		biped->object.forward.k = 0.f;
		if (normalize3d(&biped->object.forward)==0.f)
			biped->object.forward = *global_forward3d;
		biped->object.up = *global_up3d;

		biped_verify_object_vectors(biped_index, "post-normal-snapfacing");
	}

	return;
}

static void biped_update_turning(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	unsigned long flags = definition->biped.flags;

	if (TEST_FLAG(flags, _biped_flying_bit) &&
		!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		boolean nearly_stationary = FALSE;
		real_vector3d target_facing;
		real_vector3d turn_axis;
		real turn_rate;
		real target_bank;
		real bank_blend;
		real bank_time;
		real_rectangle2d aiming_bounds;
		real angular_velocity_limit;
		real angular_acceleration_limit;

		if (magnitude_squared3d(&biped->object.translational_velocity)<0.00027777778f &&
			magnitude_squared3d(&biped->object.angular_velocity)<0.0000013538552f &&
			magnitude_squared3d(&biped->unit.throttle)<0.010000001f)
		{
			real stationary_turning_threshold =
				TEST_FLAG(biped->unit.control_flags, _unit_control_exact_facing_bit) ?
				0.99000001f : definition->biped.runtime_cosine_stationary_turning_threshold;

			if (dot_product3d(
				&biped->unit.desired_facing_vector,
				&biped->object.forward)>stationary_turning_threshold)
			{
				nearly_stationary = TRUE;
			}
		}

		if (nearly_stationary)
		{
			target_facing = biped->object.forward;
		}
		else
		{
			real pitch = definition->biped.flying_pitch_amount*biped->unit.throttle.k;

			target_facing = biped->unit.desired_facing_vector;
			if (pitch!=0.f)
			{
				target_facing.k += pitch;
				if (normalize3d(&target_facing)==0.f)
					target_facing = biped->unit.desired_facing_vector;
			}
		}

		cross_product3d(&biped->object.forward, &biped->object.up, &turn_axis);
		turn_rate = dot_product3d(&turn_axis, &biped->unit.desired_facing_vector)*
			(10.f/3.f)*biped->unit.throttle.i - biped->unit.throttle.j;
		if (turn_rate>1.5f)
			turn_rate = 1.5f;

		target_bank = definition->biped.flying_bank_amount*turn_rate;
		if (biped->biped.bank*target_bank>0.f)
		{
			real bank_ratio = biped->biped.bank/target_bank;

			if (bank_ratio>1.f)
				bank_ratio = 1.f;
			bank_blend = 1.f-bank_ratio;
		}
		else
		{
			bank_blend = 1.f;
		}

		bank_time = definition->biped.flying_bank_apply_time*bank_blend +
			definition->biped.flying_bank_decay_time*(1.f-bank_blend);
		if (bank_time>0.f)
		{
			biped->biped.bank +=
				(target_bank-biped->biped.bank)/(bank_time*TICKS_PER_SECOND);
		}
		else
		{
			biped->biped.bank = target_bank;
		}

		aiming_bounds.x0 = -_pi;
		aiming_bounds.x1 = _pi;
		aiming_bounds.y0 = -_pi/2.f;
		aiming_bounds.y1 = _pi/2.f;
		angular_velocity_limit =
			definition->biped.flying_angular_velocity/TICKS_PER_SECOND;
		angular_acceleration_limit =
			definition->biped.flying_angular_acceleration/
			(TICKS_PER_SECOND*TICKS_PER_SECOND);
		if (angular_acceleration_limit==0.f)
		{
			biped->object.forward = target_facing;
		}
		else
		{
			unit_euler_aiming_update(
				NULL,
				&biped->object.forward,
				&target_facing,
				&biped->object.angular_velocity,
				&aiming_bounds,
				angular_velocity_limit,
				angular_acceleration_limit);
		}

		biped_snap_facing(biped_index);
		biped_verify_object_vectors(biped_index, "post-fly-turn");
	}
	else if (biped->unit.animation.base_seat_index!=_unit_base_seat_asleep)
	{
		boolean flaming =
			biped->unit.animation.base_seat_index==_unit_base_seat_flaming;
		real_vector3d turn_axis;
		real turn_error;
		real facing_alignment;
		boolean turn_right;

		if (TEST_FLAG(flags, _biped_climbs_anything_bit))
		{
			real_vector3d cross;
			real_vector3d error;

			cross_product3d(
				&biped->object.up,
				&biped->unit.desired_facing_vector,
				&cross);
			cross_product3d(&cross, &biped->object.up, &turn_axis);
			if (normalize3d(&turn_axis)==0.f)
				turn_axis = biped->object.forward;

			cross_product3d(&turn_axis, &biped->object.forward, &error);
			turn_error = dot_product3d(&error, &biped->object.up);
			facing_alignment = dot_product3d(&turn_axis, &biped->object.forward);
		}
		else
		{
			real_vector2d forward_2d;
			real_vector2d turn_axis_2d;

			turn_axis = biped->unit.desired_facing_vector;
			turn_axis.k = 0.f;
			turn_axis_2d.i = turn_axis.i;
			turn_axis_2d.j = turn_axis.j;
			if (normalize2d(&turn_axis_2d)==0.f)
			{
				turn_axis = biped->object.forward;
			}
			else
			{
				turn_axis.i = turn_axis_2d.i;
				turn_axis.j = turn_axis_2d.j;
			}
			turn_axis_2d.i = turn_axis.i;
			turn_axis_2d.j = turn_axis.j;

			forward_2d.i = biped->object.forward.i;
			forward_2d.j = biped->object.forward.j;
			turn_error = cross_product2d(
				&turn_axis_2d,
				&forward_2d);
			facing_alignment = dot_product2d(
				&turn_axis_2d,
				&forward_2d);
		}

		turn_right = turn_error>0.f;
		if (facing_alignment<-0.89999998f)
		{
			if (biped->unit.animation.state==_unit_state_turn_right)
				turn_right = TRUE;
			else if (biped->unit.animation.state==_unit_state_turn_left)
				turn_right = FALSE;
		}

		if (biped->biped.state==biped_state_moving ||
			TEST_FLAG(flags, _biped_turns_without_animating_bit))
		{
			if (!TEST_FLAG(biped->unit.control_flags, _unit_control_look_dont_turn_bit))
			{
				real turn_step =
					definition->biped.moving_turning_speed/TICKS_PER_SECOND;
				real cosine = (real)cos(turn_step);
				real sine = (real)sin(turn_step);
				real progress;

				if (turn_right)
					sine = -sine;

				if (TEST_FLAG(flags, _biped_climbs_anything_bit))
				{
					real_vector3d cross;

					rotate_vector_about_axis(
						&biped->object.forward,
						&biped->object.up,
						sine,
						cosine);
					cross_product3d(
						&turn_axis,
						&biped->object.forward,
						&cross);
					progress = dot_product3d(&cross, &biped->object.up);
				}
				else
				{
					real_vector2d forward_2d;
					real_vector2d turn_axis_2d;

					forward_2d.i = biped->object.forward.i;
					forward_2d.j = biped->object.forward.j;
					turn_axis_2d.i = turn_axis.i;
					turn_axis_2d.j = turn_axis.j;
					rotate_vector2d(
						&forward_2d,
						sine,
						cosine,
						&forward_2d);
					biped->object.forward.i = forward_2d.i;
					biped->object.forward.j = forward_2d.j;
					progress = cross_product2d(
						&turn_axis_2d,
						&forward_2d);
				}

				if ((!turn_right || progress<0.f) &&
					(turn_right || progress>0.f))
				{
					if (TEST_FLAG(flags, _biped_climbs_anything_bit))
					{
						real_vector3d rotation_axis;

						cross_product3d(
							&biped->object.up,
							&turn_axis,
							&rotation_axis);
						if (normalize3d(&rotation_axis)>0.f)
						{
							cross_product3d(
								&rotation_axis,
								&biped->object.up,
								&biped->object.forward);
						}
					}
					else
					{
						biped->object.forward = turn_axis;
						biped->object.forward.k = 0.f;
						biped->object.up = *global_up3d;
					}

					normalize3d(&biped->object.forward);
				}
			}

			biped_verify_object_vectors(biped_index, "post-moving-turn");
		}
		else if (biped->biped.state==biped_state_idle &&
			!flaming &&
			!TEST_FLAG(biped->unit.flags, _unit_aim_without_turning_bit) &&
			!TEST_FLAG(biped->unit.control_flags, _unit_control_look_dont_turn_bit))
		{
			real stationary_turning_threshold =
				TEST_FLAG(biped->unit.control_flags, _unit_control_exact_facing_bit) ?
				0.99000001f : definition->biped.runtime_cosine_stationary_turning_threshold;

			if (facing_alignment<stationary_turning_threshold &&
				!TEST_FLAG(definition->unit.flags, _unit_is_special_bit))
			{
				animation->state_desired = turn_right ?
					_unit_state_turn_right : _unit_state_turn_left;
			}

			biped_verify_object_vectors(biped_index, "post-standing-turn");
		}
	}

	return;
}

static void biped_update_moving(
	long biped_index,
	struct unit_animation_update_data *animation)
{
	struct biped_physics physics;
	struct biped_definition *definition;
	struct biped_datum *biped;
	real movement_scale;
	word in_flags;
#ifdef HALO_LINUX
	struct animation const *root_motion_animation = NULL;
#endif

	biped = biped_get(biped_index);

	if (TEST_FLAG(biped->object.flags, _object_at_rest_bit) &&
		TEST_FLAG(biped->object.damage_flags, _object_dead_bit) &&
		TEST_FLAG(biped->unit.animation.flags, _unit_animation_ignore_translation_bit))
	{
		return;
	}

	definition = biped_definition_get(biped->definition_index);
	physics.biped_index = biped_index;
	physics.in_flags = 0;
	physics.forward = biped->object.forward;
	if (TEST_FLAG(definition->unit.flags, _unit_simple_creature_bit))
		physics.aiming = biped->object.forward;
	else
		unit_get_aiming_vector(biped_index, &physics.aiming);

	physics.velocity = biped->object.translational_velocity;
	physics.crouch_velocity = 0.f;
	physics.acceleration_maximum = 0.0053333333f;
	physics.airborne_acceleration_maximum = 0.f;
	biped_get_physics_pill(
		biped_index,
		&physics.position,
		&physics.height,
		&physics.width);
	physics.minimum_normal_k = definition->biped.runtime_minimum_normal_k;
	physics.downhill_k0 = definition->biped.runtime_downhill_k0;
	physics.downhill_k1 = definition->biped.runtime_downhill_k1;
	physics.downhill_velocity_scale = definition->biped.downhill_velocity_scale;
	physics.uphill_k0 = definition->biped.runtime_uphill_k0;
	physics.uphill_k1 = definition->biped.runtime_uphill_k1;
	physics.uphill_velocity_scale = definition->biped.uphill_velocity_scale;
	physics.ground_plane = biped->biped.ground_plane;
	physics.ground_tangential_velocity_max = REAL_MAX;
	physics.ground_tangential_angle = 0.f;
	physics.existing_support_surface_index = biped->biped.support_surface_index;
	physics.ground_snap_distance = 0.f;
#ifdef HALO_LINUX
	{
		/* (debug, a comparison: HALO_H2_NO_GROUND_SNAP=1, none) */
		static int no_snap = -1;

		if (no_snap < 0)
			no_snap = getenv("HALO_H2_NO_GROUND_SNAP") != NULL;
		if (!no_snap && h2_player_physics_level_fast() && biped->unit.player_index != NONE &&
			!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		{
			physics.ground_snap_distance = BIPED_H2_GROUND_SNAP_DISTANCE;
		}
	}
#endif

	if (biped->biped.landing == 1)
	{
		physics.movement_desired.i = 0.f;
		physics.movement_desired.j = 0.f;
		physics.movement_desired.k = 0.f;
		physics.movement_penalty = 1.f;
	}
	else
	{
		movement_scale = 1.f;
		if (TEST_FLAG(definition->biped.flags, _biped_random_speed_increase_bit) &&
			!biped->unit.aiming_speed)
		{
			unsigned long stagger_ordinal = (unsigned long)biped_index % 137;
			real difficulty = game_difficulty_get_value(
				_game_difficulty_value_infection_forms);

			movement_scale =
				difficulty * ((real)stagger_ordinal * 0.00729927f) + 1.f;
		}

		if (!TEST_FLAG(definition->biped.flags, _biped_flying_bit) ||
			TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		{
			real throttle_x = biped->unit.throttle.i;
			real throttle_y = biped->unit.throttle.j;

			if (throttle_x != 0.f || throttle_y != 0.f ||
				biped->unit.throttle.k != 0.f)
			{
				boolean stunned = biped->unit.body_stun > 0.2f;
				char movement_base;

				if (definition->unit.stunned_movement_threshold > 0.f &&
					biped->object.recent_body_damage >
						definition->unit.stunned_movement_threshold)
				{
					stunned = TRUE;
				}

				movement_base = stunned ? _unit_state_stunned_move_front :
					_unit_state_move_front;
				if (fabs(throttle_x) >= fabs(throttle_y))
				{
					animation->state_desired = throttle_x >= 0.f ?
						movement_base : movement_base + 1;
				}
				else
				{
					animation->state_desired = throttle_y >= 0.f ?
						movement_base + 2 : movement_base + 3;
				}
			}
		}
		else
		{
			animation->state_desired = _unit_state_idle;
		}

		physics.movement_desired = *global_zero_vector3d;
#ifdef HALO_LINUX
		root_motion_animation = NULL;
#endif
		if (biped->object.animation.state.index != NONE &&
			(TEST_FLAG(biped->object.damage_flags, _object_dead_bit) ||
			!TEST_FLAG(definition->biped.flags, _biped_flying_bit)) &&
			!TEST_FLAG(
				biped->unit.animation.flags,
				_unit_animation_ignore_translation_bit))
		{
			struct animation_graph *animation_graph;
			struct animation *animation_definition;
			real dy = 0.f;
			real dyaw = 0.f;

			model_definition_get(definition->object.model.index);
			animation_graph = animation_graph_definition_get(
				biped->object.animation.animation_graph_index);
			animation_definition = TAG_BLOCK_GET_ELEMENT(
				&animation_graph->animations,
				biped->object.animation.state.index,
				struct animation);
#ifdef HALO_LINUX
			root_motion_animation = animation_definition;
#endif

			switch (animation_definition->frame_info_type)
			{
			case _animation_frame_info_xy_translation:
				{
					struct animation_frame_info_dx_dy const *frame_info =
						(struct animation_frame_info_dx_dy const *)animation_get_frame_info(
							animation_definition,
							biped->object.animation.state.frame_index,
							sizeof(struct animation_frame_info_dx_dy));

					physics.movement_desired.i = frame_info->dx;
					dy = frame_info->dy;
				}
				break;

			case _animation_frame_info_xy_translation_yaw_rotation:
				{
					struct animation_frame_info_dx_dy_dyaw const *frame_info =
						(struct animation_frame_info_dx_dy_dyaw const *)animation_get_frame_info(
							animation_definition,
							biped->object.animation.state.frame_index,
							sizeof(struct animation_frame_info_dx_dy_dyaw));

					physics.movement_desired.i = frame_info->dx;
					dy = frame_info->dy;
					physics.movement_desired.j = frame_info->dy;
					dyaw = frame_info->dyaw;
				}
				break;

			case _animation_frame_info_xyz_translation_yaw_rotation:
				{
					struct animation_frame_info_dx_dy_dz_dyaw const *frame_info =
						(struct animation_frame_info_dx_dy_dz_dyaw const *)animation_get_frame_info(
							animation_definition,
							biped->object.animation.state.frame_index,
							sizeof(struct animation_frame_info_dx_dy_dz_dyaw));

					physics.movement_desired.i = frame_info->dx;
					dy = frame_info->dy;
					physics.movement_desired.j = frame_info->dy;
					physics.movement_desired.k = frame_info->dz;
					dyaw = frame_info->dyaw;
				}
				break;
			}

			physics.movement_desired.i *= movement_scale;
			physics.movement_desired.j = dy * movement_scale;
			physics.movement_desired.k *= movement_scale;

			if (!(fabs(dyaw) < _real_epsilon))
			{
				real_vector3d rotated_forward;
				real sine_value = (real)sin(dyaw);
				real cosine_value = (real)cos(dyaw);

				rotated_forward = biped->object.forward;
				rotate_vector_about_axis(
					&rotated_forward,
					&biped->object.up,
					sine_value,
					cosine_value);
				if (TEST_FLAG(
					biped->unit.control_flags,
					_unit_control_exact_facing_bit) &&
					(biped->unit.animation.state == _unit_state_turn_left ||
					biped->unit.animation.state == _unit_state_turn_right) &&
					dot_product3d(
						&biped->object.forward,
						&biped->unit.desired_facing_vector) > 0.5f)
				{
					real_vector3d old_cross;
					real_vector3d new_cross;

					cross_product3d(
						&biped->unit.desired_facing_vector,
						&biped->object.forward,
						&old_cross);
					cross_product3d(
						&biped->unit.desired_facing_vector,
						&rotated_forward,
						&new_cross);
					if (dot_product3d(&old_cross, &biped->object.up) *
						dot_product3d(&new_cross, &biped->object.up) <= 0.f)
					{
						rotated_forward = biped->unit.desired_facing_vector;
						unit_abort_animation(biped_index);
					}
				}

				biped->object.forward = rotated_forward;
				biped_snap_facing(biped_index);
			}
		}

		if (!TEST_FLAG(definition->biped.flags, _biped_flying_bit) ||
			TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		{
			if (!TEST_FLAG(definition->biped.flags, _biped_uses_player_physics_bit) ||
				biped->unit.animation.state == _unit_state_user_animation
#ifdef HALO_LINUX
				|| biped_h2_ai_root_motion(biped, root_motion_animation)
#endif
				)
			{
				if (!TEST_FLAG(biped->biped.flags, _biped_slipping_bit) &&
					!TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
				{
					biped->object.translational_velocity.i =
						physics.movement_desired.i;
					biped->object.translational_velocity.j =
						physics.movement_desired.j;
					physics.acceleration_maximum = REAL_MAX;
				}
			}
			else
			{
				struct game_globals_player_information *player_information =
					TAG_BLOCK_GET_ELEMENT(
						&scenario_get_game_globals()->player_information,
						0,
						struct game_globals_player_information);
				struct game_globals_player_information old_player_information;
				real body_stun_scale = 1.f;
				real crouch;
				real uncrouch;
				real stun_scale;
				real forward_speed;
				real sideways_speed;
				real acceleration;

				if (cinematic_in_progress() ||
					TEST_FLAG(
						definition->biped.flags,
						_biped_uses_old_player_physics_bit))
				{
					old_player_information = *player_information;
					player_information = &old_player_information;
					old_player_information.walking_speed = 0.51200002f;
					old_player_information.run_forward_speed = 2.25f;
					old_player_information.run_backward_speed = 2.f;
					old_player_information.run_sideways_speed = 2.f;
					old_player_information.run_acceleration = 0.31999999f;
				}

				if (biped->unit.player_index != NONE)
				{
					body_stun_scale =
						player_get(biped->unit.player_index)->speed_multiplier;
				}

				crouch = biped->biped.crouch;
				uncrouch = 1.f - crouch;
				stun_scale =
					-(player_information->stun_movement_penalty *
						biped->unit.body_stun - 1.f) *
					body_stun_scale * movement_scale;
				if (biped->unit.throttle.i <= 0.f)
				{
					forward_speed = player_information->sneak_backward_speed;
					sideways_speed = player_information->run_backward_speed;
				}
				else
				{
					forward_speed = player_information->sneak_forward_speed;
					sideways_speed = player_information->run_forward_speed;
				}

				forward_speed = sideways_speed * uncrouch + forward_speed * crouch;
				sideways_speed = player_information->run_sideways_speed * uncrouch +
					player_information->sneak_sideways_speed * crouch;
				acceleration = player_information->run_acceleration * uncrouch +
					player_information->sneak_acceleration * crouch;
				if (biped->unit.animation.base_seat_index == _unit_base_seat_alert)
				{
					forward_speed = biped->unit.throttle.i <= 0.f ?
						0.f : player_information->walking_speed;
					sideways_speed = 0.f;
				}

				physics.acceleration_maximum = acceleration / TICKS_PER_SECOND;
				physics.movement_desired.i =
					biped->unit.throttle.i * stun_scale * forward_speed /
					TICKS_PER_SECOND;
				physics.movement_desired.j =
					biped->unit.throttle.j * stun_scale * sideways_speed /
					TICKS_PER_SECOND;
				physics.movement_desired.k = 0.f;
				physics.airborne_acceleration_maximum =
					player_information->airborne_acceleration / TICKS_PER_SECOND;
				if (!TEST_FLAG(
					biped->unit.control_flags,
					_unit_control_look_dont_turn_bit))
				{
					physics.forward = biped->unit.desired_facing_vector;
				}

				if (game_players_are_double_speed())
				{
					scale_vector3d(
						&physics.movement_desired,
						player_information->double_speed_multiplier,
						&physics.movement_desired);
				}
			}
		}
		else
		{
			real deceleration_scale =
				1.f - MIN(magnitude3d(&biped->unit.throttle), 1.f);
			real crouch_modifier = 1.f;
			real acceleration;

			if (definition->biped.flying_crouch_velocity_modifier > 0.f)
			{
				if (biped->biped.crouch == 1.f)
				{
					crouch_modifier =
						definition->biped.flying_crouch_velocity_modifier;
				}
				else if (biped->biped.crouch > 0.f)
				{
					crouch_modifier =
						(definition->biped.flying_crouch_velocity_modifier - 1.f) *
						biped->biped.crouch + 1.f;
				}
			}

			physics.movement_desired.i =
				definition->biped.flying_velocity * crouch_modifier * movement_scale;
			physics.movement_desired.j =
				definition->biped.flying_sidestep_velocity * crouch_modifier *
				movement_scale;
			physics.movement_desired.k =
				definition->biped.flying_sidestep_velocity * crouch_modifier *
				movement_scale;
			acceleration = (1.f - deceleration_scale) *
				definition->biped.flying_acceleration +
				definition->biped.flying_deceleration * deceleration_scale;
			physics.movement_desired.i *=
				biped->unit.throttle.i / TICKS_PER_SECOND;
			physics.movement_desired.j *=
				biped->unit.throttle.j / TICKS_PER_SECOND;
			physics.movement_desired.k *=
				biped->unit.throttle.k / TICKS_PER_SECOND;
			physics.acceleration_maximum =
				acceleration * crouch_modifier * movement_scale /
				TICKS_PER_SECOND;
			physics.airborne_acceleration_maximum =
				physics.acceleration_maximum;
		}

		if (TEST_FLAG(biped->biped.flags, _biped_airborne_bit) &&
			biped->biped.airborne_ticks < 22 &&
			biped->unit.actor_index != NONE &&
			actor_is_leaping(biped->unit.actor_index))
		{
			physics.ground_tangential_velocity_max = 0.1f;
			physics.ground_tangential_angle = 0.5f;
		}

		physics.movement_penalty = 0.f;
	}

	{
		real crouch_delta;
		real crouch_transition_velocity =
			definition->biped.runtime_crouch_transition_velocity;

		if (biped->unit.animation.base_seat_index == _unit_base_seat_crouch)
		{
			crouch_delta = 1.f - biped->biped.crouch;
			if (crouch_delta <= crouch_transition_velocity)
			{
				biped->biped.crouch = 1.f;
			}
			else
			{
				crouch_delta = crouch_transition_velocity;
				biped->biped.crouch += crouch_transition_velocity;
			}
		}
		else
		{
			crouch_delta = -biped->biped.crouch;
			if (crouch_delta >= -crouch_transition_velocity)
			{
				biped->biped.crouch = 0.f;
			}
			else
			{
				crouch_delta = -crouch_transition_velocity;
				biped->biped.crouch -= crouch_transition_velocity;
			}
		}

		if (fabs(crouch_delta) > 0.01f &&
			TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
		{
			physics.crouch_velocity =
				(definition->biped.collision_height_standing -
					definition->biped.collision_height_crouching) * crouch_delta;
		}
	}

	/* port: Halo 2's melee move (mode 6): its velocity set, and a lunge
	from standing crouches the biped (bipeds.cpp function_dd7d0) */
	{
		real_vector3d move_velocity;

		if (biped_melee_moving(biped_index) && biped_melee_move_velocity(biped_index, &move_velocity))
		{
			SET_FLAG(physics.in_flags, _biped_physics_in_melee_move_bit, TRUE);
			physics.movement_desired = move_velocity;
			physics.movement_penalty = 0.f;
			if (biped_melees[biped_melee_slot(biped_index)].move_crouches && biped->biped.crouch < 1.f)
			{
				if (TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
				{
					physics.crouch_velocity = (definition->biped.collision_height_standing -
						definition->biped.collision_height_crouching) * (1.f - biped->biped.crouch);
				}
				biped->biped.crouch = 1.f;
			}
		}
	}

	in_flags = physics.in_flags;
	if (biped->biped.crouch != 0.f)
	{
		SET_FLAG(in_flags, _biped_physics_in_crouched_bit, TRUE);
		if (!animation->crouching)
			SET_FLAG(in_flags, _biped_physics_in_trying_to_stand_bit, TRUE);
	}
	if (TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
		SET_FLAG(in_flags, _biped_physics_in_airborne_bit, TRUE);
	if (TEST_FLAG(biped->biped.flags, _biped_slipping_bit))
		SET_FLAG(in_flags, _biped_physics_in_slipping_bit, TRUE);
	if (TEST_FLAG(biped->biped.flags, _biped_absolute_movement_bit))
		SET_FLAG(in_flags, _biped_physics_in_absolute_movement_bit, TRUE);
	if (TEST_FLAG(biped->biped.flags, _biped_no_collision_bit))
		SET_FLAG(in_flags, _biped_physics_in_no_collision_bit, TRUE);
	if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		SET_FLAG(in_flags, _biped_physics_in_dead_bit, TRUE);
	if (TEST_FLAG(definition->biped.flags, _biped_flying_bit) &&
		!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		SET_FLAG(in_flags, _biped_physics_in_flying_bit, TRUE);
	}
	if (TEST_FLAG(definition->biped.flags, _biped_passes_through_bipeds_bit))
		SET_FLAG(in_flags, _biped_physics_in_pass_through_bipeds_bit, TRUE);
#ifdef HALO_LINUX
	if (biped->unit.player_index != NONE && !network_coop_player_collisions())
		SET_FLAG(in_flags, _biped_physics_in_pass_through_players_bit, TRUE);
#endif
	if (TEST_FLAG(definition->biped.flags, _biped_climbs_anything_bit) &&
		!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
	{
		SET_FLAG(in_flags, _biped_physics_in_climb_anything_bit, TRUE);
	}
	physics.in_flags = in_flags;

#ifdef HALO_LINUX
	/* (port, a Quality-preset cut: biped_far_cut.c) a far biped no player
	sees, not fighting, on the ground, moves every other tick, the skipped
	tick's move made with the next one's (swept: it cannot pass through
	anything). Off by default (HALO_BIPED_FAR_CUT=0) */
	physics.move_ticks = 1;
	if (biped_far_cut_skip(biped_index, &physics))
	{
		physics.out_flags = 0;
		physics.new_position = physics.position;
		physics.new_velocity = physics.velocity;
		physics.support_surface_index = physics.existing_support_surface_index;
		physics.stick_surface_index = NONE;
		physics.bumped_object_index = NONE;
		physics.elevator_object_index = NONE;
		physics.landing_velocity = 0.f;
		physics.collision_velocity = 0.f;
	}
	else
#endif
	{ HALO_DETAIL_BEGIN(); biped_update_physics(&physics); HALO_DETAIL_END("biped:physics"); }
	if (biped_melee_moving(biped_index)) /* (the function's own first test, inline) */
		biped_melee_move_finish(biped_index);

	if (physics.elevator_object_index == NONE)
	{
		if (biped->biped.elevator_ticks <= 0)
			biped->biped.elevator_object_index = NONE;
		else
			--biped->biped.elevator_ticks;
	}
	else
	{
		biped->biped.elevator_object_index = physics.elevator_object_index;
		biped->biped.elevator_ticks = 60;
	}

	if (TEST_FLAG(biped->unit.flags, _unit_suspended_bit))
	{
		physics.new_position = physics.position;
		SET_FLAG(physics.out_flags, _biped_physics_out_airborne_bit, FALSE);
		physics.new_velocity = *global_zero_vector3d;
		physics.velocity = *global_zero_vector3d;
	}

	{
		real_point3d new_position = physics.new_position;
		word out_flags = physics.out_flags;

		if (!TEST_FLAG(
			definition->biped.flags,
			_biped_pill_centered_at_origin_bit))
		{
			new_position.z -= physics.width;
		}
		object_translate(biped_index, &new_position, NULL);

		biped->biped.support_surface_index = physics.support_surface_index;
		biped->biped.pathfinding_point = new_position;
		biped->biped.pathfinding_surface_index = NONE;
		biped->object.translational_velocity = physics.new_velocity;
		if (!animation->crouching &&
			TEST_FLAG(out_flags, _biped_physics_out_cannot_stand_bit))
		{
			animation->crouching = TRUE;
		}

		SET_FLAG(
			biped->biped.flags,
			_biped_airborne_bit,
			TEST_FLAG(out_flags, _biped_physics_out_airborne_bit));
		SET_FLAG(
			biped->biped.flags,
			_biped_slipping_bit,
			TEST_FLAG(out_flags, _biped_physics_out_slipping_bit));
		SET_FLAG(
			biped->biped.flags,
			_biped_movement_passes_through_bipeds_bit,
			TEST_FLAG(
				definition->biped.flags,
				_biped_passes_through_bipeds_bit));

		biped->biped.ground_plane = physics.ground_plane;
		if (physics.landing_velocity > 0.f)
			biped_start_landing(biped_index, physics.landing_velocity);
		if (!TEST_FLAG(out_flags, _biped_physics_out_cannot_stand_bit))
			biped_update_jumping(biped_index, animation);

		if (biped->unit.melee_attack_state == _unit_melee_attack_impact &&
			biped->biped.impact_target_object_index != NONE)
		{
			struct object_datum *target = object_get(
				biped->biped.impact_target_object_index);
			real_vector3d melee_vector;

			match_assert(
				"c:\\halo\\SOURCE\\units\\bipeds.c",
				0x87A,
				(HALO_COLLISION_USERS_SHARED || global_current_collision_user_depth < MAXIMUM_COLLISION_USER_STACK_DEPTH));
			if (!HALO_COLLISION_USERS_SHARED) global_current_collision_users[global_current_collision_user_depth++] =
				_collision_user_bipeds;

			vector_from_points3d(
				&physics.position,
				&physics.new_position,
				&melee_vector);
			if (fast_vector_intersects_sphere(
				&physics.position,
				&melee_vector,
				&target->object.bounding_sphere_center,
				target->object.bounding_sphere_radius))
			{
				struct collision_model_instance instance;
				struct collision_model_test_vector_result model_result;
				struct collision_result world_collision;

				if (collision_model_instance_new(
					&instance,
					biped->biped.impact_target_object_index) &&
					collision_model_test_vector(
						&instance,
						FLAG(_collision_test_front_facing_surfaces_bit) |
							FLAG(_collision_test_back_facing_surfaces_bit),
						&physics.position,
						&melee_vector,
						&model_result) &&
					!collision_test_vector(
						_collision_test_for_bipeds_passthrough_living_flags,
						&physics.position,
						&melee_vector,
						biped_index,
						&world_collision))
				{
					real_point3d impact_point;
					real_plane3d impact_plane;

					point_from_line3d(
						&physics.position,
						&melee_vector,
						model_result.bsp_result.t,
						&impact_point);
					matrix4x3_transform_plane(
						&instance.matrices[model_result.node_index],
						model_result.bsp_result.plane,
						&impact_plane);
					if (model_result.bsp_result.plane_designator < 0)
						plane3d_negate(&impact_plane, &impact_plane);
					unit_impact_melee_damage(
						biped_index,
						biped->biped.impact_target_object_index,
						model_result.node_index,
						model_result.region_index,
						model_result.bsp_result.material_index,
						&impact_point,
						&impact_plane.n,
						&world_collision.location);
				}
			}

			match_assert(
				"c:\\halo\\SOURCE\\units\\bipeds.c",
				0x8A5,
				(HALO_COLLISION_USERS_SHARED || ( global_current_collision_user_depth > 1)));
			if (!HALO_COLLISION_USERS_SHARED) --global_current_collision_user_depth;
		}

		biped_bumped_object(
			biped_index,
			physics.bumped_object_index,
			&physics.velocity);
		biped_falling_damage(biped_index, physics.landing_velocity);

		SET_FLAG(
			biped->object.flags,
			_object_on_ground_bit,
			!TEST_FLAG(physics.in_flags, _biped_physics_in_flying_bit) &&
				!TEST_FLAG(biped->biped.flags, _biped_airborne_bit));
		SET_FLAG(
			biped->object.flags,
			_object_at_rest_bit,
			!TEST_FLAG(physics.in_flags, _biped_physics_in_flying_bit) &&
				!TEST_FLAG(biped->biped.flags, _biped_airborne_bit) &&
				!TEST_FLAG(out_flags, _biped_physics_out_volatile_collision_bit) &&
				magnitude_squared3d(&biped->object.translational_velocity) < 0.0001f);
		if (TEST_FLAG(biped->object.flags, _object_on_ground_bit))
			biped->object.angular_velocity = *global_zero_vector3d;
	}

	return;
}

boolean biped_new(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);

	biped->biped.ground_plane = depths_of_hell;
	biped->biped.jump_recovery_timer = 127;
	biped->biped.support_surface_index = NONE;
	biped->biped.pathfinding_surface_index = NONE;
	object_get_origin(biped_index, &biped->biped.pathfinding_point);
	biped->biped.last_pathfinding_surface_index = NONE;
	biped->biped.last_pathfinding_attempt_time = NONE;
	biped->biped.impact_target_object_index = NONE;
	if (TEST_FLAG(definition->biped.flags, _biped_climbs_anything_bit))
		biped_find_nearby_support_surface(biped_index);
	biped_snap_facing(biped_index);
	biped->biped.elevator_object_index = NONE;
	biped->biped.elevator_ticks = 0;

	return TRUE;
}

static boolean biped_check_discard(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);

	if (!game_engine_running() &&
		(TEST_FLAG(biped->object.flags, _object_outside_of_map_bit) ||
		biped->object.location.cluster_index==NONE) &&
		biped->object.position.z<-2000.f)
	{
		long actor_index = biped->unit.swarm_actor_index;

		if (actor_index==NONE)
			actor_index = biped->unit.actor_index;

		error(
			_error_silent,
			"WARNING: biped %s (%s) is in a bad place (%.1f %.1f %.1f), erasing",
			tag_name_strip_path(tag_get_name(biped->definition_index)),
			ai_debug_describe_actor(
				actor_index,
				biped_index,
				TRUE,
				temporary,
				256),
			biped->object.position.x,
			biped->object.position.y,
			biped->object.position.z);
		object_delete(biped_index);
	}

	return FALSE;
}

boolean biped_update(
	long biped_index)
{
	struct biped_datum *biped = biped_get(biped_index);
	struct biped_definition *definition = biped_definition_get(biped->definition_index);
	struct unit_animation_update_data animation;

	if (debug_biped_skip_update)
		return TRUE;

	profile_enter(biped_update_section);
	biped_verify_object_vectors(biped_index, "pre-update");

	animation.state_desired = _unit_state_idle;
	animation.crouching = FALSE;

	if (biped->object.parent_object_index!=NONE)
	{
		struct object_datum *parent = object_get(biped->object.parent_object_index);

		if (parent->object.type==_object_type_vehicle)
		{
			struct unit_datum *vehicle = vehicle_get(biped->object.parent_object_index);

			biped_vehicle_speech(biped_index);
			if (TEST_FLAG(biped->unit.control_flags, _unit_control_action_bit))
				unit_try_and_exit_seat(biped_index);

#ifdef HALO_LINUX
			/* port: a Halo 2 force model's vehicle (h2_vehicle_physics.c)
			throws its riders out once upside down and touching longer than
			its seat's turnover time */
			boolean h2_handled = FALSE;
			extern boolean h2_vehicle_physics_rider_ejected(long vehicle_index, boolean *handled);

			if (rider_ejection &&
				h2_vehicle_physics_rider_ejected(biped->object.parent_object_index, &h2_handled))
			{
				unit_exit_seat_end(biped_index);
			}
			else if (!h2_handled &&
#else
			if (
#endif
				rider_ejection &&
				vehicle->object.up.k<0.f &&
				TEST_FLAG(vehicle->object.flags, _object_on_ground_bit))
			{
				unit_exit_seat_end(biped_index);
			}
		}
		else if (parent->object.type==_object_type_biped)
		{
			animation.state_desired =
				(char)((parent->object.damage_flags & FLAG(_object_dead_bit)) | 0x20);
		}
	}
	else
	{
		biped_snap_facing(biped_index);
		if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit) ||
			!(definition->biped.flags &
				(FLAG(_biped_flying_bit) | FLAG(_biped_climbs_anything_bit))))
		{
			biped->unit.desired_facing_vector.k = 0.f;
			if (normalize3d(&biped->unit.desired_facing_vector)==0.f)
				biped->unit.desired_facing_vector = *global_forward3d;
		}

		switch (biped->unit.animation.state)
		{
		case _unit_state_move_front:
		case _unit_state_move_back:
		case _unit_state_move_left:
		case _unit_state_move_right:
			biped->biped.state = biped_state_moving;
			break;

		case _unit_state_idle:
		case _unit_state_turn_left:
		case _unit_state_turn_right:
			biped->biped.state = biped_state_idle;
			break;

		default:
			biped->biped.state = biped_state_unknown;
			break;
		}

		if (magnitude_squared3d(&biped->unit.throttle)<0.1f*0.1f)
			biped->unit.throttle = *global_zero_vector3d;

		if (TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
		{
			if (biped->biped.airborne_ticks<SCHAR_MAX)
				++biped->biped.airborne_ticks;
		}
		else
		{
			biped->biped.airborne_ticks = 0;
		}

		if (TEST_FLAG(biped->biped.flags, _biped_slipping_bit))
		{
			if (biped->biped.slipping_ticks<SCHAR_MAX)
				++biped->biped.slipping_ticks;
		}
		else
		{
			biped->biped.slipping_ticks = 0;
		}

		animation.state_desired = _unit_state_idle;
		animation.crouching = TEST_FLAG(
			biped->unit.control_flags,
			_unit_control_crouch_modifier_bit);

		biped_verify_object_vectors(biped_index, "pre-turning");
		if (!TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		{
			{ HALO_DETAIL_BEGIN(); biped_update_turning(biped_index, &animation); HALO_DETAIL_END("biped:turning"); }
			/* port: Halo 2's melee move turns it to its target */
			biped_melee_move_turn(biped_index);
			biped_verify_object_vectors(biped_index, "post-turning");
		}

		{ HALO_DETAIL_BEGIN(); biped_update_moving(biped_index, &animation); HALO_DETAIL_END("biped:moving"); }
		biped_verify_object_vectors(biped_index, "post-moving");

		if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit))
		{
			biped_update_dead(biped_index, &animation);
		}
		else if (TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
		{
			biped_update_airborne(biped_index, &animation);
		}
		else if (biped->biped.landing!=NONE)
		{
			biped_update_landing(biped_index, &animation);
		}
		else if (TEST_FLAG(biped->biped.flags, _biped_slipping_bit))
		{
			biped_update_slipping(biped_index, &animation);
		}

		biped_verify_object_vectors(biped_index, "post-dead/air/land/slip");

		if (!biped->biped.player_melee_ticks)
		{
			/* port, tests: HALO_TEST_COMMANDS' "@melee P trigger|button" (main.c)
			presses player P's melee this tick */
			boolean test_press = biped_index==biped_test_melee_unit_index;

			if (test_press)
			{
				if (HALO_ENV_ONCE("HALO_LOG_LUNGES"))
				{
					void platform_log(char const *format, ...);
					long w = unit_inventory_get_weapon(biped_index, unit_get(biped_index)->unit.current_weapon_index);

					platform_log("melee test: biped %08lx tick %ld: player %08lx weapon %08lx zoom %d h2 melee %d prevents %d", (unsigned long)biped_index,
						(long)game_time_get(), (unsigned long)biped->unit.player_index, (unsigned long)w, (int)biped->unit.current_zoom_level,
						w != NONE ? (int)(TEST_FLAG(weapon_definition_get(weapon_get(w)->definition_index)->weapon.flags, _weapon_h2_melee_bit) != 0) : -1,
						w != NONE ? (int)weapon_prevents_melee_attack(w) : -1);
				}
				biped_test_melee_unit_index = NONE;
				SET_FLAG(biped->unit.control_flags, biped_test_melee_trigger ?
					_unit_control_weapon_primary_trigger_bit : _unit_control_use_equipment_bit, TRUE);
				if (biped_test_melee_trigger)
					SET_FLAG(biped->unit.control_flags, _unit_control_use_equipment_bit, FALSE);
			}
			if (biped->unit.player_index!=NONE &&
				(TEST_FLAG(biped->unit.control_flags, _unit_control_use_equipment_bit) ||
					/* port: a sword's primary trigger (biped_lunge_weapon) */
					(TEST_FLAG(biped->unit.control_flags, _unit_control_weapon_primary_trigger_bit) &&
						biped_lunge_weapon(biped_index))))
			{
				long weapon_index = unit_inventory_get_weapon(
					biped_index,
					unit_get(biped_index)->unit.current_weapon_index);

				/* (port: and with no weapon in a PC host's game whose loadout
				may give none, game_variant_options: UNARMED_MELEE_TICKS) */
				boolean unarmed = weapon_index == NONE && biped_unarmed_melee_allowed();
				/* port: Halo 2's melee (biped_h2_melee_begin): the sword's
				primary trigger lunges, its melee button strikes */
				boolean h2_melee = !unarmed && weapon_index != NONE &&
					TEST_FLAG(weapon_definition_get(weapon_get(weapon_index)->definition_index)->weapon.flags, _weapon_h2_melee_bit);
				boolean trigger = !TEST_FLAG(biped->unit.control_flags, _unit_control_use_equipment_bit);

				if ((unarmed || !weapon_prevents_melee_attack(weapon_index)) &&
					biped->unit.current_zoom_level==NONE && h2_melee)
				{
					if (biped_h2_melee_begin(biped_index, weapon_index, trigger))
					{
						weapon_stop_reload(weapon_index);
						first_person_weapon_message_from_unit(
							biped_index,
							_first_person_weapon_message_melee);
						unit_animation_start_action(biped_index, _unit_animation_action_melee);
					}
				}
				else if ((unarmed || !weapon_prevents_melee_attack(weapon_index)) &&
					biped->unit.current_zoom_level==NONE)
				{
					short melee_speedup_ticks;

					unit_animation_start_action(biped_index, _unit_animation_action_melee);
					/* port: a player with no weapon melees in a weapon's usual
					time, the hit halfway (OpenCE's, c9ee319a: the Xbox game read
					the timing from the weapon's animations, through a weapon it
					did not check) */
					if (unarmed)
					{
						biped->biped.player_melee_ticks = UNARMED_MELEE_TICKS;
						biped->biped.player_melee_attack_tick = UNARMED_MELEE_TICKS / 2;
					}
					else
					{
					weapon_stop_reload(weapon_index);
					first_person_weapon_message_from_unit(
						biped_index,
						_first_person_weapon_message_melee);
					biped->biped.player_melee_ticks = weapon_get_first_person_animation_time(
						weapon_index,
						_weapon_first_person_animation_time_frame_count,
						_first_person_weapon_animation_melee,
						NONE);
					biped->biped.player_melee_attack_tick = biped->biped.player_melee_ticks -
						weapon_get_first_person_animation_time(
							weapon_index,
							_weapon_first_person_animation_time_private_key_frame,
							_first_person_weapon_animation_melee,
							NONE);
					}

					melee_speedup_ticks = biped->biped.player_melee_ticks >> 2;
					biped->biped.player_melee_ticks -= melee_speedup_ticks;
					biped->biped.player_melee_attack_tick -= melee_speedup_ticks;
					/* port: a sword's lunge, at an enemy in its range */
					if (!unarmed)
						biped_lunge_begin(biped_index, weapon_index);
				}
			}
		}
		else
		{
			if (biped->biped.player_melee_ticks==biped->biped.player_melee_attack_tick)
				biped_lunge_strike(biped_index);
			else if (biped->biped.player_melee_ticks>biped->biped.player_melee_attack_tick)
				biped_lunge_update(biped_index);
			--biped->biped.player_melee_ticks;
		}

		{ HALO_DETAIL_BEGIN(); biped_try_to_make_footsteps(biped_index); HALO_DETAIL_END("biped:footsteps"); }
		biped_falling_danger(biped_index);
		biped_check_discard(biped_index);
	}

	{
		short animation_result;
		HALO_DETAIL_BEGIN();

		animation_result = unit_update_animation(biped_index, &animation);
		HALO_DETAIL_END("biped:animation");
		if (animation_result==1)
			biped_jump(biped_index);
	}

	if (TEST_FLAG(biped->object.damage_flags, _object_dead_bit) &&
		TEST_FLAG(biped->object.flags, _object_at_rest_bit))
	{
		++biped->object.idle_ticks;
	}
	else
	{
		biped->object.idle_ticks = 0;
	}

	biped_verify_object_vectors(biped_index, "post-update");
	profile_exit(biped_update_section);

	return TRUE;
}
