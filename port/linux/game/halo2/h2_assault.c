/*
H2_ASSAULT.C

Halo 2's Assault (port), on a Halo 2 level: a team carries a bomb to the
other team's plate, arms it there, and scores when it goes off.

The rules, from the behavior of Halo 2's capture the flag and assault
engine in Kirk's Halo 2 decompilation (one engine for both: the assault
side's choices noted below) and the settings of MCC's Halo 2 game variant
files (halo2/game_variants: 29_multi_bomb, 30_single_bomb, 31_single_bomb_fast,
32_neutral_bomb, 33_blast_resort):

- The map's bombs: its scenario's netgame flags of type 2 (Halo 2's "assault
  bomb spawn"), one a team (team 0 red, 1 blue) and the neutral one (a flag
  of the neutral game only, its flags' bit 2); its plates: type 3 (Halo 2's
  "assault bomb return"), each in its team's base. A flag's flags say which
  games it is in: bit 0 the multi bomb game's, bit 1 the single bomb's,
  bit 2 the neutral bomb's (a flag of none: every game's).
- Multi bomb: each team has its own bomb at its spawn and carries it to the
  other team's plate. Single bomb: one team defends its plate, the other
  attacks with its bomb; the sides switch every round. Neutral bomb: one bomb
  in the middle, either team carries it to the other's plate.
- A bomb is picked up by running over it: only its own team's (multi, single
  bomb), anyone (neutral). A bomb planted is no one's to pick up. With the
  variant's touch return (bit 2 of MCC's flags at 0xF0) a defender running
  over an enemy's dropped bomb sends it home.
- The carrier standing within a world unit of a plate he may arm (another
  team's: in single bomb the defenders') arms the bomb: after the variant's
  arming time there (MCC's 0x108: 5 s, neutral 10 s) it is planted on the
  plate, out of everyone's hands ("Bomb planted!"), and goes off after the
  fuse (MCC's 0x10A: 3 s). Leaving the plate or dying loses the arming done,
  unless sticky arming (bit 5) keeps it with the bomb until it goes home.
- It goes off: everyone within its blast dies (the plate's team's players
  are the carrier's kills, his own team's count nothing), the carrier and
  his team score a point ("#cause_team scored!"), and the bomb is home again.
- A dropped bomb no one carries goes home after the variant's reset time
  (MCC's 0xF4: 30 s, the fast game's 20 s). The countdown waits while a
  player who could carry it stands within the multiplayer globals' reset
  stop distance of it (one riding by in a vehicle, say).
- The carrier runs at the variant's speed (MCC's 0xF8: 0 slow, 0.75 times;
  1 normal; 2 fast, 1.25 times - every MCC Assault game but Blast Resort is
  slow), given back over a second and a half as Halo 2's CTF and Oddball
  carriers' (h2_rules.c, which also gives him the carrier's extra damage).
- The carrier takes no driver's seat and no gunner's: Halo 2's bomb weapon
  is flagged "prevents driving" and "prevents gunning" (its weapon flags'
  bits 20 and 21, read from the map), which a unit entering a seat of that
  kind is refused by, unless the variant allows it (bit 4 of MCC's flags, set
  in no MCC game). He may ride as a passenger.
- No defusing: Halo 2's Assault has none. A planted bomb is no one's to
  touch and goes off when its fuse is done.
- Rounds (MCC's rounds at 0x4C, score to win a round at 0x50, round time at
  0x54): the round ends when a team reaches the score to win it, or its time
  runs out (with sudden death, bit 1, not while a bomb is carried or armed);
  every player starts again at a spawn of his team, the bombs go home, and
  in single bomb the defenders change. The game ends after its rounds (or,
  of one round, when a team has the score to win), the most points winning.

The bomb is Halo 2's own weapon (h2_weapons.c's "assault_bomb", made on the
stand-in's ball as the oddball is); where the level's file has none made,
or with HALO_ASSAULT_FLAG_MODEL=1, the stand-in flag of the player's Halo
map, as CTF's.

Built on CTF: an Assault game type is a CTF variant with Assault's magic and
settings in the variant's bytes past CTF's own (struct assault_variant here;
CTF's own bytes zero), its engine CTF's with these callbacks over it
(assault_engine_get, the hooks in game_engine.c); on a Halo CE map it is CTF.

Host authoritative: only the host (a local game's machine, a network game's
host) moves the bombs, arms them and scores; its clients take the bombs'
objects, carriers, arming, rounds, scores and the events told from the game
type's state it sends (assault_write_network_state, in CTF's place, the
game engine's existing state message) and check every value before taking
it. No new message kind.

HALO_ASSAULT_LOG=1 logs the bombs, scores and rounds once a second, on a
host and on a client (what it has from the host). HALO_ASSAULT_TEST=<s> has
the host play the objective: every that many seconds the last player is
stood on his bomb, two seconds later on the plate it arms at, and kept there
while it arms; HALO_ASSAULT_TEST_DEFENDER=1 has blue defend first in single
bomb (the test's player is red); HALO_ASSAULT_TEST_SEATS=1 has the test's
carrier stood by the nearest vehicle instead of the plate, and logs which
of its seats he may take; HALO_ASSAULT_TEST_CARRIER_DRIVES=1 plays with the
variant's "carrier drives" setting on; HALO_ASSAULT_TEST_DROP=1 has the
test's carrier drop the bomb once a third armed; HALO_ASSAULT_TEST_PLAYER=N
has the player of absolute index N play it, not the last;
HALO_ASSAULT_TEST_DEFENDER=N stands the player of absolute index N on his
team's plate while a bomb is planted there. On a Halo 3 level,
HALO_ASSAULT_TEST_ARMING=<s> arms in that many seconds and
HALO_ASSAULT_TEST_ARMING_TRAITS=<trait set> is had while arming (h3_gametypes.c):
the levels' own variants arm at once, with no arming traits.
*/

#include "cseries.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/game_globals.h"
#include "game/players.h"
#include "game/players_runtime.h"
#include "interface/hud_messaging.h"
#include "items/items.h"
#include "items/projectile_definitions.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "math/real_math.h"
#include "objects/damage.h"
#include "memory/data.h"
#include "effects/effects.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_groups.h"
#include "text/unicode.h"
#include "units/unit_definitions.h"
#include "units/units.h"

#include "h2_cache.h"
#include "h2_assault.h"
#include "h3_results.h"
#include "h2_medals.h"
#include "h2_rules.h"
#include "h3_variants.h"
#include "lang.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- the platform's and the game's */

void platform_log(char const *format, ...);
boolean network_game_distributed_client(void);
byte distributed_player_to_byte(long player_index);
long distributed_player_from_byte(byte player_index);
boolean h2_rules_level(void);
boolean h3_level_direct_loaded(void);
void game_engine_play_h2_announcement(char const *h2_name);
/* h2_hud.c's: Halo 2's multiplayer events (the line for one audience, the
announcer's line of one), the count read for the level */
int h2_hud_mp_event_line(int kind, int event, int audience, long cause_player_index, long effect_player_index, long effect_team,
	wchar_t *out, long out_count);
char const *h2_hud_mp_event_audience_sound(int kind, int event, int audience);
long h2_hud_mp_event_count(void);
/* h3_hud_messages.c's: an event of the level's lists told (FALSE: the level has none such); h3_gametypes.c's: the
level's built-in variant the game plays by */
boolean h3_hud_messages_event(int list, int event, long cause_player_index, long cause_team, long effect_team);
struct h3_variant_settings const *h3_gametypes_assault_settings(long mode);
/* h3_medals.c's: the general event list's sudden death told */
void h3_medals_sudden_death(void);
/* network_damage.c's, damage.c's */
void network_damage_host_kill_for_player(long object_index, long player_index);
void damage_kill_object_no_statistics(long object_index);
/* game_engine_ctf.c's, game_engine.c's */
extern struct game_engine ctf_engine;
struct game_variant *build_game_variant_ctf(struct game_variant *variant);

/* ---------- constants */

enum
{
	H2A_PLAYERS = HALO_PORT_MAXIMUM_NETWORK_PLAYERS,
	H2A_TEAMS = 2,
	/* the bombs: red's, blue's, the neutral one */
	H2A_SLOTS = 3,
	H2A_NEUTRAL = 2,
	H2A_MAXIMUM_PLATES = 8,
	/* (a Halo 3 level's bomb spawn points: each slot's for each kind of game) */
	H3A_MAXIMUM_SPAWNS = 12,
	H2A_NONE = 0xFF,
	/* (Halo 3's sudden death: h2a.h3_sudden_state) */
	H2A_SUDDEN_NONE = 0,
	H2A_SUDDEN_ON,
	H2A_SUDDEN_ENDING,
	/* Halo 2's multiplayer events of Assault (the multiplayer globals'
	assault block: its events' display strings) */
	H2A_EVENTS_KIND = 8,
	H2A_EVENT_GAME = 0,
	H2A_EVENT_TAKEN = 1,
	H2A_EVENT_DROPPED = 2,
	H2A_EVENT_RETURNED_BY = 3,
	H2A_EVENT_RESET = 4,
	H2A_EVENT_SCORED = 5,
	H2A_EVENT_SIDES = 6,
	H2A_EVENT_PLANTED = 13,
	H2A_EVENT_ARMING = 14,
	/* (a player by his team's dropped bomb, its reset waiting) */
	H2A_EVENT_CONTESTED = 16,
	/* Halo 3's own (its assault event list's numbers): a defender disarmed the bomb, the bomb armed, the neutral
	bomb gone home; and the sides changed, which Halo 3 tells from its capture the flag list */
	H2A_EVENT_DISARMED = 12,
	H2A_EVENT_ARMED = 15,
	H2A_EVENT_NEUTRAL_RESET = 17,
	H2A_EVENTS_LAST = 17,
	H3A_CTF_EVENT_SIDES = 7,
	/* the audiences */
	H2A_AUDIENCE_CAUSE_PLAYER = 0,
	H2A_AUDIENCE_CAUSE_TEAM = 1,
	H2A_AUDIENCE_EFFECT_TEAM = 3,
	H2A_AUDIENCE_ALL = 4,
	/* the events a client is told of, kept for it (a ring) */
	H2A_EVENT_RING = 8,
	H2A_NETWORK_STATE_VERSION = 1,
	/* the goals (nav points): each bomb's, then each plate's */
	H2A_GOAL_BOMB = 0,
	H2A_GOAL_PLATE = 3,
	/* the blast drawn: the globals' grenades' explosions */
	H2A_BLAST_EFFECTS = 2,
};

/* the plate's arming reach (world units: the decompilation's squared
distance under 1), how near home a bomb is at home, its blast's reach where
the map's damage effect is not read */
#define H2A_ARM_RADIUS 1.0f
#define H2A_HOME_RADIUS 1.0f
#define H2A_BLAST_RADIUS 2.5f
/* (the reach of a player by a dropped bomb that stops its reset, where the
multiplayer globals' is not read) */
#define H2A_RESET_STOP_RADIUS 1.0f
/* (a Halo 3 level: the bomb made this much over its spawn point and the goal area's place, as Halo 3's CTF flags are
over their stands - the original sets them on the objects' markers, which this engine does not make; a stand-in) */
#define H3A_PLACE_LIFT 0.25f
/* (a Halo 3 goal area of no size in the level's files: a cylinder this wide and high; a stand-in) */
#define H3A_AREA_RADIUS 1.0f
#define H3A_AREA_HEIGHT 1.0f
/* Halo 2's weapon flags: "prevents driving", "prevents gunning" */
#define H2A_WEAPON_PREVENTS_DRIVING (1UL << 20)
#define H2A_WEAPON_PREVENTS_GUNNING (1UL << 21)
/* (the same flags: its holder throws no grenades) */
#define H2A_WEAPON_PREVENTS_GRENADES (1UL << 6)

/* the game's scores no state may pass */
#define H2A_MAXIMUM_SCORE 10000L

/* ---------- the variant */

enum
{
	/* 'ASLT' */
	ASSAULT_VARIANT_MAGIC = 0x544C5341,
	ASSAULT_VARIANT_VERSION = 1,
};

enum
{
	_assault_multi_bomb = 0,
	_assault_single_bomb,
	_assault_neutral_bomb,
	NUMBER_OF_ASSAULT_MODES
};

/* MCC's flags (0xF0) */
enum
{
	_assault_sudden_death_bit = 1,
	_assault_touch_return_bit = 2,
	/* (the carrier may drive and gun) */
	_assault_carrier_drives_bit = 4,
	_assault_sticky_arming_bit = 5,
	/* (this engine's: on a Halo 3 level the arming time is the variant's own - the lobby's BOMB ARMING TIME -, not
	its level's built-in variant's) */
	_assault_own_arming_bit = 7,
};

/* the longest arming time Halo 3's Assault keeps (its variant's range) and Halo 2's */
#define H3A_MAXIMUM_ARMING_SECONDS 30
#define H2A_MAXIMUM_ARMING_SECONDS 15

/* an Assault game type's settings, in the variant's bytes where CTF's are
(CTF's own first, zero) */
struct assault_variant
{
	byte ctf[8];
	unsigned long magic;
	byte version;
	byte mode;
	byte arming_seconds;
	byte fuse_seconds;
	short reset_seconds;
	byte flags;
	byte carrier_speed;
	byte enemy_bomb_waypoint;
	/* rounds in a game (0 or 1: one), seconds a round (0: no limit) */
	byte rounds;
	short round_seconds;
};

typedef char verify_assault_variant_size[
	sizeof(struct assault_variant) == 24 && sizeof(struct assault_variant) <= sizeof(union game_engine_variant) ? 1 : -1];

/* ---------- structures */

/* (a Halo 3 level's bomb spawn point or goal area placed on a vehicle - Sandtrap's Elephants -: the vehicle's place
as the level puts it, then the vehicle made there and the point's place in its frame, along its forward, left and up) */
struct h2a_ride
{
	boolean rides;
	real_point3d parent_place;
	long vehicle;
	real_point3d local;
};

struct h2a_spawn
{
	boolean present;
	real_point3d point;
	real facing;
	/* (MCC's flags: the games it is in) */
	short games;
	struct h2a_ride ride;
};

struct h2a_plate
{
	real_point3d point;
	short team;
	short games;
	/* (a Halo 3 level's goal area: its boundary - 1 a sphere, 2 a cylinder, 3 a box, 0 Halo 2's plate's reach -, its
	radius or width, its length, its height above and below its place, the way it faces) */
	short shape;
	real width;
	real length;
	real above;
	real below;
	real yaw;
	struct h2a_ride ride;
};

struct h2a_event
{
	byte sequence;
	byte event;
	byte cause;
	byte cause_team;
	byte effect_team;
	byte plate;
	byte pad[2];
};

/* Assault's state on the wire, where CTF's would be */
struct assault_network_state
{
	byte version;
	byte mode;
	byte round;
	byte defender;
	long bombs[H2A_SLOTS];
	byte carriers[H2A_SLOTS];
	/* arming done (0 to 255 of the arming time), the plate armed at, planted */
	byte arming[H2A_SLOTS];
	byte plates[H2A_SLOTS];
	byte planted[H2A_SLOTS];
	long team_score[H2A_TEAMS];
	long round_ticks_left;
	byte armed[H2A_PLAYERS];
	byte carrier_kills[H2A_PLAYERS];
	struct h2a_event events[H2A_EVENT_RING];
};

/* (a Halo 3 level's game: past Halo 2's state) each bomb's disarming left (0 to 255 of the disarming time) and fuse
seconds burnt, the sudden death's state (h2a.h3_sudden_state), each player's bombs disarmed */
struct assault_network_state_h3
{
	byte disarm[H2A_SLOTS];
	byte fuse_seconds[H2A_SLOTS];
	byte sudden_death;
	byte pad;
	byte disarmed[H2A_PLAYERS];
};

typedef char verify_assault_network_state_fits[
	sizeof(struct assault_network_state) + sizeof(struct assault_network_state_h3) <= GAME_ENGINE_MAXIMUM_NETWORK_STATE_SIZE ? 1 : -1];

static struct
{
	struct game_engine engine;
	/* the level's (h2_assault_map_loaded) */
	char map_name[64];
	struct h2a_spawn spawns[H2A_SLOTS];
	struct h2a_plate plates[H2A_MAXIMUM_PLATES];
	long plate_count;
	real blast_radius;
	real reset_stop_radius;
	/* (Halo 2's bomb weapon's flags: what its holder is refused) */
	unsigned long bomb_weapon_flags;
	/* the game's settings */
	long mode;
	long arming_ticks;
	long fuse_ticks;
	long reset_ticks;
	unsigned long flags;
	long carrier_speed;
	long rounds;
	long round_ticks;
	/* the bombs: their objects, carriers (and the last), arming done and
	where, planted (its fuse left), how long dropped */
	long bombs[H2A_SLOTS];
	long carriers[H2A_SLOTS];
	long last_carriers[H2A_SLOTS];
	long arming[H2A_SLOTS];
	long arming_plates[H2A_SLOTS];
	boolean planted[H2A_SLOTS];
	long fuses[H2A_SLOTS];
	long dropped_ticks[H2A_SLOTS];
	/* (how long it has lain with no one by it, whether someone is) */
	long lying_ticks[H2A_SLOTS];
	boolean contested[H2A_SLOTS];
	/* (the host's: dropping the bomb to plant it, no "dropped") */
	boolean planting;
	/* the game's */
	long team_score[H2A_TEAMS];
	long round_score[H2A_TEAMS];
	long round;
	long defender;
	long round_ticks_left;
	byte armed[H2A_PLAYERS];
	byte carrier_kills[H2A_PLAYERS];
	/* the events told (the host's ring; a client's last seen) */
	struct h2a_event events[H2A_EVENT_RING];
	byte sequence;
	byte seen;
	boolean seen_any;
	long blast_effects[H2A_BLAST_EFFECTS];
	/* (a game with no bomb: said once) */
	boolean none_logged;
	long test_next;
	long test_step;
	/* Halo 3's Assault, on a Halo 3 level: its objects (h2_assault_h3_add: the level's), and the game played by its
	rules. Its settings: the variant's (the level's built-in variant of the game's mode, h3_variants.c) - the
	disarming time, fuse seconds, reset seconds, who is brought back after a blast, a disarmed bomb sent home, the
	sudden death's limit (ticks; -1 none), the rounds that win the game early -; the bomb weapon's flags of Halo 3 */
	boolean h3_level_data;
	boolean h3;
	/* (the level's bomb spawn points, each with its slot: the game's own picked at its start) */
	struct h2a_spawn h3_spawns[H3A_MAXIMUM_SPAWNS];
	long h3_spawn_slots[H3A_MAXIMUM_SPAWNS];
	long h3_spawn_count;
	long h3_disarm_ticks;
	/* (Halo 3's bomb explosion and bomb reset effects - the multiplayer constants', made named by the level's make:
	their names, and their tags at the game's start; none: the stand-in blast, no reset effect) */
	char h3_effect_names[2][192];
	long h3_effects[2];
	long h3_fuse_seconds;
	long h3_reset_seconds;
	long h3_respawn;
	boolean h3_reset_on_disarm;
	long h3_sudden_death_ticks;
	long h3_early_victory;
	/* ... each bomb's: disarming left (counting down from the disarming time), the seconds of its fuse or of its
	lying about and the ticks into the next one, whether it has been picked up since it was home, who planted it */
	long h3_disarm[H2A_SLOTS];
	long h3_seconds[H2A_SLOTS];
	long h3_second_ticks[H2A_SLOTS];
	boolean h3_moved[H2A_SLOTS];
	long h3_planters[H2A_SLOTS];
	/* ... whether the points riding vehicles have their vehicles found (a second and a half into the game) */
	boolean h3_rides_bound;
	/* ... the rounds each team has won, the sudden death's ticks run, each player's bombs disarmed */
	long h3_rounds_won[H2A_TEAMS];
	long h3_sudden_death;
	/* ... the round's sudden death: none, on (a bomb carried or armed at the time's end), or its last seconds once no
	bomb is (the original's ending timer: 6 s); its ticks left then; whether it was told this round */
	long h3_sudden_state;
	long h3_sudden_grace;
	boolean h3_sudden_told;
	byte disarmed[H2A_PLAYERS];
} h2a;

/* ---------- the variant */

boolean assault_variant(
	struct game_variant const *variant)
{
	struct assault_variant settings;

	if (!variant || variant->game_engine_index != game_engine_ctf)
		return FALSE;
	memcpy(&settings, &variant->game_engine_variant, sizeof(settings));
	return settings.magic == ASSAULT_VARIANT_MAGIC && settings.version != 0;
}

void assault_variant_clamp(
	struct game_variant *variant)
{
	struct assault_variant settings;

	memcpy(&settings, &variant->game_engine_variant, sizeof(settings));
	csmemset(settings.ctf, 0, sizeof(settings.ctf));
	settings.version = ASSAULT_VARIANT_VERSION;
	settings.mode = (byte)PIN(settings.mode, 0, NUMBER_OF_ASSAULT_MODES - 1);
	settings.arming_seconds = (byte)PIN(settings.arming_seconds, 0,
		TEST_FLAG(settings.flags, _assault_own_arming_bit) ? H3A_MAXIMUM_ARMING_SECONDS : H2A_MAXIMUM_ARMING_SECONDS);
	settings.fuse_seconds = (byte)PIN(settings.fuse_seconds, 0, 15);
	settings.reset_seconds = (short)PIN(settings.reset_seconds, 0, 0x7FFF);
	settings.carrier_speed = (byte)PIN(settings.carrier_speed, 0, 2);
	settings.enemy_bomb_waypoint = (byte)PIN(settings.enemy_bomb_waypoint, 0, 3);
	settings.rounds = (byte)PIN(settings.rounds, 0, 16);
	settings.round_seconds = (short)PIN(settings.round_seconds, 0, 3600);
	memcpy(&variant->game_engine_variant, &settings, sizeof(settings));
	variant->universal_variant.teams = TRUE;
}

void h2_assault_variant_set_arming(
	struct game_variant *variant,
	long seconds)
{
	struct assault_variant settings;

	if (!assault_variant(variant))
		return;
	memcpy(&settings, &variant->game_engine_variant, sizeof(settings));
	SET_FLAG(settings.flags, _assault_own_arming_bit, seconds >= 0);
	settings.arming_seconds = (byte)(seconds >= 0 ? PIN(seconds, 0, H3A_MAXIMUM_ARMING_SECONDS) : settings.arming_seconds);
	memcpy(&variant->game_engine_variant, &settings, sizeof(settings));
}

long h2_assault_variant_arming(
	struct game_variant const *variant)
{
	struct assault_variant settings;

	if (!assault_variant(variant))
		return NONE;
	memcpy(&settings, &variant->game_engine_variant, sizeof(settings));
	return TEST_FLAG(settings.flags, _assault_own_arming_bit) ? (long)PIN(settings.arming_seconds, 0, H3A_MAXIMUM_ARMING_SECONDS) : NONE;
}

/* MCC's Halo 2 Assault variants (their settings as the files have them) */
static struct game_variant *build_game_variant_assault_mode(
	struct game_variant *variant,
	wchar_t const *name,
	long mode,
	long score_to_win,
	long rounds,
	long round_seconds,
	long arming_seconds,
	long reset_seconds)
{
	struct game_variant result;
	struct assault_variant settings;

	build_game_variant_ctf(&result);
	csmemset(result.human_readable_game_description, 0, sizeof(result.human_readable_game_description));
	ustrncpy(result.human_readable_game_description, name, NUMBEROF(result.human_readable_game_description) - 1);
	csmemset(&result.game_engine_variant, 0, sizeof(result.game_engine_variant));
	/* (MCC's: 10 s respawn, 10 s suicide penalty) */
	result.universal_variant.score_to_win = score_to_win;
	result.universal_variant.respawn_time = 10 * TICKS_PER_SECOND;
	result.universal_variant.suicide_penalty = 10 * TICKS_PER_SECOND;
	csmemset(&settings, 0, sizeof(settings));
	settings.magic = ASSAULT_VARIANT_MAGIC;
	settings.version = ASSAULT_VARIANT_VERSION;
	settings.mode = (byte)mode;
	settings.arming_seconds = (byte)arming_seconds;
	settings.fuse_seconds = 3;
	settings.reset_seconds = (short)reset_seconds;
	/* (sudden death, sticky arming: MCC's 0x22) */
	settings.flags = (byte)(FLAG(_assault_sudden_death_bit) | FLAG(_assault_sticky_arming_bit));
	settings.enemy_bomb_waypoint = 1;
	settings.rounds = (byte)rounds;
	settings.round_seconds = (short)round_seconds;
	memcpy(&result.game_engine_variant, &settings, sizeof(settings));
	*variant = result;
	return variant;
}

struct game_variant *build_game_variant_assault(
	struct game_variant *variant)
{
	/* (29_multi_bomb: 3 points, one round, 5 s arming, 30 s reset) */
	return build_game_variant_assault_mode(variant, L"Assault", _assault_multi_bomb, 3, 0, 0, 5, 30);
}

struct game_variant *build_game_variant_single_bomb(
	struct game_variant *variant)
{
	/* (30_single_bomb: 5 rounds of 3 minutes, a point wins one) */
	return build_game_variant_assault_mode(variant, L"Single Bomb", _assault_single_bomb, 1, 5, 180, 5, 30);
}

struct game_variant *build_game_variant_neutral_bomb(
	struct game_variant *variant)
{
	/* (32_neutral_bomb: 5 rounds of 2 minutes, 10 s arming) */
	return build_game_variant_assault_mode(variant, L"Neutral Bomb", _assault_neutral_bomb, 1, 5, 120, 10, 30);
}

/* ---------- the level's bombs and plates */

static short h2a_read16(unsigned char const *p)
{
	return (short)((unsigned short)p[0] | ((unsigned short)p[1] << 8));
}

static real h2a_readf(unsigned char const *p)
{
	unsigned long bits = (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
		((unsigned long)p[3] << 24);
	real value;

	memcpy(&value, &bits, sizeof(value));
	return value;
}

void h2_assault_map_cleared(
	void)
{
	csmemset(h2a.spawns, 0, sizeof(h2a.spawns));
	h2a.plate_count = 0;
	h2a.blast_radius = H2A_BLAST_RADIUS;
	h2a.reset_stop_radius = H2A_RESET_STOP_RADIUS;
	h2a.bomb_weapon_flags = 0;
	h2a.map_name[0] = 0;
}

/* the bomb's blast: the reach of the multiplayer globals' map's assault bomb
damage (a jpt! whose name has "assault_bomb" in it: Halo 2's damage effect
begins with its radius' bounds); FALSE none read */
static boolean h2a_read_blast(struct h2_cache *cache)
{
	long count = cache ? h2_cache_tag_count(cache) : 0, k;

	for (k = 0; k < count; k++)
	{
		struct h2_cache_tag tag;
		char const *name;
		unsigned char const *p;
		real upper;

		if (!h2_cache_tag_get(cache, k, &tag) || tag.group_tag != 'jpt!')
			continue;
		name = h2_cache_tag_name(cache, k);
		if (!name || !strstr(name, "assault_bomb") || !(p = h2_cache_at(cache, tag.address, 8)))
			continue;
		/* (its full damage's reach: the lower bound) */
		upper = h2a_readf(p);
		platform_log("assault: the bomb's damage %s: radius %.2f to %.2f", name, upper, h2a_readf(p + 4));
		if (upper == upper && upper > 0.5f && upper < 20.0f)
		{
			h2a.blast_radius = upper;
			return TRUE;
		}
	}
	return FALSE;
}

/* the multiplayer globals' reset stop distance (mulg: its runtime block's
constants, the distance of a player from a dropped flag or bomb that stops
its reset) and the bomb weapon's flags, from a cache that has them */
static boolean h2a_read_globals(struct h2_cache *cache)
{
	long tag = cache ? h2_cache_tag_find(cache, 'mulg', "multiplayer\\multiplayer_globals") : NONE;
	struct h2_cache_tag mulg;
	unsigned long runtime, constants;
	long count = 0;
	unsigned char const *p;
	real radius;

	if (tag == NONE || !h2_cache_tag_get(cache, tag, &mulg) || mulg.group_tag != 'mulg' ||
		!h2_cache_block(cache, mulg.address + 8, 0x540, &count, &runtime) || count < 1)
	{
		return FALSE;
	}
	count = 0;
	if (!h2_cache_block(cache, runtime + 0x530, 0xDC, &count, &constants) || count < 1 ||
		!(p = h2_cache_at(cache, constants + 0xD8, 4)))
	{
		return FALSE;
	}
	radius = h2a_readf(p);
	platform_log("assault: the multiplayer globals' reset stop distance %.2f", radius);
	if (!(radius == radius && radius > 0.1f && radius < 10.0f))
		return FALSE;
	h2a.reset_stop_radius = radius;
	return TRUE;
}

static boolean h2a_read_bomb_weapon(struct h2_cache *cache)
{
	long tag = cache ? h2_cache_tag_find(cache, 'weap', "objects\\weapons\\multiplayer\\assault_bomb\\assault_bomb") : NONE;
	struct h2_cache_tag weapon;
	unsigned char const *p;

	if (tag == NONE || !h2_cache_tag_get(cache, tag, &weapon) || weapon.group_tag != 'weap' ||
		!(p = h2_cache_at(cache, weapon.address + 0x12C, 4)))
	{
		return FALSE;
	}
	h2a.bomb_weapon_flags = (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
		((unsigned long)p[3] << 24);
	platform_log("assault: the bomb weapon's flags %08lx (prevents driving %s, gunning %s, grenades %s)", h2a.bomb_weapon_flags,
		h2a.bomb_weapon_flags & H2A_WEAPON_PREVENTS_DRIVING ? "yes" : "no",
		h2a.bomb_weapon_flags & H2A_WEAPON_PREVENTS_GUNNING ? "yes" : "no",
		h2a.bomb_weapon_flags & H2A_WEAPON_PREVENTS_GRENADES ? "yes" : "no");
	return TRUE;
}

void h2_assault_map_loaded(
	struct h2_cache *cache,
	struct h2_cache *shared,
	char const *map_name)
{
	struct h2_cache_tag scenario;
	long flag_count = 0, k;
	unsigned long flags = 0;

	h2_assault_map_cleared();
	if (!cache || !h2_cache_tag_get(cache, h2_cache_scenario_tag(cache), &scenario) ||
		!h2_cache_block(cache, scenario.address + 0x118, 0x20, &flag_count, &flags) || flag_count <= 0)
	{
		return;
	}
	snprintf(h2a.map_name, sizeof(h2a.map_name), "%s", map_name ? map_name : "");
	if (flag_count > 256)
		flag_count = 256;
	for (k = 0; k < flag_count; k++)
	{
		unsigned char const *h = h2_cache_at(cache, flags + 0x20 * k, 0x20);
		short type, team, games;
		real_point3d point;

		/* (Halo 2's netgame flag: its point, facing @0xC, type @0x10, team
		@0x12, identifier @0x14, flags @0x16) */
		if (!h || ((type = h2a_read16(h + 0x10)) != 2 && type != 3))
			continue;
		team = h2a_read16(h + 0x12);
		games = h2a_read16(h + 0x16);
		point.x = h2a_readf(h);
		point.y = h2a_readf(h + 4);
		point.z = h2a_readf(h + 8);
		if (!(point.x == point.x && point.y == point.y && point.z == point.z))
			continue;
		platform_log("assault: %s %s team %d identifier %d games %x at (%.2f %.2f %.2f)", h2a.map_name,
			type == 2 ? "bomb" : "plate", (int)team, (int)h2a_read16(h + 0x14), (unsigned)games & 0xFFFF, point.x, point.y,
			point.z);
		if (type == 2)
		{
			/* (a team's, or - a team past the two, or a flag of the neutral
			game alone - the neutral one) */
			long slot = (team == 0 || team == 1) && (games & 7) != 4 ? team : H2A_NEUTRAL;

			if (h2a.spawns[slot].present)
				continue;
			h2a.spawns[slot].present = TRUE;
			h2a.spawns[slot].point = point;
			h2a.spawns[slot].facing = h2a_readf(h + 0xC);
			h2a.spawns[slot].games = games;
		}
		else if ((team == 0 || team == 1) && h2a.plate_count < H2A_MAXIMUM_PLATES)
		{
			struct h2a_plate *plate = &h2a.plates[h2a.plate_count++];

			csmemset(plate, 0, sizeof(*plate));
			plate->point = point;
			plate->team = team;
			plate->games = games;
		}
	}
	if (!h2a_read_blast(shared) && !h2a_read_blast(cache))
		platform_log("assault: %s: no bomb damage read: the blast reaches %.2f", h2a.map_name, h2a.blast_radius);
	if (!h2a_read_globals(shared) && !h2a_read_globals(cache))
		platform_log("assault: %s: no reset stop distance read: %.2f", h2a.map_name, h2a.reset_stop_radius);
	if (!h2a_read_bomb_weapon(cache) && !h2a_read_bomb_weapon(shared))
		platform_log("assault: %s: no bomb weapon read: its carrier is refused no seat", h2a.map_name);
	platform_log("assault: %s has bombs red %s, blue %s, neutral %s and %ld plates", h2a.map_name,
		h2a.spawns[0].present ? "yes" : "no", h2a.spawns[1].present ? "yes" : "no", h2a.spawns[2].present ? "yes" : "no",
		h2a.plate_count);
}

/* ---------- a Halo 3 level's bombs and goal areas */

void h2_assault_h3_clear(
	char const *map_name,
	unsigned long bomb_weapon_flags,
	real blast_radius)
{
	h2_assault_map_cleared();
	h2a.h3_level_data = FALSE;
	h2a.h3_spawn_count = 0;
	h2a.h3_effect_names[0][0] = h2a.h3_effect_names[1][0] = 0;
	snprintf(h2a.map_name, sizeof(h2a.map_name), "%s", map_name ? map_name : "");
	/* (Halo 3's "prevents grenade throwing" is the same bit as Halo 2's) */
	h2a.bomb_weapon_flags = bomb_weapon_flags & H2A_WEAPON_PREVENTS_GRENADES;
	if (blast_radius == blast_radius && blast_radius > 0.5f && blast_radius < 20.0f)
		h2a.blast_radius = blast_radius;
}

void h2_assault_h3_effects(
	char const *explosion,
	char const *reset)
{
	snprintf(h2a.h3_effect_names[0], sizeof(h2a.h3_effect_names[0]), "%s", explosion ? explosion : "");
	snprintf(h2a.h3_effect_names[1], sizeof(h2a.h3_effect_names[1]), "%s", reset ? reset : "");
}

void h2_assault_h3_add(
	short kind,
	short team,
	short games,
	real_point3d const *position,
	real yaw,
	short shape,
	real width,
	real length,
	real above,
	real below,
	real_point3d const *parent_place)
{
	struct h2a_ride ride;

	csmemset(&ride, 0, sizeof(ride));
	ride.vehicle = NONE;
	if (parent_place)
	{
		ride.rides = TRUE;
		ride.parent_place = *parent_place;
	}
	if (!position || !(position->x == position->x && position->y == position->y && position->z == position->z))
		return;
	h2a.h3_level_data = TRUE;
	if (kind == 0)
	{
		/* (a team's bomb, or the neutral one - Halo 3's neutral team, 8. Each kind of game has its own: the first
		placed for it is the game's - the original picks one of a team's at random, and the levels place one a game) */
		long slot = team == 0 || team == 1 ? team : team == 8 ? H2A_NEUTRAL : NONE;
		struct h2a_spawn *spawn;

		if (slot == NONE || h2a.h3_spawn_count >= H3A_MAXIMUM_SPAWNS)
		{
			platform_log("assault: %s: bomb spawn of team %d at (%.2f %.2f %.2f) not used", h2a.map_name, (int)team, position->x,
				position->y, position->z);
			return;
		}
		spawn = &h2a.h3_spawns[h2a.h3_spawn_count];
		h2a.h3_spawn_slots[h2a.h3_spawn_count++] = slot;
		spawn->present = TRUE;
		spawn->point = *position;
		spawn->point.z += H3A_PLACE_LIFT;
		spawn->facing = yaw;
		spawn->games = games;
		spawn->ride = ride;
		if (!h2a.spawns[slot].present)
			h2a.spawns[slot] = *spawn;
		platform_log("assault: %s: bomb %ld spawn at (%.2f %.2f %.2f), games %x", h2a.map_name, slot, position->x, position->y,
			position->z, (unsigned)games);
		return;
	}
	if ((team == 0 || team == 1) && h2a.plate_count < H2A_MAXIMUM_PLATES)
	{
		struct h2a_plate *plate = &h2a.plates[h2a.plate_count++];

		plate->point = *position;
		plate->team = team;
		plate->games = games;
		plate->shape = shape >= 1 && shape <= 3 ? shape : 2;
		plate->width = width > 0.05f && width < 100.0f ? width : H3A_AREA_RADIUS;
		plate->length = length > 0.05f && length < 100.0f ? length : plate->width;
		plate->above = above > 0.05f && above < 100.0f ? above : H3A_AREA_HEIGHT;
		plate->below = below >= 0.0f && below < 100.0f ? below : 0.0f;
		plate->yaw = yaw;
		plate->ride = ride;
		platform_log("assault: %s: goal area %ld of team %d at (%.2f %.2f %.2f): shape %d, %.2f x %.2f, %.2f up, %.2f down, games %x",
			h2a.map_name, h2a.plate_count - 1, (int)team, position->x, position->y, position->z, (int)plate->shape, plate->width,
			plate->length, plate->above, plate->below, (unsigned)games);
	}
}

boolean h2_assault_h3_level(
	void)
{
	return h2a.h3_level_data && h3_level_direct_loaded() && h2a.plate_count > 0;
}

/* ---------- the game's rules */

static boolean h2a_host(void)
{
	return !network_game_distributed_client();
}

boolean assault_active(
	void)
{
	return game_engine != NULL && game_engine == &h2a.engine;
}

static long h2a_absolute(long player_index)
{
	long absolute_index = player_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) : NONE;

	return absolute_index >= 0 && absolute_index < H2A_PLAYERS ? absolute_index : NONE;
}

static long h2a_team(long player_index)
{
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;

	return player && player->team_index >= 0 && player->team_index < H2A_TEAMS ? player->team_index : NONE;
}

/* (a flag's games: whether it is in the game played - a flag of no game's
bits is in every one) */
static boolean h2a_in_game(short games)
{
	return !(games & 7) || (games & (1 << h2a.mode)) != 0;
}

/* the bombs in play: each team's (multi bomb), the attackers' (single), the
neutral one */
static boolean h2a_slot_in_play(long slot)
{
	switch (h2a.mode)
	{
	case _assault_single_bomb:
		return slot >= 0 && slot < H2A_TEAMS && slot != h2a.defender && h2a.spawns[slot].present;
	case _assault_neutral_bomb:
		return slot == H2A_NEUTRAL && h2a.spawns[slot].present;
	default:
		return slot >= 0 && slot < H2A_TEAMS && h2a.spawns[slot].present;
	}
}

static long h2a_slot_of(long weapon_index)
{
	long slot;

	for (slot = 0; weapon_index != NONE && slot < H2A_SLOTS; slot++)
	{
		if (h2a.bombs[slot] == weapon_index)
			return slot;
	}
	return NONE;
}

/* whether the player may carry this bomb */
static boolean h2a_may_carry(long player_index, long slot)
{
	long team = h2a_team(player_index);

	if (team == NONE || !h2a_slot_in_play(slot) || h2a.planted[slot])
		return FALSE;
	return slot == H2A_NEUTRAL || slot == team;
}

/* whether a carrier of this team may arm a bomb on the plate */
static boolean h2a_plate_armable(long plate, long team)
{
	struct h2a_plate const *p = &h2a.plates[plate];

	if (team == NONE || p->team == team || !h2a_in_game(p->games))
		return FALSE;
	return h2a.mode != _assault_single_bomb || p->team == h2a.defender;
}

/* the living unit of a player (NONE: none) and its origin */
static long h2a_living_unit(long player_index, real_point3d *origin)
{
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	struct object_datum *object;

	if (!player || player->unit_index == NONE || !(object = object_try_and_get(player->unit_index)) ||
		TEST_FLAG(object->object.damage_flags, _object_dead_bit))
	{
		return NONE;
	}
	if (origin)
		object_get_origin(player->unit_index, origin);
	return player->unit_index;
}

static void h2a_player_name(long player_index, char *name, long size)
{
	struct player_datum *player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	long k;

	for (k = 0; player && k < 12 && k < size - 1 && player->name[k]; k++)
		name[k] = player->name[k] > 0x20 && player->name[k] < 0x7F ? (char)player->name[k] : '_';
	name[player ? k : 0] = 0;
	if (!player)
		snprintf(name, (size_t)size, "-");
}

/* ---------- what everyone is told */

/* every machine: one of Halo 2's Assault events told to the local players
as Halo 2 tells it - each the line of the most particular audience he is in
(the cause player, the cause team, the effect team - the bomb's or plate's -,
everyone) and the announcer's line once; the stand-in words where the level
has no events */
static void h2a_tell_local(long event, long cause_player_index, long cause_team, long effect_team)
{
	char const *sound = NULL;
	boolean teams = game_engine_has_teams();
	short local;

	/* (a Halo 3 level: the level's own assault events - their lines and announcer -, the sides' change from its
	capture the flag list, as the original tells it; this engine's words where the level has no such event) */
	if (h2a.h3)
	{
		enum { H3A_LIST_CTF = 3, H3A_LIST_ASSAULT = 9 };

		if (event == H2A_EVENT_SIDES ? h3_hud_messages_event(H3A_LIST_CTF, H3A_CTF_EVENT_SIDES, NONE, cause_team, NONE) :
			h3_hud_messages_event(H3A_LIST_ASSAULT, (int)event, cause_player_index, cause_team, effect_team))
		{
			return;
		}
	}

	for (local = 0; local < MAXIMUM_NUMBER_OF_LOCAL_PLAYERS; local++)
	{
		long player_index = local_player_get_player_index(local);
		long team = h2a_team(player_index);
		int audiences[4], count = 0, a;
		wchar_t line[256];

		if (player_index == NONE || !player_try_and_get(player_index))
			continue;
		if (cause_player_index != NONE && player_index == cause_player_index)
			audiences[count++] = H2A_AUDIENCE_CAUSE_PLAYER;
		if (teams && team != NONE && team == cause_team && player_index != cause_player_index)
			audiences[count++] = H2A_AUDIENCE_CAUSE_TEAM;
		if (teams && team != NONE && team == effect_team && player_index != cause_player_index)
			audiences[count++] = H2A_AUDIENCE_EFFECT_TEAM;
		audiences[count++] = H2A_AUDIENCE_ALL;
		line[0] = 0;
		for (a = 0; a < count; a++)
		{
			if (h2_hud_mp_event_line(H2A_EVENTS_KIND, (int)event, audiences[a], cause_player_index, NONE, effect_team, line,
				NUMBEROF(line)))
			{
				if (!sound)
					sound = h2_hud_mp_event_audience_sound(H2A_EVENTS_KIND, (int)event, audiences[a]);
				break;
			}
		}
		if (a == count && h2_hud_mp_event_count() <= 0)
		{
			/* (no events read: this engine's words) */
			switch (event)
			{
			case H2A_EVENT_TAKEN: usnprintf(line, NUMBEROF(line), TW(L"The bomb was taken")); break;
			case H2A_EVENT_DROPPED: usnprintf(line, NUMBEROF(line), TW(L"The bomb was dropped")); break;
			case H2A_EVENT_RETURNED_BY: case H2A_EVENT_RESET: usnprintf(line, NUMBEROF(line), TW(L"The bomb was returned")); break;
			case H2A_EVENT_SCORED: usnprintf(line, NUMBEROF(line), TW(L"The bomb went off")); break;
			case H2A_EVENT_PLANTED: usnprintf(line, NUMBEROF(line), TW(L"Bomb planted!")); break;
			case H2A_EVENT_DISARMED: usnprintf(line, NUMBEROF(line), TW(L"The bomb was disarmed")); break;
			case H2A_EVENT_NEUTRAL_RESET: usnprintf(line, NUMBEROF(line), TW(L"The bomb was returned")); break;
			case H2A_EVENT_SIDES: usnprintf(line, NUMBEROF(line), team == cause_team ? TW(L"Defend the base") : TW(L"Bomb the base")); break;
			default: line[0] = 0; break;
			}
		}
		line[NUMBEROF(line) - 1] = 0;
		if (line[0])
			hud_print_message(local, line);
	}
	if (sound)
		game_engine_play_h2_announcement(sound);
}

/* the blast drawn at a point, on every machine: a ring of the globals'
grenades' explosions about a cluster at its middle, without their damage
(the host's is h2a_blast's) */
static void h2a_blast_effects(real_point3d const *point)
{
	static real const places[][3] =
	{
		{ 0.0f, 0.0f, 0.2f }, { 0.0f, 0.0f, 0.9f }, { 0.0f, 0.0f, 1.8f }, { 1.2f, 0.0f, 0.2f }, { 0.0f, 1.2f, 0.2f },
		{ -1.2f, 0.0f, 0.2f }, { 0.0f, -1.2f, 0.2f }, { 0.85f, 0.85f, 0.6f }, { -0.85f, 0.85f, 0.6f },
		{ -0.85f, -0.85f, 0.6f }, { 0.85f, -0.85f, 0.6f },
	};
	short index;

	for (index = 0; index < (short)NUMBEROF(places); index++)
	{
		long effect_index = h2a.blast_effects[places[index][2] > 1.0f && h2a.blast_effects[1] != NONE];
		char const *marker_names[2] = { "", "gravity" };
		real_point3d points[2];
		real_vector3d forwards[2];

		if (effect_index == NONE)
			effect_index = h2a.blast_effects[0];
		if (effect_index == NONE)
			return;
		points[0].x = point->x + places[index][0];
		points[0].y = point->y + places[index][1];
		points[0].z = point->z + places[index][2];
		points[1] = points[0];
		forwards[0] = *global_up3d;
		forwards[1] = *global_down3d;
		effects_port_harmless = TRUE;
		effect_new_unattached_from_markers(effect_index, NONE, NULL, NUMBEROF(marker_names), marker_names, points,
			forwards, 0.0f, 0.0f, NULL, NULL, TRUE);
		effects_port_harmless = FALSE;
	}
}

/* a Halo 3 bomb's effect (the multiplayer constants' explosion or reset effect) at a point, on every machine, without
damage of its own (the host's blast is h2a_h3_blast) */
static void h2a_h3_effect(long effect_index, real_point3d const *point)
{
	char const *marker_names[2] = { "", "gravity" };
	real_point3d points[2];
	real_vector3d forwards[2];

	points[0] = *point;
	points[1] = *point;
	forwards[0] = *global_up3d;
	forwards[1] = *global_down3d;
	effects_port_harmless = TRUE;
	effect_new_unattached_from_markers(effect_index, NONE, NULL, NUMBEROF(marker_names), marker_names, points, forwards, 0.0f, 0.0f,
		NULL, NULL, TRUE);
	effects_port_harmless = FALSE;
}

/* an event, on every machine: told, and (a bomb gone off) its blast drawn */
static void h2a_show(struct h2a_event const *event)
{
	long cause = event->cause != H2A_NONE ? distributed_player_from_byte(event->cause) : NONE;

	h2a_tell_local(event->event, cause, event->cause_team != H2A_NONE ? event->cause_team : NONE,
		event->effect_team != H2A_NONE ? event->effect_team : NONE);
	if (event->event == H2A_EVENT_SCORED && event->plate < h2a.plate_count)
	{
		if (h2a.h3 && h2a.h3_effects[0] != NONE)
			h2a_h3_effect(h2a.h3_effects[0], &h2a.plates[event->plate].point);
		else
			h2a_blast_effects(&h2a.plates[event->plate].point);
	}
	/* (a Halo 3 bomb disarmed: the original's reset effect where it lay, on its goal area) */
	if (event->event == H2A_EVENT_DISARMED && h2a.h3 && h2a.h3_effects[1] != NONE && event->plate < h2a.plate_count)
		h2a_h3_effect(h2a.h3_effects[1], &h2a.plates[event->plate].point);
}

/* the host: an event told here, and kept for the clients */
static void h2a_event(long event, long cause_player_index, long cause_team, long effect_team, long plate)
{
	struct h2a_event *entry;

	/* (a sequence of 0 is no event's) */
	if (++h2a.sequence == 0)
		h2a.sequence = 1;
	entry = &h2a.events[h2a.sequence % H2A_EVENT_RING];
	if (cause_team == NONE && cause_player_index != NONE)
		cause_team = h2a_team(cause_player_index);
	csmemset(entry, 0, sizeof(*entry));
	entry->sequence = h2a.sequence;
	entry->event = (byte)event;
	entry->cause = distributed_player_to_byte(cause_player_index);
	entry->cause_team = cause_team != NONE ? (byte)cause_team : H2A_NONE;
	entry->effect_team = effect_team != NONE ? (byte)effect_team : H2A_NONE;
	entry->plate = plate != NONE ? (byte)plate : H2A_NONE;
	h2a_show(entry);
}

/* ---------- the host's bombs */

/* the bomb out of whoever holds it (in hands or holstered: a unit's
inventory is not in the map, where it is to be put), no "dropped" told;
FALSE no holder found to drop it */
static boolean h2a_bomb_free(long weapon_index)
{
	struct weapon_datum *weapon = weapon_get(weapon_index);
	long owner_index = NONE;
	boolean dropped;

	if (!TEST_FLAG(weapon->item.flags, _item_attached_to_unit_bit) && weapon->object.parent_object_index == NONE)
		return TRUE;
	if (weapon->object.parent_object_index != NONE &&
		object_try_and_get_and_verify_type(weapon->object.parent_object_index, _object_mask_unit))
	{
		owner_index = weapon->object.parent_object_index;
	}
	else
	{
		struct object_iterator units;

		object_iterator_new(&units, _object_mask_unit, 0);
		while (owner_index == NONE && object_iterator_next(&units))
		{
			if (unit_has_weapon(units.index, weapon_index))
				owner_index = units.index;
		}
	}
	h2a.planting = TRUE;
	dropped = owner_index != NONE && unit_drop_weapon(owner_index, weapon_index);
	h2a.planting = FALSE;
	if (!dropped)
		platform_log("assault: no unit holds the bomb it is attached to (object %lx)", (unsigned long)weapon_index);
	return dropped;
}

/* the bomb put at a point (out of its holder first) */
static boolean h2a_bomb_place(long weapon_index, real_point3d const *point)
{
	if (!h2a_bomb_free(weapon_index))
		return FALSE;
	game_engine_flag_reset(weapon_index, point);
	return TRUE;
}

static void h2a_bomb_home(long slot)
{
	long weapon_index = h2a.bombs[slot];

	h2a.carriers[slot] = NONE;
	h2a.planted[slot] = FALSE;
	h2a.fuses[slot] = 0;
	h2a.arming[slot] = 0;
	h2a.arming_plates[slot] = NONE;
	h2a.dropped_ticks[slot] = 0;
	h2a.lying_ticks[slot] = 0;
	h2a.contested[slot] = FALSE;
	h2a.h3_disarm[slot] = 0;
	h2a.h3_seconds[slot] = NONE;
	h2a.h3_second_ticks[slot] = 0;
	h2a.h3_moved[slot] = FALSE;
	h2a.h3_planters[slot] = NONE;
	if (weapon_index != NONE && weapon_try_and_get(weapon_index))
		h2a_bomb_place(weapon_index, &h2a.spawns[slot].point);
}

/* Halo 2's bomb, where the level has it made (h2_weapons.c's
"assault_bomb"); NONE none */
static long h2a_bomb_definition(void)
{
	if (getenv("HALO_ASSAULT_FLAG_MODEL") && atol(getenv("HALO_ASSAULT_FLAG_MODEL")) == 1)
		return NONE;
	/* (a Halo 3 level's: Halo 3's own bomb, h3_weapons.c's) */
	if (h2a.h3)
		return tag_loaded(WEAPON_DEFINITION_TAG, "h2\\weapons\\h3_assault_bomb");
	return tag_loaded(WEAPON_DEFINITION_TAG, "h2\\weapons\\assault_bomb");
}

static void h2a_bomb_create(long slot)
{
	struct scenario_netgame_flag flag;
	long definition_index = h2a_bomb_definition();
	long weapon_index = NONE;

	if (definition_index != NONE)
	{
		struct object_placement_data placement;

		object_placement_data_new(&placement, definition_index, NONE);
		placement.position = h2a.spawns[slot].point;
		weapon_index = object_new(&placement);
		if (weapon_index != NONE)
			object_set_automatic_deactivation(weapon_index, FALSE);
	}
	if (weapon_index == NONE)
	{
		/* (none made: the stand-in flag) */
		csmemset(&flag, 0, sizeof(flag));
		flag.position = h2a.spawns[slot].point;
		weapon_index = ctf_create_flag_object(&flag);
		definition_index = NONE;
	}
	h2a.bombs[slot] = weapon_index;
	if (weapon_index == NONE)
	{
		platform_log("assault: the bomb %ld could not be made (the level's globals have no flag)", slot);
		return;
	}
	/* (its team: red's, blue's; the neutral one none) */
	weapon_get(weapon_index)->object.owner_team_index = slot < H2A_TEAMS ? (short)slot : NONE;
	h2a_bomb_home(slot);
	platform_log("assault: bomb %ld made (object %lx, %s) at (%.2f %.2f %.2f)", slot, (unsigned long)weapon_index,
		definition_index != NONE ? (h2a.h3 ? "Halo 3's bomb" : "Halo 2's bomb") : "the stand-in flag", h2a.spawns[slot].point.x, h2a.spawns[slot].point.y,
		h2a.spawns[slot].point.z);
}

/* the bombs of the round, at home: a bomb out of play (single bomb's last
attackers') becomes the bomb of a slot in play without one - a flag is never
deleted - and those still missing are made */
static void h2a_bombs_for_round(void)
{
	long slot, other;

	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.bombs[slot] != NONE && !weapon_try_and_get(h2a.bombs[slot]))
			h2a.bombs[slot] = NONE;
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (!h2a_slot_in_play(slot) || h2a.bombs[slot] != NONE)
			continue;
		for (other = 0; other < H2A_SLOTS; other++)
		{
			if (!h2a_slot_in_play(other) && h2a.bombs[other] != NONE)
			{
				h2a.bombs[slot] = h2a.bombs[other];
				h2a.bombs[other] = NONE;
				weapon_get(h2a.bombs[slot])->object.owner_team_index = slot < H2A_TEAMS ? (short)slot : NONE;
				platform_log("assault: bomb %ld is bomb %ld now", other, slot);
				break;
			}
		}
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		h2a.carriers[slot] = h2a.last_carriers[slot] = NONE;
		if (!h2a_slot_in_play(slot))
		{
			/* (one left over: at its home, no one's to carry) */
			h2a.planted[slot] = FALSE;
			h2a.arming[slot] = 0;
			if (h2a.bombs[slot] != NONE)
				h2a_bomb_home(slot);
		}
		else if (h2a.bombs[slot] == NONE)
			h2a_bomb_create(slot);
		else
			h2a_bomb_home(slot);
	}
}

/* every player who lives back at a spawn of his team, whole */
static void h2a_players_home(void)
{
	struct data_iterator iterator;
	struct player_datum *player;
	short location_count = player_get_starting_location_count();
	long count = 0;

	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct player_starting_location *chosen = NULL;
		long seen = 0, pick;
		short index;

		if (h2a_living_unit(iterator.datum_index, NULL) == NONE)
			continue;
		pick = count++;
		for (index = 0; index < location_count; index++)
		{
			struct player_starting_location *location = player_get_starting_location(index);

			if (location->team_index != player->team_index)
				continue;
			if (!chosen || seen == pick % 8)
				chosen = location;
			seen++;
		}
		if (!chosen || object_get(player->unit_index)->object.parent_object_index != NONE)
			unit_kill_no_statistics(player->unit_index);
		else
			game_engine_unit_to_starting_location(player->unit_index, chosen);
	}
}

static void h2a_start_round(boolean first)
{
	h2a.round_score[0] = h2a.round_score[1] = 0;
	h2a.h3_sudden_death = 0;
	h2a.h3_sudden_state = H2A_SUDDEN_NONE;
	h2a.h3_sudden_grace = 0;
	h2a.h3_sudden_told = FALSE;
	h2a.round_ticks_left = h2a.round_ticks > 0 ? h2a.round_ticks : NONE;
	if (!first && h2a.mode == _assault_single_bomb)
		h2a.defender = (h2a.defender + 1) % H2A_TEAMS;
	h2a_bombs_for_round();
	if (!first)
		h2a_players_home();
	platform_log("assault: round %ld of %ld starts%s%s, red %ld blue %ld", h2a.round + 1, h2a.rounds,
		h2a.mode == _assault_single_bomb ? ", defending: " : "",
		h2a.mode == _assault_single_bomb ? (h2a.defender == 0 ? "red" : "blue") : "", h2a.team_score[0], h2a.team_score[1]);
	if (h2a.mode == _assault_single_bomb)
		h2a_event(H2A_EVENT_SIDES, NONE, h2a.defender, NONE, NONE);
}

/* the round over: the next, or the game */
static void h2a_end_round(char const *why)
{
	platform_log("assault: round %ld ends (%s): red %ld blue %ld", h2a.round + 1, why, h2a.team_score[0], h2a.team_score[1]);
	/* (Halo 3's: the round's winner, the side with more of its points; the game over early once a side has won the
	variant's early victory count of rounds) */
	if (h2a.h3 && h2a.round_score[0] != h2a.round_score[1])
	{
		long winner = h2a.round_score[0] > h2a.round_score[1] ? 0 : 1;

		h2a.h3_rounds_won[winner]++;
		if (h2a.h3_early_victory > 0 && h2a.h3_rounds_won[winner] >= h2a.h3_early_victory && h2a.round + 1 < h2a.rounds)
		{
			platform_log("assault: team %ld has won %ld rounds: the game is over early", winner, h2a.h3_rounds_won[winner]);
			game_engine_end_game();
			return;
		}
	}
	if (h2a.round + 1 >= h2a.rounds)
	{
		platform_log("assault: the game is over: red %ld blue %ld", h2a.team_score[0], h2a.team_score[1]);
		game_engine_end_game();
		return;
	}
	/* (a Halo 3 level's results: a round over that is not the game's last) */
	if (h3_level_direct_loaded())
		h3_results_round_ended();
	h2a.round++;
	h2a_start_round(FALSE);
}

/* the host: the other team's players within the blast die, the carrier's
kills (his own team's spared, as Halo 2's blast spares them without friendly
fire; with it on they die, counted nothing) */
static void h2a_blast(long carrier_index, long carrier_team, real_point3d const *point)
{
	struct data_iterator iterator;
	struct player_datum *player;
	real radius = h2a.blast_radius;
	struct game_variant_options const *options = game_variant_options_get();
	short friendly_fire = options ? options->friendly_fire : _friendly_fire_off;
	short pass;

	if (carrier_index != NONE && !player_try_and_get(carrier_index))
		carrier_index = NONE;
	/* (the other team first: the carrier alive to be credited) */
	for (pass = 0; pass < 2; pass++)
	{
		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			real_point3d origin;
			long unit_index = h2a_living_unit(iterator.datum_index, &origin);
			boolean enemy = player->team_index != carrier_team;

			if (unit_index == NONE || (pass == 0) != enemy || distance_squared3d(point, &origin) > radius * radius ||
				(!enemy && friendly_fire != _friendly_fire_on && friendly_fire != _friendly_fire_explosives_only))
			{
				continue;
			}
			if (enemy && carrier_index != NONE)
				network_damage_host_kill_for_player(unit_index, carrier_index);
			else
				damage_kill_object_no_statistics(unit_index);
		}
	}
}

/* (the globals' falling damage block's start, as damage.c reads it: its damage effect, which kills a unit at once
as an act of god) */
struct h2a_falling_damage
{
	long unused0[2];
	real falling_distance_lower_bound;
	real falling_distance_upper_bound;
	struct tag_reference falling_damage;
};

/* the host: a Halo 3 bomb's blast - everyone within its damage's reach killed, as the original's area of effect of
the multiplayer constants' bomb explosion damage, which a planted bomb deals as no one's (no kill counted, the deaths
are) */
static void h2a_h3_blast(real_point3d const *point)
{
	struct h2a_falling_damage *falling_damage = TAG_BLOCK_GET_ELEMENT(&scenario_get_game_globals()->falling_damage, 0,
		struct h2a_falling_damage);
	struct data_iterator iterator;
	real radius = h2a.blast_radius;

	data_iterator_new(&iterator, player_data);
	while (data_iterator_next(&iterator))
	{
		real_point3d origin;
		long unit_index = h2a_living_unit(iterator.datum_index, &origin);
		struct damage_data damage;

		if (unit_index == NONE || distance_squared3d(point, &origin) > radius * radius)
			continue;
		if (falling_damage->falling_damage.index == NONE)
		{
			damage_kill_object_no_statistics(unit_index);
			continue;
		}
		damage_data_new(&damage, falling_damage->falling_damage.index);
		damage.scale = 1.0f;
		SET_FLAG(damage.flags, _damage_kill_instantly_bit, TRUE);
		object_cause_damage(&damage, unit_index, NONE, NONE, NONE, NULL);
	}
}

/* the host: a Halo 3 bomb home again (its time lying about out, gone off, sent home when disarmed), told as the
original's object returned event - the neutral bomb's its own */
static void h2a_h3_return(long slot)
{
	platform_log("assault: bomb %ld home again", slot);
	h2a_bomb_home(slot);
	h2a_event(slot == H2A_NEUTRAL ? H2A_EVENT_NEUTRAL_RESET : H2A_EVENT_RESET, NONE, NONE, slot < H2A_TEAMS ? slot : NONE, NONE);
}

/* the host: whether the game is won or its round over by a team's score */
static void h2a_check_score(long team)
{
	long score_to_win = game_engine_get_variant()->universal_variant.score_to_win;

	if (team == NONE || score_to_win <= 0)
		return;
	if (h2a.rounds <= 1 && h2a.team_score[team] >= score_to_win)
	{
		platform_log("assault: team %ld has %ld of %ld: the game is over", team, h2a.team_score[team], score_to_win);
		game_engine_end_game();
	}
	else if (h2a.rounds > 1 && h2a.round_score[team] >= score_to_win)
		h2a_end_round("score");
}

/* the host: a Halo 3 bomb's fuse burnt out (summers-aaron/halo-3's explode_bomb): the point its planter's and his
team's, the blast, those the variant brings back at once brought back, the bomb home */
static void h2a_h3_detonate(long slot)
{
	long plate = h2a.arming_plates[slot];
	long planter = h2a.h3_planters[slot];
	struct player_datum *player = planter != NONE ? player_try_and_get(planter) : NULL;
	long team = player ? h2a_team(planter) : NONE;
	real_point3d point;

	if (plate != NONE)
		point = h2a.plates[plate].point;
	else
		item_get_position_even_if_in_inventory(h2a.bombs[slot], &point);
	platform_log("assault: bomb %ld goes off on plate %ld (team %ld's), planted by player %ld, scored for team %ld", slot, plate,
		plate != NONE ? (long)h2a.plates[plate].team : NONE, h2a_absolute(planter), team);
	if (team != NONE)
	{
		h2a.team_score[team] = MIN(h2a.team_score[team] + 1, H2A_MAXIMUM_SCORE);
		h2a.round_score[team]++;
		player->statistics.multiplayer_statistics.ctf_statistics.flag_scores++;
	}
	h2a_event(H2A_EVENT_SCORED, player ? planter : NONE, team, plate != NONE ? h2a.plates[plate].team : NONE, plate);
	h2a_h3_blast(&point);
	if (team != NONE && h2a.h3_respawn != 0)
	{
		struct data_iterator iterator;
		struct player_datum *other;

		/* (1: the planter's team, 2: the other, 3: everyone) */
		data_iterator_new(&iterator, player_data);
		while ((other = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			boolean own = other->team_index == team;

			if (other->quit_out_of_game || other->unit_index != NONE || (h2a.h3_respawn == 1 && !own) || (h2a.h3_respawn == 2 && own))
				continue;
			other->respawn_timer = MIN(other->respawn_timer, 1);
		}
	}
	h2a_h3_return(slot);
	h2a_check_score(team);
}

/* the host: the bomb on the plate goes off */
static void h2a_detonate(long slot)
{
	long plate = h2a.arming_plates[slot];
	long carrier = h2a.last_carriers[slot];
	long team = carrier != NONE ? h2a_team(carrier) : NONE;
	struct player_datum *player = carrier != NONE ? player_try_and_get(carrier) : NULL;
	real_point3d point;

	if (team == NONE)
		team = slot < H2A_TEAMS ? slot : NONE;
	point = plate != NONE ? h2a.plates[plate].point : h2a.spawns[slot].point;
	platform_log("assault: bomb %ld goes off on plate %ld (team %ld's), scored for team %ld", slot, plate,
		plate != NONE ? (long)h2a.plates[plate].team : NONE, team);
	if (team != NONE)
	{
		h2a.team_score[team] = MIN(h2a.team_score[team] + 1, H2A_MAXIMUM_SCORE);
		h2a.round_score[team]++;
	}
	if (player)
		player->statistics.multiplayer_statistics.ctf_statistics.flag_scores++;
	h2a_event(H2A_EVENT_SCORED, player ? carrier : NONE, team, plate != NONE ? h2a.plates[plate].team : NONE, plate);
	h2a_blast(player ? carrier : NONE, team, &point);
	h2a_bomb_home(slot);
	{
		long score_to_win = game_engine_get_variant()->universal_variant.score_to_win;

		if (team != NONE && score_to_win > 0)
		{
			if (h2a.rounds <= 1 && h2a.team_score[team] >= score_to_win)
			{
				platform_log("assault: team %ld has %ld of %ld: the game is over", team, h2a.team_score[team], score_to_win);
				game_engine_end_game();
			}
			else if (h2a.rounds > 1 && h2a.round_score[team] >= score_to_win)
				h2a_end_round("score");
		}
	}
}

/* the host: the carrier's bomb planted on the plate */
static void h2a_plant(long slot, long carrier, long plate)
{
	long weapon_index = h2a.bombs[slot];
	long absolute_index = h2a_absolute(carrier);

	if (h2a.h3)
	{
		/* (Halo 3's: the bomb armed - told -, then laid at the goal area's place) */
		real_point3d place = h2a.plates[plate].point;

		h2a_event(H2A_EVENT_ARMED, carrier, NONE, h2a.plates[plate].team, plate);
		place.z += H3A_PLACE_LIFT;
		if (!h2a_bomb_place(weapon_index, &place))
			return;
		/* (its disarming from the variant's whole time down, its fuse's seconds from the start, its planter) */
		h2a.h3_planters[slot] = carrier;
		h2a.h3_disarm[slot] = h2a.h3_disarm_ticks;
		h2a.h3_seconds[slot] = NONE;
		h2a.h3_second_ticks[slot] = NONE;
	}
	else if (!h2a_bomb_place(weapon_index, &h2a.plates[plate].point))
		return;
	h2a.carriers[slot] = NONE;
	h2a.planted[slot] = TRUE;
	h2a.fuses[slot] = MAX(h2a.fuse_ticks, 1);
	h2a.arming_plates[slot] = plate;
	h2a.dropped_ticks[slot] = 0;
	if (absolute_index != NONE && h2a.armed[absolute_index] < 255)
		h2a.armed[absolute_index]++;
	h2_medals_bomb_planted(carrier);
	{
		extern void h3_medals_bomb_planted(long player_index);

		h3_medals_bomb_planted(carrier);
	}
	platform_log("assault: bomb %ld planted on plate %ld by player %ld (team %ld)", slot, plate, absolute_index, h2a_team(carrier));
	h2a_event(H2A_EVENT_PLANTED, carrier, NONE, h2a.plates[plate].team, plate);
}

/* whether a point is on the plate: within its reach - a Halo 3 goal area's boundary, as the original's
point_in_multiplayer_object_boundary has it: a sphere of its radius, a cylinder of its radius from below its place to
above it, a box about it, the way it faces -, else a world unit of a Halo 2 plate */
static boolean h2a_point_on_plate(long plate, real_point3d const *point)
{
	struct h2a_plate const *p = &h2a.plates[plate];
	real dx = point->x - p->point.x, dy = point->y - p->point.y, dz = point->z - p->point.z;

	switch (p->shape)
	{
	case 1:
		return dx * dx + dy * dy + dz * dz <= p->width * p->width;
	case 2:
		return dx * dx + dy * dy <= p->width * p->width && dz <= p->above && dz >= -p->below;
	case 3:
	{
		real c = cosf(p->yaw), sn = sinf(p->yaw);
		real along = dx * c + dy * sn, across = dy * c - dx * sn;

		return fabsf(along) <= 0.5f * p->width && fabsf(across) <= 0.5f * p->length && dz <= p->above && dz >= -p->below;
	}
	default:
		return dx * dx + dy * dy + dz * dz < H2A_ARM_RADIUS * H2A_ARM_RADIUS;
	}
}

/* whether a living player is on the plate: his origin, or (a Halo 3 level's) his body's middle as well */
static boolean h2a_player_on_plate(long player_index, long plate)
{
	real_point3d origin;
	long unit_index = h2a_living_unit(player_index, &origin);

	if (unit_index == NONE)
		return FALSE;
	if (h2a_point_on_plate(plate, &origin))
		return TRUE;
	return h2a.h3 && h2a_point_on_plate(plate, &object_get(unit_index)->object.bounding_sphere_center);
}

/* the plate the carrier stands on that he may arm his bomb at (NONE none) */
static long h2a_plate_under(long carrier)
{
	long plate;

	for (plate = 0; plate < h2a.plate_count; plate++)
	{
		if (h2a_plate_armable(plate, h2a_team(carrier)) && h2a_player_on_plate(carrier, plate))
			return plate;
	}
	return NONE;
}

/* a living player who could carry the dropped bomb (its team's; anyone,
the neutral one) within the reset stop distance of it: NONE none */
static long h2a_bomb_contester(long slot, real_point3d const *position)
{
	struct data_iterator iterator;
	real radius = h2a.reset_stop_radius;

	data_iterator_new(&iterator, player_data);
	while (data_iterator_next(&iterator))
	{
		real_point3d origin;

		if (h2a_may_carry(iterator.datum_index, slot) && h2a_living_unit(iterator.datum_index, &origin) != NONE &&
			distance_squared3d(position, &origin) < radius * radius)
		{
			return iterator.datum_index;
		}
	}
	return NONE;
}

/* a living defender of the plate on it, out of any vehicle (NONE: none) */
static long h2a_h3_defender_on(long plate)
{
	struct data_iterator iterator;
	struct player_datum *player;

	if (plate == NONE)
		return NONE;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		long unit_index = h2a_living_unit(iterator.datum_index, NULL);

		if (unit_index != NONE && player->team_index == h2a.plates[plate].team && object_get(unit_index)->object.parent_object_index == NONE &&
			h2a_player_on_plate(iterator.datum_index, plate))
		{
			return iterator.datum_index;
		}
	}
	return NONE;
}

/* the host: a Halo 3 bomb's second of fuse or of lying about passed: the first after 30 updates, each after it 31, as
the original counts them */
static boolean h2a_h3_second(long slot)
{
	if (++h2a.h3_second_ticks[slot] < TICKS_PER_SECOND)
		return FALSE;
	h2a.h3_second_ticks[slot] = NONE;
	h2a.h3_seconds[slot]++;
	return TRUE;
}

/* the host: the planted bomb disarmed by a defender: off the plate where it lies, picked up as a dropped bomb is, its
time lying about going on from its fuse's; home with the variant's "reset bomb on disarm" */
static void h2a_h3_disarm(long slot, long defender)
{
	long absolute_index = h2a_absolute(defender);
	long weapon_index = h2a.bombs[slot];

	h2a.planted[slot] = FALSE;
	h2a.arming[slot] = 0;
	h2a.carriers[slot] = NONE;
	h2a.h3_planters[slot] = NONE;
	if (absolute_index != NONE && h2a.disarmed[absolute_index] < 255)
		h2a.disarmed[absolute_index]++;
	h3_results_add(defender, _h3_results_assault_bomb_disarms, 1);
	platform_log("assault: bomb %ld disarmed by player %ld (team %ld)", slot, absolute_index, h2a_team(defender));
	h2a_event(H2A_EVENT_DISARMED, defender, NONE, slot < H2A_TEAMS ? slot : NONE, h2a.arming_plates[slot]);
	if (h2a.h3_reset_on_disarm)
	{
		h2a_h3_return(slot);
		return;
	}
	if (weapon_index != NONE && weapon_try_and_get(weapon_index))
	{
		real_point3d place;

		item_get_position_even_if_in_inventory(weapon_index, &place);
		place.z += 0.1f;
		h2a_bomb_place(weapon_index, &place);
	}
}

/* the host: a Halo 3 bomb, as the original's c_assault_engine::update_object and process_player_holding_object have
it (summers-aaron/halo-3 game_engine_assault.cpp): carried, it arms while its carrier is in a goal area he may arm at
- the time it has armed runs down an update at a time when he is not -, and is planted when it has armed the
variant's arming time; planted, its fuse burns its seconds to the blast, and a defender on the goal area, out of any
vehicle, disarms it by staying there the variant's disarming time (his work undone an update at a time when he
leaves); dropped, once picked up, it goes home after the variant's reset seconds */
static void h2a_h3_update_bomb(long slot)
{
	long weapon_index = h2a.bombs[slot];
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;
	long carrier;

	if (!weapon)
	{
		h2a_bomb_create(slot);
		return;
	}
	if (h2a.planted[slot])
	{
		long defender;

		if (h2a_h3_second(slot) && h2a.h3_seconds[slot] >= h2a.h3_fuse_seconds)
		{
			h2a_h3_detonate(slot);
			return;
		}
		defender = h2a_h3_defender_on(h2a.arming_plates[slot]);
		if (defender == NONE)
		{
			if (h2a.h3_disarm[slot] < h2a.h3_disarm_ticks)
				h2a.h3_disarm[slot]++;
		}
		else if (h2a.h3_disarm[slot] > 0)
			h2a.h3_disarm[slot]--;
		else
			h2a_h3_disarm(slot, defender);
		return;
	}
	carrier = ctf_find_flag_carrier(weapon_index);
	h2a.carriers[slot] = carrier;
	if (carrier != NONE)
	{
		long plate = h2a_plate_under(carrier);

		h2a.last_carriers[slot] = carrier;
		h2a.h3_moved[slot] = TRUE;
		h2a.h3_seconds[slot] = NONE;
		h2a.h3_second_ticks[slot] = NONE;
		if (plate != NONE)
		{
			if (h2a.arming[slot] == 0)
				h2a_event(H2A_EVENT_ARMING, carrier, NONE, h2a.plates[plate].team, plate);
			h2a.arming_plates[slot] = plate;
			if (++h2a.arming[slot] >= h2a.arming_ticks)
				h2a_plant(slot, carrier, plate);
			return;
		}
	}
	if (h2a.arming[slot] > 0)
		h2a.arming[slot]--;
	if (carrier == NONE && h2a.h3_moved[slot] && h2a.h3_reset_seconds > 0 && h2a_h3_second(slot) &&
		h2a.h3_seconds[slot] >= h2a.h3_reset_seconds)
	{
		platform_log("assault: bomb %ld lay %ld s: home again", slot, h2a.h3_reset_seconds);
		h2a_h3_return(slot);
	}
}

static void h2a_update_bomb(long slot)
{
	long weapon_index = h2a.bombs[slot];
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;
	long carrier;

	if (!weapon)
	{
		/* (gone - out of the world): another at home */
		h2a_bomb_create(slot);
		return;
	}
	if (h2a.planted[slot])
	{
		if (--h2a.fuses[slot] <= 0)
			h2a_detonate(slot);
		return;
	}
	carrier = ctf_find_flag_carrier(weapon_index);
	h2a.carriers[slot] = carrier;
	if (carrier != NONE)
	{
		long plate = h2a_plate_under(carrier);

		h2a.last_carriers[slot] = carrier;
		h2a.dropped_ticks[slot] = 0;
		h2a.lying_ticks[slot] = 0;
		h2a.contested[slot] = FALSE;
		if (plate != NONE)
		{
			if (h2a.arming[slot] == 0 || h2a.arming_plates[slot] != plate)
				h2a_event(H2A_EVENT_ARMING, carrier, NONE, h2a.plates[plate].team, plate);
			if (h2a.arming_plates[slot] != plate && !TEST_FLAG(h2a.flags, _assault_sticky_arming_bit))
				h2a.arming[slot] = 0;
			h2a.arming_plates[slot] = plate;
			if (++h2a.arming[slot] >= h2a.arming_ticks)
				h2a_plant(slot, carrier, plate);
		}
		else if (!TEST_FLAG(h2a.flags, _assault_sticky_arming_bit))
			h2a.arming[slot] = 0;
		return;
	}
	/* lying about: home after the reset time */
	{
		real_point3d position;
		long contester;

		item_get_position_even_if_in_inventory(weapon_index, &position);
		if (distance_squared3d(&position, &h2a.spawns[slot].point) <= H2A_HOME_RADIUS * H2A_HOME_RADIUS)
		{
			h2a.dropped_ticks[slot] = 0;
			h2a.lying_ticks[slot] = 0;
			h2a.contested[slot] = FALSE;
			return;
		}
		/* (someone of its team by it: its reset waits, told once where it
		had lain alone over four seconds) */
		contester = h2a_bomb_contester(slot, &position);
		if (contester != NONE)
		{
			if (!h2a.contested[slot] && h2a.lying_ticks[slot] > 4 * TICKS_PER_SECOND)
			{
				platform_log("assault: bomb %ld's reset waits: a player of its team is by it", slot);
				h2a_event(H2A_EVENT_CONTESTED, contester, NONE, slot < H2A_TEAMS ? slot : NONE, NONE);
			}
			h2a.contested[slot] = TRUE;
			h2a.lying_ticks[slot] = 0;
			return;
		}
		h2a.contested[slot] = FALSE;
		h2a.lying_ticks[slot]++;
		if (h2a.reset_ticks > 0 && ++h2a.dropped_ticks[slot] >= h2a.reset_ticks)
		{
			platform_log("assault: bomb %ld lay %ld s: home again", slot, h2a.reset_ticks / TICKS_PER_SECOND);
			h2a_bomb_home(slot);
			h2a_event(H2A_EVENT_RESET, NONE, NONE, slot < H2A_TEAMS ? slot : NONE, NONE);
		}
	}
}

/* the host's test (HALO_ASSAULT_TEST): the last player plays the objective */
static void h2a_test_update(void)
{
	static long seconds = -1;
	struct data_iterator iterator;
	long last = NONE, slot, unit_index, plate;
	real_point3d target;

	if (seconds < 0)
		seconds = getenv("HALO_ASSAULT_TEST") ? atol(getenv("HALO_ASSAULT_TEST")) : 0;
	if (seconds <= 0)
		return;
	/* (HALO_ASSAULT_TEST_DEFENDER=N: the player of absolute index N, while a bomb is planted on his team's plate, stood
	on it - the disarming's test) */
	if (getenv("HALO_ASSAULT_TEST_DEFENDER"))
	{
		long defender = NONE, absolute = atol(getenv("HALO_ASSAULT_TEST_DEFENDER"));

		data_iterator_new(&iterator, player_data);
		while (data_iterator_next(&iterator))
		{
			if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == absolute)
				defender = iterator.datum_index;
		}
		for (slot = 0; slot < H2A_SLOTS && defender != NONE; slot++)
		{
			long armed_plate = h2a.arming_plates[slot];

			if (h2a.planted[slot] && armed_plate != NONE && h2a.plates[armed_plate].team == h2a_team(defender) &&
				(unit_index = h2a_living_unit(defender, NULL)) != NONE && !h2a_player_on_plate(defender, armed_plate))
			{
				target = h2a.plates[armed_plate].point;
				target.z += 0.05f;
				object_set_position(unit_index, &target, NULL, NULL);
				platform_log("assault: test: player %ld stood on plate %ld at the planted bomb", absolute, armed_plate);
			}
		}
	}
	if (game_time_get() < h2a.test_next)
		return;
	data_iterator_new(&iterator, player_data);
	while (data_iterator_next(&iterator))
	{
		/* (HALO_ASSAULT_TEST_PLAYER=N: the player of absolute index N plays it, not the last) */
		if (!getenv("HALO_ASSAULT_TEST_PLAYER") || DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.datum_index) == atol(getenv("HALO_ASSAULT_TEST_PLAYER")))
			last = iterator.datum_index;
	}
	if ((unit_index = h2a_living_unit(last, NULL)) == NONE)
		return;
	for (slot = 0; slot < H2A_SLOTS && !(h2a_may_carry(last, slot) && h2a.bombs[slot] != NONE); slot++);
	if (slot == H2A_SLOTS)
		return;
	/* (HALO_ASSAULT_TEST_HOLD=1: he picks the bomb up once and keeps it,
	never walked to a plate - the carrier's controls' test) */
	if (getenv("HALO_ASSAULT_TEST_HOLD") && atol(getenv("HALO_ASSAULT_TEST_HOLD")) == 1)
	{
		static boolean held;

		if (h2a.carriers[slot] == last)
			held = TRUE;
		if (held)
			return;
	}
	if (h2a.carriers[slot] != last)
	{
		/* (on the bomb: running over it picks it up) */
		item_get_position_even_if_in_inventory(h2a.bombs[slot], &target);
		target.z += 0.05f;
		object_set_position(unit_index, &target, NULL, NULL);
		platform_log("assault: test: player stood on bomb %ld", slot);
		h2a.test_next = game_time_get() + 2 * TICKS_PER_SECOND;
		return;
	}
	if (getenv("HALO_ASSAULT_TEST_SEATS") && atol(getenv("HALO_ASSAULT_TEST_SEATS")) == 1)
	{
		/* (by the nearest vehicle of three seats or more: the seats he may
		take, logged) */
		struct object_iterator vehicles;
		long nearest = NONE;
		real nearest_distance = 0.0f;
		real_point3d origin, place;
		short seat;

		object_get_origin(unit_index, &origin);
		object_iterator_new(&vehicles, _object_mask_vehicle, 0);
		while (object_iterator_next(&vehicles))
		{
			real distance;

			/* (one with a driver, a gunner and a passenger - a Warthog) */
			if (unit_definition_get(object_get(vehicles.index)->definition_index)->unit.seats.count < 3)
				continue;
			object_get_origin(vehicles.index, &place);
			distance = distance_squared3d(&origin, &place);
			if (nearest == NONE || distance < nearest_distance)
				nearest = vehicles.index, nearest_distance = distance;
		}
		h2a.test_next = game_time_get() + 600 * TICKS_PER_SECOND;
		if (nearest == NONE)
		{
			platform_log("assault: test: no vehicle for the carrier");
			return;
		}
		object_get_origin(nearest, &place);
		for (seat = 0; seat < unit_definition_get(object_get(nearest)->definition_index)->unit.seats.count; seat++)
		{
			platform_log("assault: test: the carrier and seat %d of %s (%s): %s", (int)seat,
				tag_get_name(object_get(nearest)->definition_index),
				unit_seat_is_driver(nearest, seat) ? "driver" : unit_seat_is_gunner(nearest, seat) ? "gunner" : "passenger",
				unit_can_enter_seat(unit_index, nearest, seat, NULL) ? "may enter" : "refused");
		}
		/* (at its left side, the driver's) */
		{
			struct object_datum *vehicle = object_get(nearest);
			real_vector3d left;

			cross_product3d(&vehicle->object.up, &vehicle->object.forward, &left);
			place.x += 1.1f * left.i;
			place.y += 1.1f * left.j;
			place.z += 1.1f * left.k + 0.2f;
		}
		object_set_position(unit_index, &place, NULL, NULL);
		return;
	}
	for (plate = 0; plate < h2a.plate_count && !h2a_plate_armable(plate, h2a_team(last)); plate++);
	if (plate == h2a.plate_count)
		return;
	if (getenv("HALO_ASSAULT_TEST_DROP") && atol(getenv("HALO_ASSAULT_TEST_DROP")) == 1 && h2a.arming[slot] == h2a.arming_ticks / 3)
	{
		/* (a third armed: the bomb dropped where he stands, once) */
		platform_log("assault: test: the carrier drops the bomb");
		h2a.arming[slot]++;
		unit_drop_current_weapon(unit_index, TRUE);
		h2a.test_next = game_time_get() + seconds * TICKS_PER_SECOND;
		return;
	}
	target = h2a.plates[plate].point;
	target.z += 0.05f;
	object_set_position(unit_index, &target, NULL, NULL);
	if (h2a.test_step++ % 30 == 0)
		platform_log("assault: test: the carrier stands on plate %ld", plate);
	h2a.test_next = game_time_get() + 1;
	if (h2a.arming[slot] + 1 >= h2a.arming_ticks)
		h2a.test_next = game_time_get() + seconds * TICKS_PER_SECOND;
}

/* whether HALO_ASSAULT_LOG asks for the log (read once) */
static boolean h2a_logging(void)
{
	static int wanted = -1;

	if (wanted < 0)
		wanted = getenv("HALO_ASSAULT_LOG") != NULL;
	return wanted > 0;
}

static void h2a_log_state(void)
{
	char text[512];
	int length = 0;
	long slot;

	if (!h2a_logging() || game_time_get() % TICKS_PER_SECOND)
		return;
	text[0] = 0;
	for (slot = 0; slot < H2A_SLOTS && length < (int)sizeof(text) - 96; slot++)
	{
		real_point3d position;
		char name[16];

		if (h2a.bombs[slot] == NONE || !weapon_try_and_get(h2a.bombs[slot]))
			continue;
		item_get_position_even_if_in_inventory(h2a.bombs[slot], &position);
		h2a_player_name(h2a.carriers[slot], name, sizeof(name));
		length += snprintf(text + length, sizeof(text) - length,
			" | bomb %ld at (%.1f %.1f %.1f) carrier %s (speed %.3f) arming %ld/%ld%s%s", slot, position.x, position.y,
			position.z, name, h2a.carriers[slot] != NONE && player_try_and_get(h2a.carriers[slot]) ?
			player_get(h2a.carriers[slot])->speed_multiplier : 1.0f, h2a.arming[slot], h2a.arming_ticks,
			h2a.planted[slot] ? " planted" : "", h2a.contested[slot] ? " reset waiting" : "");
		if (h2a.h3 && length < (int)sizeof(text) - 48)
			length += snprintf(text + length, sizeof(text) - length, " disarm %ld/%ld seconds %ld", h2a.h3_disarm[slot],
				h2a.h3_disarm_ticks, h2a.h3_seconds[slot]);
	}
	platform_log("assault: %s tick %ld round %ld/%ld (%ld s left) red %ld blue %ld%s", h2a_host() ? "host" : "client",
		(long)game_time_get(), h2a.round + 1, h2a.rounds, h2a.round_ticks_left != NONE ? h2a.round_ticks_left / TICKS_PER_SECOND : -1L,
		h2a.team_score[0], h2a.team_score[1], text);
}

/* ---------- the engine */

/* the carrier's speed: Halo 2's values of the variant's setting (1 normal,
2 fast, any other slow) */
static real h2a_carrier_speed(void)
{
	return h2a.carrier_speed == 1 ? 1.0f : h2a.carrier_speed == 2 ? 1.25f : 0.75f;
}

/* whether the unit has one of the game's bombs in its hands */
static boolean h2a_unit_holds_bomb(long unit_index)
{
	long slot;

	for (slot = 0; unit_index != NONE && slot < H2A_SLOTS; slot++)
	{
		if (h2a.bombs[slot] != NONE && !h2a.planted[slot] && weapon_try_and_get(h2a.bombs[slot]) &&
			unit_has_weapon(unit_index, h2a.bombs[slot]))
		{
			return TRUE;
		}
	}
	return FALSE;
}

static boolean h2a_initialize_for_new_map(void)
{
	struct game_variant const *variant = game_engine_get_variant();
	struct assault_variant settings;
	struct game_globals *globals = scenario_get_game_globals();
	long slot, index;

	memcpy(&settings, &variant->game_engine_variant, sizeof(settings));
	h2a.mode = PIN(settings.mode, 0, NUMBER_OF_ASSAULT_MODES - 1);
	h2a.arming_ticks = MAX(PIN(settings.arming_seconds, 0, H2A_MAXIMUM_ARMING_SECONDS) * TICKS_PER_SECOND, 1);
	h2a.fuse_ticks = PIN(settings.fuse_seconds, 0, 15) * TICKS_PER_SECOND;
	h2a.reset_ticks = PIN(settings.reset_seconds, 0, 0x7FFF) * TICKS_PER_SECOND;
	h2a.flags = settings.flags;
	h2a.carrier_speed = PIN(settings.carrier_speed, 0, 2);
	/* (the test's: the variant's "carrier drives" on) */
	if (getenv("HALO_ASSAULT_TEST_CARRIER_DRIVES") && atol(getenv("HALO_ASSAULT_TEST_CARRIER_DRIVES")) == 1)
		h2a.flags |= FLAG(_assault_carrier_drives_bit);
	h2a.rounds = MAX(settings.rounds, 1);
	h2a.round_ticks = PIN(settings.round_seconds, 0, 3600) * TICKS_PER_SECOND;
	/* (a Halo 3 level: Halo 3's Assault, by the level's built-in variant of the game - its game, rounds, times and
	the rest; Halo 2's carrier speed, touch return and sticky arming are not Halo 3's. HALO_H3_ROUND_SECONDS: a test's
	shorter rounds) */
	h2a.h3 = h3_level_direct_loaded();
	h2a.h3_rides_bound = FALSE;
	h2a.h3_sudden_death = 0;
	h2a.h3_sudden_state = H2A_SUDDEN_NONE;
	h2a.h3_sudden_grace = 0;
	h2a.h3_sudden_told = FALSE;
	h2a.h3_rounds_won[0] = h2a.h3_rounds_won[1] = 0;
	csmemset(h2a.disarmed, 0, sizeof(h2a.disarmed));
	if (h2a.h3)
	{
		struct h3_variant_settings const *h3 = h3_gametypes_assault_settings(h2a.mode);

		h2a.flags = 0;
		h2a.carrier_speed = 1;
		h2a.h3_disarm_ticks = 5 * TICKS_PER_SECOND;
		h2a.h3_fuse_seconds = 5;
		h2a.h3_reset_seconds = 30;
		h2a.h3_respawn = 0;
		h2a.h3_reset_on_disarm = FALSE;
		h2a.h3_sudden_death_ticks = 0;
		h2a.h3_early_victory = 0;
		if (h3)
		{
			h2a.mode = PIN(h3->assault_game, 0, NUMBER_OF_ASSAULT_MODES - 1);
			/* (an arming time of 0 arms the bomb the tick its carrier is in the goal area, as the original's timer
			counts from -1 to the arming ticks) */
			h2a.arming_ticks = MAX(h3->assault_arming_seconds * TICKS_PER_SECOND, 1);
			h2a.h3_disarm_ticks = h3->assault_disarming_seconds * TICKS_PER_SECOND;
			h2a.h3_fuse_seconds = h3->assault_fuse_seconds;
			h2a.h3_reset_seconds = h3->assault_reset_seconds;
			h2a.h3_respawn = h3->assault_respawn;
			h2a.h3_reset_on_disarm = h3->assault_reset_on_disarm;
			h2a.h3_sudden_death_ticks = h3->assault_sudden_death_seconds < 0 ? NONE : h3->assault_sudden_death_seconds * TICKS_PER_SECOND;
			h2a.h3_early_victory = h3->early_victory_rounds;
			h2a.rounds = MAX(h3->rounds, 1);
			h2a.round_ticks = h3->round_minutes * 60 * TICKS_PER_SECOND;
			if (h2a.rounds > 1 && getenv("HALO_H3_ROUND_SECONDS") && atoi(getenv("HALO_H3_ROUND_SECONDS")) > 0)
				h2a.round_ticks = atoi(getenv("HALO_H3_ROUND_SECONDS")) * TICKS_PER_SECOND;
		}
		/* (the game type's own arming time where its variant has one - the lobby's -, not the level's) */
		if (TEST_FLAG(settings.flags, _assault_own_arming_bit))
			h2a.arming_ticks = MAX(PIN(settings.arming_seconds, 0, H3A_MAXIMUM_ARMING_SECONDS) * TICKS_PER_SECOND, 1);
		/* (a test's arming time: the levels' own variants arm at once) */
		{
			char const *test = getenv("HALO_ASSAULT_TEST_ARMING");

			if (test && atoi(test) > 0)
				h2a.arming_ticks = PIN(atoi(test), 1, H3A_MAXIMUM_ARMING_SECONDS) * TICKS_PER_SECOND;
		}
		if (h2a.h3_sudden_death_ticks != 0)
			h2a.flags |= FLAG(_assault_sudden_death_bit);
		/* (each bomb's spawn point: the first the level places for the game played, symmetric or not) */
		for (slot = 0; slot < H2A_SLOTS; slot++)
		{
			long k;

			for (k = 0; k < h2a.h3_spawn_count && !(h2a.h3_spawn_slots[k] == slot && h2a_in_game(h2a.h3_spawns[k].games)); k++)
				;
			if (k < h2a.h3_spawn_count)
				h2a.spawns[slot] = h2a.h3_spawns[k];
			if (h2a.spawns[slot].present)
				platform_log("assault: bomb %ld spawns at (%.2f %.2f %.2f)", slot, h2a.spawns[slot].point.x, h2a.spawns[slot].point.y,
					h2a.spawns[slot].point.z);
		}
		platform_log("assault: Halo 3's rules, %s: %ld s arming%s, %ld s disarming, %ld s fuse, %ld s reset, respawn %ld, reset on disarm %d, "
			"sudden death %ld s, early victory %ld", h3 ? "the level's settings" : "the level has none: the original's defaults",
			h2a.arming_ticks / TICKS_PER_SECOND, TEST_FLAG(settings.flags, _assault_own_arming_bit) ? " (the game type's own)" : "",
			h2a.h3_disarm_ticks / TICKS_PER_SECOND, h2a.h3_fuse_seconds, h2a.h3_reset_seconds, h2a.h3_respawn, (int)h2a.h3_reset_on_disarm,
			h2a.h3_sudden_death_ticks == NONE ? -1L : h2a.h3_sudden_death_ticks / TICKS_PER_SECOND, h2a.h3_early_victory);
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		h2a.bombs[slot] = h2a.carriers[slot] = h2a.last_carriers[slot] = h2a.arming_plates[slot] = NONE;
		h2a.arming[slot] = h2a.fuses[slot] = h2a.dropped_ticks[slot] = h2a.lying_ticks[slot] = 0;
		h2a.planted[slot] = h2a.contested[slot] = FALSE;
		h2a.h3_disarm[slot] = h2a.h3_second_ticks[slot] = 0;
		h2a.h3_seconds[slot] = h2a.h3_planters[slot] = NONE;
		h2a.h3_moved[slot] = FALSE;
	}
	h2a.planting = FALSE;
	h2a.team_score[0] = h2a.team_score[1] = 0;
	h2a.round = 0;
	/* (single bomb: red defends first. Kirk's Halo 2 decompilation: the
	game starts with the first active team, counted from team 0, defending,
	and every round after gives the plate to the next active team, back to
	the first after the last - h2a_start_round. HALO_ASSAULT_TEST_DEFENDER=1
	has blue first, for the test) */
	h2a.defender = getenv("HALO_ASSAULT_TEST_DEFENDER") && atol(getenv("HALO_ASSAULT_TEST_DEFENDER")) == 1 ? 1 : 0;
	csmemset(h2a.armed, 0, sizeof(h2a.armed));
	csmemset(h2a.carrier_kills, 0, sizeof(h2a.carrier_kills));
	csmemset(h2a.events, 0, sizeof(h2a.events));
	h2a.sequence = 0;
	h2a.seen = 0;
	h2a.seen_any = FALSE;
	h2a.none_logged = FALSE;
	h2a.test_next = 0;
	h2a.test_step = 0;
	for (index = 0; index < H2A_BLAST_EFFECTS; index++)
		h2a.blast_effects[index] = NONE;
	for (index = 0; index < 2; index++)
		h2a.h3_effects[index] = h2a.h3 && h2a.h3_effect_names[index][0] ? tag_loaded('effe', h2a.h3_effect_names[index]) : NONE;
	if (h2a.h3)
		platform_log("assault: Halo 3's bomb explosion effect %s, reset effect %s", h2a.h3_effects[0] != NONE ? h2a.h3_effect_names[0] : "none (the stand-in blast)",
			h2a.h3_effects[1] != NONE ? h2a.h3_effect_names[1] : "none");
	for (index = 0; globals && index < globals->grenades.count && index < H2A_BLAST_EFFECTS; index++)
	{
		struct game_globals_grenade *grenade = TAG_BLOCK_GET_ELEMENT(&globals->grenades, index, struct game_globals_grenade);

		if (grenade->projectile.index != NONE)
			h2a.blast_effects[index] = projectile_definition_get(grenade->projectile.index)->projectile.effect.index;
	}
	platform_log("assault: %s: %s, %ld s arming, %ld s fuse, %ld s reset, %ld rounds of %ld s, %ld to win, carrier speed %.2f%s%s%s", h2a.map_name,
		h2a.mode == _assault_single_bomb ? "single bomb" : h2a.mode == _assault_neutral_bomb ? "neutral bomb" : "multi bomb",
		h2a.arming_ticks / TICKS_PER_SECOND, h2a.h3 ? h2a.h3_fuse_seconds : h2a.fuse_ticks / TICKS_PER_SECOND,
		h2a.h3 ? h2a.h3_reset_seconds : h2a.reset_ticks / TICKS_PER_SECOND, h2a.rounds,
		h2a.round_ticks / TICKS_PER_SECOND, (long)variant->universal_variant.score_to_win, h2a_carrier_speed(),
		TEST_FLAG(h2a.flags, _assault_carrier_drives_bit) ? ", the carrier drives" : "",
		TEST_FLAG(h2a.flags, _assault_sticky_arming_bit) ? ", sticky arming" : "",
		TEST_FLAG(h2a.flags, _assault_sudden_death_bit) ? ", sudden death" : "");
	/* (the host makes the bombs; a client has the host's) */
	if (h2a_host())
		h2a_start_round(TRUE);
	return TRUE;
}

static void h2a_nothing(void)
{
	return;
}

static void h2a_game_starting(void)
{
	if (h2a_host())
		h2a_event(H2A_EVENT_GAME, NONE, NONE, NONE, NONE);
}

static void h2a_player_added(long player_index)
{
	long absolute_index = h2a_absolute(player_index);

	if (absolute_index == NONE)
		return;
	h2a.armed[absolute_index] = 0;
	h2a.carrier_kills[absolute_index] = 0;
}

/* every machine: a carrier's camouflage goes, and he runs at the carrier's
speed (his own speed back gradually once the bomb is out of his hands; a
machine's own players slow by the bomb in their hands too, ahead of the
host's word) */
static void h2a_player_update(long player_index)
{
	struct player_datum *player = player_try_and_get(player_index);
	boolean carrying = FALSE;
	long slot;

	/* (Halo 3's carrier: his traits are the variant's - h3_gametypes.c -, camouflage and speed among them) */
	if (h2a.h3)
		return;
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] == player_index)
		{
			game_engine_player_depower_active_camo(player_index);
			carrying = TRUE;
		}
	}
	if (!player)
		return;
	if (!carrying && player->unit_index != NONE && (player->local_player_index != NONE || !network_game_distributed_client()))
		carrying = h2a_unit_holds_bomb(player->unit_index);
	player->speed_multiplier = h2_rules_speed_toward(player->speed_multiplier, carrying ? h2a_carrier_speed() : 1.0f);
}

static void h2a_weapon_update(long weapon_index, struct weapon_datum *weapon)
{
	(void)weapon_index;
	(void)weapon;
}

static boolean h2a_allow_pick_up(long unit_index, long weapon_index)
{
	long player_index = player_index_from_unit_index(unit_index);
	long slot = h2a_slot_of(weapon_index);
	long team = h2a_team(player_index);

	if (slot == NONE || player_index == NONE)
		return TRUE;
	if (!h2a_host())
		return h2a_may_carry(player_index, slot);
	/* (touch return: a defender over an enemy's bomb lying about sends it home) */
	if (!h2a_may_carry(player_index, slot) && !h2a.planted[slot] && team != NONE && slot < H2A_TEAMS && slot != team &&
		TEST_FLAG(h2a.flags, _assault_touch_return_bit) && h2a.carriers[slot] == NONE && game_engine_can_score())
	{
		real_point3d position;

		item_get_position_even_if_in_inventory(weapon_index, &position);
		if (distance_squared3d(&position, &h2a.spawns[slot].point) > H2A_HOME_RADIUS * H2A_HOME_RADIUS)
		{
			player_get(player_index)->statistics.multiplayer_statistics.ctf_statistics.flag_returns++;
			h2a_bomb_home(slot);
			h2a_event(H2A_EVENT_RETURNED_BY, player_index, NONE, slot, NONE);
		}
	}
	return h2a_may_carry(player_index, slot);
}

static boolean h2a_picking_up(long weapon_index, long player_index)
{
	long slot = h2a_slot_of(weapon_index);

	if (slot == NONE || player_index == NONE)
		return TRUE;
	if (!h2a_may_carry(player_index, slot))
		return FALSE;
	if (h2a_host() && game_engine_can_score() && h2a.carriers[slot] != player_index)
	{
		player_get(player_index)->statistics.multiplayer_statistics.ctf_statistics.flag_grabs++;
		h2a.carriers[slot] = h2a.last_carriers[slot] = player_index;
		h2a.dropped_ticks[slot] = 0;
		h2a_event(H2A_EVENT_TAKEN, player_index, NONE, slot < H2A_TEAMS ? slot : NONE, NONE);
	}
	return TRUE;
}

static void h2a_weapon_dropped(long weapon_index)
{
	long slot = h2a_slot_of(weapon_index);

	if (slot == NONE || !h2a_host() || h2a.planting)
		return;
	/* (Halo 3's: the arming done runs down from where it was; the time lying about counted from its drop) */
	if (h2a.h3)
	{
		h2a.h3_seconds[slot] = NONE;
		h2a.h3_second_ticks[slot] = 0;
	}
	else if (!TEST_FLAG(h2a.flags, _assault_sticky_arming_bit))
		h2a.arming[slot] = 0;
	if (h2a.last_carriers[slot] != NONE && game_engine_can_score())
		h2a_event(H2A_EVENT_DROPPED, h2a.last_carriers[slot], NONE, slot < H2A_TEAMS ? slot : NONE, NONE);
	h2a.carriers[slot] = NONE;
}

static void h2a_player_killed_player(long killing_player_index, long killing_object_index, long dead_player_index,
	boolean friendly_fire)
{
	long slot, absolute_index = h2a_absolute(killing_player_index);

	(void)killing_object_index;
	if (!h2a_host() || friendly_fire || killing_player_index == NONE || killing_player_index == dead_player_index ||
		absolute_index == NONE)
	{
		return;
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] == dead_player_index && h2a.carrier_kills[absolute_index] < 255)
		{
			h2a.carrier_kills[absolute_index]++;
			break;
		}
	}
}

/* every machine: the bombs' and plates' nav points */
/* (a Halo 3 level) a team has a player carrying a bomb */
static boolean h2a_h3_team_carries(long team)
{
	long slot;

	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] != NONE && h2a_team(h2a.carriers[slot]) == team)
			return TRUE;
	}
	return FALSE;
}

/* (a Halo 3 level) the team that sees a goal area's marker, as Halo 3's Assault marks them: a team whose player carries
a bomb sees the goal areas it may arm the bomb at; in One Bomb the defenders see their own until a bomb is armed on it.
NONE: both teams; H2A_NONE: neither */
static long h2a_h3_plate_seen_by(long plate)
{
	struct h2a_plate const *p = &h2a.plates[plate];
	long team, seen = H2A_NONE, slot;
	boolean bomb_on = FALSE;

	if (!h2a_in_game(p->games))
		return H2A_NONE;
	for (team = 0; team < H2A_TEAMS; team++)
	{
		if (team != p->team && h2a_plate_armable(plate, team) && h2a_h3_team_carries(team))
			seen = seen == H2A_NONE ? team : NONE;
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.planted[slot] && h2a.arming_plates[slot] == plate)
			bomb_on = TRUE;
	}
	if (h2a.mode == _assault_single_bomb && p->team == h2a.defender && !bomb_on)
		seen = seen == H2A_NONE ? p->team : NONE;
	return seen;
}

static void h2a_update_goals(void)
{
	long slot, plate;

	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		real_point3d position;

		/* (a Halo 3 level: a carried bomb has no marker of its own - its carrier's teammates see the bomb over his head,
		h3_hud_waypoints.c -, one on the ground or planted is everyone's) */
		if (h2a.bombs[slot] == NONE || !weapon_try_and_get(h2a.bombs[slot]) || !h2a_slot_in_play(slot) ||
			(h2a.h3 && h2a.carriers[slot] != NONE))
		{
			game_engine_clear_goal_position((short)(H2A_GOAL_BOMB + slot));
			continue;
		}
		item_get_position_even_if_in_inventory(h2a.bombs[slot], &position);
		/* (everyone's, but its own carrier's) */
		game_engine_set_goal_position((short)(H2A_GOAL_BOMB + slot), &position, 0.0f, "flag_blue", NONE, NONE, h2a.carriers[slot]);
	}
	for (plate = 0; h2a.h3 && plate < h2a.plate_count && H2A_GOAL_PLATE + plate < 32; plate++)
	{
		long seen = h2a_h3_plate_seen_by(plate);

		if (seen != H2A_NONE)
			game_engine_set_goal_position((short)(H2A_GOAL_PLATE + plate), &h2a.plates[plate].point, 0.0f, "default", NONE, (short)seen, NONE);
		else
			game_engine_clear_goal_position((short)(H2A_GOAL_PLATE + plate));
	}
	for (plate = 0; !h2a.h3 && plate < h2a.plate_count && H2A_GOAL_PLATE + plate < 32; plate++)
	{
		long carrier = NONE;

		/* (the carrier's, of a plate he may arm at) */
		for (slot = 0; slot < H2A_SLOTS && carrier == NONE; slot++)
		{
			if (h2a.carriers[slot] != NONE && h2a_plate_armable(plate, h2a_team(h2a.carriers[slot])))
				carrier = h2a.carriers[slot];
		}
		if (carrier != NONE)
			game_engine_set_goal_position((short)(H2A_GOAL_PLATE + plate), &h2a.plates[plate].point, 0.0f, "default", carrier, NONE, NONE);
		else
			game_engine_clear_goal_position((short)(H2A_GOAL_PLATE + plate));
	}
}

/* every machine: a point that rides its vehicle - its vehicle found once the vehicles have settled (the vehicle made
nearest the parent's place, within 3 world units, as Halo 3's CTF stands on Sandtrap's Elephants: h3_gametypes.c), then
kept at the same spot of the vehicle as it drives */
static void h2a_ride_bind(struct h2a_ride *ride, real_point3d const *point)
{
	struct object_iterator vehicles;
	struct object_datum *vehicle;
	real best = 3.0f * 3.0f;

	ride->vehicle = NONE;
	object_iterator_new(&vehicles, _object_mask_vehicle, 0);
	while (ride->rides && (vehicle = (struct object_datum *)object_iterator_next(&vehicles)) != NULL)
	{
		real d = distance_squared3d(&vehicle->object.position, &ride->parent_place);
		real_vector3d offset, left;

		if (d >= best)
			continue;
		best = d;
		vector_from_points3d(&vehicle->object.position, point, &offset);
		cross_product3d(&vehicle->object.up, &vehicle->object.forward, &left);
		ride->vehicle = vehicles.index;
		ride->local.x = dot_product3d(&offset, &vehicle->object.forward);
		ride->local.y = dot_product3d(&offset, &left);
		ride->local.z = dot_product3d(&offset, &vehicle->object.up);
	}
	if (ride->vehicle != NONE)
		platform_log("assault: the point at (%.2f %.2f %.2f) rides %s", point->x, point->y, point->z,
			tag_get_name(object_get(ride->vehicle)->definition_index));
}

static void h2a_ride_follow(struct h2a_ride *ride, real_point3d *point)
{
	struct object_datum *vehicle = ride->rides && ride->vehicle != NONE ? object_try_and_get_and_verify_type(ride->vehicle, _object_mask_vehicle) : NULL;
	real_vector3d left;

	if (!vehicle)
		return;
	cross_product3d(&vehicle->object.up, &vehicle->object.forward, &left);
	point->x = vehicle->object.position.x + ride->local.x * vehicle->object.forward.i + ride->local.y * left.i + ride->local.z * vehicle->object.up.i;
	point->y = vehicle->object.position.y + ride->local.x * vehicle->object.forward.j + ride->local.y * left.j + ride->local.z * vehicle->object.up.j;
	point->z = vehicle->object.position.z + ride->local.x * vehicle->object.forward.k + ride->local.y * left.k + ride->local.z * vehicle->object.up.k;
}

/* every machine (a Halo 3 level): the spawn points and goal areas on vehicles kept with them; the host keeps a bomb at
home, or planted, on its riding point */
static void h2a_h3_rides(void)
{
	long slot, plate;

	if (!h2a.h3)
		return;
	if (!h2a.h3_rides_bound && game_time_get() >= 45)
	{
		h2a.h3_rides_bound = TRUE;
		for (slot = 0; slot < H2A_SLOTS; slot++)
			h2a_ride_bind(&h2a.spawns[slot].ride, &h2a.spawns[slot].point);
		for (plate = 0; plate < h2a.plate_count; plate++)
			h2a_ride_bind(&h2a.plates[plate].ride, &h2a.plates[plate].point);
	}
	if (!h2a.h3_rides_bound)
		return;
	for (plate = 0; plate < h2a.plate_count; plate++)
		h2a_ride_follow(&h2a.plates[plate].ride, &h2a.plates[plate].point);
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		struct weapon_datum *weapon = h2a.bombs[slot] != NONE ? weapon_try_and_get(h2a.bombs[slot]) : NULL;
		long plate_index = h2a.arming_plates[slot];
		real_point3d place;

		h2a_ride_follow(&h2a.spawns[slot].ride, &h2a.spawns[slot].point);
		if (!weapon || !h2a_host() || h2a.carriers[slot] != NONE)
			continue;
		if (h2a.planted[slot] && plate_index != NONE && h2a.plates[plate_index].ride.rides && h2a.plates[plate_index].ride.vehicle != NONE)
		{
			place = h2a.plates[plate_index].point;
			place.z += H3A_PLACE_LIFT;
		}
		else if (!h2a.planted[slot] && !h2a.h3_moved[slot] && h2a.spawns[slot].ride.rides && h2a.spawns[slot].ride.vehicle != NONE)
			place = h2a.spawns[slot].point;
		else
			continue;
		if (weapon->object.parent_object_index == NONE && distance_squared3d(&weapon->object.position, &place) > 0.1f * 0.1f)
			game_engine_flag_reset(h2a.bombs[slot], &place);
	}
}

/* Halo 3's sudden death at the round's time end (the original's CTF time left, Assault's too): on while a bomb is
carried or armed - the variant's sudden death time at most, unlimited when it has none -, then its last 6 s once none is
(a bomb taken again in them: on again); told by the general event list's sudden death when it starts. TRUE: the round
goes on */
static boolean h2a_h3_sudden_death(boolean held)
{
	if (!TEST_FLAG(h2a.flags, _assault_sudden_death_bit))
		return FALSE;
	if (held)
	{
		if (h2a.h3_sudden_death_ticks != NONE && ++h2a.h3_sudden_death > h2a.h3_sudden_death_ticks)
			return FALSE;
		if (!h2a.h3_sudden_told)
		{
			h2a.h3_sudden_told = TRUE;
			platform_log("assault: round %ld: sudden death", h2a.round + 1);
			h3_medals_sudden_death();
		}
		h2a.h3_sudden_state = H2A_SUDDEN_ON;
		h2a.h3_sudden_grace = 6 * TICKS_PER_SECOND - 1;
		return TRUE;
	}
	if (h2a.h3_sudden_state == H2A_SUDDEN_NONE)
		return FALSE;
	if (h2a.h3_sudden_state != H2A_SUDDEN_ENDING)
		platform_log("assault: round %ld: sudden death ends in 6 s (no bomb carried or armed)", h2a.round + 1);
	h2a.h3_sudden_state = H2A_SUDDEN_ENDING;
	return h2a.h3_sudden_grace-- > 0;
}

static void h2a_update(void)
{
	long slot;

	h2a_h3_rides();
	if (h2a_host() && game_engine_can_score())
	{
		boolean held = FALSE;

		h2a_test_update();
		for (slot = 0; slot < H2A_SLOTS; slot++)
		{
			if (h2a_slot_in_play(slot))
			{
				if (h2a.h3)
					h2a_h3_update_bomb(slot);
				else
					h2a_update_bomb(slot);
				held |= h2a.carriers[slot] != NONE || h2a.planted[slot] || h2a.arming[slot] > 0;
			}
		}
		/* the round's time (sudden death: not while a bomb is carried or armed) */
		if ((h2a.rounds > 1 || h2a.h3) && h2a.round_ticks_left != NONE && h2a.round_ticks_left > 0 && --h2a.round_ticks_left == 0)
		{
			if (h2a.h3 ? h2a_h3_sudden_death(held) : TEST_FLAG(h2a.flags, _assault_sudden_death_bit) && held)
			{
				h2a.round_ticks_left = 1;
			}
			else
				h2a_end_round("time");
		}
	}
	h2a_update_goals();
	h2a_log_state();
	for (slot = 0; slot < H2A_SLOTS && !h2a.spawns[slot].present; slot++);
	if (slot == H2A_SLOTS && !h2a.none_logged)
	{
		platform_log("assault: %s has no bomb spawn: nothing to play", h2a.map_name);
		h2a.none_logged = TRUE;
	}
}

static long h2a_get_score(long player_index, enum get_score_type score_type)
{
	struct player_datum *player = player_try_and_get(player_index);
	long team = h2a_team(player_index);

	if (!player)
		return 0;
	if (score_type == _get_score_team)
		return team != NONE ? h2a.team_score[team] : 0;
	return player->statistics.multiplayer_statistics.ctf_statistics.flag_scores;
}

static wchar_t *h2a_format_player_score(long player_index, wchar_t *buffer)
{
	usnprintf(buffer, 256, L"%d", (int)h2a_get_score(player_index, _get_score_individual));
	return buffer;
}

static wchar_t *h2a_format_team_score(long team_index, wchar_t *buffer)
{
	usnprintf(buffer, 256, L"%d", team_index >= 0 && team_index < H2A_TEAMS ? (int)h2a.team_score[team_index] : 0);
	return buffer;
}

static boolean h2a_format_message(long player_index, long message, long message_data, wchar_t *buffer, long buffer_size)
{
	(void)player_index;
	(void)message;
	(void)message_data;
	(void)buffer;
	(void)buffer_size;
	return FALSE;
}

static real h2a_starting_location_rating(long player_index, struct player_starting_location const *starting_location)
{
	(void)player_index;
	(void)starting_location;
	return 1.0f;
}

struct game_engine *assault_engine_get(
	void)
{
	h2a.engine = ctf_engine;
	h2a.engine.name = "assault";
	h2a.engine.initialize_for_new_map = h2a_initialize_for_new_map;
	h2a.engine.player_added = h2a_player_added;
	h2a.engine.game_starting = h2a_game_starting;
	h2a.engine.pregame_post_rasterize = h2a_nothing;
	h2a.engine.post_rasterize_objects = h2a_nothing;
	h2a.engine.player_update_each_tick = h2a_player_update;
	h2a.engine.objective_weapon_update = h2a_weapon_update;
	h2a.engine.picking_up = h2a_picking_up;
	h2a.engine.weapon_dropped = h2a_weapon_dropped;
	h2a.engine.update = h2a_update;
	h2a.engine.get_player_score = h2a_get_score;
	h2a.engine.format_player_score = h2a_format_player_score;
	h2a.engine.format_team_name = h2a_format_team_score;
	h2a.engine.allow_pick_up = h2a_allow_pick_up;
	h2a.engine.player_killed_player = h2a_player_killed_player;
	h2a.engine.format_message = h2a_format_message;
	h2a.engine.starting_location_rating = h2a_starting_location_rating;
	return &h2a.engine;
}

/* ---------- game_engine.c's, h2_hud.c's, h2_menu.c's, the bots' */

boolean h2_assault_hud_charge(
	long player_index,
	real *fraction)
{
	long slot;

	*fraction = 0.0f;
	if (!assault_active() || player_index == NONE)
		return FALSE;
	/* (a Halo 3 level's: a defender on his goal area where a bomb is planted, the disarming left - full at first,
	emptying as he disarms - as the original's get_hud_interface_state has it) */
	for (slot = 0; h2a.h3 && slot < H2A_SLOTS; slot++)
	{
		long plate = h2a.arming_plates[slot];

		if (h2a.planted[slot] && plate != NONE && h2a_team(player_index) == h2a.plates[plate].team && h2a.h3_disarm_ticks > 0 &&
			h2a.h3_disarm[slot] > 0 && h2a_player_on_plate(player_index, plate))
		{
			*fraction = PIN((real)h2a.h3_disarm[slot] / (real)h2a.h3_disarm_ticks, 0.0f, 1.0f);
			return TRUE;
		}
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] == player_index && h2a.arming[slot] > 0 && h2a.arming_ticks > 0)
		{
			*fraction = PIN((real)h2a.arming[slot] / (real)h2a.arming_ticks, 0.0f, 1.0f);
			return TRUE;
		}
	}
	return FALSE;
}

boolean h2_assault_refuses_seat(
	long unit_index,
	long target_unit_index,
	short seat_index)
{
	unsigned long refused = h2a.bomb_weapon_flags;

	if (!assault_active() || TEST_FLAG(h2a.flags, _assault_carrier_drives_bit) ||
		!(refused & (H2A_WEAPON_PREVENTS_DRIVING | H2A_WEAPON_PREVENTS_GUNNING)) || !h2a_unit_holds_bomb(unit_index))
	{
		return FALSE;
	}
	return ((refused & H2A_WEAPON_PREVENTS_DRIVING) && unit_seat_is_driver(target_unit_index, seat_index)) ||
		((refused & H2A_WEAPON_PREVENTS_GUNNING) && unit_seat_is_gunner(target_unit_index, seat_index));
}

boolean h2_assault_carrier_swap(
	long unit_index,
	short inventory_index,
	boolean asked)
{
	/* (the switch asked stands for a few updates: the controls are read
	more often than a player's action is made from them) */
	static struct { long unit_index; long tick; } asks[4] = { { NONE, 0 }, { NONE, 0 }, { NONE, 0 }, { NONE, 0 } };
	long weapon_index, slot, k, found = NONE, tick = (long)game_time_get();

	if (!assault_active() || unit_index == NONE)
		return FALSE;
	weapon_index = unit_inventory_get_weapon(unit_index, inventory_index);
	if (weapon_index == NONE || (slot = h2a_slot_of(weapon_index)) == NONE || h2a.planted[slot])
		return FALSE;
	for (k = 0; k < (long)NUMBEROF(asks); k++)
	{
		if (asks[k].unit_index == unit_index)
			found = k;
	}
	if (asked)
	{
		/* (its entry, or the oldest) */
		for (k = 0; found == NONE && k < (long)NUMBEROF(asks); k++)
		{
			if (asks[k].unit_index == NONE || tick - asks[k].tick > 4 || tick < asks[k].tick)
				found = k;
		}
		if (found == NONE)
			found = 0;
		asks[found].unit_index = unit_index;
		asks[found].tick = tick;
	}
	return found != NONE && tick >= asks[found].tick && tick - asks[found].tick <= 1;
}

boolean h2_assault_carrier_action(
	long unit_index,
	long weapon_index,
	unsigned long *control_flags,
	real *primary_trigger,
	short *desired_weapon_index)
{
	struct unit_datum *unit;
	long slot;

	if (!assault_active() || unit_index == NONE || weapon_index == NONE || (slot = h2a_slot_of(weapon_index)) == NONE ||
		h2a.planted[slot])
	{
		return FALSE;
	}
	unit = unit_get(unit_index);
	/* (the weapon switch lets the bomb go: his action asks for no weapon,
	or for another - player_control.c, h2_assault_carrier_swap) */
	if (*desired_weapon_index != unit->unit.current_weapon_index)
	{
		if (h2a_logging())
			platform_log("assault: bomb %ld: its carrier switches weapons: dropped", slot);
		unit_drop_current_weapon(unit_index, TRUE);
	}
	*desired_weapon_index = unit->unit.current_weapon_index;
	/* (the trigger swings the bomb: the melee's control, and no shot) */
	if (TEST_FLAG(*control_flags, _unit_control_weapon_primary_trigger_bit))
	{
		SET_FLAG(*control_flags, _unit_control_weapon_primary_trigger_bit, FALSE);
		SET_FLAG(*control_flags, _unit_control_use_equipment_bit, TRUE);
	}
	*primary_trigger = 0.0f;
	/* (no grenades with a weapon whose tag says so: Halo 2's bomb) */
	if (h2a.bomb_weapon_flags & H2A_WEAPON_PREVENTS_GRENADES)
	{
		SET_FLAG(*control_flags, _unit_control_weapon_secondary_trigger_bit, FALSE);
		SET_FLAG(*control_flags, _unit_control_throw_grenade_bit, FALSE);
	}
	return TRUE;
}

boolean h2_assault_hides_pickup(
	long weapon_definition_index)
{
	long slot;

	for (slot = 0; assault_active() && slot < H2A_SLOTS; slot++)
	{
		struct weapon_datum *weapon = h2a.bombs[slot] != NONE ? weapon_try_and_get(h2a.bombs[slot]) : NULL;

		if (weapon && object_get(h2a.bombs[slot])->definition_index == weapon_definition_index)
			return TRUE;
	}
	return FALSE;
}

void h2_assault_display_name(
	struct game_variant const *variant,
	char *text,
	long size)
{
	static char const *const names[NUMBER_OF_ASSAULT_MODES] = { "Assault", "Single Bomb", "Neutral Bomb" };
	struct assault_variant settings;
	char const *full;
	long length;

	if (!assault_variant(variant) || size <= 0)
		return;
	memcpy(&settings, &variant->game_engine_variant, sizeof(settings));
	full = names[PIN(settings.mode, 0, NUMBER_OF_ASSAULT_MODES - 1)];
	length = (long)strlen(text);
	/* (a name the variant's 11 characters cut short - "Neutral Bom" -, or
	none: its mode's whole name) */
	if (length == 0 || (length == (long)NUMBEROF(variant->human_readable_game_description) - 1 &&
		!strncmp(full, text, (size_t)length) && (long)strlen(full) > length))
	{
		snprintf(text, (size_t)size, "%s", full);
	}
}

boolean h2_assault_player_arming(
	long player_index)
{
	long slot;

	if (!assault_active() || !h2a.h3 || player_index == NONE)
		return FALSE;
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] == player_index && !h2a.planted[slot] && h2a.arming[slot] > 0)
			return TRUE;
	}
	return FALSE;
}

boolean h2_assault_sudden_death(void)
{
	return assault_active() && h2a.h3 && h2a.h3_sudden_state == H2A_SUDDEN_ON;
}

boolean h2_assault_carrying(
	long player_index)
{
	long slot;

	if (!assault_active() || player_index == NONE)
		return FALSE;
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] == player_index)
			return TRUE;
	}
	return FALSE;
}

boolean h2_assault_player_disarms(
	long player_index,
	long *disarmed)
{
	long absolute_index = h2a_absolute(player_index);

	*disarmed = 0;
	if (!assault_active() || !h2a.h3 || absolute_index == NONE)
		return FALSE;
	*disarmed = h2a.disarmed[absolute_index];
	return TRUE;
}

long h2_assault_goal_fuse_left(
	long goal_index)
{
	long slot = goal_index - H2A_GOAL_BOMB;

	if (!assault_active() || !h2a.h3 || slot < 0 || slot >= H2A_SLOTS || !h2a.planted[slot])
		return NONE;
	return MAX(h2a.h3_fuse_seconds - MAX(h2a.h3_seconds[slot], 0), 0);
}

boolean h2_assault_player_counts(
	long player_index,
	long *armed,
	long *carrier_kills)
{
	long absolute_index = h2a_absolute(player_index);

	*armed = *carrier_kills = 0;
	if (!assault_active() || absolute_index == NONE)
		return FALSE;
	*armed = h2a.armed[absolute_index];
	*carrier_kills = h2a.carrier_kills[absolute_index];
	return TRUE;
}

long assault_bot_goals(
	long player_index,
	real_point3d *positions,
	long maximum)
{
	long team = h2a_team(player_index), count = 0, slot, plate;

	if (!assault_active() || team == NONE || maximum <= 0)
		return 0;
	/* (carrying: the plates it arms at) */
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		if (h2a.carriers[slot] != player_index)
			continue;
		for (plate = 0; plate < h2a.plate_count && count < maximum; plate++)
		{
			if (h2a_plate_armable(plate, team))
				positions[count++] = h2a.plates[plate].point;
		}
		return count;
	}
	/* (a Halo 3 level: a bomb planted on the team's own goal area, to disarm; the bots stand on it) */
	for (slot = 0; h2a.h3 && slot < H2A_SLOTS && count < maximum; slot++)
	{
		long plate = h2a.arming_plates[slot];

		if (h2a.planted[slot] && plate != NONE && h2a.plates[plate].team == team)
			positions[count++] = h2a.plates[plate].point;
	}
	if (count > 0)
		return count;
	/* (else its bomb lying about, the enemy's carrier or bomb) */
	for (slot = 0; slot < H2A_SLOTS && count < maximum; slot++)
	{
		if (h2a.bombs[slot] == NONE || !weapon_try_and_get(h2a.bombs[slot]) || !h2a_slot_in_play(slot) || h2a.planted[slot])
			continue;
		if (h2a.carriers[slot] != NONE && h2a_team(h2a.carriers[slot]) == team)
			continue;
		/* (Halo 3's: not the other team's bomb lying where the bot may not take it) */
		if (h2a.h3 && h2a.carriers[slot] == NONE && !h2a_may_carry(player_index, slot))
			continue;
		item_get_position_even_if_in_inventory(h2a.bombs[slot], &positions[count]);
		positions[count++].z += 0.3f;
	}
	return count;
}

/* ---------- the distributed netcode */

long assault_write_network_state(
	byte *buffer,
	long size)
{
	struct assault_network_state state;
	struct assault_network_state_h3 h3;
	long slot;

	if (size < (long)(sizeof(state) + (h2a.h3 ? sizeof(h3) : 0)))
		return 0;
	csmemset(&state, 0, sizeof(state));
	state.version = H2A_NETWORK_STATE_VERSION;
	state.mode = (byte)h2a.mode;
	state.round = (byte)h2a.round;
	state.defender = (byte)h2a.defender;
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		state.bombs[slot] = h2a.bombs[slot];
		state.carriers[slot] = distributed_player_to_byte(h2a.carriers[slot]);
		state.arming[slot] = (byte)(h2a.arming_ticks > 0 ? PIN(h2a.arming[slot] * 255 / h2a.arming_ticks, 0, 255) : 0);
		state.plates[slot] = h2a.arming_plates[slot] != NONE ? (byte)h2a.arming_plates[slot] : H2A_NONE;
		state.planted[slot] = (byte)(h2a.planted[slot] != FALSE);
	}
	state.team_score[0] = h2a.team_score[0];
	state.team_score[1] = h2a.team_score[1];
	state.round_ticks_left = h2a.round_ticks_left;
	csmemcpy(state.armed, h2a.armed, sizeof(state.armed));
	csmemcpy(state.carrier_kills, h2a.carrier_kills, sizeof(state.carrier_kills));
	csmemcpy(state.events, h2a.events, sizeof(state.events));
	csmemcpy(buffer, &state, sizeof(state));
	if (!h2a.h3)
		return sizeof(state);
	/* (a Halo 3 level's game: its own state after Halo 2's) */
	csmemset(&h3, 0, sizeof(h3));
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		h3.disarm[slot] = (byte)(h2a.h3_disarm_ticks > 0 ? PIN(h2a.h3_disarm[slot] * 255 / h2a.h3_disarm_ticks, 0, 255) : 0);
		h3.fuse_seconds[slot] = (byte)PIN(h2a.h3_seconds[slot] + 1, 0, 255);
	}
	h3.sudden_death = (byte)h2a.h3_sudden_state;
	csmemcpy(h3.disarmed, h2a.disarmed, sizeof(h3.disarmed));
	csmemcpy(buffer + sizeof(state), &h3, sizeof(h3));
	return sizeof(state) + sizeof(h3);
}

/* a client: a state refused, logged once a game for each reason */
static boolean h2a_refuse(long reason, char const *why)
{
	static unsigned long logged;

	if (game_time_get() < 2)
		logged = 0;
	if (!(logged & (1UL << reason)))
		platform_log("assault: the host's state refused: %s", why);
	logged |= 1UL << reason;
	return FALSE;
}

boolean assault_read_network_state(
	byte const *buffer,
	long size,
	boolean first)
{
	struct assault_network_state state;
	struct assault_network_state_h3 h3;
	long slot, k;

	if (size != (long)(sizeof(state) + (h2a.h3 ? sizeof(h3) : 0)))
		return h2a_refuse(0, "its size");
	csmemcpy(&state, buffer, sizeof(state));
	if (h2a.h3)
		csmemcpy(&h3, buffer + sizeof(state), sizeof(h3));
	if (state.version != H2A_NETWORK_STATE_VERSION || state.mode != h2a.mode || state.defender >= H2A_TEAMS ||
		(long)state.round >= h2a.rounds)
	{
		return h2a_refuse(1, "its version, mode, round or defenders");
	}
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		struct weapon_datum *weapon = state.bombs[slot] != NONE ? weapon_try_and_get(state.bombs[slot]) : NULL;

		if ((state.bombs[slot] != NONE && weapon && !weapon_is_flag(state.bombs[slot])) ||
			(state.carriers[slot] != H2A_NONE && state.carriers[slot] >= H2A_PLAYERS) ||
			(state.plates[slot] != H2A_NONE && state.plates[slot] >= h2a.plate_count) || state.planted[slot] > 1)
		{
			return h2a_refuse(2, "a bomb");
		}
	}
	for (k = 0; k < H2A_TEAMS; k++)
	{
		if (state.team_score[k] < 0 || state.team_score[k] > H2A_MAXIMUM_SCORE)
			return h2a_refuse(3, "a score");
	}
	if (state.round_ticks_left != NONE && (state.round_ticks_left < 0 || state.round_ticks_left > 3600L * TICKS_PER_SECOND))
		return h2a_refuse(4, "the round's time");
	for (k = 0; k < H2A_EVENT_RING; k++)
	{
		struct h2a_event const *event = &state.events[k];

		if (event->sequence && (event->event > H2A_EVENTS_LAST || (event->cause != H2A_NONE && event->cause >= H2A_PLAYERS) ||
			(event->cause_team != H2A_NONE && event->cause_team >= H2A_TEAMS) ||
			(event->effect_team != H2A_NONE && event->effect_team >= H2A_TEAMS) ||
			(event->plate != H2A_NONE && event->plate >= h2a.plate_count)))
		{
			return h2a_refuse(5, "an event");
		}
	}
	/* (the bombs whose objects the client has: the host's, at the same
	indices everywhere) */
	h2a.round = state.round;
	h2a.defender = state.defender;
	for (slot = 0; slot < H2A_SLOTS; slot++)
	{
		h2a.bombs[slot] = state.bombs[slot];
		h2a.carriers[slot] = state.carriers[slot] != H2A_NONE ? distributed_player_from_byte(state.carriers[slot]) : NONE;
		h2a.arming[slot] = state.arming[slot] * h2a.arming_ticks / 255;
		h2a.arming_plates[slot] = state.plates[slot] != H2A_NONE ? state.plates[slot] : NONE;
		h2a.planted[slot] = state.planted[slot] != 0;
	}
	h2a.team_score[0] = state.team_score[0];
	h2a.team_score[1] = state.team_score[1];
	h2a.round_ticks_left = state.round_ticks_left;
	csmemcpy(h2a.armed, state.armed, sizeof(h2a.armed));
	csmemcpy(h2a.carrier_kills, state.carrier_kills, sizeof(h2a.carrier_kills));
	if (h2a.h3)
	{
		for (slot = 0; slot < H2A_SLOTS; slot++)
		{
			h2a.h3_disarm[slot] = h3.disarm[slot] * h2a.h3_disarm_ticks / 255;
			h2a.h3_seconds[slot] = (long)h3.fuse_seconds[slot] - 1;
		}
		csmemcpy(h2a.disarmed, h3.disarmed, sizeof(h2a.disarmed));
		/* (the sudden death told here when it starts, as on the host) */
		if (h3.sudden_death == H2A_SUDDEN_ON && h2a.h3_sudden_state == H2A_SUDDEN_NONE && !first)
			h3_medals_sudden_death();
		h2a.h3_sudden_state = h3.sudden_death <= H2A_SUDDEN_ENDING ? h3.sudden_death : H2A_SUDDEN_NONE;
	}
	/* the events past the last seen, told in their order (the first state's
	are the past: not told) */
	{
		byte newest = 0;
		boolean any = FALSE;

		for (k = 0; k < H2A_EVENT_RING; k++)
		{
			if (state.events[k].sequence && (!any || (signed char)(state.events[k].sequence - newest) > 0))
				newest = state.events[k].sequence, any = TRUE;
		}
		if (any && h2a.seen_any && !first)
		{
			byte sequence;

			for (sequence = (byte)(h2a.seen + 1); (signed char)(newest - sequence) >= 0; sequence++)
			{
				for (k = 0; k < H2A_EVENT_RING; k++)
				{
					if (state.events[k].sequence == sequence)
					{
						platform_log("assault: the host says event %d (sequence %d)", (int)state.events[k].event, (int)sequence);
						h2a_show(&state.events[k]);
					}
				}
			}
		}
		if (any)
		{
			h2a.seen = newest;
			h2a.seen_any = TRUE;
		}
	}
	return TRUE;
}

#ifdef HALO_BIG_ENDIAN
/* the state between this machine's byte order and the wire's (its longs:
the rest are bytes) */
void distributed_wire_swap(void *data, long count, long size);

void assault_network_state_byte_swap(
	byte *buffer,
	long size)
{
	/* (a Halo 3 level's state's own part is bytes alone) */
	if (size != (long)sizeof(struct assault_network_state) &&
		size != (long)(sizeof(struct assault_network_state) + sizeof(struct assault_network_state_h3)))
	{
		return;
	}
	distributed_wire_swap(buffer + offsetof(struct assault_network_state, bombs), H2A_SLOTS, sizeof(long));
	distributed_wire_swap(buffer + offsetof(struct assault_network_state, team_score), H2A_TEAMS + 1, sizeof(long));
}
#endif
