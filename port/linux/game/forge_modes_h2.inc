/*
FORGE_MODES_H2.INC

The mode layouts' squads on a Halo 2 mission (included by forge.c before
forge_modes.inc, whose squad calls go through forge_modes_squad_*): a
Halo 2 level is made in memory from the player's MCC map (h2_level.c) and
its AI is Halo 2's (h2_ai.c, on Halo 2's own navigation mesh); the Halo CE
command squads (command.c) would stand on a structure with next to no Halo
CE pathfinding surfaces. So on such a level a squad's members are made by
the test range's spawner (h2_ai_range_spawn: an actor of the level's own
palette at a point, armed as the palette has it), each squad of the table
(forge_modes_squads' compositions, Halo CE actor variant names) mapped to
Halo 2 characters and weapons - with fallbacks, as not every mission
carries every character. Their orders: the squad told to attack is made to
see its target (h2_ai_range_see), and Halo 2's own AI does the rest.

Handles: a Halo 2 squad's is FORGE_MODES_H2_HANDLE_BASE + its slot, apart
from the command squads' own.
*/

#define FORGE_MODES_H2_SQUADS 24
#define FORGE_MODES_H2_HANDLE_BASE 0x48320000L

long h2_ai_range_spawn(char const *character, char const *weapon, real_point3d const *position, real facing, short team,
	short rank, boolean braindead, long *out_actor_index, char *why, size_t why_size);
void h2_ai_range_see(long actor_index, long unit_index);
boolean h2_ai_range_variant_exists(char const *character, char const *weapon);
/* (forge_modes.inc) */
static struct unit_datum *forge_modes_living_unit(
	long unit_index);

struct forge_modes_h2_squad
{
	boolean used;
	short count;
	long actors[COMMAND_SQUADS_MEMBERS];
	long units[COMMAND_SQUADS_MEMBERS];
	long target_unit_index;
};

static struct forge_modes_h2_squad forge_modes_h2_squads[FORGE_MODES_H2_SQUADS];

/* a Halo CE actor variant's name (a composition's part) as Halo 2
characters and weapons to try, in order */
static struct
{
	char const *variant;
	char const *character[3];
	char const *weapon[3];
} const forge_modes_h2_names[] =
{
	{ "grunt minor plasma pistol", { "grunt", "grunt", "grunt_heretic" }, { "plasma_pistol", "*", "*" } },
	{ "grunt major needler", { "grunt", "grunt", "grunt_heretic" }, { "needler", "*", "*" } },
	{ "jackal minor plasma pistol", { "jackal", "jackal", "jackal_sniper" }, { "plasma_pistol", "*", "*" } },
	{ "elite minor plasma rifle", { "elite", "elite", "elite_specops" }, { "plasma_rifle", "*", "*" } },
	{ "elite major needler", { "elite_ultra", "elite", "elite" }, { "needler", "needler", "*" } },
	{ "stealth elite plasma rifle", { "elite_stealth", "elite_specops", "elite" }, { "*", "*", "*" } },
	{ "hunter", { "hunter", "elite_ultra", "elite" }, { "*", "*", "*" } },
	{ "elite commander energy sword", { "elite_zealot", "elite", "elite_ultra" }, { "energy_sword", "energy_sword", "*" } },
	{ "floodcombat_human assault rifle", { "flood_combat_human", "flood_combat_elite", NULL }, { "*", "*", NULL } },
	{ "floodcombat elite plasma rifle", { "flood_combat_elite", "flood_combat_human", NULL }, { "*", "*", NULL } },
	{ "floodcarrier", { "flood_carrier", "flood_combat_elite", NULL }, { "*", "*", NULL } },
	{ "flood_infection", { "flood_infection", "flood_carrier", NULL }, { "*", "*", NULL } },
	{ "sentinel major", { "sentinel_aggressor", "sentinel_enforcer", NULL }, { "*", "*", NULL } },
	{ "sentinel", { "sentinel_aggressor", NULL, NULL }, { "*", NULL, NULL } },
	{ "marine assault rifle", { "marine", "marine_odst", NULL }, { "battle_rifle", "*", NULL } },
	{ "marine_armored assault rifle", { "marine_odst", "marine", NULL }, { "battle_rifle", "*", NULL } },
	{ "marine_armored sniper rifle", { "marine_odst", "marine", NULL }, { "sniper_rifle", "*", NULL } },
};

/* whether this level's squads are Halo 2's */
static boolean forge_modes_h2_level(
	void)
{
	return h2_scripts_level();
}

static boolean forge_modes_h2_handle(
	long handle)
{
	return handle >= FORGE_MODES_H2_HANDLE_BASE && handle < FORGE_MODES_H2_HANDLE_BASE + FORGE_MODES_H2_SQUADS &&
		forge_modes_h2_squads[handle - FORGE_MODES_H2_HANDLE_BASE].used;
}

static struct forge_modes_h2_squad *forge_modes_h2_squad(
	long handle)
{
	return forge_modes_h2_handle(handle) ? &forge_modes_h2_squads[handle - FORGE_MODES_H2_HANDLE_BASE] : NULL;
}

/* the Halo 2 character and weapon of a Halo CE actor variant's name that
this level can make, FALSE if none */
static boolean forge_modes_h2_resolve(
	char const *variant,
	char const **character,
	char const **weapon)
{
	size_t index;
	short choice;

	for (index = 0; index < NUMBEROF(forge_modes_h2_names); index++)
	{
		if (strcmp(forge_modes_h2_names[index].variant, variant))
			continue;
		for (choice = 0; choice < 3 && forge_modes_h2_names[index].character[choice]; choice++)
		{
			if (h2_ai_range_variant_exists(forge_modes_h2_names[index].character[choice], forge_modes_h2_names[index].weapon[choice]))
			{
				*character = forge_modes_h2_names[index].character[choice];
				*weapon = forge_modes_h2_names[index].weapon[choice];
				return TRUE;
			}
		}
		return FALSE;
	}
	/* (a name not in the table: tried as a character itself) */
	if (h2_ai_range_variant_exists(variant, "*"))
	{
		*character = variant;
		*weapon = "*";
		return TRUE;
	}
	return FALSE;
}

/* (forge_editor_squad_missing on a Halo 2 mission) the parts of a
composition this level cannot make: how many, their names */
static short forge_modes_h2_composition_missing(
	char const *composition,
	char *missing,
	int size)
{
	char text[256];
	char *part;
	char *next = NULL;
	short count = 0;

	if (size > 0)
		missing[0] = 0;
	snprintf(text, sizeof(text), "%s", composition ? composition : "");
	for (part = strtok_r(text, ",", &next); part; part = strtok_r(NULL, ",", &next))
	{
		char *colon = strchr(part, ':');
		char const *character, *weapon;

		if (colon)
			*colon = 0;
		while (*part == ' ')
			part++;
		if (!*part || forge_modes_h2_resolve(part, &character, &weapon))
			continue;
		if (size > 0)
		{
			size_t length = strlen(missing);

			snprintf(missing + length, (size_t)size - length, "%s%s", length ? ", " : "", part);
		}
		count++;
	}
	return count;
}

/* a squad of a composition made at a point on a Halo 2 mission: its
handle, NONE if none of it could be made */
static long forge_modes_h2_spawn(
	short team,
	char const *composition,
	real_point3d const *at)
{
	short slot;
	struct forge_modes_h2_squad *squad = NULL;
	char text[256];
	char *part;
	char *next = NULL;
	short made = 0, wanted = 0;
	real_vector3d toward;
	real facing = 0.f;

	for (slot = 0; slot < FORGE_MODES_H2_SQUADS && !squad; slot++)
		if (!forge_modes_h2_squads[slot].used)
			squad = &forge_modes_h2_squads[slot];
	if (!squad)
	{
		platform_log("forge modes: h2: no room for another squad (%d)", FORGE_MODES_H2_SQUADS);
		return NONE;
	}
	slot--;
	memset(squad, 0, sizeof(*squad));
	squad->target_unit_index = NONE;
	/* (facing the nearest player, as the range's spawns do) */
	{
		struct data_iterator iterator;
		struct player_datum *player;
		real nearest = 1e30f;

		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			real_point3d origin;

			if (!forge_modes_living_unit(player->unit_index))
				continue;
			object_get_origin(player->unit_index, &origin);
			if (distance3d(&origin, at) < nearest)
			{
				nearest = distance3d(&origin, at);
				toward.i = origin.x - at->x;
				toward.j = origin.y - at->y;
				facing = (real)atan2(toward.j, toward.i);
			}
		}
	}
	snprintf(text, sizeof(text), "%s", composition ? composition : "");
	for (part = strtok_r(text, ",", &next); part && squad->count < COMMAND_SQUADS_MEMBERS; part = strtok_r(NULL, ",", &next))
	{
		char *colon = strchr(part, ':');
		int count = colon ? atoi(colon + 1) : 1;
		char const *character, *weapon;
		int member;

		if (colon)
			*colon = 0;
		while (*part == ' ')
			part++;
		if (!*part)
			continue;
		wanted = (short)(wanted + count);
		if (!forge_modes_h2_resolve(part, &character, &weapon))
		{
			platform_log("forge modes: h2: this mission has no %s", part);
			continue;
		}
		for (member = 0; member < count && squad->count < COMMAND_SQUADS_MEMBERS; member++)
		{
			real_point3d where = *at;
			long actor_index = NONE;
			long unit_index;
			char why[160];

			/* (spread a little: a ring around the point) */
			where.x += (real)cos(facing + 1.571f * (real)squad->count) * 1.2f;
			where.y += (real)sin(facing + 1.571f * (real)squad->count) * 1.2f;
			where.z += 0.1f;
			unit_index = h2_ai_range_spawn(character, weapon, &where, facing, team, 0, FALSE, &actor_index, why, sizeof(why));
			if (unit_index == NONE)
			{
				platform_log("forge modes: h2: %s (%s) not made: %s", part, character, why);
				break;
			}
			squad->actors[squad->count] = actor_index;
			squad->units[squad->count] = unit_index;
			squad->count++;
			made++;
		}
	}
	if (!made)
		return NONE;
	squad->used = TRUE;
	platform_log("forge modes: h2: squad %d of %d (%d asked) made at %.2f %.2f %.2f, team %d", slot + 1, made, wanted, at->x, at->y,
		at->z, team);
	return FORGE_MODES_H2_HANDLE_BASE + slot;
}

static short forge_modes_h2_living_count(
	struct forge_modes_h2_squad const *squad)
{
	short index, living = 0;

	for (index = 0; index < squad->count; index++)
		if (forge_modes_living_unit(squad->units[index]))
			living++;
	return living;
}

static boolean forge_modes_h2_middle(
	struct forge_modes_h2_squad const *squad,
	real_point3d *middle)
{
	short index, living = 0;

	middle->x = middle->y = middle->z = 0.f;
	for (index = 0; index < squad->count; index++)
	{
		real_point3d at;

		if (!forge_modes_living_unit(squad->units[index]))
			continue;
		object_get_origin(squad->units[index], &at);
		middle->x += at.x;
		middle->y += at.y;
		middle->z += at.z;
		living++;
	}
	if (!living)
		return FALSE;
	middle->x /= (real)living;
	middle->y /= (real)living;
	middle->z /= (real)living;
	return TRUE;
}

/* (command.c's squads on a Halo 2 mission: Command's own and the modes'
hosted ones, ordered by command_actor_orders as on Halo CE's maps) one member
of a composition's part made at a place: its unit, NONE if this mission
cannot make it */
long forge_modes_h2_member_spawn(
	char const *variant_name,
	real_point3d const *where,
	real facing,
	short team)
{
	char const *character, *weapon;
	long actor_index = NONE;
	long unit_index;
	char why[160];

	if (!forge_modes_h2_resolve(variant_name, &character, &weapon))
	{
		platform_log("forge modes: h2: this mission has no %s", variant_name);
		return NONE;
	}
	unit_index = h2_ai_range_spawn(character, weapon, where, facing, team, 0, FALSE, &actor_index, why, sizeof(why));
	if (unit_index == NONE)
		platform_log("forge modes: h2: %s (%s) not made: %s", variant_name, character, why);
	return unit_index;
}

/* (forge_modes.inc's calls, Halo CE's command squads or Halo 2's: on a
Halo 2 mission Command's table carries them too, so that their orders -
MOVE, ADVANCE, HOLD at a point - are carried out; this file's own squads,
seen to their targets and left to Halo 2's AI where they stand, when the
table cannot) */

static long forge_modes_squad_spawn_team(
	short team,
	char const *composition,
	real_point3d const *at)
{
	if (forge_modes_h2_level())
	{
		long handle = command_squad_spawn_team(team, composition, at);

		return handle != NONE ? handle : forge_modes_h2_spawn(team, composition, at);
	}
	return command_squad_spawn_team(team, composition, at);
}

static long forge_modes_squad_send_by_air(
	short team,
	char const *composition,
	real_point3d const *at,
	real yaw,
	short ship)
{
	/* (no Halo CE dropship on a Halo 2 mission: the squad is made at the
	drop point, on the ground) */
	if (forge_modes_h2_level())
		return forge_modes_squad_spawn_team(team, composition, at);
	return command_squad_send_by_air(team, composition, at, yaw, ship);
}

static short forge_modes_squad_living_count(
	long handle)
{
	struct forge_modes_h2_squad const *squad = forge_modes_h2_squad(handle);

	return squad ? forge_modes_h2_living_count(squad) : command_squad_living_count(handle);
}

static void forge_modes_squad_release(
	long handle)
{
	struct forge_modes_h2_squad *squad = forge_modes_h2_squad(handle);

	if (squad)
	{
		squad->used = FALSE;
		return;
	}
	command_squad_release(handle);
}

static boolean forge_modes_squad_airborne(
	long handle)
{
	return forge_modes_h2_squad(handle) ? FALSE : command_squad_airborne(handle);
}

static boolean forge_modes_squad_middle(
	long handle,
	real_point3d *middle)
{
	struct forge_modes_h2_squad const *squad = forge_modes_h2_squad(handle);

	return squad ? forge_modes_h2_middle(squad, middle) : command_squad_middle(handle, middle);
}

static void forge_modes_squad_units(
	long handle,
	long *units)
{
	struct forge_modes_h2_squad const *squad = forge_modes_h2_squad(handle);
	short index;

	if (!squad)
	{
		command_squad_units(handle, units);
		return;
	}
	for (index = 0; index < COMMAND_SQUADS_MEMBERS; index++)
		units[index] = index < squad->count ? squad->units[index] : NONE;
}

static boolean forge_modes_squad_order_hosted(
	long handle,
	short order,
	real_point3d const *at,
	long target_unit_index)
{
	struct forge_modes_h2_squad *squad = forge_modes_h2_squad(handle);
	short index;

	if (!squad)
		return command_squad_order_hosted(handle, order, at, target_unit_index);
	/* (attack: every living member made to see the target; Halo 2's AI
	hunts it from there. Move and hold: Halo 2's AI keeps its own counsel) */
	if (order == _command_squad_attack && target_unit_index != NONE)
	{
		for (index = 0; index < squad->count; index++)
			if (forge_modes_living_unit(squad->units[index]) && actor_try_and_get(squad->actors[index]))
				h2_ai_range_see(squad->actors[index], target_unit_index);
		squad->target_unit_index = target_unit_index;
	}
	return TRUE;
}

/* (forge_modes_begin: a new game) every Halo 2 squad forgotten */
static void forge_modes_h2_clear(
	void)
{
	memset(forge_modes_h2_squads, 0, sizeof(forge_modes_h2_squads));
}
