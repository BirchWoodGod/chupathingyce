/*
FORGE_CAMPAIGN.INC

The mode layouts on the campaign's missions (included by forge.c after
forge_modes.inc, for its statics): a Forge game - Ark Editor's session, or
the FIREFIGHT game played on a layout - on a Halo CE campaign map
(forge_map_campaign: levels\a30\a30 and the rest, after the lobby's maps in
forge_maps). The map is read as it is, nothing of it converted or written;
what changes is the game run on it:

- as the game begins (its first ticks) the mission's own scripts are ended
  and its AI erased, as the Halo 2 test range does (h2_range.c): no mission
  plays under the Firefight, no encounter's squads walk into it, its opening
  cinematic is stopped with its script; the player's input, camera and HUD
  are given back in case a script had taken them;
- the layout's BOUNDARIES (forge_mode_markers.inc, file version 9) are
  enforced in play, on any map: a player inside a KILL ZONE dies at once (as
  in a map's own kill volumes); one inside a WALL (a soft barrier) is told
  to RETURN TO THE BATTLEFIELD and dies when FORGE_BOUNDARY_RETURN_SECONDS
  run out, as Reach's soft kill boundaries do. The monitor flies through
  them; the AI the modes make stays with the players.

Nothing here runs outside a Forge game (forge_globals.game_active).
*/

#define FORGE_BOUNDARY_RETURN_SECONDS 10
#define FORGE_CAMPAIGN_CLEAR_TICK 0
/* the clear watched this long for scripts that begin late, cleared at most this often */
#define FORGE_CAMPAIGN_CLEAR_WATCH_TICKS (20 * TICKS_PER_SECOND)
#define FORGE_CAMPAIGN_CLEARS_MOST 4

static struct
{
	/* the mission's scripts and AI gone for this map; how many times they
	were cleared (a script that began late is cleared again) */
	boolean cleared;
	short clears;
	/* the local player's time inside a wall: when it stepped in (0: out) */
	long inside_since;
	short said_seconds;
} forge_campaign;

/* whether the Forge game's map is a campaign mission */
static boolean forge_campaign_map(
	void)
{
	if (!forge_globals.game_active || global_scenario_index == NONE || !tag_get_name(global_scenario_index))
		return FALSE;
	return forge_map_campaign(forge_map_of_level(tag_get_name(global_scenario_index)));
}

/* (forge_map_loaded) */
static void forge_campaign_map_loaded(
	void)
{
	csmemset(&forge_campaign, 0, sizeof(forge_campaign));
}

/* the mission's scripts ended and its AI erased, once the game runs. Watched
for the first seconds: a mission's startup script that began after the first
clear (a load that stalled - the scene packs built on a first run - let a30's
opening cinematic run on, its camera becoming the editor's) is ended again
and the camera, input and HUD given back once more */
static void forge_campaign_clear_update(
	void)
{
	long hs_runtime_end_all_threads(void);
	long ended;

	if (!game_in_progress())
		return;
	if (game_time_get() < FORGE_CAMPAIGN_CLEAR_TICK)
		return;
	if (forge_campaign.cleared && (game_time_get() > FORGE_CAMPAIGN_CLEAR_WATCH_TICKS || forge_campaign.clears >= FORGE_CAMPAIGN_CLEARS_MOST))
		return;
	ended = hs_runtime_end_all_threads();
	if (forge_campaign.cleared && !ended)
		return;
	hs_compile_and_evaluate("ai_erase_all");
	/* (what a script may have taken before it was ended) */
	hs_compile_and_evaluate("cinematic_stop");
	hs_compile_and_evaluate("camera_control 0");
	hs_compile_and_evaluate("player_enable_input 1");
	hs_compile_and_evaluate("show_hud 1");
	hs_compile_and_evaluate("fade_in 0 0 0 0");
	forge_campaign.clears++;
	platform_log("forge campaign: %s: the mission's scripts ended (%ld thread%s) and its AI erased at tick %ld (a %s game on a campaign map; "
		"the game engine %s)%s", tag_get_name(global_scenario_index), ended, ended == 1 ? "" : "s", game_time_get(),
		forge_modes.running || forge_modes.pending ? "FIREFIGHT" : "Forge", game_engine_running() ? "running" : "NOT running",
		forge_campaign.cleared ? " - again: a script had begun after the first clear" : "");
	forge_campaign.cleared = TRUE;
}

/* whether a point is inside a boundary's box (its ground to its height) */
static boolean forge_boundary_contains(
	struct forge_spawn const *spawn,
	real_point3d const *point)
{
	real along, across, up;
	real_vector3d to;
	real a, c;

	forge_mode_boundary_extents(spawn, &along, &across, &up);
	to.i = point->x - spawn->home.position.x;
	to.j = point->y - spawn->home.position.y;
	to.k = point->z - spawn->home.position.z;
	if (to.k < -0.5f || to.k > up * 2.f)
		return FALSE;
	a = to.i * spawn->home.forward.i + to.j * spawn->home.forward.j;
	c = -to.i * spawn->home.forward.j + to.j * spawn->home.forward.i;
	return a >= -along && a <= along && c >= -across && c <= across;
}

/* the layout's boundaries on the local player (a Spartan, not the monitor) */
static void forge_campaign_boundaries_update(
	void)
{
	long player_index = forge_modes_local_player();
	struct unit_datum *unit;
	long unit_index;
	real_point3d point;
	short index;
	boolean in_wall = FALSE;

	if (player_index == NONE || forge_globals.active)
	{
		forge_campaign.inside_since = 0;
		return;
	}
	unit_index = player_get(player_index)->unit_index;
	unit = forge_modes_living_unit(unit_index);
	if (!unit)
	{
		forge_campaign.inside_since = 0;
		return;
	}
	object_get_origin(unit_index, &point);
	point.z += 0.3f;
	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];

		if (spawn->kind != _forge_mode_marker_boundary || !forge_boundary_contains(spawn, &point))
			continue;
		if (spawn->variant == FORGE_FILE_BOUNDARY_KILL)
		{
			platform_log("forge campaign: the player died in kill zone #%ld at %.2f %.2f %.2f", spawn->id, point.x, point.y, point.z);
			forge_modes_banner(T("OUT OF BOUNDS"), "", 3.f);
			unit_kill(unit_index);
			forge_campaign.inside_since = 0;
			return;
		}
		in_wall = TRUE;
	}
	if (!in_wall)
	{
		if (forge_campaign.inside_since)
			forge_modes.banner_until = 0;
		forge_campaign.inside_since = 0;
		return;
	}
	if (!forge_campaign.inside_since)
	{
		forge_campaign.inside_since = game_time_get() | 1;
		forge_campaign.said_seconds = NONE;
	}
	{
		long left = FORGE_BOUNDARY_RETURN_SECONDS - (game_time_get() - forge_campaign.inside_since) / TICKS_PER_SECOND;

		if (left <= 0)
		{
			platform_log("forge campaign: the player died outside the battlefield at %.2f %.2f %.2f", point.x, point.y, point.z);
			forge_modes_banner(T("OUT OF BOUNDS"), "", 3.f);
			unit_kill(unit_index);
			forge_campaign.inside_since = 0;
			return;
		}
		if (left != forge_campaign.said_seconds)
		{
			char line[32];

			forge_campaign.said_seconds = (short)left;
			snprintf(line, sizeof(line), "%ld", left);
			forge_modes_banner(T("RETURN TO THE BATTLEFIELD"), line, 1.5f);
		}
	}
}

/* (forge_update, after the modes') */
static void forge_campaign_update(
	void)
{
	if (!forge_globals.game_active || game_connection() == _game_connection_network_client)
		return;
	if (forge_campaign_map())
		forge_campaign_clear_update();
	if (!game_time_get_paused())
		forge_campaign_boundaries_update();
}
