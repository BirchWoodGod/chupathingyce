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
on the level's): a floor that near is searched from as it stands.

HALO_H3_BOTS=0: none of these rules (the bots as before), to compare.
*/

#include "cseries.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "objects/objects.h"
#include "physics/collisions.h"

#include "ai_nav.h"
#include "h3_bots.h"

#include <math.h>
#include <stdlib.h>

boolean halo3_mode_active(void);
/* (game_engine.c's, h2_territories.c's) */
long game_engine_port_player_goals(long player_index, real_point3d *positions, long maximum);
boolean territories_active(void);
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

/* ---------- definitions */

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
static long h3_bots_footing_kept, h3_bots_jumps_kept, h3_bots_ways_out, h3_bots_fire_held;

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
	}
	h3_bots_footing_kept = 0;
	h3_bots_jumps_kept = 0;
	h3_bots_ways_out = 0;
	h3_bots_fire_held = 0;
}

void h3_bots_report(long now)
{
	if (h3_bots_active())
		platform_log("mpbots: halo 3 at tick %ld: off-path moves turned or stood for want of ground %ld, jumps held %ld, "
			"ways out of a pocket %ld, ticks of fire held for a team-mate in the line %ld", now, h3_bots_footing_kept,
			h3_bots_jumps_kept, h3_bots_ways_out, h3_bots_fire_held);
}

boolean h3_bots_carrier_holds_fire(void)
{
	return h3_bots_active();
}

boolean h3_bots_carrier_goes_on(void)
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
	unsigned long flags = FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | FLAG(_collision_test_objects_scenery_bit) |
		FLAG(_collision_test_objects_machines_bit);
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
		return TRUE;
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

boolean h3_bots_way_out(real_point3d const *position, long goal_surface_index, long now,
	long (*surface_below)(real_point3d const *point, real_point3d *ground), real_point3d *out, long *out_surface_index)
{
	/* (the rings looked at, nearest first, and how many places on each; a
	biped steps or jumps up 1.2 at most and drops 5.4 unharmed: ai_nav.c) */
	static real const radii[] = { 0.8f, 1.4f, 2.0f, 2.8f, 3.6f };
	long const places = 16;
	long own, ring, k;

	if (!h3_bots_active() || !surface_below || goal_surface_index == NONE)
		return FALSE;
	own = ai_nav_region(surface_below(position, NULL));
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
			if (surface_index == NONE || ground.z > position->z + 1.15f || ground.z < position->z - 4.0f)
				continue;
			region = ai_nav_region(surface_index);
			if (region == NONE || region == own || !ai_nav_reachable(surface_index, goal_surface_index, now))
				continue;
			standing = ground;
			standing.z += 0.3f;
			if (h3_kill_volumes_hold(&standing))
				continue;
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
