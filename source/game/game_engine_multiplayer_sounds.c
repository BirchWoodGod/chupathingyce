/*
GAME_ENGINE_MULTIPLAYER_SOUNDS.C

symbols in this file:
000A1460 0060:
	_code_000a1460 (0000)
000A14C0 0020:
	_code_000a14c0 (0000)
000A14E0 0050:
	_game_engine_update_multiplayer_sound (0000)
000A1530 0080:
	_code_000a1530 (0000)
000A15B0 0050:
	_game_engine_play_multiplayer_sound (0000)
000A1600 0030:
	_game_engine_intialize_queued_sounds (0000)
002DE530 002b:
	_data_002de530 (0000)
0043EB78 002c:
	_bss_0043eb78 (0000)
*/

/* ---------- headers */

#include "cseries.h"

#include "game/game_globals.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "sound/game_sound.h"
#include "sound/sound_definitions.h"

/* ---------- constants */

enum multiplayer_information_sound
{
	_multiplayer_sound_play_ball,
	_multiplayer_sound_game_over,
	_multiplayer_sound_one_minute_to_win,
	_multiplayer_sound_30_seconds_to_win,
	_multiplayer_sound_red_team_minute_to_win,
	_multiplayer_sound_red_team_30_seconds_to_win,
	_multiplayer_sound_blue_team_minute_to_win,
	_multiplayer_sound_blue_team_30_seconds_to_win,
	_multiplayer_sound_blue_team_has_the_flag,
	_multiplayer_sound_blue_team_flag_returned,
	_multiplayer_sound_blue_team_score,
	_multiplayer_sound_red_team_has_the_flag,
	_multiplayer_sound_red_team_flag_returned,
	_multiplayer_sound_red_team_score,
	_multiplayer_sound_double_kill,
	_multiplayer_sound_triple_kill,
	_multiplayer_sound_killtacular,
	_multiplayer_sound_running_riot,
	_multiplayer_sound_killing_spree,
	_multiplayer_sound_oddball,
	_multiplayer_sound_race,
	_multiplayer_sound_slayer,
	_multiplayer_sound_capture_the_flag,
	_multiplayer_sound_warthog,
	_multiplayer_sound_ghost,
	_multiplayer_sound_scorpion,
	_multiplayer_sound_countdown_timer,
	_multiplayer_sound_teleporter_activate,
	_multiplayer_sound_flag_failure,
	_multiplayer_sound_countdown_for_respawn,
	_multiplayer_sound_hill_move,
	_multiplayer_sound_player_respawn,
	_multiplayer_sound_team_king_of_the_hill,
	_multiplayer_sound_team_oddball,
	_multiplayer_sound_team_race,
	_multiplayer_sound_team_slayer,
	_multiplayer_sound_king_of_the_hill,
	_multiplayer_sound_blue_team_ctf,
	_multiplayer_sound_red_team_ctf,
	_multiplayer_sound_hill_contested,
	_multiplayer_sound_hill_controlled,
	_multiplayer_sound_hill_occupied,
	_multiplayer_sound_countdown_timer_end,
	_multiplayer_sound_ting,
	NUMBER_OF_MULTIPLAYER_INFORMATION_SOUNDS
};

enum
{
	MAXIMUM_QUEUED_MULTIPLAYER_SOUNDS = 5,
	MULTIPLAYER_SOUND_QUEUE_INITIAL_DELAY_TICKS = 2 * TICKS_PER_SECOND,
};

/* ---------- macros */

/* ---------- structures */

struct queued_multiplayer_sound
{
	long sound_index;
	long delay_ticks;
	/* port: a line of the announcer is queued by its priority, and a
	waiting one that has waited too long is let go; a line that is not one
	of the multiplayer information's (Halo 2's betrayal, suicide, ...) is
	named by its sound tag instead */
	long tag_index;
	short priority;
	long waited_ticks;
};

struct game_globals_multiplayer_sound_view
{
	byte unused[0x164];
	struct tag_block multiplayer_information;
};

typedef char verify_game_globals_multiplayer_information_offset[
	offsetof(struct game_globals_multiplayer_sound_view, multiplayer_information) == 0x164 ? 1 : -1];

/* ---------- prototypes */

/* game_engine_play_multiplayer_sound_immediate */
static void _game_engine_play_multiplayer_sound(
	long sound_index);
/* game_engine_queue_multiplayer_sound */
static void play_queued_sound(
	struct queued_multiplayer_sound const *queued);
static void push_queued_priority_sound(
	long sound_index,
	long tag_index,
	long delay_ticks,
	short priority);
static void push_queued_sound(
	long sound_index,
	long delay_ticks);
static short multiplayer_sound_priority(
	long sound_index);
/* game_engine_get_multiplayer_sound_duration */
static long get_sound_length_in_ticks(
	long sound_index);

/* ---------- globals */

static boolean sound_is_queueable[_multiplayer_sound_ting] =
{
	TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,
	TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,
	TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,
	TRUE, TRUE,
	FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
	TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,
	TRUE, TRUE, FALSE,
};

static long mp_sound_queue_count = 0;
static struct queued_multiplayer_sound mp_sound_queue[
	MAXIMUM_QUEUED_MULTIPLAYER_SOUNDS] = { 0 };

/* ---------- public code */

static void _game_engine_play_multiplayer_sound(
	long sound_index)
{
	struct game_globals_multiplayer_sound_view *game_globals;
	struct game_globals_multiplayer_information *multiplayer_information;
	struct tag_reference *sound;

	global_scenario_get();
	game_globals = (struct game_globals_multiplayer_sound_view *)scenario_get_game_globals();
#ifdef HALO_LINUX
	/* port: a campaign map's globals carry no multiplayer information (a
	Forge Firefight game on a campaign mission, forge_campaign.inc): no
	announcer */
	if (game_globals->multiplayer_information.count <= 0)
		return;
#endif
	multiplayer_information = TAG_BLOCK_GET_ELEMENT(
		&game_globals->multiplayer_information,
		0,
		struct game_globals_multiplayer_information);
	if (multiplayer_information && sound_index < multiplayer_information->sounds.count)
	{
		sound = TAG_BLOCK_GET_ELEMENT(
			&multiplayer_information->sounds,
			sound_index,
			struct tag_reference);
		if (sound && sound->index != NONE)
			unspatialized_impulse_sound_new(sound->index, 1.0f);
	}

	return;
}

/* port: how much a line matters when several wait (the first of the
queue is the one playing): the game's end, a win coming, flags and hills, the
kills in a row, then the names of the games and the rest */
static short multiplayer_sound_priority(
	long sound_index)
{
	switch (sound_index)
	{
	case _multiplayer_sound_game_over:
		return 100;
	case _multiplayer_sound_one_minute_to_win:
	case _multiplayer_sound_30_seconds_to_win:
	case _multiplayer_sound_red_team_minute_to_win:
	case _multiplayer_sound_red_team_30_seconds_to_win:
	case _multiplayer_sound_blue_team_minute_to_win:
	case _multiplayer_sound_blue_team_30_seconds_to_win:
		return 80;
	case _multiplayer_sound_blue_team_has_the_flag:
	case _multiplayer_sound_blue_team_flag_returned:
	case _multiplayer_sound_blue_team_score:
	case _multiplayer_sound_red_team_has_the_flag:
	case _multiplayer_sound_red_team_flag_returned:
	case _multiplayer_sound_red_team_score:
		return 60;
	case _multiplayer_sound_hill_contested:
	case _multiplayer_sound_hill_controlled:
	case _multiplayer_sound_hill_occupied:
		return 50;
	case _multiplayer_sound_double_kill:
	case _multiplayer_sound_triple_kill:
	case _multiplayer_sound_killtacular:
	case _multiplayer_sound_running_riot:
	case _multiplayer_sound_killing_spree:
		return 40;
	case _multiplayer_sound_play_ball:
		return 30;
	}

	return 20;
}

static void push_queued_sound(
	long sound_index,
	long delay_ticks)
{
	push_queued_priority_sound(sound_index, NONE, delay_ticks, multiplayer_sound_priority(sound_index));

	return;
}

/* port: queued after the lines of its priority or more and before the
lower ones; the queue full, the lowest priority waiting goes if the new line
is above it, else the new one does */
static void push_queued_priority_sound(
	long sound_index,
	long tag_index,
	long delay_ticks,
	short priority)
{
	long position = mp_sound_queue_count;

	while (position > 1 && mp_sound_queue[position - 1].priority < priority)
		position--;
	if (mp_sound_queue_count >= MAXIMUM_QUEUED_MULTIPLAYER_SOUNDS)
	{
		if (position >= mp_sound_queue_count)
			return;
		mp_sound_queue_count--;
	}
	{
		long i;

		for (i = mp_sound_queue_count; i > position; i--)
			mp_sound_queue[i] = mp_sound_queue[i - 1];
	}
	mp_sound_queue[position].sound_index = sound_index;
	mp_sound_queue[position].tag_index = tag_index;
	mp_sound_queue[position].delay_ticks = delay_ticks;
	mp_sound_queue[position].priority = priority;
	mp_sound_queue[position].waited_ticks = 0;
	mp_sound_queue_count++;

	return;
}

static void play_queued_sound(
	struct queued_multiplayer_sound const *queued)
{
	if (queued->tag_index != NONE)
		unspatialized_impulse_sound_new(queued->tag_index, 1.0f);
	else
		_game_engine_play_multiplayer_sound(queued->sound_index);

	return;
}

void game_engine_update_multiplayer_sound(
	void)
{
	long i;

	/* port: a line that has waited 8 seconds is let go unless it is one that must be heard */
	for (i = 1; i < mp_sound_queue_count; i++)
	{
		if (++mp_sound_queue[i].waited_ticks > 8 * TICKS_PER_SECOND && mp_sound_queue[i].priority < 60)
		{
			long j;

			for (j = i + 1; j < mp_sound_queue_count; j++)
				mp_sound_queue[j - 1] = mp_sound_queue[j];
			mp_sound_queue_count--;
			i--;
		}
	}
	if (mp_sound_queue_count && --mp_sound_queue[0].delay_ticks == 0)
	{
		for (i = 1; i < mp_sound_queue_count; i++)
			mp_sound_queue[i - 1] = mp_sound_queue[i];

		if (--mp_sound_queue_count)
			play_queued_sound(&mp_sound_queue[0]);
	}

	return;
}

static long get_sound_length_in_ticks(
	long sound_index)
{
	struct game_globals_multiplayer_sound_view *game_globals;
	struct game_globals_multiplayer_information *multiplayer_information;
	struct tag_reference *sound;

	global_scenario_get();
	game_globals = (struct game_globals_multiplayer_sound_view *)scenario_get_game_globals();
#ifdef HALO_LINUX
	/* port: none on a campaign map (above) */
	if (game_globals->multiplayer_information.count <= 0)
		return 0;
#endif
	multiplayer_information = TAG_BLOCK_GET_ELEMENT(
		&game_globals->multiplayer_information,
		0,
		struct game_globals_multiplayer_information);
	if (!multiplayer_information)
		return 0;
	if (sound_index >= multiplayer_information->sounds.count)
		return 0;

	sound = TAG_BLOCK_GET_ELEMENT(
		&multiplayer_information->sounds,
		sound_index,
		struct tag_reference);
	if (!sound)
		return 0;
	if (sound->index == NONE)
		return 0;

	return (long)(sound_definition_get(sound->index)->longest_permutation_length * TICKS_PER_SECOND) / 1000;
}

#ifdef HALO_LINUX
/* port: whether the level is a Halo 2 one (its scenario named "h2\\...") */
static boolean multiplayer_sounds_level_is_halo2(
	void)
{
	return global_scenario_index != NONE && tag_get_name(global_scenario_index) &&
		!strncmp(tag_get_name(global_scenario_index), "h2\\", 3);
}
#endif

void game_engine_play_h2_announcement(char const *h2_name);

void game_engine_play_multiplayer_sound(
	long sound_index)
{
#ifdef HALO_LINUX
	/* port: a Halo 2 level's kills and sprees are said by its own announcer
	(port/linux/game/h2_hud.c's events), not by the stock count of them */
	if (multiplayer_sounds_level_is_halo2())
	{
		/* (its game type lines Halo 2's own: the multiplayer globals'
		events' announcer sounds - kind, event - from the player's map,
		port/linux/game/h2_hud.c; a sound Halo 2 has not: nothing) */
		extern char const *h2_hud_mp_event_sound(int kind, int event);
		enum { general = 0, slayer = 2, ctf = 3, oddball = 4, king = 5, juggernaut = 6 };
		int kind = NONE, event = NONE;
		char const *name;

		switch (sound_index)
		{
		case _multiplayer_sound_double_kill:
		case _multiplayer_sound_triple_kill:
		case _multiplayer_sound_killtacular:
		case _multiplayer_sound_running_riot:
		case _multiplayer_sound_killing_spree:
			return;
		case _multiplayer_sound_play_ball: kind = oddball, event = 4; break;
		case _multiplayer_sound_game_over: kind = general, event = 19; break;
		case _multiplayer_sound_one_minute_to_win: kind = general, event = 7; break;
		case _multiplayer_sound_30_seconds_to_win: kind = general, event = 9; break;
		case _multiplayer_sound_red_team_minute_to_win:
		case _multiplayer_sound_blue_team_minute_to_win: kind = general, event = 8; break;
		case _multiplayer_sound_red_team_30_seconds_to_win:
		case _multiplayer_sound_blue_team_30_seconds_to_win: kind = general, event = 10; break;
		case _multiplayer_sound_blue_team_has_the_flag:
		case _multiplayer_sound_red_team_has_the_flag: kind = ctf, event = 1; break;
		case _multiplayer_sound_blue_team_flag_returned:
		case _multiplayer_sound_red_team_flag_returned: kind = ctf, event = 3; break;
		case _multiplayer_sound_blue_team_score:
		case _multiplayer_sound_red_team_score: kind = ctf, event = 5; break;
		case _multiplayer_sound_flag_failure: kind = ctf, event = 7; break;
		case _multiplayer_sound_oddball:
		case _multiplayer_sound_team_oddball: kind = oddball, event = 0; break;
		case _multiplayer_sound_slayer:
		case _multiplayer_sound_team_slayer: kind = slayer, event = 0; break;
		case _multiplayer_sound_capture_the_flag:
		case _multiplayer_sound_blue_team_ctf:
		case _multiplayer_sound_red_team_ctf: kind = ctf, event = 0; break;
		case _multiplayer_sound_king_of_the_hill:
		case _multiplayer_sound_team_king_of_the_hill: kind = king, event = 0; break;
		case _multiplayer_sound_hill_move: kind = king, event = 4; break;
		case _multiplayer_sound_hill_contested: kind = king, event = 2; break;
		case _multiplayer_sound_hill_controlled: kind = king, event = 1; break;
		default: break;
		}
		if (kind != NONE)
		{
			if ((name = h2_hud_mp_event_sound(kind, event)) != NULL)
				game_engine_play_h2_announcement(name);
			return;
		}
	}
#endif
	if (sound_is_queueable[sound_index])
	{
		long before = mp_sound_queue_count;

		push_queued_sound(
			sound_index,
			get_sound_length_in_ticks(sound_index) + 5);
		if (before == 0 && mp_sound_queue_count == 1)
			_game_engine_play_multiplayer_sound(sound_index);
	}
	else
	{
		_game_engine_play_multiplayer_sound(sound_index);
	}

	return;
}

#ifdef HALO_LINUX
/* port: a line of Halo 2's announcer that this engine's multiplayer
information has no sound for (betrayal, suicide, the lead changing, sudden
death...), queued with the rest by its priority: `h2_name` as the Halo 2 maps
name it (port/linux/game/h2_sound.h); nothing if the level has not the sound */
void game_engine_play_h2_announcement(
	char const *h2_name)
{
	extern long h2_sound_vessel(char const *h2_name);
	long tag_index = h2_sound_vessel(h2_name);
	short priority = 35;
	long ticks;

	if (tag_index == NONE)
		return;
	if (strstr(h2_name, "countdown"))
		priority = 80;
	else if (strstr(h2_name, "game_over"))
		priority = 100;
	else if (strstr(h2_name, "sudden_death") || strstr(h2_name, "round_over"))
		priority = 90;
	else if (strstr(h2_name, "betray") || strstr(h2_name, "suicide"))
		priority = 45;
	else if (strstr(h2_name, "team_change"))
		priority = 20;
	else if (strstr(h2_name, "flavor"))
		priority = 40;
	ticks = (long)(sound_definition_get(tag_index)->longest_permutation_length * TICKS_PER_SECOND) / 1000 + 5;
	{
		long before = mp_sound_queue_count;

		push_queued_priority_sound(NONE, tag_index, ticks, priority);
		if (before == 0 && mp_sound_queue_count == 1)
			unspatialized_impulse_sound_new(tag_index, 1.0f);
	}

	return;
}

/* (Halo 2's kill and spree lines - its multiplayer globals' flavor events,
one a kill - are told by port/linux/game/h2_hud.c's h2_hud_player_killed,
with their text, from the player's own map) */
#endif

void game_engine_intialize_queued_sounds(
	void)
{
	csmemset(
		mp_sound_queue,
		0,
		sizeof(mp_sound_queue));
	mp_sound_queue_count = 1;
	mp_sound_queue[0].sound_index = NONE;
	mp_sound_queue[0].delay_ticks = MULTIPLAYER_SOUND_QUEUE_INITIAL_DELAY_TICKS;

	return;
}

/* ---------- private code */
