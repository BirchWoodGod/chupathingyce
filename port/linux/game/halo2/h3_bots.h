/*
H3_BOTS.H

port: the multiplayer bots' (mpbots.c) rules on a Halo 3 level
(h3_bots.c). mpbots.c asks these only inside HALO_HALO2 blocks; each answers
"as before" anywhere but on a Halo 3 level, so a Halo 1 or Halo 2 game's
bots are unchanged.
*/

#ifndef __H3_BOTS_H
#define __H3_BOTS_H

#include "cseries.h"
#include "math/real_math.h"

/* whether the bots play by this file's rules: a Halo 3 level is loaded
(HALO_H3_BOTS=0: never, to compare) */
boolean h3_bots_active(void);

/* a map loaded: nothing seen, nothing remembered */
void h3_bots_new_map(void);

/* ---------- the flag, the ball and the bomb */

/* a bot with the game's flag, ball or bomb in hand: TRUE when it must not
pull the trigger, which lets the flag, the ball or the bomb go in this
engine's game types */
boolean h3_bots_carrier_holds_fire(void);

/* ---------- skill */

/* how a bot reacts, aims and remembers on a Halo 3 level, in mpbots.c's
terms (its skill definition's fields of these names) */
struct h3_bots_skill
{
	real reaction_seconds;
	real aim_error_degrees;
	real aim_settle_seconds;
	real tremble_scale;
	real turn_degrees_per_tick;
	real fire_cone;
	real lead;
	real head_chance;
	/* how many ticks old the sight of its target it aims by is */
	short sight_delay_ticks;
	/* how many ticks out of sight make a target a new one, turned to and
	reacted to again */
	short memory_ticks;
};

/* a skill's values (0 easy to 3 legendary) on a Halo 3 level; FALSE
elsewhere, *values left alone */
boolean h3_bots_skill(short skill, struct h3_bots_skill *values);

/* a bot fighting a target this tick: where to aim, as the bot saw the
target `delay_ticks` ago - *offset from the target's centre now to where it
would be had it gone on as it moved then, *motion from its velocity now to
its velocity then. With the target out of sight (`in_sight` FALSE) the last
sight is all there is: where that motion took it. FALSE off a Halo 3
level, or with nothing seen yet */
boolean h3_bots_target_seen(long bot_index, long target_unit_index, long now, boolean in_sight, long delay_ticks,
	real_vector3d *offset, real_vector3d *motion);

/* a bot with the game's flag or bomb (not the ball) in hand choosing its goal: TRUE when it
goes on with the game's goal (home, or the plate) and nothing else - no
item, no enemy hunted, no rest from a goal it found no way to */
boolean h3_bots_carrier_goes_on(void);

/* a carrier of the flag or the bomb rides home as a passenger (a Warthog's
or a Mongoose's back), a team-mate driving it: on a Halo 3 level (the game
seats a carrier as a passenger alone) */
boolean h3_bots_carrier_rides(void);

/* a bot whose team-mate carries the enemy flag, `carrier_surface_index` the
carrier's floor and `stand_surface_index` its team's stand's: TRUE when the
carrier has no way home but through a shut door a switch opens, and this
bot (on `surface_index`) can walk to that switch, and no other bot of its
team (`team_index`) went to open it in the last two seconds: *press is where
it presses it, *press_surface_index that floor. Looked at once a second a
bot */
boolean h3_bots_door_for_carrier(long bot_index, short team_index, long surface_index, long carrier_surface_index,
	long stand_surface_index, long now, real_point3d *press, long *press_surface_index);

/* ---------- sight */

/* the collision flags of a bot's sight test: on a Halo 3 level, `flags`
without the one that lets the line through two-sided surfaces (a shot stops
at them); elsewhere `flags` */
unsigned long h3_bots_sight_flags(unsigned long flags);

/* CTF on a Halo 3 level: a bot on its way to the other team's flag, which
no one carries, at `flag`; `heading` the units of its team's other bots
going for that flag now. TRUE while it holds where it is for one of them
coming up behind it - a few seconds a life at most (`life_tick`: the tick its
unit was made), never while it is `fighting` or a living player not of
`team_index` is near it. And `fighting` near the flag while an enemy lives
beside it, TRUE as well (a while a life): it fights first, as the flag in
hand cannot fire */
boolean h3_bots_ctf_gather(long bot_index, long unit_index, long team_index, boolean fighting, long life_tick, long now,
	real_point3d const *flag, long const *heading, long heading_count);
/* ... a team-mate carries the flag: where a bot going along with it goes -
ahead of the carrier, on the carrier's own way home (`steps`: the steps left
of the carrier's path). FALSE with no steps, or off a Halo 3 level: to the
carrier, as before */
boolean h3_bots_ctf_ahead(real_point3d const *carrier, real_point3d const *steps, long step_count, real_point3d *point);

/* ---------- team-mates */

/* a bot about to fire from `eye` at `aim` (its target's point, `distance`
away): TRUE when a team-mate of `player_index` stands in the line of fire
before the target, in a team game on a Halo 3 level (it holds its fire) */
boolean h3_bots_ally_in_line(long player_index, real_point3d const *eye, real_point3d const *aim, real distance);

/* ---------- King of the Hill */

/* a bot in a King game (not Territories) on a Halo 3 level, choosing its
goal: TRUE when it stands on the hill (the game shows the hill's nav point
only to those off it), with *point and *surface_index the ground under the
nav point it was last shown, where it stays. `surface_below` as
h3_bots_way_out's */
boolean h3_bots_hill_goal(long bot_index, long player_index,
	long (*surface_below)(real_point3d const *point, real_point3d *ground), real_point3d *point, long *surface_index);

/* ---------- footing */

/* a bot on foot about to walk `direction` (radians) off its path - a strafe,
a step back, getting unstuck, straight on where a path ended short: 0 with
ground to walk onto that way; 1 with none, *direction turned to a way that
has some; 2 with none any way about it (it stands). Ground inside one of
the level's kill volumes is none */
short h3_bots_footing(long unit_index, real_point3d const *position, real *direction);
/* a bot on foot about to jump as it walks `direction`, on its path or off
it: whether there is ground as far as the jump carries it */
boolean h3_bots_jump_lands(long unit_index, real_point3d const *position, real direction);

/* a bot on foot walking `direction` from `position` and barely moving:
whether the ground just ahead is a riser higher than a biped steps and no
higher than a jump (a stair whose first step is too tall to walk: the stair
on above it walls a bot's chest, so the wall looked tall) */
boolean h3_bots_riser_ahead(long unit_index, real_point3d const *position, real direction);

/* ---------- weapons */

/* a bot about to press reload on `weapon_index`: FALSE when it has no
rounds left to load. And a bot on foot (`unit_index`): TRUE while it is in
the air, when it neither reloads nor changes weapons. A Halo 3 graph's
weapon actions (a reload, a change of weapon) leave the unit's animation
state unset a while, and a landing then halted the game (units.c's
unit_update_animation, a desired state out of range); a bot held reload on
an empty weapon with no rounds left, and its state stayed unset as long */
boolean h3_bots_reload_useful(long weapon_index);
boolean h3_bots_weapon_waits(long unit_index);
/* ... and TRUE while its weapon is being reloaded, put away or readied (a
change of weapons under way): it does not jump then */
boolean h3_bots_weapon_busy(long unit_index);

/* whether an item lies under a floor nearer over it than a biped could
crouch under (Valhalla's weapons beside its flag platforms, under its edge):
no bot can pick it up; bots stood over it hopping for minutes */
boolean h3_bots_item_buried(long item_index);

/* a bot on foot at `position`: whether a ceiling hangs lower over it than a
standing biped's head (under a stair or a ramp), so it walks crouched */
boolean h3_bots_low_ceiling(long unit_index, real_point3d const *position);

/* ---------- a way out */

/* a bot on foot whose surface's region has no way to its goal - a pocket
the level's navigation does not join to the rest: the nearest place within
a few units on a surface of another region that does lead to the goal, that
a biped can step, drop or jump to, not in a kill volume, and that surface
(*out_surface_index). `surface_below` finds the navigation's surface under
a point and the ground there (mpbots.c's). FALSE: none */
/* whether a surface a bot stands on is in none of the navigation's regions
(the floor under The Pit's stair landings: no search starts there) */
boolean h3_bots_off_navigation(long surface_index);
boolean h3_bots_way_out(real_point3d const *position, long goal_surface_index, long now,
	long (*surface_below)(real_point3d const *point, real_point3d *ground), real_point3d *out, long *out_surface_index);

/* ---------- a goal on a vehicle's deck */

/* a bot (on foot at `position`) given an objective at `goal`: TRUE when the
goal lies on a big vehicle's deck (Sandtrap's flag and bomb stands, on its
Elephants), *board the level's ground beside the hull it boards from, its
way on over the deck to the goal kept for h3_bots_deck_walk. FALSE: not on
a deck (the bot's deck goal dropped) */
boolean h3_bots_deck_goal(long bot_index, real_point3d const *goal, real_point3d const *position, long now,
	real_point3d *board);
/* a bot on foot whose goal (`goal_point`) is the ground h3_bots_deck_goal
gave: TRUE when it is beside the hull there or on the deck - *direction the
way it walks on to the goal over the deck, *jump when the next step is
higher than a step, *arrived at the goal */
boolean h3_bots_deck_walk(long bot_index, real_point3d const *position, real_point3d const *goal_point, long now,
	real *direction, boolean *jump, boolean *arrived);

/* a vehicle as big as a base (an Elephant): its deck is boarded and its
turrets manned, but no bot drives it (off with the stands it carries) */
boolean h3_bots_vehicle_is_deck(long vehicle_index);

/* a bot on foot up on a vehicle's deck whose goal (`goal_point`) is not on
it - a carrier on the enemy's Elephant with the flag: TRUE with *direction
the way over the deck to its edge nearest the way to its goal, and off it
(*jump at a high edge) */
boolean h3_bots_deck_leave(long bot_index, real_point3d const *position, real_point3d const *goal_point, long now,
	real *direction, boolean *jump);

/* a bot that gave its goal up, stuck at `position` below its path's step
`step` (on `surface_index`): when the step is higher over it than a step
up and near, counted for that surface; the third time on a map (any bots)
the surface is closed to the bots' searches for the map (a stair too steep
for the biped to walk up: Valhalla's before one base, on the 360 files) */
void h3_bots_no_way_up(real_point3d const *position, real_point3d const *step, long surface_index, long now);

/* a stuck bot at `position` whose chest met `object_index` at `point`,
walking along `direction`: when the object is the level's instanced
geometry, counted for that place; the third time on a map (any bots) the
walkable surface just past its side, under it, is closed to the bots'
searches (a path that runs into an instance's side: Orbital's middle) */
void h3_bots_instance_in_way(long object_index, real_point3d const *point, real_vector3d const *direction,
	real_point3d const *position, long now, long (*surface_below)(real_point3d const *point, real_point3d *ground));

/* bot `bot_index` (its unit, where it is, whether it walks on foot this
tick): whether it has not moved at all for seconds as it walks (held fast:
it stands up and jumps) */
boolean h3_bots_wedged(long bot_index, long unit_index, real_point3d const *position, boolean walking, long now);

/* how near the foot of a ledge up a bot getting out of a pocket jumps (a
unit: from further out the jump fell short of the lip) */
#define H3_BOTS_LEDGE_JUMP_REACH 1.0f

/* (mpbots.c's minute report) this file's counts */
void h3_bots_report(long now);

#endif
