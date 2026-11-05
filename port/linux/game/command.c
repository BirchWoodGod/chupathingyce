/*
COMMAND.C

Command mode, the commander's part (the design:
docs/superpowers/specs/2026-11-05-command-mode-design.md): a player above a
Halo CE multiplayer map ordering the side's AI squads, and dropping into
any of the side's units to play it first-person; the AI takes the unit
back when the player leaves it. Nothing changes until it is started (the
console's "command on"); the game type around it (the sides, the HQ and
its upgrades, the economy, the objectives) comes after this prototype.

The commander: the player's own unit stays where it stood, hidden and
unhurt (as Forge's monitor leaves the Spartan, forge.c), its controls not
read (the director's Forge block, director.c), and the director flies the
flying camera above the ground, pitched down at a point on it, the focus:
the screen's centre, where the camera's line meets the level, is the
cursor (the camera's line passes through the focus). The controls (the
Xbox's names; the Vita's default layout in brackets, the keyboard's in
braces, as Forge's):
- left stick [left stick] {W A S D}: the focus along the ground; left
  trigger [L] {Shift} held: faster;
- right stick [right stick] {the mouse}: across turns the camera about the
  focus, up and down brings it nearer and further (the wheel too); the
  mouse's up and down tilts it;
- A [Cross] {Space}: the squad nearest the cursor (within
  COMMAND_SELECT_RADIUS), else the next; D-pad right and left the next and
  the one before;
- right trigger [R] {left mouse button}: the squad chosen ordered to the
  cursor: MOVE (an enemy unit under it: ATTACK it);
- X [Square] {E}: the squad chosen HOLDs where it is;
- Y [Triangle] {the layout's Y}: drop into the squad's
  first living unit not a player's (or the side's unit under the cursor);
- Back and the right stick's click together [Select + D-pad up] {Tab, or
  F1 + Z}, in a unit: leave it, back above the map. Forge's flip combo
  (xinput_sdl.c keeps it from the game in a Forge game; forge.c leaves the
  monitor alone while command mode runs).

A squad is this file's own table: a side, up to COMMAND_SQUAD_SIZE units,
each a unit with a free actor of its actor variant (ai_attach_free, as
Forge places a character), the order and its point. No AI of its own: an
order steers the engine's actors as Halo 2's command scripts do
(h2_ai.c's h2_ai_actor_orders): each tick, after the actor's action has
given its orders (actors.c, command_actor_orders), actor_move_to_point to
the member's place by the order's point (a ring about it, so that they do
not stand on one another) - the AI's own path searches over the level's
walkable surfaces, which every multiplayer map carries. MOVE: until there
(COMMAND_ARRIVED of its place), fighting as it goes; then HOLD there. ATTACK:
MOVE at the target's place, seen by the squad at once, a member with a
target of its own fighting it. HOLD: the actor's own behaviour, a member
further than COMMAND_HOLD_LEASH from its place walked back.

Dropping in: players_set_local_player_unit (players.c: the cheats' bump
possession's way) puts the player in the unit; its actor stays attached
and gives it no control while a player has it (actors.c: an actor drives
its unit only with no player in it), so leaving - the player back in the
hidden unit - gives the unit back to the actor at the next tick, its
squad's order with it. A unit dropped into that dies puts the player back
above the map. A local game only (players_set_local_player_unit's); the
network's way (network_player_attach_unit) is the design's later phase.

Threads: as Forge's. command_update runs on the main thread after the
cameras update and before the tick thread starts (main.c); the console's
commands run at the top of the main loop; command_actor_orders on the tick
reads the table they wrote; command_draw reads only what command_update
wrote, and the objects' places.

The console's commands (command_command; the tests use them through
HALO_TEST_COMMANDS):
  command [on|off]           the commander's view, toggled or set
  command spawn unsc|covenant <count> <name> [x y z]
                             a squad of that many of the first actor variant
                             with name in its tag's name, at the cursor (or
                             there), on that side
  command select <n>         squad n chosen (its number on the HUD)
  command move [x y z]       the squad chosen ordered to the cursor (or there)
  command attack [n]         the squad chosen ordered at the unit under the
                             cursor (or at enemy squad n's first unit)
  command hold               the squad chosen holds where it is
  command possess [n]        drop into the squad's (or squad n's) unit
  command leave              back above the map
  command camera x y yaw distance [pitch]  the focus and the camera put
                             there (degrees)
  command press <buttons> [frames]  the commander's buttons pressed (a b x y
                             black white lt rt up down left right back combo,
                             joined by +), for frames frames (2 by default)
  command stick lx ly rx ry [frames]  the sticks held (-1 to 1)
  command where              every squad in the log: its order, each
                             unit's place, its distance to its place, its
                             actor's state, who has it
Each logs what it did ("command: ...").
*/

#include "cseries.h"
#include "real_math.h"
#include "ai/ai.h"
#include "ai/ai_script.h"
#include "ai/actor_definitions.h"
#include "ai/actors.h"
#include "ai/props.h"
#include "cache/cache_files.h"
#include "camera/observer.h"
#include "game/game.h"
#include "game/players.h"
#include "input/input.h"
#include "objects/objects.h"
#include "objects/object_types.h"
#include "physics/collisions.h"
#include "rasterizer/rasterizer.h"
#include "render/render.h"
#include "render/render_cameras_internal.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_groups.h"
#include "text/draw_string.h"
#include "text/font_group.h"
#include "units/units.h"
#include "units/unit_definitions.h"

#include "command.h"
#include "forge.h"
#include "scene_packs.h"
/* (the desktop's button icons: display.button_icons) */
#if !defined(HALO_VITA) && !defined(HALO_ANDROID)
#define COMMAND_BUTTON_ICONS 1
#include "halo_button_icons.h"
#endif
#include "halo_menus.h"
#include "../src/lang.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(const char *format, ...);
int halo_linux_mouse_look(short gamepad_index, float *yaw, float *pitch);
unsigned long halo_linux_forge_keys(float *wheel_notches);
long hud_get_font_index(void);
unsigned long system_milliseconds(void);
unsigned long long vita_host_time_us(void);
char *strtok_r(char *text, char const *separators, char **saved);

/* (forge.c, xinput_sdl.c) Forge's flip combo held */
extern int forge_combo_held;

/* ---------- constants */

enum
{
	COMMAND_MAXIMUM_SQUADS = 16,
	COMMAND_SQUAD_SIZE = 4,
	COMMAND_LINE_SIZE = 128,
	COMMAND_NOTICE_MILLISECONDS = 3000,
	COMMAND_POSSESSED_HINT_MILLISECONDS = 6000,
	/* (forge.c's keyboard keys: halo_linux_forge_keys) */
	COMMAND_KEY_SHIFT = 1 << 0,
	COMMAND_KEY_TAB = 1 << 2,
	COMMAND_KEY_WHEEL = 1 << 3,
};

/* the sides */
enum
{
	_command_side_unsc = 0,
	_command_side_covenant,
	NUMBER_OF_COMMAND_SIDES
};

/* a squad's order */
enum
{
	_command_order_none = 0,
	_command_order_move,
	_command_order_attack,
	_command_order_hold,
	NUMBER_OF_COMMAND_ORDERS
};

/* the camera: its height over the focus as a distance along its line, its
pitch, how fast the focus goes (the distance's share a second) and turns */
#define COMMAND_DISTANCE_DEFAULT 20.f
#define COMMAND_DISTANCE_MINIMUM 8.f
#define COMMAND_DISTANCE_MAXIMUM 90.f
#define COMMAND_PITCH_DEFAULT (-55.f * _pi / 180.f)
#define COMMAND_PITCH_MINIMUM (-85.f * _pi / 180.f)
#define COMMAND_PITCH_MAXIMUM (-25.f * _pi / 180.f)
#define COMMAND_PAN_RATE 1.1f
#define COMMAND_PAN_FAST 3.f
#define COMMAND_TURN_RATE 2.2f
#define COMMAND_ZOOM_RATE 1.4f
#define COMMAND_WHEEL_ZOOM 0.12f
#define COMMAND_STICK_DEAD_ZONE 0.2f
/* how far the cursor's line looks */
#define COMMAND_PICK_RANGE 400.f
/* a squad this near the cursor is chosen by A */
#define COMMAND_SELECT_RADIUS 6.f
/* a member's place on a ring this wide about the order's point */
#define COMMAND_RING_RADIUS 1.8f
/* a member this near its place has arrived; holding, one further than the
leash is walked back */
#define COMMAND_ARRIVED 2.5f
#define COMMAND_HOLD_LEASH 6.f

/* (actors.c's actor_default_state_alert and _none, as forge.c names them) */
#define COMMAND_ACTOR_DEFAULT_STATE_NONE 0
#define COMMAND_ACTOR_DEFAULT_STATE_ALERT 2
/* (ai_script.c's _ai_unit_effect_magic_sight) */
#define COMMAND_AI_UNIT_EFFECT_MAGIC_SIGHT 3
/* (actor_moving.c's _actor_mode_combat: an actor's state.mode) */
#define COMMAND_ACTOR_MODE_COMBAT 3

/* ---------- structures */

struct command_squad
{
	boolean used;
	short side;
	/* its number on the HUD (from 1) */
	short number;
	long actor_variant_index;
	char name[48];
	long units[COMMAND_SQUAD_SIZE];
	short order;
	real_point3d point;
	long surface_index;
	/* each member's place's ground and its surface (the path searches'
	destination: the surface under that place, not the middle's) */
	real_point3d places[COMMAND_SQUAD_SIZE];
	long place_surfaces[COMMAND_SQUAD_SIZE];
	long target_index;
	/* (the move's start: game time, for the log) */
	long order_time;
	long no_path_logged_time;
	boolean arrived;
};

struct command_pad
{
	boolean down[NUMBER_OF_GAMEPAD_BUTTONS];
	real sticks[NUMBER_OF_GAMEPAD_STICKS][2];
	real look_yaw;
	real look_pitch;
	unsigned long keys;
	real wheel;
	boolean toggle;
};

static struct
{
	boolean active;
	short local_player_index;
	/* the commander's own unit, hidden above the map */
	long commander_unit_index;
	boolean commander_could_take_damage;
	/* the unit dropped into, NONE above the map */
	long possessed_unit_index;
	short possessed_squad;
	/* the camera: the focus on the ground, the yaw, the pitch, the distance;
	and what the flying camera was last given (camera_*) */
	real_point3d focus;
	real yaw;
	real pitch;
	real distance;
	boolean camera_placed;
	real_point3d camera_position;
	real camera_yaw;
	real camera_pitch;
	boolean camera_jump;
	/* the cursor: where the camera's line meets the level, its surface, the
	unit under it */
	boolean cursor_valid;
	real_point3d cursor;
	long cursor_surface_index;
	long cursor_unit_index;
	struct command_squad squads[COMMAND_MAXIMUM_SQUADS];
	short selected;
	short next_number;
	boolean was_down[NUMBER_OF_GAMEPAD_BUTTONS];
	boolean toggle_was_down;
	/* the console's: buttons pressed, sticks held, for frames */
	short test_buttons_frames;
	boolean test_down[NUMBER_OF_GAMEPAD_BUTTONS];
	boolean test_toggle;
	short test_sticks_frames;
	real test_sticks[NUMBER_OF_GAMEPAD_STICKS][2];
	/* (command_toggle_request) */
	int volatile toggle_requested;
	/* the way back said this long after dropping in */
	unsigned long possessed_hint_until;
	/* the HUD's */
	char notice[COMMAND_LINE_SIZE];
	unsigned long notice_until;
} command_globals = { FALSE, 0, NONE, FALSE, NONE, NONE };

static char const *const command_side_names[NUMBER_OF_COMMAND_SIDES] = { "unsc", "covenant" };
static char const *const command_order_log_names[NUMBER_OF_COMMAND_ORDERS] = { "none", "move", "attack", "hold" };
static char const *const command_order_names[NUMBER_OF_COMMAND_ORDERS] =
{
	N_("IDLE"), N_("MOVE"), N_("ATTACK"), N_("HOLD"),
};

/* ---------- private code */

static void command_notice(
	char const *format,
	...)
{
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(command_globals.notice, sizeof(command_globals.notice), format, arguments);
	va_end(arguments);
	command_globals.notice_until = system_milliseconds() + COMMAND_NOTICE_MILLISECONDS;
}

static struct unit_datum *command_living_unit(
	long unit_index)
{
	struct object_datum *object = object_try_and_get(unit_index);

	if (!object || !(FLAG(object->object.type) & _object_mask_unit) ||
		TEST_FLAG(object->object.damage_flags, _object_dead_bit))
	{
		return NULL;
	}
	return (struct unit_datum *)object;
}

static long command_player_index(
	void)
{
	return local_player_get_player_index(command_globals.local_player_index);
}

/* a side's team: the UNSC's the commander's own (his allies, as Forge's
"player" AI team), the Covenant's the Covenant's */
static short command_side_team(
	short side)
{
	if (side == _command_side_unsc)
	{
		long player_index = command_player_index();

		return player_index != NONE ? (short)player_get(player_index)->team_index : (short)_game_team_player;
	}
	return _game_team_covenant;
}

static short command_squad_living(
	struct command_squad const *squad)
{
	short index;
	short living = 0;

	for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
	{
		if (command_living_unit(squad->units[index]))
			living++;
	}
	return living;
}

/* the squad's first living unit (NONE if none) */
static long command_squad_leader(
	struct command_squad const *squad)
{
	short index;

	for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
	{
		if (command_living_unit(squad->units[index]))
			return squad->units[index];
	}
	return NONE;
}

static boolean command_squad_center(
	struct command_squad const *squad,
	real_point3d *center)
{
	short index;
	short count = 0;

	center->x = center->y = center->z = 0.f;
	for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
	{
		real_point3d origin;

		if (!command_living_unit(squad->units[index]))
			continue;
		object_get_origin(squad->units[index], &origin);
		center->x += origin.x;
		center->y += origin.y;
		center->z += origin.z;
		count++;
	}
	if (!count)
		return FALSE;
	center->x /= count;
	center->y /= count;
	center->z /= count;
	return TRUE;
}

/* the squad whose unit unit_index is (its member slot too), NULL if none */
static struct command_squad *command_squad_of_unit(
	long unit_index,
	short *member)
{
	short squad_index;

	if (unit_index == NONE)
		return NULL;
	for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
	{
		struct command_squad *squad = &command_globals.squads[squad_index];
		short index;

		if (!squad->used)
			continue;
		for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
		{
			if (squad->units[index] == unit_index)
			{
				if (member)
					*member = index;
				return squad;
			}
		}
	}
	return NULL;
}

static struct command_squad *command_squad_selected(
	void)
{
	if (command_globals.selected < 0 || command_globals.selected >= COMMAND_MAXIMUM_SQUADS ||
		!command_globals.squads[command_globals.selected].used)
	{
		return NULL;
	}
	return &command_globals.squads[command_globals.selected];
}

/* a member's place by its squad's order's point: the first in the middle,
the others on a ring about it */
static void command_member_place(
	struct command_squad const *squad,
	short member,
	real_point3d *place)
{
	*place = squad->point;
	if (member > 0)
	{
		real angle = (real)(member - 1) * (2.f * _pi / (real)(COMMAND_SQUAD_SIZE - 1));

		place->x += COMMAND_RING_RADIUS * (real)cos(angle);
		place->y += COMMAND_RING_RADIUS * (real)sin(angle);
	}
}

static boolean command_ground(real_point3d const *point, real_point3d *ground, long *surface_index);

/* every member's place for the squad's point, each on the ground under it */
static void command_squad_places(
	struct command_squad *squad)
{
	short member;

	for (member = 0; member < COMMAND_SQUAD_SIZE; member++)
	{
		real_point3d place;
		real_point3d ground;

		command_member_place(squad, member, &place);
		squad->place_surfaces[member] = NONE;
		if (command_ground(&place, &ground, &squad->place_surfaces[member]))
			place = ground;
		squad->places[member] = place;
	}
}

static real command_distance2d(
	real_point3d const *a,
	real_point3d const *b)
{
	real dx = a->x - b->x;
	real dy = a->y - b->y;

	return (real)sqrt(dx * dx + dy * dy);
}

/* the level (and its units) under the camera's line: the cursor */
static void command_cursor_update(
	void)
{
	struct observer_result const *camera = observer_get_camera(command_globals.local_player_index);
	struct collision_result collision;
	real_vector3d vector;

	command_globals.cursor_valid = FALSE;
	command_globals.cursor_unit_index = NONE;
	if (!camera)
		return;
	vector.i = camera->forward.i * COMMAND_PICK_RANGE;
	vector.j = camera->forward.j * COMMAND_PICK_RANGE;
	vector.k = camera->forward.k * COMMAND_PICK_RANGE;
	if (collision_test_vector(
			FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
			FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_bipeds_bit) |
			FLAG(_collision_test_objects_vehicles_bit),
			&camera->position,
			&vector,
			command_globals.commander_unit_index,
			&collision))
	{
		command_globals.cursor_valid = TRUE;
		command_globals.cursor = collision.point;
		command_globals.cursor_surface_index = collision.type == _collision_result_structure ? collision.surface_index : NONE;
		if (collision.type == _collision_result_object && object_try_and_get(collision.object_index))
		{
			long hit = object_get_ultimate_parent(collision.object_index);

			if (command_living_unit(hit))
				command_globals.cursor_unit_index = hit;
		}
	}
}

/* the ground under a point (its height, its surface), FALSE if none within
reach */
static boolean command_ground(
	real_point3d const *point,
	real_point3d *ground,
	long *surface_index)
{
	struct collision_result collision;
	real_point3d start;
	real_vector3d down = { 0.f, 0.f, 0.f };
	short attempt;

	/* (near the point first - under an overhang the ground, not the rock
	above -, then from high over it) */
	for (attempt = 0; attempt < 2; attempt++)
	{
		start = *point;
		start.z += attempt ? 60.f : 3.f;
		down.k = attempt ? -200.f : -12.f;
		if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
				&start, &down, NONE, &collision))
		{
			*ground = collision.point;
			if (surface_index)
				*surface_index = collision.surface_index;
			return TRUE;
		}
	}
	return FALSE;
}

static void command_unit_set_visible(
	long unit_index,
	boolean visible)
{
	struct object_datum *unit = object_try_and_get(unit_index);
	long child_index;

	if (!unit)
		return;
	object_set_visibility(unit_index, visible);
	for (child_index = unit->object.first_child_object_index; child_index != NONE;)
	{
		struct object_datum *child = object_try_and_get(child_index);

		if (!child)
			break;
		object_set_visibility(child_index, visible);
		child_index = child->object.next_object_index;
	}
}

/* the flying camera put above the focus */
static void command_camera_place(
	void)
{
	real_vector3d forward;

	forward.i = (real)(cos(command_globals.pitch) * cos(command_globals.yaw));
	forward.j = (real)(cos(command_globals.pitch) * sin(command_globals.yaw));
	forward.k = (real)sin(command_globals.pitch);
	command_globals.camera_position.x = command_globals.focus.x - forward.i * command_globals.distance;
	command_globals.camera_position.y = command_globals.focus.y - forward.j * command_globals.distance;
	command_globals.camera_position.z = command_globals.focus.z - forward.k * command_globals.distance;
	command_globals.camera_yaw = command_globals.yaw;
	command_globals.camera_pitch = command_globals.pitch;
	director_forge_camera(command_globals.local_player_index, TRUE, &command_globals.camera_position, &forward);
	command_globals.camera_placed = TRUE;
}

/* the view from above, from where the player's unit (or the camera) is */
static void command_view_begin(
	void)
{
	real_point3d from;
	real_point3d ground;
	struct observer_result const *camera = observer_get_camera(command_globals.local_player_index);

	if (object_try_and_get(command_globals.possessed_unit_index))
		object_get_origin(command_globals.possessed_unit_index, &from);
	else if (object_try_and_get(command_globals.commander_unit_index))
		object_get_origin(command_globals.commander_unit_index, &from);
	else if (camera)
		from = camera->position;
	else
		from.x = from.y = from.z = 0.f;
	command_globals.focus = from;
	if (command_ground(&from, &ground, NULL))
		command_globals.focus.z = ground.z;
	if (camera)
		command_globals.yaw = (real)atan2(camera->forward.j, camera->forward.i);
	command_camera_place();
}

/* the map built out for command mode: what a multiplayer map lacks - the
AI characters and their data, the dropships - from the player's own
campaign maps, built in memory and loaded now (scene_packs_load_in_memory:
nothing written to the memory card), each once a map */
static char const *const command_build_out_packs[] = { "command_marines", "command_covenant", "command_dropships" };

static void command_build_out(
	void)
{
	short index;

	for (index = 0; index < (short)NUMBEROF(command_build_out_packs); index++)
	{
		char why[160];
		long progress = 0;
		unsigned long before = scene_packs_reserved_bytes();
		unsigned long long started = vita_host_time_us();

		if (scene_packs_load_in_memory(command_build_out_packs[index]))
		{
			platform_log("command: build-out: %s in memory in %.1f s (%lu KB more of the tag cache, %lu KB held by packs)",
				command_build_out_packs[index], (double)(vita_host_time_us() - started) / 1000000.0,
				(scene_packs_reserved_bytes() - before) / 1024, scene_packs_reserved_bytes() / 1024);
		}
		else
		{
			why[0] = 0;
			scene_packs_status(command_build_out_packs[index], &progress, why, sizeof(why));
			platform_log("command: build-out: %s not loaded: %s", command_build_out_packs[index], why[0] ? why : "?");
		}
	}
}

static boolean command_begin(
	void)
{
	long player_index;
	struct unit_datum *unit;

	if (command_globals.active)
		return TRUE;
	if (game_connection() != _game_connection_local)
	{
		platform_log("command: only in a local game (for now)");
		return FALSE;
	}
	command_globals.local_player_index = 0;
	player_index = command_player_index();
	if (player_index == NONE || !(unit = command_living_unit(player_get(player_index)->unit_index)))
	{
		platform_log("command: no local player with a living unit");
		return FALSE;
	}
	/* (Forge's monitor first back to its Spartan: one flying camera) */
	if (forge_monitor_active())
		forge_command("off");
	command_build_out();
	command_globals.commander_unit_index = player_get(player_index)->unit_index;
	command_globals.commander_could_take_damage = !TEST_FLAG(unit->object.damage_flags, _object_cannot_take_damage_bit);
	SET_FLAG(unit->object.damage_flags, _object_cannot_take_damage_bit, TRUE);
	command_unit_set_visible(command_globals.commander_unit_index, FALSE);
	players_unzoom_all();
	command_globals.possessed_unit_index = NONE;
	command_globals.possessed_squad = NONE;
	command_globals.pitch = COMMAND_PITCH_DEFAULT;
	command_globals.distance = COMMAND_DISTANCE_DEFAULT;
	command_globals.active = TRUE;
	command_view_begin();
	platform_log("command: %s on: the commander above %.2f %.2f %.2f (yaw %.0f, distance %.1f)", COMMAND_MODE_NAME,
		command_globals.focus.x, command_globals.focus.y, command_globals.focus.z,
		command_globals.yaw * 180.f / _pi, command_globals.distance);
	command_notice("%s", T(COMMAND_MODE_NAME));

	return TRUE;
}

static void command_leave(
	char const *why);

static void command_end(
	void)
{
	struct object_datum *unit;

	if (!command_globals.active)
		return;
	if (command_globals.possessed_unit_index != NONE)
		command_leave("command mode ended");
	unit = object_try_and_get(command_globals.commander_unit_index);
	if (unit)
	{
		command_unit_set_visible(command_globals.commander_unit_index, TRUE);
		if (command_globals.commander_could_take_damage)
			SET_FLAG(unit->object.damage_flags, _object_cannot_take_damage_bit, FALSE);
	}
	director_forge_camera(command_globals.local_player_index, FALSE, NULL, NULL);
	command_globals.active = FALSE;
	command_globals.camera_placed = FALSE;
	command_globals.commander_unit_index = NONE;
	platform_log("command: off: the player back in his own unit");
}

/* ---- squads */

static long command_actor_variant_find(
	char const *name)
{
	struct tag_iterator iterator;
	long tag_index;

	tag_iterator_new(&iterator, ACTOR_VARIANT_DEFINITION_TAG);
	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		char const *tag_name = tag_get_name(tag_index);

		if (tag_get_group_tag(tag_index) != ACTOR_VARIANT_DEFINITION_TAG || !tag_name)
			continue;
		if (strstr(tag_name, name) && actor_variant_definition_get(tag_index)->unit_reference.index != NONE)
			return tag_index;
	}
	return NONE;
}

/* a unit of the actor variant, with a free actor, on the side's team (as
forge.c's forge_place places a character) */
static long command_unit_spawn(
	long actor_variant_index,
	short side,
	real_point3d const *position,
	real yaw)
{
	struct actor_variant_definition *variant = actor_variant_definition_get(actor_variant_index);
	struct object_placement_data placement;
	struct unit_datum *unit;
	long object_index;
	short team = command_side_team(side);

	object_placement_data_new(&placement, variant->unit_reference.index, NONE);
	SET_FLAG(placement.flags, _new_object_never_automatically_delete_bit, TRUE);
	placement.position = *position;
	placement.forward.i = (real)cos(yaw);
	placement.forward.j = (real)sin(yaw);
	placement.forward.k = 0.f;
	object_index = object_new(&placement);
	if (object_index == NONE)
		return NONE;
	if (variant->actor_reference.index != NONE)
		actor_customize_unit(actor_variant_index, object_index);
	ai_scripting_attach_free(object_index, actor_variant_index);
	unit = unit_get(object_index);
	unit->object.owner_team_index = team;
	/* (always active, as ai_force_active makes an encounter: a dormant
	actor is not updated - out of the players' sight with nothing to do it
	goes dormant - and the commander's orders must reach it anywhere) */
	if (unit->unit.actor_index != NONE)
	{
		struct actor_datum *actor = actor_get(unit->unit.actor_index);

		actor->meta.team_index = team;
		actor->meta.force_active = TRUE;
		actor_set_dormant(unit->unit.actor_index, FALSE);
	}
	return object_index;
}

static struct command_squad *command_squad_spawn(
	short side,
	short count,
	char const *name,
	real_point3d const *at)
{
	long actor_variant_index = command_actor_variant_find(name);
	struct command_squad *squad = NULL;
	short squad_index;
	short index;
	real_point3d ground;
	long surface_index = NONE;
	char const *leaf;

	if (actor_variant_index == NONE)
	{
		platform_log("command: spawn: no actor variant named like \"%s\" (the map's tags and the packs loaded)", name);
		return NULL;
	}
	for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
	{
		if (!command_globals.squads[squad_index].used)
		{
			squad = &command_globals.squads[squad_index];
			break;
		}
	}
	if (!squad)
	{
		platform_log("command: spawn: the squads' table is full (%d)", COMMAND_MAXIMUM_SQUADS);
		return NULL;
	}
	csmemset(squad, 0, sizeof(*squad));
	for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
		squad->units[index] = NONE;
	squad->used = TRUE;
	squad->side = side;
	squad->number = ++command_globals.next_number;
	squad->actor_variant_index = actor_variant_index;
	leaf = strrchr(tag_get_name(actor_variant_index), '\\');
	snprintf(squad->name, sizeof(squad->name), "%s", leaf ? leaf + 1 : tag_get_name(actor_variant_index));
	squad->target_index = NONE;
	squad->point = *at;
	if (command_ground(at, &ground, &surface_index))
		squad->point = ground;
	squad->surface_index = surface_index;
	squad->order = _command_order_hold;
	squad->arrived = TRUE;
	command_squad_places(squad);
	count = (short)PIN(count, 1, COMMAND_SQUAD_SIZE);
	for (index = 0; index < count; index++)
	{
		real_point3d place;

		command_member_place(squad, index, &place);
		/* (each on the ground under its own place: on a slope the middle's
		height put one in the hill, and it fell through the level) */
		{
			real_point3d member_ground;

			if (command_ground(&place, &member_ground, NULL))
				place.z = member_ground.z;
		}
		place.z += 0.5f;
		squad->units[index] = command_unit_spawn(actor_variant_index, side, &place,
			(real)index * 0.7f + (side == _command_side_unsc ? 0.f : _pi));
	}
	ai_update_team_status();
	platform_log("command: squad %d (%s, %s) of %d spawned at %.2f %.2f %.2f, team %d", squad->number, squad->name,
		command_side_names[side], command_squad_living(squad), squad->point.x, squad->point.y, squad->point.z,
		command_side_team(side));
	if (command_squad_selected() == NULL && side == _command_side_unsc)
		command_globals.selected = (short)(squad - command_globals.squads);
	return squad;
}

static void command_squad_order(
	struct command_squad *squad,
	short order,
	real_point3d const *point,
	long surface_index,
	long target_index)
{
	real_point3d center;
	real distance = 0.f;

	squad->order = order;
	squad->point = *point;
	squad->surface_index = surface_index;
	squad->target_index = target_index;
	squad->order_time = game_time_get();
	squad->arrived = order == _command_order_hold;
	command_squad_places(squad);
	/* (a member's actor gone dormant - out of sight, nothing to do - woken:
	a dormant actor is not updated, its order never reached) */
	{
		short index;

		for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
		{
			struct unit_datum *unit = command_living_unit(squad->units[index]);

			if (unit && unit->unit.actor_index != NONE)
				actor_set_dormant(unit->unit.actor_index, FALSE);
		}
	}
	if (command_squad_center(squad, &center))
		distance = command_distance2d(&center, point);
	/* (attacking a unit: the squad sees it at once) */
	if (order == _command_order_attack && target_index != NONE)
	{
		short index;

		for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
		{
			struct unit_datum *unit = command_living_unit(squad->units[index]);

			if (unit && unit->unit.actor_index != NONE)
			{
				/* (as ai_magically_see_unit, for this actor: ai_script.c) */
				long prop_index = prop_get_base_by_unit_index(unit->unit.actor_index, target_index, TRUE, FALSE);

				if (prop_index != NONE)
					actor_handle_unit_effect(unit->unit.actor_index, prop_index, COMMAND_AI_UNIT_EFFECT_MAGIC_SIGHT);
			}
		}
	}
	platform_log("command: squad %d ordered %s to %.2f %.2f %.2f (surface %ld), %.1f wu from its centre, tick %ld",
		squad->number, command_order_log_names[order], point->x, point->y, point->z, surface_index, distance,
		(long)game_time_get());
	command_notice(T("Squad %d: %s"), squad->number, T(command_order_names[order]));
}

static void command_squads_update(
	void)
{
	short squad_index;

	for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
	{
		struct command_squad *squad = &command_globals.squads[squad_index];
		short index;
		boolean all_there = TRUE;
		short living = 0;

		if (!squad->used)
			continue;
		/* (attacking: the point follows the target while it lives) */
		if (squad->order == _command_order_attack)
		{
			if (command_living_unit(squad->target_index))
			{
				object_get_origin(squad->target_index, &squad->point);
				command_squad_places(squad);
			}
			else if (command_squad_of_unit(squad->target_index, NULL) &&
				command_squad_leader(command_squad_of_unit(squad->target_index, NULL)) != NONE)
			{
				/* (a squad's unit: on to the next of that squad) */
				struct command_squad *enemy = command_squad_of_unit(squad->target_index, NULL);

				squad->target_index = command_squad_leader(enemy);
				platform_log("command: squad %d: its target is dead: on to squad %d's next", squad->number, enemy->number);
			}
			else
			{
				platform_log("command: squad %d: its target is dead: holding", squad->number);
				squad->order = _command_order_hold;
				squad->arrived = TRUE;
				continue;
			}
		}
		if (squad->order != _command_order_move)
			continue;
		for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
		{
			struct unit_datum *unit = command_living_unit(squad->units[index]);
			real_point3d origin;
			real_point3d place;

			if (!unit || unit->unit.player_index != NONE)
				continue;
			living++;
			object_get_origin(squad->units[index], &origin);
			place = squad->places[index];
			if (command_distance2d(&origin, &place) > COMMAND_ARRIVED)
				all_there = FALSE;
		}
		if (living && all_there)
		{
			squad->order = _command_order_hold;
			squad->arrived = TRUE;
			platform_log("command: squad %d arrived at %.2f %.2f %.2f after %.1f s: holding", squad->number,
				squad->point.x, squad->point.y, squad->point.z,
				(real)(game_time_get() - squad->order_time) / (real)TICKS_PER_SECOND);
		}
	}
}

/* ---- dropping in and out */

static boolean command_possess(
	long unit_index)
{
	short member = NONE;
	struct command_squad *squad = command_squad_of_unit(unit_index, &member);
	struct unit_datum *unit = command_living_unit(unit_index);

	if (!unit || !squad)
	{
		platform_log("command: possess: not a squad's living unit");
		return FALSE;
	}
	if (squad->side != _command_side_unsc)
	{
		platform_log("command: possess: squad %d is not the commander's side", squad->number);
		return FALSE;
	}
	if (unit->unit.player_index != NONE)
	{
		platform_log("command: possess: a player has that unit");
		return FALSE;
	}
	if (command_globals.possessed_unit_index != NONE)
		command_leave("dropping into another");
	players_set_local_player_unit(command_globals.local_player_index, unit_index);
	command_globals.possessed_unit_index = unit_index;
	command_globals.possessed_squad = (short)(squad - command_globals.squads);
	director_forge_camera(command_globals.local_player_index, FALSE, NULL, NULL);
	command_globals.camera_placed = FALSE;
	command_globals.possessed_hint_until = system_milliseconds() + COMMAND_POSSESSED_HINT_MILLISECONDS;
	platform_log("command: possess: the player in squad %d's unit %d (%lx, actor %lx kept, its player %ld)", squad->number,
		member + 1, (unsigned long)unit_index, (unsigned long)unit->unit.actor_index, (long)unit->unit.player_index);
	command_notice(T("You are in squad %d's unit"), squad->number);
	return TRUE;
}

/* the combo with no squad chosen: the commander's own unit played, first
person (shown and hurt as any Spartan), until the combo again */
static boolean command_possess_own(
	void)
{
	struct unit_datum *own = command_living_unit(command_globals.commander_unit_index);

	if (!own)
	{
		platform_log("command: possess: the commander's own unit is not alive");
		return FALSE;
	}
	command_unit_set_visible(command_globals.commander_unit_index, TRUE);
	if (command_globals.commander_could_take_damage)
		SET_FLAG(own->object.damage_flags, _object_cannot_take_damage_bit, FALSE);
	command_globals.possessed_unit_index = command_globals.commander_unit_index;
	command_globals.possessed_squad = NONE;
	director_forge_camera(command_globals.local_player_index, FALSE, NULL, NULL);
	command_globals.camera_placed = FALSE;
	command_globals.possessed_hint_until = system_milliseconds() + COMMAND_POSSESSED_HINT_MILLISECONDS;
	platform_log("command: possess: the player in his own unit (%lx)", (unsigned long)command_globals.commander_unit_index);
	command_notice("%s", T("You are in your own unit"));
	return TRUE;
}

static void command_leave(
	char const *why)
{
	long unit_index = command_globals.possessed_unit_index;
	struct unit_datum *unit;
	long player_index = command_player_index();

	if (unit_index == NONE)
		return;
	command_globals.possessed_unit_index = NONE;
	command_globals.possessed_squad = NONE;
	/* (the commander's own unit: hidden and unhurt again, as above the map) */
	if (unit_index == command_globals.commander_unit_index)
	{
		struct unit_datum *own = command_living_unit(unit_index);

		if (own)
		{
			command_globals.commander_could_take_damage = !TEST_FLAG(own->object.damage_flags, _object_cannot_take_damage_bit);
			SET_FLAG(own->object.damage_flags, _object_cannot_take_damage_bit, TRUE);
			command_unit_set_visible(unit_index, FALSE);
		}
	}
	else if (player_index != NONE && command_living_unit(command_globals.commander_unit_index))
		players_set_local_player_unit(command_globals.local_player_index, command_globals.commander_unit_index);
	else
		platform_log("command: leave: the commander's own unit is gone");
	unit = command_living_unit(unit_index);
	platform_log("command: leave (%s): unit %lx %s, its actor %lx, its player %ld", why, (unsigned long)unit_index,
		unit ? "alive" : "dead", (unsigned long)(unit ? unit->unit.actor_index : NONE),
		(long)(unit ? unit->unit.player_index : NONE));
	if (command_globals.active)
	{
		/* (the view from above, over the unit left) */
		real_point3d from;

		if (unit)
		{
			object_get_origin(unit_index, &from);
			command_globals.focus = from;
		}
		command_camera_place();
	}
}

/* ---- the controls */

static void command_pad_get(
	struct command_pad *pad)
{
	long player_index = command_player_index();
	short button;
	short stick;

	csmemset(pad, 0, sizeof(*pad));
	if (player_index != NONE)
	{
		short gamepad_index = player_get(player_index)->local_player_index;

		if (gamepad_index != NONE && input_has_gamepad(gamepad_index))
		{
			struct gamepad_state const *gamepad = input_get_gamepad_state(gamepad_index);
			float yaw, pitch;

			for (button = 0; button < NUMBER_OF_GAMEPAD_BUTTONS; button++)
				pad->down[button] = gamepad->buttons[button] != 0;
			for (stick = 0; stick < NUMBER_OF_GAMEPAD_STICKS; stick++)
			{
				pad->sticks[stick][0] = (real)gamepad->sticks[stick].x / 32767.f;
				pad->sticks[stick][1] = (real)gamepad->sticks[stick].y / 32767.f;
			}
			if (halo_linux_mouse_look(gamepad_index, &yaw, &pitch))
			{
				pad->look_yaw = yaw;
				pad->look_pitch = pitch;
			}
			if (gamepad_index == 0)
			{
				float wheel = 0.f;

				pad->keys = halo_linux_forge_keys(&wheel);
				pad->wheel = wheel;
			}
		}
	}
	pad->toggle = forge_combo_held || (pad->keys & COMMAND_KEY_TAB) != 0;
	if (command_globals.test_buttons_frames > 0)
	{
		for (button = 0; button < NUMBER_OF_GAMEPAD_BUTTONS; button++)
			pad->down[button] |= command_globals.test_down[button];
		pad->toggle |= command_globals.test_toggle;
	}
	if (command_globals.test_sticks_frames > 0)
	{
		for (stick = 0; stick < NUMBER_OF_GAMEPAD_STICKS; stick++)
		{
			pad->sticks[stick][0] = command_globals.test_sticks[stick][0];
			pad->sticks[stick][1] = command_globals.test_sticks[stick][1];
		}
	}
	for (stick = 0; stick < NUMBER_OF_GAMEPAD_STICKS; stick++)
	{
		short axis;

		for (axis = 0; axis < 2; axis++)
		{
			real value = pad->sticks[stick][axis];

			if (value > -COMMAND_STICK_DEAD_ZONE && value < COMMAND_STICK_DEAD_ZONE)
				value = 0.f;
			pad->sticks[stick][axis] = PIN(value, -1.f, 1.f);
		}
	}
}

static void command_select_step(
	short step)
{
	short tries;
	short index = command_globals.selected;

	for (tries = 0; tries < COMMAND_MAXIMUM_SQUADS; tries++)
	{
		index = (short)((index + step + COMMAND_MAXIMUM_SQUADS) % COMMAND_MAXIMUM_SQUADS);
		if (command_globals.squads[index].used && command_globals.squads[index].side == _command_side_unsc &&
			command_squad_living(&command_globals.squads[index]))
		{
			command_globals.selected = index;
			platform_log("command: squad %d chosen", command_globals.squads[index].number);
			command_notice(T("Squad %d"), command_globals.squads[index].number);
			return;
		}
	}
}

/* A: the commander's squad nearest the cursor, else the next */
static void command_select_at_cursor(
	void)
{
	short squad_index;
	short best = NONE;
	real best_distance = COMMAND_SELECT_RADIUS;

	if (command_globals.cursor_valid)
	{
		for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
		{
			struct command_squad *squad = &command_globals.squads[squad_index];
			short index;

			if (!squad->used || squad->side != _command_side_unsc)
				continue;
			for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
			{
				real_point3d origin;
				real distance;

				if (!command_living_unit(squad->units[index]))
					continue;
				object_get_origin(squad->units[index], &origin);
				distance = command_distance2d(&origin, &command_globals.cursor);
				if (distance < best_distance)
				{
					best_distance = distance;
					best = squad_index;
				}
			}
		}
	}
	if (best == NONE)
	{
		command_select_step(1);
		return;
	}
	command_globals.selected = best;
	platform_log("command: squad %d chosen at the cursor", command_globals.squads[best].number);
	command_notice(T("Squad %d"), command_globals.squads[best].number);
}

/* R: the squad chosen ordered at the cursor: an enemy unit under it
attacked, else moved there */
static void command_order_at_cursor(
	void)
{
	struct command_squad *squad = command_squad_selected();
	struct unit_datum *target;

	if (!squad || !command_globals.cursor_valid)
		return;
	target = command_living_unit(command_globals.cursor_unit_index);
	if (target && target->object.owner_team_index != command_side_team(squad->side) &&
		!command_squad_of_unit(command_globals.cursor_unit_index, NULL))
	{
		command_squad_order(squad, _command_order_attack, &command_globals.cursor, NONE, command_globals.cursor_unit_index);
	}
	else if (target && command_squad_of_unit(command_globals.cursor_unit_index, NULL) &&
		command_squad_of_unit(command_globals.cursor_unit_index, NULL)->side != squad->side)
	{
		command_squad_order(squad, _command_order_attack, &command_globals.cursor, NONE, command_globals.cursor_unit_index);
	}
	else
	{
		real_point3d ground = command_globals.cursor;
		long surface_index = command_globals.cursor_surface_index;

		if (surface_index == NONE)
			command_ground(&command_globals.cursor, &ground, &surface_index);
		command_squad_order(squad, _command_order_move, &ground, surface_index, NONE);
	}
}

static void command_hold_here(
	void)
{
	struct command_squad *squad = command_squad_selected();
	real_point3d center;
	real_point3d ground;
	long surface_index = NONE;

	if (!squad || !command_squad_center(squad, &center))
		return;
	ground = center;
	command_ground(&center, &ground, &surface_index);
	command_squad_order(squad, _command_order_hold, &ground, surface_index, NONE);
}

/* Y: into the side's unit under the cursor, else the squad chosen's first
living one no player has */
static void command_drop_in(
	void)
{
	struct command_squad *squad;
	short index;

	squad = command_squad_of_unit(command_globals.cursor_unit_index, NULL);
	if (squad && squad->side == _command_side_unsc)
	{
		command_possess(command_globals.cursor_unit_index);
		return;
	}
	squad = command_squad_selected();
	if (!squad)
		return;
	for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
	{
		struct unit_datum *unit = command_living_unit(squad->units[index]);

		if (unit && unit->unit.player_index == NONE)
		{
			command_possess(squad->units[index]);
			return;
		}
	}
}

static void command_where(
	void)
{
	short squad_index;

	platform_log("command: where: %s, %s, focus %.2f %.2f %.2f yaw %.0f pitch %.0f distance %.1f, cursor %s %.2f %.2f %.2f, %s",
		command_globals.active ? "on" : "off",
		command_globals.possessed_unit_index != NONE ? "in a unit" : "above the map", command_globals.focus.x,
		command_globals.focus.y, command_globals.focus.z, command_globals.yaw * 180.f / _pi,
		command_globals.pitch * 180.f / _pi, command_globals.distance, command_globals.cursor_valid ? "on" : "off",
		command_globals.cursor.x, command_globals.cursor.y, command_globals.cursor.z,
		command_squad_selected() ? "a squad chosen" : "no squad chosen");
	for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
	{
		struct command_squad *squad = &command_globals.squads[squad_index];
		short index;

		if (!squad->used)
			continue;
		platform_log("command: where: squad %d%s (%s, %s) %s to %.2f %.2f %.2f, %d alive", squad->number,
			squad_index == command_globals.selected ? "*" : "", squad->name, command_side_names[squad->side],
			command_order_log_names[squad->order], squad->point.x, squad->point.y, squad->point.z,
			command_squad_living(squad));
		for (index = 0; index < COMMAND_SQUAD_SIZE; index++)
		{
			struct unit_datum *unit = command_living_unit(squad->units[index]);
			real_point3d origin;
			real_point3d place;

			if (squad->units[index] == NONE)
				continue;
			if (!unit)
			{
				platform_log("command: where:   unit %d dead", index + 1);
				continue;
			}
			object_get_origin(squad->units[index], &origin);
			command_member_place(squad, index, &place);
			if (unit->unit.actor_index != NONE)
			{
				struct actor_datum *actor = actor_get(unit->unit.actor_index);

				platform_log("command: where:   unit %d at %.2f %.2f %.2f, %.1f wu from its place, actor %lx action %d"
					" mode %d destination %d at %d path %d moving %d movement %d throttle %.2f %.2f dormant %d,"
					" team %d, player %ld", index + 1, origin.x, origin.y, origin.z,
					command_distance2d(&origin, &place), (unsigned long)unit->unit.actor_index, actor->state.action,
					actor->state.mode, actor->control.path.destination_orders.destination_type,
					actor->control.path.at_destination, actor->control.path.path.valid, actor->control.moving,
					actor->output.movement_type, actor->output.throttle.i, actor->output.throttle.j, actor->meta.dormant,
					unit->object.owner_team_index, (long)unit->unit.player_index);
			}
			else
			{
				platform_log("command: where:   unit %d at %.2f %.2f %.2f, %.1f wu from its place, no actor, player %ld",
					index + 1, origin.x, origin.y, origin.z, command_distance2d(&origin, &place),
					(long)unit->unit.player_index);
			}
		}
	}
}

/* ---- the console's words */

static boolean command_word(
	char const **text,
	char *word,
	int size)
{
	int length = 0;

	while (**text == ' ')
		(*text)++;
	while (**text && **text != ' ' && length < size - 1)
		word[length++] = *(*text)++;
	word[length] = 0;
	while (**text && **text != ' ')
		(*text)++;
	return length > 0;
}

static boolean command_point_parse(
	char const *text,
	real_point3d *point)
{
	float x, y, z;

	if (sscanf(text, "%f %f %f", &x, &y, &z) != 3)
		return FALSE;
	point->x = x;
	point->y = y;
	point->z = z;
	return TRUE;
}

static boolean command_buttons_parse(
	char const *text,
	boolean down[NUMBER_OF_GAMEPAD_BUTTONS],
	boolean *toggle)
{
	static struct
	{
		char const *name;
		short button;
	} const names[] =
	{
		{ "a", _gamepad_analog_button_a }, { "b", _gamepad_analog_button_b }, { "x", _gamepad_analog_button_x },
		{ "y", _gamepad_analog_button_y }, { "black", _gamepad_analog_button_black },
		{ "white", _gamepad_analog_button_white }, { "lt", _gamepad_analog_button_left_trigger },
		{ "rt", _gamepad_analog_button_right_trigger }, { "up", _gamepad_binary_button_dpad_up },
		{ "down", _gamepad_binary_button_dpad_down }, { "left", _gamepad_binary_button_dpad_left },
		{ "right", _gamepad_binary_button_dpad_right }, { "back", _gamepad_binary_button_back },
	};
	char copy[64];
	char *part;
	char *saved = NULL;

	csmemset(down, 0, sizeof(boolean) * NUMBER_OF_GAMEPAD_BUTTONS);
	*toggle = FALSE;
	snprintf(copy, sizeof(copy), "%s", text);
	for (part = strtok_r(copy, "+", &saved); part; part = strtok_r(NULL, "+", &saved))
	{
		short index;
		boolean found = FALSE;

		if (!strcmp(part, "combo"))
		{
			*toggle = TRUE;
			continue;
		}
		for (index = 0; index < (short)NUMBEROF(names); index++)
		{
			if (!strcmp(part, names[index].name))
			{
				down[names[index].button] = TRUE;
				found = TRUE;
			}
		}
		if (!found)
			return FALSE;
	}
	return TRUE;
}

/* ---------- public code */

boolean command_active(
	void)
{
	return command_globals.active;
}

void command_toggle_request(
	void)
{
	__atomic_store_n(&command_globals.toggle_requested, 1, __ATOMIC_RELEASE);
	platform_log("command: %s asked from the Forge menu", command_globals.active ? "off" : "on");
}

boolean command_command(
	char const *arguments)
{
	char word[32];
	char const *text = arguments;

	if (!command_word(&text, word, sizeof(word)))
	{
		if (command_globals.active)
			command_end();
		else
			command_begin();
		return TRUE;
	}
	while (*text == ' ')
		text++;
	if (!strcmp(word, "on"))
		return command_begin();
	if (!strcmp(word, "off"))
	{
		command_end();
		return TRUE;
	}
	if (!strcmp(word, "where"))
	{
		command_where();
		return TRUE;
	}
	if (!command_globals.active)
	{
		platform_log("command: %s: not in command mode (command on)", word);
		return FALSE;
	}
	if (!strcmp(word, "spawn"))
	{
		char side_word[16];
		char count_word[8];
		char name[96];
		real_point3d at;
		short side;
		char const *rest;

		if (!command_word(&text, side_word, sizeof(side_word)) || !command_word(&text, count_word, sizeof(count_word)))
			return FALSE;
		side = !strcmp(side_word, "covenant") ? _command_side_covenant : _command_side_unsc;
		while (*text == ' ')
			text++;
		/* (the name, then "at x y z" if given) */
		snprintf(name, sizeof(name), "%s", text);
		rest = strstr(text, " at ");
		if (rest)
		{
			name[rest - text] = 0;
			if (!command_point_parse(rest + 4, &at))
				return FALSE;
		}
		else if (command_globals.cursor_valid)
			at = command_globals.cursor;
		else
			at = command_globals.focus;
		return command_squad_spawn(side, (short)atoi(count_word), name, &at) != NULL;
	}
	if (!strcmp(word, "select"))
	{
		short squad_index;
		short number = (short)atoi(text);

		for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
		{
			if (command_globals.squads[squad_index].used && command_globals.squads[squad_index].number == number)
			{
				command_globals.selected = squad_index;
				platform_log("command: squad %d chosen", number);
				return TRUE;
			}
		}
		platform_log("command: select: no squad %d", number);
		return FALSE;
	}
	if (!strcmp(word, "move"))
	{
		struct command_squad *squad = command_squad_selected();
		real_point3d point;
		real_point3d ground;
		long surface_index = NONE;

		if (!squad)
			return FALSE;
		if (!*text)
		{
			command_order_at_cursor();
			return TRUE;
		}
		if (!command_point_parse(text, &point))
			return FALSE;
		ground = point;
		command_ground(&point, &ground, &surface_index);
		command_squad_order(squad, _command_order_move, &ground, surface_index, NONE);
		return TRUE;
	}
	if (!strcmp(word, "attack"))
	{
		struct command_squad *squad = command_squad_selected();
		short squad_index;
		short number = (short)atoi(text);

		/* ("attack <n>": squad n's first living unit, as the cursor on it) */
		if (squad && number > 0)
		{
			for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
			{
				struct command_squad *target = &command_globals.squads[squad_index];
				long leader = target->used && target->number == number ? command_squad_leader(target) : NONE;
				real_point3d at;

				if (leader != NONE && target->side != squad->side)
				{
					object_get_origin(leader, &at);
					command_squad_order(squad, _command_order_attack, &at, NONE, leader);
					return TRUE;
				}
			}
			platform_log("command: attack: no enemy squad %d", number);
			return FALSE;
		}
		command_order_at_cursor();
		return TRUE;
	}
	if (!strcmp(word, "hold"))
	{
		command_hold_here();
		return TRUE;
	}
	if (!strcmp(word, "possess"))
	{
		if (*text)
		{
			short squad_index;
			short number = (short)atoi(text);

			for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
			{
				if (command_globals.squads[squad_index].used && command_globals.squads[squad_index].number == number)
					command_globals.selected = squad_index;
			}
		}
		command_drop_in();
		return command_globals.possessed_unit_index != NONE;
	}
	if (!strcmp(word, "leave"))
	{
		command_leave("asked");
		return TRUE;
	}
	if (!strcmp(word, "camera"))
	{
		float x, y, yaw, distance, pitch = COMMAND_PITCH_DEFAULT * 180.f / _pi;
		real_point3d ground;
		real_point3d point;

		if (sscanf(text, "%f %f %f %f %f", &x, &y, &yaw, &distance, &pitch) < 4)
			return FALSE;
		point.x = x;
		point.y = y;
		point.z = command_globals.focus.z;
		command_globals.focus = point;
		if (command_ground(&point, &ground, NULL))
			command_globals.focus.z = ground.z;
		command_globals.yaw = yaw * _pi / 180.f;
		command_globals.distance = PIN(distance, COMMAND_DISTANCE_MINIMUM, COMMAND_DISTANCE_MAXIMUM);
		command_globals.pitch = PIN(pitch * _pi / 180.f, COMMAND_PITCH_MINIMUM, COMMAND_PITCH_MAXIMUM);
		command_globals.camera_jump = TRUE;
		platform_log("command: camera over %.2f %.2f %.2f, yaw %.0f, distance %.1f, pitch %.0f", command_globals.focus.x,
			command_globals.focus.y, command_globals.focus.z, yaw, command_globals.distance,
			command_globals.pitch * 180.f / _pi);
		return TRUE;
	}
	if (!strcmp(word, "press"))
	{
		char buttons[64];
		int frames = 2;

		if (!command_word(&text, buttons, sizeof(buttons)))
			return FALSE;
		if (*text)
			frames = atoi(text);
		if (!command_buttons_parse(buttons, command_globals.test_down, &command_globals.test_toggle))
			return FALSE;
		command_globals.test_buttons_frames = (short)PIN(frames, 1, 600);
		platform_log("command: press %s for %d frames", buttons, command_globals.test_buttons_frames);
		return TRUE;
	}
	if (!strcmp(word, "stick"))
	{
		float lx, ly, rx, ry;
		int frames = 2;

		if (sscanf(text, "%f %f %f %f %d", &lx, &ly, &rx, &ry, &frames) < 4)
			return FALSE;
		command_globals.test_sticks[_gamepad_stick_left][0] = lx;
		command_globals.test_sticks[_gamepad_stick_left][1] = ly;
		command_globals.test_sticks[_gamepad_stick_right][0] = rx;
		command_globals.test_sticks[_gamepad_stick_right][1] = ry;
		command_globals.test_sticks_frames = (short)PIN(frames, 1, 600);
		platform_log("command: sticks %.2f %.2f %.2f %.2f for %d frames", lx, ly, rx, ry, command_globals.test_sticks_frames);
		return TRUE;
	}
	platform_log("command: %s: not a command mode command", word);
	return FALSE;
}

boolean command_camera_input(
	short local_player_index,
	real seconds,
	struct forge_camera_input *input)
{
	struct command_pad pad;
	real speed;
	real pan_i;
	real pan_j;
	real_vector3d forward;
	real_point3d position;
	real_point3d ground;
	real dx, dy;
	real yaw_cos, yaw_sin;

	if (!command_globals.active || local_player_index != command_globals.local_player_index ||
		command_globals.possessed_unit_index != NONE || !command_globals.camera_placed)
	{
		return FALSE;
	}
	csmemset(input, 0, sizeof(*input));
	command_pad_get(&pad);
	/* (the sticks: the focus along the ground, the camera about it) */
	speed = command_globals.distance * COMMAND_PAN_RATE * seconds;
	if (pad.down[_gamepad_analog_button_left_trigger] || (pad.keys & COMMAND_KEY_SHIFT))
		speed *= COMMAND_PAN_FAST;
	pan_i = pad.sticks[_gamepad_stick_left][1] * speed;
	pan_j = -pad.sticks[_gamepad_stick_left][0] * speed;
	yaw_cos = (real)cos(command_globals.yaw);
	yaw_sin = (real)sin(command_globals.yaw);
	command_globals.focus.x += yaw_cos * pan_i - yaw_sin * pan_j;
	command_globals.focus.y += yaw_sin * pan_i + yaw_cos * pan_j;
	command_globals.yaw += -pad.sticks[_gamepad_stick_right][0] * COMMAND_TURN_RATE * seconds + pad.look_yaw;
	command_globals.pitch = PIN(command_globals.pitch + pad.look_pitch, COMMAND_PITCH_MINIMUM, COMMAND_PITCH_MAXIMUM);
	command_globals.distance *= 1.f - pad.sticks[_gamepad_stick_right][1] * COMMAND_ZOOM_RATE * seconds;
	if (pad.keys & COMMAND_KEY_WHEEL)
		command_globals.distance *= 1.f - pad.wheel * COMMAND_WHEEL_ZOOM;
	command_globals.distance = PIN(command_globals.distance, COMMAND_DISTANCE_MINIMUM, COMMAND_DISTANCE_MAXIMUM);
	/* (the focus on the ground under it, eased: a hill does not jolt the
	camera) */
	if (command_ground(&command_globals.focus, &ground, NULL))
	{
		real ease = command_globals.camera_jump ? 1.f : PIN(seconds * 6.f, 0.f, 1.f);

		command_globals.focus.z += (ground.z - command_globals.focus.z) * ease;
	}
	/* (the flying camera given what takes it from where it was put last to
	the pose wanted: its yaw and pitch added, its move along its new yaw) */
	yaw_cos = (real)cos(command_globals.yaw);
	yaw_sin = (real)sin(command_globals.yaw);
	forward.i = (real)(cos(command_globals.pitch) * yaw_cos);
	forward.j = (real)(cos(command_globals.pitch) * yaw_sin);
	forward.k = (real)sin(command_globals.pitch);
	position.x = command_globals.focus.x - forward.i * command_globals.distance;
	position.y = command_globals.focus.y - forward.j * command_globals.distance;
	position.z = command_globals.focus.z - forward.k * command_globals.distance;
	if (command_globals.camera_jump)
	{
		command_globals.camera_jump = FALSE;
		command_camera_place();
		return TRUE;
	}
	input->facing_delta.yaw = command_globals.yaw - command_globals.camera_yaw;
	input->facing_delta.pitch = command_globals.pitch - command_globals.camera_pitch;
	dx = position.x - command_globals.camera_position.x;
	dy = position.y - command_globals.camera_position.y;
	input->translation.i = yaw_cos * dx + yaw_sin * dy;
	input->translation.j = -yaw_sin * dx + yaw_cos * dy;
	input->translation.k = position.z - command_globals.camera_position.z;
	command_globals.camera_position = position;
	command_globals.camera_yaw = command_globals.yaw;
	command_globals.camera_pitch = command_globals.pitch;

	return TRUE;
}

void command_update(
	void)
{
	struct command_pad pad;
	boolean pressed[NUMBER_OF_GAMEPAD_BUTTONS];
	boolean toggle_pressed;
	short button;
	long player_index;

	if (__atomic_exchange_n(&command_globals.toggle_requested, 0, __ATOMIC_ACQ_REL))
	{
		if (command_globals.active)
			command_end();
		else
			command_begin();
	}
	if (!command_globals.active)
		return;
	player_index = command_player_index();
	if (player_index == NONE || game_connection() != _game_connection_local)
	{
		command_globals.active = FALSE;
		command_globals.possessed_unit_index = NONE;
		command_globals.camera_placed = FALSE;
		csmemset(command_globals.squads, 0, sizeof(command_globals.squads));
		platform_log("command: gone (a new map, or no player)");
		return;
	}
	command_pad_get(&pad);
	if (command_globals.test_buttons_frames > 0)
		command_globals.test_buttons_frames--;
	if (command_globals.test_sticks_frames > 0)
		command_globals.test_sticks_frames--;
	for (button = 0; button < NUMBER_OF_GAMEPAD_BUTTONS; button++)
	{
		pressed[button] = pad.down[button] && !command_globals.was_down[button];
		command_globals.was_down[button] = pad.down[button];
	}
	toggle_pressed = pad.toggle && !command_globals.toggle_was_down;
	command_globals.toggle_was_down = pad.toggle;

	/* (in a unit: the combo leaves it; its death leaves it too) */
	if (command_globals.possessed_unit_index != NONE)
	{
		/* (his own unit dead: back above the map; the game respawns him, the
		new unit hidden as the last was - below) */
		if (command_globals.possessed_unit_index == command_globals.commander_unit_index &&
			!command_living_unit(command_globals.possessed_unit_index))
		{
			command_globals.possessed_unit_index = NONE;
			command_globals.possessed_squad = NONE;
			platform_log("command: leave (his own unit died): above the map until he respawns");
			command_view_begin();
		}
		else if (!command_living_unit(command_globals.possessed_unit_index))
			command_leave("the unit died");
		else if (player_get(player_index)->unit_index != command_globals.possessed_unit_index)
			command_leave("the player has another unit");
		else if (toggle_pressed)
			command_leave("the combo");
		command_squads_update();
		return;
	}
	/* (the player respawned: the new unit hidden as the last was) */
	if (player_get(player_index)->unit_index != command_globals.commander_unit_index &&
		command_living_unit(player_get(player_index)->unit_index))
	{
		struct unit_datum *unit = command_living_unit(player_get(player_index)->unit_index);

		command_globals.commander_unit_index = player_get(player_index)->unit_index;
		command_globals.commander_could_take_damage = !TEST_FLAG(unit->object.damage_flags, _object_cannot_take_damage_bit);
		SET_FLAG(unit->object.damage_flags, _object_cannot_take_damage_bit, TRUE);
		command_unit_set_visible(command_globals.commander_unit_index, FALSE);
	}
	if (!command_globals.camera_placed)
		command_view_begin();
	command_cursor_update();
	if (pressed[_gamepad_analog_button_a])
		command_select_at_cursor();
	if (pressed[_gamepad_binary_button_dpad_right])
		command_select_step(1);
	if (pressed[_gamepad_binary_button_dpad_left])
		command_select_step(-1);
	if (pressed[_gamepad_analog_button_right_trigger])
		command_order_at_cursor();
	if (pressed[_gamepad_analog_button_x])
		command_hold_here();
	/* (the combo, as Forge's flip: into the squad chosen's unit, else his
	own; Y too, but not both at once - the keyboard's Tab is both) */
	if (toggle_pressed)
	{
		if (command_squad_selected() && command_squad_living(command_squad_selected()))
			command_drop_in();
		else
			command_possess_own();
	}
	else if (pressed[_gamepad_analog_button_y])
		command_drop_in();
	command_squads_update();
}

/* how near an attacker closes before it fights as it will: its variant's
combat range's upper bound, held within reason */
static real command_attack_range(
	struct actor_datum const *actor)
{
	real range = 12.f;

	if (actor->meta.variant_definition_index != NONE)
	{
		struct actor_variant_definition const *variant = actor_variant_definition_get(actor->meta.variant_definition_index);

		if (variant->ranged_combat.combat_range_upper_bound > 0.f)
			range = variant->ranged_combat.combat_range_upper_bound;
	}
	return PIN(range, 5.f, 25.f) * 0.8f;
}

void command_actor_orders(
	long actor_index)
{
	struct actor_datum *actor;
	struct command_squad *squad;
	struct unit_datum *unit;
	short member = NONE;
	real_point3d origin;
	real_point3d place;
	real distance;
	boolean moving = FALSE;
	boolean found;

	if (!command_globals.active)
		return;
	actor = actor_get(actor_index);
	unit = command_living_unit(actor->meta.unit_index);
	if (!unit || unit->unit.player_index != NONE)
		return;
	squad = command_squad_of_unit(actor->meta.unit_index, &member);
	if (!squad || squad->order == _command_order_none)
		return;
	object_get_origin(actor->meta.unit_index, &origin);
	place = squad->places[member];
	distance = command_distance2d(&origin, &place);
	switch (squad->order)
	{
	case _command_order_move:
		/* (a move is a move: on its way under fire too, shooting as it goes) */
		moving = distance > COMMAND_ARRIVED * 0.5f;
		break;
	case _command_order_attack:
		/* (on at the target until within its weapon's combat range - the
		variant's own, as its fighting keeps -, then the actor's own fight:
		magically seeing the target from afar it stood guarding, out of
		range) */
		moving = distance > command_attack_range(actor);
		break;
	case _command_order_hold:
		moving = distance > COMMAND_HOLD_LEASH;
		break;
	}
	if (!moving)
		return;
	found = actor_move_to_point(actor_index, &place, squad->place_surfaces[member], NONE);
	/* (an actor asleep stands still - actor_move_update stops a move in the
	asleep stance - and one alert walks its relaxed walk (a marine 0.35 wu a
	second): on an order it goes in its combat stance, as it runs to a
	firing position in a fight) */
	if (actor->orders.move.override_movement_type == NONE && actor->state.mode != COMMAND_ACTOR_MODE_COMBAT)
		actor->orders.move.override_movement_type = _actor_movement_type_combat;
	/* (once an order: a member with no path to its place said) */
	if (!found && squad->no_path_logged_time != squad->order_time)
	{
		squad->no_path_logged_time = squad->order_time;
		platform_log("command: squad %d: unit %d finds no path to %.2f %.2f %.2f", squad->number, member + 1,
			place.x, place.y, place.z);
	}
}

/* the HUD's controls, as the player's buttons are named: the Vita's; on the
desktop by the button icons shown (display.button_icons, HALO_BUTTON_ICONS:
an Xbox pad's, a PlayStation's, the keyboard's), as the menus name them */
static char const *command_controls_hint(
	void)
{
#ifdef HALO_VITA
	return T("Select + D-pad up: drop in   Cross: squad   R: move / attack   Square: hold");
#elif defined(COMMAND_BUTTON_ICONS)
	switch (halo_button_icons_shown())
	{
	case _halo_button_icons_playstation:
		return T("Share + R3: drop in   Cross: squad   R2: move / attack   Square: hold");
	case _halo_button_icons_keyboard:
		return T("Tab: drop in   Space: squad   Left button: move / attack   E: hold");
	default:
		return T("Back + right stick click: drop in   A: squad   RT: move / attack   X: hold");
	}
#else
	return T("Back + right stick click: drop in   A: squad   RT: move / attack   X: hold");
#endif
}

char const *command_controls_text(
	void)
{
#ifdef HALO_VITA
	return T("Drop into the squad's unit (none chosen: your\nown), and back: Select + D-pad up.\n"
		"Move the view: left stick. Faster: hold L.\nTurn: right stick across. Zoom: up and down.\n"
		"Squad nearest the cursor: Cross.\nNext, last squad: D-pad right, left.\n"
		"Move there, or attack the enemy there: R.\nHold where it stands: Square.");
#elif defined(COMMAND_BUTTON_ICONS)
	switch (halo_button_icons_shown())
	{
	case _halo_button_icons_playstation:
		return T("Drop into the squad's unit (none chosen: your\nown), and back: Share + R3.\n"
			"Move the view: left stick. Faster: hold L2.\nTurn: right stick across. Zoom: up and down.\n"
			"Squad nearest the cursor: Cross.\nNext, last squad: D-pad right, left.\n"
			"Move there, or attack the enemy there: R2.\nHold where it stands: Square.");
	case _halo_button_icons_keyboard:
		return T("Drop into the squad's unit (none chosen: your\nown), and back: Tab.\n"
			"Move the view: W A S D. Faster: Shift.\nTurn: mouse across. Zoom: wheel. Tilt: mouse.\n"
			"Squad nearest the cursor: Space.\nNext, last squad: right, left arrow.\n"
			"Move there, or attack the enemy there: left button.\nHold where it stands: E.");
	default:
		break;
	}
#endif
	return T("Drop into the squad's unit (none chosen: your\nown), and back: Back + right stick click.\n"
		"Move the view: left stick. Faster: hold LT.\nTurn: right stick across. Zoom: up and down.\n"
		"Squad nearest the cursor: A.\nNext, last squad: D-pad right, left.\n"
		"Move there, or attack the enemy there: RT.\nHold where it stands: X.");
}

static char const *command_leave_hint(
	void)
{
#ifdef HALO_VITA
	return T("Select + D-pad up: back to command");
#elif defined(COMMAND_BUTTON_ICONS)
	switch (halo_button_icons_shown())
	{
	case _halo_button_icons_playstation:
		return T("Share + R3: back to command");
	case _halo_button_icons_keyboard:
		return T("Tab: back to command");
	default:
		return T("Back + right stick click: back to command");
	}
#else
	return T("Back + right stick click: back to command");
#endif
}

static void command_draw_line(
	long font_index,
	rectangle2d const *bounds,
	short justification,
	real red,
	real green,
	real blue,
	char const *line)
{
	real_argb_color color;
	unsigned short text[COMMAND_LINE_SIZE];

	color.alpha = 1.f;
	color.red = red;
	color.green = green;
	color.blue = blue;
	draw_string_set_draw_mode(font_index, NONE, justification, 0, &color);
	halo_menus_utf16(line, text, NUMBEROF(text));
	rasterizer_draw_unicode_string(bounds, NULL, NULL, 0, (wchar_t const *)text);
}

void command_draw(
	short local_player_index)
{
	long font_index;
	short height;
	rectangle2d window;
	rectangle2d bounds;
	short squad_index;
	char line[COMMAND_LINE_SIZE];
	struct command_squad *selected;

	/* (none under a menu that pauses the game: Forge's menu, the pause
	screen) */
	if (!command_globals.active || local_player_index != command_globals.local_player_index || game_time_get_paused())
		return;
	font_index = hud_get_font_index();
	if (font_index == NONE)
		return;
	{
		struct font_header *font = font_definition_get(font_index);

		height = (short)(font->ascending_height + font->descending_height);
	}
	window = render.camera.window_bounds;
	bounds = window;
	bounds.x0 = (short)(window.x0 + 24);
	bounds.y0 = (short)(window.y0 + 20);
	bounds.y1 = (short)(bounds.y0 + height);
	selected = command_squad_selected();
	/* (in a unit: the game's own HUD in the corners - the weapon, the
	shield, the motion tracker -; the way back at the top's middle, its
	first seconds) */
	if (command_globals.possessed_unit_index != NONE)
	{
		if (system_milliseconds() < command_globals.possessed_hint_until)
		{
			bounds = window;
			bounds.y0 = (short)(window.y0 + 20);
			bounds.y1 = (short)(bounds.y0 + height);
			command_draw_line(font_index, &bounds, 2, 0.62f, 0.71f, 0.80f, command_leave_hint());
		}
		return;
	}
	command_draw_line(font_index, &bounds, 0, 0.93f, 0.95f, 0.97f, T(COMMAND_MODE_NAME));
	/* the squads, one line each */
	for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
	{
		struct command_squad *squad = &command_globals.squads[squad_index];

		if (!squad->used || squad->side != _command_side_unsc)
			continue;
		snprintf(line, sizeof(line), T("Squad %d: %d alive, %s"), squad->number, command_squad_living(squad),
			T(command_order_names[squad->order]));
		bounds.y0 = bounds.y1;
		bounds.y1 = (short)(bounds.y0 + height);
		if (squad == selected)
			command_draw_line(font_index, &bounds, 0, 0.95f, 0.62f, 0.30f, line);
		else
			command_draw_line(font_index, &bounds, 0, 0.62f, 0.71f, 0.80f, line);
	}
	/* the notice */
	if (command_globals.notice[0] && system_milliseconds() < command_globals.notice_until)
	{
		bounds.y0 = (short)(window.y0 + (window.y1 - window.y0) * 62 / 100);
		bounds.y1 = (short)(bounds.y0 + height);
		command_draw_line(font_index, &bounds, 0, 0.62f, 0.82f, 1.f, command_globals.notice);
	}
	/* each squad's number over its first unit, the chosen one's orange, the
	enemy's red */
	for (squad_index = 0; squad_index < COMMAND_MAXIMUM_SQUADS; squad_index++)
	{
		struct command_squad *squad = &command_globals.squads[squad_index];
		long leader = squad->used ? command_squad_leader(squad) : NONE;
		real_point3d position;
		real_point2d screen;
		real_vector3d to;

		if (leader == NONE)
			continue;
		object_get_origin(leader, &position);
		position.z += 1.4f;
		to.i = position.x - render.camera.position.x;
		to.j = position.y - render.camera.position.y;
		to.k = position.z - render.camera.position.z;
		if (dot_product3d(&to, &render.camera.forward) <= 0.1f)
			continue;
		if (render_camera_world_to_screen(&render.camera, &render.frustum, &position, &screen))
		{
			short x = (short)(screen.x - render.camera.viewport_bounds.x0);
			short y = (short)(screen.y - render.camera.viewport_bounds.y0);

			snprintf(line, sizeof(line), "%d", squad->number);
			bounds.x0 = (short)(x - 40);
			bounds.x1 = (short)(x + 40);
			bounds.y0 = (short)(y - height);
			bounds.y1 = y;
			if (squad->side != _command_side_unsc)
				command_draw_line(font_index, &bounds, 2, 0.95f, 0.35f, 0.30f, line);
			else if (squad == selected)
				command_draw_line(font_index, &bounds, 2, 0.95f, 0.62f, 0.30f, line);
			else
				command_draw_line(font_index, &bounds, 2, 0.47f, 0.84f, 1.f, line);
		}
	}
	/* the order's point of the squad chosen */
	if (selected && selected->order != _command_order_none)
	{
		real_point3d position = selected->point;
		real_point2d screen;
		real_vector3d to;

		position.z += 0.3f;
		to.i = position.x - render.camera.position.x;
		to.j = position.y - render.camera.position.y;
		to.k = position.z - render.camera.position.z;
		if (dot_product3d(&to, &render.camera.forward) > 0.1f &&
			render_camera_world_to_screen(&render.camera, &render.frustum, &position, &screen))
		{
			short x = (short)(screen.x - render.camera.viewport_bounds.x0);
			short y = (short)(screen.y - render.camera.viewport_bounds.y0);

			bounds.x0 = (short)(x - 40);
			bounds.x1 = (short)(x + 40);
			bounds.y0 = (short)(y - height / 2);
			bounds.y1 = (short)(bounds.y0 + height);
			command_draw_line(font_index, &bounds, 2, 0.95f, 0.62f, 0.30f, "x");
		}
	}
	/* the cursor */
	bounds = window;
	bounds.y0 = (short)((window.y0 + window.y1) / 2 - height / 2);
	bounds.y1 = (short)(bounds.y0 + height);
	command_draw_line(font_index, &bounds, 2, 0.85f, 0.9f, 0.95f, "( + )");
	/* the controls, at the foot */
	bounds = window;
	bounds.x0 = (short)(window.x0 + 24);
	bounds.y1 = (short)(window.y1 - 16);
	bounds.y0 = (short)(bounds.y1 - height);
	command_draw_line(font_index, &bounds, 0, 0.62f, 0.71f, 0.80f, command_controls_hint());
}
