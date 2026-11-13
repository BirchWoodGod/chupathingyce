/*
DEVICE_MACHINES.C

symbols in this file:
00084100 0010:
	_machines_initialize (0000)
00084110 0010:
	_machines_dispose (0000)
00084120 0010:
	_machines_initialize_for_new_map (0000)
00084130 0010:
	_machines_dispose_from_old_map (0000)
00084140 0080:
	_machine_place (0000)
000841C0 0080:
	_machine_new (0000)
00084240 0010:
	_machine_delete (0000)
00084250 0030:
	_machine_bumped (0000)
00084280 0050:
	_machine_try_to_open_with_damage (0000)
000842D0 0400:
	_machine_update (0000)
*/

/* ---------- headers */

#include "cseries.h"

#include "device_machines.h"
#include "game/game.h"
#include "memory/data.h"
#include "units/bipeds.h"
#include "units/unit_definitions.h"
#ifdef HALO_LINUX
#include "game/players.h"
#include "network_wire.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../../port/linux/game/h2_rules.h" /* (perf/ce-floor-2) h2_rules_level_fast */
#endif
#ifdef HALO_LINUX
/* port/linux/game/network_coop.c: a group's value changed (the co-op host lists the groups again) */
void network_coop_note_device_group(short group_index);
/* (network_coop.c) the game time a network game's machines agree on */
long network_shared_game_time(void);
boolean h2_rules_level(void);
#endif

/* ---------- constants */

enum
{
	_machine_type_door = 0,
	_machine_type_platform = 2,
};

enum
{
	_device_position_changed_bit = 2,
};

enum
{
	_object_function2_active_bit = 2,
	_object_runtime_unit_cannot_open_doors_automatically_bit = 14,
};

/* ---------- macros */

/* ---------- structures */

struct device_group_datum
{
	short identifier;
	word pad;
	real actual_value;
};

/* ---------- prototypes */

boolean game_team_is_enemy(
	short team_index0,
	short team_index1);
/* ---------- globals */

/* ---------- public code */

void machines_initialize(
	void)
{
	return;
}

void machines_dispose(
	void)
{
	return;
}

void machines_initialize_for_new_map(
	void)
{
	return;
}

void machines_dispose_from_old_map(
	void)
{
	return;
}

void machine_place(
	long machine_index,
	struct scenario_machine_datum *scenario_machine)
{
	struct machine_datum *machine = machine_get(machine_index);

	device_add_scenario_information(machine_index, &scenario_machine->device);
	if (TEST_FLAG(scenario_machine->flags, _machine_does_not_operate_automatically_bit))
	{
		machine->machine.flags |= FLAG(_machine_does_not_operate_automatically_bit);
	}
	if (TEST_FLAG(scenario_machine->flags, _machine_one_sided_bit))
	{
		machine->machine.flags |= FLAG(_machine_one_sided_bit);
	}
	if (TEST_FLAG(scenario_machine->flags, _machine_never_appears_locked_bit))
	{
		machine->machine.flags |= FLAG(_machine_never_appears_locked_bit);
	}
	if (TEST_FLAG(scenario_machine->flags, _machine_opened_by_melee_attack_bit))
	{
		machine->machine.flags |= FLAG(_machine_opened_by_melee_attack_bit);
	}
#ifdef HALO_LINUX
	/* port: Halo 2's "does not close automatically" placement flag
	(h2_objanim.c writes it as bit 4): a door-type machine a script opens
	stays open - Cairo Station's gun racks */
	if (TEST_FLAG(scenario_machine->flags, _machine_does_not_close_automatically_bit))
	{
		machine->machine.flags |= FLAG(_machine_does_not_close_automatically_bit);
	}
	if (TEST_FLAG(scenario_machine->flags, _machine_one_sided_for_player_bit))
	{
		machine->machine.flags |= FLAG(_machine_one_sided_for_player_bit);
	}
	device_h2_placement_scale(machine_index, scenario_machine);
#endif

	return;
}

boolean machine_new(
	long machine_index)
{
	struct machine_datum *machine = machine_get(machine_index);
	struct machine_definition *definition = machine_definition_get(machine->definition_index);

	machine->object.flags |= FLAG(13);
	if (TEST_FLAG(definition->machine.flags, _machine_is_elevator_bit))
	{
		machine->object.flags |= FLAG(14);
	}
	else
	{
		machine->object.flags &= ~FLAG(14);
	}

	if (TEST_FLAG(definition->machine.flags, _machine_is_elevator_bit))
	{
		machine->object.flags |= FLAG(15);
	}
	else
	{
		machine->object.flags &= ~FLAG(15);
	}

	return TRUE;
}

void machine_delete(
	long machine_index)
{
	return;
}

void machine_bumped(
	long machine_index,
	long biped_index)
{
	struct machine_datum *machine = machine_get(machine_index);

	machine_definition_get(machine->definition_index);

	return;
}

void machine_try_to_open_with_damage(
	long machine_index)
{
	struct machine_datum *machine = machine_get(machine_index);

	machine_definition_get(machine->definition_index);
	if (TEST_FLAG(machine->machine.flags, _machine_opened_by_melee_attack_bit))
	{
		device_set_actual_position(machine_index, 1.0f);
	}

	return;
}

#ifdef HALO_LINUX
/* (port) a Halo 2 level's gear (a powered platform: its position's turn
from a time, machine_update) */
static struct machine_datum *machine_port_gear(
	long object_index)
{
	struct machine_datum *machine = object_index != NONE && h2_rules_level_fast() ?
		(struct machine_datum *)object_try_and_get_and_verify_type(object_index, _object_mask_machine) : NULL;
	struct machine_definition *definition = machine ? machine_definition_get(machine->definition_index) : NULL;

	if (!definition || definition->machine.type != _machine_type_platform ||
		!(definition->device.runtime_maximum_powered_position_velocity > 0.0f))
	{
		return NULL;
	}
	return machine;
}

void machine_port_made_by_name(
	long object_index)
{
	struct machine_datum *machine = machine_port_gear(object_index);

	if (machine)
		machine->machine.door_open_ticks = network_shared_game_time();
}

boolean machine_port_gear_phase_set(
	long machine_index,
	real power,
	real position)
{
	struct machine_datum *machine = machine_port_gear(machine_index);
	real velocity;

	if (!machine || power != 1.0f || machine->device.power != 1.0f || !(position >= 0.0f && position <= 1.0f))
		return FALSE;
	velocity = machine_definition_get(machine->definition_index)->device.runtime_maximum_powered_position_velocity;
	/* (the time its turn began, here: so far through its turn now) */
	machine->machine.door_open_ticks = network_shared_game_time() - (long)floor((double)position / (double)velocity + 0.5);
	return TRUE;
}

/* (port) whether this machine's game carries an elevator's riders by the
same tick's movement (OpenCE's 30: network_wire_v30_rules); in test builds
also HALO_TEST_ELEVATOR_CARRY=same (a single player or legacy game played
so, for the carry's tests), =xbox the other way */
static boolean machine_elevator_same_tick_carry(
	void)
{
#ifndef HALO_RELEASE
	static int forced = -1;

	if (forced < 0)
	{
		char const *value = getenv("HALO_TEST_ELEVATOR_CARRY");

		forced = value && !strcmp(value, "same") ? 1 : value && !strcmp(value, "xbox") ? 0 : 2;
	}
	if (forced != 2)
		return forced == 1;
#endif
	return network_wire_v30_rules() != 0;
}

/* (port) the elevator node's matrix of an elevator machine whose model has
that node, else NULL */
static real_matrix4x3 *machine_elevator_node_matrix(
	long machine_index)
{
	struct machine_datum *machine = machine_get(machine_index);
	struct machine_definition *definition = machine_definition_get(machine->definition_index);
	short node_index = definition->machine.elevator_node_index;

	if (!TEST_FLAG(definition->machine.flags, _machine_is_elevator_bit) || node_index == NONE || node_index < 0 ||
		node_index >= machine->object.node_matrices.size / (short)sizeof(real_matrix4x3))
	{
		return NULL;
	}
	return object_get_node_matrix(machine_index, node_index);
}

boolean machine_elevator_carry_begin(
	long machine_index,
	real_point3d *before)
{
	real_matrix4x3 *node_matrix;

	if (!machine_elevator_same_tick_carry())
		return FALSE;
	node_matrix = machine_elevator_node_matrix(machine_index);
	if (!node_matrix)
		return FALSE;
	*before = node_matrix->position;
	return TRUE;
}

void machine_elevator_carry_end(
	long machine_index,
	real_point3d const *before)
{
	/* (as the Xbox's carry's query: every biped in the machine's sphere) */
	static long rider_indices[2048];
	struct machine_datum *machine = machine_get(machine_index);
	real_matrix4x3 *node_matrix = machine_elevator_node_matrix(machine_index);
	real_vector3d offset;
	short count;
	short index;

	if (!node_matrix)
		return;
	offset.i = node_matrix->position.x - before->x;
	offset.j = node_matrix->position.y - before->y;
	offset.k = node_matrix->position.z - before->z;
	if (offset.i != 0.0f || offset.j != 0.0f || offset.k != 0.0f)
	{
		count = objects_in_sphere(
			_object_mask_biped,
			_object_mask_biped,
			&machine->object.location,
			&machine->object.bounding_sphere_center,
			machine->object.bounding_sphere_radius,
			rider_indices,
			NUMBEROF(rider_indices));
		for (index = 0; index < count; index++)
		{
			long biped_index = rider_indices[index];
			struct biped_datum *biped = biped_get(biped_index);

#ifdef HALO_LINUX
			extern boolean h2_machine_rider_carries(long biped_index, long machine_index);

			if (biped->biped.elevator_object_index == machine_index && !h2_machine_rider_carries(biped_index, machine_index))
#else
			if (biped->biped.elevator_object_index == machine_index)
#endif
			{
				real_point3d new_position;

				add_vectors3d(&offset, (real_vector3d const *)&biped->object.position, (real_vector3d *)&new_position);
				object_translate(biped_index, &new_position, NULL);
			}
		}
	}
	/* (kept as the Xbox's carry keeps it, though this one does not read it) */
	machine->machine.elevator_position = node_matrix->position;
}
#endif

#if defined(HALO_LINUX) && !defined(HALO_RELEASE)
#include "cseries/errors.h"
/* devices.c's, cinematics.c's */
boolean device_set_desired_position(long device_index, real position);
void device_set_power(long device_index, real power);
boolean cinematic_in_progress(void);

/* (automated tests only) HALO_TEST_ELEVATOR_RIDE=n: in a game of one
machine, 3 s in, the n-th elevator machine of the map (each logged) gets
the first local player's unit on its platform; 2 s later it goes to its
other end, back half way, over again (a reversal in its stride), and down
to its end once more; every tick, where its elevator node and the rider
are (run_elevator_test.sh compares the two: carried the same tick, the
rider's height over the node holds while it moves) */
void machine_elevator_test_tick(
	void)
{
	static int setting = -1;
	static boolean listed;
	static long chosen = NONE;
	static long phase_time;
	static short phase;
	static short legs;
	static real target;
	long player_index;
	struct player_datum *player;
	struct machine_datum *machine;
	real_matrix4x3 *node_matrix;
	struct biped_datum *rider;

	if (setting < 0)
	{
		char const *value = getenv("HALO_TEST_ELEVATOR_RIDE");

		setting = value ? atoi(value) : 0;
	}
	if (setting <= 0 || !game_in_progress() || game_time_get() < 3 * TICKS_PER_SECOND)
		return;
	/* (a level's opening cinematic over: the player its own) */
	if (!listed && cinematic_in_progress())
		return;
	player_index = local_player_get_player_index(0);
	player = player_index != NONE ? player_try_and_get(player_index) : NULL;
	if (!player || player->unit_index == NONE)
		return;
	if (!listed)
	{
		struct object_iterator iterator;
		struct machine_datum *each;
		int count = 0;

		listed = TRUE;
		object_iterator_new(&iterator, _object_mask_machine, 0);
		while ((each = (struct machine_datum *)object_iterator_next(&iterator)) != NULL)
		{
			real_matrix4x3 *matrix = machine_elevator_node_matrix(iterator.index);

			if (!matrix)
				continue;
			count++;
			error(_error_silent, "elevator test: elevator %d: machine %08lx at (%.2f %.2f %.2f) position %.3f group %d", count,
				(unsigned long)iterator.index, matrix->position.x, matrix->position.y, matrix->position.z,
				each->device.position, (int)each->device.position_group_index);
			if (count == setting && each->device.position_group_index != NONE)
				chosen = iterator.index;
		}
		error(_error_silent, "elevator test: %d elevators, riding %s (%s carry)", count, chosen != NONE ? "one" : "none",
			machine_elevator_same_tick_carry() ? "the same tick's" : "the Xbox's");
		phase_time = game_time_get();
	}
	if (chosen == NONE || phase >= 4)
		return;
	machine = (struct machine_datum *)object_try_and_get_and_verify_type(chosen, _object_mask_machine);
	node_matrix = machine ? machine_elevator_node_matrix(chosen) : NULL;
	rider = (struct biped_datum *)object_try_and_get_and_verify_type(player->unit_index, _object_mask_biped);
	if (!machine || !node_matrix || !rider)
		return;
	switch (phase)
	{
	case 0:
	{
		real_point3d position = node_matrix->position;

		position.z += 1.0f;
		object_translate(player->unit_index, &position, NULL);
		phase = 1;
		phase_time = game_time_get();
		break;
	}
	case 1:
		/* (a level's script that puts the player somewhere once its
		cinematic is over: put back, until it stays) */
		{
			real dx = rider->object.position.x - node_matrix->position.x;
			real dy = rider->object.position.y - node_matrix->position.y;
			real dz = rider->object.position.z - node_matrix->position.z;

			if (dx * dx + dy * dy + dz * dz > 9.0f)
			{
				phase = 0;
				break;
			}
		}
		if (game_time_get() - phase_time >= 2 * TICKS_PER_SECOND)
		{
			target = machine->device.position < 0.5f ? 1.0f : 0.0f;
			device_set_power(chosen, 1.0f);
			device_set_desired_position(chosen, target);
			phase = 2;
			legs = 1;
			phase_time = game_time_get();
		}
		break;
	case 2:
		/* (the second leg turned back half way: a reversal) */
		if (legs == 2 && game_time_get() - phase_time >= TICKS_PER_SECOND &&
			machine->device.position - target < 0.5f && target - machine->device.position < 0.5f &&
			(machine->device.position - target > 0.2f || target - machine->device.position > 0.2f))
		{
			target = 1.0f - target;
			device_set_desired_position(chosen, target);
			legs++;
			phase_time = game_time_get();
			error(_error_silent, "elevator test: tick %ld reversed", game_time_get());
		}
		else if (machine->device.position == target && machine->device.position_velocity == 0.0f &&
			game_time_get() - phase_time >= TICKS_PER_SECOND)
		{
			if (legs >= 4)
			{
				phase = 4;
				error(_error_silent, "elevator test: done");
				break;
			}
			target = 1.0f - target;
			device_set_desired_position(chosen, target);
			legs++;
			phase_time = game_time_get();
		}
		break;
	}
	error(_error_silent, "elevator test: tick %ld leg %d node %.4f rider %.4f over %.4f velocity %.5f on %d ticks %d airborne %d",
		game_time_get(), (int)legs, node_matrix->position.z, rider->object.position.z,
		rider->object.position.z - node_matrix->position.z, machine->device.position_velocity,
		rider->biped.elevator_object_index == chosen, (int)rider->biped.elevator_ticks,
		TEST_FLAG(rider->biped.flags, _biped_airborne_bit) ? 1 : 0);
}
#endif

#ifdef HALO_LINUX
unsigned long h2_vehicle_physics_definition_flags(long definition_index);

/* (port) whether a unit in a Halo 2 level's automatic door's sphere opens
it - Halo 2's machine update (retail 0x1152e0): a biped, or a vehicle whose
definition can trigger automatic opening doors (vehicle flag 20: the
Sentinel Enforcer), alive, not "cannot open doors automatically"; a
one-sided door - or one one-sided for the player, to a player's unit -
that is closed opens only to a unit on the far side of its "one_way"
marker's forward (no marker: its bounding sphere centre and its forward).
No team is asked: a one-sided door keeps everyone out from its front, the
player's allies and enemies alike (Halo CE's let the player's enemies in
from either side). door_sentinel's one_way marker faces backwards, so
Halo CE's object-forward rule had 06a's qz_door open only from the side
Halo 2 keeps it shut. */
static boolean machine_door_h2_opener(
	long machine_index,
	long unit_index)
{
	struct machine_datum *machine = machine_get(machine_index);
	struct unit_datum *unit = unit_get(unit_index);
	struct unit_definition *unit_definition = unit_definition_get(unit->definition_index);

	if (unit->object.type == _object_type_vehicle &&
		!TEST_FLAG(h2_vehicle_physics_definition_flags(unit->definition_index), 20))
	{
		return FALSE;
	}
	if (TEST_FLAG(*((byte *)unit + 0xb6), _object_function2_active_bit) ||
		TEST_FLAG(*(unsigned long *)((byte *)unit_definition + 0x17c), _object_runtime_unit_cannot_open_doors_automatically_bit))
	{
		return FALSE;
	}
	if ((TEST_FLAG(machine->machine.flags, _machine_one_sided_bit) ||
			(TEST_FLAG(machine->machine.flags, _machine_one_sided_for_player_bit) && unit->unit.player_index != NONE)) &&
		machine->device.position == 0.0f)
	{
		struct object_marker marker;
		real_point3d at;
		real_vector3d forward, to_unit;

		if (object_get_marker_by_name(machine_index, "one_way", &marker, 1) > 0)
		{
			at = marker.matrix.position;
			forward = marker.matrix.forward;
		}
		else
		{
			at = machine->object.bounding_sphere_center;
			forward = machine->object.forward;
		}
		vector_from_points3d(&at, &unit->object.bounding_sphere_center, &to_unit);
		if (dot_product3d(&forward, &to_unit) > 0.0f)
			return FALSE;
	}
	return TRUE;
}
#endif

boolean machine_update(
	long machine_index)
{
	boolean activate;
	struct machine_definition *definition;
	long *object_index;
	real_point3d *node_position;
	long *elevator_object_index;
	short object_count;
	real_vector3d elevator_offset;
	real_point3d new_position;
	long object_indices[16];
	long elevator_object_indices[2048];
	struct machine_datum *machine = machine_get(machine_index);

	definition = machine_definition_get(machine->definition_index);
	if (definition->machine.type == _machine_type_platform)
	{
#ifdef HALO_LINUX
		/* (port: a fully powered one's position from the game time every
		machine of a network game agrees on, so all show it turned alike,
		however long each had it inactive - Halo 2's gears turn from the
		map's start the same way; the same as adding the velocity each tick
		for one never deactivated) */
		if (machine->device.power == 1.0f && definition->device.runtime_maximum_powered_position_velocity > 0.0f)
		{
			/* (a Halo 2 level's gear made since: from when it was made,
			machine_port_made_by_name - its door ticks, which only a door
			counts, hold that time) */
			long origin = h2_rules_level_fast() ? machine->machine.door_open_ticks : 0;
			double turn = fmod((double)(network_shared_game_time() - origin) *
				(double)definition->device.runtime_maximum_powered_position_velocity, 1.0);

			machine->device.position = (real)(turn < 0.0 ? turn + 1.0 : turn);
		}
		else
#endif
		machine->device.position +=
			(1.0f - machine->device.power) * definition->device.runtime_maximum_depowered_position_velocity +
			machine->device.power * definition->device.runtime_maximum_powered_position_velocity;
		if (machine->device.position >= 1.0f)
		{
			machine->device.position -= 1.0f;
		}
		machine->device.position_velocity = 0.0f;
		machine->device.flags |= FLAG(_device_position_changed_bit);
		if (machine->device.position_group_index != NONE)
		{
			struct device_group_datum *group = (struct device_group_datum *)datum_get(
				device_groups_data,
				machine->device.position_group_index);

			group->actual_value = machine->device.position;
#ifdef HALO_LINUX
			network_coop_note_device_group(machine->device.position_group_index);
#endif
		}
	}

	if (!TEST_FLAG(machine->machine.flags, _machine_does_not_operate_automatically_bit) &&
		definition->machine.type == _machine_type_door &&
		((game_time_get() + machine_index) & 3) == 0)
	{
		real automatic_activation_radius;

		activate = FALSE;
		automatic_activation_radius = definition->device.automatic_activation_radius < _real_epsilon
			? machine->object.bounding_sphere_radius
			: definition->device.automatic_activation_radius;
#ifdef HALO_LINUX
		/* (port) a Halo 2 level's door: Halo 2's own test (machine_door_h2_opener) */
		if (h2_rules_level_fast())
		{
			/* (Halo 2's sphere: the definition's bounding radius and offset
			from the root node, times the scale - this engine's object
			sphere is its geometry's, h2_level.c) */
			real_point3d center = machine->object.bounding_sphere_center;

			if (definition->machine.h2_bounding_radius > 0.0f)
			{
				real_vector3d const *offset = &definition->machine.h2_bounding_offset;
				real_vector3d left;
				real scale = machine->object.scale > 0.0f ? machine->object.scale : 1.0f;

				cross_product3d(&machine->object.up, &machine->object.forward, &left);
				center.x = machine->object.position.x + scale * (machine->object.forward.i * offset->i + left.i * offset->j + machine->object.up.i * offset->k);
				center.y = machine->object.position.y + scale * (machine->object.forward.j * offset->i + left.j * offset->j + machine->object.up.j * offset->k);
				center.z = machine->object.position.z + scale * (machine->object.forward.k * offset->i + left.k * offset->j + machine->object.up.k * offset->k);
				if (definition->device.automatic_activation_radius < _real_epsilon)
					automatic_activation_radius = scale * definition->machine.h2_bounding_radius;
			}
			object_count = objects_in_sphere(
				_object_mask_biped,
				_object_mask_biped | _object_mask_vehicle,
				&machine->object.location,
				&center,
				automatic_activation_radius,
				object_indices,
				NUMBEROF(object_indices));
			for (object_index = object_indices; object_index < object_indices + object_count; object_index++)
			{
				if (machine_door_h2_opener(machine_index, *object_index))
					activate = TRUE;
			}
			object_count = 0;
		}
		else
#endif
		object_count = objects_in_sphere(
			_object_mask_biped,
			_object_mask_biped,
			&machine->object.location,
			&machine->object.bounding_sphere_center,
			automatic_activation_radius,
			object_indices,
			NUMBEROF(object_indices));
		if (object_count > 0)
		{
			long remaining_object_count;

			object_index = object_indices;
			remaining_object_count = (unsigned short)object_count;
			do
			{
				struct unit_datum *unit = unit_get(*object_index);
				struct unit_definition *unit_definition = unit_definition_get(unit->definition_index);
				boolean can_open = TRUE;

				if (TEST_FLAG(*((byte *)unit + 0xb6), _object_function2_active_bit) ||
					TEST_FLAG(*(unsigned long *)((byte *)unit_definition + 0x17c), _object_runtime_unit_cannot_open_doors_automatically_bit))
				{
					can_open = FALSE;
				}

				if (!(TEST_FLAG(machine->machine.flags, _machine_one_sided_bit) &&
					machine->device.position == 0.0f &&
					!game_team_is_enemy(_game_team_player, unit->object.owner_team_index) &&
					dot_product3d(
						vector_from_points3d(
							&machine->object.bounding_sphere_center,
							&unit->object.bounding_sphere_center,
							&elevator_offset),
						&machine->object.forward) > 0.0f))
				{
					if (can_open)
					{
						activate = TRUE;
					}
				}

				object_index++;
			}
			while (--remaining_object_count);
		}

		if (activate)
		{
			if (machine->device.position_group_index != NONE)
			{
				device_group_set_desired_value(machine->device.position_group_index, 1.0f);
			}
			machine->machine.door_open_ticks = -3;
		}
	}

	if (definition->machine.type == _machine_type_door)
	{
		if (machine->device.position == 1.0f)
		{
			machine->machine.door_open_ticks++;
			if (machine->machine.door_open_ticks > definition->machine.runtime_door_open_ticks &&
				machine->device.position_group_index != NONE &&
				!TEST_FLAG(machine->machine.flags, _machine_does_not_close_automatically_bit))
			{
				device_group_set_desired_value(machine->device.position_group_index, 0.0f);
			}
		}
		else
		{
			machine->machine.door_open_ticks = 0;
		}
	}

	if (TEST_FLAG(definition->machine.flags, _machine_is_elevator_bit) &&
		definition->machine.elevator_node_index != NONE
#ifdef HALO_LINUX
		/* (port: OpenCE's 30 carries them after the nodes are recomputed,
		machine_elevator_carry_end, not here a tick late) */
		&& !machine_elevator_same_tick_carry()
#endif
		)
	{
		real_matrix4x3 *node_matrix = object_get_node_matrix(
			machine_index,
			(unsigned short)definition->machine.elevator_node_index);

		elevator_offset.i = node_matrix->position.x - machine->machine.elevator_position.x;
		node_position = &node_matrix->position;
		elevator_offset.j = node_position->y - machine->machine.elevator_position.y;
		elevator_offset.k = node_position->z - machine->machine.elevator_position.z;
		if (elevator_offset.i != 0.0f || elevator_offset.j != 0.0f || elevator_offset.k != 0.0f)
		{
			object_count = objects_in_sphere(
				_object_mask_biped,
				_object_mask_biped,
				&machine->object.location,
				&machine->object.bounding_sphere_center,
				machine->object.bounding_sphere_radius,
				elevator_object_indices,
				NUMBEROF(elevator_object_indices));
			if (object_count > 0)
			{
				long remaining_object_count;

				elevator_object_index = elevator_object_indices;
				remaining_object_count = (unsigned short)object_count;
				do
				{
					long biped_index = *elevator_object_index;
					struct biped_datum *biped = biped_get(biped_index);

#ifdef HALO_LINUX
					/* (port) a Halo 2 level's machine rider: h2_machine_riders.c's to carry */
					extern boolean h2_machine_rider_carries(long biped_index, long machine_index);

					if (biped->biped.elevator_object_index == machine_index && !h2_machine_rider_carries(biped_index, machine_index))
#else
					if (biped->biped.elevator_object_index == machine_index)
#endif
					{
						add_vectors3d(&elevator_offset, (real_vector3d const *)&biped->object.position, (real_vector3d *)&new_position);
						object_translate(biped_index, &new_position, NULL);
					}

					elevator_object_index++;
				}
				while (--remaining_object_count);
			}
		}
		machine->machine.elevator_position = *node_position;
	}

	if (TEST_FLAG(machine->device.flags, _device_position_changed_bit))
	{
		object_translate(machine_index, &machine->object.position, NULL);
		machine->device.flags &= ~FLAG(_device_position_changed_bit);
	}

	return TRUE;
}

/* ---------- private code */
