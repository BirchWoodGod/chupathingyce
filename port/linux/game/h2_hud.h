/*
H2_HUD.H

Halo 2's HUD on a Halo 2 level (h2_hud.c draws it; h2_hud_make.c makes its
file and bitmaps with the level): the HUD file (t:\h2\<map>.h2hud,
little-endian, the structures below one after another) - its header, then
each HUD (the unit's first, its owner "", then the weapons' and vehicles',
their owners their tags' names) and its widgets, as Halo 2's nhdt lays them
out (h2_hud_make.c says how).
*/

#ifndef __H2_HUD_H
#define __H2_HUD_H

/* ---------- constants */

enum
{
	H2_HUD_FILE_SIGNATURE = 0x64683268,   /* 'h2hd' */
	H2_HUD_FILE_VERSION = 6,

	H2_HUD_WIDGET_BITMAP = 0,
	H2_HUD_WIDGET_TEXT,

	H2_HUD_SHADER_NORMAL = 0,
	H2_HUD_SHADER_DIM,
	H2_HUD_SHADER_RED,
	H2_HUD_SHADER_GREEN,
	H2_HUD_SHADER_METER,
	H2_HUD_SHADER_SHIELD,
	H2_HUD_SHADER_SCOPE,
	H2_HUD_SHADER_LIGHT,
	/* (made, not read: the foreground pass of a panel's image) */
	H2_HUD_SHADER_FOREGROUND,

	/* a text's input beyond hud_input1..4: the scoreboard's */
	H2_HUD_TEXT_PLAYER_SCORE = 5,
	H2_HUD_TEXT_OTHER_SCORE,
	H2_HUD_TEXT_VARIANT_NAME,
	H2_HUD_TEXT_TIME_LEFT,

	/* Halo 2's anchors */
	H2_HUD_ANCHOR_TOP_RIGHT = 0,
	H2_HUD_ANCHOR_TOP_LEFT,
	H2_HUD_ANCHOR_BOTTOM_LEFT,
	H2_HUD_ANCHOR_BOTTOM_RIGHT,
	H2_HUD_ANCHOR_CENTER,
};

/* ---------- structures */

struct h2_hud_file_header
{
	unsigned long signature;
	unsigned long version;
	long hud_count;
	/* (the HUD globals' motion sensor: its range, world units, and the
	slowest speed a unit moves at to show on it - a tick's; 0 none read) */
	float motion_sensor_range;
	float motion_sensor_minimum_speed;
};

struct h2_hud_file_hud
{
	char owner[64];
	short low_clip;
	short low_total;
	short widget_count;
	short unused;
};

struct h2_hud_file_widget
{
	char name[32];
	unsigned char type;
	unsigned char shader;
	unsigned char anchor;
	unsigned char flags;
	unsigned char inputs[4];
	/* Halo 2's (0x8..0x17): draw if unit, extra, weapon, game engine (2
	bytes each); don't draw if the same */
	unsigned char draw_flags[16];
	short cutoffs[3];           /* age, clip, total */
	short offset[2];
	float registration[2];
	long special;
	/* (a bitmap's) its image's tag's name and size, its canvas's */
	char bitmap[64];
	unsigned short width, height, canvas_width, canvas_height;
	/* (a text's) which input it shows (1..4; H2_HUD_TEXT_...), its
	justification */
	unsigned char text_input;
	unsigned char justification;
	/* (a bitmap's) unused[0]: its image halved that many times (drawn as
	many times twice as big) */
	unsigned char unused[2];
	/* (a bitmap's) its foreground image's tag's name (outline, icons: the
	panel's second pass; "" none) */
	char bitmap_fg[64];
	/* (the Elite's own image of a sequence with two - its panels' corners
	rounded -, the image after the first: its tag's name, foreground's, size,
	canvas and halvings; "" none) */
	char bitmap_alt[64], bitmap_alt_fg[64];
	unsigned short alt_width, alt_height, alt_canvas_width, alt_canvas_height;
	unsigned char alt_shift, alt_unused[3];
};

/* ---------- prototypes/H2_HUD.C */

/* (hud.c) the local player's Halo 2 HUD drawn if the level is a Halo 2
one with its HUD file: TRUE then (this engine's unit and weapon HUD are
not drawn) */
int h2_hud_draw(short local_player_index, long unit_index);

#endif
