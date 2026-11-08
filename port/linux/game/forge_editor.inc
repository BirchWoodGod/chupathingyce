/*
FORGE_EDITOR.INC

The layout editor's API (forge.h, "the layout editor's API"; included by
forge.c after forge_mode_markers.inc, for their statics): the shared core
of the mode layouts. Ark Editor on the PC (the private tools repository's
editor module, over ark_editor_hook.h) and Forge on the Vita (its monitor,
its browser and its property window) drive the same layout through what is
here: the markers of the spawn table (player spawns, the game modes'
markers, boundaries) added, moved, turned, deleted and their properties
stepped as Forge's property window steps them; the layout saved and read
as a map variant (forge_files.h, forge_store.h: checked whole before a byte
is taken); a FIREFIGHT game started on it; and the layout's checks, one
list for both.

Nothing here is the PC window's: no pointer, no panel, no key.
*/

/* ---------- private code */

static struct forge_spawn *forge_editor_spawn(
	long id)
{
	if (!forge_editor_active() || id == NONE || !id)
		return NULL;
	return forge_spawn_of_id(id);
}

static void forge_editor_marker_fill(
	struct forge_spawn const *spawn,
	struct forge_editor_marker *marker)
{
	csmemset(marker, 0, sizeof(*marker));
	marker->id = spawn->id;
	marker->kind = spawn->kind;
	marker->position = spawn->home.position;
	marker->yaw = RADIANS_TO_DEGREES(arctangent(spawn->home.forward.j, spawn->home.forward.i));
	marker->team = spawn->team;
	marker->variant = spawn->variant;
	marker->count = spawn->count;
	marker->respawn_seconds = spawn->respawn_seconds;
	marker->game_types = spawn->game_types;
	marker->channel = spawn->channel;
	marker->mode = spawn->mode;
	if (forge_kind_is_mode_marker(spawn->kind))
		forge_mode_marker_name(spawn, marker->name, sizeof(marker->name));
	else
		forge_spawn_name(spawn, marker->name, sizeof(marker->name));
}

static void forge_editor_home(
	real_point3d const *position,
	real yaw,
	boolean ground,
	struct forge_transform *home)
{
	real radians = DEGREES_TO_RADIANS(yaw);

	home->position = *position;
	if (ground)
		forge_spawn_grounded(&home->position);
	home->forward.i = cosine(radians);
	home->forward.j = sine(radians);
	home->forward.k = 0.f;
	home->up = *global_up3d;
}

/* ---------- public code */

boolean forge_editor_active(
	void)
{
	return forge_globals.active && forge_globals.game_active && !forge_net_client() && global_scenario_index != NONE;
}

short forge_editor_marker_count(
	void)
{
	if (!forge_editor_active())
		return 0;
	return (short)MIN(forge_globals.spawn_count, FORGE_SPAWN_TABLE);
}

boolean forge_editor_marker_get(
	short index,
	struct forge_editor_marker *marker)
{
	if (index < 0 || index >= forge_editor_marker_count())
		return FALSE;
	forge_editor_marker_fill(&forge_globals.spawns[index], marker);
	return TRUE;
}

boolean forge_editor_marker_of_id(
	long id,
	struct forge_editor_marker *marker)
{
	struct forge_spawn const *spawn = forge_editor_spawn(id);

	if (!spawn)
		return FALSE;
	forge_editor_marker_fill(spawn, marker);
	return TRUE;
}

long forge_editor_marker_add(
	short kind,
	real_point3d const *position,
	real yaw,
	boolean ground)
{
	struct forge_transform home;
	struct forge_spawn *spawn;

	if (!forge_editor_active())
		return NONE;
	if (forge_objects_counted() >= FORGE_MAXIMUM_OBJECTS)
		return NONE;
	forge_editor_home(position, yaw, ground, &home);
	if (forge_kind_is_mode_marker(kind))
	{
		spawn = forge_mode_marker_add(0, kind, &home, NULL);
		if (spawn)
			forge_mode_marker_log("placed", spawn);
	}
	else if (kind >= 0 && kind < NUMBER_OF_FORGE_MARKER_KINDS)
	{
		spawn = forge_spawn_add(0, kind, (signed char)NONE, 0, 0, &home);
		if (spawn)
			forge_spawn_log("placed", spawn);
	}
	else
		return NONE;
	return spawn ? spawn->id : NONE;
}

boolean forge_editor_marker_move(
	long id,
	real_point3d const *position,
	boolean ground)
{
	struct forge_spawn *spawn = forge_editor_spawn(id);
	real_point3d where = *position;
	short axis;

	if (!spawn)
		return FALSE;
	for (axis = 0; axis < 3; axis++)
	{
		real coordinate = axis == 0 ? where.x : axis == 1 ? where.y : where.z;

		if (!(coordinate > -FORGE_FILE_MAXIMUM_COORDINATE + 1.f && coordinate < FORGE_FILE_MAXIMUM_COORDINATE - 1.f))
			return FALSE;
	}
	if (ground)
		forge_spawn_grounded(&where);
	spawn->home.position = where;
	if (forge_globals.held_marker_id == id)
		forge_globals.held_marker_position = where;
	return TRUE;
}

boolean forge_editor_marker_turn(
	long id,
	real yaw)
{
	struct forge_spawn *spawn = forge_editor_spawn(id);
	real radians;

	if (!spawn)
		return FALSE;
	radians = DEGREES_TO_RADIANS(yaw);
	spawn->home.forward.i = cosine(radians);
	spawn->home.forward.j = sine(radians);
	spawn->home.forward.k = 0.f;
	spawn->home.up = *global_up3d;
	if (forge_globals.held_marker_id == id)
		forge_globals.held_forward = spawn->home.forward;
	return TRUE;
}

boolean forge_editor_marker_delete(
	long id)
{
	struct forge_spawn *spawn = forge_editor_spawn(id);

	if (!spawn)
		return FALSE;
	if (forge_globals.held_marker_id == id)
		forge_marker_drop();
	spawn = forge_spawn_of_id(id);
	if (!spawn)
		return TRUE;
	if (forge_kind_is_mode_marker(spawn->kind))
		forge_mode_marker_log("deleted", spawn);
	else
		forge_spawn_log("deleted", spawn);
	forge_spawn_remove(spawn);
	return TRUE;
}

boolean forge_editor_marker_set(
	long id,
	struct forge_editor_marker const *marker)
{
	struct forge_spawn *spawn = forge_editor_spawn(id);

	if (!spawn)
		return FALSE;
	spawn->team = marker->team;
	spawn->variant = marker->variant;
	spawn->count = marker->count;
	spawn->respawn_seconds = marker->respawn_seconds;
	spawn->game_types = marker->game_types;
	spawn->channel = marker->channel;
	spawn->mode = marker->mode;
	return TRUE;
}

boolean forge_editor_marker_properties(
	long id,
	struct forge_properties *properties)
{
	struct forge_spawn const *spawn = forge_editor_spawn(id);

	if (!spawn)
		return FALSE;
	csmemset(properties, 0, sizeof(*properties));
	forge_spawn_properties_get(spawn, properties);
	return TRUE;
}

boolean forge_editor_marker_property_step(
	long id,
	short property,
	short step)
{
	struct forge_spawn *spawn = forge_editor_spawn(id);

	if (!spawn || step == 0)
		return FALSE;
	forge_spawn_property_apply(spawn, property, (short)(step < 0 ? -1 : 1), FALSE);
	return TRUE;
}

char const *forge_editor_kind_name(
	short kind)
{
	if (forge_kind_is_mode_marker(kind))
		return T(forge_mode_marker_names[(kind - FIRST_FORGE_MODE_MARKER) % NUMBER_OF_FORGE_MODE_MARKERS]);
	switch (kind)
	{
	case _forge_spawn_respawn: return T("Respawn Point");
	case _forge_spawn_initial: return T("Initial Spawn");
	case _forge_spawn_teleporter_sender: return T("Teleporter Sender");
	case _forge_spawn_teleporter_receiver: return T("Teleporter Receiver");
	case _forge_spawn_flag: return T("CTF Flag");
	case _forge_spawn_hill: return T("Hill Point");
	case _forge_spawn_oddball: return T("Oddball Spawn");
	case _forge_spawn_race: return T("Race Checkpoint");
	}
	return "";
}

boolean forge_editor_ground(
	real_point3d *position)
{
	real_vector3d down;
	struct collision_result collision;

	if (global_scenario_index == NONE)
		return FALSE;
	down.i = 0.f;
	down.j = 0.f;
	down.k = -4.f;
	if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), position,
		&down, NONE, &collision))
	{
		position->z += down.k * collision.t + FORGE_MARKER_CLEARANCE;
		return TRUE;
	}
	/* (nothing close under it: from well above it, far down - a point put
	by its map coordinates alone, a template's) */
	{
		real_point3d from = *position;

		from.z += 60.f;
		down.k = -400.f;
		if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &from,
			&down, NONE, &collision))
		{
			return FALSE;
		}
		position->z = from.z + down.k * collision.t + FORGE_MARKER_CLEARANCE;
	}
	return TRUE;
}

boolean forge_editor_structure_hit(
	real_point3d const *origin,
	real_vector3d const *direction,
	real_point3d *hit)
{
	struct collision_result collision;

	if (global_scenario_index == NONE)
		return FALSE;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), origin,
		direction, NONE, &collision))
	{
		return FALSE;
	}
	*hit = collision.point;
	return TRUE;
}

long forge_editor_pick(
	real_point3d const *origin,
	real_vector3d const *direction,
	real *distance)
{
	real_vector3d unit = *direction;
	real reach = magnitude3d(&unit);
	long best = NONE;
	real best_t = 0.f;
	short index;

	if (!forge_editor_active() || reach < 0.001f)
		return NONE;
	unit.i /= reach;
	unit.j /= reach;
	unit.k /= reach;
	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		real_point3d center = spawn->home.position;
		real_vector3d to;
		real t, off2;
		real radius = FORGE_MARKER_PICK_RADIUS * 1.6f;

		/* (a marker stands a little over its ground) */
		center.z += FORGE_MARKER_PICK_RADIUS * 0.5f;
		to.i = center.x - origin->x;
		to.j = center.y - origin->y;
		to.k = center.z - origin->z;
		t = dot_product3d(&to, &unit);
		if (t < 0.f || t > reach)
			continue;
		off2 = dot_product3d(&to, &to) - t * t;
		if (off2 > radius * radius)
			continue;
		if (best == NONE || t < best_t)
		{
			best = spawn->id;
			best_t = t;
		}
	}
	if (best != NONE && distance)
		*distance = best_t;
	return best;
}

boolean forge_editor_camera_get(
	real_point3d *position,
	real_vector3d *forward)
{
	if (!forge_globals.active)
		return FALSE;
	return forge_camera_get(position, forward);
}

void forge_editor_camera_set(
	real_point3d const *position,
	real_vector3d const *forward)
{
	if (!forge_globals.active)
		return;
	director_forge_camera(forge_globals.local_player_index, TRUE, position, forward);
}

boolean forge_editor_save(
	char const *title,
	char const *author,
	char *saved,
	int saved_size,
	char *why,
	int why_size)
{
	char const *file_name = NULL;
	char name[FORGE_FILE_NAME_SIZE];

	if (saved_size > 0)
		saved[0] = 0;
	if (why_size > 0)
		why[0] = 0;
	if (!forge_editor_active())
	{
		snprintf(why, (size_t)why_size, "%s", "no layout to save");
		return FALSE;
	}
	if (!title || !title[0] || !forge_file_text_valid(title, FORGE_FILE_TITLE_SIZE))
	{
		snprintf(why, (size_t)why_size, "%s", T("That name can't be used."));
		return FALSE;
	}
	if (!forge_variant_capture(&forge_variant_layout, title, author, TRUE, why, why_size))
		return FALSE;
	if (forge_globals.variant_file[0] && !strcmp(title, forge_globals.variant_title))
		file_name = forge_globals.variant_file;
	if (!forge_store_save(&forge_variant_layout, file_name, name, sizeof(name), why, why_size))
		return FALSE;
	snprintf(forge_globals.variant_title, sizeof(forge_globals.variant_title), "%s", title);
	snprintf(forge_globals.variant_file, sizeof(forge_globals.variant_file), "%s", name);
	snprintf(saved, (size_t)saved_size, "%s", name);
	platform_log("forge editor: layout \"%s\" saved as %s/%s, %d records, version %d", title, forge_variant_layout.map_name, name,
		forge_variant_layout.record_count, forge_file_layout_version(&forge_variant_layout));
	return TRUE;
}

boolean forge_editor_load(
	char const *file_name,
	char *why,
	int why_size)
{
	struct forge_file_layout *layout = &forge_variant_layout;
	char map_name[FORGE_FILE_MAP_NAME_SIZE];
	short before;

	if (why_size > 0)
		why[0] = 0;
	if (!forge_editor_active() || !forge_editor_map_short()[0])
	{
		snprintf(why, (size_t)why_size, "%s", "no layout to load into");
		return FALSE;
	}
	snprintf(map_name, sizeof(map_name), "%s", forge_editor_map_short());
	if (!forge_store_load(map_name, file_name, layout, why, why_size))
		return FALSE;
	if (forge_globals.held_marker_id)
		forge_marker_drop();
	before = forge_globals.spawn_count;
	forge_spawns_clear();
	forge_spawns_from_layout(layout);
	forge_mode_markers_from_layout(layout);
	snprintf(forge_globals.variant_title, sizeof(forge_globals.variant_title), "%s", layout->title);
	snprintf(forge_globals.variant_file, sizeof(forge_globals.variant_file), "%s", file_name);
	platform_log("forge editor: layout \"%s\" loaded from %s/%s: %d markers (%d before), version %d", layout->title, map_name,
		file_name, forge_globals.spawn_count, before, layout->version);
	return TRUE;
}

char const *forge_editor_variant_file(
	void)
{
	return forge_globals.variant_file;
}

char const *forge_editor_variant_title(
	void)
{
	return forge_globals.variant_title;
}

char const *forge_editor_map_short(
	void)
{
	static char name[FORGE_FILE_MAP_NAME_SIZE];

	name[0] = 0;
	if (global_scenario_index == NONE)
		return name;
	if (!forge_map_short_name(tag_get_name(global_scenario_index), name, sizeof(name)))
		name[0] = 0;
	return name;
}

boolean forge_editor_play_firefight(
	char const *file_name,
	char *why,
	int why_size)
{
	short map_index;
	/* (the name copied: the game's start clears the session's own, which
	the caller may have handed over) */
	char file[FORGE_FILE_NAME_SIZE];

	if (why_size > 0)
		why[0] = 0;
	snprintf(file, sizeof(file), "%s", file_name ? file_name : "");
	file_name = file;
	map_index = forge_map_of_short(forge_editor_map_short());
	if (map_index == NONE)
	{
		snprintf(why, (size_t)why_size, "%s", "this map is not one of the lobby's");
		return FALSE;
	}
	if (!file_name || !file_name[0])
	{
		snprintf(why, (size_t)why_size, "%s", "save the layout first");
		return FALSE;
	}
	forge_modes_game_request(FORGE_MODE_REQUEST_FIREFIGHT);
	if (!forge_game_start(map_index, file_name, why, why_size))
	{
		forge_modes_game_request(FORGE_MODE_REQUEST_NONE);
		return FALSE;
	}
	platform_log("forge editor: play from here: a FIREFIGHT game of %s on %s", forge_editor_map_short(), file_name);
	return TRUE;
}

short forge_editor_checks(
	char (*lines)[FORGE_EDITOR_CHECK_SIZE],
	short capacity)
{
	short count = 0;
	short index;
	short spawns = 0, initial = 0, zones = 0, drops = 0, dropship_zones = 0, floating = 0, boundaries = 0;

	if (!forge_editor_active() || capacity <= 0)
		return 0;
	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];
		real_point3d ground = spawn->home.position;

		if (spawn->kind == _forge_spawn_respawn || spawn->kind == _forge_spawn_initial)
		{
			spawns++;
			if (spawn->kind == _forge_spawn_initial)
				initial++;
		}
		else if (spawn->kind == _forge_mode_marker_ai_zone || spawn->kind == _forge_mode_marker_bonus_round)
		{
			zones++;
			if (spawn->mode.flags & FORGE_MODE_FLAG_DROPSHIP)
				dropship_zones++;
		}
		else if (spawn->kind == _forge_mode_marker_drop_point)
			drops++;
		else if (spawn->kind == _forge_mode_marker_boundary)
			boundaries++;
		/* (a marker with no ground within 4 world units under it floats:
		nothing spawns there) */
		ground.z += 0.5f;
		if (spawn->kind != _forge_mode_marker_boundary && !forge_editor_ground(&ground))
			floating++;
	}
#define FORGE_EDITOR_CHECK(...) do { if (count < capacity) snprintf(lines[count++], FORGE_EDITOR_CHECK_SIZE, __VA_ARGS__); } while (0)
	if (!spawns)
		FORGE_EDITOR_CHECK("%s", "No player spawn: add a Respawn Point or an Initial Spawn.");
	else if (!initial)
		FORGE_EDITOR_CHECK("%s", "No Initial Spawn: the round starts at a Respawn Point.");
	if (!zones)
		FORGE_EDITOR_CHECK("%s", "No enemy spawn zone: Firefight has nothing to send.");
	if (dropship_zones && !drops)
		FORGE_EDITOR_CHECK("%d %s", dropship_zones, "zone(s) come by dropship but there is no Drop Point.");
	if (floating)
		FORGE_EDITOR_CHECK("%d %s", floating, "marker(s) have no ground under them.");
	if (forge_globals.spawn_count > FORGE_SPAWN_TABLE - 4)
		FORGE_EDITOR_CHECK("%s", "The layout is nearly full.");
	(void)boundaries;
#undef FORGE_EDITOR_CHECK
	return count;
}
