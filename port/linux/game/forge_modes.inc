/*
FORGE_MODES.INC

The game modes made in Forge (included by forge.c after
forge_mode_markers.inc, for its statics; the design:
docs/superpowers/specs/2026-11-05-forge-warzone-firefight-design.md). This
step: FIREFIGHT, local - co-op against the AI's waves on a Forge map
variant's AI spawn zones (Blood Gulch's own default zones when the layout has
none), rounds of waves and sets of rounds, the team's lives, a score for each
kill, a boss on a set's last wave, the difficulty climbing; its HUD; the game
over or won and the carnage report.

Asked for as Command's game is (forge_modes_game_request: the console's
"forge mode firefight", the Forge lobby's START FIREFIGHT, HALO_TEST_FIREFIGHT_GAME
for the tests): the next Forge game a Firefight game. The map built out in
memory as it loads (the zones' squads' recipes: Command's command_marines and
command_covenant, mode_flood, mode_sentinels; nothing written anywhere); once
the player has spawned the monitor is gone (no flipping to it while the game
runs) and the first round begins.

The AI: Command mode's squads (command_squads.h, hosted while the game runs),
each a squad of Halo CE's own characters of the zone's kind, made on the
ground within the zone, on its species' own AI team (hostile to the players)
or the players' (a zone of TEAM RED: allies). A wave waits for room within
the budget (forge_modes_enemy_cap: 16 enemies alive, 32 when no ally lives);
each enemy squad hunts the nearest living player (ATTACK, chosen again every
few seconds). A wave is done when its enemies are dead (or a last one or two
hold out FORGE_MODES_STRAGGLER_SECONDS); the round when its waves are; the
set when its rounds are.

Lives: the team's pool (the settings' lives, 0 unlimited; a round cleared
gives some back): a death takes one; with none left the dead wait (the
engine's respawn held), and when no player lives the game is over.

The score: each enemy killed is its kind's points (or a boss's own) to the
player who hurt it last (the unit's own attackers' record); a round cleared
adds its bonus; each skull on adds its share (x1.1 to x1.5).

Threads: forge_modes_update runs in forge_update (the main thread, before
the tick); forge_modes_draw (the HUD's) reads what it wrote.
*/

/* ---------- constants */

enum
{
	_forge_mode_none = 0,
	_forge_mode_firefight,
	_forge_mode_warzone,
	NUMBER_OF_FORGE_MODES
};

enum
{
	_forge_modes_state_none = 0,
	/* (a round's start: its banner, then its first wave) */
	_forge_modes_state_round_start,
	_forge_modes_state_wave,
	/* (between waves) */
	_forge_modes_state_wave_break,
	/* (a round cleared: its bonus, lives back, the map's weapons back) */
	_forge_modes_state_round_break,
	_forge_modes_state_over,
	NUMBER_OF_FORGE_MODES_STATES
};

#define FORGE_MODES_MAXIMUM_SQUADS 24
#define FORGE_MODES_MAXIMUM_UNITS 96
#define FORGE_MODES_MAXIMUM_PENDING 24
/* the enemies' share of the AI (the design's section 5): 16, or 32 with no
ally alive */
#define FORGE_MODES_TEAM_AI 16
#define FORGE_MODES_ALL_AI 32
#define FORGE_MODES_THINK_TICKS 15
#define FORGE_MODES_TARGET_TICKS 90
#define FORGE_MODES_ROUND_START_SECONDS 6
#define FORGE_MODES_WAVE_BREAK_SECONDS 4
#define FORGE_MODES_ROUND_BREAK_SECONDS 10
#define FORGE_MODES_STRAGGLER_SECONDS 25
#define FORGE_MODES_OVER_SECONDS 8
#define FORGE_MODES_ROUND_BONUS 500
#define FORGE_MODES_OBJECTIVE_BONUS 250
/* the dead hold this long (ticks) at least while no life is left */
#define FORGE_MODES_RESPAWN_HOLD 45

/* each squad of the table (forge_files.h _forge_mode_squad_*' order): its
composition for command_squad_spawn_team ("name:count,...", the first
leading; each part a member's actor variant's name), its recipe (the build
out in memory), whether it is the campaign's humans */
static struct
{
	char const *composition;
	char const *recipe;
} const forge_modes_squads[NUMBER_OF_FORGE_MODE_SQUADS] =
{
	{ "marine assault rifle:4", "command_marines" },
	{ "marine_armored assault rifle:3,marine_armored sniper rifle:1", "command_marines" },
	{ "grunt major needler:1,grunt minor plasma pistol:3", "mode_covenant" },
	{ "jackal minor plasma pistol:2,grunt minor plasma pistol:2", "mode_covenant" },
	{ "elite minor plasma rifle:1,grunt minor plasma pistol:3", "mode_covenant" },
	{ "elite major needler:1,elite minor plasma rifle:1", "mode_covenant" },
	{ "stealth elite plasma rifle:2", "mode_covenant" },
	{ "hunter:2", "mode_covenant" },
	{ "floodcombat_human assault rifle:2,floodcombat elite plasma rifle:2", "mode_flood" },
	{ "floodcarrier:1,flood_infection:1", "mode_flood" },
	{ "sentinel major:1,sentinel:3", "mode_sentinels" },
	{ "grunt minor plasma pistol:1", "mode_covenant" },
};

/* each boss kind (_forge_mode_boss_*): its one unit's actor variant */
static struct
{
	char const *variant;
	char const *recipe;
	/* its escort's squad (NONE: none) */
	short escort;
} const forge_modes_bosses[NUMBER_OF_FORGE_MODE_BOSSES] =
{
	{ "elite commander energy sword", "mode_covenant", _forge_mode_squad_elite_grunts },
	{ "elite major needler", "mode_covenant", _forge_mode_squad_grunts },
	{ "stealth elite plasma rifle", "mode_covenant", NONE },
	{ "hunter", "mode_covenant", NONE },
	{ "floodcarrier", "mode_flood", _forge_mode_squad_flood_combat },
	{ "sentinel major", "mode_sentinels", _forge_mode_squad_sentinels },
};

/* the points of a kill, by its actor variant's name (the first part found;
the design's section 3) */
static struct
{
	char const *name;
	short points;
} const forge_modes_points[] =
{
	{ "commander", 80 }, { "stealth", 60 }, { "elite major", 50 }, { "elite minor", 30 }, { "hunter", 100 },
	{ "jackal", 20 }, { "grunt major", 15 }, { "grunt", 10 }, { "floodcarrier", 10 }, { "flood_infection", 2 },
	{ "floodcombat", 20 }, { "sentinel major", 50 }, { "sentinel", 30 },
};

/* Blood Gulch's own Firefight when its layout has no AI spawn zone: our
places in the canyon's middle, the Covenant's waves from both ends of it
(a zone's squad, how many, its rounds, its waves) and a boss */
static struct
{
	real x, y, z;
	short squad;
	unsigned char count;
	unsigned char rounds;
	unsigned char waves;
} const forge_modes_gulch_zones[] =
{
	{ 63.f, -117.f, 1.f, _forge_mode_squad_grunts, 4, 0, 0 },
	{ 74.f, -103.f, 1.f, _forge_mode_squad_grunts_jackals, 4, 0, 0x1E },
	{ 52.f, -131.f, 1.f, _forge_mode_squad_elite_grunts, 4, 0x06, 0x1C },
	{ 69.f, -127.f, 1.f, _forge_mode_squad_elites, 2, 0x04, 0x18 },
	{ 58.f, -100.f, 1.f, _forge_mode_squad_hunters, 2, 0x04, FORGE_FILE_MODE_BOSS_WAVE },
};
#define FORGE_MODES_GULCH_BOSS_X 64.f
#define FORGE_MODES_GULCH_BOSS_Y -112.f

/* ---------- structures */

struct forge_modes_squad
{
	long handle;
	/* (its zone's index in the spawn table, NONE Blood Gulch's own) */
	boolean boss;
	boolean ally;
	long target_unit_index;
	long next_target_time;
};

struct forge_modes_unit
{
	long unit_index;
	short points;
	boolean boss;
	boolean ally;
	boolean counted;
};

/* a wave's squad waiting for room (made as the cap allows) */
struct forge_modes_pending
{
	short squad;
	short count;
	real_point3d at;
	real radius;
	boolean ally;
	/* (a boss's: its kind, its marker's points and toughness) */
	short boss_kind;
	short boss_points;
	short boss_toughness;
	short boss_name;
};

/* ---------- globals */

static struct
{
	short requested;
	short pending;
	short running;
	boolean over;
	boolean won;
	struct forge_file_firefight_settings firefight;
	unsigned short skulls;
	unsigned short skulls_on;
	short set, round, wave;
	short state;
	long state_time;
	long next_think_time;
	long score;
	long kills;
	long deaths;
	/* (lives: remaining; NONE unlimited) */
	short lives;
	short difficulty;
	short difficulty_before;
	/* this wave's: its enemies made, still to be made, since when one or
	two hold out */
	short wave_made;
	long straggler_since;
	struct forge_modes_squad squads[FORGE_MODES_MAXIMUM_SQUADS];
	struct forge_modes_unit units[FORGE_MODES_MAXIMUM_UNITS];
	short unit_count;
	struct forge_modes_pending pending_squads[FORGE_MODES_MAXIMUM_PENDING];
	short pending_count;
	/* the local player's unit last frame (a death seen once) */
	long player_unit_index;
	long player_kills;
	char banner[96];
	char banner_line[96];
	unsigned long banner_until;
	boolean default_zones;
	char boss_name[48];
	long boss_unit_index;
	/* (the carnage report) the waves cleared, the bosses killed, each
	player's (absolute index) score, kills and deaths; whether the last
	game is the map's still */
	long waves_cleared;
	long bosses_killed;
	long player_scores[FORGE_SPAWN_PLAYERS];
	long player_kill_counts[FORGE_SPAWN_PLAYERS];
	long player_deaths[FORGE_SPAWN_PLAYERS];
	boolean reported;
	/* this round's start (its time limit's), its objective (a Firefight
	objective marker's index in the spawn table, NONE none), how far it is
	(ticks: held, or breached), done, and when it was last looked at */
	long round_start_time;
	short objective;
	long objective_ticks;
	boolean objective_done;
	long objective_time;
} forge_modes = { _forge_mode_none };

/* ---------- private code */

static void forge_modes_end(boolean won);

static boolean forge_modes_running(
	void)
{
	return forge_modes.running != _forge_mode_none;
}

/* (forge_variant_build) whether the next Forge game is asked to be one */
static boolean forge_modes_asked(
	void)
{
#ifndef HALO_RELEASE
	if (getenv("HALO_TEST_FIREFIGHT_GAME"))
		return TRUE;
#endif
	return forge_modes.requested != _forge_mode_none;
}

/* a UTF-8 text as the game's 16-bit text (the Basic Multilingual Plane) */
static void forge_modes_wide(
	char const *text,
	wchar_t *wide,
	int size)
{
	unsigned char const *at = (unsigned char const *)text;
	int length = 0;

	while (*at && length < size - 1)
	{
		unsigned long code = *at++;

		if (code >= 0xE0 && at[0] && at[1])
		{
			code = ((code & 0x0F) << 12) | ((unsigned long)(at[0] & 0x3F) << 6) | (at[1] & 0x3F);
			at += 2;
		}
		else if (code >= 0xC0 && at[0])
			code = ((code & 0x1F) << 6) | (*at++ & 0x3F);
		wide[length++] = (wchar_t)code;
	}
	wide[length] = 0;
}

/* a banner also said in the game's own messages (seen when the HUD is not
drawn: a dead player's) */
static void forge_modes_tell(
	char const *title,
	char const *line)
{
	char text[200];
	wchar_t wide[200];
	long player_index = local_player_get_player_index(forge_globals.local_player_index);

	if (player_index == NONE || player_get(player_index)->local_player_index == NONE)
		return;
	snprintf(text, sizeof(text), "%s%s%s", title ? title : "", line && line[0] ? ": " : "", line ? line : "");
	forge_modes_wide(text, wide, (int)NUMBEROF(wide));
	hud_print_message(player_get(player_index)->local_player_index, wide);
}

static void forge_modes_banner(
	char const *title,
	char const *line,
	real seconds)
{
	forge_modes_tell(title, line);
	snprintf(forge_modes.banner, sizeof(forge_modes.banner), "%s", title ? title : "");
	snprintf(forge_modes.banner_line, sizeof(forge_modes.banner_line), "%s", line ? line : "");
	forge_modes.banner_until = system_milliseconds() + (unsigned long)(seconds * 1000.f);
	platform_log("forge modes: %s%s%s", forge_modes.banner, line && line[0] ? " - " : "", forge_modes.banner_line);
}

static long forge_modes_local_player(
	void)
{
	return local_player_get_player_index(forge_globals.local_player_index);
}

/* a unit's living (not dead, not gone) */
static struct unit_datum *forge_modes_living_unit(
	long unit_index)
{
	struct object_datum *object = object_try_and_get(unit_index);

	if (!object || !(FLAG(object->object.type) & _object_mask_unit) || TEST_FLAG(object->object.damage_flags, _object_dead_bit))
		return NULL;
	return (struct unit_datum *)object;
}

static short forge_modes_points_of(
	long actor_variant_index)
{
	char const *name = actor_variant_index != NONE ? tag_get_name(actor_variant_index) : NULL;
	short index;

	for (index = 0; name && index < (short)NUMBEROF(forge_modes_points); index++)
	{
		if (strstr(name, forge_modes_points[index].name))
			return forge_modes_points[index].points;
	}
	return 10;
}

/* the living enemies and allies the modes made */
static short forge_modes_alive(
	boolean allies)
{
	short index;
	short alive = 0;

	for (index = 0; index < forge_modes.unit_count; index++)
	{
		if (forge_modes.units[index].ally == allies && forge_modes_living_unit(forge_modes.units[index].unit_index))
			alive++;
	}
	return alive;
}

/* how many more enemies may be made now (the design's section 5) */
static short forge_modes_enemy_room(
	void)
{
	short allies = forge_modes_alive(TRUE);
	short enemies = forge_modes_alive(FALSE);
	short cap = allies > 0 ? FORGE_MODES_TEAM_AI : FORGE_MODES_ALL_AI;

	cap = (short)MIN(cap, FORGE_MODES_ALL_AI - allies);
	return (short)MAX(0, cap - enemies);
}

/* the engine's team of the players (a free for all's: the local player's) */
static short forge_modes_player_team(
	void)
{
	long player_index = forge_modes_local_player();

	return player_index != NONE ? (short)player_get(player_index)->team_index : (short)_game_team_player;
}

/* the first actor variant with name in its tag's name that names its unit
(the map's, the packs', the build-out's) */
static long forge_modes_variant_find(
	char const *name)
{
	struct tag_iterator iterator;
	long tag_index;

	tag_iterator_new(&iterator, ACTOR_VARIANT_DEFINITION_TAG);
	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		char const *tag_name = tag_get_name(tag_index);

		if (tag_name && strstr(tag_name, name) && actor_variant_definition_get(tag_index)->unit_reference.index != NONE)
			return tag_index;
	}
	return NONE;
}

/* a squad's members' engine team: the players' for allies, else its
species' own (the first member's unit's default team: the Covenant's, the
Flood's, the Sentinels'; the humans' marines hostile too) */
static short forge_modes_squad_team(
	char const *composition,
	boolean ally)
{
	char name[64];
	char const *colon;
	long variant;

	if (ally)
		return forge_modes_player_team();
	colon = strchr(composition, ':');
	snprintf(name, sizeof(name), "%.*s", colon ? (int)(colon - composition) : (int)strlen(composition), composition);
	variant = forge_modes_variant_find(name);
	if (variant != NONE)
	{
		long unit_definition = actor_variant_definition_get(variant)->unit_reference.index;
		short team = unit_definition != NONE ? unit_definition_get(unit_definition)->unit.default_team : (short)NONE;

		if (team > _game_team_player && team < NUMBER_OF_SOLO_CAMPAIGN_TEAMS)
			return team;
	}
	return _game_team_covenant;
}

/* a point within radius of at, on the ground there */
static void forge_modes_place_in(
	real_point3d const *at,
	real radius,
	real_point3d *place)
{
	real angle = real_random_range(0.f, (real)(2.0 * 3.14159265358979));
	real distance = real_random_range(0.f, MAX(0.f, radius - 1.f));

	*place = *at;
	place->x += cosine(angle) * distance;
	place->y += sine(angle) * distance;
	place->z += 1.5f;
	forge_spawn_grounded(place);
}

/* a squad made of pending (as many of it as fit now): FALSE when no room */
static boolean forge_modes_spawn(
	struct forge_modes_pending *pending)
{
	char composition[160];
	real_point3d place;
	long handle;
	long units[COMMAND_SQUADS_MEMBERS];
	short slot;
	short index;
	short room = pending->ally ? (short)MAX(0, FORGE_MODES_TEAM_AI - forge_modes_alive(TRUE)) : forge_modes_enemy_room();
	short count = (short)MIN(pending->count, COMMAND_SQUADS_MEMBERS);
	boolean boss = pending->boss_kind != NONE;

	if (room <= 0)
		return FALSE;
	for (slot = 0; slot < FORGE_MODES_MAXIMUM_SQUADS && forge_modes.squads[slot].handle != NONE; slot++)
		;
	if (slot >= FORGE_MODES_MAXIMUM_SQUADS || forge_modes.unit_count >= FORGE_MODES_MAXIMUM_UNITS - COMMAND_SQUADS_MEMBERS)
		return FALSE;
	if (boss)
		snprintf(composition, sizeof(composition), "%s:1", forge_modes_bosses[pending->boss_kind].variant);
	else
	{
		/* (the squad's kinds, as many members as there is room: its first
		ones, the leader first) */
		char const *text = forge_modes_squads[pending->squad].composition;
		short members = 0;
		size_t length = 0;

		count = (short)MIN(count, room);
		composition[0] = 0;
		while (*text && members < count)
		{
			char name[64];
			int part_count = 1;
			char const *end = strchr(text, ',');
			char const *colon = strchr(text, ':');
			int take;

			if (!end)
				end = text + strlen(text);
			if (colon && colon < end)
			{
				snprintf(name, sizeof(name), "%.*s", (int)(colon - text), text);
				part_count = atoi(colon + 1);
			}
			else
				snprintf(name, sizeof(name), "%.*s", (int)(end - text), text);
			take = MIN(part_count, count - members);
			if (take > 0)
			{
				snprintf(composition + length, sizeof(composition) - length, "%s%s:%d", length ? "," : "", name, take);
				length = strlen(composition);
				members = (short)(members + take);
			}
			text = *end ? end + 1 : end;
		}
		/* (a squad of fewer kinds than members asked: its last kind again) */
		if (members < count && length)
		{
			char *last = strrchr(composition, ':');

			if (last)
				snprintf(last + 1, sizeof(composition) - (size_t)(last + 1 - composition), "%d", atoi(last + 1) + (count - members));
		}
		count = (short)MAX(count, members);
	}
	forge_modes_place_in(&pending->at, pending->radius, &place);
	handle = command_squad_spawn_team(forge_modes_squad_team(composition, pending->ally), composition, &place);
	if (handle == NONE)
	{
		platform_log("forge modes: a squad of %s could not be made (no such characters loaded?)", composition);
		pending->count = 0;
		return TRUE;
	}
	forge_modes.squads[slot].handle = handle;
	forge_modes.squads[slot].boss = boss;
	forge_modes.squads[slot].ally = pending->ally;
	forge_modes.squads[slot].target_unit_index = NONE;
	forge_modes.squads[slot].next_target_time = 0;
	command_squad_units(handle, units);
	for (index = 0; index < COMMAND_SQUADS_MEMBERS; index++)
	{
		struct forge_modes_unit *unit;
		struct unit_datum *datum = forge_modes_living_unit(units[index]);

		if (!datum)
			continue;
		unit = &forge_modes.units[forge_modes.unit_count++];
		csmemset(unit, 0, sizeof(*unit));
		unit->unit_index = units[index];
		unit->ally = pending->ally;
		unit->boss = boss;
		unit->points = boss ? pending->boss_points : (short)forge_modes_points_of(datum->unit.actor_index != NONE ?
			actor_get(datum->unit.actor_index)->meta.variant_definition_index : NONE);
		/* (a boss: tougher by its marker's toughness, a Mythic skull's on
		everyone; its name over it) */
		{
			real toughness = boss ? (real)MAX(1, pending->boss_toughness) : 1.f;

			if (!pending->ally && (forge_modes.skulls_on & FORGE_MODE_SKULL_MYTHIC))
				toughness *= 2.f;
			if (toughness > 1.f)
			{
				real body = datum->object.maximum_body_vitality * toughness;
				real shield = datum->object.maximum_shield_vitality * toughness;

				object_initialize_vitality(units[index], &body, &shield);
			}
		}
		if (boss)
		{
			forge_modes.boss_unit_index = units[index];
			snprintf(forge_modes.boss_name, sizeof(forge_modes.boss_name), "%s",
				T(forge_mode_boss_names[pending->boss_name % FORGE_FILE_MODE_BOSS_NAMES]));
		}
		if (!pending->ally)
			forge_modes.wave_made++;
	}
	pending->count = (short)(pending->count - count);
	platform_log("forge modes: %s squad of %s made at %.2f %.2f %.2f (enemies %d, allies %d)", boss ? "a boss's" :
		pending->ally ? "an allied" : "an enemy", composition, place.x, place.y, place.z, forge_modes_alive(FALSE),
		forge_modes_alive(TRUE));
	if (boss)
	{
		char line[96];

		snprintf(line, sizeof(line), T("%s, %d points"), forge_modes.boss_name, pending->boss_points);
		forge_modes_banner(T("A boss has come"), line, 4.f);
		pending->boss_kind = NONE;
	}
	return TRUE;
}

static void forge_modes_queue(
	short squad,
	short count,
	real_point3d const *at,
	real radius,
	boolean ally)
{
	struct forge_modes_pending *pending;

	while (count > 0 && forge_modes.pending_count < FORGE_MODES_MAXIMUM_PENDING)
	{
		pending = &forge_modes.pending_squads[forge_modes.pending_count++];
		csmemset(pending, 0, sizeof(*pending));
		pending->squad = squad;
		pending->count = (short)MIN(count, COMMAND_SQUADS_MEMBERS);
		pending->at = *at;
		pending->radius = radius;
		pending->ally = ally;
		pending->boss_kind = NONE;
		count = (short)(count - pending->count);
	}
}

static void forge_modes_queue_boss(
	short kind,
	short points,
	short toughness,
	short name,
	real_point3d const *at)
{
	struct forge_modes_pending *pending;

	if (forge_modes.pending_count >= FORGE_MODES_MAXIMUM_PENDING)
		return;
	/* (the boss first, before the wave's others) */
	csmemmove(&forge_modes.pending_squads[1], &forge_modes.pending_squads[0],
		(size_t)forge_modes.pending_count * sizeof(forge_modes.pending_squads[0]));
	forge_modes.pending_count++;
	pending = &forge_modes.pending_squads[0];
	csmemset(pending, 0, sizeof(*pending));
	pending->squad = NONE;
	pending->count = 1;
	pending->at = *at;
	pending->radius = 2.f;
	pending->boss_kind = kind;
	pending->boss_points = points;
	pending->boss_toughness = toughness;
	pending->boss_name = name;
	if (forge_modes_bosses[kind].escort != NONE)
		forge_modes_queue(forge_modes_bosses[kind].escort, 3, at, 5.f, FALSE);
}

/* whether a mask (0: all) holds number (from 1) */
static boolean forge_modes_mask_has(
	unsigned char mask,
	short number)
{
	return !mask || (mask & (1 << (number - 1)));
}

static boolean forge_modes_boss_wave(
	void)
{
	return forge_modes.round == forge_modes.firefight.rounds && forge_modes.wave == forge_modes.firefight.waves;
}

/* this wave's squads queued: the layout's zones (Firefight's or both modes')
of its round and wave, or Blood Gulch's own; a set's last wave its bosses */
static void forge_modes_wave_begin(
	void)
{
	short index;
	short queued = 0;
	boolean boss_wave = forge_modes_boss_wave();
	/* (later waves of a round: one more of each zone each two waves) */
	short more = (short)((forge_modes.wave - 1) / 2 + (forge_modes.set - 1));

	forge_modes.wave_made = 0;
	forge_modes.straggler_since = NONE;
	forge_modes.pending_count = 0;
	if (!forge_modes.default_zones)
	{
		for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
		{
			struct forge_spawn const *spawn = &forge_globals.spawns[index];
			boolean ally = spawn->team == FORGE_MODE_TEAM_RED;
			boolean wave_fits;

			if (spawn->game_types && !(spawn->game_types & FORGE_FILE_GAME_TYPE_FIREFIGHT))
				continue;
			if (spawn->kind == _forge_mode_marker_boss)
			{
				/* (its round's last wave: the set's last round's when none) */
				boolean round_fits = spawn->mode.rounds ? forge_modes_mask_has(spawn->mode.rounds, forge_modes.round) :
					forge_modes.round == forge_modes.firefight.rounds;

				if (round_fits && forge_modes.wave == forge_modes.firefight.waves)
					forge_modes_queue_boss(spawn->variant % NUMBER_OF_FORGE_MODE_BOSSES, spawn->mode.points,
						spawn->mode.toughness, spawn->mode.index, &spawn->home.position);
				continue;
			}
			if (spawn->kind != _forge_mode_marker_ai_zone || spawn->team == FORGE_MODE_TEAM_BLUE)
				continue;
			/* (allies once, at the round's first wave) */
			if (ally && (forge_modes.wave != 1 || !forge_modes.firefight.allies))
				continue;
			wave_fits = spawn->mode.waves == FORGE_FILE_MODE_BOSS_WAVE ? boss_wave :
				forge_modes_mask_has((unsigned char)(spawn->mode.waves & (FORGE_FILE_MODE_BOSS_WAVE - 1)), forge_modes.wave) ||
				(boss_wave && (spawn->mode.waves & FORGE_FILE_MODE_BOSS_WAVE));
			if (!forge_modes_mask_has(spawn->mode.rounds, forge_modes.round) || !wave_fits)
				continue;
			forge_modes_queue(spawn->variant % NUMBER_OF_FORGE_MODE_SQUADS, (short)MIN(8, spawn->count + (ally ? 0 : more)),
				&spawn->home.position, forge_mode_marker_radius(spawn), ally);
			queued++;
		}
	}
	else
	{
		for (index = 0; index < (short)NUMBEROF(forge_modes_gulch_zones); index++)
		{
			real_point3d at;
			boolean wave_fits = forge_modes_gulch_zones[index].waves == FORGE_FILE_MODE_BOSS_WAVE ? boss_wave :
				forge_modes_mask_has(forge_modes_gulch_zones[index].waves, forge_modes.wave);

			if (!forge_modes_mask_has(forge_modes_gulch_zones[index].rounds, forge_modes.round) || !wave_fits)
				continue;
			at.x = forge_modes_gulch_zones[index].x;
			at.y = forge_modes_gulch_zones[index].y;
			at.z = forge_modes_gulch_zones[index].z;
			forge_modes_queue(forge_modes_gulch_zones[index].squad,
				(short)MIN(8, forge_modes_gulch_zones[index].count + more), &at, 5.f, FALSE);
			queued++;
		}
		if (boss_wave)
		{
			real_point3d at = { FORGE_MODES_GULCH_BOSS_X, FORGE_MODES_GULCH_BOSS_Y, 1.f };

			forge_modes_queue_boss(_forge_mode_boss_elite_commander, 250, 4, 0, &at);
		}
	}
	platform_log("forge modes: set %d round %d wave %d%s: %d squads to come (%d zones)", forge_modes.set, forge_modes.round,
		forge_modes.wave, boss_wave ? " (the boss wave)" : "", forge_modes.pending_count, queued);
}

static void forge_modes_state(
	short state)
{
	forge_modes.state = state;
	forge_modes.state_time = game_time_get();
}

/* the difficulty this set and round: the start's, plus the ramp */
static void forge_modes_difficulty_update(
	void)
{
	short difficulty = forge_modes.firefight.difficulty;

	if (forge_modes.firefight.ramp == 1)
		difficulty = (short)(difficulty + forge_modes.set - 1);
	else if (forge_modes.firefight.ramp == 2)
		difficulty = (short)(difficulty + (forge_modes.set - 1) * forge_modes.firefight.rounds + forge_modes.round - 1);
	difficulty = (short)PIN(difficulty, _game_difficulty_level_easy, _game_difficulty_level_impossible);
	if (difficulty != forge_modes.difficulty)
	{
		forge_modes.difficulty = difficulty;
		game_difficulty_level_set(difficulty);
		platform_log("forge modes: difficulty %d", difficulty);
	}
}

/* the skulls on this set: the map maker's list, one more each set or all */
static void forge_modes_skulls_update(
	void)
{
	short bit;
	short on = 0;
	short wanted = forge_modes.firefight.skull_mode == 2 ? 16 : forge_modes.firefight.skull_mode == 1 ? (short)(forge_modes.set - 1) : 0;

	forge_modes.skulls_on = 0;
	for (bit = 0; bit < 16 && on < wanted; bit++)
	{
		if (forge_modes.skulls & (1 << bit))
		{
			forge_modes.skulls_on |= (unsigned short)(1 << bit);
			on++;
		}
	}
}

static real forge_modes_score_multiplier(
	void)
{
	short bit;
	real multiplier = 1.f;

	for (bit = 0; bit < 16; bit++)
	{
		if (forge_modes.skulls_on & (1 << bit))
			multiplier += 0.2f;
	}
	return multiplier;
}

/* this round's objective: the layout's first Firefight objective of its
round (a defended object's hull needs the damage step: not yet, skipped) */
static void forge_modes_objective_choose(
	void)
{
	short index;

	forge_modes.objective = NONE;
	forge_modes.objective_ticks = 0;
	forge_modes.objective_done = FALSE;
	forge_modes.objective_time = NONE;
	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];

		if (spawn->kind != _forge_mode_marker_ff_objective || !forge_modes_mask_has(spawn->mode.rounds, forge_modes.round) ||
			spawn->variant == _forge_mode_objective_defend_object)
		{
			continue;
		}
		forge_modes.objective = index;
		platform_log("forge modes: round %d's objective: %s at %.2f %.2f %.2f, radius %.1f, %d s", forge_modes.round,
			forge_mode_objective_names[spawn->variant % NUMBER_OF_FORGE_MODE_OBJECTIVES], spawn->home.position.x,
			spawn->home.position.y, spawn->home.position.z, forge_mode_marker_radius(spawn), spawn->mode.seconds);
		return;
	}
}

/* the round's objective and time limit looked at: a hold zone's player
inside counts up, a defended zone's enemies inside count to its loss; the
round's time run out ends the game or takes a life */
static void forge_modes_objective_update(
	void)
{
	long now = game_time_get();
	long elapsed = forge_modes.objective_time != NONE ? now - forge_modes.objective_time : 0;
	struct forge_spawn const *spawn = forge_modes.objective != NONE ? &forge_globals.spawns[forge_modes.objective] : NULL;

	forge_modes.objective_time = now;
	if (forge_modes.state != _forge_modes_state_wave && forge_modes.state != _forge_modes_state_wave_break)
		return;
	/* (the round's time) */
	if (forge_modes.firefight.round_minutes &&
		now - forge_modes.round_start_time >= (long)forge_modes.firefight.round_minutes * 60 * TICKS_PER_SECOND)
	{
		if (forge_modes.firefight.round_time_rule == 1 && forge_modes.lives != 0)
		{
			if (forge_modes.lives != NONE)
				forge_modes.lives--;
			forge_modes.round_start_time = now;
			forge_modes_banner(T("Time's up"), T("A life lost"), 4.f);
		}
		else
		{
			forge_modes_banner(T("Time's up"), NULL, 3.f);
			forge_modes_end(FALSE);
			return;
		}
	}
	if (!spawn || forge_modes.objective_done || spawn->kind != _forge_mode_marker_ff_objective)
		return;
	if (spawn->variant == _forge_mode_objective_hold_zone || spawn->variant == _forge_mode_objective_defend_zone)
	{
		real radius = forge_mode_marker_radius(spawn);
		boolean inside = FALSE;
		short index;

		if (spawn->variant == _forge_mode_objective_hold_zone)
		{
			struct data_iterator iterator;
			struct player_datum *player;

			data_iterator_new(&iterator, player_data);
			while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL && !inside)
			{
				real_point3d at;

				if (!forge_modes_living_unit(player->unit_index))
					continue;
				object_get_origin(player->unit_index, &at);
				inside = distance3d(&at, &spawn->home.position) <= radius;
			}
		}
		else
		{
			for (index = 0; index < forge_modes.unit_count && !inside; index++)
			{
				real_point3d at;

				if (forge_modes.units[index].ally || !forge_modes_living_unit(forge_modes.units[index].unit_index))
					continue;
				object_get_origin(forge_modes.units[index].unit_index, &at);
				inside = distance3d(&at, &spawn->home.position) <= radius;
			}
		}
		if (inside)
			forge_modes.objective_ticks += elapsed;
		if (forge_modes.objective_ticks >= (long)spawn->mode.seconds * TICKS_PER_SECOND)
		{
			if (spawn->variant == _forge_mode_objective_hold_zone)
			{
				forge_modes.objective_done = TRUE;
				forge_modes.score += (long)(FORGE_MODES_OBJECTIVE_BONUS * forge_modes_score_multiplier());
				forge_modes_banner(T("Objective complete"), T("The zone is held"), 4.f);
			}
			else
			{
				/* (the zone lost: a life, or the game) */
				forge_modes.objective_ticks = 0;
				if (forge_modes.lives == NONE || forge_modes.lives > 0)
				{
					if (forge_modes.lives != NONE)
						forge_modes.lives--;
					forge_modes_banner(T("The zone is lost"), T("A life lost"), 4.f);
				}
				else
				{
					forge_modes_banner(T("The zone is lost"), NULL, 3.f);
					forge_modes_end(FALSE);
				}
			}
		}
	}
}

static void forge_modes_round_begin(
	void)
{
	char title[64];
	char line[96];

	forge_modes.wave = 1;
	forge_modes_difficulty_update();
	forge_modes_skulls_update();
	forge_modes.round_start_time = game_time_get() + FORGE_MODES_ROUND_START_SECONDS * TICKS_PER_SECOND;
	forge_modes_objective_choose();
	snprintf(title, sizeof(title), T("Round %d"), forge_modes.round);
	if (forge_modes.firefight.sets)
		snprintf(line, sizeof(line), T("Set %d of %d"), forge_modes.set, forge_modes.firefight.sets);
	else
		snprintf(line, sizeof(line), T("Set %d"), forge_modes.set);
	forge_modes_banner(title, line, FORGE_MODES_ROUND_START_SECONDS);
	forge_modes_state(_forge_modes_state_round_start);
}

static void forge_modes_end(
	boolean won)
{
	char line[96];

	forge_modes.over = TRUE;
	forge_modes.won = won;
	snprintf(line, sizeof(line), T("Score %ld"), forge_modes.score);
	forge_modes_banner(won ? T("Firefight won") : T("Game over"), line, FORGE_MODES_OVER_SECONDS + 2);
	forge_modes_state(_forge_modes_state_over);
	platform_log("forge modes: %s at set %d round %d wave %d: score %ld, kills %ld, deaths %ld", won ? "won" : "over",
		forge_modes.set, forge_modes.round, forge_modes.wave, forge_modes.score, forge_modes.kills, forge_modes.deaths);
}

/* kills counted (each enemy once: its points to the player who hurt it
last, a Mythic or other skull's share on top) */
static void forge_modes_kills_update(
	void)
{
	short index;

	for (index = 0; index < forge_modes.unit_count; index++)
	{
		struct forge_modes_unit *unit = &forge_modes.units[index];
		struct object_datum *object;
		long killer = NONE;
		unsigned long latest = 0;
		short attacker;

		if (unit->counted || forge_modes_living_unit(unit->unit_index))
			continue;
		unit->counted = TRUE;
		if (unit->ally)
			continue;
		object = object_try_and_get(unit->unit_index);
		if (object && (FLAG(object->object.type) & _object_mask_unit))
		{
			struct unit_datum const *datum = (struct unit_datum const *)object;

			for (attacker = 0; attacker < MAXIMUM_ATTACKERS_PER_UNIT; attacker++)
			{
				if (datum->unit.attackers[attacker].player_index != NONE && datum->unit.attackers[attacker].game_time_stamp >= latest)
				{
					latest = datum->unit.attackers[attacker].game_time_stamp;
					killer = datum->unit.attackers[attacker].player_index;
				}
			}
		}
		forge_modes.kills++;
		if (unit->unit_index == forge_modes.boss_unit_index)
		{
			char line[96];

			snprintf(line, sizeof(line), T("%s, %d points"), forge_modes.boss_name, unit->points);
			forge_modes_banner(T("Boss down"), line, 4.f);
			forge_modes.boss_unit_index = NONE;
			forge_modes.bosses_killed++;
		}
		/* (a kill no player made - the AI's own, a fall - scores nothing) */
		if (killer != NONE)
		{
			long points = (long)((real)unit->points * forge_modes_score_multiplier() + 0.5f);

			short absolute = (short)DATUM_INDEX_TO_ABSOLUTE_INDEX(killer);

			forge_modes.score += points;
			if (absolute >= 0 && absolute < FORGE_SPAWN_PLAYERS)
			{
				forge_modes.player_scores[absolute] += points;
				forge_modes.player_kill_counts[absolute]++;
			}
			if (killer == forge_modes_local_player())
				forge_modes.player_kills++;
		}
	}
}

/* the squads' targets: each enemy squad on the nearest living player */
static void forge_modes_targets_update(
	void)
{
	short slot;
	long now = game_time_get();

	for (slot = 0; slot < FORGE_MODES_MAXIMUM_SQUADS; slot++)
	{
		struct forge_modes_squad *squad = &forge_modes.squads[slot];
		real_point3d middle;
		struct data_iterator iterator;
		struct player_datum *player;
		long best = NONE;
		real best_distance = 1e30f;

		if (squad->handle == NONE)
			continue;
		if (command_squad_living_count(squad->handle) <= 0)
		{
			command_squad_release(squad->handle);
			squad->handle = NONE;
			continue;
		}
		if (squad->ally || now < squad->next_target_time || !command_squad_middle(squad->handle, &middle))
			continue;
		squad->next_target_time = now + FORGE_MODES_TARGET_TICKS;
		data_iterator_new(&iterator, player_data);
		while ((player = (struct player_datum *)data_iterator_next(&iterator)) != NULL)
		{
			real_point3d at;
			real distance;

			if (!forge_modes_living_unit(player->unit_index))
				continue;
			object_get_origin(player->unit_index, &at);
			distance = distance3d(&at, &middle);
			if (distance < best_distance)
			{
				best_distance = distance;
				best = player->unit_index;
			}
		}
		if (best != NONE && best != squad->target_unit_index)
		{
			squad->target_unit_index = best;
			command_squad_order_hosted(squad->handle, _command_squad_attack, NULL, best);
		}
		else if (best == NONE && squad->target_unit_index != NONE)
		{
			squad->target_unit_index = NONE;
			command_squad_order_hosted(squad->handle, _command_squad_hold, NULL, NONE);
		}
	}
}

/* the weapon tag whose name ends so (the map's: every multiplayer map has
the assault rifle and the pistol) */
static long forge_modes_weapon_find(
	char const *name)
{
	struct tag_iterator iterator;
	long tag_index;
	size_t length = strlen(name);

	tag_iterator_new(&iterator, WEAPON_DEFINITION_TAG);
	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		char const *tag_name = tag_get_name(tag_index);
		size_t tag_length = tag_name ? strlen(tag_name) : 0;

		if (tag_length >= length && !strcmp(tag_name + tag_length - length, name))
			return tag_index;
	}
	return NONE;
}

/* a player's spawn in FIREFIGHT: the map's own assault rifle and pistol,
two grenades of each kind (Halo CE's multiplayer start, the Forge game's
plasma pistol taken) */
static void forge_modes_loadout(
	long unit_index)
{
	static char const *const weapons[] = { "weapons\\pistol\\pistol", "weapons\\assault rifle\\assault rifle" };
	struct unit_datum *unit = forge_modes_living_unit(unit_index);
	short index;

	if (!unit)
		return;
	unit_delete_all_weapons(unit_index);
	for (index = 0; index < (short)NUMBEROF(weapons); index++)
	{
		long tag_index = forge_modes_weapon_find(weapons[index]);
		struct object_placement_data placement;
		long weapon_index;

		if (tag_index == NONE)
			continue;
		object_placement_data_new(&placement, tag_index, unit_index);
		weapon_index = object_new(&placement);
		if (weapon_index != NONE && !unit_add_weapon_to_inventory(unit_index, weapon_index, TRUE))
			object_delete(weapon_index);
	}
	unit->unit.grenade_counts[_unit_grenade_human_fragmentation] = 2;
	unit->unit.grenade_counts[_unit_grenade_covenant_plasma] = 2;
}

/* the lives: a death takes one; none left, the dead wait; no one alive, the
game is over */
static void forge_modes_lives_update(
	void)
{
	long player_index = forge_modes_local_player();
	struct player_datum *player;

	if (player_index == NONE)
		return;
	player = player_get(player_index);
	if (forge_modes_living_unit(player->unit_index))
	{
		/* (a spawn: FIREFIGHT's loadout) */
		if (forge_modes.player_unit_index != player->unit_index)
			forge_modes_loadout(player->unit_index);
		forge_modes.player_unit_index = player->unit_index;
		return;
	}
	/* (a death seen once) */
	if (forge_modes.player_unit_index != NONE)
	{
		forge_modes.player_unit_index = NONE;
		forge_modes.deaths++;
		if (DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) >= 0 && DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index) < FORGE_SPAWN_PLAYERS)
			forge_modes.player_deaths[DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index)]++;
		if (forge_modes.lives != NONE)
		{
			short cost = (forge_modes.skulls_on & FORGE_MODE_SKULL_IRON) ? 2 : 1;

			if (forge_modes.lives > 0)
			{
				forge_modes.lives = (short)MAX(0, forge_modes.lives - cost);
				platform_log("forge modes: a life lost: %d left", forge_modes.lives);
				return;
			}
			/* (none left: no one alive is the game over - one player here;
			network play's teammates with the modes' network step) */
			forge_modes_end(FALSE);
			return;
		}
	}
	/* (a death no life paid for: held until the game is over - network play's
teammates, with the modes' network step, wait for the next round) */
	if (forge_modes.over && player->respawn_timer < FORGE_MODES_RESPAWN_HOLD)
		player->respawn_timer = FORGE_MODES_RESPAWN_HOLD;
}

static void forge_modes_firefight_update(
	void)
{
	long now = game_time_get();
	long in_state = now - forge_modes.state_time;
	short index;

	forge_modes_kills_update();
	forge_modes_targets_update();
	if (!forge_modes.over)
		forge_modes_lives_update();
	if (!forge_modes.over)
		forge_modes_objective_update();
	switch (forge_modes.state)
	{
	case _forge_modes_state_round_start:
		if (in_state >= FORGE_MODES_ROUND_START_SECONDS * TICKS_PER_SECOND)
		{
			forge_modes_wave_begin();
			forge_modes_state(_forge_modes_state_wave);
		}
		break;
	case _forge_modes_state_wave:
	{
		short enemies;

		/* (the queue made as room comes) */
		for (index = 0; index < forge_modes.pending_count;)
		{
			if (forge_modes.pending_squads[index].count <= 0)
			{
				csmemmove(&forge_modes.pending_squads[index], &forge_modes.pending_squads[index + 1],
					(size_t)(forge_modes.pending_count - index - 1) * sizeof(forge_modes.pending_squads[0]));
				forge_modes.pending_count--;
				continue;
			}
			if (!forge_modes_spawn(&forge_modes.pending_squads[index]))
				break;
			if (forge_modes.pending_squads[index].count > 0)
				break;
		}
		enemies = forge_modes_alive(FALSE);
		if (forge_modes.pending_count > 0)
			break;
		/* (done: all dead, or one or two holding out a while) */
		if (enemies > 0 && enemies <= 2)
		{
			if (forge_modes.straggler_since == NONE)
				forge_modes.straggler_since = now;
		}
		else
			forge_modes.straggler_since = NONE;
		if (enemies == 0 || (forge_modes.straggler_since != NONE &&
				now - forge_modes.straggler_since >= FORGE_MODES_STRAGGLER_SECONDS * TICKS_PER_SECOND && !forge_modes_boss_wave()))
		{
			platform_log("forge modes: wave %d of round %d done (%d made, %d left)", forge_modes.wave, forge_modes.round,
				forge_modes.wave_made, enemies);
			forge_modes.waves_cleared++;
			/* (a round whose zone is not held yet: its last wave again) */
			if (forge_modes.wave >= forge_modes.firefight.waves && forge_modes.objective != NONE && !forge_modes.objective_done &&
				forge_globals.spawns[forge_modes.objective].variant == _forge_mode_objective_hold_zone)
			{
				forge_modes_banner(T("Hold the zone"), T("to clear the round"), 4.f);
				forge_modes_state(_forge_modes_state_wave_break);
			}
			else if (forge_modes.wave >= forge_modes.firefight.waves)
			{
				char line[96];

				forge_modes.score += (long)(FORGE_MODES_ROUND_BONUS * forge_modes_score_multiplier());
				if (forge_modes.lives != NONE)
					forge_modes.lives = (short)MIN(99, forge_modes.lives + forge_modes.firefight.lives_per_round);
				snprintf(line, sizeof(line), T("Bonus %d"), (int)(FORGE_MODES_ROUND_BONUS * forge_modes_score_multiplier()));
				forge_modes_banner(T("Round complete"), line, FORGE_MODES_ROUND_BREAK_SECONDS - 2);
				forge_modes_state(_forge_modes_state_round_break);
			}
			else
			{
				forge_modes.wave++;
				forge_modes_state(_forge_modes_state_wave_break);
			}
		}
		break;
	}
	case _forge_modes_state_wave_break:
		if (in_state >= FORGE_MODES_WAVE_BREAK_SECONDS * TICKS_PER_SECOND)
		{
			forge_modes_wave_begin();
			forge_modes_state(_forge_modes_state_wave);
		}
		break;
	case _forge_modes_state_round_break:
		if (in_state >= FORGE_MODES_ROUND_BREAK_SECONDS * TICKS_PER_SECOND)
		{
			if (forge_modes.round >= forge_modes.firefight.rounds)
			{
				if (forge_modes.firefight.sets && forge_modes.set >= forge_modes.firefight.sets)
				{
					forge_modes_end(TRUE);
					break;
				}
				forge_modes.set++;
				forge_modes.round = 1;
			}
			else
				forge_modes.round++;
			forge_modes_round_begin();
		}
		break;
	case _forge_modes_state_over:
		if (in_state >= FORGE_MODES_OVER_SECONDS * TICKS_PER_SECOND && forge_modes.running)
		{
			forge_modes.running = _forge_mode_none;
			command_squads_host(FALSE);
			platform_log("forge modes: the game ends (the carnage report)");
			game_engine_end_game();
		}
		break;
	}
}

/* the Firefight game begun, once the player has spawned: the monitor gone,
the squads hosted, the first round */
static void forge_modes_begin(
	void)
{
	short index;

	forge_modes.pending = _forge_mode_none;
	forge_modes.running = _forge_mode_firefight;
	forge_modes.over = FALSE;
	forge_modes.won = FALSE;
	forge_modes.firefight = forge_globals.mode_settings.firefight;
	forge_modes.skulls = forge_globals.mode_settings.skulls;
#ifndef HALO_RELEASE
	/* (tests: HALO_TEST_FIREFIGHT="sets rounds waves lives [skulls skull mode]") */
	{
		char const *test = getenv("HALO_TEST_FIREFIGHT");
		int sets, rounds, waves, lives, skulls = -1, skull_mode = -1;

		if (test && sscanf(test, "%d %d %d %d %d %d", &sets, &rounds, &waves, &lives, &skulls, &skull_mode) >= 4)
		{
			forge_modes.firefight.sets = (unsigned char)PIN(sets, 0, 5);
			forge_modes.firefight.rounds = (unsigned char)PIN(rounds, 1, 5);
			forge_modes.firefight.waves = (unsigned char)PIN(waves, 1, 5);
			forge_modes.firefight.lives = (unsigned char)PIN(lives, 0, 30);
			if (skulls >= 0)
				forge_modes.skulls = (unsigned short)(skulls & FORGE_MODE_SKULLS_KNOWN);
			if (skull_mode >= 0)
				forge_modes.firefight.skull_mode = (unsigned char)PIN(skull_mode, 0, 2);
		}
	}
#endif
	forge_modes.set = forge_modes.round = 1;
	forge_modes.wave = 1;
	forge_modes.score = forge_modes.kills = forge_modes.deaths = forge_modes.player_kills = 0;
	forge_modes.waves_cleared = forge_modes.bosses_killed = 0;
	csmemset(forge_modes.player_scores, 0, sizeof(forge_modes.player_scores));
	csmemset(forge_modes.player_kill_counts, 0, sizeof(forge_modes.player_kill_counts));
	csmemset(forge_modes.player_deaths, 0, sizeof(forge_modes.player_deaths));
	forge_modes.reported = TRUE;
	forge_modes.lives = forge_modes.firefight.lives ? (short)forge_modes.firefight.lives : (short)NONE;
	forge_modes.unit_count = 0;
	forge_modes.pending_count = 0;
	forge_modes.player_unit_index = NONE;
	forge_modes.boss_unit_index = NONE;
	forge_modes.difficulty_before = game_difficulty_level_get();
	forge_modes.difficulty = NONE;
	for (index = 0; index < FORGE_MODES_MAXIMUM_SQUADS; index++)
		forge_modes.squads[index].handle = NONE;
	if (forge_globals.active)
		forge_end();
	command_squads_host(TRUE);
	forge_modes.default_zones = TRUE;
	for (index = 0; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[index];

		if (spawn->kind == _forge_mode_marker_ai_zone && spawn->team != FORGE_MODE_TEAM_BLUE &&
			(!spawn->game_types || (spawn->game_types & FORGE_FILE_GAME_TYPE_FIREFIGHT)))
		{
			forge_modes.default_zones = FALSE;
		}
	}
	platform_log("forge modes: FIREFIGHT begun on %s: %d sets, %d rounds, %d waves, lives %d, difficulty %d, ramp %d, "
		"skulls %d (mode %d), %s zones", main_get_map_name() ? main_get_map_name() : "?", forge_modes.firefight.sets,
		forge_modes.firefight.rounds, forge_modes.firefight.waves, forge_modes.lives, forge_modes.firefight.difficulty,
		forge_modes.firefight.ramp, forge_modes.skulls, forge_modes.firefight.skull_mode,
		forge_modes.default_zones ? "Blood Gulch's own" : "the layout's");
	forge_modes_round_begin();
}

/* the recipes the game's squads need, built in memory now (nothing written
anywhere): Command's and the modes' own */
static void forge_modes_build_out(
	void)
{
	char const *wanted[8];
	short count = 0;
	short index;

	/* (each zone's and boss's recipe, once; Blood Gulch's own the Covenant's) */
	for (index = -1; index < forge_globals.spawn_count && index < FORGE_SPAWN_TABLE; index++)
	{
		char const *recipe = NULL;
		short other;

		if (index < 0)
			recipe = "mode_covenant";
		else if (forge_globals.spawns[index].kind == _forge_mode_marker_ai_zone)
			recipe = forge_modes_squads[forge_globals.spawns[index].variant % NUMBER_OF_FORGE_MODE_SQUADS].recipe;
		else if (forge_globals.spawns[index].kind == _forge_mode_marker_boss)
			recipe = forge_modes_bosses[forge_globals.spawns[index].variant % NUMBER_OF_FORGE_MODE_BOSSES].recipe;
		if (!recipe)
			continue;
		for (other = 0; other < count && strcmp(wanted[other], recipe); other++)
			;
		if (other == count && count < (short)NUMBEROF(wanted))
			wanted[count++] = recipe;
	}
	for (index = 0; index < count; index++)
	{
		unsigned long before = scene_packs_reserved_bytes();
		unsigned long long started = vita_host_time_us();

		/* (Forge's own file pack of the kind when the session has it: its
		characters are there, the same tags) */
		{
			static char const *const same[][2] =
			{
				{ "command_marines", "marine_ai" }, { "mode_covenant", "covenant_ai" }, { "mode_flood", "flood_ai" },
				{ "mode_sentinels", "sentinel_ai" },
			};
			short kind;
			boolean have = FALSE;

			for (kind = 0; kind < (short)NUMBEROF(same); kind++)
			{
				short pack = forge_pack_of_name(same[kind][1]);

				if (!strcmp(same[kind][0], wanted[index]) && pack != NONE && (forge_globals.packs_session & (1UL << pack)))
					have = TRUE;
			}
			if (have)
			{
				platform_log("forge modes: build-out: %s's characters are in the session's Forge pack", wanted[index]);
				continue;
			}
		}
		if (scene_packs_load_in_memory(wanted[index]))
		{
			platform_log("forge modes: build-out: %s in memory in %.1f s (%lu KB more of the tag cache)", wanted[index],
				(double)(vita_host_time_us() - started) / 1000000.0, (scene_packs_reserved_bytes() - before) / 1024);
		}
		else
		{
			char why[160];
			long progress = 0;

			why[0] = 0;
			scene_packs_status(wanted[index], &progress, why, sizeof(why));
			platform_log("forge modes: build-out: %s not loaded: %s", wanted[index], why[0] ? why : "?");
		}
	}
}

/* ---------- public code (forge.c's) */

/* (forge_map_loaded, after the layout's markers) the last game's forgotten;
a game asked for begun on its map once the player has spawned */
static void forge_modes_map_loaded(
	char const *scenario_name,
	boolean forge_game)
{
	if (forge_modes.running && forge_modes.difficulty != NONE)
		game_difficulty_level_set(forge_modes.difficulty_before);
	forge_modes.running = _forge_mode_none;
	forge_modes.pending = _forge_mode_none;
	forge_modes.over = FALSE;
	forge_modes.reported = FALSE;
	forge_modes.banner_until = 0;
#ifndef HALO_RELEASE
	if (getenv("HALO_TEST_FIREFIGHT_GAME") && forge_game)
		forge_modes.requested = _forge_mode_firefight;
#endif
	if (forge_modes.requested == _forge_mode_none)
		return;
	if (!forge_game || !scenario_name)
	{
		forge_modes.requested = _forge_mode_none;
		return;
	}
	forge_modes.pending = forge_modes.requested;
	forge_modes.requested = _forge_mode_none;
	forge_modes_build_out();
	platform_log("forge modes: %s loaded for a FIREFIGHT game", scenario_name);
}

/* (forge_update, each frame) the game asked for begun once the player has
spawned; the game run */
static void forge_modes_update(
	void)
{
	if (forge_modes.pending != _forge_mode_none && !forge_modes.running)
	{
		long player_index = forge_modes_local_player();

		if (forge_globals.game_active && player_index != NONE && forge_modes_living_unit(player_get(player_index)->unit_index) &&
			!game_time_get_paused())
		{
			forge_modes_begin();
		}
	}
	if (!forge_modes.running || game_time_get_paused())
		return;
	if (!forge_globals.game_active || game_connection() != _game_connection_local)
	{
		forge_modes.running = _forge_mode_none;
		command_squads_host(FALSE);
		return;
	}
	if (game_time_get() < forge_modes.next_think_time && forge_modes.state != _forge_modes_state_wave)
		return;
	forge_modes.next_think_time = game_time_get() + FORGE_MODES_THINK_TICKS;
	forge_modes_firefight_update();
}

/* (forge_draw's, the HUD) the round, the score, the lives; the banner */
static void forge_modes_draw(
	short local_player_index)
{
	long font_index;
	short height;
	rectangle2d window = render.camera.window_bounds;
	rectangle2d bounds;
	char line[128];

	if (!forge_modes.running || local_player_index != forge_globals.local_player_index)
		return;
	font_index = forge_globals.hud_font_looked_up && forge_globals.hud_label_font_index != NONE ? forge_globals.hud_label_font_index :
		hud_get_font_index();
	if (font_index == NONE)
		return;
	height = forge_font_height(font_index);
	bounds = window;
	bounds.y0 = (short)(window.y0 + 14);
	bounds.y1 = (short)(bounds.y0 + height);
	if (forge_modes.firefight.sets)
		snprintf(line, sizeof(line), T("%s  -  SET %d/%d  ROUND %d/%d  WAVE %d/%d"), T(FORGE_FIREFIGHT_NAME), forge_modes.set,
			forge_modes.firefight.sets, forge_modes.round, forge_modes.firefight.rounds, forge_modes.wave, forge_modes.firefight.waves);
	else
		snprintf(line, sizeof(line), T("%s  -  SET %d  ROUND %d/%d  WAVE %d/%d"), T(FORGE_FIREFIGHT_NAME), forge_modes.set,
			forge_modes.round, forge_modes.firefight.rounds, forge_modes.wave, forge_modes.firefight.waves);
	forge_draw_line(font_index, &bounds, 2, 0.95f, 0.82f, 0.45f, line);
	bounds.y0 = bounds.y1;
	bounds.y1 = (short)(bounds.y0 + height);
	if (forge_modes.lives == NONE)
		snprintf(line, sizeof(line), T("SCORE %ld   LIVES -   ENEMIES %d"), forge_modes.score, forge_modes_alive(FALSE));
	else
		snprintf(line, sizeof(line), T("SCORE %ld   LIVES %d   ENEMIES %d"), forge_modes.score, forge_modes.lives,
			forge_modes_alive(FALSE));
	forge_draw_line(font_index, &bounds, 2, 0.88f, 0.92f, 0.97f, line);
	/* (the round's objective, its time) */
	if (forge_modes.objective != NONE && !forge_modes.objective_done && forge_modes.objective < forge_globals.spawn_count)
	{
		struct forge_spawn const *spawn = &forge_globals.spawns[forge_modes.objective];

		bounds.y0 = bounds.y1;
		bounds.y1 = (short)(bounds.y0 + height);
		if (spawn->variant == _forge_mode_objective_hold_zone)
			snprintf(line, sizeof(line), T("HOLD THE ZONE %ld/%d S"), forge_modes.objective_ticks / TICKS_PER_SECOND, spawn->mode.seconds);
		else if (spawn->variant == _forge_mode_objective_defend_zone)
			snprintf(line, sizeof(line), T("DEFEND THE ZONE: BREACHED %ld/%d S"), forge_modes.objective_ticks / TICKS_PER_SECOND,
				spawn->mode.seconds);
		else
			snprintf(line, sizeof(line), "%s", T("KILL THE BOSS"));
		forge_draw_line(font_index, &bounds, 2, 1.f, 0.82f, 0.3f, line);
	}
	if (forge_modes.firefight.round_minutes)
	{
		long left = (long)forge_modes.firefight.round_minutes * 60 - (game_time_get() - forge_modes.round_start_time) / TICKS_PER_SECOND;

		left = MAX(0, left);
		bounds.y0 = bounds.y1;
		bounds.y1 = (short)(bounds.y0 + height);
		snprintf(line, sizeof(line), T("ROUND TIME %ld:%02ld"), left / 60, left % 60);
		forge_draw_line(font_index, &bounds, 2, 0.88f, 0.92f, 0.97f, line);
	}
	if (forge_modes.boss_unit_index != NONE && forge_modes_living_unit(forge_modes.boss_unit_index))
	{
		struct object_datum const *boss = object_get(forge_modes.boss_unit_index);

		bounds.y0 = bounds.y1;
		bounds.y1 = (short)(bounds.y0 + height);
		snprintf(line, sizeof(line), T("BOSS: %s %d%%"), forge_modes.boss_name,
			(int)(100.f * PIN(1.f - boss->object.current_body_damage, 0.f, 1.f) + 0.5f));
		forge_draw_line(font_index, &bounds, 2, 1.f, 0.55f, 0.35f, line);
	}
	if (forge_modes.banner[0] && system_milliseconds() < forge_modes.banner_until)
	{
		bounds = window;
		bounds.y0 = (short)(window.y0 + (window.y1 - window.y0) * 30 / 100);
		bounds.y1 = (short)(bounds.y0 + height);
		forge_draw_line(font_index, &bounds, 2, 1.f, 0.9f, 0.55f, forge_modes.banner);
		if (forge_modes.banner_line[0])
		{
			bounds.y0 = bounds.y1;
			bounds.y1 = (short)(bounds.y0 + height);
			forge_draw_line(font_index, &bounds, 2, 0.85f, 0.88f, 0.92f, forge_modes.banner_line);
		}
	}
}

void forge_modes_game_request(
	short mode)
{
	forge_modes.requested = mode == FORGE_MODE_REQUEST_FIREFIGHT ? _forge_mode_firefight : _forge_mode_none;
	if (mode == FORGE_MODE_REQUEST_FIREFIGHT)
		platform_log("forge modes: the next Forge game a FIREFIGHT game");
}

boolean forge_modes_carnage_report(
	struct carnage_report *report,
	boolean in_game)
{
	static struct carnage_report_row players[CARNAGE_REPORT_MAXIMUM_ROWS];
	struct carnage_report_row *team;
	long player_count = 0;
	long index;

	if (!forge_modes.reported)
		return FALSE;
	for (index = 0; index < report->row_count && player_count < CARNAGE_REPORT_MAXIMUM_ROWS; index++)
	{
		if (!report->rows[index].team_row)
			players[player_count++] = report->rows[index];
	}
	report->type = CARNAGE_REPORT_TYPE_FIREFIGHT;
	report->teams = TRUE;
	report->team_count = 1;
	report->winning_row = NONE;
	report->winning_team = !in_game && forge_modes.over && forge_modes.won ? 0 : NONE;
	team = &report->rows[0];
	csmemset(team, 0, sizeof(*team));
	team->team_row = TRUE;
	team->team = 0;
	team->color = 2;
	team->won = report->winning_team == 0;
	team->player_index = NONE;
	team->machine = NONE;
	team->local_player_index = NONE;
	snprintf(team->name, sizeof(team->name), "%s", T(FORGE_FIREFIGHT_NAME));
	snprintf(team->score, sizeof(team->score), "%ld", forge_modes.score);
	team->score_value = forge_modes.score;
	team->kills = forge_modes.kills;
	team->deaths = forge_modes.deaths;
	team->objective[0] = forge_modes.waves_cleared;
	team->objective[1] = forge_modes.bosses_killed;
	report->row_count = 1;
	for (index = 0; index < player_count && report->row_count < CARNAGE_REPORT_MAXIMUM_ROWS; index++)
	{
		struct carnage_report_row *player = &report->rows[report->row_count++];
		long absolute = players[index].player_index != NONE ? DATUM_INDEX_TO_ABSOLUTE_INDEX(players[index].player_index) : NONE;

		*player = players[index];
		player->team = 0;
		player->color = 2;
		player->place = 0;
		player->tied = FALSE;
		player->won = team->won;
		if (absolute >= 0 && absolute < FORGE_SPAWN_PLAYERS)
		{
			player->score_value = forge_modes.player_scores[absolute];
			player->kills = forge_modes.player_kill_counts[absolute];
			player->deaths = forge_modes.player_deaths[absolute];
		}
		snprintf(player->score, sizeof(player->score), "%ld", player->score_value);
		player->objective[0] = forge_modes.waves_cleared;
		player->objective[1] = 0;
		team->assists += player->assists;
		team->local |= player->local;
	}
	report->player_count = player_count;
	return TRUE;
}

/* (forge_command: "mode ...") the tests' and the console's */
static boolean forge_modes_command(
	char const *rest)
{
	if (!strcmp(rest, "firefight"))
	{
		forge_modes_game_request(FORGE_MODE_REQUEST_FIREFIGHT);
		return TRUE;
	}
	if (!strcmp(rest, "where"))
	{
		platform_log("forge modes: %s, state %d, set %d round %d wave %d, score %ld, kills %ld (the player's %ld), deaths %ld, "
			"lives %d, enemies %d, allies %d, pending %d, difficulty %d, skulls on %d", forge_modes.running ? "running" : "not running",
			forge_modes.state, forge_modes.set, forge_modes.round, forge_modes.wave, forge_modes.score, forge_modes.kills,
			forge_modes.player_kills, forge_modes.deaths, forge_modes.lives, forge_modes_alive(FALSE), forge_modes_alive(TRUE),
			forge_modes.pending_count, game_difficulty_level_get(), forge_modes.skulls_on);
		return TRUE;
	}
	/* (tests) "mode clear": every enemy killed as the local player's kill;
	"mode die": the player killed */
	if (!strcmp(rest, "clear") && forge_modes.running)
	{
		short index;
		long player_index = forge_modes_local_player();

		for (index = 0; index < forge_modes.unit_count; index++)
		{
			struct unit_datum *unit = forge_modes_living_unit(forge_modes.units[index].unit_index);

			if (!unit || forge_modes.units[index].ally)
				continue;
			unit->unit.attackers[0].player_index = player_index;
			unit->unit.attackers[0].object_index = player_index != NONE ? player_get(player_index)->unit_index : NONE;
			unit->unit.attackers[0].game_time_stamp = (unsigned long)game_time_get();
			unit->unit.attackers[0].damage_inflicted = 1.f;
			unit_kill(forge_modes.units[index].unit_index);
		}
		platform_log("forge modes: clear: every enemy killed");
		return TRUE;
	}
	/* (tests) "mode put x y z": the player there */
	if (!strncmp(rest, "put ", 4))
	{
		real_point3d at;
		long player_index = forge_modes_local_player();
		long unit_index = player_index != NONE ? player_get(player_index)->unit_index : NONE;

		if (sscanf(rest + 4, "%f %f %f", &at.x, &at.y, &at.z) != 3 || !forge_modes_living_unit(unit_index))
			return FALSE;
		object_set_position(unit_index, &at, NULL, NULL);
		object_get(unit_index)->object.translational_velocity = *global_zero_vector3d;
		platform_log("forge modes: put: the player at %.2f %.2f %.2f", at.x, at.y, at.z);
		return TRUE;
	}
	if (!strcmp(rest, "die") && forge_modes.running)
	{
		long player_index = forge_modes_local_player();

		if (player_index != NONE && forge_modes_living_unit(player_get(player_index)->unit_index))
			unit_kill(player_get(player_index)->unit_index);
		return TRUE;
	}
	return FALSE;
}
