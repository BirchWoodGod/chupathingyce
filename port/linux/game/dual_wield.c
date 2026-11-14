/*
DUAL_WIELD.C

port: Halo 2's dual wielding (source/units/dual_wield.h says what). The
left weapon is attached to the unit's "left hand" marker and kept here (by
the unit's absolute index, the unit's datum index beside it: an entry of a
unit since gone is not its successor's); it is not one of the unit's weapon
slots (it does not count toward the two a unit carries, as in Halo 2).
Halo 2's rules: held with a weapon that can be dual wielded only, picked up
by holding the weapon switch button over another, dropped by pressing it
(the switch then goes on to the weapon on the back), and dropped when the
unit dies, its right weapon is changed or the unit melees (Halo 2's
graphs' dual class has no melee: the right weapon strikes alone); its
trigger is the grenade trigger, and no grenades are thrown while it is
held.

Its third-person animations: Halo 2's left overlays (units.c's
unit_h2_left_weapon_state_change). Not yet: a network client's view of it (a host's game only: the left weapon is not
sent), bots taking one.
*/

#define DUAL_WIELD_C /* (dual_wield.h: this file calls its own functions) */
#include "cseries.h"
#include "units/dual_wield.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "game/players.h"
#include "items/items.h"
#include "items/weapon_definitions.h"
#include "items/weapons.h"
#include "objects/objects.h"
#include "units/units.h"
#include "units/bipeds.h"

#include <stdlib.h>
#include <string.h>

/* ---------- constants */

enum
{
	DUAL_WIELD_MAXIMUM_UNITS = HALO_PORT_MAXIMUM_OBJECTS_PER_MAP,
	DUAL_WIELD_MAXIMUM_PLAYERS = 16,
	DUAL_WIELD_MAXIMUM_LOCAL_PLAYERS = 4,
};

/* ---------- macros */

#define unit_get_current_weapon_index(unit_index) unit_inventory_get_weapon((unit_index), unit_get((unit_index))->unit.current_weapon_index)

/* ---------- prototypes */

/* network_game_globals.c's: a distributed game's client (the host decides
pickups and drops) */
boolean network_game_distributed_client(void);
/* bots.c's */
int bots_player_is_bot(long player_index);
/* units.c's: an item the unit holds thrown down */
void unit_drop_weapon_item(long unit_index, long item_index);
void player_control_unzoom(long unit_index);

/* ---------- globals */

static struct
{
	long unit_index;
	long weapon_index;
	/* (Halo 2's reload, one hand at a time: the left weapon's asked for and
	waiting for the right one's to end) */
	boolean reload_pending;
} dual_wield_units[DUAL_WIELD_MAXIMUM_UNITS];
/* (perf/ce-floor-2, dual_wield.h) a left weapon was ever given: until then
no unit has one */
int dual_wield_units_ever;

static struct
{
	long weapon_index;
	long game_time;
} dual_wield_candidates[DUAL_WIELD_MAXIMUM_PLAYERS];

/* (a unit's hands' last shots, the right's [0] and left's [1]: their game
ticks, Halo 2's unit +0x1fa / +0x1fb counters - set to 0.3 seconds a shot,
one less a tick -, for dual_wield_error_scale) */
static struct
{
	long unit_index;
	long fired_at[2];
} dual_wield_shots[DUAL_WIELD_MAXIMUM_UNITS];

/* (the switch button: held through a weapon that can be taken, and taken) */
static struct
{
	boolean waiting;
	boolean taken;
} dual_wield_buttons[DUAL_WIELD_MAXIMUM_LOCAL_PLAYERS];

/* ---------- private code */

static boolean dual_wield_log(void)
{
	static int on = -1;

	if (on < 0)
		on = getenv("HALO_LOG_DUAL_WIELD") != NULL;
	return on > 0;
}

static boolean dual_wield_definition_pairs(long definition_index)
{
	struct weapon_definition *definition = definition_index != NONE ? weapon_definition_get(definition_index) : NULL;

	return definition && TEST_FLAG(definition->weapon.flags, _weapon_can_be_dual_wielded_bit);
}

/* ---------- public code */

void dual_wield_reset(void)
{
	long i;

	memset(dual_wield_units, 0, sizeof(dual_wield_units));
	for (i = 0; i < DUAL_WIELD_MAXIMUM_UNITS; i++)
		dual_wield_units[i].unit_index = dual_wield_units[i].weapon_index = NONE;
	for (i = 0; i < DUAL_WIELD_MAXIMUM_PLAYERS; i++)
		dual_wield_candidates[i].weapon_index = NONE;
	for (i = 0; i < DUAL_WIELD_MAXIMUM_UNITS; i++)
		dual_wield_shots[i].unit_index = NONE;
	memset(dual_wield_buttons, 0, sizeof(dual_wield_buttons));
}

long dual_wield_left_weapon(long unit_index)
{
	long absolute_index, weapon_index;
	struct weapon_datum *weapon;

	if (unit_index == NONE)
		return NONE;
	absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index);
	if (absolute_index >= DUAL_WIELD_MAXIMUM_UNITS || dual_wield_units[absolute_index].unit_index != unit_index)
		return NONE;
	/* (the render thread asks too: read once) */
	weapon_index = *(volatile long *)&dual_wield_units[absolute_index].weapon_index;
	weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;
	if (!weapon || weapon->object.parent_object_index != unit_index)
		return NONE;
	return weapon_index;
}

boolean dual_wield_weapon_pairs(long weapon_index)
{
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;

	return weapon && dual_wield_definition_pairs(weapon->definition_index);
}

boolean dual_wield_weapon_is_dual(long weapon_index)
{
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;

	return weapon && weapon->object.parent_object_index != NONE && dual_wield_left_weapon(weapon->object.parent_object_index) != NONE;
}

/* Halo 2's counters' 0.3 seconds, in ticks (unit_action_round: rounded) */
static long dual_wield_shot_ticks(void)
{
	return (long)((real)TICKS_PER_SECOND * 0.3f + 0.5f);
}

void dual_wield_note_fired(long weapon_index)
{
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;
	long unit_index = weapon ? weapon->object.parent_object_index : NONE;
	long absolute_index;
	int hand;

	/* (a local player's unit's, as Halo 2's: function_ee680 sets them for
	a local player's first-person weapon alone) */
	if (unit_index == NONE || !object_try_and_get_and_verify_type(unit_index, _object_mask_unit) ||
		unit_get_local_player_index(unit_index) == NONE)
	{
		return;
	}
	absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index);
	if (absolute_index < 0 || absolute_index >= DUAL_WIELD_MAXIMUM_UNITS)
		return;
	if (dual_wield_shots[absolute_index].unit_index != unit_index)
	{
		dual_wield_shots[absolute_index].unit_index = unit_index;
		dual_wield_shots[absolute_index].fired_at[0] = dual_wield_shots[absolute_index].fired_at[1] = NONE;
	}
	hand = dual_wield_left_weapon(unit_index) == weapon_index ? 1 : 0;
	dual_wield_shots[absolute_index].fired_at[hand] = game_time_get();
}

real dual_wield_error_scale(long weapon_index, unsigned long h2_flags)
{
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;
	long unit_index = weapon ? weapon->object.parent_object_index : NONE;
	long absolute_index, fired_at, counter;
	real scale;

	if (h2_flags & (1UL << 27))
		return dual_wield_weapon_is_dual(weapon_index) ? 1.0f : 0.0f;
	/* (function_d1490: no unit, 1) */
	if (unit_index == NONE)
		return 1.0f;
	absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index);
	if (absolute_index < 0 || absolute_index >= DUAL_WIELD_MAXIMUM_UNITS || dual_wield_shots[absolute_index].unit_index != unit_index)
		return 0.0f;
	/* (the right weapon - the unit's current - by the left hand's counter,
	any other by the right hand's) */
	fired_at = dual_wield_shots[absolute_index].fired_at[dual_wield_left_weapon(unit_index) == weapon_index ? 0 : 1];
	if (fired_at == NONE)
		return 0.0f;
	counter = dual_wield_shot_ticks() - (game_time_get() - fired_at);
	if (counter <= 0)
		return 0.0f;
	scale = (real)counter * (1.0f / (real)TICKS_PER_SECOND) * (10.0f / 3.0f);
	return scale > 1.0f ? 1.0f : scale;
}

boolean dual_wield_can_pick_up(long unit_index, long weapon_index)
{
	struct unit_datum *unit = unit_index != NONE ? unit_try_and_get(unit_index) : NULL;
	struct weapon_datum *weapon = weapon_index != NONE ? weapon_try_and_get(weapon_index) : NULL;
	long current_weapon_index;

	if (!unit || !weapon || unit->object.type != _object_type_biped || unit->object.parent_object_index != NONE ||
		/* (a Halo 2 level's weapon on a rack: taken off it, dual_wield_pick_up) */
		(!item_port_on_rack(weapon_index) &&
			(weapon->object.parent_object_index != NONE || !TEST_FLAG(weapon->object.flags, _object_connected_to_map_bit))) ||
		dual_wield_left_weapon(unit_index) != NONE ||
		unit->unit.current_weapon_index == NONE || unit->unit.current_weapon_index != unit->unit.desired_weapon_index)
	{
		return FALSE;
	}
	current_weapon_index = unit_get_current_weapon_index(unit_index);
	return current_weapon_index != NONE && current_weapon_index != weapon_index &&
		dual_wield_weapon_pairs(current_weapon_index) && dual_wield_weapon_pairs(weapon_index) &&
		unit_can_use_weapon(unit_index, weapon_index);
}

boolean dual_wield_pick_up(long unit_index, long weapon_index)
{
	long absolute_index;

	if (!dual_wield_can_pick_up(unit_index, weapon_index) || !game_engine_picking_up(unit_index, weapon_index))
		return FALSE;
	absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index);
	if (absolute_index >= DUAL_WIELD_MAXIMUM_UNITS)
		return FALSE;
	item_port_take_off_rack(weapon_index);
	/* (as unit_ready_desired_weapon readies one, in the left hand) */
	item_in_unit_inventory(weapon_index, unit_index);
	object_set_visibility(weapon_index, TRUE);
	object_attach_to_marker(unit_index, "left hand", weapon_index, "");
	/* (held before it is readied: its ready is the left hand's, units.c) */
	dual_wield_units[absolute_index].weapon_index = weapon_index;
	dual_wield_units[absolute_index].unit_index = unit_index;
	dual_wield_units_ever = 1;
	dual_wield_units[absolute_index].reload_pending = FALSE;
	weapon_ready(weapon_index);
	player_control_unzoom(unit_index);
	if (dual_wield_log())
		platform_log("dual wield: unit %08lx took %s in its left hand", (unsigned long)unit_index,
			tag_get_name(weapon_get(weapon_index)->definition_index));
	return TRUE;
}

boolean dual_wield_give_left(long unit_index, long weapon_index)
{
	long absolute_index;

	if (unit_index == NONE || weapon_index == NONE || !unit_try_and_get(unit_index) || !weapon_try_and_get(weapon_index) ||
		dual_wield_left_weapon(unit_index) != NONE)
	{
		return FALSE;
	}
	absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index);
	if (absolute_index >= DUAL_WIELD_MAXIMUM_UNITS)
		return FALSE;
	/* (as dual_wield_pick_up has it, without the game's rules for a pickup) */
	item_in_unit_inventory(weapon_index, unit_index);
	object_set_visibility(weapon_index, TRUE);
	object_attach_to_marker(unit_index, "left hand", weapon_index, "");
	dual_wield_units[absolute_index].weapon_index = weapon_index;
	dual_wield_units[absolute_index].unit_index = unit_index;
	dual_wield_units_ever = 1;
	dual_wield_units[absolute_index].reload_pending = FALSE;
	weapon_ready(weapon_index);
	if (dual_wield_log())
		platform_log("dual wield: unit %08lx was given %s in its left hand", (unsigned long)unit_index,
			tag_get_name(weapon_get(weapon_index)->definition_index));
	return TRUE;
}

void dual_wield_drop_left(long unit_index)
{
	long weapon_index = dual_wield_left_weapon(unit_index);

	if (weapon_index == NONE)
		return;
	/* (a client: only let go; the host drops it and says where it is) */
	if (network_game_distributed_client())
	{
		dual_wield_network_set(unit_index, NONE);
		return;
	}
	dual_wield_units[DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index)].unit_index = NONE;
	dual_wield_units[DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index)].weapon_index = NONE;
	object_set_visibility(weapon_index, TRUE);
	unit_drop_weapon_item(unit_index, weapon_index);
	if (dual_wield_log())
	{
		struct weapon_datum *dropped = weapon_try_and_get(weapon_index);

		platform_log("dual wield: unit %08lx dropped its left weapon %08lx (%s, rounds %d/%d, on the ground: %s), its right weapon %08lx stays",
			(unsigned long)unit_index, (unsigned long)weapon_index, dropped ? tag_get_name(dropped->definition_index) : "gone",
			dropped ? (int)dropped->weapon.magazines[0].rounds_loaded : 0, dropped ? (int)dropped->weapon.magazines[0].rounds_total : 0,
			dropped && dropped->object.parent_object_index == NONE ? "yes" : "no", (unsigned long)unit_get_current_weapon_index(unit_index));
	}
	if (weapon_try_and_get(weapon_index) && !weapon_can_be_fired(weapon_index))
		object_delete(weapon_index);
}

void dual_wield_delete_left(long unit_index)
{
	long weapon_index = dual_wield_left_weapon(unit_index);

	if (weapon_index == NONE)
		return;
	if (network_game_distributed_client())
	{
		dual_wield_network_set(unit_index, NONE);
		return;
	}
	dual_wield_units[DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index)].unit_index = NONE;
	dual_wield_units[DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index)].weapon_index = NONE;
	object_delete(weapon_index);
}

void dual_wield_unit_update(long unit_index)
{
	struct unit_datum *unit = unit_get(unit_index);
	long weapon_index = dual_wield_left_weapon(unit_index);
	long current_weapon_index;
	word flags = 0;
	boolean trigger;

	if (weapon_index == NONE)
		return;
	/* (in a vehicle's seat: out of sight, its trigger let go) */
	if (unit->object.parent_object_index != NONE)
	{
		object_set_visibility(weapon_index, FALSE);
		weapon_owner_update(weapon_index, FLAG(_weapon_control_user_switching_weapons_bit), 0.0f);
		return;
	}
	if (TEST_FLAG(object_get(weapon_index)->object.flags, _object_invisible_bit))
		object_set_visibility(weapon_index, TRUE);
	/* (its pair gone: the right weapon changed, put away, one that cannot be
	dual wielded) */
	current_weapon_index = unit_get_current_weapon_index(unit_index);
	if ((current_weapon_index == NONE || unit->unit.current_weapon_index != unit->unit.desired_weapon_index ||
		!dual_wield_weapon_pairs(current_weapon_index)) && !network_game_distributed_client())
	{
		if (dual_wield_log())
			platform_log("dual wield: unit %08lx's right weapon %08lx (slot %d, desired %d) does not pair", (unsigned long)unit_index,
				(unsigned long)current_weapon_index, (int)unit->unit.current_weapon_index, (int)unit->unit.desired_weapon_index);
		dual_wield_drop_left(unit_index);
		return;
	}
	/* (a melee: Halo 2's left weapon dropped first - its graphs' dual class
	has no melee and no grenade throw; the right weapon strikes alone, as it
	would held alone. The melee button is the use-equipment control) */
	if (TEST_FLAG(unit->unit.control_flags, _unit_control_use_equipment_bit) && unit->object.type == _object_type_biped &&
		!network_game_distributed_client() && !getenv("HALO_DUAL_WIELD_KEEP_ON_MELEE"))
	{
		if (dual_wield_log())
			platform_log("dual wield: unit %08lx melees: its left weapon dropped", (unsigned long)unit_index);
		dual_wield_drop_left(unit_index);
		return;
	}
	trigger = TEST_FLAG(unit->unit.control_flags, _unit_control_throw_grenade_bit);
	/* (a bot fires both as one) */
	if (unit->unit.player_index != NONE && bots_player_is_bot(unit->unit.player_index) &&
		TEST_FLAG(unit->unit.control_flags, _unit_control_weapon_primary_trigger_bit))
	{
		trigger = TRUE;
	}
	if (trigger)
		SET_FLAG(flags, _weapon_control_primary_trigger_bit, TRUE);
	/* (the reload: Halo 2's one hand at a time - the right weapon's first,
	then the left one's, the left one's asked for kept until the right one
	has reloaded) */
	{
		struct weapon_datum *right = weapon_try_and_get(current_weapon_index);
		boolean right_reloading = right && right->weapon.state >= _weapon_state_primary_reload &&
			right->weapon.state <= _weapon_state_secondary_reload;
		long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index);

		if (TEST_FLAG(unit->unit.control_flags, _unit_control_weapon_reload_bit))
			dual_wield_units[absolute_index].reload_pending = TRUE;
		if (dual_wield_units[absolute_index].reload_pending && !right_reloading)
		{
			SET_FLAG(flags, _weapon_control_reload_bit, TRUE);
			dual_wield_units[absolute_index].reload_pending = FALSE;
		}
	}
	if (unit->object.type == _object_type_biped && ((struct biped_datum *)unit)->biped.player_melee_ticks > 0)
		SET_FLAG(flags, _weapon_control_user_busy_bit, TRUE);
	weapon_owner_update(weapon_index, flags, trigger ? 1.0f : 0.0f);
	if (dual_wield_log() && trigger)
	{
		struct weapon_datum *weapon = weapon_get(weapon_index);

		platform_log("dual wield: unit %08lx left trigger, rounds %d/%d", (unsigned long)unit_index,
			(int)weapon->weapon.magazines[0].rounds_loaded, (int)weapon->weapon.magazines[0].rounds_total);
	}
}

void dual_wield_network_set(long unit_index, long weapon_index)
{
	long absolute_index = unit_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(unit_index) : NONE;
	long held = dual_wield_left_weapon(unit_index);

	if (absolute_index == NONE || absolute_index >= DUAL_WIELD_MAXIMUM_UNITS || held == weapon_index)
		return;
	/* (the one held let go: the host's word on it - where it lies - follows) */
	if (held != NONE)
	{
		object_detach(held);
		item_in_unit_inventory(held, NONE);
		dual_wield_units[absolute_index].unit_index = NONE;
		dual_wield_units[absolute_index].weapon_index = NONE;
	}
	if (weapon_index != NONE && weapon_try_and_get(weapon_index))
	{
		item_in_unit_inventory(weapon_index, unit_index);
		object_set_visibility(weapon_index, TRUE);
		object_attach_to_marker(unit_index, "left hand", weapon_index, "");
		dual_wield_units[absolute_index].weapon_index = weapon_index;
		dual_wield_units[absolute_index].unit_index = unit_index;
		dual_wield_units_ever = 1; /* (perf/ce-floor-3: a client's left weapon is one given too - dual_wield.h) */
		dual_wield_units[absolute_index].reload_pending = FALSE;
	}
}

void dual_wield_set_candidate(long player_index, long weapon_index)
{
	long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index);

	if (dual_wield_log() && (game_time_get() % 30) == 0)
		platform_log("dual wield: player %ld could take %08lx", absolute_index, (unsigned long)weapon_index);
	if (absolute_index < DUAL_WIELD_MAXIMUM_PLAYERS)
	{
		dual_wield_candidates[absolute_index].weapon_index = weapon_index;
		dual_wield_candidates[absolute_index].game_time = game_time_get();
	}
}

long dual_wield_candidate(long player_index)
{
	long absolute_index = player_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) : NONE;
	struct player_datum *player;

	if (absolute_index == NONE || absolute_index >= DUAL_WIELD_MAXIMUM_PLAYERS ||
		dual_wield_candidates[absolute_index].weapon_index == NONE ||
		game_time_get() - dual_wield_candidates[absolute_index].game_time > 1)
	{
		return NONE;
	}
	player = player_get(player_index);
	return dual_wield_can_pick_up(player->unit_index, dual_wield_candidates[absolute_index].weapon_index) ?
		dual_wield_candidates[absolute_index].weapon_index : NONE;
}

void dual_wield_switch_button(long player_index, short local_player_index, long ticks, long hold_ticks,
	boolean *rotate, boolean *pick_up)
{
	boolean candidate = dual_wield_candidate(player_index) != NONE;

	*rotate = FALSE;
	*pick_up = FALSE;
	if (local_player_index < 0 || local_player_index >= DUAL_WIELD_MAXIMUM_LOCAL_PLAYERS)
	{
		*rotate = ticks == 1;
		return;
	}
	if (ticks == 0)
	{
		/* (released before it was held long enough: the switch it waited
		with) */
		if (dual_wield_buttons[local_player_index].waiting && !dual_wield_buttons[local_player_index].taken)
			*rotate = TRUE;
		dual_wield_buttons[local_player_index].waiting = FALSE;
		dual_wield_buttons[local_player_index].taken = FALSE;
		return;
	}
	if (ticks == 1)
	{
		dual_wield_buttons[local_player_index].taken = FALSE;
		dual_wield_buttons[local_player_index].waiting = candidate;
		if (!candidate)
			*rotate = TRUE;
		return;
	}
	if (dual_wield_buttons[local_player_index].waiting && !dual_wield_buttons[local_player_index].taken && ticks >= hold_ticks)
	{
		if (candidate)
			*pick_up = TRUE;
		else
			*rotate = TRUE;
		dual_wield_buttons[local_player_index].taken = TRUE;
	}
}
