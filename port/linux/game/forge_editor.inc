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

/* the camera moved by delta; its facing is the flying camera's own (what the
mouse has turned it to), not the last frame's. Not flying yet: put up at the
observer's place and facing, then moved */
void forge_editor_camera_move(
	real_vector3d const *delta)
{
	extern boolean director_forge_camera_move(short local_player_index, real_vector3d const *delta);
	real_point3d position;
	real_vector3d forward;

	if (!forge_globals.active)
		return;
	if (director_forge_camera_move(forge_globals.local_player_index, delta))
		return;
	if (!forge_camera_get(&position, &forward))
		return;
	position.x += delta->i;
	position.y += delta->j;
	position.z += delta->k;
	director_forge_camera(forge_globals.local_player_index, TRUE, &position, &forward);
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
	/* (its canvas: the map's own things it takes away go, the others come back) */
	forge_canvas_from_file(&layout->canvas);
	forge_canvas_apply(NULL, NULL);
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

static void forge_editor_reach_update(
	char (*lines)[FORGE_EDITOR_CHECK_SIZE],
	short capacity,
	short *count);

boolean forge_editor_play_command(
	char const *file_name,
	char *why,
	int why_size)
{
	short map_index;
	char file[FORGE_FILE_NAME_SIZE];

	if (why_size > 0)
		why[0] = 0;
	snprintf(file, sizeof(file), "%s", file_name ? file_name : "");
	map_index = forge_map_of_short(forge_editor_map_short());
	if (map_index == NONE)
	{
		snprintf(why, (size_t)why_size, "%s", "this map is not one of the lobby's");
		return FALSE;
	}
	if (!file[0])
	{
		snprintf(why, (size_t)why_size, "%s", "save the layout first");
		return FALSE;
	}
	/* (the lobby's START COMMAND: the next Forge game a Command game) */
	forge_modes_game_request(FORGE_MODE_REQUEST_NONE);
	command_game_request();
	if (!forge_game_start(map_index, file, why, why_size))
		return FALSE;
	platform_log("forge editor: play from here: a COMMAND game of %s on %s", forge_editor_map_short(), file);
	return TRUE;
}

short forge_editor_checks(
	char (*lines)[FORGE_EDITOR_CHECK_SIZE],
	short capacity)
{
	short count = 0;
	short index;
	short other;
	short spawns = 0, initial = 0, zones = 0, drops = 0, dropship_zones = 0, floating = 0, boundaries = 0, cameras = 0;
	short spawns_in_boundaries = 0, squads_missing = 0;
	unsigned long squads_checked = 0;
	char squad_missing_names[4][96];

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
		{
			boundaries++;
			/* (a player spawn inside a boundary: it kills or warns at once) */
			for (other = 0; other < forge_globals.spawn_count && other < FORGE_SPAWN_TABLE; other++)
			{
				struct forge_spawn const *inside = &forge_globals.spawns[other];
				real_point3d at = inside->home.position;

				at.z += 0.5f;
				if ((inside->kind == _forge_spawn_respawn || inside->kind == _forge_spawn_initial) && forge_boundary_contains(spawn, &at))
					spawns_in_boundaries++;
			}
		}
		else if (spawn->kind == _forge_mode_marker_camera)
			cameras++;
		/* (a marker with no ground within 4 world units under it floats:
		nothing spawns there) */
		ground.z += 0.5f;
		if (spawn->kind != _forge_mode_marker_boundary && spawn->kind != _forge_mode_marker_camera && !forge_editor_ground(&ground))
			floating++;
		/* (a zone's squad this map cannot make: its characters are not in
		the map nor its packs) */
		if ((spawn->kind == _forge_mode_marker_ai_zone || spawn->kind == _forge_mode_marker_bonus_round) &&
			!(squads_checked & (1UL << (spawn->variant % NUMBER_OF_FORGE_MODE_SQUADS))))
		{
			char missing[96];

			squads_checked |= 1UL << (spawn->variant % NUMBER_OF_FORGE_MODE_SQUADS);
			if (forge_editor_squad_missing((short)(spawn->variant % NUMBER_OF_FORGE_MODE_SQUADS), missing, sizeof(missing)) &&
				squads_missing < (short)NUMBEROF(squad_missing_names))
			{
				snprintf(squad_missing_names[squads_missing], sizeof(squad_missing_names[0]), "%s (%s)",
					forge_editor_squad_name((short)(spawn->variant % NUMBER_OF_FORGE_MODE_SQUADS)), missing);
				squads_missing++;
			}
		}
	}
#define FORGE_EDITOR_CHECK(...) do { if (count < capacity) snprintf(lines[count++], FORGE_EDITOR_CHECK_SIZE, __VA_ARGS__); } while (0)
	/* (step 3: drop points with no open sky; the AI's paths from the first
	spawn, one tested each time) */
	{
		short blocked = 0;

		for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
		{
			char why[64];

			if (forge_globals.spawns[index].kind == _forge_mode_marker_drop_point &&
				!forge_editor_drop_point_clear(forge_globals.spawns[index].id, why, sizeof(why)))
			{
				blocked++;
			}
		}
		if (blocked)
			FORGE_EDITOR_CHECK("%d %s", blocked, "drop point(s) have no open sky: the dropship cannot come down.");
	}
	forge_editor_reach_update(lines, capacity, &count);
	for (index = 0; index < squads_missing; index++)
		FORGE_EDITOR_CHECK("%s %s", "This map has no", squad_missing_names[index]);
	if (spawns_in_boundaries)
		FORGE_EDITOR_CHECK("%d %s", spawns_in_boundaries, "player spawn(s) stand inside a boundary.");
	if (forge_campaign_map() && !boundaries)
		FORGE_EDITOR_CHECK("%s", "Campaign map with no boundary: the whole mission is open.");
	if (!cameras)
		FORGE_EDITOR_CHECK("%s", "No lobby camera (optional): set one from a good view.");
	if (!spawns)
		FORGE_EDITOR_CHECK("%s", "No player spawn: add a Respawn Point or an Initial Spawn.");
	else if (!initial)
		FORGE_EDITOR_CHECK("%s", "No Initial Spawn: the round starts at a Respawn Point.");
	if (!zones)
		FORGE_EDITOR_CHECK("%s", "No enemy spawn zone: Firefight has nothing to send.");
	if (dropship_zones && !drops)
		FORGE_EDITOR_CHECK("%d %s", dropship_zones, "zone(s) come by dropship but there is no Drop Point.");
	/* (editor6: Command's - what Play Command takes of the layout) */
	{
		short bases = forge_mode_markers_of_kind(_forge_mode_marker_base);

		if (bases == 1)
			FORGE_EDITOR_CHECK("%s", "Command needs two bases: Base A (red's home) and Base B (blue's).");
		else if (bases >= 2 && (!forge_mode_home_spawn(0, NULL) || !forge_mode_home_spawn(1, NULL)))
			FORGE_EDITOR_CHECK("%s", "Command: a side has no home base (a base's OWNER red or blue).");
		if (bases >= 2 && !drops)
			FORGE_EDITOR_CHECK("%s", "Command: no Drop Point - the ships land before each base.");
	}
	if (floating)
		FORGE_EDITOR_CHECK("%d %s", floating, "marker(s) have no ground under them.");
	if (forge_globals.spawn_count > FORGE_SPAWN_TABLE - 4)
		FORGE_EDITOR_CHECK("%s", "The layout is nearly full.");
#undef FORGE_EDITOR_CHECK
	return count;
}

/* ---------- step 2 (Nov 9 2026): campaign maps, play and back, the
settings, the squads, the objects, the lobby camera */

/* (the editor's play of a game type, restored by back) the settings it
sets for its game as they were before: HALO_BOTS (the bots' count),
HALO_NETWORK_TEST_MAP_VARIANT (the layout played), HALO_H2_LOBBY (no
lobby to wait in) */
static char const *const forge_editor_play_variables[] =
{
	"HALO_BOTS", "HALO_NETWORK_TEST_MAP_VARIANT", "HALO_H2_LOBBY",
};
#define FORGE_EDITOR_PLAY_VARIABLES 3
static struct
{
	boolean saved;
	boolean had[FORGE_EDITOR_PLAY_VARIABLES];
	char value[FORGE_EDITOR_PLAY_VARIABLES][FORGE_FILE_NAME_SIZE];
	/* a game type's play asked for, the game not up yet (the main menu
	between): the editor waits, as for a game playing */
	boolean pending;
	unsigned long pending_since;
	/* the layout's map and file, for back (the Forge session's globals go
	with the network game) */
	char map[128];
	char file[FORGE_FILE_NAME_SIZE];
} forge_editor_play;

static void forge_editor_play_variables_restore(
	void)
{
	short index;

	if (!forge_editor_play.saved)
		return;
	for (index = 0; index < FORGE_EDITOR_PLAY_VARIABLES; index++)
	{
		if (forge_editor_play.had[index])
			setenv(forge_editor_play_variables[index], forge_editor_play.value[index], 1);
		else
			unsetenv(forge_editor_play_variables[index]);
	}
	forge_editor_play.saved = FALSE;
}

boolean forge_editor_game_playing(
	void)
{
	/* (editor6, the owner's playtest: a Command game is one too - the editor
	came on over it, then went off for good as command mode took the
	monitor, and F2 was never read) */
	/* (a game type's play on its way: the main menu, its local game's
	lobby - at most 30 s) */
	if (forge_editor_play.pending)
	{
		if (forge_globals.game_active && forge_globals.playing)
			forge_editor_play.pending = FALSE;
		else if (system_milliseconds() - forge_editor_play.pending_since > 30000UL)
		{
			forge_editor_play.pending = FALSE;
			platform_log("forge editor: the game type's game did not come up in 30 s");
		}
		else
			return TRUE;
	}
	return forge_globals.game_active && (forge_globals.playing || forge_modes.pending != _forge_mode_none ||
		forge_modes.running != _forge_mode_none || forge_modes.requested != _forge_mode_none || command_game_playing());
}

/* ---- editor6 (Nov 10 2026, the owner: "the ark editor should let me play
normal modes too"): the map's game's own multiplayer game types played on
the layout - a map variant played (forge_play_local_request: its spawns,
its objects, its game type objects in place of the map's of their type,
forge_netgame.inc), the stock game type's variant, bots as many as asked */

struct game_variant *build_game_variant_team_slayer(struct game_variant *variant);
struct game_variant *build_game_variant_ctf(struct game_variant *variant);
struct game_variant *build_game_variant_invasion(struct game_variant *variant);
struct game_variant *build_game_variant_king(struct game_variant *variant);
struct game_variant *build_game_variant_team_king(struct game_variant *variant);
struct game_variant *build_game_variant_oddball(struct game_variant *variant);
struct game_variant *build_game_variant_team_oddball(struct game_variant *variant);
struct game_variant *build_game_variant_race(struct game_variant *variant);
struct game_variant *build_game_variant_juggernaut(struct game_variant *variant);
struct game_variant *build_game_variant_territories(struct game_variant *variant);

/* what a game type needs of the map or the layout */
enum
{
	_forge_editor_needs_spawns = 0,
	_forge_editor_needs_flags,
	_forge_editor_needs_hills,
	_forge_editor_needs_balls,
	_forge_editor_needs_race,
	_forge_editor_needs_territories,
};

/* the games a type is offered for */
#define FORGE_EDITOR_GAME_CE 1
#define FORGE_EDITOR_GAME_H2 2

static struct
{
	char const *word;
	char const *name;
	struct game_variant *(*build)(struct game_variant *);
	unsigned char games;
	unsigned char needs;
} const forge_editor_game_types[] =
{
	{ "slayer", N_("Slayer"), build_game_variant_slayer, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_spawns },
	{ "team_slayer", N_("Team Slayer"), build_game_variant_team_slayer, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_spawns },
	{ "ctf", N_("Capture the Flag"), build_game_variant_ctf, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_flags },
	{ "assault", N_("Assault"), build_game_variant_invasion, FORGE_EDITOR_GAME_H2, _forge_editor_needs_flags },
	{ "territories", N_("Territories"), build_game_variant_territories, FORGE_EDITOR_GAME_H2, _forge_editor_needs_territories },
	{ "king", N_("King of the Hill"), build_game_variant_king, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_hills },
	{ "team_king", N_("Team King"), build_game_variant_team_king, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_hills },
	{ "oddball", N_("Oddball"), build_game_variant_oddball, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_balls },
	{ "team_oddball", N_("Team Oddball"), build_game_variant_team_oddball, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_balls },
	{ "race", N_("Race"), build_game_variant_race, FORGE_EDITOR_GAME_CE, _forge_editor_needs_race },
	{ "juggernaut", N_("Juggernaut"), build_game_variant_juggernaut, FORGE_EDITOR_GAME_CE | FORGE_EDITOR_GAME_H2, _forge_editor_needs_spawns },
};

static unsigned char forge_editor_game_of_session(
	void)
{
	short map_index = forge_map_of_short(forge_editor_map_short());

	return map_index != NONE && forge_map_halo2(map_index) ? FORGE_EDITOR_GAME_H2 : FORGE_EDITOR_GAME_CE;
}

short forge_editor_game_type_count(
	void)
{
	unsigned char game = forge_editor_game_of_session();
	short index;
	short count = 0;

	for (index = 0; index < (short)NUMBEROF(forge_editor_game_types); index++)
		count += (forge_editor_game_types[index].games & game) ? 1 : 0;
	return count;
}

/* the session's map's game's nth game type: its index in the table */
static short forge_editor_game_type_table(
	short nth)
{
	unsigned char game = forge_editor_game_of_session();
	short index;

	for (index = 0; index < (short)NUMBEROF(forge_editor_game_types); index++)
	{
		if (!(forge_editor_game_types[index].games & game))
			continue;
		if (nth-- == 0)
			return index;
	}
	return NONE;
}

short forge_editor_game_type_of_word(
	char const *word)
{
	short nth;

	for (nth = 0; nth < forge_editor_game_type_count(); nth++)
	{
		if (!_stricmp(forge_editor_game_types[forge_editor_game_type_table(nth)].word, word))
			return nth;
	}
	return NONE;
}

boolean forge_editor_game_type_get(
	short nth,
	char const **word,
	char const **name)
{
	short index = forge_editor_game_type_table(nth);

	if (index == NONE)
		return FALSE;
	if (word)
		*word = forge_editor_game_types[index].word;
	if (name)
		*name = T(forge_editor_game_types[index].name);
	return TRUE;
}

/* the map's own netgame flags of a type (a CTF flag's of a team: index its
team; NONE any), the layout's left out */
static short forge_editor_map_flags(
	short type,
	short index)
{
	struct scenario *scenario = global_scenario_try_and_get();
	struct tag_block const *block;
	short count = 0;
	long flag_index;

	if (!scenario)
		return 0;
	block = scenario->netgame_flags.address == (void *)forge_netgame.flags ? &forge_netgame.original : &scenario->netgame_flags;
	for (flag_index = 0; flag_index < block->count; flag_index++)
	{
		struct scenario_netgame_flag const *flag = TAG_BLOCK_GET_ELEMENT(block, flag_index, struct scenario_netgame_flag);

		if (flag->type == type && (index == NONE || flag->team_index == index))
			count++;
	}
	return count;
}

/* the layout's game type objects of a kind (a CTF flag's of a team) */
static short forge_editor_layout_objectives(
	short kind,
	short channel)
{
	short index;
	short count = 0;

	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		if (forge_globals.spawns[index].kind == kind && (channel == NONE || forge_globals.spawns[index].channel == channel))
			count++;
	}
	return count;
}

short forge_editor_game_type_check(
	short nth,
	char *text,
	int size)
{
	short index = forge_editor_game_type_table(nth);
	short layout_spawns = forge_editor_layout_objectives(_forge_spawn_respawn, NONE) +
		forge_editor_layout_objectives(_forge_spawn_initial, NONE);
	int used = 0;
	short state = 1;

#define FORGE_EDITOR_SAY(...) do { if (used < size) used += snprintf(text + used, (size_t)(size - used), __VA_ARGS__); } while (0)
	if (size > 0)
		text[0] = 0;
	if (index == NONE)
		return 0;
	if (forge_editor_campaign_map())
	{
		FORGE_EDITOR_SAY("%s", "A campaign mission has no multiplayer game types: Firefight plays on it.");
		return 0;
	}
	switch (forge_editor_game_types[index].needs)
	{
	case _forge_editor_needs_flags:
	{
		short team;

		for (team = 0; team < 2; team++)
		{
			short layout = forge_editor_layout_objectives(_forge_spawn_flag, team);
			short own = forge_editor_map_flags(_netgame_flag_ctf_flag, team);

			if (!layout && !own)
			{
				FORGE_EDITOR_SAY("%s needs %s flag stand (Place > CTF Flag, %s). ", forge_editor_game_types[index].name,
					team ? "a blue" : "a red", team ? "team blue" : "team red");
				state = 0;
			}
			else if (!layout)
				FORGE_EDITOR_SAY("%s flag: the map's own stand (the layout has none). ", team ? "Blue" : "Red");
		}
		break;
	}
	case _forge_editor_needs_hills:
		if (!forge_editor_layout_objectives(_forge_spawn_hill, NONE))
		{
			if (forge_editor_map_flags(_netgame_flag_hill, NONE))
				FORGE_EDITOR_SAY("%s", "Hills: the map's own (the layout has no Hill Point). ");
			else
			{
				FORGE_EDITOR_SAY("%s", "King of the Hill needs a hill: Place > Hill Point. ");
				state = 0;
			}
		}
		break;
	case _forge_editor_needs_balls:
		if (!forge_editor_layout_objectives(_forge_spawn_oddball, NONE))
		{
			if (forge_editor_map_flags(_netgame_flag_oddball_ball_spawn, NONE))
				FORGE_EDITOR_SAY("%s", "Ball: the map's own spawn (the layout has no Oddball Spawn). ");
			else
			{
				FORGE_EDITOR_SAY("%s", "Oddball needs a ball spawn: Place > Oddball Spawn. ");
				state = 0;
			}
		}
		break;
	case _forge_editor_needs_race:
		if (forge_editor_layout_objectives(_forge_spawn_race, NONE) < 2)
		{
			if (forge_editor_map_flags(_netgame_flag_race_track, NONE) >= 2)
				FORGE_EDITOR_SAY("%s", "Race track: the map's own (the layout has fewer than two Race Checkpoints). ");
			else
			{
				FORGE_EDITOR_SAY("%s", "Race needs two checkpoints or more: Place > Race Checkpoint. ");
				state = 0;
			}
		}
		break;
	case _forge_editor_needs_territories:
		FORGE_EDITOR_SAY("%s", "Territories: the map's own (a layout cannot move them yet). ");
		break;
	}
	if (!layout_spawns)
		FORGE_EDITOR_SAY("%s", "Spawns: the map's own (the layout has no Respawn Point or Initial Spawn).");
	else
		FORGE_EDITOR_SAY("Spawns: the layout's %d.", layout_spawns);
#undef FORGE_EDITOR_SAY
	return state;
}

boolean forge_editor_play_game(
	short nth,
	short bots,
	char const *file_name,
	char *why,
	int why_size)
{
	short index = forge_editor_game_type_table(nth);
	short map_index;
	char file[FORGE_FILE_NAME_SIZE];
	struct game_variant variant;
	char check[256];

	if (why_size > 0)
		why[0] = 0;
	snprintf(file, sizeof(file), "%s", file_name ? file_name : "");
	map_index = forge_map_of_short(forge_editor_map_short());
	if (index == NONE || map_index == NONE)
	{
		snprintf(why, (size_t)why_size, "%s", index == NONE ? "no such game type for this map's game" : "this map is not one of the lobby's");
		return FALSE;
	}
	if (!file[0])
	{
		snprintf(why, (size_t)why_size, "%s", "save the layout first");
		return FALSE;
	}
	if (!forge_editor_game_type_check(nth, check, sizeof(check)))
	{
		snprintf(why, (size_t)why_size, "%s", check);
		return FALSE;
	}
	forge_modes_game_request(FORGE_MODE_REQUEST_NONE);
	/* (as Multiplayer > Split Screen starts a local game - its server adds
	the bots the settings ask for, network_server_manager.c - on this map
	with the game type, the layout its map variant played: network_test.c's
	"local:" game, which Halo 2's menu starts its local games with; from
	the main menu, so this session is left first) */
	if (!forge_editor_play.saved)
	{
		short variable;

		for (variable = 0; variable < FORGE_EDITOR_PLAY_VARIABLES; variable++)
		{
			char const *value = getenv(forge_editor_play_variables[variable]);

			forge_editor_play.had[variable] = value != NULL;
			snprintf(forge_editor_play.value[variable], sizeof(forge_editor_play.value[variable]), "%s", value ? value : "");
		}
		forge_editor_play.saved = TRUE;
	}
	{
		char count[16];

		snprintf(count, sizeof(count), "%d", PIN(bots, 0, 15));
		setenv("HALO_BOTS", count, 1);
	}
	setenv("HALO_NETWORK_TEST_MAP_VARIANT", file, 1);
	setenv("HALO_H2_LOBBY", "0", 1);
	snprintf(forge_editor_play.map, sizeof(forge_editor_play.map), "%s", forge_maps[map_index].path);
	snprintf(forge_editor_play.file, sizeof(forge_editor_play.file), "%s", file);
	forge_editor_play.pending = TRUE;
	forge_editor_play.pending_since = system_milliseconds();
	{
		void network_test_request(char const *map, char const *variant, int local);

		network_test_request(forge_maps[map_index].path, !strcmp(forge_editor_game_types[index].word, "assault") ? "invasion" :
			forge_editor_game_types[index].word, 1);
	}
	csmemset(&variant, 0, sizeof(variant));
	forge_editor_game_types[index].build(&variant);
	main_goto_main_menu();
	platform_log("forge editor: play from here: a %s game (%s) of %s on %s, %d bots, a local game from the main menu; %s",
		forge_editor_game_types[index].name, variant.universal_variant.teams ? "teams" : "free for all", forge_editor_map_short(), file,
		(int)PIN(bots, 0, 15), check);
	return TRUE;
}

/* (editor6, the pause menus' BACK TO EDITOR) whether a game is played from
Ark Editor and it can come back */
boolean forge_editor_back_offered(
	void)
{
	return ark_editor_enabled() && forge_editor_game_playing() && (forge_globals.game_map[0] || forge_editor_play.map[0]);
}

boolean forge_editor_back(
	char *why,
	int why_size)
{
	short map_index;
	char file[FORGE_FILE_NAME_SIZE];

	if (why_size > 0)
		why[0] = 0;
	if ((!forge_globals.game_active || !forge_globals.game_map[0]) && !forge_editor_play.map[0])
	{
		snprintf(why, (size_t)why_size, "%s", "no game of a layout is playing");
		return FALSE;
	}
	map_index = forge_map_of_word(forge_globals.game_active && forge_globals.game_map[0] ? forge_globals.game_map :
		forge_editor_play.map);
	if (map_index == NONE)
	{
		snprintf(why, (size_t)why_size, "%s", "this map is not one of the lobby's");
		return FALSE;
	}
	/* (copied: the game's start clears the global) */
	snprintf(file, sizeof(file), "%s", forge_globals.variant_file[0] ? forge_globals.variant_file : forge_editor_play.file);
	forge_modes_game_request(FORGE_MODE_REQUEST_NONE);
	/* (editor6: a game type's local game - its server and client let go,
	as leaving a split screen game does - and its settings as they were) */
	forge_editor_play_variables_restore();
	forge_editor_play.pending = FALSE;
	forge_editor_play.map[0] = 0;
	forge_editor_play.file[0] = 0;
	if (game_connection() != _game_connection_local)
	{
		platform_log("forge editor: back from a local game: its server and client let go");
		dispose_global_network_game_server();
		dispose_global_network_game_client();
		game_connection_set(_game_connection_local);
	}
	if (!forge_game_start(map_index, file, why, why_size))
		return FALSE;
	platform_log("forge editor: back to the editor: a Forge session of %s on %s", forge_globals.game_map, file[0] ? file : "a new layout");
	return TRUE;
}

boolean forge_editor_campaign_map(
	void)
{
	return forge_campaign_map();
}

boolean forge_editor_halo2_map(
	void)
{
	if (!forge_globals.game_active || global_scenario_index == NONE || !tag_get_name(global_scenario_index))
		return FALSE;
	return forge_map_halo2(forge_map_of_level(tag_get_name(global_scenario_index)));
}

/* the Firefight settings' rows (forge_files.h struct forge_file_firefight_settings) */
static char const *const forge_editor_difficulty_names[] = { N_("EASY"), N_("NORMAL"), N_("HEROIC"), N_("LEGENDARY") };
static char const *const forge_editor_ramp_names[] = { N_("OFF"), N_("EACH SET"), N_("EACH ROUND") };
static char const *const forge_editor_skull_mode_names[] = { N_("OFF"), N_("ONE MORE EACH SET"), N_("ALL FROM THE START") };

short forge_editor_settings_rows(
	char (*rows)[FORGE_EDITOR_SETTINGS_SIZE],
	short capacity)
{
	struct forge_file_firefight_settings const *ff = &forge_globals.mode_settings.firefight;
	short count = 0;

	if (!forge_editor_active() || capacity <= 0)
		return 0;
#define FORGE_EDITOR_ROW(...) do { if (count < capacity) snprintf(rows[count++], FORGE_EDITOR_SETTINGS_SIZE, __VA_ARGS__); } while (0)
	if (ff->sets)
		FORGE_EDITOR_ROW("%s: %d", T("SETS"), ff->sets);
	else
		FORGE_EDITOR_ROW("%s: %s", T("SETS"), T("ENDLESS"));
	FORGE_EDITOR_ROW("%s: %d", T("ROUNDS A SET"), ff->rounds);
	FORGE_EDITOR_ROW("%s: %d", T("WAVES A ROUND"), ff->waves);
	if (ff->lives)
		FORGE_EDITOR_ROW("%s: %d", T("LIVES"), ff->lives);
	else
		FORGE_EDITOR_ROW("%s: %s", T("LIVES"), T("UNLIMITED"));
	FORGE_EDITOR_ROW("%s: %d", T("LIVES BACK A ROUND"), ff->lives_per_round);
	FORGE_EDITOR_ROW("%s: %s", T("DIFFICULTY"), T(forge_editor_difficulty_names[ff->difficulty % 4]));
	FORGE_EDITOR_ROW("%s: %s", T("DIFFICULTY RAMP"), T(forge_editor_ramp_names[ff->ramp % 3]));
	FORGE_EDITOR_ROW("%s: %s", T("SKULLS"), T(forge_editor_skull_mode_names[ff->skull_mode % 3]));
	if (ff->round_minutes)
		FORGE_EDITOR_ROW("%s: %d %s", T("ROUND TIME"), ff->round_minutes, T("MIN"));
	else
		FORGE_EDITOR_ROW("%s: %s", T("ROUND TIME"), T("OFF"));
	FORGE_EDITOR_ROW("%s: %s", T("TIME RUN OUT"), ff->round_time_rule ? T("A LIFE LOST") : T("GAME OVER"));
	FORGE_EDITOR_ROW("%s: %s", T("ALLIED AI"), ff->allies ? T("ON") : T("OFF"));
	FORGE_EDITOR_ROW("%s: %s", T("WEAPONS BACK BETWEEN ROUNDS"), ff->resupply ? T("ON") : T("OFF"));
#undef FORGE_EDITOR_ROW
	return count;
}

boolean forge_editor_settings_step(
	short row,
	short step)
{
	struct forge_file_firefight_settings *ff = &forge_globals.mode_settings.firefight;
	int by = step < 0 ? -1 : 1;

	if (!forge_editor_active() || step == 0)
		return FALSE;
	switch (row)
	{
	case 0: ff->sets = (unsigned char)forge_mode_step_within(ff->sets, 0, 5, 1, (short)by); break;
	case 1: ff->rounds = (unsigned char)forge_mode_step_within(ff->rounds, 1, 5, 1, (short)by); break;
	case 2: ff->waves = (unsigned char)forge_mode_step_within(ff->waves, 1, 5, 1, (short)by); break;
	case 3: ff->lives = (unsigned char)forge_mode_step_within(ff->lives, 0, 30, 1, (short)by); break;
	case 4: ff->lives_per_round = (unsigned char)forge_mode_step_within(ff->lives_per_round, 0, 3, 1, (short)by); break;
	case 5: ff->difficulty = (unsigned char)forge_mode_step_within(ff->difficulty, 0, 3, 1, (short)by); break;
	case 6: ff->ramp = (unsigned char)forge_mode_step_within(ff->ramp, 0, 2, 1, (short)by); break;
	case 7: ff->skull_mode = (unsigned char)forge_mode_step_within(ff->skull_mode, 0, 2, 1, (short)by); break;
	case 8:
		/* (off, 3 to 15 minutes) */
		if (ff->round_minutes == 0)
			ff->round_minutes = by > 0 ? 3 : 15;
		else if (by > 0)
			ff->round_minutes = (unsigned char)(ff->round_minutes >= 15 ? 0 : ff->round_minutes + 1);
		else
			ff->round_minutes = (unsigned char)(ff->round_minutes <= 3 ? 0 : ff->round_minutes - 1);
		break;
	case 9: ff->round_time_rule = (unsigned char)!ff->round_time_rule; break;
	case 10: ff->allies = (unsigned char)!ff->allies; break;
	case 11: ff->resupply = (unsigned char)!ff->resupply; break;
	default: return FALSE;
	}
	platform_log("forge editor: Firefight settings: sets %d rounds %d waves %d lives %d (+%d a round) difficulty %d ramp %d skulls %d "
		"round %d min (rule %d) allies %d resupply %d", ff->sets, ff->rounds, ff->waves, ff->lives, ff->lives_per_round, ff->difficulty,
		ff->ramp, ff->skull_mode, ff->round_minutes, ff->round_time_rule, ff->allies, ff->resupply);
	return TRUE;
}

short forge_editor_squad_missing(
	short squad,
	char *missing,
	int size)
{
	if (size > 0)
		missing[0] = 0;
	if (global_scenario_index == NONE || squad < 0 || squad >= NUMBER_OF_FORGE_MODE_SQUADS)
		return 0;
	/* (a Halo 2 mission: its own characters, forge_modes_h2.inc's names) */
	if (forge_editor_halo2_map())
		return forge_modes_h2_composition_missing(forge_modes_squads[squad].composition, missing, size);
	/* (a character the map lacks that a Firefight's mode pack brings as the
	game starts - mode_covenant's grunts, jackals, elites and hunters - is
	not missing: the pack is not loaded in the editor's own session) */
	{
		char text[256];
		char *part;
		char *next = NULL;
		short count = 0;

		snprintf(text, sizeof(text), "%s", forge_modes_squads[squad].composition ? forge_modes_squads[squad].composition : "");
		for (part = strtok_r(text, ",", &next); part; part = strtok_r(NULL, ",", &next))
		{
			char *colon = strchr(part, ':');
			if (colon)
				*colon = 0;
			while (*part == ' ')
				part++;
			if (!*part || !command_squad_composition_missing(part, NULL, 0))
				continue;
			/* (command.c firefight_mode_packs: the Covenant pack brings the characters) */
			if (scene_packs_recipe_has_tag_named("mode_covenant", part))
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
}

char const *forge_editor_squad_name(
	short squad)
{
	if (squad < 0 || squad >= NUMBER_OF_FORGE_MODE_SQUADS)
		return "";
	return T(forge_mode_squad_names[squad]);
}

/* ---- the objects (Forge's placed objects: the pickups among them) */

static boolean forge_editor_palette_offered(
	short category)
{
	return category == _forge_category_weapons || category == _forge_category_equipment || category == _forge_category_vehicles ||
		category == _forge_category_scenery;
}

short forge_editor_palette_count(
	void)
{
	short index;
	short count = 0;

	if (!forge_editor_active())
		return 0;
	forge_palette_ready();
	for (index = 0; index < forge_globals.palette_count; index++)
		count += forge_editor_palette_offered(forge_globals.palette[index].category) ? 1 : 0;
	return count;
}

boolean forge_editor_palette_get(
	short index,
	struct forge_editor_palette_entry *entry)
{
	short at;
	short count = 0;

	if (!forge_editor_active() || index < 0)
		return FALSE;
	forge_palette_ready();
	for (at = 0; at < forge_globals.palette_count; at++)
	{
		if (!forge_editor_palette_offered(forge_globals.palette[at].category))
			continue;
		if (count++ == index)
		{
			csmemset(entry, 0, sizeof(*entry));
			entry->index = index;
			entry->category = forge_globals.palette[at].category;
			entry->tag_index = forge_globals.palette[at].tag_index;
			snprintf(entry->name, sizeof(entry->name), "%s", forge_globals.palette[at].name);
			return TRUE;
		}
	}
	return FALSE;
}

static short forge_editor_palette_index_of_tag(
	long tag_index)
{
	short at;
	short count = 0;

	for (at = 0; at < forge_globals.palette_count; at++)
	{
		if (!forge_editor_palette_offered(forge_globals.palette[at].category))
			continue;
		if (forge_globals.palette[at].tag_index == tag_index)
			return count;
		count++;
	}
	return NONE;
}

static void forge_editor_object_fill(
	struct forge_placed const *placed,
	struct forge_editor_object *object)
{
	struct forge_transform home;
	short entry = forge_palette_of_tag(placed->tag_index);

	csmemset(object, 0, sizeof(*object));
	object->id = placed->id;
	object->object_index = placed->object_index;
	object->tag_index = placed->tag_index;
	object->palette = forge_editor_palette_index_of_tag(placed->tag_index);
	object->category = entry != NONE ? forge_globals.palette[entry].category : (short)NONE;
	object->alive = forge_object_alive(placed->object_index);
	if (placed->has_home)
		home = placed->home;
	else if (object->alive)
		forge_transform_get(placed->object_index, &home);
	else
		csmemset(&home, 0, sizeof(home));
	object->position = home.position;
	object->yaw = RADIANS_TO_DEGREES(arctangent(home.forward.j, home.forward.i));
	/* (where it is now, when it is: a pickup that fell) */
	if (object->alive)
	{
		struct forge_transform now;

		forge_transform_get(placed->object_index, &now);
		object->now = now.position;
	}
	else
		object->now = home.position;
	if (entry != NONE)
		snprintf(object->name, sizeof(object->name), "%s", forge_globals.palette[entry].name);
	else
		forge_tag_readable_name(placed->tag_index, object->name, sizeof(object->name));
}

short forge_editor_object_count(
	void)
{
	if (!forge_editor_active())
		return 0;
	forge_placed_update();
	return (short)MIN(forge_globals.placed_count, FORGE_MAXIMUM_OBJECTS);
}

boolean forge_editor_object_get(
	short index,
	struct forge_editor_object *object)
{
	if (index < 0 || index >= forge_editor_object_count())
		return FALSE;
	forge_palette_ready();
	forge_editor_object_fill(&forge_globals.placed[index], object);
	return TRUE;
}

static struct forge_placed *forge_editor_placed_of_id(
	long id)
{
	short index;

	if (!forge_editor_active() || id == NONE || !id)
		return NULL;
	for (index = 0; index < forge_globals.placed_count && index < FORGE_MAXIMUM_OBJECTS; index++)
		if (forge_globals.placed[index].id == id)
			return &forge_globals.placed[index];
	return NULL;
}

boolean forge_editor_object_of_id(
	long id,
	struct forge_editor_object *object)
{
	struct forge_placed const *placed = forge_editor_placed_of_id(id);

	if (!placed)
		return FALSE;
	forge_palette_ready();
	forge_editor_object_fill(placed, object);
	return TRUE;
}

long forge_editor_object_add(
	short palette,
	real_point3d const *position,
	real yaw,
	boolean ground,
	char *why,
	int why_size)
{
	struct forge_editor_palette_entry entry;
	struct forge_transform home;
	long object_index;
	short refusal = _forge_place_ok;
	struct forge_placed *placed;

	if (why_size > 0)
		why[0] = 0;
	if (!forge_editor_palette_get(palette, &entry))
	{
		snprintf(why, (size_t)why_size, "%s", "no such object in the palette");
		return NONE;
	}
	forge_editor_home(position, yaw, ground, &home);
	/* (a little over the ground: it settles) */
	home.position.z += 0.1f;
	object_index = forge_place(entry.tag_index, &home.position, &home.forward, &home.up, TRUE, &refusal);
	if (object_index == NONE)
	{
		snprintf(why, (size_t)why_size, "%s", refusal == _forge_place_budget ? T("Budget full: %d objects. Delete one to place another.") :
			"it cannot be placed there");
		return NONE;
	}
	/* (forge_place put it in the layout's table) */
	placed = forge_placed_of_object(object_index);
	if (!placed)
		return NONE;
	placed->home = home;
	placed->has_home = TRUE;
	platform_log("forge editor: placed %s (#%ld) at %.2f %.2f %.2f yaw %.0f", entry.name, placed->id, home.position.x, home.position.y,
		home.position.z, yaw);
	return placed->id;
}

boolean forge_editor_object_move(
	long id,
	real_point3d const *position,
	boolean ground)
{
	struct forge_placed *placed = forge_editor_placed_of_id(id);
	real_point3d where = *position;
	short axis;

	if (!placed || !forge_object_alive(placed->object_index))
		return FALSE;
	for (axis = 0; axis < 3; axis++)
	{
		real coordinate = axis == 0 ? where.x : axis == 1 ? where.y : where.z;

		if (!(coordinate > -FORGE_FILE_MAXIMUM_COORDINATE + 1.f && coordinate < FORGE_FILE_MAXIMUM_COORDINATE - 1.f))
			return FALSE;
	}
	if (ground)
		forge_spawn_grounded(&where);
	where.z += 0.1f;
	placed->home.position = where;
	placed->has_home = TRUE;
	object_set_position(placed->object_index, &where, &placed->home.forward, &placed->home.up);
	forge_settle(placed->object_index);
	return TRUE;
}

boolean forge_editor_object_turn(
	long id,
	real yaw)
{
	struct forge_placed *placed = forge_editor_placed_of_id(id);
	real radians = DEGREES_TO_RADIANS(yaw);
	struct object_datum *object;

	if (!placed || !(object = object_try_and_get(placed->object_index)))
		return FALSE;
	placed->home.forward.i = cosine(radians);
	placed->home.forward.j = sine(radians);
	placed->home.forward.k = 0.f;
	placed->home.up = *global_up3d;
	if (!placed->has_home)
	{
		placed->home.position = object->object.position;
		placed->has_home = TRUE;
	}
	object_set_position(placed->object_index, &placed->home.position, &placed->home.forward, &placed->home.up);
	return TRUE;
}

boolean forge_editor_object_delete(
	long id)
{
	struct forge_placed *placed = forge_editor_placed_of_id(id);
	long object_index;

	if (!placed)
		return FALSE;
	object_index = placed->object_index;
	if (forge_globals.held_object_index == object_index)
		forge_globals.held_object_index = NONE;
	if (forge_object_alive(object_index))
		forge_delete(object_index);
	else
		forge_placed_remove((short)(placed - forge_globals.placed));
	return TRUE;
}

/* ---- the lobby camera */

static struct forge_spawn *forge_editor_lobby_camera(
	void)
{
	short index;

	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
		if (forge_globals.spawns[index].kind == _forge_mode_marker_camera)
			return &forge_globals.spawns[index];
	return NULL;
}

long forge_editor_lobby_camera_set(
	void)
{
	real_point3d position;
	real_vector3d forward;
	real yaw, pitch;
	struct forge_spawn *spawn;

	if (!forge_editor_active() || !forge_editor_camera_get(&position, &forward))
		return NONE;
	yaw = RADIANS_TO_DEGREES(arctangent(forward.j, forward.i));
	pitch = RADIANS_TO_DEGREES(arctangent(forward.k, square_root(forward.i * forward.i + forward.j * forward.j)));
	spawn = forge_editor_lobby_camera();
	if (!spawn)
	{
		long id = forge_editor_marker_add(_forge_mode_marker_camera, &position, yaw, FALSE);

		if (id == NONE)
			return NONE;
		spawn = forge_spawn_of_id(id);
		if (!spawn)
			return NONE;
	}
	else
	{
		forge_editor_marker_move(spawn->id, &position, FALSE);
		forge_editor_marker_turn(spawn->id, yaw);
	}
	spawn->mode.radius = (unsigned char)PIN((int)(pitch + 0.5f) + FORGE_FILE_CAMERA_PITCH_OFFSET, 0, 2 * FORGE_FILE_CAMERA_PITCH_OFFSET);
	platform_log("forge editor: the lobby camera (#%ld) at %.2f %.2f %.2f, yaw %.0f pitch %.0f", spawn->id, position.x, position.y,
		position.z, yaw, pitch);
	return spawn->id;
}

boolean forge_editor_lobby_camera_get(
	real_point3d *position,
	real_vector3d *forward)
{
	struct forge_spawn const *spawn = forge_editor_lobby_camera();
	real pitch;

	if (!spawn)
		return FALSE;
	pitch = DEGREES_TO_RADIANS(forge_mode_camera_pitch(spawn));
	*position = spawn->home.position;
	forward->i = spawn->home.forward.i * cosine(pitch);
	forward->j = spawn->home.forward.j * cosine(pitch);
	forward->k = sine(pitch);
	return TRUE;
}

/* ---------- step 3 (Nov 10 2026): AI reachability, drop point clearance,
the starter layout */

#include "ai/path.h"

#define FORGE_EDITOR_REACH_PAIRS 32
#define FORGE_EDITOR_REACH_BOUNDS 300.f
#define FORGE_EDITOR_REACH_RADIUS 3.f

/* the reachability tests: a pair for every enemy zone and drop point from
the layout's first player spawn, tested one each time the checks run (a
path search is a few milliseconds); forgotten when the layout's walked
markers change (their hash) */
static struct
{
	unsigned long layout_hash;
	short pair_count;
	short tested;
	struct
	{
		long from_id, to_id;
		/* NONE untested, 0 no, 1 yes */
		short result;
	} pairs[FORGE_EDITOR_REACH_PAIRS];
} forge_editor_reach;

/* (82 KB: not the stack's) */
static struct path_state forge_editor_path_state;

/* the pathfinding point and surface under a marker's position */
static boolean forge_editor_pathfinding_point(
	real_point3d const *at,
	real_point3d *point,
	long *surface_index)
{
	real_point3d from = *at;
	real_vector3d down;
	struct collision_result collision;

	from.z += 1.f;
	down.i = 0.f;
	down.j = 0.f;
	down.k = -6.f;
	if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &from, &down, NONE,
		&collision))
	{
		return FALSE;
	}
	*point = collision.point;
	*surface_index = collision.surface_index;
	return TRUE;
}

/* whether the AI can walk from one point to another (the map's pathfinding
surfaces, a small biped's radius) */
static boolean forge_editor_reachable(
	real_point3d const *from,
	real_point3d const *to)
{
	struct path_input input;
	real_point3d p0, p1;
	long s0, s1;

	if (!forge_editor_pathfinding_point(from, &p0, &s0) || !forge_editor_pathfinding_point(to, &p1, &s1))
		return FALSE;
	path_input_new(&input, 0.2f, FALSE, NONE);
	path_input_set_start(&input, &p0, s0);
	path_input_set_search_bounds(&input, FORGE_EDITOR_REACH_BOUNDS);
	path_state_new(&input, &forge_editor_path_state, NULL);
	path_state_destination(&forge_editor_path_state, &p1, s1, FORGE_EDITOR_REACH_RADIUS);
	return path_state_find(&forge_editor_path_state);
}

static unsigned long forge_editor_hash_real(
	unsigned long hash,
	real value)
{
	long fixed = (long)(value * 16.f);

	return (hash ^ (unsigned long)fixed) * 16777619UL;
}

/* the pairs rebuilt when the walked markers changed; one untested pair
tested. The lines it adds to the checks */
static void forge_editor_reach_update(
	char (*lines)[FORGE_EDITOR_CHECK_SIZE],
	short capacity,
	short *count)
{
	unsigned long hash = 2166136261UL;
	struct forge_spawn const *start = NULL;
	short index;
	short unreachable = 0;

	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];

		if (spawn->kind != _forge_spawn_respawn && spawn->kind != _forge_spawn_initial && spawn->kind != _forge_mode_marker_ai_zone &&
			spawn->kind != _forge_mode_marker_bonus_round && spawn->kind != _forge_mode_marker_drop_point &&
			spawn->kind != _forge_mode_marker_base)
		{
			continue;
		}
		hash = (hash ^ (unsigned long)spawn->kind) * 16777619UL;
		hash = (hash ^ (unsigned long)spawn->id) * 16777619UL;
		hash = forge_editor_hash_real(hash, spawn->home.position.x);
		hash = forge_editor_hash_real(hash, spawn->home.position.y);
		hash = forge_editor_hash_real(hash, spawn->home.position.z);
		if ((spawn->kind == _forge_spawn_initial && (!start || start->kind != _forge_spawn_initial)) ||
			(spawn->kind == _forge_spawn_respawn && !start))
		{
			start = spawn;
		}
	}
	if (hash != forge_editor_reach.layout_hash)
	{
		forge_editor_reach.layout_hash = hash;
		forge_editor_reach.pair_count = 0;
		forge_editor_reach.tested = 0;
		/* (a Halo 2 mission's level has no Halo CE pathfinding surfaces to
		speak of - its AI walks Halo 2's own navigation mesh, h2_ai.c -: no
		pairs, nothing said) */
		if (forge_editor_halo2_map())
			start = NULL;
		for (index = 0; start && index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE &&
			forge_editor_reach.pair_count < FORGE_EDITOR_REACH_PAIRS; index++)
		{
			struct forge_spawn const *spawn = &forge_globals.spawns[index];

			if (spawn->kind != _forge_mode_marker_ai_zone && spawn->kind != _forge_mode_marker_bonus_round &&
				spawn->kind != _forge_mode_marker_drop_point && spawn->kind != _forge_mode_marker_base)
			{
				continue;
			}
			forge_editor_reach.pairs[forge_editor_reach.pair_count].from_id = start->id;
			forge_editor_reach.pairs[forge_editor_reach.pair_count].to_id = spawn->id;
			forge_editor_reach.pairs[forge_editor_reach.pair_count].result = NONE;
			forge_editor_reach.pair_count++;
		}
	}
	/* (one pair tested) */
	for (index = 0; index < forge_editor_reach.pair_count; index++)
	{
		if (forge_editor_reach.pairs[index].result == NONE)
		{
			struct forge_spawn *from = forge_editor_spawn(forge_editor_reach.pairs[index].from_id);
			struct forge_spawn *to = forge_editor_spawn(forge_editor_reach.pairs[index].to_id);

			forge_editor_reach.pairs[index].result = from && to && forge_editor_reachable(&from->home.position, &to->home.position) ? 1 : 0;
			forge_editor_reach.tested++;
			if (!forge_editor_reach.pairs[index].result)
			{
				char name[64] = "?";

				if (to)
					forge_mode_marker_name(to, name, sizeof(name));
				platform_log("forge editor: the AI cannot walk from #%ld to #%ld (%s)", forge_editor_reach.pairs[index].from_id,
					forge_editor_reach.pairs[index].to_id, name);
			}
			break;
		}
	}
	for (index = 0; index < forge_editor_reach.pair_count; index++)
		if (forge_editor_reach.pairs[index].result == 0)
			unreachable++;
#define FORGE_EDITOR_CHECK(...) do { if (*count < capacity) snprintf(lines[(*count)++], FORGE_EDITOR_CHECK_SIZE, __VA_ARGS__); } while (0)
	if (unreachable)
		FORGE_EDITOR_CHECK("%d %s", unreachable, "zone(s)/drop point(s)/base(s) the AI cannot walk to from the first spawn.");
	if (forge_editor_reach.tested < forge_editor_reach.pair_count)
		FORGE_EDITOR_CHECK("%s %d/%d", "Checking the AI's paths...", forge_editor_reach.tested, forge_editor_reach.pair_count);
#undef FORGE_EDITOR_CHECK
}

short forge_editor_marker_reachable(
	long id)
{
	short index;

	for (index = 0; index < forge_editor_reach.pair_count; index++)
		if (forge_editor_reach.pairs[index].to_id == id)
			return forge_editor_reach.pairs[index].result;
	return NONE;
}

boolean forge_editor_drop_point_clear(
	long id,
	char *why,
	int why_size)
{
	struct forge_spawn const *spawn = forge_editor_spawn(id);
	/* (the ship comes down from COMMAND_PATH_APPROACH over the spot, and is
	wide: straight up, and four ways out and up) */
	static real_vector3d const rays[] = { { 0.f, 0.f, 12.f }, { 6.f, 0.f, 9.f }, { -6.f, 0.f, 9.f }, { 0.f, 6.f, 9.f }, { 0.f, -6.f, 9.f } };
	real_point3d from;
	struct collision_result collision;
	size_t ray;

	if (why_size > 0)
		why[0] = 0;
	if (!spawn || spawn->kind != _forge_mode_marker_drop_point)
		return TRUE;
	from = spawn->home.position;
	from.z += 0.5f;
	for (ray = 0; ray < NUMBEROF(rays); ray++)
	{
		if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit), &from, &rays[ray],
			NONE, &collision))
		{
			snprintf(why, (size_t)why_size, "the map is %.1f wu %s", (double)(rays[ray].k * collision.t), ray == 0 ? "over it" : "over its side");
			return FALSE;
		}
	}
	return TRUE;
}

short forge_editor_template_firefight(
	real_point3d const *position,
	real_vector3d const *forward_in)
{
	real_vector3d forward = *forward_in, left;
	real yaw;
	short step;
	short placed = 0;

	if (!forge_editor_active())
		return 0;
	forward.k = 0.f;
	if (normalize3d(&forward) < 0.001f)
		forward = *global_forward3d;
	left.i = -forward.j;
	left.j = forward.i;
	left.k = 0.f;
	yaw = RADIANS_TO_DEGREES((real)atan2(forward.j, forward.i));
	for (step = -1; step <= 1; step++)
	{
		real_point3d where = *position;

		where.x += left.i * 3.f * (real)step;
		where.y += left.j * 3.f * (real)step;
		if (!forge_editor_ground(&where))
			where.z -= 1.f;
		if (forge_editor_marker_add(step == 0 ? _forge_spawn_initial : _forge_spawn_respawn, &where, yaw, TRUE) != NONE)
			placed++;
	}
	for (step = -1; step <= 1; step++)
	{
		real_point3d where = *position;

		where.x += forward.i * 30.f + left.i * 12.f * (real)step;
		where.y += forward.j * 30.f + left.j * 12.f * (real)step;
		if (!forge_editor_ground(&where))
			where.z -= 1.f;
		if (forge_editor_marker_add(_forge_mode_marker_ai_zone, &where, yaw + 180.f, TRUE) != NONE)
			placed++;
	}
	{
		real_point3d where = *position;

		where.x += forward.i * 45.f;
		where.y += forward.j * 45.f;
		if (!forge_editor_ground(&where))
			where.z -= 1.f;
		if (forge_editor_marker_add(_forge_mode_marker_drop_point, &where, yaw + 180.f, TRUE) != NONE)
			placed++;
	}
	platform_log("forge editor: the Firefight starter layout placed at %.1f %.1f %.1f: %d markers", position->x, position->y, position->z, placed);
	return placed;
}

/* ---------- File Share (step 3) */

boolean forge_editor_shared(
	void)
{
	if (!forge_editor_active() || !forge_globals.variant_file[0])
		return FALSE;
	return p2p_fileshare_marked(P2P_FILESHARE_KIND_MAP_VARIANT, forge_editor_map_short(), forge_globals.variant_file) != 0;
}

boolean forge_editor_share(
	boolean on,
	char *why,
	int why_size)
{
	int outcome;

	if (why_size > 0)
		why[0] = 0;
	if (!forge_editor_active())
		return FALSE;
	if (!forge_globals.variant_file[0])
	{
		snprintf(why, (size_t)why_size, "%s", "save the layout first");
		return FALSE;
	}
	outcome = p2p_fileshare_mark(P2P_FILESHARE_KIND_MAP_VARIANT, forge_editor_map_short(), forge_globals.variant_file, on ? 1 : 0);
	if (outcome != P2P_FILESHARE_DONE)
	{
		snprintf(why, (size_t)why_size, "%s", p2p_fileshare_outcome_text(outcome));
		return FALSE;
	}
	platform_log("forge editor: %s/%s %s with friends (File Share)", forge_editor_map_short(), forge_globals.variant_file,
		on ? "shared" : "no longer shared");
	return TRUE;
}

boolean forge_editor_export(
	char *path,
	int path_size,
	char *why,
	int why_size)
{
	if (why_size > 0)
		why[0] = 0;
	if (path_size > 0)
		path[0] = 0;
	if (!forge_editor_active())
		return FALSE;
	if (!forge_globals.variant_file[0])
	{
		snprintf(why, (size_t)why_size, "%s", "save the layout first");
		return FALSE;
	}
	/* (forge_store.c: the port's own files, outside the game's path
	translation) */
	if (!forge_store_export(forge_editor_map_short(), forge_globals.variant_file, path, path_size, why, why_size))
		return FALSE;
	platform_log("forge editor: exported %s", path);
	return TRUE;
}

/* ---------- step 4 (Nov 10 2026): the layouts' list, another map, a new
layout, the end */

short forge_editor_layouts(
	char (*files)[FORGE_EDITOR_FILE_SIZE],
	char (*titles)[FORGE_EDITOR_TITLE_SIZE],
	short capacity)
{
	static struct forge_store_entry entries[32];
	int count;
	short index;
	short listed = 0;

	if (!forge_editor_active() || !forge_editor_map_short()[0])
		return 0;
	count = forge_store_list(forge_editor_map_short(), entries, (int)NUMBEROF(entries));
	for (index = 0; index < count && listed < capacity; index++)
	{
		if (entries[index].damaged)
			continue;
		snprintf(files[listed], FORGE_EDITOR_FILE_SIZE, "%s", entries[index].file_name);
		snprintf(titles[listed], FORGE_EDITOR_TITLE_SIZE, "%s", entries[index].title);
		listed++;
	}
	return listed;
}

boolean forge_editor_open_map(
	short map_index,
	char const *file_name,
	char *why,
	int why_size)
{
	char file[FORGE_FILE_NAME_SIZE];

	if (why_size > 0)
		why[0] = 0;
	snprintf(file, sizeof(file), "%s", file_name ? file_name : "");
	if (map_index < 0 || map_index >= forge_map_count() || !forge_map_available(map_index))
	{
		snprintf(why, (size_t)why_size, "%s", "that map is not here");
		return FALSE;
	}
	forge_modes_game_request(FORGE_MODE_REQUEST_NONE);
	if (!forge_game_start(map_index, file, why, why_size))
		return FALSE;
	platform_log("forge editor: a Forge session of %s on %s", forge_map_path(map_index), file[0] ? file : "a new layout");
	return TRUE;
}

void forge_editor_new(
	void)
{
	forge_globals.variant_title[0] = 0;
	forge_globals.variant_file[0] = 0;
}

void forge_editor_quit(
	void)
{
	platform_log("forge editor: quit asked for: exiting");
	exit(EXIT_SUCCESS);
}

/* the editor's view: markers not drawn (hidden one by one, or every
boundary); nothing of the layout changes */
#define FORGE_EDITOR_HIDDEN_MOST 64
static struct
{
	long ids[FORGE_EDITOR_HIDDEN_MOST];
	short count;
	boolean boundaries_off;
} forge_editor_view;

static boolean forge_editor_spawn_hidden(
	struct forge_spawn const *spawn)
{
	short index;

	if (!forge_editor_view.count && !forge_editor_view.boundaries_off)
		return FALSE;
	if (!ark_editor_active())
		return FALSE;
	if (forge_editor_view.boundaries_off && spawn->kind == _forge_mode_marker_boundary)
		return TRUE;
	for (index = 0; index < forge_editor_view.count; index++)
		if (forge_editor_view.ids[index] == spawn->id)
			return TRUE;
	return FALSE;
}

boolean forge_editor_marker_hidden(
	long id)
{
	short index;

	for (index = 0; index < forge_editor_view.count; index++)
		if (forge_editor_view.ids[index] == id)
			return TRUE;
	return FALSE;
}

void forge_editor_marker_hide(
	long id,
	boolean hidden)
{
	short index;

	for (index = 0; index < forge_editor_view.count; index++)
	{
		if (forge_editor_view.ids[index] == id)
		{
			if (!hidden)
				forge_editor_view.ids[index] = forge_editor_view.ids[--forge_editor_view.count];
			return;
		}
	}
	if (hidden && forge_editor_view.count < FORGE_EDITOR_HIDDEN_MOST)
		forge_editor_view.ids[forge_editor_view.count++] = id;
}

void forge_editor_view_reset(
	void)
{
	forge_editor_view.count = 0;
}

void forge_editor_boundaries_show(
	boolean shown)
{
	forge_editor_view.boundaries_off = !shown;
}
