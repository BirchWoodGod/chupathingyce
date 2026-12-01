#include "harness.h"

/* damage.c's get_player_index_from_object_or_parents (#2062): a projectile
keeps its owner's index after the owner is deleted (a dead body collected
while its flamethrower's flames still burn); the walk up the owner and its
parents ends at an index that is no longer an object: no player */

enum { _object_type_biped, _object_type_vehicle, _object_type_projectile };
#define _object_mask_unit (FLAG(_object_type_biped) | FLAG(_object_type_vehicle))

struct object_datum
{
	short identifier;
	struct { short type; long parent_object_index; } object;
	long player_index;
};
static struct object_datum objects[8];

static long spawn(int slot, short type, long parent_object_index, long player_index)
{
	static short next_identifier = 0x1000;

	objects[slot].identifier = next_identifier++;
	objects[slot].object.type = type;
	objects[slot].object.parent_object_index = parent_object_index;
	objects[slot].player_index = player_index;
	return ((long)objects[slot].identifier << 16) | slot;
}
static struct object_datum *object_try_and_get(long index)
{
	unsigned long slot = DATUM_INDEX_TO_ABSOLUTE_INDEX(index);

	if (index == NONE || slot >= 8 || !objects[slot].identifier || objects[slot].identifier != (short)(index >> 16))
		return NULL;
	return &objects[slot];
}
/* (objects.h's: a deleted object's slot read as if it were one) */
static struct object_datum *object_get(long index)
{
	struct object_datum *object = object_try_and_get(index);

	CHECK(object, "object_get of 0x%lx, which is no longer an object", (unsigned long)index);
	return object;
}
static struct object_datum *unit_try_and_get(long index)
{
	struct object_datum *object = object_try_and_get(index);

	return object && TEST_FLAG(_object_mask_unit, object->object.type) ? object : NULL;
}
static long player_index_from_unit_index(long index) { return object_get(index)->player_index; }

#include "under_test.inc"

int main(int argc, char **argv)
{
	char const *case_name = argc > 1 ? argv[1] : "";
	long player = 0xEC700000;

	CASE("live")
	{
		/* a projectile fired by a player's biped: the player */
		long biped = spawn(0, _object_type_biped, NONE, player);

		CHECK(get_player_index_from_object_or_parents(biped) == player, "the biped's player not found");
	}
	CASE("riding")
	{
		/* (a gunner's biped seated in a vehicle: its own player first) */
		long vehicle = spawn(1, _object_type_vehicle, NONE, NONE);
		long biped = spawn(0, _object_type_biped, vehicle, player);

		CHECK(get_player_index_from_object_or_parents(biped) == player, "the gunner's player not found");
	}
	CASE("parent")
	{
		/* an object parented to a unit: its unit's player */
		long biped = spawn(0, _object_type_biped, NONE, player);
		long projectile = spawn(2, _object_type_projectile, biped, NONE);

		CHECK(get_player_index_from_object_or_parents(projectile) == player, "the parent's player not found");
	}
	CASE("owner-gone")
	{
		/* the owner deleted: the damage's owner index names no object */
		long biped = spawn(0, _object_type_biped, NONE, player);

		objects[0].identifier = 0;
		CHECK(get_player_index_from_object_or_parents(biped) == NONE, "a deleted owner has a player");
	}
	CASE("parent-gone")
	{
		/* an owner whose parent was deleted since */
		long scenery = spawn(0, _object_type_projectile, NONE, NONE);
		long projectile = spawn(2, _object_type_projectile, scenery, NONE);

		objects[0].identifier = 0;
		CHECK(get_player_index_from_object_or_parents(projectile) == NONE, "a deleted parent has a player");
	}
	CASE("reused")
	{
		/* the owner's slot taken by a new unit since: not the new unit's player */
		long biped = spawn(0, _object_type_biped, NONE, player);

		spawn(0, _object_type_biped, NONE, 0xEC710001);
		CHECK(get_player_index_from_object_or_parents(biped) == NONE, "the slot's new unit took the blame");
	}
	CASE("none")
	{
		CHECK(get_player_index_from_object_or_parents(NONE) == NONE, "no owner has a player");
	}
	return 0;
}
