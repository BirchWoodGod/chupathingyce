/*
H2_VEHICLE_BOOST.C

port: Halo 2's Ghost boost on a Halo 2 level. Halo 2's vehicle tag (vehi
0x1D0..0x1E0, its unit's 'has boost' flag) gives a boost: peak power (the
Ghost 1.65: its speed and push that many times), rise power (0.1: seconds to
rise to it), peak time (300000: as long as it is held), fall power (0.2:
seconds to fall back) and dead time (0.1: seconds after a boost before the
next). Held with the throttle forward, the vehicle boosts. The boost
button, while driving a Ghost:
- PC keyboard: Left Shift (Halo 2's PC game's), or Left Ctrl / C (crouch);
- a gamepad: the left trigger (Halo 2's and Halo 3's on the Xbox; a driver
  throws no grenade: player_control.c) or the left stick click (crouch);
- the Vita: L (the left trigger as shipped) or D-pad down (crouch) - held,
  the crouch toggle let go while driving one (vita_pad.c).
Its speed: vehicles.c's speed
seek reaches peak power times its maximum speed, faster; while it boosts the
vehicle cannot fire (Halo 2's). The state is the game's (each unit update,
from the controls every machine has), so a network game's machines agree.
h2_vehicle_boost_value (0 none .. 1 full) is the vehicle's C in (vehicles.c's
mode 13): its glow panels' fade and Halo 2's boost attachments - the plasma
vent's flash and contrail, h2_effects.c - scale by it. HALO_H2_NO_BOOST: none.
*/

#include "cseries.h"
#include "game/game.h"
#include "game/players.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"

#include <stdlib.h>
#include <string.h>

/* ---------- constants */

enum
{
	H2VB_MAXIMUM_VEHICLES = 64
};

/* ---------- structures */

struct h2vb_kind
{
	char const *name;           /* the converted vehicle's tag */
	real peak_power, rise_seconds, peak_seconds, fall_seconds, dead_seconds;
};

/* (Halo 2's vehi 0x1D0..0x1E0: objects\vehicles\ghost\ghost) */
static struct h2vb_kind const h2vb_kinds[] =
{
	{ "h2\\vehicles\\ghost", 1.65f, 0.1f, 300000.0f, 0.2f, 0.1f },
};

/* ---------- globals */

static struct
{
	long scenario;
	boolean halo2;
	struct
	{
		long vehicle;
		short kind;
		real power;             /* 0 none .. 1 peak */
		long held_ticks;        /* how long it has boosted */
		long dead_until;        /* (game time) no boost before */
	} vehicles[H2VB_MAXIMUM_VEHICLES];
	volatile int local_driving;     /* (the input's: the local player drives a boosting vehicle) */
} h2vb = { NONE };

/* ---------- private code */

static void h2vb_level(void)
{
	char const *name;
	long i;

	if (h2vb.scenario == global_scenario_index)
		return;
	h2vb.scenario = global_scenario_index;
	name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : "";
	h2vb.halo2 = name && !strncmp(name, "h2\\", 3) && !getenv("HALO_H2_NO_BOOST");
	for (i = 0; i < H2VB_MAXIMUM_VEHICLES; i++)
		h2vb.vehicles[i].vehicle = NONE;
}

static short h2vb_kind_of(long definition_index)
{
	char const *name = tag_get_name(definition_index);
	short k;

	for (k = 0; k < (short)NUMBEROF(h2vb_kinds); k++)
	{
		if (!strcmp(name, h2vb_kinds[k].name))
			return k;
	}
	return NONE;
}

/* the vehicle's slot; NONE if it has no boost (made when create) */
static long h2vb_slot(long vehicle_index, boolean create)
{
	struct object_datum *object = object_try_and_get(vehicle_index);
	long i, free_slot = NONE;
	short kind;

	if (!object)
		return NONE;
	for (i = 0; i < H2VB_MAXIMUM_VEHICLES; i++)
	{
		if (h2vb.vehicles[i].vehicle == vehicle_index)
			return i;
		if (free_slot == NONE && (h2vb.vehicles[i].vehicle == NONE || !object_try_and_get(h2vb.vehicles[i].vehicle)))
			free_slot = i;
	}
	if (!create || free_slot == NONE || (kind = h2vb_kind_of(object->definition_index)) == NONE)
		return NONE;
	csmemset(&h2vb.vehicles[free_slot], 0, sizeof(h2vb.vehicles[free_slot]));
	h2vb.vehicles[free_slot].vehicle = vehicle_index;
	h2vb.vehicles[free_slot].kind = kind;
	h2vb.vehicles[free_slot].dead_until = NONE;
	return free_slot;
}

/* ---------- public code */

/* (units.c, each unit's update) a boosting vehicle's power from its
driver's controls; its triggers let go while it boosts */
void h2_vehicle_boost_update(long unit_index)
{
	struct unit_datum *unit;
	struct h2vb_kind const *kind;
	long slot, now = game_time_get();
	boolean held;
	real step;

	h2vb_level();
	if (!h2vb.halo2)
		return;
	unit = (struct unit_datum *)object_try_and_get(unit_index);
	if (!unit || unit->object.type != _object_type_vehicle || (slot = h2vb_slot(unit_index, TRUE)) == NONE)
		return;
	kind = &h2vb_kinds[h2vb.vehicles[slot].kind];
	held = unit->unit.driver_object_index != NONE && TEST_FLAG(unit->unit.control_flags, _unit_control_crouch_modifier_bit) &&
		unit->unit.throttle.i > 0.1f && unit->object.body_vitality > 0.0f &&
		(h2vb.vehicles[slot].dead_until == NONE || now >= h2vb.vehicles[slot].dead_until) &&
		h2vb.vehicles[slot].held_ticks < (long)(kind->peak_seconds * TICKS_PER_SECOND);
	if (held)
	{
		step = kind->rise_seconds > 0.0f ? 1.0f / (kind->rise_seconds * TICKS_PER_SECOND) : 1.0f;
		h2vb.vehicles[slot].power = MIN(1.0f, h2vb.vehicles[slot].power + step);
		h2vb.vehicles[slot].held_ticks++;
	}
	else
	{
		/* (let go: falling, then its dead time) */
		if (h2vb.vehicles[slot].held_ticks > 0)
			h2vb.vehicles[slot].dead_until = now + (long)(kind->dead_seconds * TICKS_PER_SECOND + 0.5f);
		h2vb.vehicles[slot].held_ticks = 0;
		step = kind->fall_seconds > 0.0f ? 1.0f / (kind->fall_seconds * TICKS_PER_SECOND) : 1.0f;
		h2vb.vehicles[slot].power = MAX(0.0f, h2vb.vehicles[slot].power - step);
	}
	/* (no firing while it boosts) */
	if (h2vb.vehicles[slot].power > 0.0f)
	{
		SET_FLAG(unit->unit.control_flags, _unit_control_weapon_primary_trigger_bit, FALSE);
		SET_FLAG(unit->unit.control_flags, _unit_control_weapon_secondary_trigger_bit, FALSE);
	}
	if (getenv("HALO_H2_BOOST_LOG") && (now % 15) == 0 && unit->unit.driver_object_index != NONE)
		platform_log("h2 boost: %08lx power %.2f speed %.4f (a tick's), controls %08lx throttle %.2f, driver's %08lx",
			(unsigned long)unit_index, h2vb.vehicles[slot].power, magnitude3d(&unit->object.translational_velocity),
			(unsigned long)unit->unit.control_flags, unit->unit.throttle.i,
			object_try_and_get(unit->unit.driver_object_index) ?
			(unsigned long)((struct unit_datum *)object_get(unit->unit.driver_object_index))->unit.control_flags : 0UL);
}

/* (vehicles.c's speed seek) how many times its maximum speed and push the
vehicle has: 1 not boosting, the peak power at full boost */
real h2_vehicle_boost_scale(long vehicle_index)
{
	long slot;

	if (!h2vb.halo2 || h2vb.scenario != global_scenario_index || (slot = h2vb_slot(vehicle_index, FALSE)) == NONE)
		return 1.0f;
	return 1.0f + (h2vb_kinds[h2vb.vehicles[slot].kind].peak_power - 1.0f) * h2vb.vehicles[slot].power;
}

/* (vehicles.c, player_control.c) whether the vehicle boosts (its driver's
crouch its boost: not its hover lowered; the Xbox's crouch at full stick
ignored, not this one's) */
boolean h2_vehicle_boost_capable(long vehicle_index)
{
	struct object_datum *object;

	h2vb_level();
	return h2vb.halo2 && vehicle_index != NONE && (object = object_try_and_get(vehicle_index)) != NULL &&
		object->object.type == _object_type_vehicle && h2vb_kind_of(object->definition_index) != NONE;
}

/* (effects, sounds) the vehicle's boost: 0 none .. 1 full */
real h2_vehicle_boost_value(long vehicle_index)
{
	long slot;

	/* (a test's: HALO_H2_BOOST_SHOW 0..1 the glow's power whatever the driver does) */
	if (getenv("HALO_H2_BOOST_SHOW"))
		return (real)atof(getenv("HALO_H2_BOOST_SHOW"));
	if (!h2vb.halo2 || h2vb.scenario != global_scenario_index || (slot = h2vb_slot(vehicle_index, FALSE)) == NONE)
		return 0.0f;
	return h2vb.vehicles[slot].power;
}

/* (the input, xinput_sdl.c) whether the local player drives a vehicle that
boosts: Left Shift is its boost then */
int h2_vehicle_boost_local_driving(void)
{
	return h2vb.local_driving;
}

/* (units.c, each unit's update, the local player's) whether it drives a
boosting vehicle */
void h2_vehicle_boost_local_update(long unit_index)
{
	struct unit_datum *unit = (struct unit_datum *)object_try_and_get(unit_index);
	struct object_datum *parent;
	long player_index;

	if (!unit || unit->object.type != _object_type_biped || (player_index = unit->unit.player_index) == NONE ||
		local_player_get_player_index(0) != player_index)
	{
		return;
	}
	parent = unit->object.parent_object_index != NONE ? object_try_and_get(unit->object.parent_object_index) : NULL;
	h2vb.local_driving = h2vb.halo2 && parent && parent->object.type == _object_type_vehicle &&
		((struct unit_datum *)parent)->unit.driver_object_index == unit_index && h2vb_kind_of(parent->definition_index) != NONE;
}
