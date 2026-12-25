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
where it went.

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
turned, the share of the rounds that hit. The aim's delay follows the Halo 2
bots' rule (h2_bots.c on the Halo 2 bots' branch), with Halo 3's own values.

HALO_H3_BOTS=0: none of these rules (the bots as before), to compare.
*/

#include "cseries.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "objects/objects.h"

#include "h3_bots.h"

#include <stdlib.h>

boolean halo3_mode_active(void);

/* ---------- constants */

/* the sights of its target a bot keeps: one a tick, this many ticks back;
and how many bots keep them (mpbots.c's MAXIMUM_BOTS is 15) */
#define H3_BOTS_SIGHTS 32
#define H3_BOTS_TRACKS 16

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
		h3_bots_track_clear(&h3_bots_tracks[k]);
}

boolean h3_bots_carrier_holds_fire(void)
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
