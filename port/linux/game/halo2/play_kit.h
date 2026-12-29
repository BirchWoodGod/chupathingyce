/*
PLAY_KIT.H

(port, test builds only: nothing of it in a release build or on the Vita)
the play-test kit, play_kit.c: a state line a second, commands that walk,
fight and drive the local player with the pad, menu rows picked by their
text, sound kept in a WAV file. What the menus and the HUDs give it.
*/
#ifndef HALO2_PLAY_KIT_H
#define HALO2_PLAY_KIT_H

#if !defined(HALO_RELEASE) && !defined(HALO_VITA)
#define HALO_PLAY_KIT 1
#endif

#ifdef HALO_PLAY_KIT

enum
{
	PLAY_KIT_MENU_ROWS = 48,
	PLAY_KIT_MENU_TEXT = 72,
	/* (a menu's pick) no row: the screen read only; one screen back */
	PLAY_KIT_MENU_READ = -1,
	PLAY_KIT_MENU_BACK = -2,
};

/* a menu as its player sees it: the screen's name, its rows' words (UTF-8)
and the focused row */
struct play_kit_menu
{
	char screen[64];
	short row_count;
	short focus;
	char rows[PLAY_KIT_MENU_ROWS][PLAY_KIT_MENU_TEXT];
};

/* each menu's own (h3_menu.c, h3_menu_basic.c, h3_pause.c, h2_menu.c): FALSE
when it is not up; else its screen and rows, and with a pick the row focused
and chosen as the A button chooses it (PLAY_KIT_MENU_BACK: as B) */
boolean h3_menu_play_kit(struct play_kit_menu *menu, short pick);
boolean h3_menu_basic_play_kit(struct play_kit_menu *menu, short pick);
boolean h3_pause_play_kit(struct play_kit_menu *menu, short pick);
boolean h2_menu_play_kit(struct play_kit_menu *menu, short pick);

/* whether the kit is on (debug.play_kit): asked before anything is given to it */
boolean play_kit_on(void);
/* (a HUD's draw) an element drawn this frame, by its name; the frame's start */
void play_kit_hud_frame(void);
void play_kit_hud_element(char const *name);
/* a row's words from the menus' 16-bit text */
void play_kit_text(wchar_t const *in, char *out, long size);
/* a row kept (a menu whose rows exist only as they are drawn) */
void play_kit_menu_row(struct play_kit_menu *menu, char const *text, boolean focused);
/* (halo2_mode.c, each pass of the main loop) the kit's work */
void play_kit_update(void);
/* (h2_spec_play.c, the end of each game tick) "record"'s line */
void play_kit_tick(void);
/* (h2_projectiles.c, a round just made) noted for "record"'s line */
void play_kit_projectile_new(long projectile_index);
/* (main.c's test commands) "@kit ..." */
void play_kit_command(char const *text);
/* (dsound_sdl.c's mix) the frames given to the sound device: kept in the WAV */
void play_kit_sound_frames(float const *frames, unsigned long count, int channels, int rate);

#endif
#endif
