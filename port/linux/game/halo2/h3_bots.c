/*
H3_BOTS.C

port: the multiplayer bots' rules on a Halo 3 level (h3_bots.h).

mpbots.c plays every title's bots. What a Halo 3 level needs of them that
the other titles' levels do not is here, asked from mpbots.c's HALO_HALO2
blocks; off a Halo 3 level every answer is "as before".

The flag, the ball and the bomb: in this engine's game types the trigger
lets them go (Halo CE's rule for a weapon that is the game's flag, which the
Halo 3 game types played on it keep). A bot fires at any enemy it sees, so a
carrier let the flag or the ball go within a second of seeing one and took
it again a moment later, and a flag seldom left its base. A carrier on a
Halo 3 level does not pull the trigger; it still strikes close up, and goes
where it went. Nor does a carrier turn aside for an item, an enemy last
seen or, its way home found shut a moment, a while away from the game's
goals: carriers that left the flag run for weapons died in the middle of
the map, and no flag came home (h3_bots_carrier_goes_on).

Skill: the bots' skills are Normal's numbers scaled by the campaign's
difficulty table, damage with them. On a Halo 3 level that left each skill
turning to its target's true place every tick, 330 degrees a second, so a
strafing player was never led off its aim; aiming at a player gone behind a
wall for half a second, and taking one back in sight within two seconds with
no reaction and no aim error; and at Heroic and Legendary dealing a player
1.4 and 1.8 times the game's damage and taking 1.2 and 1.4 times less. Here
each skill has its own reaction, aim and memory instead
(h3_bots_skills), and aims by its target as it saw it a moment ago
(h3_bots_target_seen): a player follows a target a fraction of a second
behind, and a strafe that turns leads the aim off for that long. Out of
sight the target is aimed at where it was last seen going, not where it is
behind the wall. No skill deals a player more than the game's damage or
takes less (mpbots.c: Easy keeps the difficulty table's handicap).

These numbers are this engine's stand-ins: a map's files say nothing of
bots, and Halo 3 has no multiplayer bots to measure. They were set by
measuring the bots against bots that strafe and do not fire (Guardian,
Valhalla): the time from a new target's sight to the trigger, the share of
the firing time the aim is on a target that strafes and on one that just
turned, the share of the rounds that hit.

King of the Hill: the game shows the hill's nav point only to players off
the hill. A bot that stepped on lost its goal and left at once for a weapon
or after an enemy, came back when the nav point showed again, and left
again: the hill changed hands every second or two. A bot on the hill keeps
the ground under the nav point it was last shown as its goal and fights
from there (h3_bots_hill_goal; a health pack when hurt still comes first).
When the hill moves the nav point shows again and it goes to the new one.
Territories keeps its own goals.

A shut base door: a level's switch door (Orbital's lower base) shuts its
base's way in, and only a switch on the inside opens it. A carrier of that
team found no way home with the flag. While a team-mate carries the enemy
flag and has no way home but through such a door, a bot that can walk to
its switch goes there and presses it (h3_bots_door_for_carrier; the press
is the devices' stand-in for a bot beside a switch).

Team-mates: a bot fired at its target with a team-mate between, and its
rounds went into the team-mate: in team games a few kills of a side's own in
every ten minutes, most of them a bot's. A bot holds its fire while a team-
mate stands in the line of fire before its target (h3_bots_ally_in_line).

Footing: Halo 3's levels hang over drops no player survives, or over the
level's kill volumes (Guardian's middle over its pit, Construct's over the
shafts). A bot off its path - strafing in a fight, backing off, getting
unstuck, straight on where its path ended short - walked off and fell to
its death. h3_bots_footing looks for ground the way the bot is about to
walk, turns it to a way with ground or stops it, and h3_bots_jump_lands
holds a jump that would carry it off; ground inside a kill volume is none.

A way out: some of a Halo 3 level's floors are pockets the navigation does
not join to the rest (The Pit has two beside its middle), and a bot that
walked or fell in found no way to any goal and stood there for minutes. A
bot whose region leads nowhere steps, drops or jumps to the nearest floor
about it that does lead to its goal (h3_bots_way_out). Such a pocket can
lie over the floor that leads on, at its height (a placed object's floor
on the level's): a floor that near is searched from as it stands. A ledge up
out of one is jumped from its foot, the feet tucked; from further out the
jump fell short of the lip.

Low ceilings: some of a Halo 3 level's stairs and ramps have room under
them (The Pit's, four of them): a bot walked in standing, stuck fast under
the slope, and stayed there minutes. A bot with a ceiling over it lower
than a standing biped's head walks crouched and does not jump
(h3_bots_low_ceiling). And a railing with nothing to stand on past it is no
wall to push at: a bot whose path ended short pushed at Guardian's middle
railing toward a goal below (h3_bots_footing). A stair whose first riser
is higher than a biped steps (Valhalla's, before one base, on the Xbox 360
files) walled a bot's chest with the steps above it, so it was taken for a
tall wall and walked round for good: a riser no higher than a jump ahead is
jumped as a low wall is (h3_bots_riser_ahead).

Weapons in the air: a Halo 3 graph's weapon actions - a reload, a change of
weapons - leave the unit's animation state unset while they run, and the
landing update keeps the state it finds (h3_spec_physics.c): a bot that
landed then, even off a step, halted the game (units.c's
unit_update_animation: a desired state out of range). Bots stuck at an item
they could not reach, hopping and changing weapons over and over, or holding
reload on an empty weapon with no rounds left, met it now and then. A bot
does not press reload with no rounds left to load, neither reloads nor
changes weapons in the air, and does not jump while a reload or a change is
under way (h3_bots_reload_useful, h3_bots_weapon_waits,
h3_bots_weapon_busy).

A floor the navigation has in none of its regions (The Pit's floor under its
stairs' landings: a bot that dropped through the stair stood there) is left
as a pocket is, and only for a place it can reach in a straight line - not
the stair over its head (h3_bots_off_navigation). And where bots give up
again and again below a path step they cannot walk up to - a stair too steep
for the biped, Valhalla's before one base on the Xbox 360 files - that step
and the treads about it are closed to their searches for the map
(h3_bots_no_way_up), so they go another way. An item lying under a floor
too near over it to stand at it (Valhalla's beside its flag platforms) is
left alone (h3_bots_item_buried): bots stood over it for minutes.

Sight: the bots' sight test lets its line through two-sided surfaces, which
in Halo CE's levels are panes of glass. A Halo 3 level's are railings,
grates and thin panels (Guardian's middle), and a shot stops at them: a bot
saw, turned to and fired at players it could not hit, and ones a player
behind such a panel could not have seen. On a Halo 3 level the sight line
stops where a shot does (h3_bots_sight_flags).

Decks: Sandtrap's flag and bomb stands are on its Elephants, 2.5 units over
the sand, and the level's navigation knows nothing of a vehicle: a bot sent
to a stand stood on the sand under the hull, and no flag or bomb was ever
taken there. A vehicle as big as a base has its top mapped once a map
(h3_bots_deck_of: a height map from rays down onto it, the thin walls
between its cells, the open ground about it). The rays look through what is
parked on it, and read the floor under a roof or an arch as well as its top:
an Elephant's bay runs on under its middle deck, and the ramp between the
two under arches. A step up with no face to climb is a doorway under a roof,
not a ledge. What the rays miss the bots learn: a way a bot makes no
progress along is held as walled a while, on every deck of that vehicle
(h3_bots_deck_learn). A goal on it is gone to by
the ground beside the hull where a step or a jump leads up
(h3_bots_deck_goal), round the hull over that ground, and on over the deck
cell by cell, jumping where the next is higher than a step
(h3_bots_deck_walk). A bot up on a deck whose goal is elsewhere - a carrier
with the flag - walks to its edge, by one it could have boarded by first,
and off (h3_bots_deck_leave). A bot on the ground whose path crosses the
hull walks round it (h3_bots_deck_round). Seats whose entrance is on a deck (its
turrets') are boarded the same way; no bot drives an Elephant off with the
stands it carries (h3_bots_vehicle_is_deck).

Capture the Flag: a bot went for the enemy flag alone and took it in the
middle of its defenders; a carrier holds its fire, so most were dead within
seconds of the take (Orbital: every carrier in three games). A bot on its
way in holds a few seconds for a team-mate coming up behind
(h3_bots_ctf_gather); fighting by the flag while a defender lives beside it,
it fights first; and the team-mates that go along with a carrier go ahead
of it on its way home, where the enemy it will meet is (h3_bots_ctf_ahead).
A carrier far from home rides as a passenger (the game seats a carrier
nowhere else), a team-mate going with it driving it there
(h3_bots_carrier_rides).

These distances and times are this engine's stand-ins, set by measuring
bot matches: nothing in a map's files says how a team attacks.

HALO_H3_BOTS=0: none of these rules (the bots as before), to compare.
*/

#include "cseries.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "objects/objects.h"
#include "physics/collisions.h"
#include "units/bipeds.h"
#include "units/units.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "tag_files/tag_files.h"

#include "ai_nav.h"
#include "h3_bots.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

boolean halo3_mode_active(void);
/* (game_engine.c's, h2_territories.c's) */
long game_engine_port_player_goals(long player_index, real_point3d *positions, long maximum);
boolean territories_active(void);
/* (ai_nav.c's and h3_campaign_devices.inc's: the walk over the searches' surfaces, a switch's door) */
real ai_nav_guide_walk(long start_surface_index, long goal_surface_index, long now);
boolean ai_nav_door_opens_way(long door, long start_surface_index, long goal_surface_index, long now);
boolean h3_campaign_bot_switch(long index, float *place, long *door);
/* (h3_campaign.c) */
boolean h3_kill_volumes_hold(real_point3d const *point);
void platform_log(char const *format, ...);

/* ---------- constants */

/* the sights of its target a bot keeps: one a tick, this many ticks back;
and how many bots keep them (mpbots.c's MAXIMUM_BOTS is 15) */
#define H3_BOTS_SIGHTS 32
#define H3_BOTS_TRACKS 16

#define H3_BOTS_PI 3.14159265f
/* a biped's chest over its feet, where the way ahead is looked along */
#define H3_BOTS_CHEST_HEIGHT 0.4f
/* how far ahead of a bot the ground is looked for: a few ticks' walk */
#define H3_BOTS_FOOTING_AHEAD 0.6f
/* how far below its feet ground still counts: a step or a low ledge it
walks off and back up; a drop beyond is the path's to plan (ai_nav.c's
drops), not a strafe's */
#define H3_BOTS_FOOTING_DROP 1.5f
/* a jump's reach and how high it clears (a Halo 3 biped jumps 1.14: ai_nav.c),
and the steps along its reach the ground is looked for at */
#define H3_BOTS_JUMP_REACH 2.1f
#define H3_BOTS_JUMP_HEIGHT 1.0f
#define H3_BOTS_JUMP_STEPS 3
/* the steepest ground that counts (its normal's height): a biped slides
down anything steeper */
#define H3_BOTS_GROUND_NORMAL 0.64f
/* how high over its feet a standing biped's head is, near enough (a stand-in:
a Halo 3 biped stands some 0.7 tall); a ceiling under it, it crouches */
#define H3_BOTS_HEADROOM 0.75f
/* a floor this near over an item: none can stand at it */
#define H3_BOTS_ITEM_ROOF 0.6f
/* how high over a bot a ray down looks for a floor it stands under */
#define H3_BOTS_UNDER_FLOOR_CHECK 1.8f
/* the level and what is built into it (a Halo 3 level's instanced geometry -
The Pit's stairs - is objects to a ray) */
#define H3_BOTS_SOLID_FLAGS (FLAG(_collision_test_structure_bit) | FLAG(_collision_test_objects_bit) | \
	FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit))
/* a path step this much higher than a bot, no further than this, is one it
could not walk up to when it gives its goal up there */
#define H3_BOTS_NO_WAY_RISE 0.6f
#define H3_BOTS_NO_WAY_NEAR 3.0f
/* ... and how far about that step its treads are closed with it */
#define H3_BOTS_NO_WAY_AROUND 2.0f
/* ... nor when a floor hangs this near over the bot */
#define H3_BOTS_NO_WAY_SKY 2.5f
/* how far ahead a riser is looked for, and the least rise that is one (a
biped walks up less: a stand-in) */
#define H3_BOTS_RISER_AHEAD 0.5f
#define H3_BOTS_RISER_LOW 0.35f

/* decks: a big vehicle's top a goal can lie on (Sandtrap's Elephants carry
its flag and bomb stands). The height map's cells, how many each way of its
middle along the vehicle's forward and left, and the rays' start over its
origin; a vehicle this big at least (its bounding radius) */
#define H3_BOTS_DECKS 4
#define H3_BOTS_DECK_CELL 0.2f
#define H3_BOTS_DECK_HALF_X 52
#define H3_BOTS_DECK_HALF_Y 36
#define H3_BOTS_DECK_NX (2 * H3_BOTS_DECK_HALF_X + 1)
#define H3_BOTS_DECK_NY (2 * H3_BOTS_DECK_HALF_Y + 1)
#define H3_BOTS_DECK_CELLS (H3_BOTS_DECK_NX * H3_BOTS_DECK_NY)
#define H3_BOTS_DECK_TOP 9.0f
#define H3_BOTS_DECK_RADIUS 3.0f
/* a cell's height: none (nothing of the vehicle under it), a wall (too
steep to stand on) */
#define H3_BOTS_DECK_NONE (-128)
#define H3_BOTS_DECK_WALL (-127)
/* (the lowest top kept, quarter units under the vehicle's origin: a ramp
down to the ground) */
#define H3_BOTS_DECK_LOWEST (-100)
/* a step walked up, a jump's height (a Halo 3 biped's is 1.14: ai_nav.c),
the drop walked off; the walk's cost of a cell, a diagonal, a jump */
#define H3_BOTS_DECK_STEP 0.4f
#define H3_BOTS_DECK_JUMP 1.0f
#define H3_BOTS_DECK_DROP 3.0f
#define H3_BOTS_DECK_FAR 0xFFFF
/* the rays across between two cells that look for a wall: one level, this
high over the higher cell (a railing's height, over a step a biped walks up
or jumps), and two aslant between it and the low height (a rail's bars) */
#define H3_BOTS_DECK_RAIL 0.6f
#define H3_BOTS_DECK_RAIL_LOW 0.2f
/* how far over the lower cell's top a ledge's face is looked for */
#define H3_BOTS_DECK_FACE 0.3f
/* the room a biped walks under: from a floor to what is over it */
#define H3_BOTS_DECK_HEADROOM 1.0f
/* a thing overhead is thin - an arch, a beam - with no more cells about it
as high than this */
#define H3_BOTS_DECK_THIN 3
/* the ways learned as held: how many at once, how long a bot makes no way
before one is, how long it is kept, and how near the cell it came nearest
its goal at the bot still is when one is learned */
#define H3_BOTS_DECK_LEARNED 192
#define H3_BOTS_DECK_LEARN_TICKS (TICKS_PER_SECOND * 5 / 2)
#define H3_BOTS_DECK_LEARN_KEEP (TICKS_PER_SECOND * 120)
#define H3_BOTS_DECK_LEARN_NEAR 0.6f
/* a bot this high over a cell's top still walks the deck: it stands on a
thing parked there */
#define H3_BOTS_DECK_ON_THING 1.5f
/* a bot on the ground beside a hull: its feet no higher over the vehicle's
origin than this */
#define H3_BOTS_DECK_ROUND_HIGH 0.2f
/* what a way off over a high edge counts against one at a jump's height
(as a walk across the deck this long) */
#define H3_BOTS_DECK_HIGH_EDGE 12.0f
/* how near the hull's middle (along the vehicle and across it) a bot on the
ground walks round the hull to where it boards: the rest of the way the
level's paths take it */
#define H3_BOTS_DECK_HULL_NEAR_X 7.0f
#define H3_BOTS_DECK_HULL_NEAR_Y 5.0f
/* what a step onto open ground against the hull costs on top of the step */
#define H3_BOTS_DECK_HULL_COST 40

/* CTF: how near the flag a bot on its way in still holds for a team-mate
coming up behind (nearer, it is in the enemy's base), and from how far out;
how near a team-mate is with it, how far behind one is still waited for,
for how long a life, and how near a living enemy makes it go on; and how far
ahead of a carrier, along the carrier's path, those with it go */
#define H3_BOTS_GATHER_NEAR 6.0f
#define H3_BOTS_GATHER_FAR 16.0f
#define H3_BOTS_GATHER_TOGETHER 5.0f
#define H3_BOTS_GATHER_REACH 20.0f
#define H3_BOTS_GATHER_TICKS (TICKS_PER_SECOND * 8)
#define H3_BOTS_GATHER_ENEMY 10.0f
#define H3_BOTS_AHEAD_WALK 7.0f
/* ... and, fighting near the flag, how near it a living enemy keeps a bot
off it (it fights first: with the flag in hand it cannot fire), from how far
out, and for how long a life at most */
#define H3_BOTS_CLEAR_ENEMY 8.0f
#define H3_BOTS_CLEAR_REACH 10.0f
#define H3_BOTS_CLEAR_TICKS (TICKS_PER_SECOND * 10)

/* ---------- definitions */

struct h3_bots_deck
{
	long vehicle_index;
	long definition_index;
	long walkable;
	/* each cell's top over the vehicle's origin along its up, in quarter units */
	signed char height[H3_BOTS_DECK_NX][H3_BOTS_DECK_NY];
	/* the cells with nothing of the vehicle over them that join the open
	ground about it (not a gap in its floor, a ray down to the sand inside
	its hull) */
	unsigned char outside[H3_BOTS_DECK_CELLS];
	/* each cell's ways to the cells beside it a wall of the vehicle stands
	across (a bit a way, as h3_bots_deck_beside's steps): a railing, a bulkhead
	- thin walls a ray from above does not see */
	unsigned char blocked[H3_BOTS_DECK_CELLS];
	/* ... and the ways a bot made no way along (h3_bots_deck_learn): what the
	rays do not see - a Mongoose parked in the bay, a rail's bars. Kept a
	while, then tried again; `version` counts the changes, for the walks
	worked out before one */
	unsigned char held[H3_BOTS_DECK_CELLS];
	struct
	{
		long cell;
		long tick;
		unsigned char steps;
	} learned[H3_BOTS_DECK_LEARNED];
	long learned_count;
	long expire_tick;
	long version;
};

struct h3_bots_sight
{
	long tick;
	real_point3d point;
	real_vector3d velocity;
};

struct h3_bots_track
{
	long target_unit_index;
	long tick;
	struct h3_bots_sight sights[H3_BOTS_SIGHTS];
};

/* ---------- globals */

/* easy, normal, heroic, legendary */
static struct h3_bots_skill const h3_bots_skills[4] =
{
	/* reaction s, aim error deg, settle s, tremble x, turn deg/tick, fire cone, lead, head chance, sight delay, memory */
	{ 0.90f, 13.0f, 1.6f, 1.2f, 7.0f, 2.6f, 0.4f, 0.15f, 9, 15 },
	{ 0.65f, 10.0f, 1.3f, 1.0f, 8.5f, 2.0f, 0.5f, 0.30f, 7, 20 },
	{ 0.45f, 7.5f, 1.0f, 0.8f, 10.0f, 1.6f, 0.7f, 0.45f, 6, 30 },
	{ 0.30f, 5.0f, 0.8f, 0.6f, 12.0f, 1.2f, 0.9f, 0.65f, 4, 45 },
};

static struct h3_bots_track h3_bots_tracks[H3_BOTS_TRACKS];
/* King: the hill's nav point each bot was last shown, and the ground under it
(surface NONE for none yet) */
static struct
{
	real_point3d nav_point;
	real_point3d ground;
	long surface_index;
} h3_bots_hills[H3_BOTS_TRACKS];
/* (the minute report's) the off-path moves and jumps held back for want of ground */
/* the shut door a team-mate's carrier waits on: each bot's last look (tick NONE for none) */
static struct
{
	long tick;
	boolean found;
	real_point3d press;
	long surface_index;
} h3_bots_doors[H3_BOTS_TRACKS];
static long h3_bots_doors_opened;
/* ... and the bot of each team that went to open it last, when (NONE for none) */
#define H3_BOTS_TEAMS 16
static struct
{
	long bot_index;
	long tick;
} h3_bots_door_claims[H3_BOTS_TEAMS];
static boolean h3_bots_door_look(long bot_index, long surface_index, long carrier_surface_index, long stand_surface_index,
	long now);
static long h3_bots_footing_kept, h3_bots_jumps_kept, h3_bots_ways_out, h3_bots_fire_held, h3_bots_crouched, h3_bots_risers,
	h3_bots_reloads_held, h3_bots_items_buried;
/* the decks looked at this map, and each bot's goal on one: the deck (NONE
for none), the goal in its frame and its cell, the walk from each cell to
it, the ground it boards from and the cell it steps or jumps onto there */
static struct h3_bots_deck h3_bots_decks[H3_BOTS_DECKS];
static long h3_bots_deck_count;
static struct
{
	long deck;
	real_point3d local;
	long goal_cell;
	long route_deck;
	real_point3d board;
	long board_cell;
	long board_outside;
	long board_tick;
	unsigned short walk[H3_BOTS_DECK_CELLS];
	/* the walk round the hull, over the open ground about it, to where it boards */
	unsigned short around[H3_BOTS_DECK_CELLS];
	/* (the deck's version the walk was worked out at; the nearest to the goal
	it has come on that walk - the cell, the step it took from it, when -
	and the last tick it was led) */
	long route_version;
	unsigned short progress_walk;
	long progress_cell, progress_step, progress_tick, progress_seen_tick;
} h3_bots_deck_goals[H3_BOTS_TRACKS];
/* a parked vehicle a bot goes round is smaller than this (an Elephant is 5) */
#define H3_BOTS_PARKED_RADIUS 3.0f
static long h3_bots_steps_under;
static long h3_bots_deck_boards, h3_bots_deck_ticks, h3_bots_deck_learns;
/* ... and each bot's way off a deck it stands on whose goal is elsewhere:
the deck (NONE for none), the edge cell it leaves by, the cell beyond it it
steps off to, when chosen, and the walk to that edge; where it last moved
from and when, and the edges it was held at, not tried again while it stays
up there (a rail or a turret it walked into: one stood still on Sandtrap's
Elephant to the end of the game with the bomb, steered into a rail) */
#define H3_BOTS_DECK_HELD_EDGES 4
static struct
{
	long deck;
	long exit_cell;
	long outside_cell;
	long tick;
	unsigned short walk[H3_BOTS_DECK_CELLS];
	real_point3d still_at;
	long still_tick, last_tick;
	/* (the edge it first made for, and when: one it makes for six seconds
	without getting off is given up as held too) */
	long first_exit_cell, first_exit_tick;
	long held_edges[H3_BOTS_DECK_HELD_EDGES];
	long held_count;
} h3_bots_deck_leaves[H3_BOTS_TRACKS];
static long h3_bots_deck_left, h3_bots_deck_edges_held;
/* ... and each bot's way round a hull that stands between it and where it
goes on the ground (the level's paths go through a vehicle): the deck, the
open cell past the hull, the walk to it over the open cells */
static struct h3_bots_deck_round
{
	long deck;
	long exit_cell;
	long tick;
	unsigned short around[H3_BOTS_DECK_CELLS];
} h3_bots_deck_rounds[H3_BOTS_TRACKS];
static long h3_bots_deck_rounded;
/* the surfaces bots gave up below, how often (a map's) */
#define H3_BOTS_NO_WAY_SURFACES 32
#define H3_BOTS_NO_WAY_TIMES 3
static struct
{
	long surface_index;
	long times;
} h3_bots_no_ways[H3_BOTS_NO_WAY_SURFACES];
static long h3_bots_no_way_count, h3_bots_no_ways_closed;
/* CTF: each bot's hold on its way to the other team's flag this life, and
the counts (ticks held, ticks an escort went ahead of a carrier) */
static struct
{
	long life_tick;
	long held_ticks;
	long last_tick;
	/* (the hold off the flag while its defenders live, this life) */
	long cleared_ticks;
	long clear_tick;
} h3_bots_gathers[H3_BOTS_TRACKS];
static long h3_bots_gathers_held, h3_bots_escorts_ahead, h3_bots_clears_held;

/* a path's step under a parked vehicle (the level's paths go through the
places vehicles are parked at - Sandtrap's Mongooses), the bot beside the
vehicle: the step counts as reached, the bot goes on to the next one, round
it. A vehicle with a deck (an Elephant) has its own rules above */
boolean h3_bots_step_under_vehicle(real_point3d const *step, real_point3d const *position)
{
	struct object_iterator iterator;
	struct object_datum *vehicle;

	if (!h3_bots_active())
		return FALSE;
	object_iterator_new(&iterator, _object_mask_vehicle, 0);
	while ((vehicle = object_iterator_next(&iterator)) != NULL)
	{
		real radius = vehicle->object.bounding_sphere_radius;
		real sx = step->x - vehicle->object.position.x, sy = step->y - vehicle->object.position.y;
		real bx = position->x - vehicle->object.position.x, by = position->y - vehicle->object.position.y;

		if (vehicle->object.parent_object_index == NONE && radius < H3_BOTS_PARKED_RADIUS &&
			((struct unit_datum *)vehicle)->unit.driver_object_index == NONE && fabs(step->z - vehicle->object.position.z) < 1.5f &&
			sx * sx + sy * sy < radius * radius * 0.64f && bx * bx + by * by < (radius + 0.7f) * (radius + 0.7f))
		{
			h3_bots_steps_under++;
			return TRUE;
		}
	}
	return FALSE;
}

/* ---------- code */

boolean h3_bots_active(void)
{
	static int off = -1;

	if (off < 0)
	{
		char const *value = getenv("HALO_H3_BOTS");

		off = value && !atoi(value);
	}
	return !off && halo3_mode_active();
}

static void h3_bots_track_clear(struct h3_bots_track *track)
{
	long k;

	track->target_unit_index = NONE;
	track->tick = NONE;
	for (k = 0; k < H3_BOTS_SIGHTS; k++)
		track->sights[k].tick = NONE;
}

void h3_bots_new_map(void)
{
	long k;

	for (k = 0; k < H3_BOTS_TRACKS; k++)
	{
		h3_bots_track_clear(&h3_bots_tracks[k]);
		h3_bots_hills[k].surface_index = NONE;
		h3_bots_doors[k].tick = NONE;
		h3_bots_door_claims[k].bot_index = NONE;
		h3_bots_deck_goals[k].deck = NONE;
		h3_bots_deck_goals[k].goal_cell = NONE;
		h3_bots_deck_goals[k].route_deck = NONE;
		h3_bots_deck_goals[k].board_tick = NONE;
		h3_bots_deck_goals[k].progress_walk = H3_BOTS_DECK_FAR;
		h3_bots_deck_leaves[k].deck = NONE;
		h3_bots_deck_leaves[k].still_tick = NONE;
		h3_bots_deck_leaves[k].held_count = 0;
		h3_bots_deck_leaves[k].first_exit_cell = NONE;
		h3_bots_deck_rounds[k].deck = NONE;
		h3_bots_gathers[k].life_tick = NONE;
		h3_bots_gathers[k].held_ticks = 0;
		h3_bots_gathers[k].last_tick = NONE;
	}
	h3_bots_gathers_held = 0;
	h3_bots_clears_held = 0;
	h3_bots_deck_left = 0;
	h3_bots_deck_edges_held = 0;
	h3_bots_deck_rounded = 0;
	h3_bots_deck_learns = 0;
	h3_bots_steps_under = 0;
	h3_bots_escorts_ahead = 0;
	h3_bots_deck_count = 0;
	h3_bots_no_way_count = 0;
	h3_bots_no_ways_closed = 0;
	h3_bots_deck_boards = 0;
	h3_bots_deck_ticks = 0;
	h3_bots_footing_kept = 0;
	h3_bots_jumps_kept = 0;
	h3_bots_ways_out = 0;
	h3_bots_fire_held = 0;
	h3_bots_crouched = 0;
	h3_bots_risers = 0;
	h3_bots_reloads_held = 0;
	h3_bots_items_buried = 0;
	h3_bots_doors_opened = 0;
}

void h3_bots_report(long now)
{
	if (h3_bots_active())
		platform_log("mpbots: halo 3 at tick %ld: off-path moves turned or stood for want of ground %ld, jumps held %ld, "
			"ways out of a pocket %ld, seconds crouched under a low ceiling %ld, risers jumped %ld, path surfaces closed as no way up %ld, reloads held for want of rounds %ld, items left as under a floor %ld, ticks of fire held for a team-mate in the line %ld, seconds a bot went to a switch that "
			"opens a carrier's way home %ld, goals on a vehicle's deck boarded for %ld times, seconds walked on one %ld, seconds walked off one %ld, edges given up as held there %ld, ways on it learned as walled %ld, seconds walked round one's hull %ld, path steps under a parked vehicle passed %ld; CTF: seconds held for a team-mate on the way "
			"in %ld, seconds held off the flag fighting its defenders %ld, seconds an escort went ahead of a carrier %ld", now,
			h3_bots_footing_kept, h3_bots_jumps_kept, h3_bots_ways_out, h3_bots_crouched / TICKS_PER_SECOND, h3_bots_risers, h3_bots_no_ways_closed, h3_bots_reloads_held, h3_bots_items_buried, h3_bots_fire_held,
			h3_bots_doors_opened, h3_bots_deck_boards,
			h3_bots_deck_ticks / TICKS_PER_SECOND, h3_bots_deck_left / TICKS_PER_SECOND, h3_bots_deck_edges_held, h3_bots_deck_learns, h3_bots_deck_rounded / TICKS_PER_SECOND, h3_bots_steps_under, h3_bots_gathers_held / TICKS_PER_SECOND, h3_bots_clears_held / TICKS_PER_SECOND,
			h3_bots_escorts_ahead / TICKS_PER_SECOND);
}

boolean h3_bots_carrier_holds_fire(void)
{
	return h3_bots_active();
}

boolean h3_bots_carrier_goes_on(void)
{
	return h3_bots_active();
}

boolean h3_bots_carrier_rides(void)
{
	return h3_bots_active();
}

boolean h3_bots_beside_vehicles(void)
{
	return h3_bots_active();
}

boolean h3_bots_skill(short skill, struct h3_bots_skill *values)
{
	if (!h3_bots_active() || skill < 0 || skill >= (short)NUMBEROF(h3_bots_skills))
		return FALSE;
	*values = h3_bots_skills[skill];
	return TRUE;
}

boolean h3_bots_target_seen(long bot_index, long target_unit_index, long now, boolean in_sight, long delay_ticks,
	real_vector3d *offset, real_vector3d *motion)
{
	struct h3_bots_track *track;
	struct h3_bots_sight const *sight = NULL;
	struct object_datum *target;
	long k, age;

	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS || delay_ticks <= 0 || target_unit_index == NONE)
		return FALSE;
	target = object_try_and_get(target_unit_index);
	if (!target)
		return FALSE;
	track = &h3_bots_tracks[bot_index];
	/* (another target, or a fight taken up again after a while: nothing
	seen of it yet) */
	if (track->target_unit_index != target_unit_index || track->tick == NONE || now < track->tick ||
		now - track->tick > H3_BOTS_SIGHTS / 2)
	{
		h3_bots_track_clear(track);
		track->target_unit_index = target_unit_index;
	}
	track->tick = now;
	if (in_sight)
	{
		struct h3_bots_sight *seen = &track->sights[now % H3_BOTS_SIGHTS];

		seen->tick = now;
		seen->point = target->object.bounding_sphere_center;
		seen->velocity = target->object.translational_velocity;
	}
	if (delay_ticks > H3_BOTS_SIGHTS / 2)
		delay_ticks = H3_BOTS_SIGHTS / 2;
	/* the newest sight at least as old as the delay; none that old yet (a
	target just taken), the oldest there is */
	for (k = 0; k < H3_BOTS_SIGHTS; k++)
	{
		struct h3_bots_sight const *other = &track->sights[k];

		if (other->tick == NONE || other->tick > now || now - other->tick >= H3_BOTS_SIGHTS)
			continue;
		if (!sight)
			sight = other;
		else if (now - sight->tick >= delay_ticks ?
			(now - other->tick >= delay_ticks && other->tick > sight->tick) :
			other->tick < sight->tick)
		{
			sight = other;
		}
	}
	if (!sight)
		return FALSE;
	/* (gone on as it moved then, for as long as the delay: in sight that is
	where it is now unless it turned; out of sight, where the bot last
	thought it was going) */
	age = now - sight->tick;
	if (age > delay_ticks)
		age = delay_ticks;
	offset->i = sight->point.x + sight->velocity.i * (real)age - target->object.bounding_sphere_center.x;
	offset->j = sight->point.y + sight->velocity.j * (real)age - target->object.bounding_sphere_center.y;
	offset->k = sight->point.z + sight->velocity.k * (real)age - target->object.bounding_sphere_center.z;
	motion->i = sight->velocity.i - target->object.translational_velocity.i;
	motion->j = sight->velocity.j - target->object.translational_velocity.j;
	motion->k = sight->velocity.k - target->object.translational_velocity.k;
	return TRUE;
}

/* ground at a place: something to stand on within `depth` under `from`,
not too steep, not inside a kill volume */
static boolean h3_bots_ground_under(long unit_index, real_point3d const *from, real depth)
{
	/* (a vehicle's top is ground too: an Elephant's deck) */
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit) | FLAG(_collision_test_objects_vehicles_bit);
	real_vector3d down = { 0.0f, 0.0f, -depth };
	struct collision_result collision;
	real_point3d standing;

	if (!collision_test_vector(flags, from, &down, unit_index, &collision) || collision.plane.n.k < H3_BOTS_GROUND_NORMAL)
		return FALSE;
	standing = collision.point;
	standing.z += 0.3f;
	return !h3_kill_volumes_hold(&standing);
}

/* whether a bot walking `direction` from `position` has ground under it
`distance` on: a wall before that is ground enough (it walks no further) */
static boolean h3_bots_ground_ahead(long unit_index, real_point3d const *position, real direction, real distance)
{
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
	struct collision_result collision;
	real_point3d chest = *position, ahead;
	real_vector3d along = { (real)cos(direction) * distance, (real)sin(direction) * distance, 0.0f };

	chest.z += H3_BOTS_CHEST_HEIGHT;
	if (collision_test_vector(flags, &chest, &along, unit_index, &collision))
	{
		/* (a wall is ground enough - it walks no further - but for a low one,
		a railing a jump clears, with nothing to stand on past it: Guardian's
		middle over its pit, a bot pushing at the railing toward a goal below) */
		real_point3d high = *position, past;
		real_vector3d further = { along.i * 1.6f, along.j * 1.6f, 0.0f };

		high.z += H3_BOTS_JUMP_HEIGHT;
		if (collision_test_vector(flags, &high, &further, unit_index, &collision))
			return TRUE;
		past.x = high.x + further.i;
		past.y = high.y + further.j;
		past.z = high.z;
		return h3_bots_ground_under(unit_index, &past, H3_BOTS_JUMP_HEIGHT + H3_BOTS_FOOTING_DROP);
	}
	ahead.x = chest.x + along.i;
	ahead.y = chest.y + along.j;
	ahead.z = chest.z;
	return h3_bots_ground_under(unit_index, &ahead, H3_BOTS_CHEST_HEIGHT + H3_BOTS_FOOTING_DROP);
}

short h3_bots_footing(long unit_index, real_point3d const *position, real *direction)
{
	/* (the ways tried in turn: a little off the one wanted first, then
	across, then back) */
	static real const turns[] = { 0.25f, -0.25f, 0.5f, -0.5f, 0.75f, -0.75f, 1.0f };
	long turn;

	if (!h3_bots_active() || h3_bots_ground_ahead(unit_index, position, *direction, H3_BOTS_FOOTING_AHEAD))
		return 0;
	h3_bots_footing_kept++;
	for (turn = 0; turn < (long)NUMBEROF(turns); turn++)
	{
		real turned = *direction + turns[turn] * H3_BOTS_PI;

		if (h3_bots_ground_ahead(unit_index, position, turned, H3_BOTS_FOOTING_AHEAD))
		{
			*direction = turned;
			return 1;
		}
	}
	return 2;
}

boolean h3_bots_jump_lands(long unit_index, real_point3d const *position, real direction)
{
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
	long step;

	if (!h3_bots_active())
		return TRUE;
	/* (a jump clears a railing a walk stops at: the ground looked for at
	each step of its reach, from over the railing's height, until a wall
	too tall to clear ends the reach) */
	for (step = 1; step <= H3_BOTS_JUMP_STEPS; step++)
	{
		real distance = H3_BOTS_JUMP_REACH * (real)step / (real)H3_BOTS_JUMP_STEPS;
		real_vector3d along = { (real)cos(direction) * distance, (real)sin(direction) * distance, 0.0f };
		struct collision_result collision;
		real_point3d high = *position, over;

		high.z += H3_BOTS_JUMP_HEIGHT;
		if (collision_test_vector(flags, &high, &along, unit_index, &collision))
			return TRUE;
		over.x = high.x + along.i;
		over.y = high.y + along.j;
		over.z = high.z;
		if (!h3_bots_ground_under(unit_index, &over, H3_BOTS_JUMP_HEIGHT + H3_BOTS_FOOTING_DROP))
		{
			h3_bots_jumps_kept++;
			return FALSE;
		}
	}
	return TRUE;
}

boolean h3_bots_riser_ahead(long unit_index, real_point3d const *position, real direction)
{
	/* (straight ahead and a little to each side: a bot walking up beside a
	stair's edge meets its steep side straight ahead, the riser a step over) */
	static real const sides[] = { 0.0f, 0.35f, -0.35f };
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
	long k;

	if (!h3_bots_active())
		return FALSE;
	for (k = 0; k < (long)NUMBEROF(sides); k++)
	{
		real_point3d over = *position;
		real_vector3d down = { 0.0f, 0.0f, -(H3_BOTS_JUMP_HEIGHT + 0.6f) };
		struct collision_result collision;
		real rise;

		over.x += (real)cos(direction) * H3_BOTS_RISER_AHEAD - (real)sin(direction) * sides[k];
		over.y += (real)sin(direction) * H3_BOTS_RISER_AHEAD + (real)cos(direction) * sides[k];
		over.z += H3_BOTS_JUMP_HEIGHT + 0.2f;
		if (!collision_test_vector(flags, &over, &down, unit_index, &collision) || collision.plane.n.k < H3_BOTS_GROUND_NORMAL)
			continue;
		rise = collision.point.z - position->z;
		if (rise >= H3_BOTS_RISER_LOW && rise <= H3_BOTS_JUMP_HEIGHT)
		{
			h3_bots_risers++;
			return TRUE;
		}
	}
	return FALSE;
}

boolean h3_bots_reload_useful(long weapon_index)
{
	struct weapon_datum *weapon;
	struct weapon_definition *definition;

	if (!h3_bots_active() || !(weapon = weapon_try_and_get(weapon_index)))
		return TRUE;
	definition = weapon_definition_get(weapon->definition_index);
	/* (a battery has no magazine: as before) */
	if (definition->weapon.magazines.count <= 0)
		return TRUE;
	if (weapon->weapon.magazines[0].rounds_total > 0)
		return TRUE;
	h3_bots_reloads_held++;
	return FALSE;
}

boolean h3_bots_weapon_waits(long unit_index)
{
	struct biped_datum *biped;

	if (!h3_bots_active() || !(biped = biped_try_and_get(unit_index)) || !TEST_FLAG(biped->biped.flags, _biped_airborne_bit))
		return FALSE;
	return TRUE;
}

boolean h3_bots_weapon_busy(long unit_index)
{
	struct unit_datum *unit;
	struct weapon_datum *weapon;
	long weapon_index;

	if (!h3_bots_active() || !(unit = unit_try_and_get(unit_index)))
		return FALSE;
	if (unit->unit.desired_weapon_index != NONE && unit->unit.desired_weapon_index != unit->unit.current_weapon_index)
		return TRUE;
	weapon_index = unit->unit.current_weapon_index >= 0 && unit->unit.current_weapon_index < MAXIMUM_WEAPONS_PER_UNIT ?
		unit->unit.weapon_object_indices[unit->unit.current_weapon_index] : NONE;
	if (weapon_index == NONE || !(weapon = weapon_try_and_get(weapon_index)))
		return FALSE;
	return weapon->weapon.state == _weapon_state_primary_reload || weapon->weapon.state == _weapon_state_secondary_reload ||
		weapon->weapon.state == _weapon_state_ready || weapon->weapon.state == _weapon_state_put_away;
}

boolean h3_bots_item_buried(long item_index)
{
	struct object_datum *item;
	real_point3d at;
	real_vector3d up = { 0.0f, 0.0f, H3_BOTS_ITEM_ROOF };
	struct collision_result collision;

	if (!h3_bots_active() || !(item = object_try_and_get(item_index)) || item->object.parent_object_index != NONE)
		return FALSE;
	at = item->object.position;
	at.z += 0.05f;
	if (!collision_test_vector(H3_BOTS_SOLID_FLAGS | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_back_facing_surfaces_bit), &at, &up, NONE, &collision))
	{
		return FALSE;
	}
	h3_bots_items_buried++;
	return TRUE;
}

boolean h3_bots_low_ceiling(long unit_index, real_point3d const *position)
{
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_back_facing_surfaces_bit) |
		FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
		FLAG(_collision_test_objects_scenery_bit) | FLAG(_collision_test_objects_machines_bit);
	real_point3d feet = *position;
	real_vector3d up = { 0.0f, 0.0f, H3_BOTS_HEADROOM };
	struct collision_result collision;

	if (!h3_bots_active())
		return FALSE;
	feet.z += 0.1f;
	if (!collision_test_vector(flags, &feet, &up, unit_index, &collision))
		return FALSE;
	h3_bots_crouched++;
	return TRUE;
}

boolean h3_bots_off_navigation(long surface_index)
{
	return h3_bots_active() && surface_index != NONE && ai_nav_map_ready() && ai_nav_region(surface_index) == NONE;
}

boolean h3_bots_way_out(real_point3d const *position, long goal_surface_index, long now,
	long (*surface_below)(real_point3d const *point, real_point3d *ground), real_point3d *out, long *out_surface_index)
{
	/* (the rings looked at, nearest first, and how many places on each; a
	biped steps or jumps up 1.2 at most and drops 5.4 unharmed: ai_nav.c) */
	static real const radii[] = { 0.8f, 1.4f, 2.0f, 2.8f, 3.6f };
	long const places = 16;
	long own, ring, k;
	boolean under_floor;

	if (!h3_bots_active() || !surface_below || goal_surface_index == NONE)
		return FALSE;
	own = ai_nav_region(surface_below(position, NULL));
	/* (under a floor - a stair's flight or landing, met by a ray down from
	over the bot that the ray up from its head can miss: no way out upward) */
	{
		real_point3d over = *position;
		real_vector3d down = { 0.0f, 0.0f, -(H3_BOTS_UNDER_FLOOR_CHECK - 0.3f) };
		struct collision_result collision;

		over.z += H3_BOTS_UNDER_FLOOR_CHECK;
		under_floor = collision_test_vector(H3_BOTS_SOLID_FLAGS | FLAG(_collision_test_front_facing_surfaces_bit),
			&over, &down, NONE, &collision);
	}
	for (ring = 0; ring < (long)NUMBEROF(radii); ring++)
	{
		for (k = 0; k < places; k++)
		{
			real angle = (real)k * 2.0f * H3_BOTS_PI / (real)places;
			real_point3d at = *position, ground, standing;
			long surface_index, region;

			at.x += (real)cos(angle) * radii[ring];
			at.y += (real)sin(angle) * radii[ring];
			at.z += 1.2f;
			surface_index = surface_below(&at, &ground);
			if (surface_index == NONE || ground.z > position->z + 1.15f || ground.z < position->z - 4.0f ||
				(under_floor && ground.z > position->z + 0.3f))
			{
				continue;
			}
			region = ai_nav_region(surface_index);
			if (region == NONE || region == own || !ai_nav_reachable(surface_index, goal_surface_index, now))
				continue;
			standing = ground;
			standing.z += 0.3f;
			if (h3_kill_volumes_hold(&standing))
				continue;
			/* (in a straight line from where it stands: not a floor over its head,
			the stair above a bot under its landing) */
			{
				real_point3d chest = *position;
				real_vector3d to;
				struct collision_result collision;

				chest.z += 0.5f;
				to.i = ground.x - chest.x;
				to.j = ground.y - chest.y;
				to.k = ground.z + 0.5f - chest.z;
				if (collision_test_vector(H3_BOTS_SOLID_FLAGS | FLAG(_collision_test_front_facing_surfaces_bit) |
					FLAG(_collision_test_back_facing_surfaces_bit), &chest, &to, NONE, &collision))
				{
					/* (or over a lip, as a jump goes: from a jump's height, with room
					over the bot to jump - not from inside the stair over its head) */
					real_point3d feet = *position;
					real_vector3d rise = { 0.0f, 0.0f, H3_BOTS_JUMP_HEIGHT + 0.3f };

					feet.z += 0.1f;
					if (collision_test_vector(H3_BOTS_SOLID_FLAGS | FLAG(_collision_test_front_facing_surfaces_bit) |
						FLAG(_collision_test_back_facing_surfaces_bit), &feet, &rise, NONE, &collision))
					{
						continue;
					}
					chest.z = position->z + H3_BOTS_JUMP_HEIGHT + 0.3f;
					to.k = ground.z + 0.5f - chest.z;
					if (collision_test_vector(H3_BOTS_SOLID_FLAGS | FLAG(_collision_test_front_facing_surfaces_bit) |
						FLAG(_collision_test_back_facing_surfaces_bit), &chest, &to, NONE, &collision))
					{
						continue;
					}
				}
			}
			*out = ground;
			*out_surface_index = surface_index;
			h3_bots_ways_out++;
			return TRUE;
		}
	}
	return FALSE;
}

boolean h3_bots_hill_goal(long bot_index, long player_index,
	long (*surface_below)(real_point3d const *point, real_point3d *ground), real_point3d *point, long *surface_index)
{
	real_point3d goals[4];

	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS || !surface_below ||
		game_engine_get_variant()->game_engine_index != game_engine_king || territories_active())
	{
		return FALSE;
	}
	if (game_engine_port_player_goals(player_index, goals, NUMBEROF(goals)) > 0)
	{
		/* (off the hill: where it is, kept; the ground under it looked for
		again when the nav point has moved) */
		if (h3_bots_hills[bot_index].surface_index == NONE ||
			fabs(h3_bots_hills[bot_index].nav_point.x - goals[0].x) + fabs(h3_bots_hills[bot_index].nav_point.y - goals[0].y) +
			fabs(h3_bots_hills[bot_index].nav_point.z - goals[0].z) > 0.05f)
		{
			h3_bots_hills[bot_index].nav_point = goals[0];
			h3_bots_hills[bot_index].surface_index = surface_below(&goals[0], &h3_bots_hills[bot_index].ground);
		}
		return FALSE;
	}
	if (h3_bots_hills[bot_index].surface_index == NONE)
		return FALSE;
	*point = h3_bots_hills[bot_index].ground;
	*surface_index = h3_bots_hills[bot_index].surface_index;
	return TRUE;
}

unsigned long h3_bots_sight_flags(unsigned long flags)
{
	if (!h3_bots_active())
		return flags;
	return flags & ~FLAG(_collision_test_ignore_two_sided_surfaces_bit);
}

boolean h3_bots_ally_in_line(long player_index, real_point3d const *eye, real_point3d const *aim, real distance)
{
	/* (a body's half width and a little: a round passing nearer than this
	strikes it) */
	real const near = 0.45f;
	struct player_datum *shooter;
	struct data_iterator iterator;
	struct player_datum *player;
	real_vector3d line;

	if (!h3_bots_active() || !game_engine_has_teams() || distance < 0.5f)
		return FALSE;
	shooter = player_try_and_get(player_index);
	if (!shooter)
		return FALSE;
	line.i = (aim->x - eye->x) / distance;
	line.j = (aim->y - eye->y) / distance;
	line.k = (aim->z - eye->z) / distance;
	data_iterator_new(&iterator, player_data);
	while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *object;
		real_vector3d to;
		real along, dx, dy, dz;

		if (iterator.datum_index == player_index || player->team_index != shooter->team_index || player->unit_index == NONE)
			continue;
		object = object_try_and_get(player->unit_index);
		if (!object)
			continue;
		to.i = object->object.bounding_sphere_center.x - eye->x;
		to.j = object->object.bounding_sphere_center.y - eye->y;
		to.k = object->object.bounding_sphere_center.z - eye->z;
		along = to.i * line.i + to.j * line.j + to.k * line.k;
		if (along < 0.2f || along > distance - 0.3f)
			continue;
		dx = to.i - line.i * along;
		dy = to.j - line.j * along;
		dz = to.k - line.k * along;
		if (dx * dx + dy * dy + dz * dz < near * near)
		{
			h3_bots_fire_held++;
			return TRUE;
		}
	}
	return FALSE;
}

boolean h3_bots_door_for_carrier(long bot_index, short team_index, long surface_index, long carrier_surface_index,
	long stand_surface_index, long now, real_point3d *press, long *press_surface_index)
{
	boolean found;

	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS || surface_index == NONE ||
		carrier_surface_index == NONE || stand_surface_index == NONE)
	{
		return FALSE;
	}
	/* (one bot of a team at a time: the others go along with the carrier) */
	if (team_index >= 0 && team_index < H3_BOTS_TEAMS && h3_bots_door_claims[team_index].bot_index != NONE &&
		h3_bots_door_claims[team_index].bot_index != bot_index && now >= h3_bots_door_claims[team_index].tick &&
		now - h3_bots_door_claims[team_index].tick < TICKS_PER_SECOND * 2)
	{
		return FALSE;
	}
	/* (once a second: the searches over the floors are not cheap) */
	if (h3_bots_doors[bot_index].tick != NONE && now >= h3_bots_doors[bot_index].tick &&
		now - h3_bots_doors[bot_index].tick < TICKS_PER_SECOND)
	{
		found = h3_bots_doors[bot_index].found;
	}
	else
		found = h3_bots_door_look(bot_index, surface_index, carrier_surface_index, stand_surface_index, now);
	if (found)
	{
		*press = h3_bots_doors[bot_index].press;
		*press_surface_index = h3_bots_doors[bot_index].surface_index;
		if (team_index >= 0 && team_index < H3_BOTS_TEAMS)
		{
			h3_bots_door_claims[team_index].bot_index = bot_index;
			h3_bots_door_claims[team_index].tick = now;
		}
	}
	return found;
}

/* (h3_bots_door_for_carrier's look, a second's) */
static boolean h3_bots_door_look(long bot_index, long surface_index, long carrier_surface_index, long stand_surface_index,
	long now)
{
	long index, door;
	float at[3];
	real best_walk = 0.0f;

	h3_bots_doors[bot_index].tick = now;
	h3_bots_doors[bot_index].found = FALSE;
	/* (the carrier has a way home as the doors stand) */
	if (ai_nav_guide_walk(carrier_surface_index, stand_surface_index, now) >= 0.0f)
		return FALSE;
	for (index = 0; h3_campaign_bot_switch(index, at, &door); index++)
	{
		real_point3d place, ground;
		long surface;
		real walk;

		if (!ai_nav_door_opens_way(door, carrier_surface_index, stand_surface_index, now))
			continue;
		place.x = at[0];
		place.y = at[1];
		place.z = at[2] + 0.5f;
		surface = ai_nav_added_surface(&place, 1.5f, &ground);
		walk = surface != NONE ? ai_nav_guide_walk(surface_index, surface, now) : -1.0f;
		if (walk >= 0.0f && (!h3_bots_doors[bot_index].found || walk < best_walk))
		{
			h3_bots_doors[bot_index].found = TRUE;
			h3_bots_doors[bot_index].press = ground;
			h3_bots_doors[bot_index].surface_index = surface;
			best_walk = walk;
		}
	}
	if (h3_bots_doors[bot_index].found)
		h3_bots_doors_opened++;
	return h3_bots_doors[bot_index].found;
}


/* ---------- decks */

static void h3_bots_deck_to_world(real_matrix4x3 const *frame, real x, real y, real z, real_point3d *world)
{
	world->x = frame->position.x + frame->forward.i * x + frame->left.i * y + frame->up.i * z;
	world->y = frame->position.y + frame->forward.j * x + frame->left.j * y + frame->up.j * z;
	world->z = frame->position.z + frame->forward.k * x + frame->left.k * y + frame->up.k * z;
}

static void h3_bots_deck_to_local(real_matrix4x3 const *frame, real_point3d const *world, real_point3d *local)
{
	real_vector3d offset;

	offset.i = world->x - frame->position.x;
	offset.j = world->y - frame->position.y;
	offset.k = world->z - frame->position.z;
	local->x = dot_product3d(&offset, &frame->forward);
	local->y = dot_product3d(&offset, &frame->left);
	local->z = dot_product3d(&offset, &frame->up);
}

/* the cell a local point is in (NONE: off the map) */
static long h3_bots_deck_cell(real x, real y)
{
	long ix = (long)floor(x / H3_BOTS_DECK_CELL + 0.5f) + H3_BOTS_DECK_HALF_X;
	long iy = (long)floor(y / H3_BOTS_DECK_CELL + 0.5f) + H3_BOTS_DECK_HALF_Y;

	if (ix < 0 || ix >= H3_BOTS_DECK_NX || iy < 0 || iy >= H3_BOTS_DECK_NY)
		return NONE;
	return ix * H3_BOTS_DECK_NY + iy;
}

static real h3_bots_deck_cell_x(long cell)
{
	return (real)(cell / H3_BOTS_DECK_NY - H3_BOTS_DECK_HALF_X) * H3_BOTS_DECK_CELL;
}

static real h3_bots_deck_cell_y(long cell)
{
	return (real)(cell % H3_BOTS_DECK_NY - H3_BOTS_DECK_HALF_Y) * H3_BOTS_DECK_CELL;
}

/* a cell's top (quarter units), or NONE / WALL */
static long h3_bots_deck_raw(struct h3_bots_deck const *deck, long cell)
{
	return deck->height[cell / H3_BOTS_DECK_NY][cell % H3_BOTS_DECK_NY];
}

static boolean h3_bots_deck_walkable(struct h3_bots_deck const *deck, long cell)
{
	return h3_bots_deck_raw(deck, cell) > H3_BOTS_DECK_WALL;
}

static real h3_bots_deck_top(struct h3_bots_deck const *deck, long cell)
{
	return (real)h3_bots_deck_raw(deck, cell) * 0.25f;
}

/* two cells within a unit of each other */
static boolean h3_bots_deck_cells_near(long a, long b)
{
	return fabs(h3_bots_deck_cell_x(a) - h3_bots_deck_cell_x(b)) + fabs(h3_bots_deck_cell_y(a) - h3_bots_deck_cell_y(b)) < 1.0f;
}

/* the cell `step` (0..7: the four sides, then the four corners) beside a
cell, NONE off the map */
static long h3_bots_deck_beside(long cell, long step)
{
	static signed char const dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
	static signed char const dy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
	long ix = cell / H3_BOTS_DECK_NY + dx[step], iy = cell % H3_BOTS_DECK_NY + dy[step];

	if (ix < 0 || ix >= H3_BOTS_DECK_NX || iy < 0 || iy >= H3_BOTS_DECK_NY)
		return NONE;
	return ix * H3_BOTS_DECK_NY + iy;
}

/* the walk's cost from a cell to the one `step` beside it, H3_BOTS_DECK_FAR
where a biped does not go that way (higher than a jump, a drop too deep, a
corner cut past a wall) */
static long h3_bots_deck_cost(struct h3_bots_deck const *deck, long from, long step)
{
	long to = h3_bots_deck_beside(from, step);
	real rise;

	if (to == NONE || !h3_bots_deck_walkable(deck, from) || !h3_bots_deck_walkable(deck, to) ||
		TEST_FLAG(deck->blocked[from] | deck->held[from], step))
	{
		return H3_BOTS_DECK_FAR;
	}
	if (step >= 4)
	{
		/* (a corner: both sides beside it walkable, no wall across the way to either) */
		long step_x = step < 6 ? 0 : 1, step_y = (step & 1) ? 3 : 2;
		long side_x = h3_bots_deck_beside(from, step_x), side_y = h3_bots_deck_beside(from, step_y);

		if (side_x == NONE || side_y == NONE || !h3_bots_deck_walkable(deck, side_x) || !h3_bots_deck_walkable(deck, side_y) ||
			TEST_FLAG(deck->blocked[from] | deck->held[from], step_x) || TEST_FLAG(deck->blocked[from] | deck->held[from], step_y))
		{
			return H3_BOTS_DECK_FAR;
		}
	}
	rise = h3_bots_deck_top(deck, to) - h3_bots_deck_top(deck, from);
	if (rise > H3_BOTS_DECK_JUMP || rise < -H3_BOTS_DECK_DROP)
		return H3_BOTS_DECK_FAR;
	/* (a jump costs as the walk round by a ramp does: the higher the more, a
	jump as high as a biped's is missed more often than made) */
	return (step >= 4 ? 14 : 10) + (rise > H3_BOTS_DECK_STEP ? 80 + (long)((rise - H3_BOTS_DECK_STEP) * 400.0f) : 0);
}

/* a way a bot made no way along, held a while: the step from the cell, and
from the cells either side of it (a rail, a parked vehicle is wider than a cell) */
static void h3_bots_deck_learn_one(struct h3_bots_deck *deck, long cell, long step, long now);

/* (every deck of the same vehicle learns it: an Elephant's rail is on the
other team's too, where a carrier has no time to find it) */
static void h3_bots_deck_learn(struct h3_bots_deck *deck, long cell, long step, long now)
{
	long k;

	for (k = 0; k < h3_bots_deck_count; k++)
	{
		if (h3_bots_decks[k].definition_index == deck->definition_index)
			h3_bots_deck_learn_one(&h3_bots_decks[k], cell, step, now);
	}
	h3_bots_deck_learns++;
}

static void h3_bots_deck_learn_one(struct h3_bots_deck *deck, long cell, long step, long now)
{
	long cells[3], count = 0, k;

	cells[count++] = cell;
	if (step < 4)
	{
		long side;

		if ((side = h3_bots_deck_beside(cell, step < 2 ? 2 : 0)) != NONE && h3_bots_deck_walkable(deck, side))
			cells[count++] = side;
		if ((side = h3_bots_deck_beside(cell, step < 2 ? 3 : 1)) != NONE && h3_bots_deck_walkable(deck, side))
			cells[count++] = side;
	}
	for (k = 0; k < count && deck->learned_count < H3_BOTS_DECK_LEARNED; k++)
	{
		deck->learned[deck->learned_count].cell = cells[k];
		deck->learned[deck->learned_count].steps = (unsigned char)FLAG(step);
		deck->learned[deck->learned_count].tick = now;
		deck->learned_count++;
		deck->held[cells[k]] |= (unsigned char)FLAG(step);
	}
	deck->version++;
}

/* (once a second: the ways held long enough let go, to be tried again) */
static void h3_bots_deck_expire(struct h3_bots_deck *deck, long now)
{
	long k, kept = 0;

	if (now >= deck->expire_tick && now - deck->expire_tick < TICKS_PER_SECOND)
		return;
	deck->expire_tick = now;
	for (k = 0; k < deck->learned_count; k++)
	{
		if (now >= deck->learned[k].tick && now - deck->learned[k].tick < H3_BOTS_DECK_LEARN_KEEP)
			deck->learned[kept++] = deck->learned[k];
	}
	if (kept == deck->learned_count)
		return;
	deck->learned_count = kept;
	memset(deck->held, 0, sizeof(deck->held));
	for (k = 0; k < kept; k++)
		deck->held[deck->learned[k].cell] |= deck->learned[k].steps;
	deck->version++;
}

/* the vehicle's deck, its height map made the first time it is asked for
(NULL: not a vehicle that big, or no room for another) */
static struct h3_bots_deck *h3_bots_deck_of(long vehicle_index)
{
	struct h3_bots_deck *deck;
	struct object_datum *vehicle = object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle);
	real_matrix4x3 frame;
	long k, cell;
	static signed char lower[H3_BOTS_DECK_CELLS];
	static unsigned char thin[H3_BOTS_DECK_CELLS];

	if (!vehicle || vehicle->object.bounding_sphere_radius < H3_BOTS_DECK_RADIUS)
		return NULL;
	for (k = 0; k < h3_bots_deck_count; k++)
	{
		if (h3_bots_decks[k].vehicle_index == vehicle_index && h3_bots_decks[k].definition_index == vehicle->definition_index)
			return &h3_bots_decks[k];
	}
	if (h3_bots_deck_count >= H3_BOTS_DECKS)
		return NULL;
	deck = &h3_bots_decks[h3_bots_deck_count++];
	deck->vehicle_index = vehicle_index;
	deck->definition_index = vehicle->definition_index;
	deck->walkable = 0;
	memset(deck->held, 0, sizeof(deck->held));
	deck->learned_count = 0;
	deck->expire_tick = 0;
	deck->version = 0;
	object_get_world_matrix(vehicle_index, &frame);
	for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
	{
		real_point3d from, local;
		real_vector3d down;
		struct collision_result collision;
		struct object_datum *hit;
		long h, tries;
		boolean found;

		lower[cell] = H3_BOTS_DECK_NONE;
		deck->height[cell / H3_BOTS_DECK_NY][cell % H3_BOTS_DECK_NY] = H3_BOTS_DECK_NONE;
		h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(cell), h3_bots_deck_cell_y(cell), H3_BOTS_DECK_TOP, &from);
		down.i = -frame.up.i * (H3_BOTS_DECK_TOP + 1.0f);
		down.j = -frame.up.j * (H3_BOTS_DECK_TOP + 1.0f);
		down.k = -frame.up.k * (H3_BOTS_DECK_TOP + 1.0f);
		/* (the vehicle, or what it carries: its turret. Another thing in the
		ray's way - a Mongoose parked on an Elephant's tail - is looked through:
		the ray goes on from under where it met it) */
		for (tries = 0, found = FALSE; tries < 8 && !found; tries++)
		{
			if (!collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
				FLAG(_collision_test_objects_vehicles_bit), &from, &down, NONE, &collision) ||
				collision.type != _collision_result_object || collision.object_index == NONE)
			{
				break;
			}
			hit = object_get(collision.object_index);
			h3_bots_deck_to_local(&frame, &collision.point, &local);
			if (collision.object_index == vehicle_index || hit->object.parent_object_index == vehicle_index)
				found = TRUE;
			else
			{
				h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(cell), h3_bots_deck_cell_y(cell), local.z - 0.05f, &from);
				down.i = -frame.up.i * (local.z + 1.0f);
				down.j = -frame.up.j * (local.z + 1.0f);
				down.k = -frame.up.k * (local.z + 1.0f);
				if (local.z <= -1.0f)
					break;
			}
		}
		if (!found)
			continue;
		/* (the floor under what the ray met, a biped's room between them: under an arch, a beam) */
		{
			real_point3d under;
			real_vector3d further;
			struct collision_result below;
			real_point3d below_local;

			h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(cell), h3_bots_deck_cell_y(cell), local.z - 0.1f, &under);
			further.i = -frame.up.i * (local.z + 1.0f);
			further.j = -frame.up.j * (local.z + 1.0f);
			further.k = -frame.up.k * (local.z + 1.0f);
			if (local.z > 0.0f && collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
				FLAG(_collision_test_objects_vehicles_bit), &under, &further, NONE, &below) &&
				below.type == _collision_result_object && below.object_index != NONE &&
				(below.object_index == vehicle_index || object_get(below.object_index)->object.parent_object_index == vehicle_index) &&
				dot_product3d(&below.plane.n, &frame.up) >= H3_BOTS_GROUND_NORMAL)
			{
				h3_bots_deck_to_local(&frame, &below.point, &below_local);
				if (local.z - below_local.z >= H3_BOTS_DECK_HEADROOM)
				{
					h = (long)floor(below_local.z / 0.25f + 0.5f);
					lower[cell] = (signed char)PIN(h, H3_BOTS_DECK_LOWEST, 120);
				}
			}
		}
		if (dot_product3d(&collision.plane.n, &frame.up) < H3_BOTS_GROUND_NORMAL)
		{
			deck->height[cell / H3_BOTS_DECK_NY][cell % H3_BOTS_DECK_NY] = H3_BOTS_DECK_WALL;
			continue;
		}
		h = (long)floor(local.z / 0.25f + 0.5f);
		deck->height[cell / H3_BOTS_DECK_NY][cell % H3_BOTS_DECK_NY] = (signed char)PIN(h, H3_BOTS_DECK_LOWEST, 120);
	}
	/* (a thin thing overhead - an arch over a ramp, a beam: few cells about
	it as high - is walked under: the cell's top is the floor below it. A
	roof - many cells as high - keeps its top: the goals lie on the decks) */
	for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
	{
		long raw = h3_bots_deck_raw(deck, cell), step, alike = 0;

		thin[cell] = 0;
		if (lower[cell] == H3_BOTS_DECK_NONE || raw == H3_BOTS_DECK_WALL)
			continue;
		for (step = 0; step < 8; step++)
		{
			long beside = h3_bots_deck_beside(cell, step), other;

			if (beside == NONE)
				continue;
			other = h3_bots_deck_raw(deck, beside);
			if (other > H3_BOTS_DECK_WALL && other >= raw - 2 && other <= raw + 2)
				alike++;
		}
		thin[cell] = alike <= H3_BOTS_DECK_THIN;
	}
	for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
	{
		if (thin[cell])
			deck->height[cell / H3_BOTS_DECK_NY][cell % H3_BOTS_DECK_NY] = lower[cell];
		if (h3_bots_deck_walkable(deck, cell))
			deck->walkable++;
	}
	/* (the open ground about it: from the map's edge, over the cells nothing
	of the vehicle is over) */
	{
		static long queue[H3_BOTS_DECK_CELLS];
		long head = 0, tail = 0;

		for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
		{
			long ix = cell / H3_BOTS_DECK_NY, iy = cell % H3_BOTS_DECK_NY;

			deck->outside[cell] = 0;
			if ((ix == 0 || iy == 0 || ix == H3_BOTS_DECK_NX - 1 || iy == H3_BOTS_DECK_NY - 1) &&
				h3_bots_deck_raw(deck, cell) == H3_BOTS_DECK_NONE)
			{
				deck->outside[cell] = 1;
				queue[tail++] = cell;
			}
		}
		while (head < tail)
		{
			long here = queue[head++], step;

			for (step = 0; step < 4; step++)
			{
				long beside = h3_bots_deck_beside(here, step);

				if (beside != NONE && !deck->outside[beside] && h3_bots_deck_raw(deck, beside) == H3_BOTS_DECK_NONE)
				{
					deck->outside[beside] = 1;
					queue[tail++] = beside;
				}
			}
		}
	}
	/* (the open cells against the hull, two cells out: 2) */
	for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
	{
		long ix = cell / H3_BOTS_DECK_NY, iy = cell % H3_BOTS_DECK_NY, dx, dy;

		if (!deck->outside[cell])
			continue;
		for (dx = -2; dx <= 2 && deck->outside[cell] == 1; dx++)
		{
			for (dy = -2; dy <= 2; dy++)
			{
				if (ix + dx >= 0 && ix + dx < H3_BOTS_DECK_NX && iy + dy >= 0 && iy + dy < H3_BOTS_DECK_NY &&
					!deck->outside[(ix + dx) * H3_BOTS_DECK_NY + iy + dy])
				{
					deck->outside[cell] = 2;
					break;
				}
			}
		}
	}
	/* (the walls between a cell and the next: a ray across from one to the
	other over the higher of the two, as high as a railing) */
	{
		long blocked = 0, roofed = 0;

		for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
		{
			long step;

			deck->blocked[cell] = 0;
			if (!h3_bots_deck_walkable(deck, cell))
				continue;
			for (step = 0; step < 8; step++)
			{
				long beside = h3_bots_deck_beside(cell, step);
				real_point3d from, to;
				real_vector3d across;
				struct collision_result collision;
				real high;
				long ray;
				boolean walled;

				if (beside == NONE || (!h3_bots_deck_walkable(deck, beside) && !deck->outside[beside]))
					continue;
				high = h3_bots_deck_top(deck, cell);
				if (h3_bots_deck_walkable(deck, beside) && h3_bots_deck_top(deck, beside) > high)
					high = h3_bots_deck_top(deck, beside);
				/* (level at a railing's height, and aslant up and down between
				that and a low one: a rail of bars, which a level ray goes between) */
				for (ray = 0, walled = FALSE; ray < 3 && !walled; ray++)
				{
					h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(cell), h3_bots_deck_cell_y(cell),
						high + (ray == 1 ? H3_BOTS_DECK_RAIL_LOW : H3_BOTS_DECK_RAIL), &from);
					h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(beside), h3_bots_deck_cell_y(beside),
						high + (ray == 2 ? H3_BOTS_DECK_RAIL_LOW : H3_BOTS_DECK_RAIL), &to);
					across.i = to.x - from.x;
					across.j = to.y - from.y;
					across.k = to.z - from.z;
					walled = collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_back_facing_surfaces_bit) |
						FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_vehicles_bit), &from, &across, NONE, &collision) &&
						collision.type == _collision_result_object && collision.object_index != NONE &&
						(collision.object_index == vehicle_index || object_get(collision.object_index)->object.parent_object_index == vehicle_index);
				}
				if (walled)
				{
					deck->blocked[cell] |= (unsigned char)FLAG(step);
					blocked++;
					continue;
				}
				/* (a step up to a top with nothing under its edge - a roof over a
				way in, as the deck over an Elephant's bay: no ledge to jump onto,
				the bot walks in under it. A ledge has a face: a ray from the lower
				cell, under the higher top, to the higher cell's far side meets it) */
				if (h3_bots_deck_walkable(deck, beside) && h3_bots_deck_top(deck, beside) - h3_bots_deck_top(deck, cell) > H3_BOTS_DECK_STEP)
				{
					real low = h3_bots_deck_top(deck, cell) + H3_BOTS_DECK_FACE;

					h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(cell), h3_bots_deck_cell_y(cell), low, &from);
					h3_bots_deck_to_world(&frame, 1.5f * h3_bots_deck_cell_x(beside) - 0.5f * h3_bots_deck_cell_x(cell),
						1.5f * h3_bots_deck_cell_y(beside) - 0.5f * h3_bots_deck_cell_y(cell), low, &to);
					across.i = to.x - from.x;
					across.j = to.y - from.y;
					across.k = to.z - from.z;
					if (!collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_back_facing_surfaces_bit) |
						FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_vehicles_bit), &from, &across, NONE, &collision) ||
						collision.type != _collision_result_object || collision.object_index == NONE ||
						(collision.object_index != vehicle_index && object_get(collision.object_index)->object.parent_object_index != vehicle_index))
					{
						deck->blocked[cell] |= (unsigned char)FLAG(step);
						roofed++;
					}
				}
			}
		}
		platform_log("mpbots: halo 3 deck of %s: %ld of %ld cells a biped stands on, %ld ways between them walled, %ld steps up under a roof",
			tag_get_name(vehicle->definition_index), deck->walkable, (long)H3_BOTS_DECK_CELLS, blocked, roofed);
	}
	return deck;
}

/* the walk from every cell of the deck to the goal's (Dijkstra's, over the
moves into the goal's cell) */
static void h3_bots_deck_route(struct h3_bots_deck const *deck, long goal_cell, unsigned short *walk)
{
	static long heap[H3_BOTS_DECK_CELLS * 4];
	static signed char const back[8] = { 1, 0, 3, 2, 7, 6, 5, 4 };
	long count = 0, k;

	for (k = 0; k < H3_BOTS_DECK_CELLS; k++)
		walk[k] = H3_BOTS_DECK_FAR;
	walk[goal_cell] = 0;
	heap[count++] = goal_cell;
	while (count > 0)
	{
		long best = 0, cell, step;

		/* (the nearest left: few cells are walkable, a scan is cheap) */
		for (k = 1; k < count; k++)
		{
			if (walk[heap[k]] < walk[heap[best]])
				best = k;
		}
		cell = heap[best];
		heap[best] = heap[--count];
		for (step = 0; step < 8; step++)
		{
			long from = h3_bots_deck_beside(cell, step), cost;

			if (from == NONE)
				continue;
			/* (the move from `from` into `cell`: the step back the other way) */
			cost = h3_bots_deck_cost(deck, from, back[step]);
			if (cost >= H3_BOTS_DECK_FAR || (long)walk[cell] + cost >= (long)walk[from])
				continue;
			walk[from] = (unsigned short)(walk[cell] + cost);
			if (count < (long)NUMBEROF(heap))
				heap[count++] = from;
		}
	}
}

/* the walk over the open ground about the hull to a cell of it (Dijkstra's
over the open cells; the ground's ups and downs are the level's, walked as
they come). A cell against the hull costs more: under a deck's overhang its
lower hull - an Elephant's tracks - stands out past the top, and a bot
walking along it there was held fast */
static void h3_bots_deck_around(struct h3_bots_deck const *deck, long goal_cell, unsigned short *around)
{
	static long heap[H3_BOTS_DECK_CELLS * 4];
	long count = 0, k;

	for (k = 0; k < H3_BOTS_DECK_CELLS; k++)
		around[k] = H3_BOTS_DECK_FAR;
	if (goal_cell == NONE || !deck->outside[goal_cell])
		return;
	around[goal_cell] = 0;
	heap[count++] = goal_cell;
	while (count > 0)
	{
		long best = 0, here, step;

		for (k = 1; k < count; k++)
		{
			if (around[heap[k]] < around[heap[best]])
				best = k;
		}
		here = heap[best];
		heap[best] = heap[--count];
		for (step = 0; step < 8; step++)
		{
			long beside = h3_bots_deck_beside(here, step), cost;

			if (beside == NONE || !deck->outside[beside])
				continue;
			/* (no corner cut past the hull) */
			if (step >= 4)
			{
				long side_x = h3_bots_deck_beside(here, step < 6 ? 0 : 1), side_y = h3_bots_deck_beside(here, (step & 1) ? 3 : 2);

				if (side_x == NONE || side_y == NONE || !deck->outside[side_x] || !deck->outside[side_y])
					continue;
			}
			cost = (step >= 4 ? 14 : 10) + (deck->outside[beside] == 2 ? H3_BOTS_DECK_HULL_COST : 0);
			if ((long)around[here] + cost >= (long)around[beside])
				continue;
			around[beside] = (unsigned short)(around[here] + cost);
			if (count < (long)NUMBEROF(heap))
				heap[count++] = beside;
		}
	}
}

boolean h3_bots_vehicle_is_deck(long vehicle_index)
{
	struct object_datum *vehicle;

	if (!h3_bots_active() || !(vehicle = object_try_and_get_and_verify_type(vehicle_index, _object_mask_vehicle)))
		return FALSE;
	return vehicle->object.bounding_sphere_radius >= H3_BOTS_DECK_RADIUS;
}

/* the big vehicle a point lies on (its deck over it, a little under it), NONE for none */
static long h3_bots_vehicle_under(real_point3d const *point)
{
	real_point3d from = *point;
	real_vector3d down = { 0.0f, 0.0f, -2.0f };
	struct collision_result collision;
	struct object_datum *object;

	from.z += 0.6f;
	if (!collision_test_vector(FLAG(_collision_test_front_facing_surfaces_bit) | FLAG(_collision_test_objects_bit) |
		FLAG(_collision_test_objects_vehicles_bit), &from, &down, NONE, &collision) ||
		collision.type != _collision_result_object || collision.object_index == NONE)
	{
		return NONE;
	}
	object = object_get(collision.object_index);
	if (object->object.parent_object_index != NONE)
		return object->object.parent_object_index;
	return collision.object_index;
}

boolean h3_bots_on_deck(real_point3d const *position)
{
	long vehicle_index;
	struct h3_bots_deck *deck;

	if (!h3_bots_active() || (vehicle_index = h3_bots_vehicle_under(position)) == NONE)
		return FALSE;
	deck = h3_bots_deck_of(vehicle_index);
	return deck && deck->walkable > 0;
}

boolean h3_bots_deck_goal(long bot_index, real_point3d const *goal, real_point3d const *position, long now,
	real_point3d *board)
{
	long vehicle_index, deck_index, cell, goal_cell = NONE, k;
	struct h3_bots_deck *deck;
	real_matrix4x3 frame;
	real_point3d local;
	real best_distance = 1e9f;

	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS)
		return FALSE;
	h3_bots_deck_goals[bot_index].deck = NONE;
	vehicle_index = h3_bots_vehicle_under(goal);
	if (vehicle_index == NONE || !(deck = h3_bots_deck_of(vehicle_index)) || deck->walkable == 0)
		return FALSE;
	deck_index = (long)(deck - h3_bots_decks);
	object_get_world_matrix(vehicle_index, &frame);
	h3_bots_deck_to_local(&frame, goal, &local);
	/* (the goal's cell: the walkable one nearest it, about its height) */
	for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
	{
		real dx = h3_bots_deck_cell_x(cell) - local.x, dy = h3_bots_deck_cell_y(cell) - local.y, d = dx * dx + dy * dy;

		if (h3_bots_deck_walkable(deck, cell) && d < 1.0f && fabs(h3_bots_deck_top(deck, cell) - local.z) < 1.2f && d < best_distance)
		{
			best_distance = d;
			goal_cell = cell;
		}
	}
	if (goal_cell == NONE)
		return FALSE;
	h3_bots_deck_goals[bot_index].deck = deck_index;
	h3_bots_deck_goals[bot_index].local = local;
	h3_bots_deck_expire(deck, now);
	if (h3_bots_deck_goals[bot_index].goal_cell != goal_cell || h3_bots_deck_goals[bot_index].route_deck != deck_index ||
		h3_bots_deck_goals[bot_index].route_version != deck->version ||
		(h3_bots_deck_goals[bot_index].board_tick != NONE && h3_bots_deck_goals[bot_index].board_tick > now))
	{
		h3_bots_deck_route(deck, goal_cell, h3_bots_deck_goals[bot_index].walk);
		h3_bots_deck_goals[bot_index].goal_cell = goal_cell;
		h3_bots_deck_goals[bot_index].route_deck = deck_index;
		h3_bots_deck_goals[bot_index].route_version = deck->version;
		h3_bots_deck_goals[bot_index].board_tick = NONE;
		h3_bots_deck_goals[bot_index].progress_walk = H3_BOTS_DECK_FAR;
	}
	/* (the ground it boards from, looked at every three seconds: beside a
	cell at the hull's edge that leads to the goal, at most a jump under it;
	the nearest to the bot by its walk there and on over the deck) */
	if (h3_bots_deck_goals[bot_index].board_tick == NONE || now - h3_bots_deck_goals[bot_index].board_tick >= TICKS_PER_SECOND * 3)
	{
		real best = 1e9f;
		boolean found = FALSE;

		for (cell = 0; cell < H3_BOTS_DECK_CELLS; cell++)
		{
			unsigned short walk = h3_bots_deck_goals[bot_index].walk[cell];

			if (walk >= H3_BOTS_DECK_FAR)
				continue;
			for (k = 0; k < 4; k++)
			{
				long outside = h3_bots_deck_beside(cell, k);
				real_point3d over, ground, outside_local;
				real_vector3d down = { 0.0f, 0.0f, -6.0f };
				struct collision_result collision;
				real score, dx, dy;

				if (outside == NONE || !deck->outside[outside] || TEST_FLAG(deck->blocked[cell], k))
					continue;
				/* (the level's ground beside the hull there, by a ray from the cell's height) */
				h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(outside), h3_bots_deck_cell_y(outside),
					h3_bots_deck_top(deck, cell) + 0.5f, &over);
				if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
					&over, &down, NONE, &collision) || collision.plane.n.k < H3_BOTS_GROUND_NORMAL)
				{
					continue;
				}
				ground = collision.point;
				h3_bots_deck_to_local(&frame, &ground, &outside_local);
				if (h3_bots_deck_top(deck, cell) - outside_local.z > H3_BOTS_DECK_JUMP ||
					outside_local.z - h3_bots_deck_top(deck, cell) > 0.3f)
				{
					continue;
				}
				over = ground;
				over.z += 0.3f;
				if (h3_kill_volumes_hold(&over))
					continue;
				dx = ground.x - position->x;
				dy = ground.y - position->y;
				score = (real)walk + 50.0f * (real)sqrt(dx * dx + dy * dy) +
					(h3_bots_deck_top(deck, cell) - outside_local.z > H3_BOTS_DECK_STEP ? 60.0f : 0.0f);
				if (score < best)
				{
					best = score;
					found = TRUE;
					h3_bots_deck_goals[bot_index].board = ground;
					h3_bots_deck_goals[bot_index].board_cell = cell;
					h3_bots_deck_goals[bot_index].board_outside = outside;
				}
			}
		}
		h3_bots_deck_goals[bot_index].board_tick = now;
		if (!found)
		{
			h3_bots_deck_goals[bot_index].deck = NONE;
			h3_bots_deck_goals[bot_index].board_tick = NONE;
			return FALSE;
		}
		h3_bots_deck_around(deck, h3_bots_deck_goals[bot_index].board_outside, h3_bots_deck_goals[bot_index].around);
		h3_bots_deck_boards++;
	}
	*board = h3_bots_deck_goals[bot_index].board;
	return TRUE;
}

boolean h3_bots_deck_walk(long bot_index, real_point3d const *position, real_point3d const *goal_point, long now,
	real *direction, boolean *jump, boolean *arrived)
{
	struct h3_bots_deck *deck;
	real_matrix4x3 frame;
	real_point3d local, to;
	long cell, next = NONE, next_step = NONE, step;
	real dx, dy;

	*jump = FALSE;
	*arrived = FALSE;
	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS || h3_bots_deck_goals[bot_index].deck == NONE)
		return FALSE;
	/* (the goal it was given was the ground it boards from: still its goal) */
	dx = goal_point->x - h3_bots_deck_goals[bot_index].board.x;
	dy = goal_point->y - h3_bots_deck_goals[bot_index].board.y;
	if (dx * dx + dy * dy > 0.6f * 0.6f)
		return FALSE;
	deck = &h3_bots_decks[h3_bots_deck_goals[bot_index].deck];
	if (!object_try_and_get_and_verify_type(deck->vehicle_index, _object_mask_vehicle))
		return FALSE;
	object_get_world_matrix(deck->vehicle_index, &frame);
	h3_bots_deck_to_local(&frame, position, &local);
	cell = h3_bots_deck_cell(local.x, local.y);
	if (cell != NONE && h3_bots_deck_walkable(deck, cell) && local.z - h3_bots_deck_top(deck, cell) > -0.6f &&
		local.z - h3_bots_deck_top(deck, cell) < H3_BOTS_DECK_ON_THING && h3_bots_deck_goals[bot_index].walk[cell] < H3_BOTS_DECK_FAR)
	{
		/* (on the deck, or on a thing parked on it - a Mongoose in an
		Elephant's bay: on to the goal, cell by cell) */
		long best = H3_BOTS_DECK_FAR;

		h3_bots_deck_ticks++;
		dx = h3_bots_deck_goals[bot_index].local.x - local.x;
		dy = h3_bots_deck_goals[bot_index].local.y - local.y;
		if (cell == h3_bots_deck_goals[bot_index].goal_cell || dx * dx + dy * dy < 0.35f * 0.35f)
		{
			h3_bots_deck_to_world(&frame, h3_bots_deck_goals[bot_index].local.x, h3_bots_deck_goals[bot_index].local.y,
				local.z, &to);
			*arrived = dx * dx + dy * dy < 0.2f * 0.2f;
			*direction = (real)atan2(to.y - position->y, to.x - position->x);
			return TRUE;
		}
		for (step = 0; step < 8; step++)
		{
			long cost = h3_bots_deck_cost(deck, cell, step), beside = h3_bots_deck_beside(cell, step);

			if (cost >= H3_BOTS_DECK_FAR || (long)h3_bots_deck_goals[bot_index].walk[beside] + cost >= best)
				continue;
			best = (long)h3_bots_deck_goals[bot_index].walk[beside] + cost;
			next = beside;
			next_step = step;
		}
		/* (no nearer its goal for a while: the step it took from the nearest
		cell it came to is held - what the rays did not see stands across it) */
		if (h3_bots_deck_goals[bot_index].progress_walk >= H3_BOTS_DECK_FAR || now < h3_bots_deck_goals[bot_index].progress_seen_tick ||
			now - h3_bots_deck_goals[bot_index].progress_seen_tick > TICKS_PER_SECOND ||
			h3_bots_deck_goals[bot_index].walk[cell] < h3_bots_deck_goals[bot_index].progress_walk)
		{
			h3_bots_deck_goals[bot_index].progress_walk = h3_bots_deck_goals[bot_index].walk[cell];
			h3_bots_deck_goals[bot_index].progress_cell = cell;
			h3_bots_deck_goals[bot_index].progress_step = next_step;
			h3_bots_deck_goals[bot_index].progress_tick = now;
		}
		else if (now - h3_bots_deck_goals[bot_index].progress_tick >= H3_BOTS_DECK_LEARN_TICKS &&
			h3_bots_deck_goals[bot_index].progress_step != NONE &&
			fabs(h3_bots_deck_cell_x(h3_bots_deck_goals[bot_index].progress_cell) - local.x) +
				fabs(h3_bots_deck_cell_y(h3_bots_deck_goals[bot_index].progress_cell) - local.y) < H3_BOTS_DECK_LEARN_NEAR)
		{
			h3_bots_deck_learn(deck, h3_bots_deck_goals[bot_index].progress_cell, h3_bots_deck_goals[bot_index].progress_step, now);
			h3_bots_deck_goals[bot_index].progress_walk = H3_BOTS_DECK_FAR;
		}
		h3_bots_deck_goals[bot_index].progress_seen_tick = now;
		if (next == NONE)
			return FALSE;
		h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(next), h3_bots_deck_cell_y(next), h3_bots_deck_top(deck, next), &to);
		*direction = (real)atan2(to.y - position->y, to.x - position->x);
		*jump = h3_bots_deck_top(deck, next) > h3_bots_deck_top(deck, cell) + H3_BOTS_DECK_STEP;
		return TRUE;
	}
	/* (beside the hull where it boards: onto the cell there, jumping when it is higher than a step) */
	dx = h3_bots_deck_goals[bot_index].board.x - position->x;
	dy = h3_bots_deck_goals[bot_index].board.y - position->y;
	if (dx * dx + dy * dy > 1.5f * 1.5f)
	{
		/* (near the hull, away from where it boards: round the hull over the
		open ground - the level's searches walk through a vehicle) */
		long best = H3_BOTS_DECK_FAR;

		if (cell == NONE || !deck->outside[cell] || h3_bots_deck_goals[bot_index].around[cell] >= H3_BOTS_DECK_FAR ||
			fabs(local.x) > H3_BOTS_DECK_HULL_NEAR_X || fabs(local.y) > H3_BOTS_DECK_HULL_NEAR_Y)
		{
			return FALSE;
		}
		for (step = 0; step < 8; step++)
		{
			long beside = h3_bots_deck_beside(cell, step);

			if (beside == NONE || h3_bots_deck_goals[bot_index].around[beside] >= best)
				continue;
			best = h3_bots_deck_goals[bot_index].around[beside];
			next = beside;
		}
		if (next == NONE || best >= h3_bots_deck_goals[bot_index].around[cell])
			return FALSE;
		h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(next), h3_bots_deck_cell_y(next), local.z, &to);
		*direction = (real)atan2(to.y - position->y, to.x - position->x);
		return TRUE;
	}
	next = h3_bots_deck_goals[bot_index].board_cell;
	h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(next), h3_bots_deck_cell_y(next), h3_bots_deck_top(deck, next), &to);
	*direction = (real)atan2(to.y - position->y, to.x - position->x);
	*jump = to.z > position->z + H3_BOTS_DECK_STEP && (to.x - position->x) * (to.x - position->x) +
		(to.y - position->y) * (to.y - position->y) < 1.2f * 1.2f;
	return TRUE;
}

/* ---------- CTF: in together, and out ahead of the carrier */

boolean h3_bots_ctf_gather(long bot_index, long unit_index, long team_index, boolean fighting, long life_tick, long now,
	real_point3d const *flag, long const *heading, long heading_count)
{
	struct object_datum *object;
	struct data_iterator iterator;
	struct player_datum *enemy;
	real mine;
	long k;
	boolean coming = FALSE;

	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS || !(object = object_try_and_get(unit_index)))
		return FALSE;
	if (h3_bots_gathers[bot_index].life_tick != life_tick)
	{
		h3_bots_gathers[bot_index].life_tick = life_tick;
		h3_bots_gathers[bot_index].held_ticks = 0;
		h3_bots_gathers[bot_index].last_tick = NONE;
		h3_bots_gathers[bot_index].cleared_ticks = 0;
		h3_bots_gathers[bot_index].clear_tick = NONE;
	}
	mine = distance3d(&object->object.position, flag);
	/* (fighting near the flag with a defender alive by it: no taking it yet) */
	if (fighting && mine < H3_BOTS_CLEAR_REACH && h3_bots_gathers[bot_index].cleared_ticks < H3_BOTS_CLEAR_TICKS)
	{
		boolean defended = FALSE;

		data_iterator_new(&iterator, player_data);
		while (!defended && (enemy = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			struct object_datum *other;

			if (enemy->team_index == team_index || enemy->unit_index == NONE)
				continue;
			other = object_try_and_get(enemy->unit_index);
			defended = other && !TEST_FLAG(other->object.damage_flags, _object_dead_bit) &&
				distance3d(&other->object.position, flag) < H3_BOTS_CLEAR_ENEMY;
		}
		if (defended)
		{
			if (h3_bots_gathers[bot_index].clear_tick != NONE && now > h3_bots_gathers[bot_index].clear_tick)
				h3_bots_gathers[bot_index].cleared_ticks += now - h3_bots_gathers[bot_index].clear_tick;
			h3_bots_gathers[bot_index].clear_tick = now;
			h3_bots_gathers[bot_index].last_tick = NONE;
			h3_bots_clears_held++;
			return TRUE;
		}
	}
	h3_bots_gathers[bot_index].clear_tick = NONE;
	if (fighting || h3_bots_gathers[bot_index].held_ticks >= H3_BOTS_GATHER_TICKS || mine < H3_BOTS_GATHER_NEAR ||
		mine > H3_BOTS_GATHER_FAR)
	{
		h3_bots_gathers[bot_index].last_tick = NONE;
		return FALSE;
	}
	/* (an enemy near: no standing about) */
	data_iterator_new(&iterator, player_data);
	while ((enemy = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
	{
		struct object_datum *other;

		if (enemy->team_index == team_index || enemy->unit_index == NONE)
			continue;
		other = object_try_and_get(enemy->unit_index);
		if (other && !TEST_FLAG(other->object.damage_flags, _object_dead_bit) &&
			distance3d(&other->object.position, &object->object.position) < H3_BOTS_GATHER_ENEMY)
		{
			h3_bots_gathers[bot_index].last_tick = NONE;
			return FALSE;
		}
	}
	for (k = 0; k < heading_count; k++)
	{
		struct object_datum *other = object_try_and_get(heading[k]);
		real apart;

		if (!other || heading[k] == unit_index || other->object.parent_object_index != NONE ||
			TEST_FLAG(other->object.damage_flags, _object_dead_bit))
		{
			continue;
		}
		apart = distance3d(&other->object.position, &object->object.position);
		/* (one with it, or ahead of it: in they go) */
		if (apart < H3_BOTS_GATHER_TOGETHER || distance3d(&other->object.position, flag) < mine)
		{
			h3_bots_gathers[bot_index].last_tick = NONE;
			return FALSE;
		}
		if (apart < H3_BOTS_GATHER_REACH)
			coming = TRUE;
	}
	if (!coming)
	{
		h3_bots_gathers[bot_index].last_tick = NONE;
		return FALSE;
	}
	if (h3_bots_gathers[bot_index].last_tick != NONE && now > h3_bots_gathers[bot_index].last_tick)
		h3_bots_gathers[bot_index].held_ticks += now - h3_bots_gathers[bot_index].last_tick;
	h3_bots_gathers[bot_index].last_tick = now;
	h3_bots_gathers_held++;
	return TRUE;
}

boolean h3_bots_ctf_ahead(real_point3d const *carrier, real_point3d const *steps, long step_count, real_point3d *point)
{
	real_point3d const *from = carrier;
	real walked = 0.0f;
	long k;

	if (!h3_bots_active() || step_count <= 0)
		return FALSE;
	/* (the step of the carrier's path that far along it, or its last) */
	for (k = 0; k < step_count; k++)
	{
		walked += distance3d(from, &steps[k]);
		from = &steps[k];
		if (walked >= H3_BOTS_AHEAD_WALK)
			break;
	}
	*point = *from;
	h3_bots_escorts_ahead++;
	return TRUE;
}

/* the cell of a deck a bot stands on, up off the ground (NONE: not on one) */
static long h3_bots_deck_standing(struct h3_bots_deck const *deck, real_matrix4x3 const *frame, real_point3d const *position)
{
	real_point3d local;
	long cell;

	h3_bots_deck_to_local(frame, position, &local);
	cell = h3_bots_deck_cell(local.x, local.y);
	if (cell == NONE || !h3_bots_deck_walkable(deck, cell) || fabs(local.z - h3_bots_deck_top(deck, cell)) > 0.6f ||
		h3_bots_deck_top(deck, cell) < H3_BOTS_DECK_STEP)
	{
		return NONE;
	}
	return cell;
}

boolean h3_bots_deck_leave(long bot_index, real_point3d const *position, real_point3d const *goal_point, long now,
	real *direction, boolean *jump)
{
	long vehicle_index, cell, k, tries;
	struct h3_bots_deck *deck;
	real_matrix4x3 frame;
	real_point3d to;
	boolean held_jump = FALSE;

	*jump = FALSE;
	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS)
		return FALSE;
	vehicle_index = h3_bots_vehicle_under(position);
	if (vehicle_index == NONE || !(deck = h3_bots_deck_of(vehicle_index)) || deck->walkable == 0)
	{
		h3_bots_deck_leaves[bot_index].deck = NONE;
		h3_bots_deck_leaves[bot_index].still_tick = NONE;
		h3_bots_deck_leaves[bot_index].held_count = 0;
		h3_bots_deck_leaves[bot_index].first_exit_cell = NONE;
		return FALSE;
	}
	object_get_world_matrix(vehicle_index, &frame);
	cell = h3_bots_deck_standing(deck, &frame, position);
	/* (not up on it; or its goal is on this deck and a walk from here leads
	to it: h3_bots_deck_walk's) */
	if (cell == NONE || (h3_bots_deck_goals[bot_index].deck == (long)(deck - h3_bots_decks) &&
		fabs(goal_point->x - h3_bots_deck_goals[bot_index].board.x) + fabs(goal_point->y - h3_bots_deck_goals[bot_index].board.y) < 0.8f &&
		h3_bots_deck_goals[bot_index].walk[cell] < H3_BOTS_DECK_FAR))
	{
		h3_bots_deck_leaves[bot_index].deck = NONE;
		return FALSE;
	}
	/* (held where it stands on the way to its edge: a jump after a second
	and a half, over what holds it; after three that edge is given up) */
	if (h3_bots_deck_leaves[bot_index].deck == (long)(deck - h3_bots_decks) && h3_bots_deck_leaves[bot_index].still_tick != NONE &&
		now >= h3_bots_deck_leaves[bot_index].still_tick && now - h3_bots_deck_leaves[bot_index].last_tick < TICKS_PER_SECOND / 2 &&
		fabs(position->x - h3_bots_deck_leaves[bot_index].still_at.x) + fabs(position->y - h3_bots_deck_leaves[bot_index].still_at.y) < 0.3f)
	{
		if (now - h3_bots_deck_leaves[bot_index].still_tick >= TICKS_PER_SECOND * 3)
		{
			h3_bots_deck_leaves[bot_index].first_exit_cell = NONE;
			long *held = h3_bots_deck_leaves[bot_index].held_edges;

			held[h3_bots_deck_leaves[bot_index].held_count % H3_BOTS_DECK_HELD_EDGES] = h3_bots_deck_leaves[bot_index].exit_cell;
			h3_bots_deck_leaves[bot_index].held_count++;
			h3_bots_deck_leaves[bot_index].deck = NONE;
			h3_bots_deck_leaves[bot_index].still_tick = NONE;
			h3_bots_deck_edges_held++;
		}
		else if (now - h3_bots_deck_leaves[bot_index].still_tick >= TICKS_PER_SECOND * 3 / 2)
			held_jump = TRUE;
	}
	else
	{
		h3_bots_deck_leaves[bot_index].still_at = *position;
		h3_bots_deck_leaves[bot_index].still_tick = now;
	}
	h3_bots_deck_leaves[bot_index].last_tick = now;
	/* (the edge it leaves by, chosen every two seconds: near it and toward its
	goal, ground under the step off no deeper than a biped drops unharmed, not in
	a kill volume, and a walk there over the deck) */
	if (h3_bots_deck_leaves[bot_index].deck != (long)(deck - h3_bots_decks) || now < h3_bots_deck_leaves[bot_index].tick ||
		now - h3_bots_deck_leaves[bot_index].tick >= TICKS_PER_SECOND * 2 ||
		h3_bots_deck_leaves[bot_index].walk[cell] >= H3_BOTS_DECK_FAR)
	{
		long tried[6];

		h3_bots_deck_leaves[bot_index].deck = NONE;
		for (tries = 0; tries < (long)NUMBEROF(tried); tries++)
		{
			real best = 1e9f;
			long best_cell = NONE, best_outside = NONE, edge;

			for (edge = 0; edge < H3_BOTS_DECK_CELLS; edge++)
			{
				long t;
				boolean seen = FALSE;

				if (!h3_bots_deck_walkable(deck, edge))
					continue;
				for (t = 0; t < tries; t++)
					seen = seen || tried[t] == edge;
				for (t = 0; t < MIN(h3_bots_deck_leaves[bot_index].held_count, H3_BOTS_DECK_HELD_EDGES); t++)
					seen = seen || h3_bots_deck_cells_near(h3_bots_deck_leaves[bot_index].held_edges[t], edge);
				if (seen)
					continue;
				for (k = 0; k < 4; k++)
				{
					long outside = h3_bots_deck_beside(edge, k);
					real_point3d at, over;
					real_vector3d down = { 0.0f, 0.0f, -6.0f };
					struct collision_result collision;
					real score;

					if (outside == NONE || !deck->outside[outside] || TEST_FLAG(deck->blocked[edge], k))
						continue;
					h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(edge), h3_bots_deck_cell_y(edge), h3_bots_deck_top(deck, edge), &at);
					score = (real)sqrt((at.x - position->x) * (at.x - position->x) + (at.y - position->y) * (at.y - position->y)) +
						(real)sqrt((at.x - goal_point->x) * (at.x - goal_point->x) + (at.y - goal_point->y) * (at.y - goal_point->y));
					if (score >= best)
						continue;
					h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(outside), h3_bots_deck_cell_y(outside),
						h3_bots_deck_top(deck, edge) + 0.5f, &over);
					if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
						&over, &down, NONE, &collision) || collision.plane.n.k < H3_BOTS_GROUND_NORMAL ||
						at.z - collision.point.z > 4.5f)
					{
						continue;
					}
					/* (an edge it could have boarded by - its foot no higher over the
					ground than a jump - first: one higher up may have a rail along it) */
					if (at.z - collision.point.z > H3_BOTS_DECK_JUMP + 0.3f)
						score += H3_BOTS_DECK_HIGH_EDGE;
					over = collision.point;
					over.z += 0.3f;
					if (h3_kill_volumes_hold(&over))
						continue;
					best = score;
					best_cell = edge;
					best_outside = outside;
				}
			}
			if (best_cell == NONE)
				return FALSE;
			tried[tries] = best_cell;
			h3_bots_deck_route(deck, best_cell, h3_bots_deck_leaves[bot_index].walk);
			if (h3_bots_deck_leaves[bot_index].walk[cell] < H3_BOTS_DECK_FAR)
			{
				h3_bots_deck_leaves[bot_index].deck = (long)(deck - h3_bots_decks);
				h3_bots_deck_leaves[bot_index].exit_cell = best_cell;
				if (h3_bots_deck_leaves[bot_index].first_exit_cell == NONE || now < h3_bots_deck_leaves[bot_index].first_exit_tick ||
					!h3_bots_deck_cells_near(h3_bots_deck_leaves[bot_index].first_exit_cell, best_cell))
				{
					h3_bots_deck_leaves[bot_index].first_exit_cell = best_cell;
					h3_bots_deck_leaves[bot_index].first_exit_tick = now;
				}
				else if (now - h3_bots_deck_leaves[bot_index].first_exit_tick >= TICKS_PER_SECOND * 6)
				{
					long *held = h3_bots_deck_leaves[bot_index].held_edges;

					held[h3_bots_deck_leaves[bot_index].held_count % H3_BOTS_DECK_HELD_EDGES] = best_cell;
					h3_bots_deck_leaves[bot_index].held_count++;
					h3_bots_deck_leaves[bot_index].first_exit_cell = NONE;
					h3_bots_deck_leaves[bot_index].deck = NONE;
					h3_bots_deck_edges_held++;
					return FALSE;
				}
				h3_bots_deck_leaves[bot_index].outside_cell = best_outside;
				h3_bots_deck_leaves[bot_index].tick = now;
				break;
			}
		}
		if (h3_bots_deck_leaves[bot_index].deck == NONE)
			return FALSE;
	}
	h3_bots_deck_left++;
	if (cell == h3_bots_deck_leaves[bot_index].exit_cell)
	{
		/* (at the edge: off it, over a rail there may be along a high one) */
		long outside = h3_bots_deck_leaves[bot_index].outside_cell;

		h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(outside), h3_bots_deck_cell_y(outside), h3_bots_deck_top(deck, cell), &to);
		*jump = h3_bots_deck_top(deck, cell) > H3_BOTS_DECK_JUMP + 0.3f;
	}
	else
	{
		long best = H3_BOTS_DECK_FAR, next = NONE, step;

		for (step = 0; step < 8; step++)
		{
			long cost = h3_bots_deck_cost(deck, cell, step), beside = h3_bots_deck_beside(cell, step);

			if (cost >= H3_BOTS_DECK_FAR || (long)h3_bots_deck_leaves[bot_index].walk[beside] + cost >= best)
				continue;
			best = (long)h3_bots_deck_leaves[bot_index].walk[beside] + cost;
			next = beside;
		}
		if (next == NONE)
			return FALSE;
		h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(next), h3_bots_deck_cell_y(next), h3_bots_deck_top(deck, next), &to);
	}
	*jump = *jump || held_jump;
	*direction = (real)atan2(to.y - position->y, to.x - position->x);
	return TRUE;
}

boolean h3_bots_deck_round(long bot_index, real_point3d const *position, real_point3d const *target, long now, real *direction)
{
	long k;

	if (!h3_bots_active() || bot_index < 0 || bot_index >= H3_BOTS_TRACKS)
		return FALSE;
	for (k = 0; k < h3_bots_deck_count; k++)
	{
		struct h3_bots_deck *deck = &h3_bots_decks[k];
		struct h3_bots_deck_round *round = &h3_bots_deck_rounds[bot_index];
		real_matrix4x3 frame;
		real_point3d local, to;
		long cell, exit_cell = NONE, n, count, step, next = NONE;
		real dx, dy, length;
		boolean crossed = FALSE;
		unsigned short best;

		if (deck->walkable == 0 || !object_try_and_get_and_verify_type(deck->vehicle_index, _object_mask_vehicle))
			continue;
		object_get_world_matrix(deck->vehicle_index, &frame);
		h3_bots_deck_to_local(&frame, position, &local);
		cell = h3_bots_deck_cell(local.x, local.y);
		/* (on the ground by it: no part of it under the bot, its feet about the vehicle's origin or lower) */
		if (cell == NONE || !deck->outside[cell] || local.z > H3_BOTS_DECK_ROUND_HIGH || local.z < -H3_BOTS_DECK_DROP)
			continue;
		h3_bots_deck_to_local(&frame, target, &to);
		dx = to.x - local.x;
		dy = to.y - local.y;
		length = (real)sqrt(dx * dx + dy * dy);
		if (length < H3_BOTS_DECK_CELL)
			continue;
		/* (along the line to where it goes: the hull met, and the last open cell past it on the map) */
		count = (long)(length / (H3_BOTS_DECK_CELL * 0.5f));
		for (n = 1; n <= count; n++)
		{
			long at = h3_bots_deck_cell(local.x + dx * (real)n / (real)count, local.y + dy * (real)n / (real)count);

			if (at == NONE)
				break;
			if (!deck->outside[at])
			{
				crossed = TRUE;
				exit_cell = NONE;
			}
			else if (crossed)
				exit_cell = at;
		}
		if (!crossed || exit_cell == NONE)
			continue;
		/* (the way round kept two seconds, while the cell past the hull stays near the one it was worked out to) */
		if (round->deck != k || now < round->tick || now - round->tick >= TICKS_PER_SECOND * 2 ||
			fabs(h3_bots_deck_cell_x(round->exit_cell) - h3_bots_deck_cell_x(exit_cell)) +
				fabs(h3_bots_deck_cell_y(round->exit_cell) - h3_bots_deck_cell_y(exit_cell)) > 1.5f)
		{
			h3_bots_deck_around(deck, exit_cell, round->around);
			round->deck = k;
			round->exit_cell = exit_cell;
			round->tick = now;
		}
		best = round->around[cell];
		if (best >= H3_BOTS_DECK_FAR)
			continue;
		for (step = 0; step < 8; step++)
		{
			long beside = h3_bots_deck_beside(cell, step);

			if (beside == NONE || !deck->outside[beside] || round->around[beside] >= best)
				continue;
			if (step >= 4)
			{
				long side_x = h3_bots_deck_beside(cell, step < 6 ? 0 : 1), side_y = h3_bots_deck_beside(cell, (step & 1) ? 3 : 2);

				if (side_x == NONE || side_y == NONE || !deck->outside[side_x] || !deck->outside[side_y])
					continue;
			}
			best = round->around[beside];
			next = beside;
		}
		if (next == NONE)
			continue;
		h3_bots_deck_to_world(&frame, h3_bots_deck_cell_x(next), h3_bots_deck_cell_y(next), local.z, &to);
		*direction = (real)atan2(to.y - position->y, to.x - position->x);
		h3_bots_deck_rounded++;
		return TRUE;
	}
	return FALSE;
}

/* ---------- no way up */

void h3_bots_no_way_up(real_point3d const *position, real_point3d const *step, long surface_index, long now)
{
	real dx = step->x - position->x, dy = step->y - position->y;
	long k;

	(void)now;
	if (!h3_bots_active() || surface_index == NONE || step->z - position->z < H3_BOTS_NO_WAY_RISE ||
		dx * dx + dy * dy > H3_BOTS_NO_WAY_NEAR * H3_BOTS_NO_WAY_NEAR)
	{
		return;
	}
	/* (not one under a floor - a stair's landing - whose step is that floor
	over its head: there is a way up, from elsewhere) */
	{
		real_point3d feet = *position;
		real_vector3d up = { 0.0f, 0.0f, H3_BOTS_NO_WAY_SKY };
		struct collision_result collision;

		feet.z += 0.1f;
		if (collision_test_vector(H3_BOTS_SOLID_FLAGS | FLAG(_collision_test_front_facing_surfaces_bit) |
			FLAG(_collision_test_back_facing_surfaces_bit), &feet, &up, NONE, &collision))
		{
			return;
		}
	}
	for (k = 0; k < h3_bots_no_way_count && h3_bots_no_ways[k].surface_index != surface_index; k++)
		;
	if (k == h3_bots_no_way_count)
	{
		if (h3_bots_no_way_count >= H3_BOTS_NO_WAY_SURFACES)
			return;
		h3_bots_no_ways[h3_bots_no_way_count].surface_index = surface_index;
		h3_bots_no_ways[h3_bots_no_way_count].times = 0;
		h3_bots_no_way_count++;
	}
	if (++h3_bots_no_ways[k].times == H3_BOTS_NO_WAY_TIMES)
	{
		/* (the step's surface and the treads about it over the bot's feet: a
		stair's each its own surface) */
		ai_nav_close_surface(surface_index, "bots gave up below it again and again");
		ai_nav_close_surfaces_near(step, H3_BOTS_NO_WAY_AROUND, position->z + 0.3f, "bots gave up below a step there again and again");
		h3_bots_no_ways_closed++;
	}
}
