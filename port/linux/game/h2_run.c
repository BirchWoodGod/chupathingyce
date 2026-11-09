/*
H2_RUN.C

port, test only (not in a release build): the Halo 2 campaign auto-run
harness's event log (tools/h2run.sh). With HALO_H2_RUN set, a Halo 2 level's
script events are logged as they happen, one line each:

	h2run <tick> <ms> <kind> <text>

tick: the game time (30 a second), ms: the host's clock since the first
line (wall time: on a fixed tick it runs ahead of the game's), kind:

	script    a startup or dormant script's thread began (start) or ended (end)
	wake      a script woke another
	squad     ai_place / ai_place_in_vehicle / ai_kill / ai_erase / ai_migrate / ai_disposable / ai_renew / ai_vehicle_exit
	placed    the actors ai_place made (h2_ai.c)
	drop      vehicle_unload / vehicle_load_magic / a dropship made
	cine      cinematic_start / _stop / skip start and stop, camera control,
	          fade_in / fade_out, cinematic_set_title
	bsp       switch_bsp (asked); bsp_loaded (main.c's poll: done)
	save      game_save* asked; checkpoint lines in the log are what was taken
	revert    game_revert asked; revert (main.c's poll: the game time went back)
	music     sound_looping_start / _stop / _set_alternate
	dialogue  sound_impulse_start, ai_play_line*, cs_play_line
	objective objectives_show_up_to / objectives_finish_up_to
	segment   data_mine_set_mission_segment
	won       game_won, game_lost
	death     a player's unit died (main.c's poll)
	harness   what the harness itself did (a step, a skip, an assist)

h2_run_wait_text: an event whose line holds this text is noted (main.c's
"@waitlog text"), h2_run_wait_seen.
*/

#include "cseries.h"
#include "game/game.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(const char *format, ...);
unsigned long system_milliseconds(void);

#if !defined(HALO_RELEASE)

static int h2_run_state = -1;
static unsigned long h2_run_started;
/* (the beats logged: kinds that move a mission on, for main.c's real-time
mode - nothing new for a while is when it steps in) */
unsigned long h2_run_beats;
char h2_run_wait_text[96];
boolean h2_run_wait_seen;
/* (a beat's shot asked for: main.c takes it, rate-limited) */
char h2_run_shot_kind[16];
/* (between cinematic_skip_start_internal and _stop_internal: a skip lands
on the skip's save, not an older checkpoint - main.c skips only then) */
boolean h2_run_skippable;

boolean h2_run_enabled(
	void)
{
	if (h2_run_state < 0)
	{
		char const *setting = getenv("HALO_H2_RUN");

		h2_run_state = setting && *setting && strcmp(setting, "0") != 0;
		h2_run_started = system_milliseconds();
	}
	return h2_run_state > 0;
}

static struct
{
	char const *name;
	char const *kind;
	boolean prefix;
	boolean beat;
	boolean shot;
} const h2_run_watched[] =
{
	{ "ai_place_in_vehicle", "squad", FALSE, TRUE, FALSE },
	{ "ai_place", "squad", FALSE, TRUE, FALSE },
	{ "ai_kill", "squad", TRUE, FALSE, FALSE },
	{ "ai_erase", "squad", TRUE, FALSE, FALSE },
	{ "ai_migrate", "squad", FALSE, FALSE, FALSE },
	/* (the H2EK reference's timeline has them: ai_print_disposal / ai_print_scripting) */
	{ "ai_disposable", "squad", FALSE, FALSE, FALSE },
	{ "ai_renew", "squad", FALSE, FALSE, FALSE },
	{ "ai_vehicle_exit", "squad", FALSE, FALSE, FALSE },
	{ "vehicle_unload", "drop", FALSE, TRUE, FALSE },
	{ "vehicle_load_magic", "drop", FALSE, FALSE, FALSE },
	{ "cinematic_start", "cine", FALSE, TRUE, TRUE },
	{ "cinematic_stop", "cine", FALSE, TRUE, FALSE },
	{ "cinematic_skip_start", "cine", TRUE, FALSE, FALSE },
	{ "cinematic_skip_stop", "cine", TRUE, FALSE, FALSE },
	{ "cinematic_set_title", "cine", FALSE, TRUE, TRUE },
	{ "camera_control", "cine", FALSE, FALSE, FALSE },
	{ "fade_in", "cine", FALSE, FALSE, FALSE },
	{ "fade_out", "cine", FALSE, FALSE, FALSE },
	{ "switch_bsp", "bsp", TRUE, TRUE, FALSE },
	{ "game_save", "save", TRUE, TRUE, TRUE },
	{ "game_revert", "revert", FALSE, TRUE, FALSE },
	{ "sound_looping_start", "music", FALSE, TRUE, FALSE },
	{ "sound_looping_stop", "music", FALSE, TRUE, FALSE },
	{ "sound_looping_set_alternate", "music", FALSE, TRUE, FALSE },
	{ "sound_impulse_start", "dialogue", FALSE, FALSE, FALSE },
	{ "ai_play_line", "dialogue", TRUE, FALSE, FALSE },
	{ "cs_play_line", "dialogue", FALSE, FALSE, FALSE },
	{ "objectives_show_up_to", "objective", FALSE, TRUE, FALSE },
	{ "objectives_finish_up_to", "objective", FALSE, TRUE, FALSE },
	{ "data_mine_set_mission_segment", "segment", FALSE, TRUE, TRUE },
	{ "game_won", "won", FALSE, TRUE, TRUE },
	{ "game_lost", "won", FALSE, TRUE, TRUE },
	{ "wake", "wake", FALSE, FALSE, FALSE },
};

/* the kind a watched function's call is logged as (NULL: not watched) */
char const *h2_run_watched_kind(
	char const *function_name)
{
	int i;

	if (!function_name)
		return NULL;
	for (i = 0; i < (int)NUMBEROF(h2_run_watched); i++)
	{
		if (h2_run_watched[i].prefix ? !strncmp(function_name, h2_run_watched[i].name, strlen(h2_run_watched[i].name)) :
			!strcmp(function_name, h2_run_watched[i].name))
		{
			if (h2_run_watched[i].beat)
				h2_run_beats++;
			/* (a skip point set: the cinematic may be skipped - main.c) */
			if (!strcmp(function_name, "cinematic_skip_start_internal"))
				h2_run_skippable = TRUE;
			else if (!strcmp(function_name, "cinematic_skip_stop_internal"))
				h2_run_skippable = FALSE;
			if (h2_run_watched[i].shot && !h2_run_shot_kind[0])
				csstrncpy(h2_run_shot_kind, h2_run_watched[i].kind, sizeof(h2_run_shot_kind) - 1);
			return h2_run_watched[i].kind;
		}
	}
	return NULL;
}

void h2_run_log(
	char const *kind,
	char const *format,
	...)
{
	char text[400];
	va_list arguments;

	if (!h2_run_enabled())
		return;
	va_start(arguments, format);
	vsnprintf(text, sizeof(text), format, arguments);
	va_end(arguments);
	if (h2_run_wait_text[0] && !h2_run_wait_seen && (strstr(text, h2_run_wait_text) || strstr(kind, h2_run_wait_text)))
		h2_run_wait_seen = TRUE;
	platform_log("h2run %ld %lu %s %s", game_in_progress() ? (long)game_time_get() : -1L,
		system_milliseconds() - h2_run_started, kind, text);
}

#else

boolean h2_run_enabled(void) { return FALSE; }
char const *h2_run_watched_kind(char const *function_name) { (void)function_name; return NULL; }
void h2_run_log(char const *kind, char const *format, ...) { (void)kind; (void)format; }

#endif
