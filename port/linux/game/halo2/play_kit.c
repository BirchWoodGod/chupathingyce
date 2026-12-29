/*
PLAY_KIT.C

(port, test builds only: nothing of it in a release build or on the Vita)
the play-test kit, for the automated play test and for a person testing
with scripts. Off unless debug.play_kit is set. It gives a test:

- a state line a second (and when asked), one JSON object a line, in the
  file debug.play_kit_state names ("log": the log): the tick, the level,
  the player's place and facing, health and shield, each weapon with its
  loaded and reserve rounds, grenades by kind, the vehicle and seat, the
  equipment held, the enemies and allies near (kind, distance, bearing,
  seen or not), who hurt him last, the objective text, the HUD widgets drawn
  last frame by name, the menu screen up with its rows and the focused
  one, the cinematic playing, the game type, the scores and the time left;

- commands, one a line, from the file debug.play_kit_commands names (lines
  added to it while the game runs are read as they come) and from the test
  commands as "@kit <command>". A command that takes time holds the ones
  after it until it ends; each ends with a log line "play kit: <command>:
  ok|FAILED (why)" and the same as a state-file line:

    state                         a state line now
    log TEXT                      a marker in the log and the state file
    wait SECONDS                  nothing for that long
    wait loaded|spawned|menu|cinematic_end|ingame [TIMEOUT]
    goto X Y Z | enemy | objective | vehicle[:NAME] | weapon[:NAME] |
         object:NAME [TIMEOUT]    walks there with the pad's left stick along
                                  the level's own path search (the AI's
                                  surfaces, the bots' jumps and drops); ends
                                  "arrived" or "no path (why)" / "stuck"
    fight SECONDS watch           the same counts while someone else plays (a
                                  person, the mission walker): nothing pressed
    fight SECONDS [aimonly] [stand]  faces the nearest enemy he sees at a
                                  person's turn rate and fires, melees one
                                  close, throws a grenade now and then,
                                  changes weapon when empty, walks toward
                                  enemies he does not see; reports shots,
                                  damage dealt and taken, kills, deaths
    stop                          ends the command running
    skip                          the cinematic playing skipped
    deathless on|off              the engine's own switch: no PLAYER dies (the
                                  bots are players: they stop dying too)
    sturdy on|off                 his own health and shield kept full, no
                                  damage taken
    tags TEXT                     the loaded object tags with TEXT in the name
    key NAME [MS]                 a keyboard key held (return escape tab space
                                  up down left right, letters, digits, f1-f12):
                                  the keystrokes the menus and text boxes read
    warp X Y Z | warp by DX DY DZ   put there at once (kill volumes, lifts)
    flip [NAME]                   the nearest such vehicle put on its roof, the
                                  action button held until it is righted
    ?COMMAND                      a question: its "no" is logged "no", not FAILED
    menu list | menu select TEXT | menu back | menu wait TEXT [TIMEOUT]
    pad BUTTONS MS [LX LY RX RY]  buttons by name joined with +: a b x y rt
                                  lt lb rb ls rs back, or none
    look YAW PITCH | look at enemy|objective|X Y Z | turn DEGREES
    look at object NAME [RISE]    faces the middle of the nearest such object
    give NAME                     a weapon added to his own
    vehicle NAME [SEAT]           that vehicle made ahead of him and entered
    enter [NAME] [SEAT] [force]   walks to the nearest such vehicle's seat
                                  and holds the action button there for two
                                  seconds, then taps it for two; says which
                                  took. Only "force" seats him by the kit
    exit                          the action button held three seconds, then
                                  tapped for three, until he is out
    seat enemy NAME [SEAT]        (setup, by force) the nearest enemy put in
                                  such a vehicle, one made ahead if need be
    hijack [NAME] [TIMEOUT]       walks to the nearest vehicle with an enemy
                                  in it and holds the action button at it;
                                  aboard, strikes for three seconds; says
                                  what became of the enemy
    ram enemy|NAME [TIMEOUT]      from a driver's seat straight at an enemy
                                  on foot (ok: killed) or an object (ok: it
                                  moved): the speed at the meeting
    grenade enemy|NAME|X Y Z      one grenade thrown at it
    track start NAME|loose|dead|vehicles [RADIUS]
                                  those objects near him watched from now on
                                  ("dead": each biped that dies there)
    track report [SECONDS]        after that long, a line for each: how far it
                                  went, its top speed, at rest or not, gone,
                                  what is under it
    launcher N [warp|step]        the level's N-th launching volume (man
    teleporter N [warp]           cannon, lift, jump pad) or teleporter walked
                                  into (warp: stood in it at once; step: set
                                  down three units from it on one side after
                                  another and walked in): the flight or where
                                  it sent him
    fall HEIGHT                   put that far up and let go: the landing's
                                  speed and what it cost him
    hurt PART                     (setup) his shield set to a part of full
    observe SECONDS               nothing pressed: his shield and body (lowest,
                                  highest, when the shield began to rise and
                                  was full), objects that appeared near, the
                                  near enemies' health, flights, teleports
    probe [DISTANCE]              what his aim's line meets first
    drive X Y Z | enemy | objective [TIMEOUT]   as goto, from a driver's seat
    deploy [NAME]                 the equipment button (NAME given first)
    spawn NAME [ahead D | X Y Z]  an object made (vehicle, weapon, equipment,
                                  scenery, crate, biped, by a part of its
                                  tag's name)
    shoot NAME|enemy [SECONDS]    faces the nearest object so named and holds
                                  the trigger until it is gone or dead (let go
                                  for two ticks when a weapon that has fired
                                  a round fires none in twelve)
    sound start|stop              the sound device's frames to the WAV file
                                  debug.play_kit_sound names
    shot NAME                     a named screenshot
    tap BUTTONS ON OFF COUNT      the buttons held ON game ticks and let go OFF
                                  ticks, COUNT times, by the game's own ticks
                                  (a hold of N ticks: tap rt N 0 1)
    record on [NAME] | off        a line a game tick (lines "rec") of the held
                                  weapon - rounds loaded and held, heat, age,
                                  its triggers' state, rate and error -, the
                                  aiming vector, each round that left it this
                                  tick (its tag, speed in wu/s, its angle off
                                  the aim) and the shield and body points of
                                  the target: the nearest other biped, or the
                                  nearest object so named. Ends at once; "off"
                                  stops the lines
    data [NAME]                   the held weapon's numbers as the level's tags
                                  hold them: rounds and projectiles a shot, the
                                  projectile's damage bounds, and what the
                                  shield and body of the nearest other biped
                                  (or the nearest object NAME) make of it
    goto made                     walks to the first object the last deploy or observe
                                  saw appear (the equipment he put down)
    observe SECONDS NAME          also the shield and body of the nearest
                                  object NAME, and how far it stands
    remove last                   the object the last spawn made taken away; the
                                  name "last" stands for it wherever a command
                                  takes an object's NAME (look at object, data,
                                  record on, observe, shoot, grenade, ram)
    quit                          the game left (the kit's files closed first)
    @...                          a test command passed on (@equip, @props, @aim)

- sound: debug.play_kit_sound names a WAV file (32-bit float) that takes
  every frame given to the sound device from the start, its header made
  good every second so that a run cut short still leaves a file.

Whatever runs, his own body is watched: a line "air" for each flight (a
jump pad, a lift, a man cannon, a fall: from, to, up, down, along, ticks,
the speed down at the end, health before and after), "teleport" when he is
somewhere else in one tick, "water" when he wades in and when he is out.

Nothing here moves, seats, heals or hurts anything for the player except
the commands that say so (give, vehicle, spawn, warp, fall, hurt, seat,
enter ... force, launcher/teleporter ... warp): goto, fight, drive, enter,
exit, hijack, ram, grenade, deploy and shoot press the pad as a person does.
*/

#include "cseries.h"
#include "play_kit.h"

#ifdef HALO_PLAY_KIT

#include "cache/cache_files.h"
#include "game/game.h"
#include "game/game_allegiance.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "game/player_control.h"
#include "scenario/scenario.h"
#include "objects/objects.h"
#include "objects/object_types.h"
#include "objects/object_definitions.h"
#include "physics/collision_model_definitions.h"
#include "units/units.h"
#include "units/unit_definitions.h"
#include "items/weapons.h"
#include "items/weapon_definitions.h"
#include "items/projectile_definitions.h"
#include "game/game_globals.h"
#include "objects/damage_effect_definitions.h"
#include "objects/damage_resistances.h"
#include "items/projectiles.h"
#include "physics/collisions.h"
#include "cutscene/cinematics.h"
#include "interface/ui_widget.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"
#include "ai/path.h"
#include "hs/hs.h"
#include "ai_nav.h"
#include "halo_port_features.h"
#include "../mcc_grenades.h"
#include "h3_campaign.h"
#include "h3_equipment.h"
#include "ragdolls_props.h"
#include "h2_phantoms.h"

#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* (sdl_platform.c: a key going down or up as the keyboard sends it - the keystrokes the console and the text boxes
read; xinput_sdl.c: the same key held with the keyboard's own, which the menus and the controls read) */
void platform_test_key(int scancode, int modifiers, int down);
void test_input_hold_key(int scancode, int down);

/* (the kit's files are the test's own, by their paths on this computer: not the game's Xbox paths) */
#undef fopen

void platform_log(const char *format, ...);
int config_boolean(const char *name);
const char *config_string(const char *name);
void test_input_hold_pad(float lx, float ly, float rx, float ry, int trigger, int reads);
int halo2_mode_game(void);
boolean halo2_mode_active(void);
boolean halo3_mode_active(void);
void player_control_aim_test_command(char const *arguments);
void h2_range_inject(char const *command, long delay);
char const *h3_gametypes_variant_name(struct game_variant const *variant);
char const *h3_cinematic_playing(long *frame, long *frames);
boolean h3_cinematic_skip(void);
char const *h3_objphys_object_name(long object_index);
boolean h3_campaign_text_line(wchar_t const **words);
long h2_script_text_objectives_list(char *out, long out_size);
#if HALO_MPBOTS
long game_engine_port_player_goals(long player_index, real_point3d *positions, long maximum);
#endif
extern char halo_screenshot_name[64];

/* ---------- constants */

enum
{
	KIT_QUEUE = 96,
	KIT_COMMAND = 200,
	KIT_HUD_ELEMENTS = 128,
	KIT_HUD_NAME = 64,
	KIT_WAY = 48,
	KIT_NEAR = 8,
	KIT_TRACKED = 128,
	KIT_PADS = 16,
	KIT_KNOWN = 384,
	KIT_KINDS = 12,

	/* the pad's buttons, as test_input_hold_pad takes them */
	KIT_PAD_RT = 1,
	KIT_PAD_LT = 2,
	KIT_PAD_LS = 4,
	KIT_PAD_A = 8,
	KIT_PAD_B = 16,
	KIT_PAD_RS = 32,
	KIT_PAD_Y = 64,
	KIT_PAD_X = 128,
	KIT_PAD_LB = 256,
	KIT_PAD_RB = 512,
	KIT_PAD_BACK = 1024,

	_kit_none = 0,
	_kit_wait,
	_kit_goto,
	_kit_fight,
	_kit_menu_select,
	_kit_menu_wait,
	_kit_pad,
	_kit_key,
	_kit_flip,
	_kit_give,
	_kit_enter,
	_kit_exit,
	_kit_deploy,
	_kit_shoot,
	_kit_observe,
	_kit_track_report,
	_kit_hijack,
	_kit_ram,
	_kit_grenade,
	_kit_launcher,
	_kit_fall,
	_kit_tap,

	_kit_goal_point = 0,
	_kit_goal_enemy,
	_kit_goal_objective,
	_kit_goal_object,       /* an object by a part of its tag's name: a vehicle, a weapon, anything */

	_kit_wait_time = 0,
	_kit_wait_loaded,
	_kit_wait_spawned,
	_kit_wait_menu,
	_kit_wait_cinematic_end,
	_kit_wait_ingame,
};

#define KIT_TURN_RATE (9.0f * _pi / 180.0f)     /* a tick: a person's turn, about 270 degrees a second */
#define KIT_FIGHT_RANGE 60.0f
#define KIT_ARRIVE 1.2f

/* ---------- state */

/* an object watched ("track") */
struct kit_tracked
{
	long object;
	char name[40];
	boolean corpse, gone;
	real_point3d first, last;
	real path, peak;             /* how far along its way; its top speed, units a second */
	long born_tick, moved_tick, gone_tick;
};

static struct
{
	int read;                    /* the settings read */
	boolean on;
	FILE *state_file;
	boolean state_to_log;
	char commands_path[512];
	long commands_offset;
	unsigned long commands_polled, state_written;
	boolean state_asked, sound_begun;
	long state_tick;

	/* the commands waiting, in order */
	char queue[KIT_QUEUE][KIT_COMMAND];
	short queue_first, queue_count;

	/* the command running */
	short active;
	char active_text[KIT_COMMAND];
	unsigned long started_ms, deadline_ms;
	long started_tick;
	short wait_kind;
	char text[96];               /* a menu row's words, an object's name */

	/* walking */
	short goal_kind;
	real_point3d goal;
	long goal_object;
	boolean driving;
	real_point3d way[KIT_WAY];
	short way_count, way_index;
	long searched_tick;
	boolean off_mesh;            /* (the last search) he or the goal over no surface of the AI's */
	long hop;                    /* the jump, drop or teleporter being taken (NONE) */
	real_point3d headway_point;
	long headway_tick, moved_tick;
	real best_distance;
	short stuck;

	/* fighting */
	boolean aim_only, stand, passive;
	long target;
	long shots, kills, deaths, melees, grenades_thrown, swaps;
	real dealt, taken;
	real target_vitality, own_vitality;
	long target_seen, grenade_tick, swap_tick, melee_tick;
	short loaded_before;
	long trigger_since; /* shoot: the tick the magazine last moved or the trigger was last let go */
	long shots_base, shots_rounds, magazine_shots; /* shoot: the kit's shot count when it began; shots by rounds made, by magazine */
	long kills_before;
	boolean was_dead;

	/* the pad */
	int pad_buttons;
	int key_code;
	boolean question;
	boolean sturdy;
	long given;
	long deploy_made, deploy_used_tick; /* what appeared near him as he used his equipment; the tick it left his hands */
	long last_made; /* the last object "spawn" made: the name "last" finds it, "remove last" takes it away */
	long sturdy_unit;
	float pad_sticks[4];
	long last_tick;

	/* entering a seat */
	short seat;
	boolean force;
	long press_tick;
	char carried_before[48];

	/* what he shoots at */
	real_point3d shoot_from;
	real shoot_vitality;

	/* the player seen last */
	boolean alive_before;
	long vehicle_before;

	/* entering and leaving a seat, boarding */
	boolean forced, tapped, exit_force, hurt;
	real_point3d exit_here;
	real_point3d pads[KIT_PADS];
	short pad_count;
	long hijack_occupant, board_tick;
	short hijack_seat;
	real hijack_vitality, hijack_closest;

	/* ramming */
	boolean ram_enemy, ram_near;
	long ram_contacts, ram_contact_tick;
	real ram_vitality, ram_speed, ram_contact_speed, ram_peak, ram_closest;
	real_point3d ram_here;

	long grenades_before;

	/* the objects watched */
	struct kit_tracked tracked[KIT_TRACKED];
	short tracked_count;
	boolean track_dead;
	long track_dead_tick;
	real track_radius;
	real_point3d track_centre;

	/* his own body watched: flights, teleports, water */
	boolean self_valid, self_seated, air, warped, in_water, air_died;
	real_point3d self_here, air_from, air_peak, teleport_to, water_from;
	real self_vitality, air_vitality, air_fall_speed, air_up, air_down, air_along, air_lost, water_deepest;
	long air_tick, air_events, teleport_events, water_events, water_tick, water_in_tick, self_tick;
	char air_text[320], teleport_text[160];

	/* a launcher or a teleporter gone into, a fall */
	boolean launch_teleporter, launch_warp, launch_found;
	int launch_index;
	long launch_air, launch_teleports;
	real_point3d launch_middle, launch_exit;
	real fall_height, fall_vitality;

	/* enter: when he began to face the seat, and what the game offered as the press began */
	long face_tick;
	short enter_offer, enter_offer_state;
	char enter_entrances[256]; /* where he stood to each seat's entrance as the press began */
	short enter_round; /* which way round the vehicle he goes to a far seat: kept once chosen */

	/* the bodies already lying there when a watch of the dead began: not watched */
	long track_old[KIT_KNOWN];
	short track_old_count;

	/* a blast marked for the watched objects (a grenade's goal, a shot thing's place) */
	boolean track_blast_set;
	real_point3d track_blast;

	/* a launcher walked into: the last steps straight on, the flights elsewhere left out; the pad's own place, and
	whether he is first walked to a place beside it that the AI's surfaces cover */
	long launch_straight_tick, launch_strays;
	real_point3d launch_pad;
	boolean launch_beside;
	/* "step": set down three units from it on one side after another, each time walked at its middle for three seconds */
	boolean launch_step;
	short launch_dir, launch_dirs_tried;
	long launch_step_tick;

	/* observe: another's shield and body watched */
	long observe_other;
	real observe_other_shield[3], observe_other_body[3];
	char observe_other_name[48];

	/* observe */
	real observe_shield_first, observe_shield_low, observe_shield_high, observe_last_shield, observe_body_first, observe_body_low;
	real observe_enemies, observe_enemies_low;
	short observe_enemy_count;
	long observe_rise_tick, observe_full_tick, observe_air, observe_teleports, observe_first;
	char observe_new[240];
	long known[KIT_KNOWN];
	short known_count;

	/* a fight's enemies by kind; a shot target's hurt */
	struct { char name[32]; long aimed, killed; } kinds[KIT_KINDS];
	short kind_count;
	real shoot_dealt, shoot_lowest, shoot_last;
	long shoot_unseen;

	/* the HUD's widgets: last frame's, and the frame being drawn */
	char hud[2][KIT_HUD_ELEMENTS][KIT_HUD_NAME];
	short hud_count[2];
	short hud_now;
} kit;

/* (the walkers' search state is large: kept here) */
static struct path_state kit_path_state;

/* the WAV (the sound device's thread writes it) */
static struct
{
	pthread_mutex_t lock;
	FILE *file;
	volatile int open;
	unsigned long frames, header_frames;
	int channels, rate;
	char path[512];
} kit_sound = { PTHREAD_MUTEX_INITIALIZER, NULL, 0, 0, 0, 0, 0, "" };

/* ---------- private code: small things */

static void kit_settings(void)
{
	char const *path;

	if (kit.read)
		return;
	kit.read = 1;
	kit.on = config_boolean("debug.play_kit") ? TRUE : FALSE;
	if (!kit.on)
		return;
	kit.hop = NONE;
	kit.target = NONE;
	kit.goal_object = NONE;
	kit.vehicle_before = NONE;
	kit.sturdy_unit = NONE;
	kit.last_made = NONE;
	kit.deploy_made = NONE;
	kit.observe_first = NONE;
	kit.observe_other = NONE;
	kit.state_tick = -1;
	path = config_string("debug.play_kit_state");
	if (path && !strcmp(path, "log"))
		kit.state_to_log = TRUE;
	else if (path && path[0])
	{
		kit.state_file = fopen(path, "a");
		if (!kit.state_file)
			platform_log("play kit: the state file %s cannot be written", path);
	}
	path = config_string("debug.play_kit_commands");
	if (path && path[0])
		snprintf(kit.commands_path, sizeof(kit.commands_path), "%s", path);
	path = config_string("debug.play_kit_sound");
	if (path && path[0])
		snprintf(kit_sound.path, sizeof(kit_sound.path), "%s", path);
	platform_log("play kit: on (state %s, commands %s, sound %s)", kit.state_to_log ? "to the log" : kit.state_file ? "to its file" : "none",
		kit.commands_path[0] ? kit.commands_path : "none", kit_sound.path[0] ? kit_sound.path : "none");
}

/* a string as a JSON one */
static void kit_json_string(char *out, size_t size, char const *in)
{
	size_t at = 0;

	if (size < 3)
		return;
	out[at++] = '"';
	for (; in && *in && at + 8 < size; in++)
	{
		unsigned char c = (unsigned char)*in;

		if (c == '"' || c == '\\')
			out[at++] = '\\', out[at++] = (char)c;
		else if (c < 0x20)
			at += (size_t)snprintf(out + at, size - at, "\\u%04x", c);
		else
			out[at++] = (char)c;
	}
	out[at++] = '"';
	out[at] = 0;
}

/* a line of the state file (or the log) */
static void kit_emit(char const *line)
{
	if (kit.state_file)
	{
		fputs(line, kit.state_file);
		fputc('\n', kit.state_file);
		fflush(kit.state_file);
	}
	else if (kit.state_to_log)
		platform_log("play kit state: %s", line);
}

/* a tag's last name: "objects\weapons\rifle\battle_rifle\battle_rifle" battle_rifle */
static char const *kit_short_name(long definition_index)
{
	char const *name = definition_index != NONE ? tag_get_name(definition_index) : NULL;
	char const *slash = name ? strrchr(name, '\\') : NULL;

	return slash ? slash + 1 : name ? name : "";
}

static boolean kit_in_level(void)
{
	return game_in_progress() && !main_menu_is_active();
}

static long kit_unit(struct player_datum **player_out)
{
	long player_index = local_player_get_player_index(0);
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;

	if (player_out)
		*player_out = player;
	if (!kit_in_level() || !player || player->unit_index == NONE || !unit_try_and_get(player->unit_index))
		return NONE;
	return player->unit_index;
}

static boolean kit_dead(long object_index)
{
	struct object_datum *object = object_index != NONE ? object_try_and_get(object_index) : NULL;

	return !object || TEST_FLAG(object->object.damage_flags, _object_dead_bit);
}

static real kit_vitality(long object_index)
{
	struct object_datum *object = object_index != NONE ? object_try_and_get(object_index) : NULL;

	if (!object)
		return 0.0f;
	return MAX(object->object.body_vitality, 0.0f) * object->object.maximum_body_vitality +
		MAX(object->object.shield_vitality, 0.0f) * object->object.maximum_shield_vitality;
}

static real kit_distance2d(real_point3d const *a, real_point3d const *b)
{
	return (real)sqrt((a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y));
}

/* the action button: Halo 3's layout has it on the right bumper, Halo 2's on X */
static int kit_action_button(void)
{
	return halo3_mode_active() ? KIT_PAD_RB : KIT_PAD_X;
}

/* whether he sees a point from his eye: nothing of the level or a solid object between (the target's own, or what
it rides, is not in the way) */
static boolean kit_sees(long unit, real_point3d const *eye, real_point3d const *point, long target)
{
	struct object_datum *own = object_get(unit);
	struct object_datum *other = target != NONE ? object_try_and_get(target) : NULL;
	struct collision_result collision;
	real_vector3d to;

	to.i = point->x - eye->x, to.j = point->y - eye->y, to.k = point->z - eye->z;
	if (!collision_test_vector(_collision_test_for_line_of_sight_flags, eye, &to,
		own->object.parent_object_index != NONE ? own->object.parent_object_index : unit, &collision))
		return TRUE;
	return collision.type == _collision_result_object && other &&
		(collision.object_index == target || collision.object_index == other->object.parent_object_index);
}

/* whether a unit is his enemy: in a multiplayer game another player's (of another team when the game has teams), in
a mission a unit of a team at war with his (the player's and the humans' own teams never: until a script sets the
allegiances they count as enemies) */
static boolean kit_enemy(long unit, long other_index, boolean *ally)
{
	struct object_datum *own = object_get(unit);
	struct object_datum *other = object_try_and_get(other_index);

	if (ally)
		*ally = FALSE;
	if (!other || other_index == unit || TEST_FLAG(other->object.damage_flags, _object_dead_bit))
		return FALSE;
	if (game_engine_running())
	{
		struct data_iterator iterator;
		struct player_datum *player, *me = NULL, *owner = NULL;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			if (player->unit_index == unit)
				me = player;
			if (player->unit_index == other_index)
				owner = player;
		}
		if (!me || !owner)
			return FALSE;
		if (game_engine_has_teams() && owner->team_index == me->team_index)
		{
			if (ally)
				*ally = TRUE;
			return FALSE;
		}
		return TRUE;
	}
	/* (teams 0 and 1 here are the player's and the humans') */
	if (other->object.owner_team_index == 0 || other->object.owner_team_index == 1 ||
		!game_team_is_enemy(own->object.owner_team_index, other->object.owner_team_index))
	{
		if (ally)
			*ally = TRUE;
		return FALSE;
	}
	return TRUE;
}

/* the nearest living enemy within a range, seen (or any): NONE */
static boolean kit_enemy_on_foot; /* (set around a call: enemies in seats left out) */

static long kit_nearest_enemy(long unit, boolean seen_only, real range, real_point3d *at)
{
	struct object_iterator iterator;
	struct object_datum *object;
	real_point3d eye;
	long best = NONE;
	real best_d = range * range;

	unit_get_head_position(unit, &eye);
	object_iterator_new(&iterator, _object_mask_biped, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		real_point3d center = object->object.bounding_sphere_center;
		real d;

		if (!kit_enemy(unit, iterator.index, NULL) || (kit_enemy_on_foot && object->object.parent_object_index != NONE))
			continue;
		d = distance_squared3d(&center, &eye);
		if (d >= best_d || (seen_only && !kit_sees(unit, &eye, &center, iterator.index)))
			continue;
		best = iterator.index, best_d = d;
		if (at)
			*at = center;
	}
	return best;
}

/* the nearest object whose tag's name has the text in it (vehicles first when a seat is wanted): NONE */
/* (an object by a part of its tag's name; a Halo 3 level's crates - fusion coils, pallets - by their own tags' names,
which the scenery standing in for them does not carry) */
static boolean kit_object_named(long object_index, struct object_datum *object, char const *name)
{
	char const *crate = halo3_mode_active() ? h3_objphys_object_name(object_index) : NULL;

	return strstr(tag_get_name(object->definition_index), name) != NULL || (crate && strstr(crate, name) != NULL);
}

static long kit_nearest_object(long unit, char const *name, unsigned long mask, real_point3d *at)
{
	struct object_iterator iterator;
	struct object_datum *object;
	real_point3d here;
	long best = NONE;
	real best_d = 1.0e12f;

	/* ("last": the object the last spawn made, while it is there and alive) */
	if (!strcmp(name, "last"))
	{
		object = kit.last_made != NONE ? object_try_and_get(kit.last_made) : NULL;
		if (!object || TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			return NONE;
		if (at)
			object_get_origin(kit.last_made, at);
		return kit.last_made;
	}
	object_get_origin(unit, &here);
	object_iterator_new(&iterator, mask, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		real_point3d origin;
		real d;

		if (iterator.index == unit || object->object.parent_object_index == unit ||
			(name[0] && !kit_object_named(iterator.index, object, name)))
			continue;
		/* (a weapon or equipment someone holds is not lying about) */
		if ((mask & (_object_mask_weapon | _object_mask_equipment)) && object->object.parent_object_index != NONE)
			continue;
		/* (a body is not a target) */
		if (object->object.type <= _object_type_vehicle && TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			continue;
		object_get_origin(iterator.index, &origin);
		d = distance_squared3d(&origin, &here);
		if (d < best_d)
		{
			best = iterator.index, best_d = d;
			if (at)
				*at = origin;
		}
	}
	return best;
}

/* a tag of some groups by a part of its name: the title's own ("h2\..." in these modes) before the kit's stand-in,
a name that ends with the text before one that has it inside */
static long kit_tag_named(char const *name, unsigned long const *groups, short group_count)
{
	long best = NONE;
	int best_score = 0;
	short g;

	for (g = 0; g < group_count; g++)
	{
		struct tag_iterator tags;
		long tag_index;

		tag_iterator_new(&tags, groups[g]);
		while ((tag_index = tag_iterator_next(&tags)) != NONE)
		{
			char const *tag_name = tag_get_name(tag_index), *short_name;
			int score;

			if (!strstr(tag_name, name))
				continue;
			/* (the title's own weapon before the Halo 1 kit's of the same name: "shotgun" is h2\weapons\h3_shotgun in a
			   Halo 3 level, not weapons\shotgun\shotgun) */
			short_name = kit_short_name(tag_index);
			score = 1 + (!strcmp(short_name, name) || ((!strncmp(short_name, "h3_", 3) || !strncmp(short_name, "h2_", 3)) &&
				!strcmp(short_name + 3, name)) ? 4 : 0) + (!strncmp(tag_name, "h2\\", 3) ? 2 : 0);
			if (score > best_score)
				best = tag_index, best_score = score;
		}
	}
	return best;
}

/* his facing turned toward a direction by no more than a person's turn in these ticks; what is left to turn */
static real kit_turn_toward(real_vector3d const *direction, long ticks)
{
	struct player_control *control = player_control_get(0);
	real yaw = (real)atan2(direction->j, direction->i);
	real flat = (real)sqrt(direction->i * direction->i + direction->j * direction->j);
	real pitch = (real)atan2(direction->k, flat > 0.0001f ? flat : 0.0001f);
	real dy, dp, most = KIT_TURN_RATE * (real)MAX(ticks, 1);

	dy = yaw - control->desired_angles.yaw;
	while (dy > _pi)
		dy -= 2.0f * _pi;
	while (dy < -_pi)
		dy += 2.0f * _pi;
	dp = PIN(pitch, -1.45f, 1.45f) - control->desired_angles.pitch;
	control->desired_angles.yaw += PIN(dy, -most, most);
	control->desired_angles.pitch += PIN(dp, -most, most);
	while (control->desired_angles.yaw < 0.0f)
		control->desired_angles.yaw += 2.0f * _pi;
	while (control->desired_angles.yaw >= 2.0f * _pi)
		control->desired_angles.yaw -= 2.0f * _pi;
	if (!(control->desired_angles.yaw >= 0.0f && control->desired_angles.yaw < 2.0f * _pi))
		control->desired_angles.yaw = 0.0f;
	return MAX((real)sqrt(dy * dy + dp * dp) - most, 0.0f);
}

/* the left stick that walks toward a world direction, from where he faces */
static void kit_stick_toward(real dx, real dy, float scale)
{
	struct player_control *control = player_control_get(0);
	real rel = (real)atan2(dy, dx) - control->desired_angles.yaw;

	kit.pad_sticks[0] = -(float)sin(rel) * scale;
	kit.pad_sticks[1] = (float)cos(rel) * scale;
}

static void kit_wav_header(FILE *file, unsigned long frames, int channels, int rate);

/* ---------- private code: commands' ends */

static void kit_done(boolean ok, char const *format, ...)
{
	char why[800], text[KIT_COMMAND * 2], reason[1700], line[2600];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(why, sizeof(why), format, arguments);
	va_end(arguments);
	platform_log("play kit: %s: %s%s%s%s", kit.active_text, ok ? "ok" : kit.question ? "no" : "FAILED", why[0] ? " (" : "", why, why[0] ? ")" : "");
	kit_json_string(text, sizeof(text), kit.active_text);
	kit_json_string(reason, sizeof(reason), why);
	snprintf(line, sizeof(line), "{\"ev\":\"done\",\"tick\":%ld,\"cmd\":%s,\"ok\":%s,\"asked\":%s,\"why\":%s,\"ms\":%lu}",
		game_in_progress() ? (long)game_time_get() : -1L, text, ok ? "true" : "false", kit.question ? "true" : "false", reason, system_milliseconds() - kit.started_ms);
	kit_emit(line);
	kit.active = _kit_none;
	kit.pad_buttons = 0;
	kit.pad_sticks[0] = kit.pad_sticks[1] = kit.pad_sticks[2] = kit.pad_sticks[3] = 0.0f;
}

static void kit_event(char const *kind, char const *format, ...)
{
	char what[640], text[1400], line[1700];
	va_list arguments;

	va_start(arguments, format);
	vsnprintf(what, sizeof(what), format, arguments);
	va_end(arguments);
	platform_log("play kit: %s: %s", kind, what);
	kit_json_string(text, sizeof(text), what);
	snprintf(line, sizeof(line), "{\"ev\":\"%s\",\"tick\":%ld,\"what\":%s}", kind, game_in_progress() ? (long)game_time_get() : -1L, text);
	kit_emit(line);
}

/* ---------- private code: the menus */

static boolean kit_menu_read(struct play_kit_menu *menu, short pick, char const **which)
{
	menu->screen[0] = 0;
	menu->row_count = 0;
	menu->focus = NONE;
	if (halo2_mode_game() == 3 && h3_pause_play_kit(menu, pick))
		*which = "h3 pause";
	else if (halo2_mode_game() == 3 && h3_menu_play_kit(menu, pick))
		*which = "h3 front end";
	else if (halo2_mode_game() == 3 && h3_menu_basic_play_kit(menu, pick))
		*which = "h3 basic front end";
	else if (halo2_mode_game() == 2 && h2_menu_play_kit(menu, pick))
		*which = "h2 menu";
	else
		return FALSE;
	return TRUE;
}

static boolean kit_text_equal(char const *a, char const *b, boolean whole)
{
	for (; *a && *b; a++, b++)
	{
		char x = *a >= 'a' && *a <= 'z' ? (char)(*a - 32) : *a, y = *b >= 'a' && *b <= 'z' ? (char)(*b - 32) : *b;

		if (x != y)
			return FALSE;
	}
	/* (a row's value follows its words: "MAP = Guardian") */
	return !*b && (!whole || !*a || !strncmp(a, " = ", 3));
}

/* the row with those words: the whole words first, else the row that begins with them (NONE) */
static short kit_menu_row_named(struct play_kit_menu const *menu, char const *text)
{
	short pass, k;

	for (pass = 0; pass < 2; pass++)
	{
		for (k = 0; k < menu->row_count; k++)
		{
			if (kit_text_equal(menu->rows[k], text, pass == 0))
				return k;
		}
	}
	return NONE;
}

static void kit_menu_rows_text(struct play_kit_menu const *menu, char *out, size_t size)
{
	size_t at = 0;
	short k;

	out[0] = 0;
	for (k = 0; k < menu->row_count && at + 4 < size; k++)
		at += (size_t)snprintf(out + at, size - at, "%s%s%s", k ? " | " : "", k == menu->focus ? ">" : "", menu->rows[k]);
}

/* ---------- private code: the way */

/* the points of a way from here to the goal by the engine's own path search over the AI's surfaces (as its actors
and the mission walkers walk): the path's steps, else the search's surface entry points back from the goal or from
the nearest surface reached. 0: none (he or the goal over no such surface, or both on one: straight) */
static short kit_route(long unit, real_point3d const *here, real_point3d const *goal_point, real_point3d *out, short room)
{
	struct path_input input;
	struct path_result result;
	real_point3d start, goal, from = *here, to = *goal_point;
	long start_surface, goal_surface;
	short count = 0, k;
	boolean found;

	from.z += 1.0f, to.z += 1.0f;
	start_surface = ai_nav_ground_surface(&from, &start);
	goal_surface = ai_nav_ground_surface(&to, &goal);
	kit.off_mesh = start_surface == NONE || goal_surface == NONE;
	if (start_surface == NONE || goal_surface == NONE || start_surface == goal_surface)
		return 0;
	/* (surfaces in two regions: the jump, drop, teleporter or ladder that joins them, walked to first) */
	kit.hop = ai_nav_route(start_surface, &start, goal_surface, &goal, (long)game_time_get(), NULL);
	if (kit.hop == AI_NAV_NO_WAY)
	{
		kit.hop = NONE;
		kit.off_mesh = TRUE;
	}
	else if (kit.hop != NONE)
	{
		struct ai_nav_hop const *hop = ai_nav_hop_get(kit.hop);

		goal = hop->entrance;
		goal_surface = hop->entrance_surface_index;
		if (goal_surface == start_surface || goal_surface == NONE)
		{
			out[0] = hop->entrance;
			return 1;
		}
	}
	path_input_new(&input, 0.3f, FALSE, unit);
	path_input_set_start(&input, &start, start_surface);
	path_state_new(&input, &kit_path_state, NULL);
	if (ai_nav_structure(FALSE))
		kit_path_state.structure = ai_nav_structure(FALSE);
	path_state_destination(&kit_path_state, &goal, goal_surface, 1000.0f);
	found = path_state_find(&kit_path_state);
	csmemset(&result, 0, sizeof(result));
	if (path_state_build_path(&kit_path_state, &result) && result.step_count > 0 && result.steps_finish_path)
	{
		for (k = 0; k < result.step_count && count < room; k++)
			out[count++] = result.steps[k].point;
	}
	else if (found || kit_path_state.closest_node_index != NONE)
	{
		short node = path_node_from_hash_table(&kit_path_state, goal_surface), n = 0;
		real_point3d reverse[KIT_WAY];

		if (node == NONE)
			node = kit_path_state.closest_node_index;
		for (k = 0; node != NONE && node >= 0 && node < kit_path_state.node_count && n < KIT_WAY && k < 1100; k++)
		{
			reverse[n++] = kit_path_state.node_list[node].entry_point;
			node = kit_path_state.node_list[node].parent_node_index;
		}
		for (k = 0; k < n && count < room; k++)
			out[count++] = reverse[n - 1 - k];
	}
	if (count < room && kit.hop == NONE)
		out[count++] = *goal_point;
	return count;
}

/* where a goal is now (an enemy moves, an objective changes): FALSE when there is none */
static boolean kit_goal_now(long unit, char *why, size_t size)
{
	switch (kit.goal_kind)
	{
	case _kit_goal_point:
		return TRUE;
	case _kit_goal_enemy:
	{
		long enemy = kit_nearest_enemy(unit, FALSE, 400.0f, &kit.goal);

		if (enemy == NONE)
			snprintf(why, size, "no living enemy");
		kit.goal_object = enemy;
		return enemy != NONE;
	}
	case _kit_goal_objective:
	{
#if HALO_MPBOTS
		real_point3d points[8], here, ground;
		long count = game_engine_running() ? game_engine_port_player_goals(local_player_get_player_index(0), points, 8) : 0, k, best = NONE;
		real best_d = 1.0e12f;

		object_get_origin(unit, &here);
		for (k = 0; k < count; k++)
		{
			real d = distance_squared3d(&points[k], &here);

			if (d < best_d)
				best = k, best_d = d;
		}
		if (best != NONE)
		{
			/* (a nav point floats over its place) */
			kit.goal = points[best];
			if (ai_nav_ground_surface(&points[best], &ground) != NONE)
				kit.goal = ground;
			return TRUE;
		}
#endif
		snprintf(why, size, game_engine_running() ? "the game shows this player no objective point" :
			"no objective point in a mission (its scripts wait on volumes: goto a point, or goto enemy)");
		return FALSE;
	}
	case _kit_goal_object:
	{
		struct object_datum *object = kit.goal_object != NONE ? object_try_and_get(kit.goal_object) : NULL;

		if (!object)
		{
			snprintf(why, size, "the object is gone");
			return FALSE;
		}
		object_get_origin(kit.goal_object, &kit.goal);
		return TRUE;
	}
	}
	return FALSE;
}

/* what a ray ahead of him meets (a stuck line's) */
static void kit_ahead(long unit, real_point3d const *here, real_point3d const *toward, char *out, size_t size)
{
	struct collision_result collision;
	real_point3d from = *here;
	real_vector3d to;
	real length;

	from.z += 0.5f;
	to.i = toward->x - here->x, to.j = toward->y - here->y, to.k = 0.0f;
	length = (real)sqrt(to.i * to.i + to.j * to.j);
	if (length < 0.01f)
	{
		snprintf(out, size, "nothing");
		return;
	}
	to.i *= 2.0f / length, to.j *= 2.0f / length;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit) | FLAG(_collision_test_objects_vehicles_bit) | FLAG(_collision_test_objects_bipeds_bit) |
		FLAG(_collision_test_front_facing_surfaces_bit), &from, &to, unit, &collision))
		snprintf(out, size, "nothing within 2 units ahead");
	else if (collision.type == _collision_result_object && object_try_and_get(collision.object_index))
		snprintf(out, size, "%s ahead at %.1f %.1f %.1f", tag_get_name(object_get(collision.object_index)->definition_index),
			collision.point.x, collision.point.y, collision.point.z);
	else
		snprintf(out, size, "the level ahead at %.1f %.1f %.1f", collision.point.x, collision.point.y, collision.point.z);
}

/* a step of the walk (or the drive) toward the goal: 0 on the way, 1 arrived, -1 given up (why) */
static int kit_walk(long unit, long now, long ticks, boolean face_way, real arrive, char *why, size_t size)
{
	struct object_datum *object = object_get(unit);
	long vehicle = object->object.parent_object_index;
	real_point3d here, waypoint;
	real distance, dz;

	object_get_origin(unit, &here);
	if (!kit_goal_now(unit, why, size))
		return -1;
	distance = kit_distance2d(&here, &kit.goal);
	dz = (real)fabs(here.z - kit.goal.z);
	if (distance < arrive && dz < 3.0f)
		return 1;
	/* (the surfaces' regions and the jumps between them: made a step a tick while someone walks by them - the bots
	make them in a game that has bots) */
	ai_nav_map_update(vehicle == NONE ? object->definition_index : NONE);
	if (kit.searched_tick == NONE || now - kit.searched_tick >= 45 || now < kit.searched_tick || kit.way_index >= kit.way_count)
	{
		kit.searched_tick = now;
		kit.hop = NONE;
		kit.way_count = kit_route(unit, &here, &kit.goal, kit.way, KIT_WAY);
		kit.way_index = 0;
	}
	while (kit.way_index < kit.way_count && kit_distance2d(&here, &kit.way[kit.way_index]) < (kit.driving ? 3.0f : 0.8f) &&
		kit.way_index + 1 < kit.way_count)
		kit.way_index++;
	waypoint = kit.way_index < kit.way_count ? kit.way[kit.way_index] : kit.goal;
	/* (at a hop's entrance: across it to where it comes out, the jump pressed at its edge) */
	if (kit.hop != NONE && kit.way_index >= kit.way_count - 1 && kit_distance2d(&here, &waypoint) < 1.0f)
	{
		struct ai_nav_hop const *hop = ai_nav_hop_get(kit.hop);

		waypoint = hop->exit;
		if (hop->needs_jump && (now / 4) % 2 == 0)
			kit.pad_buttons |= KIT_PAD_A;
	}
	if (kit.driving)
	{
		real_vector3d to = { waypoint.x - here.x, waypoint.y - here.y, 0.0f };
		real left = kit_turn_toward(&to, ticks);

		/* (a vehicle goes where its driver looks: forward once he looks near enough the way) */
		kit.pad_sticks[0] = 0.0f;
		kit.pad_sticks[1] = left > 1.6f ? -0.6f : left > 0.7f ? 0.5f : 1.0f;
	}
	else
	{
		if (face_way)
		{
			real_vector3d to = { waypoint.x - here.x, waypoint.y - here.y, 0.0f };

			kit_turn_toward(&to, ticks);
		}
		kit_stick_toward(waypoint.x - here.x, waypoint.y - here.y, 1.0f);
	}
	/* (headway: nearer the goal than ever, or moved at all) */
	if (distance < kit.best_distance - 0.5f)
	{
		kit.best_distance = distance;
		kit.headway_tick = now;
	}
	if (kit_distance2d(&here, &kit.headway_point) > 0.6f || fabs(here.z - kit.headway_point.z) > 0.6f)
	{
		kit.headway_point = here;
		kit.moved_tick = now;
	}
	else if (now - kit.moved_tick >= 20 && !kit.driving)
	{
		/* (not moving against something: a jump, as a person tries; a new search after two seconds) */
		if ((now / 6) % 2 == 0)
			kit.pad_buttons |= KIT_PAD_A;
		if (now - kit.moved_tick >= 60 && now - kit.searched_tick > 30)
			kit.searched_tick = NONE;
	}
	if (now - kit.headway_tick >= 25 * 30)
	{
		char ahead[160];

		kit_ahead(unit, &here, &waypoint, ahead, sizeof(ahead));
		snprintf(why, size, "%s at %.1f %.1f %.1f, %.1f from the goal %.1f %.1f %.1f: no headway for 25 s; %s",
			kit.off_mesh ? "no path (he or the goal is over none of the AI's surfaces, or no way joins them)" : "stuck",
			here.x, here.y, here.z, distance, kit.goal.x, kit.goal.y, kit.goal.z, ahead);
		return -1;
	}
	return 0;
}

static void kit_walk_begin(long unit, long now)
{
	object_get_origin(unit, &kit.headway_point);
	kit.searched_tick = NONE;
	kit.way_count = kit.way_index = 0;
	kit.hop = NONE;
	kit.headway_tick = kit.moved_tick = now;
	kit.best_distance = 1.0e9f;
	kit.off_mesh = FALSE;
}

/* ---------- private code: the fight */

static void kit_fight_kind(long object_index, boolean killed);

static void kit_fight(long unit, struct player_datum *player, long now, long ticks)
{
	struct unit_datum *own = unit_get(unit);
	real_point3d eye, at;
	long enemy;
	struct weapon_datum *weapon = own->unit.current_weapon_index >= 0 && own->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT &&
		own->unit.weapon_object_indices[own->unit.current_weapon_index] != NONE ?
		weapon_try_and_get(own->unit.weapon_object_indices[own->unit.current_weapon_index]) : NULL;
	real vitality = kit_vitality(unit);

	unit_get_head_position(unit, &eye);
	/* (what the last ticks did: rounds gone, his own hurt, the target's) */
	if (weapon)
	{
		short loaded = weapon->weapon.magazines[0].rounds_loaded;

		if (loaded < kit.loaded_before)
			kit.shots += kit.loaded_before - loaded;
		kit.loaded_before = loaded;
	}
	if (vitality < kit.own_vitality)
		kit.taken += kit.own_vitality - vitality;
	kit.own_vitality = vitality;
	if (kit.target != NONE)
	{
		real target_vitality = kit_vitality(kit.target);

		if (target_vitality < kit.target_vitality)
			kit.dealt += kit.target_vitality - target_vitality;
		if (kit_dead(kit.target) && !kit.was_dead)
		{
			kit.kills++;
			kit_fight_kind(kit.target, TRUE);
		}
	}
	enemy = kit_nearest_enemy(unit, TRUE, KIT_FIGHT_RANGE, &at);
	if (enemy != kit.target)
	{
		kit.target = enemy;
		kit.target_seen = now;
		if (enemy != NONE)
			kit_fight_kind(enemy, FALSE);
	}
	kit.target_vitality = kit_vitality(kit.target);
	kit.was_dead = kit.target == NONE || kit_dead(kit.target);
	/* ("watch": someone else plays - a person, the mission walker -: counted, nothing pressed) */
	if (kit.passive)
		return;
	if (enemy != NONE)
	{
		real_vector3d to = { at.x - eye.x, at.y - eye.y, at.z - eye.z };
		real distance = (real)sqrt(to.i * to.i + to.j * to.j + to.k * to.k);
		real left = kit_turn_toward(&to, ticks);

		if (!kit.aim_only)
		{
			/* (the trigger once he looks at it; a blow up close; a grenade at a throw's distance every eight seconds) */
			if (left < 0.07f + 0.6f / MAX(distance, 1.0f))
				kit.pad_buttons |= KIT_PAD_RT;
			if (distance < 1.6f && now - kit.melee_tick >= 20)
			{
				kit.melee_tick = now;
				kit.melees++;
			}
			if (now - kit.melee_tick < 4)
				kit.pad_buttons |= KIT_PAD_B;
			if (distance > 6.0f && distance < 20.0f && now - kit.grenade_tick >= 8 * 30 && left < 0.1f &&
				(own->unit.grenade_counts[0] > 0 || own->unit.grenade_counts[1] > 0))
			{
				kit.grenade_tick = now;
				kit.grenades_thrown++;
			}
			if (now - kit.grenade_tick < 5)
				kit.pad_buttons |= KIT_PAD_LT;
			/* (nothing loaded and nothing kept: the other weapon) */
			if (weapon && weapon->weapon.magazines[0].rounds_loaded <= 0 && weapon->weapon.magazines[0].rounds_total <= 0 &&
				(weapon_definition_get(weapon->definition_index)->weapon.magazines.count > 0 || weapon->weapon.age >= 1.0f) &&
				now - kit.swap_tick >= 60)
			{
				kit.swap_tick = now;
				kit.swaps++;
			}
			if (now - kit.swap_tick < 4)
				kit.pad_buttons |= KIT_PAD_Y;
		}
		/* (a step to the side now and then, and toward one far off) */
		if (!kit.stand)
		{
			float side = ((now / 45) % 2) ? 0.6f : -0.6f;

			kit.pad_sticks[0] = side;
			kit.pad_sticks[1] = distance > 12.0f ? 0.8f : distance < 3.0f && !kit.aim_only ? 0.0f : 0.2f;
		}
	}
	else if (!kit.stand)
	{
		char why[200];

		/* (none seen: toward the nearest one, by the level's ways) */
		kit.goal_kind = _kit_goal_enemy;
		if (kit_nearest_enemy(unit, FALSE, 400.0f, NULL) != NONE)
			kit_walk(unit, now, ticks, TRUE, 2.0f, why, sizeof(why));
	}
	(void)player;
}

/* ---------- private code: a command begun */

static int kit_buttons_named(char const *names)
{
	static struct { char const *name; int button; } const table[] = { { "rt", KIT_PAD_RT }, { "lt", KIT_PAD_LT }, { "ls", KIT_PAD_LS },
		{ "a", KIT_PAD_A }, { "b", KIT_PAD_B }, { "rs", KIT_PAD_RS }, { "y", KIT_PAD_Y }, { "x", KIT_PAD_X }, { "lb", KIT_PAD_LB },
		{ "rb", KIT_PAD_RB }, { "back", KIT_PAD_BACK }, { "none", 0 }, { "action", -1 }, { "fire", KIT_PAD_RT }, { "jump", KIT_PAD_A },
		{ "melee", KIT_PAD_B }, { "grenade", KIT_PAD_LT }, { "switch", KIT_PAD_Y } };
	int buttons = 0;

	while (*names)
	{
		size_t length = strcspn(names, "+");
		short k;

		for (k = 0; k < (short)NUMBEROF(table); k++)
		{
			if (strlen(table[k].name) == length && !strncmp(table[k].name, names, length))
				buttons |= table[k].button == -1 ? kit_action_button() : table[k].button;
		}
		names += length;
		if (*names == '+')
			names++;
	}
	return buttons;
}

/* an object made from a tag at a point */
static void kit_key(int scancode, boolean down)
{
	platform_test_key(scancode, 0, down);
	test_input_hold_key(scancode, down);
}

/* (the keyboard's scancodes by name, the USB table's numbers SDL uses) */
static int kit_key_named(char const *name)
{
	static const struct { char const *name; int code; } keys[] = {
		{"return", 40}, {"enter", 40}, {"escape", 41}, {"esc", 41}, {"backspace", 42}, {"tab", 43}, {"space", 44},
		{"delete", 76}, {"right", 79}, {"left", 80}, {"down", 81}, {"up", 82}, {"0", 39},
	};
	size_t index;

	for (index = 0; index < sizeof(keys) / sizeof(keys[0]); index++)
		if (!strcasecmp(name, keys[index].name))
			return keys[index].code;
	if (name[0] && !name[1] && isalpha((unsigned char)name[0]))
		return 4 + tolower((unsigned char)name[0]) - 'a';
	if (name[0] >= '1' && name[0] <= '9' && !name[1])
		return 30 + name[0] - '1';
	if ((name[0] == 'f' || name[0] == 'F') && atoi(name + 1) >= 1 && atoi(name + 1) <= 12)
		return 57 + atoi(name + 1);
	return 0;
}

static long kit_make(long definition_index, real_point3d const *at, real yaw)
{
	struct object_placement_data placement;

	object_placement_data_new(&placement, definition_index, NONE);
	placement.position = *at;
	placement.forward.i = (real)cos(yaw), placement.forward.j = (real)sin(yaw), placement.forward.k = 0.0f;
	placement.up.i = placement.up.j = 0.0f, placement.up.k = 1.0f;
	return object_new(&placement);
}

/* a point ahead of him on the ground (what a ray down from over it meets) */
static void kit_point_ahead(long unit, real distance, real_point3d *at, real *yaw_out)
{
	struct player_control *control = player_control_get(0);
	struct collision_result collision;
	real_point3d from;
	real_vector3d down = { 0.0f, 0.0f, -6.0f };

	object_get_origin(unit, at);
	at->x += (real)cos(control->desired_angles.yaw) * distance;
	at->y += (real)sin(control->desired_angles.yaw) * distance;
	from = *at, from.z += 2.0f;
	if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &from, &down, unit, &collision))
		at->z = collision.point.z;
	if (yaw_out)
		*yaw_out = control->desired_angles.yaw;
}

static short kit_seat_named(long vehicle, char const *name)
{
	struct unit_definition *definition = unit_definition_get(object_get(vehicle)->definition_index);
	short k;

	if (!name[0] || !strcmp(name, "driver"))
	{
		for (k = 0; k < definition->unit.seats.count; k++)
		{
			if (TEST_FLAG(TAG_BLOCK_GET_ELEMENT(&definition->unit.seats, k, struct unit_seat)->flags, _unit_seat_driver_bit))
				return k;
		}
		return name[0] ? NONE : 0;
	}
	if (name[0] >= '0' && name[0] <= '9')
		return atoi(name) < definition->unit.seats.count ? (short)atoi(name) : NONE;
	for (k = 0; k < definition->unit.seats.count; k++)
	{
		struct unit_seat *seat = TAG_BLOCK_GET_ELEMENT(&definition->unit.seats, k, struct unit_seat);

		/* ("gunner": the seat with a weapon that is not the driver's; "passenger": neither; else a part of the label) */
		if (!strcmp(name, "gunner") ? TEST_FLAG(seat->flags, _unit_seat_gunner_bit) && !TEST_FLAG(seat->flags, _unit_seat_driver_bit) :
			!strcmp(name, "passenger") ? !TEST_FLAG(seat->flags, _unit_seat_gunner_bit) && !TEST_FLAG(seat->flags, _unit_seat_driver_bit) :
			strstr(seat->label, name) != NULL)
			return k;
	}
	return NONE;
}

/* ---------- private code: the ground, the tracked objects, his own flights */

#define KIT_GROUND_FLAGS (FLAG(_collision_test_structure_bit) | FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) | \
	FLAG(_collision_test_objects_machines_bit) | FLAG(_collision_test_objects_vehicles_bit) | FLAG(_collision_test_front_facing_surfaces_bit))

/* how far under a point the level or a solid object is, within a reach: -1 nothing */
static real kit_ground_under(long ignore, real_point3d const *point, real reach)
{
	struct collision_result collision;
	real_point3d from = *point;
	real_vector3d down;

	from.z += 0.2f;
	down.i = down.j = 0.0f, down.k = -(reach + 0.2f);
	if (!collision_test_vector(KIT_GROUND_FLAGS, &from, &down, ignore, &collision))
		return -1.0f;
	return MAX(from.z - collision.point.z - 0.2f, 0.0f);
}

/* where he stands to each seat's entrance of a vehicle: "seat 0 0.9 units 12 degrees off his facing, ..." */
static char const *kit_entrances_text(long unit, long vehicle)
{
	static char text[256];
	struct object_datum *object = object_try_and_get(vehicle);
	struct unit_definition *definition = object ? unit_definition_get(object->definition_index) : NULL;
	struct player_control *control = player_control_get(0);
	real_point3d here, entrance, seat_point;
	size_t at = 0;
	short k;

	text[0] = 0;
	object_get_origin(unit, &here);
	for (k = 0; definition && k < definition->unit.seats.count && k < 8 && at + 48 < sizeof(text); k++)
	{
		real off;

		if (!unit_get_seat_entrance_point(unit, vehicle, k, &entrance, &seat_point, NULL))
			continue;
		off = (real)atan2(entrance.y - here.y, entrance.x - here.x) - control->desired_angles.yaw;
		while (off > _pi)
			off -= 2.0f * _pi;
		while (off < -_pi)
			off += 2.0f * _pi;
		at += snprintf(text + at, sizeof(text) - at, "%sseat %d %.1f units %.0f degrees off his facing", at ? ", " : "", (int)k,
			kit_distance2d(&here, &entrance), fabs(off) * 180.0f / _pi);
	}
	return text;
}

/* an object's name for a report: a Halo 3 crate's own, else its tag's last name */
static char const *kit_object_label(long object_index)
{
	struct object_datum *object = object_try_and_get(object_index);
	char const *crate = object && halo3_mode_active() ? h3_objphys_object_name(object_index) : NULL;

	if (crate)
		return strrchr(crate, '\\') ? strrchr(crate, '\\') + 1 : crate;
	return object ? kit_short_name(object->definition_index) : "";
}

/* where a tracked object is: a body's middle (a dead biped's limbs move about an origin that may stay) */
static void kit_tracked_place(long object_index, boolean corpse, real_point3d *at)
{
	if (corpse)
		*at = object_get(object_index)->object.bounding_sphere_center;
	else
		object_get_origin(object_index, at);
}

static boolean kit_track_add(long object_index, long now, boolean corpse)
{
	struct kit_tracked *tracked;
	short k;

	for (k = 0; k < kit.tracked_count; k++)
	{
		if (kit.tracked[k].object == object_index)
			return FALSE;
	}
	if (kit.tracked_count >= KIT_TRACKED || !object_try_and_get(object_index))
		return FALSE;
	tracked = &kit.tracked[kit.tracked_count++];
	csmemset(tracked, 0, sizeof(*tracked));
	tracked->object = object_index;
	tracked->corpse = corpse;
	snprintf(tracked->name, sizeof(tracked->name), "%s", kit_object_label(object_index));
	kit_tracked_place(object_index, corpse, &tracked->first);
	tracked->last = tracked->first;
	tracked->born_tick = now;
	tracked->moved_tick = NONE;
	return TRUE;
}

/* the tracked objects, each pass: how far each went, how fast at most, when it last moved, whether it is gone */
static void kit_track_update(long unit, long now, long ticks)
{
	short k;

	for (k = 0; k < kit.tracked_count; k++)
	{
		struct kit_tracked *tracked = &kit.tracked[k];
		real_point3d at;
		real d;

		if (tracked->gone)
			continue;
		/* (gone, or taken up: a weapon in someone's hands moves with him, not by itself) */
		if (!object_try_and_get(tracked->object) || (!tracked->corpse && object_get(tracked->object)->object.parent_object_index != NONE))
		{
			tracked->gone = TRUE;
			tracked->gone_tick = now;
			continue;
		}
		kit_tracked_place(tracked->object, tracked->corpse, &at);
		d = (real)sqrt(distance_squared3d(&at, &tracked->last));
		if (d > 0.002f)
		{
			tracked->path += d;
			tracked->peak = MAX(tracked->peak, d * 30.0f / (real)MAX(ticks, 1));
			tracked->moved_tick = now;
			tracked->last = at;
		}
	}
	/* (the dead: each biped that dies near the place asked, from the tick it is seen dead) */
	if (kit.track_dead && now - kit.track_dead_tick >= 5)
	{
		struct object_iterator iterator;
		struct object_datum *object;

		kit.track_dead_tick = now;
		object_iterator_new(&iterator, _object_mask_biped, 0);
		while ((object = object_iterator_next(&iterator)) != NULL)
		{
			short old;

			if (iterator.index == unit || !TEST_FLAG(object->object.damage_flags, _object_dead_bit) ||
				distance_squared3d(&object->object.bounding_sphere_center, &kit.track_centre) > kit.track_radius * kit.track_radius)
				continue;
			for (old = 0; old < kit.track_old_count && kit.track_old[old] != iterator.index; old++)
				;
			if (old < kit.track_old_count)
				continue;
			kit_track_add(iterator.index, now, TRUE);
		}
	}
}

/* a flight of his own ended (landed, or died): a line of its own, kept for the command that waits on it */
static void kit_air_end(long now, real_point3d const *land, real vitality, boolean died)
{
	real up = kit.air_peak.z - kit.air_from.z, down = kit.air_peak.z - land->z, along = kit_distance2d(&kit.air_from, land);
	long ticks = now - kit.air_tick;

	kit.air = FALSE;
	if (ticks < 12 || (up < 1.0f && down < 1.5f && along < 4.0f && !died))
		return;
	snprintf(kit.air_text, sizeof(kit.air_text), "from %.1f %.1f %.1f to %.1f %.1f %.1f: up %.1f, down %.1f, %.1f along, %ld ticks in the air, "
		"%.1f units a second down at the end, health and shield %.0f -> %.0f%s%s", kit.air_from.x, kit.air_from.y, kit.air_from.z, land->x, land->y, land->z,
		up, down, along, ticks, kit.air_fall_speed, kit.air_vitality, died ? 0.0f : vitality, died ? " (he died)" : "", kit.sturdy ? " (kept sturdy: no damage shows)" : "");
	kit.air_up = up, kit.air_down = down, kit.air_along = along;
	kit.air_lost = kit.air_vitality - (died ? 0.0f : vitality);
	kit.air_died = died;
	kit.air_events++;
	kit_event("air", "%s", kit.air_text);
}

/* his own body watched each pass, whatever command runs: a flight (a jump pad, a lift, a man cannon, a fall), a
teleport, the water he wades into */
static void kit_self_watch(long unit, long now, long ticks)
{
	struct object_datum *own;
	real_point3d here;
	real vitality, ground;
	boolean seated;

	if (unit == NONE || kit_dead(unit))
	{
		if (kit.air && kit.self_valid)
			kit_air_end(now, &kit.self_here, 0.0f, TRUE);
		kit.air = FALSE;
		kit.self_valid = FALSE;
		kit.in_water = FALSE;
		return;
	}
	own = object_get(unit);
	object_get_origin(unit, &here);
	vitality = kit_vitality(unit);
	seated = own->object.parent_object_index != NONE;
	if (seated)
		kit.air = FALSE;
	else if (kit.self_valid && !kit.self_seated)
	{
		real moved = (real)sqrt(distance_squared3d(&here, &kit.self_here));

		/* (further in a tick than anything throws him: sent by a teleporter - or put there by this kit's warp) */
		if (moved > 4.0f * (real)MAX(ticks, 1))
		{
			if (!kit.warped)
			{
				snprintf(kit.teleport_text, sizeof(kit.teleport_text), "from %.1f %.1f %.1f to %.1f %.1f %.1f (%.1f units)", kit.self_here.x, kit.self_here.y,
					kit.self_here.z, here.x, here.y, here.z, moved);
				kit.teleport_to = here;
				kit.teleport_events++;
				kit_event("teleport", "%s", kit.teleport_text);
			}
			kit.air = FALSE;
		}
		else
		{
			ground = kit_ground_under(unit, &here, 0.6f);
			if (ground < 0.0f || ground > 0.35f)
			{
				if (!kit.air)
				{
					kit.air = TRUE;
					kit.air_tick = now;
					kit.air_from = kit.self_here;
					kit.air_peak = here;
					kit.air_vitality = kit.self_vitality;
				}
				if (here.z > kit.air_peak.z)
					kit.air_peak = here;
				kit.air_fall_speed = (kit.self_here.z - here.z) * 30.0f / (real)MAX(ticks, 1);
			}
			else if (kit.air)
				kit_air_end(now, &here, vitality, FALSE);
		}
	}
	kit.warped = FALSE;
	/* (the water: a line when he wades in and when he is out, the deepest he stood) */
	if (now - kit.water_tick >= 10 || now < kit.water_tick)
	{
		struct location location;
		real depth;

		kit.water_tick = now;
		scenario_location_from_point(&location, &here);
		depth = location.cluster_index != NONE ? scenario_location_water_depth(&location, &here) : 0.0f;
		if (!(depth > 0.05f && depth < 1000.0f))
			depth = 0.0f;
		if (depth > 0.0f && !kit.in_water)
		{
			kit.in_water = TRUE;
			kit.water_in_tick = now;
			kit.water_from = here;
			kit.water_deepest = depth;
			kit.water_events++;
			kit_event("water", "in at %.1f %.1f %.1f, %.2f deep", here.x, here.y, here.z, depth);
		}
		else if (depth > 0.0f)
			kit.water_deepest = MAX(kit.water_deepest, depth);
		else if (kit.in_water)
		{
			kit.in_water = FALSE;
			kit_event("water", "out at %.1f %.1f %.1f after %ld ticks, deepest %.2f, %.1f units gone through it, health and shield %.0f", here.x, here.y, here.z,
				now - kit.water_in_tick, kit.water_deepest, kit_distance2d(&here, &kit.water_from), vitality);
		}
	}
	kit.self_here = here;
	kit.self_vitality = vitality;
	kit.self_seated = seated;
	kit.self_valid = TRUE;
}

/* the nearest vehicle (of a name) with an enemy in one of its seats: NONE */
static long kit_enemy_vehicle(long unit, char const *name, long *occupant_out, short *seat_out)
{
	struct object_iterator iterator;
	struct object_datum *object;
	real_point3d here;
	long best = NONE;
	real best_d = 1.0e12f;

	object_get_origin(unit, &here);
	object_iterator_new(&iterator, _object_mask_vehicle, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		struct unit_definition *definition = unit_definition_get(object->definition_index);
		real_point3d origin;
		real d;
		short k;

		if (name[0] && !kit_object_named(iterator.index, object, name))
			continue;
		object_get_origin(iterator.index, &origin);
		d = distance_squared3d(&origin, &here);
		if (d >= best_d)
			continue;
		for (k = 0; k < definition->unit.seats.count; k++)
		{
			long occupant = unit_seat_occupant(iterator.index, k);

			if (occupant != NONE && kit_enemy(unit, occupant, NULL))
			{
				best = iterator.index, best_d = d;
				if (occupant_out)
					*occupant_out = occupant;
				if (seat_out)
					*seat_out = k;
				break;
			}
		}
	}
	return best;
}

/* the objects near him that were not there when the watch began: their names, once each */
static void kit_observe_new(long unit, boolean begin)
{
	struct object_iterator iterator;
	struct object_datum *object;
	real_point3d here;

	object_get_origin(unit, &here);
	if (begin)
		kit.known_count = 0;
	object_iterator_new(&iterator, ~0UL, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		real_point3d origin;
		short k;

		object_get_origin(iterator.index, &origin);
		if (iterator.index == unit || distance_squared3d(&origin, &here) > 12.0f * 12.0f)
			continue;
		for (k = 0; k < kit.known_count && kit.known[k] != iterator.index; k++)
			;
		if (k < kit.known_count || kit.known_count >= KIT_KNOWN)
			continue;
		kit.known[kit.known_count++] = iterator.index;
		/* (not what he fires, nor the bodies that walk in) */
		if (!begin && (FLAG(object->object.type) & (_object_mask_scenery | _object_mask_equipment | _object_mask_machine)) &&
			!strstr(kit.observe_new, kit_object_label(iterator.index)) && strlen(kit.observe_new) + 48 < sizeof(kit.observe_new))
		{
			size_t at = strlen(kit.observe_new);

			snprintf(kit.observe_new + at, sizeof(kit.observe_new) - at, "%s%s", at ? ", " : "", kit_object_label(iterator.index));
			if (kit.observe_first == NONE)
				kit.observe_first = iterator.index;
		}
	}
}

/* the health and shield of the enemies within a distance of him, summed */
static real kit_enemies_vitality(long unit, real range, short *count)
{
	struct object_iterator iterator;
	struct object_datum *object;
	real_point3d here;
	real sum = 0.0f;

	object_get_origin(unit, &here);
	*count = 0;
	object_iterator_new(&iterator, _object_mask_biped, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		if (!kit_enemy(unit, iterator.index, NULL) || distance_squared3d(&object->object.bounding_sphere_center, &here) > range * range)
			continue;
		sum += kit_vitality(iterator.index);
		(*count)++;
	}
	return sum;
}

/* a kind of enemy he aimed at or killed, counted by its tag's last name */
static void kit_fight_kind(long object_index, boolean killed)
{
	struct object_datum *object = object_try_and_get(object_index);
	char const *name = object ? kit_short_name(object->definition_index) : "";
	short k;

	if (!name[0])
		return;
	for (k = 0; k < kit.kind_count && strcmp(kit.kinds[k].name, name); k++)
		;
	if (k >= kit.kind_count)
	{
		if (kit.kind_count >= KIT_KINDS)
			return;
		k = kit.kind_count++;
		csmemset(&kit.kinds[k], 0, sizeof(kit.kinds[k]));
		snprintf(kit.kinds[k].name, sizeof(kit.kinds[k].name), "%s", name);
	}
	if (killed)
		kit.kinds[k].killed++;
	else
		kit.kinds[k].aimed++;
}

static void kit_fight_kinds_text(char *out, size_t size)
{
	size_t at = 0;
	short k;

	out[0] = 0;
	for (k = 0; k < kit.kind_count && at + 48 < size; k++)
		at += (size_t)snprintf(out + at, size - at, "%s%s %ld of %ld", at ? ", " : "", kit.kinds[k].name, kit.kinds[k].killed, kit.kinds[k].aimed);
}

/* the weapon in his hands: NULL */
static struct weapon_datum *kit_weapon_held(long unit)
{
	struct unit_datum *own = unit != NONE ? unit_get(unit) : NULL;

	return own && own->unit.current_weapon_index >= 0 && own->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT &&
		own->unit.weapon_object_indices[own->unit.current_weapon_index] != NONE ?
		weapon_try_and_get(own->unit.weapon_object_indices[own->unit.current_weapon_index]) : NULL;
}

static long kit_grenades(long unit)
{
	struct unit_datum *own = unit_get(unit);
	long count = 0;
	short k;

	for (k = 0; k < NUMBEROF(own->unit.grenade_counts); k++)
		count += own->unit.grenade_counts[k];
	return count;
}

/* a cinematic playing: a Halo 3 mission's also while its first frame is still to come (the player's input is off already) */
static boolean kit_cinematic_on(void)
{
	long frame = 0, frames = 0;

	return kit_in_level() && (cinematic_in_progress() || (halo2_mode_game() == 3 && h3_cinematic_playing(&frame, &frames) != NULL));
}

/* text added to a line, never past its end */
static void kit_append(char *out, size_t size, size_t *at, char const *format, ...)
{
	va_list arguments;
	int wrote;

	if (*at + 1 >= size)
		return;
	va_start(arguments, format);
	wrote = vsnprintf(out + *at, size - *at, format, arguments);
	va_end(arguments);
	if (wrote > 0)
		*at = MIN(*at + (size_t)wrote, size - 1);
}

/* the nearest living biped that is not his own: NONE */
static long kit_nearest_other_biped(long unit)
{
	struct object_iterator iterator;
	real_point3d here, there;
	long best = NONE;
	real best_d = 0.0f;

	object_get_origin(unit, &here);
	object_iterator_new(&iterator, _object_mask_biped, 0);
	while (object_iterator_next(&iterator))
	{
		real d;

		if (iterator.index == unit || kit_dead(iterator.index))
			continue;
		object_get_origin(iterator.index, &there);
		d = distance_squared3d(&here, &there);
		if (best == NONE || d < best_d)
			best = iterator.index, best_d = d;
	}
	return best;
}

/* a damage effect's numbers as the level's tags hold them, and what a target's shield and body make of them */
static void kit_data_damage(char *out, size_t size, size_t *at, char const *what, long damage_index, struct collision_model *model)
{
	struct damage_effect_definition *effect;

	if (damage_index == NONE || tag_get_group_tag(damage_index) != DAMAGE_EFFECT_DEFINITION_TAG)
		return;
	effect = damage_effect_definition_get(damage_index);
	kit_append(out, size, at, ", %s damage %s %.2f..%.2f (least %.2f, radius %.2f..%.2f, category %d)", what, kit_short_name(damage_index),
		effect->damage.damage_lower_bound, effect->damage.damage_upper_bound, effect->damage.damage_minimum, effect->falloff_radius, effect->cutoff_radius,
		(int)effect->damage.category);
	if (((struct h2_class_modifiers *)((char *)effect + H2_CLASS_MODIFIERS_OFFSET))->magic == H2_CLASS_MODIFIERS_MAGIC)
		kit_append(out, size, at, " (armor class multipliers set)");
	if (model)
	{
		short shield = model->resistance.shield_material_type;

		if (shield >= 0 && shield < MAXIMUM_NUMBER_OF_MATERIAL_TYPES)
			kit_append(out, size, at, " shield x%.3f", effect->damage.material_modifiers[shield]);
		if (model->resistance.materials.count > 0)
		{
			struct damage_resistance_material *material = TAG_BLOCK_GET_ELEMENT(&model->resistance.materials, 0, struct damage_resistance_material);

			if (material->material_type >= 0 && material->material_type < MAXIMUM_NUMBER_OF_MATERIAL_TYPES)
				kit_append(out, size, at, " body x%.3f (its first material: shield x%.2f, body x%.2f)", effect->damage.material_modifiers[material->material_type],
					material->shield_damage_multiplier, material->body_damage_multiplier);
		}
	}
}

/* ---------- private code: the record (a line a tick) */

#define KIT_RECORD_SEEN 256
#define KIT_RECORD_LINE 4096
#define KIT_RECORD_ROUND_ROOM 300   /* (a round's entry and the line's end) */

static struct
{
	boolean on;
	long target;
	long last_tick;
	/* tap: the buttons, ticks on and off, how many; the tick its first press is in (NONE: not begun) */
	int tap_buttons, tap_pad;
	long tap_on, tap_off, tap_count, tap_first;
	boolean tap_over;
	/* (the rounds made since the last line, as they were made: their tag, speed and angle off the aim) */
	struct { long definition; real speed, angle; real_point3d at; } made[KIT_RECORD_SEEN];
	short made_count;
	/* (his shots: ticks in which a weapon of his made a round - a shotgun's pellets are one - recorded or not) */
	long shots_made, shot_tick;
} kit_record;

/* (h2_projectiles.c, each round made) one of his own noted with its speed and angle off his aim as it leaves */
void play_kit_projectile_new(long projectile_index)
{
	struct object_datum *round;
	struct player_datum *player;
	long unit, owner;
	real speed, cosine = 0.0f;
	real_vector3d const *v;
	struct unit_datum *own;

	if (!kit.on || (unit = kit_unit(&player)) == NONE || !(round = object_try_and_get(projectile_index)))
	{
		return;
	}
	own = unit_get(unit);
	owner = round->object.owner_object_index;
	if (owner != unit && (own->unit.current_weapon_index < 0 || own->unit.current_weapon_index >= MAXIMUM_WEAPONS_PER_UNIT ||
		owner != own->unit.weapon_object_indices[own->unit.current_weapon_index]))
	{
		return;
	}
	if (game_in_progress() && (long)game_time_get() != kit_record.shot_tick)
	{
		kit_record.shot_tick = (long)game_time_get();
		kit_record.shots_made++;
	}
	if (!kit_record.on || kit_record.made_count >= KIT_RECORD_SEEN)
		return;
	v = &round->object.translational_velocity;
	speed = (real)sqrt(v->i * v->i + v->j * v->j + v->k * v->k);
	if (speed > 0.0f)
		cosine = (v->i * own->unit.aiming_vector.i + v->j * own->unit.aiming_vector.j + v->k * own->unit.aiming_vector.k) / speed;
	if (cosine > 1.0f)
		cosine = 1.0f;
	kit_record.made[kit_record.made_count].definition = round->definition_index;
	kit_record.made[kit_record.made_count].speed = speed * (real)TICKS_PER_SECOND;
	kit_record.made[kit_record.made_count].angle = (real)acos(cosine) * 180.0f / _pi;
	kit_record.made[kit_record.made_count].at = round->object.position;
	kit_record.made_count++;
}

static void kit_record_line(long now)
{
	struct player_datum *player;
	long unit = kit_unit(&player);
	struct unit_datum *own = unit != NONE ? unit_get(unit) : NULL;
	struct weapon_datum *weapon = own && own->unit.current_weapon_index >= 0 && own->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT ?
		weapon_try_and_get(own->unit.weapon_object_indices[own->unit.current_weapon_index]) : NULL;
	struct object_datum *target = kit_record.target != NONE ? object_try_and_get(kit_record.target) : NULL;
	char line[KIT_RECORD_LINE], name[160];
	size_t at = 0;
	short k;

	at += (size_t)snprintf(line + at, sizeof(line) - at, "{\"rec\":%ld", now);
	if (own)
	{
		at += (size_t)snprintf(line + at, sizeof(line) - at, ",\"aim\":[%.4f,%.4f,%.4f]", own->unit.aiming_vector.i,
			own->unit.aiming_vector.j, own->unit.aiming_vector.k);
	}
	if (weapon)
	{
		kit_json_string(name, sizeof(name), kit_short_name(weapon->definition_index));
		at += (size_t)snprintf(line + at, sizeof(line) - at, ",\"w\":%s,\"loaded\":%d,\"held\":%d,\"heat\":%.4f,\"age\":%.4f,\"state\":%d,\"fired\":%ld,\"t\":[",
			name, (int)weapon->weapon.magazines[0].rounds_loaded, (int)weapon->weapon.magazines[0].rounds_total, weapon->weapon.heat,
			weapon->weapon.age, (int)weapon->weapon.state, weapon->weapon.game_time_last_fired);
		for (k = 0; k < 2; k++)
		{
			struct weapon_trigger const *trigger = &weapon->weapon.triggers[k];

			at += (size_t)snprintf(line + at, sizeof(line) - at, "%s[%d,%d,%.3f,%.4f]", k ? "," : "", (int)trigger->state,
				(int)trigger->idle_ticks, trigger->rate_of_fire, trigger->error);
		}
		at += (size_t)snprintf(line + at, sizeof(line) - at, "],\"mag\":[%d,%d]", (int)weapon->weapon.magazines[0].state,
			(int)weapon->weapon.magazines[0].state_timer);
	}
	/* (the rounds that left a weapon of his since the last line) */
	at += (size_t)snprintf(line + at, sizeof(line) - at, ",\"new\":[");
	for (k = 0; k < kit_record.made_count && at < sizeof(line) - KIT_RECORD_ROUND_ROOM; k++)
	{
		kit_json_string(name, sizeof(name), kit_short_name(kit_record.made[k].definition));
		at += (size_t)snprintf(line + at, sizeof(line) - at, "%s[%s,%.2f,%.3f,%.2f,%.2f,%.2f]", k ? "," : "", name,
			kit_record.made[k].speed, kit_record.made[k].angle, kit_record.made[k].at.x, kit_record.made[k].at.y, kit_record.made[k].at.z);
	}
	kit_record.made_count = 0;
	at += (size_t)snprintf(line + at, sizeof(line) - at, "]");
	if (target)
	{
		at += (size_t)snprintf(line + at, sizeof(line) - at, ",\"tgt\":[%.3f,%.3f,%s]",
			target->object.shield_vitality * target->object.maximum_shield_vitality,
			target->object.body_vitality * target->object.maximum_body_vitality,
			TEST_FLAG(target->object.damage_flags, _object_dead_bit) ? "true" : "false");
	}
	snprintf(line + at, sizeof(line) - at, "}");
	kit_emit(line);
}

/* (h2_spec_play.c, the end of each game tick) the record's line */
void play_kit_tick(void)
{
	long now;

	if (!kit.on || !halo2_mode_active() || !kit_in_level() || !game_in_progress())
		return;
	now = (long)game_time_get();
	/* (the pad the next tick reads: set at the end of this one) */
	if (kit.active == _kit_tap && !kit_record.tap_over)
	{
		long period = MAX(kit_record.tap_on + kit_record.tap_off, 1), from;

		if (kit_record.tap_first == NONE)
		{
			kit_record.tap_first = now + 1;
			kit_event("tap", "first press in tick %ld", kit_record.tap_first);
		}
		from = now + 1 - kit_record.tap_first;
		if (from / period >= kit_record.tap_count)
		{
			kit_record.tap_pad = 0;
			kit_record.tap_over = TRUE;
		}
		else
			kit_record.tap_pad = from % period < kit_record.tap_on ? kit_record.tap_buttons : 0;
	}
	if (!kit_record.on)
		return;
	if (now == kit_record.last_tick)
		return;
	kit_record.last_tick = now;
	kit_record_line(now);
}

static void kit_begin(char const *command)
{
	struct player_datum *player;
	long unit = kit_unit(&player);
	long now = game_in_progress() ? (long)game_time_get() : 0;
	char word[32] = "", rest[KIT_COMMAND] = "";
	real x, y, z, timeout = 0.0f;

	/* ("?" before a command: a question - "?give flamethrower" -, its "no" reported as "no", not as a failure) */
	kit.question = command[0] == '?';
	command += kit.question;
	snprintf(kit.active_text, sizeof(kit.active_text), "%s", command);
	kit.started_ms = system_milliseconds();
	kit.started_tick = now;
	kit.active = _kit_none;
	sscanf(command, "%31s %199[^\n]", word, rest);
	if (!strcmp(word, "state"))
	{
		kit.state_asked = TRUE;
		return;
	}
	if (!strcmp(word, "log"))
	{
		kit_event("log", "%s", rest);
		return;
	}
	if (word[0] == '@')
	{
		/* (a test command passed on: the equipment's, the props', the aim's; else the test commands' own list) */
		if (!strncmp(command, "@equip", 6))
			h3_equipment_test_command(command);
		else if (!strncmp(command, "@props", 6))
			ragdolls_props_test_command(command + 6);
		else if (!strncmp(command, "@aim ", 5))
			player_control_aim_test_command(command + 5);
		else
			h2_range_inject(command, 0);
		kit.active = _kit_wait;
		kit_done(TRUE, "passed on");
		return;
	}
	kit.active = _kit_wait;
	if (!strcmp(word, "wait"))
	{
		char what[32] = "";

		sscanf(rest, "%31s %f", what, &timeout);
		kit.wait_kind = !strcmp(what, "loaded") ? _kit_wait_loaded : !strcmp(what, "spawned") ? _kit_wait_spawned :
			!strcmp(what, "menu") ? _kit_wait_menu : !strcmp(what, "cinematic_end") ? _kit_wait_cinematic_end :
			!strcmp(what, "ingame") ? _kit_wait_ingame : _kit_wait_time;
		if (kit.wait_kind == _kit_wait_time)
			kit.deadline_ms = kit.started_ms + (unsigned long)(atof(what) * 1000.0);
		else
			kit.deadline_ms = kit.started_ms + (unsigned long)((timeout > 0.0f ? timeout : 120.0f) * 1000.0f);
		return;
	}
	if (!strcmp(word, "menu"))
	{
		struct play_kit_menu menu;
		char const *which = "";
		char what[32] = "", text[96] = "", rows[1200];

		sscanf(rest, "%31s %95[^\n]", what, text);
		if (!strcmp(what, "list") || !strcmp(what, "back"))
		{
			if (!kit_menu_read(&menu, !strcmp(what, "back") ? PLAY_KIT_MENU_BACK : PLAY_KIT_MENU_READ, &which))
				kit_done(FALSE, "no menu of this kit's is up");
			else
			{
				kit_menu_rows_text(&menu, rows, sizeof(rows));
				kit_done(TRUE, "%s, screen %s: %s", which, menu.screen, rows);
			}
			return;
		}
		if (!strcmp(what, "wait"))
		{
			char *last = strrchr(text, ' ');

			timeout = 30.0f;
			if (last && last[1] && strspn(last + 1, "0123456789.") == strlen(last + 1))
			{
				timeout = (real)atof(last + 1);
				*last = 0;
			}
			kit.active = _kit_menu_wait;
		}
		else if (!strcmp(what, "select"))
		{
			timeout = 8.0f;
			kit.active = _kit_menu_select;
		}
		else
		{
			kit_done(FALSE, "menu list | select TEXT | back | wait TEXT [TIMEOUT]");
			return;
		}
		snprintf(kit.text, sizeof(kit.text), "%s", text);
		kit.deadline_ms = kit.started_ms + (unsigned long)(timeout * 1000.0f);
		return;
	}
	if (!strcmp(word, "sound"))
	{
		if (!strncmp(rest, "start", 5))
		{
			if (!kit_sound.path[0])
				kit_done(FALSE, "debug.play_kit_sound names no file");
			else
			{
				kit_sound.open = 1;
				kit_done(TRUE, "to %s", kit_sound.path);
			}
		}
		else
		{
			kit_sound.open = 0;
			kit_done(TRUE, "%lu frames kept", kit_sound.frames);
		}
		return;
	}
	if (!strcmp(word, "quit"))
	{
		/* (the game left as the test commands' @exit leaves it, the kit's files whole first) */
		kit_done(TRUE, "");
		pthread_mutex_lock(&kit_sound.lock);
		kit_sound.open = 0;
		if (kit_sound.file)
		{
			kit_wav_header(kit_sound.file, kit_sound.frames, kit_sound.channels, kit_sound.rate);
			fclose(kit_sound.file);
			kit_sound.file = NULL;
		}
		pthread_mutex_unlock(&kit_sound.lock);
		if (kit.state_file)
			fclose(kit.state_file);
		exit(EXIT_SUCCESS);
	}
	if (!strcmp(word, "shot"))
	{
		snprintf(halo_screenshot_name, sizeof(halo_screenshot_name), "%s", rest[0] ? rest : "kit");
		kit_done(TRUE, "");
		return;
	}
	if (!strcmp(word, "key"))
	{
		/* (a keyboard key by name, held MS: the keystrokes the menus, the pause screen and the text boxes read. The pad
		command plays the game itself) */
		char name[32] = "";
		float ms = 120.0f;

		sscanf(rest, "%31s %f", name, &ms);
		kit.key_code = kit_key_named(name);
		if (!kit.key_code)
		{
			kit_done(FALSE, "no key named %s (return escape tab space backspace delete up down left right a-z 0-9 f1-f12)", name);
			return;
		}
		kit_key(kit.key_code, TRUE);
		kit.deadline_ms = kit.started_ms + (unsigned long)ms;
		kit.active = _kit_key;
		return;
	}
	if (!strcmp(word, "pad"))
	{
		char names[64] = "none";
		float ms = 150.0f;

		kit.pad_sticks[0] = kit.pad_sticks[1] = kit.pad_sticks[2] = kit.pad_sticks[3] = 0.0f;
		sscanf(rest, "%63s %f %f %f %f %f", names, &ms, &kit.pad_sticks[0], &kit.pad_sticks[1], &kit.pad_sticks[2], &kit.pad_sticks[3]);
		kit.pad_buttons = kit_buttons_named(names);
		kit.deadline_ms = kit.started_ms + (unsigned long)ms;
		kit.active = _kit_pad;
		return;
	}
	if (!strcmp(word, "sturdy"))
	{
		/* (his own health and shield put back to full every pass: the bots stay mortal, as the engine's deathless
		switch - every player's - does not leave them) */
		kit.sturdy = strcmp(rest, "off") != 0;
		kit.hurt = FALSE;
		kit_done(TRUE, "%s", kit.sturdy ? "on" : "off");
		return;
	}
	if (!strcmp(word, "deathless"))
	{
		/* (the engine's own switch: he takes the damage and does not die, so a long script is not cut short by the bots) */
		hs_compile_and_evaluate(!strcmp(rest, "off") ? "cheat_deathless_player 0" : "cheat_deathless_player 1");
		kit_done(TRUE, "%s", !strcmp(rest, "off") ? "off" : "on");
		return;
	}
	if (!strcmp(word, "tags"))
	{
		/* (what a script can name here: the loaded vehicle, weapon, equipment, scenery, crate and biped tags with TEXT in the name) */
		static unsigned long const groups[] = { 'vehi', 'weap', 'eqip', 'scen', 'bipd', 'bloc' };
		char found[300] = "";
		size_t at = 0;
		short g, count = 0;

		for (g = 0; g < NUMBEROF(groups); g++)
		{
			struct tag_iterator tags;
			long tag_index;

			tag_iterator_new(&tags, groups[g]);
			while ((tag_index = tag_iterator_next(&tags)) != NONE)
			{
				if (!strstr(tag_get_name(tag_index), rest))
					continue;
				count++;
				if (at + strlen(kit_short_name(tag_index)) + 2 < sizeof(found))
					at += (size_t)snprintf(found + at, sizeof(found) - at, "%s%s", at ? " " : "", kit_short_name(tag_index));
			}
		}
		if (halo3_mode_active())
		{
			/* (and the level's own crates of that name, by kind, once each) */
			struct object_iterator iterator;
			char const *last = NULL;

			object_iterator_new(&iterator, _object_mask_scenery, 0);
			while (object_iterator_next(&iterator))
			{
				char const *crate = h3_objphys_object_name(iterator.index);
				char const *leaf = crate && strrchr(crate, '\\') ? strrchr(crate, '\\') + 1 : crate;

				if (!crate || !strstr(crate, rest) || crate == last || (leaf && strstr(found, leaf)))
					continue;
				last = crate;
				count++;
				if (at + strlen(leaf) + 10 < sizeof(found))
					at += (size_t)snprintf(found + at, sizeof(found) - at, "%scrate:%s", at ? " " : "", leaf);
			}
		}
		kit_done(count > 0, "%d: %s", (int)count, found);
		return;
	}
	if (!strcmp(word, "skip"))
	{
		/* (the cinematic playing skipped, as the player's button skips it) */
		if (!kit_cinematic_on())
			kit_done(FALSE, "no cinematic is playing");
		else if (halo2_mode_game() == 3 ? !h3_cinematic_skip() : !cinematic_can_be_skipped())
			kit_done(FALSE, "this one cannot be skipped");
		else
		{
			if (halo2_mode_game() != 3)
				cinematic_skip_start();
			kit_done(TRUE, "");
		}
		return;
	}
	/* (everything after this needs him alive in a level) */
	if (unit == NONE)
	{
		kit_done(FALSE, "no living player in a level");
		return;
	}
	if (!strcmp(word, "warp"))
	{
		/* (put somewhere at once - under a map, into a kill volume, onto a lift -: "warp X Y Z" or "warp by DX DY DZ") */
		real_point3d at;
		boolean by = sscanf(rest, "by %f %f %f", &x, &y, &z) == 3;

		object_get_origin(unit, &at);
		if (!by && sscanf(rest, "%f %f %f", &x, &y, &z) != 3)
			kit_done(FALSE, "warp X Y Z, or warp by DX DY DZ");
		else if (object_get(unit)->object.parent_object_index != NONE)
			kit_done(FALSE, "he is in a seat: exit first");
		else
		{
			at.x = by ? at.x + x : x, at.y = by ? at.y + y : y, at.z = by ? at.z + z : z;
			kit.warped = TRUE;
			object_set_position(unit, &at, NULL, NULL);
			kit_done(TRUE, "at %.1f %.1f %.1f", at.x, at.y, at.z);
		}
		return;
	}
	if (!strcmp(word, "look") || !strcmp(word, "turn"))
	{
		struct player_control *control = player_control_get(0);
		real_point3d eye, at;
		real yaw, pitch;
		char name[96] = "";
		real rise = 0.0f;

		unit_get_head_position(unit, &eye);
		if (!strcmp(word, "turn"))
			control->desired_angles.yaw += (real)atof(rest) * _pi / 180.0f;
		else if (sscanf(rest, "at object %95s %f", name, &rise) >= 1)
		{
			/* (the middle of the nearest living object so named, RISE above it: a target's chest, not its head) */
			long target = kit_nearest_object(unit, name, ~0UL, NULL);

			if (target == NONE)
			{
				kit_done(FALSE, "no object with \"%s\" in its tag's name in the level", name);
				return;
			}
			at = object_get(target)->object.bounding_sphere_center;
			control->desired_angles.yaw = (real)atan2(at.y - eye.y, at.x - eye.x);
			control->desired_angles.pitch = (real)atan2(at.z + rise - eye.z, sqrt((at.x - eye.x) * (at.x - eye.x) + (at.y - eye.y) * (at.y - eye.y)));
		}
		else if (sscanf(rest, "at %f %f %f", &x, &y, &z) == 3 || (!strncmp(rest, "at enemy", 8) && kit_nearest_enemy(unit, FALSE, 400.0f, &at) != NONE &&
			((x = at.x), (y = at.y), (z = at.z), TRUE)))
		{
			control->desired_angles.yaw = (real)atan2(y - eye.y, x - eye.x);
			control->desired_angles.pitch = (real)atan2(z - eye.z, sqrt((x - eye.x) * (x - eye.x) + (y - eye.y) * (y - eye.y)));
		}
		else if (sscanf(rest, "%f %f", &yaw, &pitch) == 2)
		{
			control->desired_angles.yaw = yaw * _pi / 180.0f;
			control->desired_angles.pitch = pitch * _pi / 180.0f;
		}
		else
		{
			kit_done(FALSE, "look YAW PITCH | look at enemy | look at X Y Z | look at object NAME [RISE] | turn DEGREES (or no enemy)");
			return;
		}
		while (control->desired_angles.yaw < 0.0f)
			control->desired_angles.yaw += 2.0f * _pi;
		while (control->desired_angles.yaw >= 2.0f * _pi)
			control->desired_angles.yaw -= 2.0f * _pi;
		kit_done(TRUE, "yaw %.1f pitch %.1f", control->desired_angles.yaw * 180.0f / _pi, control->desired_angles.pitch * 180.0f / _pi);
		return;
	}
	if (!strcmp(word, "goto") || !strcmp(word, "drive"))
	{
		char what[96] = "";

		kit.driving = !strcmp(word, "drive");
		timeout = 90.0f;
		kit.goal_object = NONE;
		if (sscanf(rest, "%f %f %f %f", &x, &y, &z, &timeout) >= 3)
		{
			kit.goal_kind = _kit_goal_point;
			kit.goal.x = x, kit.goal.y = y, kit.goal.z = z;
		}
		else
		{
			sscanf(rest, "%95s %f", what, &timeout);
			if (!strcmp(what, "enemy"))
				kit.goal_kind = _kit_goal_enemy;
			else if (!strcmp(what, "made"))
			{
				/* (the first object the last observe saw appear near him: the equipment he put down) */
				kit.goal_kind = _kit_goal_object;
				kit.goal_object = kit.observe_first != NONE && object_try_and_get(kit.observe_first) ? kit.observe_first : kit.deploy_made;
				if (kit.goal_object == NONE || !object_try_and_get(kit.goal_object))
				{
					kit_done(FALSE, "no path (neither the last deploy nor the last observe saw a new object, or it is gone)");
					return;
				}
			}
			else if (!strcmp(what, "objective") || !strcmp(what, "flag"))
				kit.goal_kind = _kit_goal_objective;
			else
			{
				char const *name = strchr(what, ':') ? strchr(what, ':') + 1 : "";
				unsigned long mask = !strncmp(what, "vehicle", 7) ? _object_mask_vehicle : !strncmp(what, "weapon", 6) ? _object_mask_weapon :
					!strncmp(what, "object", 6) ? ~0UL : 0;

				kit.goal_kind = _kit_goal_object;
				kit.goal_object = mask ? kit_nearest_object(unit, name, mask, NULL) : NONE;
				if (kit.goal_object == NONE)
				{
					kit_done(FALSE, mask ? "no path (no such object in the level: %s)" :
						"goto X Y Z | enemy | objective | vehicle[:NAME] | weapon[:NAME] | object:NAME [TIMEOUT] (%s)", what);
					return;
				}
			}
		}
		if (kit.driving && object_get(unit)->object.parent_object_index == NONE)
		{
			kit_done(FALSE, "not in a vehicle");
			return;
		}
		kit_walk_begin(unit, now);
		kit.deadline_ms = kit.started_ms + (unsigned long)(timeout * 1000.0f);
		kit.active = _kit_goto;
		return;
	}
	if (!strcmp(word, "fight"))
	{
		struct unit_datum *own = unit_get(unit);

		timeout = (real)atof(rest);
		kit.aim_only = strstr(rest, "aimonly") != NULL;
		kit.passive = strstr(rest, "watch") != NULL;
		kit.stand = strstr(rest, "stand") != NULL;
		kit.target = NONE;
		kit.shots = kit.kills = kit.deaths = kit.melees = kit.grenades_thrown = kit.swaps = 0;
		kit.dealt = kit.taken = 0.0f;
		kit.kind_count = 0;
		kit.own_vitality = kit_vitality(unit);
		kit.loaded_before = own->unit.current_weapon_index >= 0 && own->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT &&
			weapon_try_and_get(own->unit.weapon_object_indices[own->unit.current_weapon_index]) ?
			weapon_try_and_get(own->unit.weapon_object_indices[own->unit.current_weapon_index])->weapon.magazines[0].rounds_loaded : 0;
		kit.kills_before = player->statistics.kills[0];
		kit.grenade_tick = now - 6 * 30;
		kit.swap_tick = kit.melee_tick = now - 60;
		kit_walk_begin(unit, now);
		kit.deadline_ms = kit.started_ms + (unsigned long)((timeout > 0.0f ? timeout : 20.0f) * 1000.0f);
		kit.active = _kit_fight;
		return;
	}
	if (!strcmp(word, "give"))
	{
		static unsigned long const groups[] = { 'weap' };
		long definition = kit_tag_named(rest, groups, 1), weapon;
		real_point3d here;

		if (definition == NONE)
		{
			kit_done(FALSE, "no weapon tag has \"%s\" in its name here", rest);
			return;
		}
		object_get_origin(unit, &here);
		{
			/* (two held already: the one not in his hands is let go and removed, so the new one has a place) */
			struct unit_datum *own = unit_get(unit);
			short held = 0, k, other = NONE;

			for (k = 0; k < MAXIMUM_WEAPONS_PER_UNIT; k++)
			{
				if (own->unit.weapon_object_indices[k] == NONE)
					continue;
				held++;
				if (k != own->unit.current_weapon_index)
					other = k;
			}
			if (held >= 2 && other != NONE)
			{
				long spare = own->unit.weapon_object_indices[other];

				if (unit_drop_weapon(unit, spare))
					object_delete(spare);
			}
		}
		weapon = kit_make(definition, &here, 0.0f);
		if (weapon != NONE && unit_add_weapon_to_inventory(unit, weapon, _unit_add_weapon_normal))
		{
			/* (and brought to his hands with the switch button, as a player would: the command ends when it is the
			weapon he holds) */
			kit.given = weapon;
			snprintf(kit.text, sizeof(kit.text), "%s", tag_get_name(definition));
			kit.deadline_ms = kit.started_ms + 5000;
			kit.active = _kit_give;
		}
		else
			kit_done(FALSE, "%s made but not taken (two weapons held already, or the unit cannot use it)", tag_get_name(definition));
		return;
	}
	if (!strcmp(word, "spawn") || !strcmp(word, "vehicle"))
	{
		static unsigned long const any[] = { 'vehi', 'weap', 'eqip', 'scen', 'bipd', 'bloc' };
		static unsigned long const vehicles[] = { 'vehi' };
		boolean vehicle = !strcmp(word, "vehicle");
		char name[96] = "", seat_name[32] = "";
		real_point3d at;
		real distance = 4.0f, yaw = 0.0f;
		long definition, made;
		short spawn_turned = 0;

		if (vehicle)
			sscanf(rest, "%95s %31s", name, seat_name);
		else if (sscanf(rest, "%95s ahead %f", name, &distance) < 1)
			name[0] = 0;
		definition = kit_tag_named(name, vehicle ? vehicles : any, (short)(vehicle ? 1 : NUMBEROF(any)));
		if (definition == NONE)
		{
			kit_done(FALSE, "no %s tag has \"%s\" in its name here", vehicle ? "vehicle" : "vehicle, weapon, equipment, scenery, crate or biped", name);
			return;
		}
		if (vehicle && object_get(unit)->object.parent_object_index != NONE)
		{
			kit_done(FALSE, "he is in a seat: exit first");
			return;
		}
		kit_point_ahead(unit, distance, &at, &yaw);
		if (!vehicle && sscanf(rest, "%*s %f %f %f", &x, &y, &z) == 3)
			at.x = x, at.y = y, at.z = z;
		else if (!vehicle && kit_ground_under(unit, &at, 1.5f) < 0.0f)
		{
			/* (no floor there - a ledge's drop ahead of him -: the same distance to a side, the first way round that
			has a floor near his feet's height) */
			real_point3d here, side;
			short step;

			object_get_origin(unit, &here);
			for (step = 1; step < 12; step++)
			{
				real angle = (real)((step + 1) / 2) * (step % 2 ? 1.0f : -1.0f) * _pi / 6.0f;
				real c = (real)cos(angle), sn = (real)sin(angle);

				side = here;
				side.x += (at.x - here.x) * c - (at.y - here.y) * sn, side.y += (at.x - here.x) * sn + (at.y - here.y) * c, side.z = at.z;
				if (kit_ground_under(unit, &side, 1.5f) >= 0.0f)
				{
					at = side;
					spawn_turned = (short)((step + 1) / 2 * 30 * (step % 2 ? 1 : -1));
					break;
				}
			}
		}
		at.z += vehicle ? 0.6f : 0.3f;
		made = kit_make(definition, &at, yaw);
		if (made == NONE)
			kit_done(FALSE, "%s not made at %.1f %.1f %.1f", tag_get_name(definition), at.x, at.y, at.z);
		else if (vehicle)
		{
			short seat = kit_seat_named(made, seat_name);

			if (seat != NONE && unit_enter_seat(unit, made, seat))
				kit_done(TRUE, "%s %08lx made and seat %d entered", tag_get_name(definition), (unsigned long)made, (int)seat);
			else
				kit_done(FALSE, "%s %08lx made at %.1f %.1f %.1f, seat \"%s\" (%d) not entered", tag_get_name(definition), (unsigned long)made,
					at.x, at.y, at.z, seat_name, (int)seat);
		}
		else
		{
			kit.last_made = made;
			if (spawn_turned)
				kit_done(TRUE, "%s %08lx at %.1f %.1f %.1f (no floor ahead: %d degrees to his side)", tag_get_name(definition), (unsigned long)made,
					at.x, at.y, at.z, (int)spawn_turned);
			else
				kit_done(TRUE, "%s %08lx at %.1f %.1f %.1f", tag_get_name(definition), (unsigned long)made, at.x, at.y, at.z);
		}
		return;
	}
	if (!strcmp(word, "remove"))
	{
		/* (a test's own object taken away again: the one the last spawn made) */
		if (strcmp(rest, "last") || kit.last_made == NONE || !object_try_and_get(kit.last_made))
			kit_done(FALSE, strcmp(rest, "last") ? "remove last" : "the last spawned object is gone already");
		else
		{
			object_delete(kit.last_made);
			kit.last_made = NONE;
			kit_done(TRUE, "removed");
		}
		return;
	}
	if (!strcmp(word, "enter"))
	{
		char name[96] = "", seat_name[32] = "", third[16] = "";

		if (object_get(unit)->object.parent_object_index != NONE)
		{
			kit_done(FALSE, "he is in a seat: exit first");
			return;
		}
		sscanf(rest, "%95s %31s %15s", name, seat_name, third);
		kit.force = !strcmp(name, "force") || !strcmp(seat_name, "force") || !strcmp(third, "force");
		if (!strcmp(name, "force"))
			name[0] = 0;
		if (!strcmp(seat_name, "force"))
			seat_name[0] = 0;
		kit.goal_object = kit_nearest_object(unit, name, _object_mask_vehicle, NULL);
		if (kit.goal_object == NONE)
		{
			kit_done(FALSE, "no vehicle with \"%s\" in its tag's name in the level", name);
			return;
		}
		kit.seat = kit_seat_named(kit.goal_object, seat_name);
		if (kit.seat == NONE)
		{
			kit_done(FALSE, "%s has no seat \"%s\" (%d seats)", tag_get_name(object_get(kit.goal_object)->definition_index), seat_name,
				(int)unit_definition_get(object_get(kit.goal_object)->definition_index)->unit.seats.count);
			return;
		}
		{
			struct unit_seat *asked = TAG_BLOCK_GET_ELEMENT(&unit_definition_get(object_get(kit.goal_object)->definition_index)->unit.seats, kit.seat, struct unit_seat);

			if (unit_seat_boarding_target(kit.goal_object, kit.seat) != NONE || strstr(asked->label, "board"))
			{
				kit_done(FALSE, "%s has no seat to sit in at %d (\"%s\" is a boarder's place: hijack tries it)",
					tag_get_name(object_get(kit.goal_object)->definition_index), (int)kit.seat, asked->label);
				return;
			}
		}
		kit.goal_kind = _kit_goal_point;
		kit.driving = FALSE;
		kit.press_tick = NONE;
		kit.face_tick = NONE;
		kit.enter_offer = kit.enter_offer_state = NONE;
		kit.enter_round = 0;
		kit.enter_entrances[0] = 0;
		kit.forced = kit.tapped = FALSE;
		kit_walk_begin(unit, now);
		kit.deadline_ms = kit.started_ms + 60000;
		kit.active = _kit_enter;
		return;
	}
	if (!strcmp(word, "exit"))
	{
		if (object_get(unit)->object.parent_object_index == NONE)
			kit_done(FALSE, "not in a vehicle");
		else
		{
			kit.vehicle_before = object_get(unit)->object.parent_object_index;
			kit.exit_force = strstr(rest, "force") != NULL;
			kit.press_tick = NONE;
			kit.ram_speed = 99.0f;
			object_get_origin(kit.vehicle_before, &kit.exit_here);
			kit.deadline_ms = kit.started_ms + 9000;
			kit.active = _kit_exit;
		}
		return;
	}
	if (!strcmp(word, "flip"))
	{
		/* (the nearest vehicle NAME put on its roof where it stands, then the action button held beside it: the game's
		own flip has to right it) */
		real_point3d at, here;
		real_vector3d forward, up;

		kit.goal_object = kit_nearest_object(unit, rest, _object_mask_vehicle, &at);
		object_get_origin(unit, &here);
		if (kit.goal_object == NONE || object_get(unit)->object.parent_object_index != NONE)
			kit_done(FALSE, kit.goal_object == NONE ? "no vehicle with \"%s\" in its tag's name in the level" : "he is in a seat: exit first", rest);
		else if (kit_distance2d(&at, &here) > 6.0f)
			kit_done(FALSE, "%s is %.1f units away: goto vehicle first", tag_get_name(object_get(kit.goal_object)->definition_index), kit_distance2d(&at, &here));
		else
		{
			object_get_orientation(kit.goal_object, &forward, &up);
			up.i = -up.i, up.j = -up.j, up.k = -up.k;
			at.z += 1.0f;
			object_set_position(kit.goal_object, &at, &forward, &up);
			snprintf(kit.text, sizeof(kit.text), "%s", tag_get_name(object_get(kit.goal_object)->definition_index));
			kit.deadline_ms = kit.started_ms + 12000;
			kit.active = _kit_flip;
		}
		return;
	}
	if (!strcmp(word, "deploy"))
	{
		char const *carried;

		if (rest[0])
		{
			char give[160];

			snprintf(give, sizeof(give), "@equip give %ld %s", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(local_player_get_player_index(0)), rest);
			h3_equipment_test_command(give);
			if (halo3_mode_active() && !h3_equipment_carried(0) && strchr(rest, '_'))
			{
				/* (the pickups' names run the words together: "bubbleshield_equipment") */
				char joined[96];
				size_t in, out = 0;

				for (in = 0; rest[in] && out + 1 < sizeof(joined); in++)
				{
					if (rest[in] != '_')
						joined[out++] = rest[in];
				}
				joined[out] = 0;
				snprintf(give, sizeof(give), "@equip give %ld %s", (long)DATUM_INDEX_TO_ABSOLUTE_INDEX(local_player_get_player_index(0)), joined);
				h3_equipment_test_command(give);
			}
		}
		carried = halo3_mode_active() ? h3_equipment_carried(0) : NULL;
		if (!carried)
		{
			kit_done(FALSE, halo3_mode_active() ? "he carries no equipment" : "equipment is Halo 3's");
			return;
		}
		snprintf(kit.carried_before, sizeof(kit.carried_before), "%s", carried);
		kit.observe_new[0] = 0;
		kit.observe_first = kit.deploy_made = kit.deploy_used_tick = NONE;
		if (unit != NONE)
			kit_observe_new(unit, TRUE);
		kit.deadline_ms = kit.started_ms + 3000;
		kit.active = _kit_deploy;
		return;
	}
	if (!strcmp(word, "shoot"))
	{
		char name[96] = "";

		timeout = 10.0f;
		sscanf(rest, "%95s %f", name, &timeout);
		kit.target = !strcmp(name, "enemy") ? kit_nearest_enemy(unit, TRUE, KIT_FIGHT_RANGE, NULL) : kit_nearest_object(unit, name, ~0UL, NULL);
		if (kit.target == NONE && !strcmp(name, "enemy"))
			kit.target = kit_nearest_enemy(unit, FALSE, 400.0f, NULL);
		if (kit.target == NONE)
		{
			kit_done(FALSE, "no object with \"%s\" in its tag's name in the level", name);
			return;
		}
		kit.shoot_dealt = 0.0f;
		kit.shoot_lowest = kit.shoot_last = kit_vitality(kit.target);
		kit.shoot_unseen = 0;
		object_get_origin(kit.target, &kit.shoot_from);
		/* (objects watched: the thing shot is where a blast would be) */
		if (kit.tracked_count > 0 && !(FLAG(object_get(kit.target)->object.type) & _object_mask_biped))
			kit.track_blast = kit.shoot_from, kit.track_blast_set = TRUE;
		kit.shoot_vitality = kit_vitality(kit.target);
		snprintf(kit.text, sizeof(kit.text), "%s", (FLAG(object_get(kit.target)->object.type) & _object_mask_biped) ?
			tag_get_name(object_get(kit.target)->definition_index) : kit_object_label(kit.target));
		kit.shots = 0;
		kit.shots_base = kit_record.shots_made;
		kit.shots_rounds = kit.magazine_shots = 0;
		kit.loaded_before = -1;
		kit.deadline_ms = kit.started_ms + (unsigned long)(timeout * 1000.0f);
		kit.active = _kit_shoot;
		return;
	}
	if (!strcmp(word, "hurt"))
	{
		/* (a test's setup: his shield set to a part of full, his body left - what a regenerator or a recharge then does
		with it is the game's) */
		struct object_datum *own = object_get(unit);
		real part = (real)atof(rest);

		long collision_model_index = object_definition_get(own->definition_index)->object.collision_model.index;
		struct collision_model *collision_model = collision_model_index != NONE ? collision_model_definition_get(collision_model_index) : NULL;

		own->object.shield_vitality = PIN(part, 0.0f, 1.0f);
		/* (and the wait a hit starts before the shield refills: his collision model's stun time, as damage sets it) */
		if (collision_model)
			own->object.shield_stun_ticks = (short)(collision_model->resistance.shield_stun_time * 30.0f);
		kit.hurt = TRUE;
		kit_done(TRUE, "shield at %.2f of %.0f, body %.2f, the refill's wait %d ticks", own->object.shield_vitality, own->object.maximum_shield_vitality,
			own->object.body_vitality, (int)own->object.shield_stun_ticks);
		return;
	}
	if (!strcmp(word, "encounter"))
	{
		/* (a Halo 3 mission: its next enemy squad not in play yet placed as its script would place it, and the player stood
		beside it - a fight set up by force, said so in the answer: what is tested is the fight, not the way to it) */
		char const *name = "";
		long count = 0;
		real_point3d here, at;

		object_get_origin(unit, &here);
		if (halo2_mode_game() != 3)
			kit_done(FALSE, "a Halo 3 mission's command");
		else if (object_get(unit)->object.parent_object_index != NONE)
			kit_done(FALSE, "he is in a seat: exit first");
		else if (kit_cinematic_on())
			kit_done(FALSE, "a cinematic is playing: skip it or wait cinematic_end first");
		else if (!h3_campaign_test_place_enemy(&here.x, &name, &count, &at.x))
			kit_done(FALSE, "no enemy squad left that the scripts place and whose ground is loaded");
		else
		{
			real distance = (real)sqrt((at.x - here.x) * (at.x - here.x) + (at.y - here.y) * (at.y - here.y) + (at.z - here.z) * (at.z - here.z));
			real_point3d stand = at;

			/* (within 40 units he walks and fights from where he is; further, stood 2 units from the squad's nearest member) */
			if (distance > 40.0f)
			{
				stand.x += 2.0f * (here.x - at.x) / distance, stand.y += 2.0f * (here.y - at.y) / distance, stand.z += 0.4f;
				kit.warped = TRUE;
				object_set_position(unit, &stand, NULL, NULL);
			}
			kit_done(TRUE, "squad %s placed by force, %ld of them, nearest at %.1f %.1f %.1f, %.1f units away%s", name, count, at.x, at.y, at.z,
				distance, distance > 40.0f ? ": he was stood beside it" : "");
		}
		return;
	}
	if (!strcmp(word, "probe"))
	{
		/* (what a line from his eye along his aim meets first: the level, an object by its name, a bubble shield's surface) */
		struct player_control *control = player_control_get(0);
		struct collision_result collision;
		real_point3d eye, end;
		real_vector3d to;
		real reach = rest[0] ? (real)atof(rest) : 30.0f;
		boolean hit;

		unit_get_head_position(unit, &eye);
		to.i = (real)(cos(control->desired_angles.yaw) * cos(control->desired_angles.pitch)) * reach;
		to.j = (real)(sin(control->desired_angles.yaw) * cos(control->desired_angles.pitch)) * reach;
		to.k = (real)sin(control->desired_angles.pitch) * reach;
		end.x = eye.x + to.i, end.y = eye.y + to.j, end.z = eye.z + to.k;
		hit = collision_test_vector(KIT_GROUND_FLAGS | FLAG(_collision_test_objects_bipeds_bit), &eye, &to, unit, &collision);
		if (halo3_mode_active() && h3_equipment_projectile_line(&eye, &end, hit, &collision))
			kit_done(TRUE, "a bubble shield's surface at %.2f units", (real)sqrt(distance_squared3d(&eye, &collision.point)));
		else if (!hit)
			kit_done(TRUE, "nothing within %.0f units", reach);
		else if (collision.type == _collision_result_object && object_try_and_get(collision.object_index))
			kit_done(TRUE, "%s at %.2f units", kit_object_label(collision.object_index), (real)sqrt(distance_squared3d(&eye, &collision.point)));
		else
			kit_done(TRUE, "the level at %.2f units", (real)sqrt(distance_squared3d(&eye, &collision.point)));
		return;
	}
	if (!strcmp(word, "observe"))
	{
		/* (what happens to him and about him for some seconds, nothing pressed: his shield's and body's lowest and
		highest, when the shield began to rise and when it was full, the objects that appeared near, the enemies' health) */
		struct object_datum *own = object_get(unit);

		char other_name[64] = "";
		struct object_datum *other;

		timeout = (real)atof(rest);
		sscanf(rest, "%*s %63s", other_name);
		/* (another watched too: the nearest object so named - a dummy's shield beside a power drain) */
		kit.observe_other = other_name[0] ? kit_nearest_object(unit, other_name, ~0UL, NULL) : NONE;
		other = kit.observe_other != NONE ? object_try_and_get(kit.observe_other) : NULL;
		if (other)
		{
			snprintf(kit.observe_other_name, sizeof(kit.observe_other_name), "%s", kit_short_name(other->definition_index));
			kit.observe_other_shield[0] = kit.observe_other_shield[1] = kit.observe_other_shield[2] = other->object.shield_vitality;
			kit.observe_other_body[0] = kit.observe_other_body[1] = kit.observe_other_body[2] = other->object.body_vitality;
		}
		else
			kit.observe_other = NONE;
		kit.observe_shield_first = kit.observe_shield_low = kit.observe_shield_high = own->object.shield_vitality;
		kit.observe_body_first = kit.observe_body_low = own->object.body_vitality;
		kit.observe_rise_tick = kit.observe_full_tick = NONE;
		kit.observe_last_shield = own->object.shield_vitality;
		kit.observe_new[0] = 0;
		kit.observe_first = NONE;
		kit.observe_air = kit.air_events;
		kit.observe_teleports = kit.teleport_events;
		kit.observe_enemies = kit_enemies_vitality(unit, 10.0f, &kit.observe_enemy_count);
		kit.observe_enemies_low = kit.observe_enemies;
		kit_observe_new(unit, TRUE);
		kit.deadline_ms = kit.started_ms + (unsigned long)((timeout > 0.0f ? timeout : 5.0f) * 1000.0f);
		kit.active = _kit_observe;
		return;
	}
	if (!strcmp(word, "track"))
	{
		/* (objects watched from now while other commands run - "track start NAME|loose|dead|vehicles [RADIUS]" -, and
		"track report [SECONDS]": after that long, where each went, how fast at most, whether it came to rest, what is
		under it) */
		char what[16] = "", name[64] = "";
		real radius = 20.0f;

		sscanf(rest, "%15s %63s %f", what, name, &radius);
		if (!strcmp(what, "start"))
		{
			struct object_iterator iterator;
			struct object_datum *object;
			boolean loose = !strcmp(name, "loose"), dead = !strcmp(name, "dead"), vehicles = !strcmp(name, "vehicles");

			kit.tracked_count = 0;
			kit.track_blast_set = FALSE;
			kit.track_dead = dead;
			kit.track_radius = radius;
			kit.track_dead_tick = now;
			object_get_origin(unit, &kit.track_centre);
			object_iterator_new(&iterator, dead ? 0UL : vehicles ? _object_mask_vehicle : ~0UL, 0);
			while (!dead && (object = object_iterator_next(&iterator)) != NULL)
			{
				real_point3d origin;

				object_get_origin(iterator.index, &origin);
				if (iterator.index == unit || object->object.parent_object_index != NONE ||
					distance_squared3d(&origin, &kit.track_centre) > radius * radius)
					continue;
				/* (loose: a Halo 3 level's crates, a Halo 2 level's - its 'bloc' objects -, and the weapons and equipment
				lying about) */
				if (loose ? !((halo3_mode_active() && h3_objphys_object_name(iterator.index)) || tag_get_group_tag(object->definition_index) == 'bloc' ||
					(FLAG(object->object.type) & (_object_mask_weapon | _object_mask_equipment))) :
					!vehicles && !kit_object_named(iterator.index, object, name))
					continue;
				kit_track_add(iterator.index, now, FALSE);
			}
			if (dead)
			{
				/* (the bodies lying there already are not this watch's) */
				kit.track_old_count = 0;
				object_iterator_new(&iterator, _object_mask_biped, 0);
				while ((object = object_iterator_next(&iterator)) != NULL)
				{
					if (TEST_FLAG(object->object.damage_flags, _object_dead_bit) && kit.track_old_count < KIT_KNOWN)
						kit.track_old[kit.track_old_count++] = iterator.index;
				}
				kit_done(TRUE, "every biped that dies from now within %.0f units of %.1f %.1f %.1f (%d bodies lie in the level already)", radius,
					kit.track_centre.x, kit.track_centre.y, kit.track_centre.z, (int)kit.track_old_count);
			}
			else
				kit_done(kit.tracked_count > 0, "%d objects within %.0f units of %.1f %.1f %.1f", (int)kit.tracked_count, radius, kit.track_centre.x,
					kit.track_centre.y, kit.track_centre.z);
		}
		else if (!strcmp(what, "report"))
		{
			kit.deadline_ms = kit.started_ms + (unsigned long)(atof(name) * 1000.0);
			kit.active = _kit_track_report;
		}
		else
			kit_done(FALSE, "track start NAME|loose|dead|vehicles [RADIUS] | track report [SECONDS]");
		return;
	}
	if (!strcmp(word, "seat"))
	{
		/* (a test's setup, by force: "seat enemy NAME [SEAT]" puts the nearest enemy in such a vehicle - one made ahead
		when the level has none with that seat free -, so that a hijack or a ram has someone to meet) */
		static unsigned long const vehicles[] = { 'vehi' };
		char who[16] = "", name[96] = "", seat_name[32] = "";
		long enemy, vehicle, definition;
		real_point3d at;
		real yaw = 0.0f;
		short seat;

		sscanf(rest, "%15s %95s %31s", who, name, seat_name);
		kit_enemy_on_foot = TRUE;
		enemy = !strcmp(who, "enemy") ? kit_nearest_enemy(unit, FALSE, 400.0f, NULL) : NONE;
		kit_enemy_on_foot = FALSE;
		if (enemy == NONE)
		{
			kit_done(FALSE, "seat enemy NAME [SEAT]: no living enemy on foot");
			return;
		}
		vehicle = kit_nearest_object(unit, name, _object_mask_vehicle, NULL);
		seat = vehicle != NONE ? kit_seat_named(vehicle, seat_name) : NONE;
		if (vehicle == NONE || seat == NONE || unit_seat_filled(vehicle, seat))
		{
			definition = kit_tag_named(name, vehicles, 1);
			if (definition == NONE)
			{
				kit_done(FALSE, "no vehicle tag has \"%s\" in its name here", name);
				return;
			}
			kit_point_ahead(unit, 7.0f, &at, &yaw);
			at.z += 0.6f;
			vehicle = kit_make(definition, &at, yaw);
			seat = vehicle != NONE ? kit_seat_named(vehicle, seat_name) : NONE;
		}
		if (vehicle != NONE && seat != NONE && unit_enter_seat(enemy, vehicle, seat))
			kit_done(TRUE, "%s %08lx in seat %d of %s %08lx (by force)", kit_short_name(object_get(enemy)->definition_index), (unsigned long)enemy, (int)seat,
				tag_get_name(object_get(vehicle)->definition_index), (unsigned long)vehicle);
		else
			kit_done(FALSE, "the enemy not seated (vehicle %08lx, seat %d)", (unsigned long)vehicle, (int)seat);
		return;
	}
	if (!strcmp(word, "hijack"))
	{
		/* (walks to the nearest vehicle with an enemy in it and holds the action button at it, as a player boards) */
		char name[96] = "";

		timeout = 25.0f;
		sscanf(rest, "%95s %f", name, &timeout);
		if (name[0] >= '0' && name[0] <= '9')
			timeout = (real)atof(name), name[0] = 0;
		if (object_get(unit)->object.parent_object_index != NONE)
		{
			kit_done(FALSE, "he is in a seat: exit first");
			return;
		}
		kit.goal_object = kit_enemy_vehicle(unit, name, &kit.hijack_occupant, &kit.hijack_seat);
		if (kit.goal_object == NONE)
		{
			kit_done(FALSE, "no vehicle with \"%s\" in its tag's name has an enemy in it", name);
			return;
		}
		kit.hijack_vitality = kit_vitality(kit.hijack_occupant);
		kit.board_tick = NONE;
		kit.press_tick = NONE;
		kit.hijack_closest = 1.0e9f;
		kit.goal_kind = _kit_goal_object;
		kit.driving = FALSE;
		kit_walk_begin(unit, now);
		kit.deadline_ms = kit.started_ms + (unsigned long)(timeout * 1000.0f);
		kit.active = _kit_hijack;
		return;
	}
	if (!strcmp(word, "ram"))
	{
		/* (from a driver's seat: straight at an enemy on foot or at an object, the stick full forward - a splatter, a
		crate struck) */
		char what[96] = "";

		timeout = 20.0f;
		sscanf(rest, "%95s %f", what, &timeout);
		if (object_get(unit)->object.parent_object_index == NONE)
		{
			kit_done(FALSE, "not in a vehicle");
			return;
		}
		kit.ram_enemy = !strcmp(what, "enemy");
		kit.goal_object = kit.ram_enemy ? kit_nearest_enemy(unit, FALSE, 400.0f, NULL) :
			kit_nearest_object(unit, strchr(what, ':') ? strchr(what, ':') + 1 : what, ~0UL, NULL);
		if (kit.goal_object == NONE || kit.goal_object == object_get(unit)->object.parent_object_index)
		{
			kit_done(FALSE, kit.ram_enemy ? "no living enemy" : "no object with \"%s\" in its name in the level", what);
			return;
		}
		snprintf(kit.text, sizeof(kit.text), "%s", kit_object_label(kit.goal_object));
		kit.ram_vitality = kit_vitality(kit.goal_object);
		object_get_origin(kit.goal_object, &kit.shoot_from);
		object_get_origin(unit, &kit.ram_here);
		kit.ram_contacts = 0;
		kit.ram_speed = kit.ram_contact_speed = kit.ram_peak = 0.0f;
		kit.ram_closest = 1.0e9f;
		kit.ram_near = FALSE;
		kit.ram_contact_tick = NONE;
		kit.goal_kind = _kit_goal_object;
		kit.driving = TRUE;
		kit_walk_begin(unit, now);
		kit.deadline_ms = kit.started_ms + (unsigned long)(timeout * 1000.0f);
		kit.active = _kit_ram;
		return;
	}
	if (!strcmp(word, "grenade"))
	{
		/* (a grenade thrown at an enemy, an object by its name or a point: faced, a little over it, the grenade button) */
		char what[96] = "";

		kit.goal_object = NONE;
		if (sscanf(rest, "%f %f %f", &x, &y, &z) == 3)
			kit.goal.x = x, kit.goal.y = y, kit.goal.z = z;
		else
		{
			sscanf(rest, "%95s", what);
			kit.goal_object = !strcmp(what, "enemy") ? kit_nearest_enemy(unit, FALSE, 400.0f, NULL) : kit_nearest_object(unit, what, ~0UL, NULL);
			if (kit.goal_object == NONE)
			{
				kit_done(FALSE, "grenade enemy | NAME | X Y Z: nothing so named");
				return;
			}
		}
		kit.grenades_before = kit_grenades(unit);
		if (kit.grenades_before <= 0)
		{
			kit_done(FALSE, "he has no grenade");
			return;
		}
		kit.press_tick = NONE;
		kit.deadline_ms = kit.started_ms + 4000;
		kit.active = _kit_grenade;
		return;
	}
	if (!strcmp(word, "launcher") || !strcmp(word, "teleporter"))
	{
		/* (the level's N-th launching volume - a man cannon, a lift, a jump pad - or its N-th teleporter: walked into,
		or stood in at once with "warp"; what it then does with him is the answer) */
		char option[16] = "";
		int n = 0;

		sscanf(rest, "%d %15s", &n, option);
		kit.launch_teleporter = !strcmp(word, "teleporter");
		kit.launch_warp = !strcmp(option, "warp");
		kit.launch_step = !strcmp(option, "step");
		kit.launch_dir = kit.launch_dirs_tried = 0;
		kit.launch_step_tick = NONE;
		kit.launch_index = n;
		kit.launch_found = FALSE;
		kit.launch_air = kit.air_events;
		kit.launch_teleports = kit.teleport_events;
		kit.press_tick = NONE;
		kit.launch_straight_tick = NONE;
		kit.launch_strays = 0;
		kit.goal_kind = _kit_goal_point;
		kit.goal_object = NONE;
		kit.driving = FALSE;
		kit.text[0] = 0;
		kit_walk_begin(unit, now);
		kit.deadline_ms = kit.started_ms + 45000;
		kit.active = _kit_launcher;
		return;
	}
	if (!strcmp(word, "fall"))
	{
		/* (put HEIGHT over where he stands and let go: how fast he lands and what it costs him) */
		real_point3d at;
		real height = (real)atof(rest);

		if (object_get(unit)->object.parent_object_index != NONE || height <= 0.0f)
		{
			kit_done(FALSE, height <= 0.0f ? "fall HEIGHT" : "he is in a seat: exit first");
			return;
		}
		object_get_origin(unit, &at);
		at.z += height;
		kit.warped = TRUE;
		kit.launch_air = kit.air_events;
		kit.fall_height = height;
		kit.fall_vitality = kit_vitality(unit);
		object_set_position(unit, &at, NULL, NULL);
		kit.deadline_ms = kit.started_ms + 15000;
		kit.active = _kit_fall;
		return;
	}
	if (!strcmp(word, "tap"))
	{
		char names[64] = "none";

		kit_record.tap_on = 1, kit_record.tap_off = 1, kit_record.tap_count = 1;
		sscanf(rest, "%63s %ld %ld %ld", names, &kit_record.tap_on, &kit_record.tap_off, &kit_record.tap_count);
		kit_record.tap_buttons = kit_buttons_named(names);
		kit_record.tap_pad = 0;
		kit_record.tap_first = NONE;
		kit_record.tap_over = FALSE;
		kit.deadline_ms = kit.started_ms + 600000;
		kit.active = _kit_tap;
		return;
	}
	if (!strcmp(word, "record"))
	{
		char how[8] = "", name[96] = "";

		sscanf(rest, "%7s %95s", how, name);
		if (!strcmp(how, "off"))
		{
			kit_record.on = FALSE;
			kit_done(TRUE, "record off");
			return;
		}
		if (strcmp(how, "on"))
		{
			kit_done(FALSE, "record on [NAME] | record off");
			return;
		}
		if (name[0])
			kit_record.target = kit_nearest_object(unit, name, ~0UL, NULL);
		else
		{
			struct object_iterator iterator;
			real_point3d here, there;
			real best = 0.0f;

			kit_record.target = NONE;
			object_get_origin(unit, &here);
			object_iterator_new(&iterator, _object_mask_biped, 0);
			while (object_iterator_next(&iterator))
			{
				real distance;

				if (iterator.index == unit || kit_dead(iterator.index))
					continue;
				object_get_origin(iterator.index, &there);
				distance = distance_squared3d(&here, &there);
				if (kit_record.target == NONE || distance < best)
					kit_record.target = iterator.index, best = distance;
			}
		}
		kit_record.made_count = 0;
		kit_record.last_tick = NONE;
		kit_record.on = TRUE;
		kit_done(TRUE, "record on, target %s", kit_record.target != NONE ? tag_get_name(object_get(kit_record.target)->definition_index) : "none");
		return;
	}
	if (!strcmp(word, "data"))
	{
		/* (the held weapon's numbers as the level's tags hold them here: each trigger's rounds and projectiles a shot, its
		projectile's speed and damage, and what the shield and body of a target - the nearest other biped, or the nearest
		object so named - make of that damage: what a measured hit is held against) */
		struct weapon_datum *weapon = kit_weapon_held(unit);
		long other = rest[0] ? kit_nearest_object(unit, rest, ~0UL, NULL) : kit_nearest_other_biped(unit);
		struct object_datum *target = other != NONE ? object_try_and_get(other) : NULL;
		long model_index = target ? object_definition_get(target->definition_index)->object.collision_model.index : NONE;
		struct collision_model *model = model_index != NONE ? collision_model_definition_get(model_index) : NULL;
		char line[1800];
		size_t at = 0;
		short t;

		if (!weapon)
		{
			kit_done(FALSE, "no weapon in his hands");
			return;
		}
		{
			struct weapon_definition *definition = weapon_definition_get(weapon->definition_index);

			kit_append(line, sizeof(line), &at, "%s: %d triggers, loaded %d, held %d", kit_short_name(weapon->definition_index),
				(int)definition->weapon.triggers.count, (int)weapon->weapon.magazines[0].rounds_loaded, (int)weapon->weapon.magazines[0].rounds_total);
			if (target)
				kit_append(line, sizeof(line), &at, "; target %s shield %.1f body %.1f", kit_short_name(target->definition_index),
					target->object.maximum_shield_vitality, target->object.maximum_body_vitality);
			for (t = 0; t < definition->weapon.triggers.count && t < 2; t++)
			{
				struct weapon_trigger_definition *trigger = TAG_BLOCK_GET_ELEMENT(&definition->weapon.triggers, t, struct weapon_trigger_definition);
				long projectile = trigger->projectile.index;

				kit_append(line, sizeof(line), &at, "; trigger %d: %d rounds a shot, %d projectiles a shot, %.2f..%.2f shots a second", (int)t,
					(int)trigger->rounds_per_shot, (int)trigger->projectiles_per_shot, trigger->initial_rate_of_fire, trigger->final_rate_of_fire);
				if (projectile == NONE || tag_get_group_tag(projectile) != PROJECTILE_DEFINITION_TAG)
					kit_append(line, sizeof(line), &at, ", no projectile tag");
				else
				{
					struct projectile_definition *round = projectile_definition_get(projectile);

					kit_append(line, sizeof(line), &at, ", projectile %s", kit_short_name(projectile));
					kit_data_damage(line, sizeof(line), &at, "impact", round->projectile.impact_damage.index, model);
					kit_data_damage(line, sizeof(line), &at, "attached detonation", round->projectile.attached_detonation_damage.index, model);
					if (round->projectile.detonation_started.index != NONE || round->projectile.super_detonation.index != NONE)
						kit_append(line, sizeof(line), &at, ", detonates by an effect");
				}
			}
		}
		kit_done(TRUE, "%s", line);
		return;
	}
	if (!strcmp(word, "stop"))
	{
		kit_done(TRUE, "nothing was running");
		return;
	}
	kit_done(FALSE, "not a command of the kit's");
}

/* ---------- private code: the command running, each pass */

static void kit_run(void)
{
	struct player_datum *player;
	long unit = kit_unit(&player);
	long now = game_in_progress() ? (long)game_time_get() : 0;
	long ticks = now - kit.last_tick;
	unsigned long ms = system_milliseconds();
	boolean late = (long)(ms - kit.deadline_ms) >= 0;
	char why[400] = "";

	kit.last_tick = now;
	if (ticks < 0 || ticks > 30)
		ticks = 1;
	if (kit.active == _kit_tap)
		kit.pad_buttons = kit_record.tap_pad;
	else if (kit.active != _kit_pad)
	{
		kit.pad_buttons = 0;
		kit.pad_sticks[0] = kit.pad_sticks[1] = kit.pad_sticks[2] = kit.pad_sticks[3] = 0.0f;
	}
	switch (kit.active)
	{
	case _kit_wait:
		switch (kit.wait_kind)
		{
		case _kit_wait_time:
			if (late)
				kit_done(TRUE, "");
			return;
		case _kit_wait_loaded: case _kit_wait_ingame:
			if (kit_in_level() && (kit.wait_kind == _kit_wait_loaded || unit != NONE))
				kit_done(TRUE, "%s, tick %ld", cache_file_loaded_map_name(), now);
			break;
		case _kit_wait_spawned:
			if (unit != NONE && !kit_dead(unit))
				kit_done(TRUE, "tick %ld", now);
			break;
		case _kit_wait_menu:
		{
			struct play_kit_menu menu;
			char const *which = "";

			if (kit_menu_read(&menu, PLAY_KIT_MENU_READ, &which))
				kit_done(TRUE, "%s, screen %s", which, menu.screen);
			break;
		}
		case _kit_wait_cinematic_end:
			if (kit_in_level() && !kit_cinematic_on() && (long)(ms - kit.started_ms) > 500)
				kit_done(TRUE, "tick %ld", now);
			break;
		}
		if (kit.active && late)
			kit_done(FALSE, "timed out");
		return;
	case _kit_menu_select: case _kit_menu_wait:
	{
		struct play_kit_menu menu;
		char const *which = "";
		char rows[1200];
		short row;

		if (!kit_menu_read(&menu, PLAY_KIT_MENU_READ, &which))
		{
			if (late)
				kit_done(FALSE, "no menu of this kit's is up");
			return;
		}
		row = kit_menu_row_named(&menu, kit.text);
		if (kit.active == _kit_menu_wait)
		{
			if (row != NONE || strstr(menu.screen, kit.text))
				kit_done(TRUE, "%s, screen %s", which, menu.screen);
			else if (late)
			{
				kit_menu_rows_text(&menu, rows, sizeof(rows));
				kit_done(FALSE, "timed out; %s, screen %s: %s", which, menu.screen, rows);
			}
			return;
		}
		/* (a screen still opening has no rows yet: waited for, a little) */
		if (row == NONE && !late && (long)(ms - kit.started_ms) < 2500)
			return;
		kit_menu_rows_text(&menu, rows, sizeof(rows));
		if (row == NONE)
			kit_done(FALSE, "no row \"%s\"; %s, screen %s: %s", kit.text, which, menu.screen, rows);
		else
		{
			kit_menu_read(&menu, row, &which);
			kit_done(TRUE, "row %d of %s, screen %s", (int)row, which, menu.screen);
		}
		return;
	}
	case _kit_tap:
		if (kit_record.tap_over || late)
		{
			/* (let go now: the last hold would run on for its reads) */
			test_input_hold_pad(0.0f, 0.0f, 0.0f, 0.0f, 0, 3);
			kit_done(!late, "%ld presses", kit_record.tap_count);
		}
		break;
	case _kit_pad:
		if (late)
			kit_done(TRUE, "");
		break;
	case _kit_key:
		if (late)
		{
			kit_key(kit.key_code, FALSE);
			kit_done(TRUE, "");
		}
		return;
	case _kit_goto:
	{
		int result;

		if (unit == NONE || kit_dead(unit))
		{
			kit_done(FALSE, "he died on the way");
			return;
		}
		if (kit.driving && object_get(unit)->object.parent_object_index == NONE)
		{
			kit_done(FALSE, "out of the vehicle on the way");
			return;
		}
		result = kit_walk(unit, now, ticks, TRUE, kit.driving ? 4.0f : KIT_ARRIVE, why, sizeof(why));
		if (result > 0)
		{
			real_point3d here;

			object_get_origin(unit, &here);
			kit_done(TRUE, "arrived at %.1f %.1f %.1f after %ld ticks", here.x, here.y, here.z, now - kit.started_tick);
		}
		else if (result < 0)
			kit_done(FALSE, "%s", why);
		else if (late)
		{
			real_point3d here;

			object_get_origin(unit, &here);
			kit_done(FALSE, "timed out at %.1f %.1f %.1f, %.1f from the goal %.1f %.1f %.1f%s", here.x, here.y, here.z,
				kit_distance2d(&here, &kit.goal), kit.goal.x, kit.goal.y, kit.goal.z, kit.off_mesh ? " (no path: off the AI's surfaces)" : "");
		}
		break;
	}
	case _kit_fight:
		if (unit == NONE || kit_dead(unit))
		{
			if (kit.alive_before)
				kit.deaths++;
			kit.alive_before = FALSE;
		}
		else
			kit_fight(unit, player, now, ticks);
		if (late)
		{
			char kinds[400];

			kit_fight_kinds_text(kinds, sizeof(kinds));
			kit_done(TRUE, "shots %ld, damage dealt %.0f, taken %.0f, kills %ld (the game's count %+ld), deaths %ld, blows %ld, grenades %ld, "
				"weapon changes %ld; killed of aimed at, by kind: %s%s", kit.shots, kit.dealt, kit.taken, kit.kills,
				player ? (long)player->statistics.kills[0] - kit.kills_before : 0L, kit.deaths, kit.melees, kit.grenades_thrown, kit.swaps,
				kinds[0] ? kinds : "none seen", kit_cinematic_on() ? " (A CINEMATIC IS PLAYING: the player's input is off)" : "");
		}
		break;
	case _kit_enter:
	{
		struct object_datum *vehicle = object_try_and_get(kit.goal_object);
		real_point3d entrance, seat_point, here;

		if (unit == NONE || kit_dead(unit) || !vehicle)
		{
			kit_done(FALSE, unit == NONE || kit_dead(unit) ? "he died on the way" : "the vehicle is gone");
			return;
		}
		if (object_get(unit)->object.parent_object_index == kit.goal_object)
		{
			struct unit_definition *seats = unit_definition_get(vehicle->definition_index);
			short got = unit_get(unit)->unit.parent_seat_index;
			char const *got_label = got >= 0 && got < seats->unit.seats.count ? TAG_BLOCK_GET_ELEMENT(&seats->unit.seats, got, struct unit_seat)->label : "";
			char const *asked_label = TAG_BLOCK_GET_ELEMENT(&seats->unit.seats, kit.seat, struct unit_seat)->label;

			if (kit.forced)
				kit_done(TRUE, "in %s, seat %d \"%s\" (asked %d) (forced)", tag_get_name(vehicle->definition_index), (int)got, got_label, (int)kit.seat);
			else
				/* (the seat asked for, or another the game gave him from that seat's entrance: an answer, not a seat) */
				kit_done(got == kit.seat, "in %s, seat %d \"%s\" (asked %d \"%s\"%s), by the action button %s, %ld ticks after reaching the seat; "
					"facing the seat as the press began the game offered seat %d (state %d); the entrances then: %s",
					tag_get_name(vehicle->definition_index), (int)got, got_label, (int)kit.seat, asked_label,
					got == kit.seat ? "" : ": the game gave him ANOTHER seat from the asked seat's entrance",
					kit.tapped ? "tapped (held two seconds first: nothing)" : "held", kit.press_tick != NONE ? now - kit.press_tick : 0L,
					(int)kit.enter_offer, (int)kit.enter_offer_state, kit.enter_entrances);
			return;
		}
		object_get_origin(unit, &here);
		if (!unit_get_seat_entrance_point(unit, kit.goal_object, kit.seat, &entrance, &seat_point, NULL))
			object_get_origin(kit.goal_object, &entrance);
		kit.goal = entrance;
		{
			/* (he stands a step out from the entrance, on the side away from the seat, and looks at it across the
			entrance - as a person walks up to a seat; stood on the entrance itself, which way it lies from him is
			chance, and the game offers seats by the entrance he faces) */
			real_point3d middle;
			real out_i, out_j, length;

			object_get_origin(kit.goal_object, &middle);
			out_i = entrance.x - seat_point.x, out_j = entrance.y - seat_point.y;
			if (out_i * out_i + out_j * out_j < 0.05f * 0.05f)
				out_i = entrance.x - middle.x, out_j = entrance.y - middle.y;
			length = (real)sqrt(out_i * out_i + out_j * out_j);
			if (length > 0.05f)
				kit.goal.x += 0.7f * out_i / length, kit.goal.y += 0.7f * out_j / length;
		}
		if (kit_distance2d(&here, &kit.goal) > 0.5f && kit.press_tick == NONE && kit.face_tick == NONE)
		{
			/* (a seat on the vehicle's far side: round the vehicle at three units from its middle, a sixth of a turn
			ahead of him at a time, not through it) */
			real_point3d middle;
			real own_angle, goal_angle, turn, radius;

			object_get_origin(kit.goal_object, &middle);
			own_angle = (real)atan2(here.y - middle.y, here.x - middle.x);
			goal_angle = (real)atan2(kit.goal.y - middle.y, kit.goal.x - middle.x);
			turn = goal_angle - own_angle;
			while (turn > _pi)
				turn -= 2.0f * _pi;
			while (turn < -_pi)
				turn += 2.0f * _pi;
			radius = MAX(kit_distance2d(&kit.goal, &middle), 3.0f);
			if (fabs(turn) > _pi / 3.0f)
			{
				if (!kit.enter_round)
					kit.enter_round = turn > 0.0f ? 1 : -1;
				own_angle += (real)kit.enter_round * _pi / 6.0f;
				kit.goal.x = middle.x + radius * (real)cos(own_angle), kit.goal.y = middle.y + radius * (real)sin(own_angle);
				kit.headway_tick = now;
			}
			if (kit_walk(unit, now, ticks, TRUE, 0.4f, why, sizeof(why)) < 0)
				kit_done(FALSE, "%s", why);
		}
		else
		{
			real_vector3d to;
			short found = NONE, state;
			real left;

			/* (at the seat's entrance: first faced, as a person looks at the seat he wants - a second at most -, then
			the action button held for two seconds, as Halo 3 asks, then tapped every third of a second for two more,
			as Halo 2 does. What the game offers as the press begins is kept for the answer) */
			to.i = entrance.x - here.x, to.j = entrance.y - here.y, to.k = seat_point.z - here.z - 0.6f;
			if (to.i * to.i + to.j * to.j < 0.2f * 0.2f)
				to.i = seat_point.x - here.x, to.j = seat_point.y - here.y;
			left = kit_turn_toward(&to, ticks);
			if (kit.face_tick == NONE)
				kit.face_tick = now;
			if (kit.press_tick == NONE)
			{
				if (left > 0.1f && now - kit.face_tick < 30)
					break;
				kit.press_tick = now;
				kit.enter_offer = NONE;
				kit.enter_offer_state = unit_find_nearby_seat(unit, kit.goal_object, &kit.enter_offer);
				snprintf(kit.enter_entrances, sizeof(kit.enter_entrances), "%s", kit_entrances_text(unit, kit.goal_object));
			}
			if (kit_distance2d(&here, &kit.goal) > 2.0f && !kit.forced)
			{
				/* (the vehicle rolled on from under the press: walked after again, while the command's time lasts) */
				kit.press_tick = kit.face_tick = NONE;
				kit.tapped = FALSE;
				kit_walk_begin(unit, now);
				break;
			}
			if (now - kit.press_tick < 60)
				kit.pad_buttons |= kit_action_button();
			else if (now - kit.press_tick >= 66 && ((now - kit.press_tick) / 5) % 2 == 0)
			{
				kit.tapped = TRUE;
				kit.pad_buttons |= kit_action_button();
			}
			if (now - kit.press_tick >= 4 * 30 + 6)
			{
				state = unit_find_nearby_seat(unit, kit.goal_object, &found);
				if (kit.force && object_get(unit)->object.parent_object_index == NONE && unit_enter_seat(unit, kit.goal_object, kit.seat))
				{
					kit.forced = TRUE;
					platform_log("play kit: enter: the button did not seat him in 4 s (the game offers seat %d, state %d): seated by force",
						(int)found, (int)state);
				}
				else
					kit_done(FALSE, "at seat %d's entrance of %s (%.1f units from it), faced, the action button held 2 s then tapped 2 s: not entered (the "
						"game offers seat %d, state %d; as the press began seat %d, state %d; the seat %s; the entrances: %s)", (int)kit.seat,
						tag_get_name(vehicle->definition_index),
						kit_distance2d(&here, &entrance), (int)found, (int)state, (int)kit.enter_offer, (int)kit.enter_offer_state,
						unit_seat_filled(kit.goal_object, kit.seat) ? "is taken" : "is free", kit_entrances_text(unit, kit.goal_object));
			}
		}
		if (kit.active && late)
			kit_done(FALSE, "timed out %.1f from the seat's entrance", kit_distance2d(&here, &entrance));
		break;
	}
	case _kit_exit:
		if (unit == NONE || object_get(unit)->object.parent_object_index == NONE)
			kit_done(unit != NONE, unit != NONE ? "out %ld ticks after the first press of the action button (%ld after the command)" : "he died",
				kit.press_tick != NONE ? now - kit.press_tick : 0L, now - kit.started_tick);
		else
		{
			long vehicle = object_get(unit)->object.parent_object_index;
			real_point3d at;
			real speed;

			object_get_origin(vehicle, &at);
			/* (a tick's speed: a frame between two ticks has not moved) */
			if (ticks > 0)
			{
				kit.ram_speed = (real)sqrt(distance_squared3d(&at, &kit.exit_here)) * 30.0f / (real)ticks;
				kit.exit_here = at;
			}
			speed = kit.ram_speed;
			/* (nothing pressed for up to three seconds while it still rolls; then the button a third of a second on, a
			third off, for six seconds) */
			if (kit.press_tick == NONE && (speed < 0.5f || now - kit.started_tick >= 90))
			{
				kit.press_tick = now;
				kit.deadline_ms = ms + 6000;
			}
			if (late && kit.press_tick != NONE)
			{
				short seat = unit_get(unit)->unit.parent_seat_index;

				if (kit.exit_force)
				{
					/* (the script goes on: out by the engine's own end of an exit, said so) */
					unit_exit_seat_end(unit);
					platform_log("play kit: exit: the action button pressed 9 times in 6 s left him in seat %d (the vehicle at %.1f units a second): "
						"put out by force", (int)seat, speed);
				}
				kit_done(FALSE, "the action button pressed 9 times in 6 s: still in seat %d of %s (the vehicle at %.1f units a second)%s", (int)seat,
					tag_get_name(object_get(vehicle)->definition_index), speed, kit.exit_force ? "; put out by force" : "");
			}
			else if (kit.press_tick != NONE && ((now - kit.press_tick) / 10) % 2 == 0)
				kit.pad_buttons |= kit_action_button();
		}
		break;
	case _kit_give:
	{
		struct unit_datum *own = unit != NONE ? unit_get(unit) : NULL;
		long held = own && own->unit.current_weapon_index >= 0 && own->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT ?
			own->unit.weapon_object_indices[own->unit.current_weapon_index] : NONE;

		if (!own)
			kit_done(FALSE, "he died");
		else if (held == kit.given)
			kit_done(TRUE, "%s in his hands after %ld ticks", kit.text, now - kit.started_tick);
		else if (late)
			kit_done(FALSE, "%s given, but the switch button did not bring it to his hands in 5 s", kit.text);
		else if ((now - kit.started_tick) % 75 < 8)
			kit.pad_buttons |= KIT_PAD_Y;      /* (one press, then two seconds for the change; again if it did not take) */
		break;
	}
	case _kit_flip:
	{
		real_vector3d forward, up, to;
		real_point3d at, eye;

		if (unit == NONE || !object_try_and_get(kit.goal_object))
		{
			kit_done(FALSE, unit == NONE ? "he died" : "the vehicle is gone");
			return;
		}
		object_get_orientation(kit.goal_object, &forward, &up);
		/* (two seconds for it to land on its roof, then the button) */
		if (now - kit.started_tick > 60 && up.k > 0.7f)
			kit_done(TRUE, "%s upright again after %ld ticks", kit.text, now - kit.started_tick);
		else if (late)
			kit_done(FALSE, "%s still over after 12 s of the action button (its up %.2f)", kit.text, up.k);
		else if (now - kit.started_tick > 60)
		{
			unit_get_head_position(unit, &eye);
			at = object_get(kit.goal_object)->object.bounding_sphere_center;
			to.i = at.x - eye.x, to.j = at.y - eye.y, to.k = at.z - eye.z;
			kit_turn_toward(&to, ticks);
			kit.pad_buttons |= kit_action_button();
		}
		break;
	}
	case _kit_deploy:
	{
		char const *carried = halo3_mode_active() ? h3_equipment_carried(0) : NULL;

		if (kit.deploy_used_tick == NONE && (!carried || strcmp(carried, kit.carried_before)))
			kit.deploy_used_tick = now;
		if (kit.deploy_used_tick != NONE)
		{
			/* (what it put down appears with the use or a few ticks on: looked for here, an observe begun after would
			take it for a thing already there) */
			if (unit != NONE)
				kit_observe_new(unit, FALSE);
			if (kit.observe_first != NONE || now - kit.deploy_used_tick >= 10)
			{
				kit.deploy_made = kit.observe_first;
				kit_done(TRUE, "%s used after %ld ticks; appeared near him: %s", kit.carried_before, kit.deploy_used_tick - kit.started_tick,
					kit.observe_new[0] ? kit.observe_new : "nothing");
			}
		}
		else if (late)
			kit_done(FALSE, "the equipment button pressed for 3 s: %s still carried", kit.carried_before);
		else if ((now / 6) % 2 == 0)
			kit.pad_buttons |= KIT_PAD_X;
		break;
	}
	case _kit_shoot:
	{
		struct object_datum *target = object_try_and_get(kit.target);
		struct unit_datum *own = unit != NONE ? unit_get(unit) : NULL;
		struct weapon_datum *weapon = own && own->unit.current_weapon_index >= 0 && own->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT ?
			weapon_try_and_get(own->unit.weapon_object_indices[own->unit.current_weapon_index]) : NULL;
		real_point3d eye, at;
		real_vector3d to;

		boolean energy = weapon && weapon->weapon.magazines[0].rounds_loaded <= 0 && weapon->weapon.magazines[0].rounds_total <= 0;
		boolean beam = weapon && (strstr(kit_short_name(weapon->definition_index), "laser") || strstr(kit_short_name(weapon->definition_index), "sentinel") ||
			strstr(kit_short_name(weapon->definition_index), "flame"));

		/* (his shots: the rounds his weapon made - a weapon with no magazine, the beam rifle's battery, counts too
		   - or the magazine's rounds gone, whichever is more) */
		if (weapon)
		{
			if (kit.loaded_before >= 0 && weapon->weapon.magazines[0].rounds_loaded < kit.loaded_before)
				kit.magazine_shots += kit.loaded_before - weapon->weapon.magazines[0].rounds_loaded;
			if (weapon->weapon.magazines[0].rounds_loaded != kit.loaded_before)
				kit.trigger_since = now;
			kit.loaded_before = weapon->weapon.magazines[0].rounds_loaded;
		}
		if (target)
		{
			/* (what he took from it, summed as it fell: a shield that came back between two looks hides nothing) */
			real vitality = kit_vitality(kit.target);

			if (vitality < kit.shoot_last)
				kit.shoot_dealt += kit.shoot_last - vitality;
			kit.shoot_last = vitality;
			kit.shoot_lowest = MIN(kit.shoot_lowest, vitality);
		}
		if (kit_record.shots_made - kit.shots_base > kit.shots_rounds)
		{
			kit.shots_rounds = kit_record.shots_made - kit.shots_base;
			kit.trigger_since = now;
		}
		kit.shots = MAX(kit.magazine_shots, kit.shots_rounds);
		if (!target || TEST_FLAG(target->object.damage_flags, _object_dead_bit) || (kit.shoot_vitality > 0.0f && kit_vitality(kit.target) <= 0.0f))
		{
			kit_done(TRUE, "%s %s after %ld shots, %ld ticks: health and shield %.0f, %.1f a shot, %.0f taken from it", kit.text, target ? "dead" : "gone",
				kit.shots, now - kit.started_tick, kit.shoot_vitality, kit.shoot_vitality / (real)MAX(kit.shots, 1), kit.shoot_dealt);
			return;
		}
		object_get_origin(kit.target, &at);
		if (unit != NONE)
		{
			unit_get_head_position(unit, &eye);
			if (!(FLAG(target->object.type) & _object_mask_biped) || kit_sees(unit, &eye, &target->object.bounding_sphere_center, kit.target))
				kit.shoot_unseen = 0;
			else
				kit.shoot_unseen += ticks;
		}
		if (unit == NONE || late || kit.shoot_unseen >= 90)
		{
			char met[160] = "";

			if (unit != NONE)
			{
				/* (what the line from his eye to its middle meets first: the thing itself, or what stands between) */
				struct collision_result collision;
				real_point3d middle = target->object.bounding_sphere_center;
				real_vector3d line;

				line.i = (middle.x - eye.x) * 1.5f, line.j = (middle.y - eye.y) * 1.5f, line.k = (middle.z - eye.z) * 1.5f;
				if (!collision_test_vector(KIT_GROUND_FLAGS | FLAG(_collision_test_objects_bipeds_bit), &eye, &line, unit, &collision))
					snprintf(met, sizeof(met), "; his aim's line meets nothing, the thing %.1f units off", (real)sqrt(distance_squared3d(&eye, &middle)));
				else
					snprintf(met, sizeof(met), "; his aim's line meets %s at %.1f units, the thing's middle %.1f off",
						collision.type == _collision_result_object && object_try_and_get(collision.object_index) ?
						(collision.object_index == kit.target ? "the thing itself" : kit_object_label(collision.object_index)) : "the level",
						(real)sqrt(distance_squared3d(&eye, &collision.point)), (real)sqrt(distance_squared3d(&eye, &middle)));
			}
			kit_done(FALSE, "%s still there after %ld shots, %ld ticks: health %.0f -> %.0f (lowest %.0f, %.0f taken from it), moved %.2f units%s%s%s", kit.text,
				kit.shots, now - kit.started_tick, kit.shoot_vitality, kit_vitality(kit.target), kit.shoot_lowest, kit.shoot_dealt,
				(real)sqrt(distance_squared3d(&at, &kit.shoot_from)), unit == NONE ? " (he died)" : "",
				kit.shoot_unseen >= 90 ? " (out of his sight 3 s: given up)" : "", met);
			return;
		}
		at = target->object.bounding_sphere_center;
		to.i = at.x - eye.x, to.j = at.y - eye.y, to.k = at.z - eye.z;
		/* (a weapon that fires once a pull wants the trigger let go: two ticks off when the magazine has not moved
		   in twelve. Only once a round has been seen to leave it: the laser charges while held and its count never
		   moves, so it is never let go. The plasma pistol would hold its charge: six ticks on, two off) */
		{
			long held = kit.shots > 0 ? 12 : 0;

			/* (a battery weapon that is no beam fires once a pull, or runs: six on, two off does for both - the beam rifle) */
			if (weapon && (strstr(kit_short_name(weapon->definition_index), "plasma_pistol") || (energy && !beam)))
				held = 6;
			if (now - kit.trigger_since >= held + 2 || now < kit.trigger_since)
				kit.trigger_since = now;
			if (kit_turn_toward(&to, ticks) < 0.05f && (!held || now - kit.trigger_since < held))
				kit.pad_buttons |= KIT_PAD_RT;
		}
		break;
	}
	case _kit_observe:
	{
		struct object_datum *own = unit != NONE ? object_get(unit) : NULL;
		short count = 0;
		real enemies;

		if (!own)
		{
			kit_done(FALSE, "he died after %ld ticks", now - kit.started_tick);
			return;
		}
		kit.observe_shield_low = MIN(kit.observe_shield_low, own->object.shield_vitality);
		kit.observe_shield_high = MAX(kit.observe_shield_high, own->object.shield_vitality);
		kit.observe_body_low = MIN(kit.observe_body_low, own->object.body_vitality);
		if (own->object.shield_vitality > kit.observe_last_shield + 0.0001f && kit.observe_rise_tick == NONE)
			kit.observe_rise_tick = now;
		if (own->object.shield_vitality >= 0.999f && kit.observe_full_tick == NONE && kit.observe_shield_first < 0.999f)
			kit.observe_full_tick = now;
		kit.observe_last_shield = own->object.shield_vitality;
		enemies = kit_enemies_vitality(unit, 10.0f, &count);
		if (count >= kit.observe_enemy_count)
			kit.observe_enemies_low = MIN(kit.observe_enemies_low, enemies);
		if ((now % 8) == 0)
			kit_observe_new(unit, FALSE);
		if (kit.observe_other != NONE)
		{
			struct object_datum *other = object_try_and_get(kit.observe_other);

			if (other)
			{
				kit.observe_other_shield[1] = MIN(kit.observe_other_shield[1], other->object.shield_vitality);
				kit.observe_other_shield[2] = other->object.shield_vitality;
				kit.observe_other_body[1] = MIN(kit.observe_other_body[1], other->object.body_vitality);
				kit.observe_other_body[2] = other->object.body_vitality;
			}
		}
		if (late)
		{
			char rise[64] = "never rose", full[64] = "", made[160] = "", watched[200] = "";
			real_point3d here;

			object_get_origin(unit, &here);
			if (kit.observe_other != NONE)
			{
				struct object_datum *other = object_try_and_get(kit.observe_other);
				real_point3d there = here;

				if (other)
					object_get_origin(kit.observe_other, &there);
				snprintf(watched, sizeof(watched), "; watched %s %.1f units from him%s: shield %.2f -> %.2f (lowest %.2f), body %.2f -> %.2f (lowest %.2f)",
					kit.observe_other_name, (real)sqrt(distance_squared3d(&here, &there)), other ? "" : " (gone)", kit.observe_other_shield[0],
					kit.observe_other_shield[2], kit.observe_other_shield[1], kit.observe_other_body[0], kit.observe_other_body[2], kit.observe_other_body[1]);
			}

			if (kit.observe_rise_tick != NONE)
				snprintf(rise, sizeof(rise), "began to rise after %ld ticks", kit.observe_rise_tick - kit.started_tick);
			if (kit.observe_full_tick != NONE)
				snprintf(full, sizeof(full), ", full after %ld", kit.observe_full_tick - kit.started_tick);
			if (kit.observe_first != NONE && object_try_and_get(kit.observe_first))
			{
				real_point3d there;

				object_get_origin(kit.observe_first, &there);
				snprintf(made, sizeof(made), " (the first still there, %.1f units from him)", (real)sqrt(distance_squared3d(&here, &there)));
			}
			else if (kit.observe_first != NONE)
				snprintf(made, sizeof(made), " (the first gone again)");
			kit_done(TRUE, "%ld ticks: shield %.2f -> %.2f (lowest %.2f, highest %.2f; %s%s), body %.2f -> %.2f (lowest %.2f); new objects near: %s%s; "
				"%d enemies within 10 units, their health and shield %.0f, lowest %.0f; flights %ld, teleports %ld%s%s", now - kit.started_tick,
				kit.observe_shield_first, own->object.shield_vitality, kit.observe_shield_low, kit.observe_shield_high, rise, full,
				kit.observe_body_first, own->object.body_vitality, kit.observe_body_low, kit.observe_new[0] ? kit.observe_new : "none", made,
				(int)kit.observe_enemy_count, kit.observe_enemies, kit.observe_enemies_low, kit.air_events - kit.observe_air,
				kit.teleport_events - kit.observe_teleports, kit.sturdy ? " (kept sturdy)" : "", watched);
		}
		break;
	}
	case _kit_track_report:
	{
		long moved = 0, moving = 0, gone = 0, under = 0;
		real furthest = 0.0f, fastest = 0.0f;
		short k;

		if (!late)
			return;
		for (k = 0; k < kit.tracked_count; k++)
		{
			struct kit_tracked *tracked = &kit.tracked[k];
			real went = (real)sqrt(distance_squared3d(&tracked->first, &tracked->last));
			real ground = tracked->gone ? 0.0f : kit_ground_under(tracked->object, &tracked->last, 30.0f);
			boolean still_moving = !tracked->gone && tracked->moved_tick != NONE && now - tracked->moved_tick < 15;
			char rest_text[64], blast_text[64] = "no blast marked";

			if (kit.track_blast_set)
				snprintf(blast_text, sizeof(blast_text), "%.2f units from the blast", (real)sqrt(distance_squared3d(&tracked->first, &kit.track_blast)));
			if (tracked->gone)
				snprintf(rest_text, sizeof(rest_text), "gone at tick %ld", tracked->gone_tick), gone++;
			else if (tracked->moved_tick == NONE)
				snprintf(rest_text, sizeof(rest_text), "never moved");
			else if (still_moving)
				snprintf(rest_text, sizeof(rest_text), "still moving"), moving++;
			else
				snprintf(rest_text, sizeof(rest_text), "at rest for %ld ticks", now - tracked->moved_tick);
			if (tracked->path > 0.1f)
				moved++;
			if (ground < 0.0f)
				under++;
			furthest = MAX(furthest, went), fastest = MAX(fastest, tracked->peak);
			/* (with a blast marked every watched object within 6 units of it has a line, moved or not) */
			if (tracked->path > 0.02f || tracked->gone || ground < 0.0f || tracked->corpse ||
				(kit.track_blast_set && distance_squared3d(&tracked->first, &kit.track_blast) < 6.0f * 6.0f))
			kit_event("track", "%s%s %08lx: %.1f %.1f %.1f -> %.1f %.1f %.1f, %.2f units from its start, %.2f along its way, at most %.1f units a second, "
				"%s, %s, watched %ld ticks, %s, %.2f over what is under it, last moved %ld ticks into the watch", tracked->corpse ? "the body of " : "",
				tracked->name, (unsigned long)tracked->object, tracked->first.x,
				tracked->first.y, tracked->first.z, tracked->last.x, tracked->last.y, tracked->last.z, went, tracked->path, tracked->peak, rest_text,
				tracked->gone ? "no place" : ground < 0.0f ? "NOTHING under it within 30 units" : ground < 0.5f ? "on the ground" : "off the ground",
				(tracked->gone ? tracked->gone_tick : now) - tracked->born_tick, blast_text, ground,
				tracked->moved_tick != NONE ? tracked->moved_tick - tracked->born_tick : -1L);
		}
		kit_done(kit.tracked_count > 0, "%d objects: %ld moved, %ld still moving, %ld gone, %ld with nothing under them; furthest %.2f units, fastest %.1f a second",
			(int)kit.tracked_count, moved, moving, gone, under, furthest, fastest);
		kit.tracked_count = 0;
		kit.track_dead = FALSE;
		return;
	}
	case _kit_hijack:
	{
		struct object_datum *vehicle = object_try_and_get(kit.goal_object);
		struct object_datum *occupant = object_try_and_get(kit.hijack_occupant);
		boolean occupant_in = occupant && occupant->object.parent_object_index == kit.goal_object && !TEST_FLAG(occupant->object.damage_flags, _object_dead_bit);
		real_point3d here, at;
		real distance;
		long parent;

		if (unit == NONE || kit_dead(unit) || !vehicle)
		{
			kit_done(FALSE, !vehicle ? "the vehicle is gone" : "he died %.1f units from it", kit.hijack_closest);
			return;
		}
		parent = object_get(unit)->object.parent_object_index;
		object_get_origin(unit, &here);
		object_get_origin(kit.goal_object, &at);
		distance = kit_distance2d(&here, &at);
		kit.hijack_closest = MIN(kit.hijack_closest, distance);
		if (parent == kit.goal_object && kit.board_tick == NONE)
			kit.board_tick = now;
		/* (on it: blows for three seconds, as a boarder strikes; then what became of the enemy) */
		if ((kit.board_tick != NONE && (now - kit.board_tick >= 90 || !occupant_in)) || (!occupant_in && parent == NONE && kit.press_tick != NONE))
		{
			kit_done(TRUE, "%s: %s; the enemy that sat in seat %d %s, health and shield %.0f -> %.0f; %ld ticks", tag_get_name(vehicle->definition_index),
				parent == kit.goal_object ? "boarded" : "not boarded", (int)kit.hijack_seat,
				!occupant || TEST_FLAG(occupant->object.damage_flags, _object_dead_bit) ? "is dead" : occupant_in ? "is still in it" : "is out of it",
				kit.hijack_vitality, occupant ? kit_vitality(kit.hijack_occupant) : 0.0f, now - kit.started_tick);
			if (parent == kit.goal_object)
				platform_log("play kit: hijack: he is in seat %d", (int)unit_get(unit)->unit.parent_seat_index);
			return;
		}
		if (parent == kit.goal_object)
		{
			if ((now / 10) % 2 == 0)
				kit.pad_buttons |= KIT_PAD_B;
		}
		else if (distance > 2.5f)
		{
			if (kit_walk(unit, now, ticks, TRUE, 1.5f, why, sizeof(why)) < 0)
			{
				kit_done(FALSE, "%s", why);
				return;
			}
		}
		else
		{
			real_vector3d to = { at.x - here.x, at.y - here.y, 0.0f };

			if (kit.press_tick == NONE)
				kit.press_tick = now;
			kit_turn_toward(&to, ticks);
			kit_stick_toward(at.x - here.x, at.y - here.y, distance > 1.2f ? 0.7f : 0.0f);
			if ((now - kit.press_tick) % 24 < 20)
				kit.pad_buttons |= kit_action_button();
		}
		if (late)
		{
			short found = NONE, state = unit_find_nearby_seat(unit, kit.goal_object, &found);

			kit_done(FALSE, "%s not boarded: closest %.1f units, the button held %ld ticks beside it (the game offers seat %d, state %d; boarding %s)",
				tag_get_name(vehicle->definition_index), kit.hijack_closest, kit.press_tick != NONE ? now - kit.press_tick : 0L, (int)found, (int)state,
				unit_boarding_allowed(unit, kit.hijack_occupant) ? "allowed" : "not allowed");
		}
		break;
	}
	case _kit_ram:
	{
		struct object_datum *target = object_try_and_get(kit.goal_object);
		long vehicle = unit != NONE ? object_get(unit)->object.parent_object_index : NONE;
		boolean dead = !target || TEST_FLAG(target->object.damage_flags, _object_dead_bit);
		real_point3d here, at;
		real distance, vitality = target ? kit_vitality(kit.goal_object) : 0.0f, moved = 0.0f;

		if (unit == NONE || vehicle == NONE)
		{
			kit_done(FALSE, unit == NONE ? "he died" : "out of the vehicle on the way");
			return;
		}
		object_get_origin(vehicle, &here);
		/* (a frame between two ticks has not moved: the speed is a tick's) */
		if (ticks > 0)
		{
			kit.ram_speed = (real)sqrt(distance_squared3d(&here, &kit.ram_here)) * 30.0f / (real)ticks;
			kit.ram_here = here;
			kit.ram_peak = MAX(kit.ram_peak, kit.ram_speed);
		}
		if (target)
		{
			at = target->object.bounding_sphere_center;
			distance = (real)sqrt(distance_squared3d(&here, &at));
			kit.ram_closest = MIN(kit.ram_closest, distance);
			object_get_origin(kit.goal_object, &at);
			moved = (real)sqrt(distance_squared3d(&at, &kit.shoot_from));
			/* (a meeting: within three units, counted once until he is six away again; its speed the fastest of the approach) */
			if (distance < 4.5f && !kit.ram_near)
			{
				kit.ram_near = TRUE;
				kit.ram_contacts++;
				kit.ram_contact_speed = MAX(kit.ram_contact_speed, kit.ram_speed);
				if (kit.ram_contact_tick == NONE)
					kit.ram_contact_tick = now;
			}
			else if (distance > 8.0f)
				kit.ram_near = FALSE;
		}
		if (dead && kit.ram_enemy)
		{
			kit_done(TRUE, "%s run over and killed: %ld meetings, at %.1f units a second (his fastest %.1f), health and shield %.0f, %ld ticks", kit.text,
				kit.ram_contacts, kit.ram_contact_speed, kit.ram_peak, kit.ram_vitality, now - kit.started_tick);
			return;
		}
		/* (an object: two seconds after the first meeting, how far it went) */
		if (!kit.ram_enemy && (!target || (kit.ram_contact_tick != NONE && now - kit.ram_contact_tick >= 60)))
		{
			kit_done(!target || moved > 0.25f || vitality < kit.ram_vitality, "%s struck at %.1f units a second: %s, moved %.2f units, health %.0f -> %.0f", kit.text,
				kit.ram_contact_speed, target ? "still there" : "gone", moved, kit.ram_vitality, vitality);
			return;
		}
		if (late)
		{
			kit_done(FALSE, "%s not %s: %ld meetings at up to %.1f units a second (his fastest %.1f), closest %.1f units, health and shield %.0f -> %.0f, moved %.2f",
				kit.text, kit.ram_enemy ? "killed" : "struck", kit.ram_contacts, kit.ram_contact_speed, kit.ram_peak, kit.ram_closest, kit.ram_vitality, vitality, moved);
			return;
		}
		if (kit_walk(unit, now, ticks, TRUE, -1.0f, why, sizeof(why)) < 0)
			kit_done(FALSE, "%s (%ld meetings, closest %.1f units)", why, kit.ram_contacts, kit.ram_closest);
		else
			kit.pad_sticks[1] = kit.pad_sticks[1] > 0.0f ? 1.0f : kit.pad_sticks[1];
		break;
	}
	case _kit_grenade:
	{
		real_point3d eye, at = kit.goal;
		real_vector3d to;
		real flat;

		if (unit == NONE)
		{
			kit_done(FALSE, "he died");
			return;
		}
		if (kit_grenades(unit) < kit.grenades_before)
		{
			kit_done(TRUE, "thrown after %ld ticks at %.1f %.1f %.1f", now - kit.started_tick, kit.goal.x, kit.goal.y, kit.goal.z);
			kit.track_blast = kit.goal, kit.track_blast_set = TRUE;
			return;
		}
		if (kit.goal_object != NONE && object_try_and_get(kit.goal_object))
		{
			at = object_get(kit.goal_object)->object.bounding_sphere_center;
			kit.goal = at;
		}
		unit_get_head_position(unit, &eye);
		to.i = at.x - eye.x, to.j = at.y - eye.y, to.k = at.z - eye.z;
		flat = (real)sqrt(to.i * to.i + to.j * to.j);
		/* (over it by a part of the distance: a throw falls) */
		to.k += flat * 0.12f;
		if (kit_turn_toward(&to, ticks) < 0.05f && kit.press_tick == NONE)
			kit.press_tick = now;
		if (kit.press_tick != NONE && (now - kit.press_tick) % 30 < 5)
			kit.pad_buttons |= KIT_PAD_LT;
		if (late)
			kit_done(FALSE, "the grenade button pressed, no grenade left his count (%ld)", kit.grenades_before);
		break;
	}
	case _kit_launcher:
	{
		real_point3d here;

		if (unit == NONE || kit_dead(unit))
		{
			kit_done(FALSE, "he died %s", kit.text[0] ? kit.text : "before it was found");
			return;
		}
		object_get_origin(unit, &here);
		ai_nav_map_update(object_get(unit)->definition_index);
		if (!kit.launch_found)
		{
			if (kit.launch_teleporter)
			{
				long count = ai_nav_hop_count(), k, n = 0;

				/* (the level's ways are made a step a tick: waited for) */
				if (!ai_nav_map_ready() && !late)
					return;
				for (k = 0; k < count; k++)
				{
					struct ai_nav_hop const *hop = ai_nav_hop_get(k);

					if (hop->kind != _ai_nav_hop_teleporter || n++ != kit.launch_index)
						continue;
					kit.goal = hop->entrance;
					kit.launch_exit = hop->exit;
					snprintf(kit.text, sizeof(kit.text), "teleporter %ld", hop->teleporter_index);
					kit.launch_found = TRUE;
					break;
				}
				if (!kit.launch_found)
				{
					kit_done(FALSE, "the level's ways have %ld teleporters (%s)", n, ai_nav_map_ready() ? "all made" : "not all made in time");
					return;
				}
			}
			else
			{
				char const *name = "";
				long slots = h2_phantoms_lift_slots(), k, n = 0;

				/* (walked to: the level's ways are made a step a tick - waited for, as a teleporter's) */
				if (!kit.launch_warp && !kit.launch_step && !ai_nav_map_ready() && !late)
					return;

				kit.pad_count = 0;
				for (k = 0; k < slots; k++)
				{
					real_point3d middle;

					short p;

					if (!h2_phantoms_test_volume(k, &name, &middle))
						continue;
					/* (a pad's volumes - its units', its vehicles' - are one launcher: the first of each place) */
					for (p = 0; p < kit.pad_count && distance_squared3d(&kit.pads[p], &middle) > 3.0f * 3.0f; p++)
						;
					if (p < kit.pad_count)
						continue;
					if (kit.pad_count < KIT_PADS)
						kit.pads[kit.pad_count++] = middle;
					if (n++ != kit.launch_index)
						continue;
					kit.goal = middle;
					snprintf(kit.text, sizeof(kit.text), "%s", strrchr(name, '\\') ? strrchr(name, '\\') + 1 : name);
					kit.launch_found = TRUE;
					break;
				}
				if (!kit.launch_found)
				{
					kit_done(FALSE, "the level has %ld launching volumes", n);
					return;
				}
			}
			kit.launch_middle = kit.goal;
			{
				/* (walked to, or stood at once, on the ground under its middle: a launcher's pad, a lift's foot) */
				real ground = kit.launch_teleporter ? 0.0f : kit_ground_under(NONE, &kit.goal, 12.0f);

				if (ground > 0.0f)
					kit.goal.z -= ground - 0.02f;
			}
			kit.launch_pad = kit.goal;
			kit.launch_beside = FALSE;
			if (kit.launch_warp)
			{
				kit.warped = TRUE;
				object_set_position(unit, &kit.goal, NULL, NULL);
				kit.press_tick = now;
			}
			else if (!kit.launch_teleporter && !kit.launch_step)
			{
				/* (a pad is often an object the AI's surfaces do not cover: the nearest place beside it that they do
				cover, at the pad's own height, is walked to by the level's ways; from there straight on) */
				static real const radii[] = { 1.2f, 2.0f, 3.0f, 4.0f };
				real_point3d from = kit.launch_pad, ground;
				short r, a;

				from.z += 1.0f;
				if (ai_nav_ground_surface(&from, &ground) == NONE || fabs(ground.z - kit.launch_pad.z) > 0.7f)
				{
					for (r = 0; r < NUMBEROF(radii) && !kit.launch_beside; r++)
					{
						real best = 1.0e9f;

						for (a = 0; a < 12; a++)
						{
							real_point3d probe = kit.launch_pad;
							real d;

							probe.x += radii[r] * (real)cos(a * _pi / 6.0), probe.y += radii[r] * (real)sin(a * _pi / 6.0), probe.z += 1.0f;
							if (ai_nav_ground_surface(&probe, &ground) == NONE || fabs(ground.z - kit.launch_pad.z) > 0.7f)
								continue;
							/* (of a ring's places the one nearest him) */
							d = kit_distance2d(&ground, &here);
							if (d < best)
							{
								best = d;
								kit.goal = ground;
								kit.launch_beside = TRUE;
							}
						}
					}
				}
			}
			kit.launch_air = kit.air_events;
			kit.launch_teleports = kit.teleport_events;
			kit.deadline_ms = ms + (kit.launch_warp ? 45000 : 80000);
			return;
		}
		/* (set down beside it: a hop off a lip on the way in is not its throw) */
		if (kit.launch_step && !kit.launch_teleporter && kit.air_events > kit.launch_air && kit.air_up <= 1.5f && kit.air_along <= 5.0f)
			kit.launch_air = kit.air_events;
		/* (walking to it, a flight that began far from it - a ledge stepped off, a jump on the way - is not its throw) */
		if (!kit.launch_teleporter && !kit.launch_warp && kit.air_events > kit.launch_air && kit_distance2d(&kit.air_from, &kit.launch_middle) > 4.0f)
		{
			kit.launch_air = kit.air_events;
			kit.launch_strays++;
		}
		if (kit.launch_teleporter ? kit.teleport_events > kit.launch_teleports : kit.air_events > kit.launch_air)
		{
			if (kit.launch_teleporter)
				kit_done(TRUE, "%s at %.1f %.1f %.1f sent him %s, %.1f units from where the level's ways say it comes out%s", kit.text, kit.launch_middle.x,
					kit.launch_middle.y, kit.launch_middle.z, kit.teleport_text, (real)sqrt(distance_squared3d(&kit.teleport_to, &kit.launch_exit)),
					kit.launch_warp ? " (put in it)" : " (walked in)");
			else
				kit_done(kit.air_up > 1.5f || kit.air_along > 5.0f, "%s at %.1f %.1f %.1f: %s%s", kit.text, kit.launch_middle.x, kit.launch_middle.y,
					kit.launch_middle.z, kit.air_text, kit.launch_warp ? " (put in it)" : kit.launch_step ? " (set down 3 units from it, walked in)" :
					kit.launch_straight_tick != NONE ? " (walked in, the last steps straight on)" : " (walked in)");
			return;
		}
		/* (put in a teleporter's mouth and somewhere else a moment later: sent at once, in the tick the kit's own move hid) */
		if (kit.launch_teleporter && kit.launch_warp && kit.press_tick != NONE && now - kit.press_tick >= 10 &&
			distance_squared3d(&here, &kit.launch_middle) > 4.0f * 4.0f)
		{
			kit_done(TRUE, "%s at %.1f %.1f %.1f sent him at once to %.1f %.1f %.1f, %.1f units from where the level's ways say it comes out (put in it)",
				kit.text, kit.launch_middle.x, kit.launch_middle.y, kit.launch_middle.z, here.x, here.y, here.z,
				(real)sqrt(distance_squared3d(&here, &kit.launch_exit)));
			return;
		}
		/* (in the air or just sent: waited out) */
		if (kit.air && !late)
			return;
		if (kit.launch_step && !kit.launch_teleporter)
		{
			if (kit.launch_step_tick == NONE || now - kit.launch_step_tick >= 3 * 30)
			{
				boolean placed = FALSE;

				while (kit.launch_dir < 8 && !placed)
				{
					real angle = (real)kit.launch_dir++ * _pi / 4.0f;
					real_point3d side = kit.launch_middle;
					real ground;

					side.x += 3.0f * (real)cos(angle), side.y += 3.0f * (real)sin(angle);
					ground = kit_ground_under(unit, &side, 6.0f);
					if (ground < 0.0f)
						continue;
					side.z -= ground - 0.05f;
					kit.warped = TRUE;
					object_set_position(unit, &side, NULL, NULL);
					kit.launch_step_tick = now;
					kit.launch_dirs_tried++;
					placed = TRUE;
				}
				if (!placed)
					kit_done(FALSE, "%s at %.1f %.1f %.1f: set down 3 units from it on %d sides of 8 (the others had no floor) and walked at its middle "
						"for 3 s from each: not thrown", kit.text, kit.launch_middle.x, kit.launch_middle.y, kit.launch_middle.z, (int)kit.launch_dirs_tried);
			}
			else
			{
				real_vector3d to = { kit.launch_middle.x - here.x, kit.launch_middle.y - here.y, 0.0f };

				kit_turn_toward(&to, ticks);
				kit_stick_toward(to.i, to.j, 1.0f);
			}
			break;
		}
		if (kit.press_tick == NONE && kit.launch_straight_tick == NONE && kit.launch_beside && kit_distance2d(&here, &kit.goal) < 0.6f &&
			fabs(here.z - kit.goal.z) < 1.5f)
		{
			/* (at the place beside the pad: now the pad itself, straight on) */
			kit.goal = kit.launch_pad;
			kit.launch_straight_tick = now;
		}
		if (kit.press_tick == NONE && kit.launch_straight_tick != NONE)
		{
			/* (the last steps straight on, as a person walks onto a pad the AI's surfaces do not cover: faced, the stick
			forward, a jump now and then against a lip; eight seconds) */
			real_vector3d to = { kit.goal.x - here.x, kit.goal.y - here.y, 0.0f };

			kit_turn_toward(&to, ticks);
			kit_stick_toward(kit.goal.x - here.x, kit.goal.y - here.y, 1.0f);
			if (now - kit.launch_straight_tick >= 45 && ((now - kit.launch_straight_tick) / 8) % 4 == 0)
				kit.pad_buttons |= KIT_PAD_A;
			if (kit_distance2d(&here, &kit.goal) < 0.5f)
				kit.press_tick = now;
			else if (now - kit.launch_straight_tick >= 8 * 30)
			{
				kit_done(FALSE, "%s at %.1f %.1f %.1f not reached: walked by the level's ways, then straight at it for 8 s: %.1f units from it at %.1f %.1f %.1f",
					kit.text, kit.launch_middle.x, kit.launch_middle.y, kit.launch_middle.z, kit_distance2d(&here, &kit.goal), here.x, here.y, here.z);
				return;
			}
		}
		else if (kit.press_tick == NONE)
		{
			int result = kit_walk(unit, now, ticks, TRUE, 0.5f, why, sizeof(why));
			real away = kit_distance2d(&here, &kit.goal);

			/* (no way further, or none for five seconds, within a few units and not far over or under it: straight on) */
			if ((result < 0 || now - kit.headway_tick >= 5 * 30) && away < 9.0f && fabs(here.z - kit.goal.z) < 3.0f)
			{
				kit.goal = kit.launch_pad;
				kit.launch_straight_tick = now;
			}
			else if (result < 0)
			{
				kit_done(FALSE, "%s at %.1f %.1f %.1f not reached: %s", kit.text, kit.launch_middle.x, kit.launch_middle.y, kit.launch_middle.z, why);
				return;
			}
			if (result > 0)
				kit.press_tick = now;
		}
		else if (now - kit.press_tick >= 4 * 30)
		{
			kit_done(FALSE, "%s at %.1f %.1f %.1f: he stood %s for 4 s at %.1f %.1f %.1f and was not %s", kit.text, kit.launch_middle.x, kit.launch_middle.y,
				kit.launch_middle.z, kit.launch_warp ? "in it" : "under its middle", here.x, here.y, here.z, kit.launch_teleporter ? "sent" : "thrown");
			return;
		}
		else if (!kit.launch_warp)
			kit_stick_toward(kit.goal.x - here.x, kit.goal.y - here.y, 0.5f);   /* (a step on into it) */
		if (late)
			kit_done(FALSE, "%s at %.1f %.1f %.1f: timed out %.1f units from it", kit.text, kit.launch_middle.x, kit.launch_middle.y, kit.launch_middle.z,
				kit_distance2d(&here, &kit.goal));
		break;
	}
	case _kit_fall:
		if (kit.air_events > kit.launch_air)
			kit_done(TRUE, "let go %.1f units up: %s", kit.fall_height, kit.air_text);
		else if (unit == NONE || kit_dead(unit))
			kit_done(TRUE, "let go %.1f units up: he died (health and shield %.0f before)", kit.fall_height, kit.fall_vitality);
		else if (late)
			kit_done(FALSE, "let go %.1f units up: no landing seen in 15 s (in the air: %s)", kit.fall_height, kit.air ? "yes" : "no");
		break;
	}
	if (unit != NONE)
		kit.alive_before = !kit_dead(unit);
}

/* ---------- private code: the state line */

static size_t kit_state_player(char *out, size_t size, long unit, struct player_datum *player)
{
	struct unit_datum *own = unit_get(unit);
	struct player_control *control = player_control_get(0);
	real_point3d here;
	size_t at = 0;
	short k, listed = 0;
	char name[160], text[200];
	long newest = NONE;

	object_get_origin(unit, &here);
	at += (size_t)snprintf(out + at, size - at, ",\"pos\":[%.2f,%.2f,%.2f],\"yaw\":%.1f,\"pitch\":%.1f,\"health\":%.2f,\"shield\":%.2f,\"dead\":%s",
		here.x, here.y, here.z, control->desired_angles.yaw * 180.0f / _pi, control->desired_angles.pitch * 180.0f / _pi,
		own->object.body_vitality, own->object.shield_vitality, kit_dead(unit) ? "true" : "false");
	at += (size_t)snprintf(out + at, size - at, ",\"weapons\":[");
	for (k = 0; k < MAXIMUM_WEAPONS_PER_UNIT; k++)
	{
		struct weapon_datum *weapon = own->unit.weapon_object_indices[k] != NONE ? weapon_try_and_get(own->unit.weapon_object_indices[k]) : NULL;

		if (!weapon)
			continue;
		kit_json_string(name, sizeof(name), kit_short_name(weapon->definition_index));
		at += (size_t)snprintf(out + at, size - at, "%s{\"name\":%s,\"held\":%s,\"loaded\":%d,\"reserve\":%d,\"age\":%.2f,\"heat\":%.2f}", listed++ ? "," : "",
			name, k == own->unit.current_weapon_index ? "true" : "false", (int)weapon->weapon.magazines[0].rounds_loaded,
			(int)weapon->weapon.magazines[0].rounds_total, weapon->weapon.age, weapon->weapon.heat);
	}
	at += (size_t)snprintf(out + at, size - at, "],\"grenades\":[%d,%d", (int)own->unit.grenade_counts[0], (int)own->unit.grenade_counts[1]);
	if (mcc_grenades_active())
		at += (size_t)snprintf(out + at, size - at, ",%d,%d", (int)mcc_grenades_get(unit, 2), (int)mcc_grenades_get(unit, 3));
	at += (size_t)snprintf(out + at, size - at, "],\"zoom\":%d", (int)own->unit.current_zoom_level);
	if (own->object.parent_object_index != NONE && object_try_and_get(own->object.parent_object_index))
	{
		kit_json_string(name, sizeof(name), kit_short_name(object_get(own->object.parent_object_index)->definition_index));
		at += (size_t)snprintf(out + at, size - at, ",\"vehicle\":%s,\"seat\":%d", name, (int)own->unit.parent_seat_index);
	}
	if (halo3_mode_active() && h3_equipment_carried(0))
	{
		kit_json_string(name, sizeof(name), h3_equipment_carried(0));
		at += (size_t)snprintf(out + at, size - at, ",\"equipment\":%s", name);
	}
	/* (who hurt him last: the newest of the unit's attackers) */
	for (k = 0; k < MAXIMUM_ATTACKERS_PER_UNIT; k++)
	{
		if (own->unit.attackers[k].object_index != NONE && own->unit.attackers[k].game_time_stamp != (unsigned long)NONE &&
			(newest == NONE || own->unit.attackers[k].game_time_stamp > own->unit.attackers[newest].game_time_stamp))
			newest = k;
	}
	if (newest != NONE)
	{
		struct object_datum *attacker = object_try_and_get(own->unit.attackers[newest].object_index);

		kit_json_string(name, sizeof(name), attacker ? kit_short_name(attacker->definition_index) : "gone");
		at += (size_t)snprintf(out + at, size - at, ",\"hurt_by\":{\"who\":%s,\"tick\":%lu,\"total\":%.2f}", name,
			own->unit.attackers[newest].game_time_stamp, own->unit.attackers[newest].damage_inflicted);
	}
	if (player)
		at += (size_t)snprintf(out + at, size - at, ",\"kills\":%d,\"deaths\":%d,\"team\":%ld", (int)player->statistics.kills[0],
			(int)player->statistics.deaths, (long)player->team_index);
	/* (the enemies and allies nearest him) */
	{
		struct { long index; real distance; boolean ally; } nearest[2][KIT_NEAR];
		short counts[2] = { 0, 0 }, side;
		struct object_iterator iterator;
		struct object_datum *object;
		real_point3d eye;

		unit_get_head_position(unit, &eye);
		object_iterator_new(&iterator, _object_mask_biped, 0);
		while ((object = object_iterator_next(&iterator)) != NULL)
		{
			boolean ally = FALSE;
			real distance;
			short place;

			if (!kit_enemy(unit, iterator.index, &ally) && !ally)
				continue;
			side = ally ? 1 : 0;
			distance = (real)sqrt(distance_squared3d(&object->object.bounding_sphere_center, &eye));
			for (place = counts[side]; place > 0 && nearest[side][place - 1].distance > distance; place--)
			{
				if (place < KIT_NEAR)
					nearest[side][place] = nearest[side][place - 1];
			}
			if (place < KIT_NEAR)
			{
				nearest[side][place].index = iterator.index;
				nearest[side][place].distance = distance;
				if (counts[side] < KIT_NEAR)
					counts[side]++;
			}
		}
		for (side = 0; side < 2; side++)
		{
			at += (size_t)snprintf(out + at, size - at, ",\"%s\":[", side ? "allies" : "enemies");
			for (k = 0; k < counts[side] && at + 200 < size; k++)
			{
				struct object_datum *other = object_get(nearest[side][k].index);
				real_point3d center = other->object.bounding_sphere_center;
				real bearing = ((real)atan2(center.y - eye.y, center.x - eye.x) - control->desired_angles.yaw) * 180.0f / _pi;

				while (bearing > 180.0f)
					bearing -= 360.0f;
				while (bearing < -180.0f)
					bearing += 360.0f;
				kit_json_string(text, sizeof(text), kit_short_name(other->definition_index));
				at += (size_t)snprintf(out + at, size - at, "%s{\"kind\":%s,\"dist\":%.1f,\"bearing\":%.0f,\"seen\":%s,\"health\":%.2f}", k ? "," : "", text,
					nearest[side][k].distance, bearing, kit_sees(unit, &eye, &center, nearest[side][k].index) ? "true" : "false",
					other->object.body_vitality);
			}
			at += (size_t)snprintf(out + at, size - at, "]");
		}
	}
	return at;
}

static void kit_state_line(void)
{
	static char line[16384];
	struct player_datum *player;
	long unit = kit_unit(&player);
	size_t at = 0, size = sizeof(line) - 64;
	char text[1600], name[400];
	struct play_kit_menu menu;
	char const *which = "";
	short k, frame = (short)!kit.hud_now;

	kit_json_string(name, sizeof(name), game_in_progress() ? cache_file_loaded_map_name() : "");
	at += (size_t)snprintf(line + at, size - at, "{\"tick\":%ld,\"ms\":%lu,\"title\":%d,\"map\":%s,\"in_level\":%s", game_in_progress() ? (long)game_time_get() : -1L,
		system_milliseconds(), halo2_mode_game(), name, kit_in_level() ? "true" : "false");
	if (unit != NONE)
		at += kit_state_player(line + at, size - at, unit, player);
	else if (kit_in_level())
		at += (size_t)snprintf(line + at, size - at, ",\"dead\":true");
	/* (the game: its type, the scores, the time left; a mission: its difficulty) */
	if (kit_in_level() && game_engine_running())
	{
		struct game_variant *variant = game_engine_get_variant();
		char const *type = halo3_mode_active() && variant && h3_gametypes_variant_name(variant) ? h3_gametypes_variant_name(variant) :
			game_engine ? game_engine->name : "";
		long limit = (long)game_variant_options_get()->time_limit;

		kit_json_string(name, sizeof(name), type);
		at += (size_t)snprintf(line + at, size - at, ",\"game\":{\"type\":%s,\"teams\":%s,\"scores\":[%ld,%ld],\"left\":%ld}", name,
			game_engine_has_teams() ? "true" : "false", game_engine_get_team_score(0), game_engine_get_team_score(1),
			limit > 0 ? limit * 60 - (long)game_time_get() / 30 : -1L);
	}
	else if (kit_in_level())
		at += (size_t)snprintf(line + at, size - at, ",\"game\":{\"type\":\"campaign\",\"difficulty\":%d}", (int)game_difficulty_level_get());
	if (kit_in_level() && cinematic_in_progress())
	{
		long cinematic_frame = 0, frames = 0;
		char const *cinematic = halo2_mode_game() == 3 ? h3_cinematic_playing(&cinematic_frame, &frames) : NULL;

		kit_json_string(name, sizeof(name), cinematic ? cinematic : "");
		at += (size_t)snprintf(line + at, size - at, ",\"cinematic\":{\"name\":%s,\"frame\":%ld,\"frames\":%ld,\"skippable\":%s}", name, cinematic_frame, frames,
			cinematic_can_be_skipped() ? "true" : "false");
	}
	/* (the objective text: a Halo 3 mission's line on screen, a Halo 2 mission's objectives) */
	text[0] = 0;
	if (kit_in_level() && halo2_mode_game() == 3 && !game_engine_running())
	{
		wchar_t const *words = NULL;

		if (h3_campaign_text_line(&words) && words)
			play_kit_text(words, text, sizeof(text) / 4);
	}
	else if (kit_in_level() && halo2_mode_game() == 2 && !game_engine_running())
		h2_script_text_objectives_list(text, sizeof(text) / 4);
	if (text[0])
	{
		char quoted[1700];

		kit_json_string(quoted, sizeof(quoted), text);
		at += (size_t)snprintf(line + at, size - at, ",\"objective\":%s", quoted);
	}
	/* (the HUD's widgets drawn in the last whole frame) */
	at += (size_t)snprintf(line + at, size - at, ",\"hud\":[");
	for (k = 0; k < kit.hud_count[frame] && at + KIT_HUD_NAME + 8 < size; k++)
	{
		kit_json_string(name, sizeof(name), kit.hud[frame][k]);
		at += (size_t)snprintf(line + at, size - at, "%s%s", k ? "," : "", name);
	}
	at += (size_t)snprintf(line + at, size - at, "]");
	if (kit_menu_read(&menu, PLAY_KIT_MENU_READ, &which))
	{
		kit_json_string(name, sizeof(name), menu.screen);
		at += (size_t)snprintf(line + at, size - at, ",\"menu\":{\"kind\":\"%s\",\"screen\":%s,\"focus\":%d,\"rows\":[", which, name, (int)menu.focus);
		for (k = 0; k < menu.row_count && at + PLAY_KIT_MENU_TEXT * 2 < size; k++)
		{
			kit_json_string(name, sizeof(name), menu.rows[k]);
			at += (size_t)snprintf(line + at, size - at, "%s%s", k ? "," : "", name);
		}
		at += (size_t)snprintf(line + at, size - at, "]}");
	}
	if (kit.active)
	{
		kit_json_string(name, sizeof(name), kit.active_text);
		at += (size_t)snprintf(line + at, size - at, ",\"running\":%s,\"queued\":%d", name, (int)kit.queue_count);
	}
	snprintf(line + at, sizeof(line) - at, "}");
	kit_emit(line);
}

/* ---------- private code: the commands' file and the sound's */

static void kit_queue_push(char const *text)
{
	char *slot;
	size_t length;

	while (*text == ' ' || *text == '\t')
		text++;
	if (!*text || *text == '#')
		return;
	if (kit.queue_count >= KIT_QUEUE)
	{
		platform_log("play kit: %d commands wait already: \"%s\" dropped", KIT_QUEUE, text);
		return;
	}
	slot = kit.queue[(kit.queue_first + kit.queue_count) % KIT_QUEUE];
	snprintf(slot, KIT_COMMAND, "%s", text);
	length = strlen(slot);
	while (length > 0 && (slot[length - 1] == '\n' || slot[length - 1] == '\r' || slot[length - 1] == ' '))
		slot[--length] = 0;
	kit.queue_count++;
}

/* the whole lines added to the commands' file since it was read last */
static void kit_commands_poll(void)
{
	FILE *file;
	char text[KIT_COMMAND * 2];
	boolean full = FALSE;

	if (!kit.commands_path[0] || !(file = fopen(kit.commands_path, "r")))
		return;
	if (fseek(file, kit.commands_offset, SEEK_SET) == 0)
	{
		while (fgets(text, sizeof(text), file))
		{
			boolean stop = !strncmp(text, "stop", 4);

			if (!strchr(text, '\n'))
				break;      /* (a line still being written) */
			/* (a long script: the lines the queue has no room for stay in the file until it has; only a "stop" among
			them is looked for) */
			if (kit.queue_count >= KIT_QUEUE && !stop)
			{
				full = TRUE;
				continue;
			}
			if (!full || stop)
				kit.commands_offset = ftell(file);
			if (full && !stop)
				continue;
			/* ("stop" ends the command running at once, the ones before it in the queue dropped) */
			if (stop)
			{
				full = FALSE;
				kit.queue_count = 0;
				if (kit.active == _kit_key)
					kit_key(kit.key_code, FALSE);
				if (kit.active)
					kit_done(FALSE, "stopped");
				continue;
			}
			kit_queue_push(text);
		}
	}
	fclose(file);
}

static void kit_wav_header(FILE *file, unsigned long frames, int channels, int rate)
{
	unsigned char header[44];
	unsigned long bytes = frames * (unsigned long)channels * 4;
	unsigned long values[] = { 36 + bytes, 16, (unsigned long)rate, (unsigned long)rate * (unsigned long)channels * 4, bytes };
	static int const offsets[] = { 4, 16, 24, 28, 40 };
	int k, b;

	memcpy(header, "RIFF\0\0\0\0WAVEfmt \0\0\0\0\3\0\0\0\0\0\0\0\0\0\0\0\0\0\40\0data\0\0\0\0", 44);
	header[22] = (unsigned char)channels;
	header[32] = (unsigned char)(channels * 4);
	for (k = 0; k < 5; k++)
	{
		for (b = 0; b < 4; b++)
			header[offsets[k] + b] = (unsigned char)(values[k] >> (8 * b));
	}
	fseek(file, 0, SEEK_SET);
	fwrite(header, 1, sizeof(header), file);
	fseek(file, 0, SEEK_END);
}

/* ---------- public code */

boolean play_kit_on(void)
{
	return kit.read && kit.on;
}

void play_kit_text(wchar_t const *in, char *out, long size)
{
	long at = 0;

	/* (the menus' text is 16-bit; written as UTF-8) */
	for (; in && *in && at + 4 < size; in++)
	{
		unsigned long c = (unsigned long)*in & 0xFFFF;

		if (c == '\r' || c == '\n')
			c = ' ';
		if (c < 0x80)
			out[at++] = (char)c;
		else if (c < 0x800)
			out[at++] = (char)(0xC0 | (c >> 6)), out[at++] = (char)(0x80 | (c & 0x3F));
		else
			out[at++] = (char)(0xE0 | (c >> 12)), out[at++] = (char)(0x80 | ((c >> 6) & 0x3F)), out[at++] = (char)(0x80 | (c & 0x3F));
	}
	if (size > 0)
		out[at] = 0;
}

void play_kit_menu_row(struct play_kit_menu *menu, char const *text, boolean focused)
{
	if (menu->row_count >= PLAY_KIT_MENU_ROWS)
		return;
	snprintf(menu->rows[menu->row_count], PLAY_KIT_MENU_TEXT, "%s", text);
	if (focused)
		menu->focus = menu->row_count;
	menu->row_count++;
}

void play_kit_hud_frame(void)
{
	if (!play_kit_on())
		return;
	kit.hud_now = (short)!kit.hud_now;
	kit.hud_count[kit.hud_now] = 0;
}

void play_kit_hud_element(char const *name)
{
	short frame = kit.hud_now, k;

	if (!play_kit_on() || !name)
		return;
	for (k = 0; k < kit.hud_count[frame]; k++)
	{
		if (!strncmp(kit.hud[frame][k], name, KIT_HUD_NAME - 1))
			return;
	}
	if (kit.hud_count[frame] < KIT_HUD_ELEMENTS)
		snprintf(kit.hud[frame][kit.hud_count[frame]++], KIT_HUD_NAME, "%s", name);
}

void play_kit_command(char const *text)
{
	kit_settings();
	if (!kit.on)
	{
		platform_log("play kit: \"%s\" not taken: debug.play_kit is off", text);
		return;
	}
	kit_queue_push(text);
}

void play_kit_sound_frames(float const *frames, unsigned long count, int channels, int rate)
{
	if (!kit_sound.open || !count)
		return;
	pthread_mutex_lock(&kit_sound.lock);
	if (!kit_sound.file && kit_sound.path[0])
	{
		kit_sound.file = fopen(kit_sound.path, "wb");
		kit_sound.channels = channels;
		kit_sound.rate = rate;
		kit_sound.frames = kit_sound.header_frames = 0;
		if (kit_sound.file)
			kit_wav_header(kit_sound.file, 0, channels, rate);
		else
			kit_sound.open = 0;
	}
	if (kit_sound.file && channels == kit_sound.channels)
	{
		fwrite(frames, sizeof(float) * (size_t)channels, count, kit_sound.file);
		kit_sound.frames += count;
		/* (the header made good every second: a run cut short leaves a whole file) */
		if (kit_sound.frames - kit_sound.header_frames >= (unsigned long)rate)
		{
			kit_sound.header_frames = kit_sound.frames;
			kit_wav_header(kit_sound.file, kit_sound.frames, channels, rate);
			fflush(kit_sound.file);
		}
	}
	pthread_mutex_unlock(&kit_sound.lock);
}

void play_kit_update(void)
{
	unsigned long ms;
	struct player_datum *player;
	long unit;

	kit_settings();
	if (!kit.on)
		return;
	/* (these modes' games only: a Halo 1 game is left as it is) */
	if (!halo2_mode_active())
		return;
	ms = system_milliseconds();
	if (kit_sound.path[0] && !kit.sound_begun)
	{
		/* (from the start, unless "sound stop" says otherwise later) */
		kit.sound_begun = TRUE;
		kit_sound.open = 1;
	}
	if (ms - kit.commands_polled >= 250 || !kit.commands_polled)
	{
		kit.commands_polled = ms ? ms : 1;
		kit_commands_poll();
	}
	/* (his death and his return, a seat taken or left: lines of their own) */
	unit = kit_unit(&player);
	if (kit_in_level())
	{
		boolean alive = unit != NONE && !kit_dead(unit);
		long vehicle = unit != NONE ? object_get(unit)->object.parent_object_index : NONE;
		static real_point3d here = { 0.0f, 0.0f, 0.0f };   /* (where he last stood: a dead man has no unit) */

		if (unit != NONE)
			object_get_origin(unit, &here);
		if (alive != kit.alive_before && kit.active != _kit_fight)
		{
			kit_event(alive ? "spawned" : "died", "at %.1f %.1f %.1f", here.x, here.y, here.z);
			kit.alive_before = alive;
		}
		if (vehicle != kit.vehicle_before && kit.active != _kit_exit)
		{
			if (vehicle != NONE && object_try_and_get(vehicle))
				kit_event("seat", "in %s, seat %d", tag_get_name(object_get(vehicle)->definition_index), (int)unit_get(unit)->unit.parent_seat_index);
			else if (unit != NONE)
				kit_event("seat", "out of the vehicle at %.1f %.1f %.1f", here.x, here.y, here.z);
			kit.vehicle_before = vehicle;
		}
	}
	if (kit.sturdy && unit != NONE && !kit_dead(unit))
	{
		struct object_datum *own = object_get(unit);

		own->object.body_vitality = 1.0f;
		/* (after "hurt" the shield is the game's to refill - still nothing taken - until "sturdy" is said again) */
		if (!kit.hurt)
			own->object.shield_vitality = 1.0f;
		/* (and nothing taken between two passes: a burst and a head shot inside one slow frame killed him all the same) */
		SET_FLAG(own->object.damage_flags, _object_cannot_take_damage_bit, TRUE);
		kit.sturdy_unit = unit;
	}
	else if (!kit.sturdy && kit.sturdy_unit != NONE)
	{
		struct object_datum *own = object_try_and_get(kit.sturdy_unit);

		if (own)
			SET_FLAG(own->object.damage_flags, _object_cannot_take_damage_bit, FALSE);
		kit.sturdy_unit = NONE;
	}
	if (!kit.active && kit.queue_count > 0)
	{
		char command[KIT_COMMAND];

		snprintf(command, sizeof(command), "%s", kit.queue[kit.queue_first]);
		kit.queue_first = (short)((kit.queue_first + 1) % KIT_QUEUE);
		kit.queue_count--;
		kit_begin(command);
	}
	if (kit_in_level())
	{
		long tick = (long)game_time_get(), passed = tick - kit.self_tick;

		/* (once a game tick: a frame between two ticks has nothing new) */
		if (passed != 0)
		{
			kit.self_tick = tick;
			if (passed < 0 || passed > 30)
				passed = 1, kit.self_valid = FALSE;
			kit_self_watch(kit_unit(NULL), tick, passed);
			kit_track_update(kit_unit(NULL), tick, passed);
		}
	}
	else
		kit.self_valid = FALSE, kit.air = FALSE, kit.in_water = FALSE, kit.tracked_count = 0;
	if (kit.active)
		kit_run();
	/* (the pad, held for the next reads: nothing held, nothing touched - a person's own pad plays. A tap's and a
	   shoot's let-go is sent too: the last press's hold would otherwise cover a 2-tick release, and a weapon that
	   fires once a pull would not see the trigger let go) */
	if (kit.active && (kit.active == _kit_tap || kit.active == _kit_shoot || kit.pad_buttons || kit.pad_sticks[0] != 0.0f || kit.pad_sticks[1] != 0.0f || kit.pad_sticks[2] != 0.0f ||
		kit.pad_sticks[3] != 0.0f))
		test_input_hold_pad(kit.pad_sticks[0], kit.pad_sticks[1], kit.pad_sticks[2], kit.pad_sticks[3], kit.pad_buttons, 3);
	if ((kit.state_file || kit.state_to_log) && (ms - kit.state_written >= 1000 || !kit.state_written || kit.state_asked))
	{
		kit.state_asked = FALSE;
		kit.state_written = ms ? ms : 1;
		kit_state_line();
	}
}

#endif
