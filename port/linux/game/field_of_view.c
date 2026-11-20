/*
FIELD_OF_VIEW.C

The player's field of view (display.field_of_view, HALO_FIELD_OF_VIEW; the
Vita's settings panel: Video > Screen > Field of view), port only, local
only: nothing here is sent over the network or changes the game's state.

The number is the game's own field of view, in Halo's degrees: the Xbox's 70
(a unit's camera field of view, the biped's) is the stock view, and a larger
one widens it as Halo PC's does. The game turns its field of view into the
view's vertical half-angle as main.c set_window_camera_values does:

    tan(vertical / 2) = 0.75 * 0.85 * tan(field_of_view / 2)

so at 4:3 the view's horizontal tangent is 0.85 * tan(field_of_view / 2) and
the setting scales that tangent by tan(setting / 2) / tan(70 / 2). At 16:9
the picture is wider by the side strips the port adds (Hor+: 848 columns of
the same 480 lines), as at 70, so 16:9 at 70 is exactly the view as before.

Only the windows of a local player in first or third person are widened
(not cinematics, the scripted camera, the editor's or the menus'). A split
screen's views are each their player's own (each its own zoom).

Zoom: a weapon's zoomed field of view is the unit's divided by the zoom's
magnification (weapons.c weapon_get_field_of_view). Zoomed views stay the
stock ones, whatever the setting: the widening fades out as the view closes
in on the weapon's first zoom level (during the zoom's 0.18 s transition) and
is none at or past it, so a scope shows exactly what it showed.

The first-person weapon is drawn with its own depth range already
(rasterizer_set_frustum_z with the first-person clip distances); while it is,
the projection's x and y scales are put back to the stock field of view
(field_of_view_first_person_scale), so the gun keeps its size and shape at
any field of view; its particles go through the same depth range, and its
lights' lens flares, projected on the processor, are put at its projection
too (rasterizer_first_person_projection, rasterizer_lights.c).

The HUD's nav points and waypoints are placed through the drawn frustum
(render_camera_world_to_screen) and the crosshair is the view's centre, so
both follow; aim assist works in angles from the unit's aim, not the screen.
*/

#include "cseries.h"
#include "real_math.h"
#include "camera/director.h"
#include "game/player_control.h"
#include "items/weapons.h"
#include "units/units.h"
#include "units/unit_definitions.h"

#include <math.h>
#include <stdlib.h>

/* port/linux/src/port_config.c */
long config_integer(const char *name);
extern volatile unsigned long halo_settings_generation;

enum
{
	FIELD_OF_VIEW_LOCAL_PLAYERS = 4,
	FIELD_OF_VIEW_STOCK = 70,
	FIELD_OF_VIEW_MINIMUM = 50,
	FIELD_OF_VIEW_MAXIMUM = 120,
};

/* the last widening each local player's window was drawn with (the
first-person weapon's projection undoes it) */
static real field_of_view_scales[FIELD_OF_VIEW_LOCAL_PLAYERS] = { 1.0f, 1.0f, 1.0f, 1.0f };

/* the setting, in Halo's degrees (70: the stock view) */
long field_of_view_setting(
	void)
{
	static long degrees = -1;
	static unsigned long settings_seen;

	/* (the environment first, as first_person_legs_enabled: the Vita's
	settings panel sets the variable, live) */
	if (degrees < 0 || settings_seen != halo_settings_generation)
	{
		char const *setting = getenv("HALO_FIELD_OF_VIEW");
		long value;

		settings_seen = halo_settings_generation;
		value = setting && *setting ? strtol(setting, NULL, 10) : config_integer("display.field_of_view");
		degrees = value >= FIELD_OF_VIEW_MINIMUM && value <= FIELD_OF_VIEW_MAXIMUM ? value : FIELD_OF_VIEW_STOCK;
	}
	return degrees;
}

/* how much the setting widens the view's tangent (1: the stock view) */
static real field_of_view_setting_scale(
	void)
{
	long degrees = field_of_view_setting();

	if (degrees == FIELD_OF_VIEW_STOCK)
		return 1.0f;
	return (real)(tan(degrees * 0.5 * M_PI / 180.0) / tan(FIELD_OF_VIEW_STOCK * 0.5 * M_PI / 180.0));
}

/* the local player's unzoomed field of view and its weapon's first zoom
level's (0: the weapon does not zoom, or there is no unit) */
static real field_of_view_unzoomed(
	short local_player_index,
	real *first_zoom)
{
	long unit_index = player_control_get_unit_index(local_player_index);
	real unzoomed = DEGREES_TO_RADIANS((real)FIELD_OF_VIEW_STOCK);

	*first_zoom = 0.0f;
	if (unit_index != NONE)
	{
		struct unit_datum *unit = unit_get(unit_index);
		struct unit_definition *definition = unit_definition_get(unit->definition_index);
		long weapon_index = unit_inventory_get_weapon(unit_index, unit->unit.current_weapon_index);

		unzoomed = definition->unit.camera_field_of_view;
		if (weapon_index != NONE)
		{
			real zoomed = weapon_get_field_of_view(weapon_index, unzoomed, 0);

			if (zoomed < unzoomed)
				*first_zoom = zoomed;
		}
	}
	return unzoomed;
}

/* the window's view tangent's widening for this local player's camera
(observer_field_of_view: the observer's, the game's own), remembered for its
first-person weapon; 1 for a window that is not a player's first or third
person view */
real field_of_view_world_scale(
	short local_player_index,
	real observer_field_of_view)
{
	real scale = 1.0f;

	if (local_player_index >= 0 && local_player_index < FIELD_OF_VIEW_LOCAL_PLAYERS)
	{
		director_perspective perspective = director_get_perspective(local_player_index);

		scale = field_of_view_setting_scale();
		if (scale != 1.0f &&
			perspective != _director_perspective_first_person &&
			perspective != _director_perspective_third_person)
			scale = 1.0f;
		if (scale != 1.0f)
		{
			real first_zoom;
			real unzoomed = field_of_view_unzoomed(local_player_index, &first_zoom);

			/* (zoomed: the stock view; on the way, between) */
			if (first_zoom > 0.0f && unzoomed > first_zoom)
			{
				real t = (observer_field_of_view - first_zoom) / (unzoomed - first_zoom);

				t = PIN(t, 0.0f, 1.0f);
				scale = 1.0f + (scale - 1.0f) * t;
			}
		}
		field_of_view_scales[local_player_index] = scale;
	}
	return scale;
}

/* boolean h2_scripts_level(void): port/linux/game/h2_scripts.c */
boolean h2_scripts_level(void);
boolean cinematic_in_progress(void);

/* Halo 2's view shape, as the Xbox's (owner, Nov 16: the original Xbox
behaviour). The Xbox build (decomp unknown_02b400.cpp 0x2f800/0x2fb70) takes
the field of view across a 640x480 frame's width (vertical = 2 atan(0.75
tan(fov / 2))); in widescreen gameplay it keeps that vertical angle and
widens the frame to 16:9 (Hor+: 70 becomes 86 degrees across 16:9, this
engine's own rule, so 1 here), and while a cinematic runs (0x13bff0
cinematic_start's flag, g_510c50 +5) it scales the tangent by 0.75, so the
cinematic's field of view spans the whole 16:9 width (Vert-). Here: during
a cinematic (cinematic_in_progress) the view's tangent is scaled by 4:3 over
the screen's shape (0.75 at 16:9, 0.833 at 16:10, 0.757 on the Vita's
960x544; 1 at 4:3, as the Xbox's 4:3 output), every view then (the
cinematic's animated camera, scripted camera points). A Halo CE level: 1.
HALO_H2_FOV_FULLWIDTH=1: gameplay too spans the whole width (halo2_tag_test's
debug camera: 70.75 degrees across 1920x1080 at 70; measured with
~/halo-test-out/h2acc-logic-runs/fov). HALO_H2_FOV_HOR_PLUS=1: before 43c04ec90
(no scale; the animated cinematic camera alone at 640/848, h2_cinematics.c).
Screen: the whole screen's shape (split screen windows keep theirs relative
to it). The first-person weapon is drawn with the view's own projection */
static int field_of_view_level_mode(
	void)
{
	static int mode = -1;

	if (mode < 0)
	{
		char const *full = getenv("HALO_H2_FOV_FULLWIDTH");
		char const *old = getenv("HALO_H2_FOV_HOR_PLUS");

		mode = old && atoi(old) ? 0 : full && atoi(full) ? 2 : 1;
	}
	return mode;
}

/* Halo 3's view shape (desktop): the field of view spans the screen's whole
width, in gameplay too - Halo 3 is a 16:9 game, its first person and flying
cameras' 70 degrees measured 70.67 across 1280x720 in halo3_tag_test (two
frames turned 10 degrees, yaw and pitch fits agree; the same 1.3 percent
over 70 Halo 2's tag test showed), where this engine's Hor+ rule gave 86.
HALO_H3_FOV_HOR_PLUS=1: the old view. HALO_H3_FOV_SCALE=x: the tangent
scaled by x more (1.0126: the tag test's own excess, for matched frames) */
boolean h3_level_direct_loaded(void);
boolean h3_level_direct_odst(void);
#define H3_FIRST_PERSON_SCALE 1.12f
/* (Halo 3: ODST: its own game - the ODST kit's atlas_tag_test - draws a
wider view than Halo 3's: 88.8 degrees across 1280x720 where Halo 3's shows
70.7. Measured by fitting the zoom that lines this engine's frame up with the
tag test's at the same camera (the pose read back from the tag test's
debug_camera_save): six views of two levels agree on 0.857 +- 0.002 of an
80 degree frame, a half tangent of 0.979. Its saved camera's own field of
view number, 1.396263 radians (80 degrees), is not the width's.
HALO_ODST_FOV_70=1: Halo 3's 70 degrees) */
#define ODST_FOV_TANGENT_SCALE 1.3983f

static real field_of_view_h3_scale(
	short screen_width,
	short screen_height)
{
#if !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
	static int mode = -1;
	static real more = 1.0f;
	static boolean odst_wide = TRUE;

	if (mode < 0)
	{
		char const *old = getenv("HALO_H3_FOV_HOR_PLUS");
		char const *scale = getenv("HALO_H3_FOV_SCALE");
		char const *odst_70 = getenv("HALO_ODST_FOV_70");

		mode = old && atoi(old) ? 0 : 1;
		if (scale && atof(scale) > 0.1 && atof(scale) < 10.0)
			more = (real)atof(scale);
		odst_wide = !(odst_70 && atoi(odst_70));
	}
	if (mode && screen_width > 0 && screen_height > 0 && h3_level_direct_loaded())
	{
		return more * (odst_wide && h3_level_direct_odst() ? ODST_FOV_TANGENT_SCALE : 1.0f) * (4.0f / 3.0f) *
			(real)screen_height / (real)screen_width;
	}
#else
	(void)screen_width;
	(void)screen_height;
#endif
	return 0.0f;
}

real field_of_view_level_aspect_scale(
	short screen_width,
	short screen_height)
{
	int mode = field_of_view_level_mode();
	real h3 = field_of_view_h3_scale(screen_width, screen_height);

	if (h3 > 0.0f)
		return h3;
	if (mode == 0 || screen_width <= 0 || screen_height <= 0 || !h2_scripts_level())
		return 1.0f;
	if (mode == 1 && !cinematic_in_progress())
		return 1.0f;
	return (4.0f / 3.0f) * (real)screen_height / (real)screen_width;
}

/* whether the view shape above is on (cinematics: h2_cinematics.c, which
widened its animated camera by 640/848 alone before) */
boolean field_of_view_level_aspect_enabled(
	void)
{
	return field_of_view_level_mode() != 0;
}

/* the widening the local player's window is drawn with (1: none) */
real field_of_view_first_person_scale(
	short local_player_index)
{
	real scale = 1.0f;

	if (local_player_index >= 0 && local_player_index < FIELD_OF_VIEW_LOCAL_PLAYERS)
		scale = field_of_view_scales[local_player_index];
#if !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
	/* Halo 3's first-person weapon (desktop): drawn larger than the world's
	view shows it - the assault rifle at rest in halo3_tag_test measures
	H3_FIRST_PERSON_SCALE times this engine's at the same 70-degree view
	(its housing and stock, by hand on 1280x720 frames).
	HALO_H3_FP_SCALE=x: another (1: the view's own, as before) */
	{
		static real h3 = 0.0f;

		if (h3 == 0.0f)
		{
			char const *text = getenv("HALO_H3_FP_SCALE");

			h3 = text && atof(text) > 0.1 && atof(text) < 10.0 ? (real)atof(text) : H3_FIRST_PERSON_SCALE;
		}
		if (h3 != 1.0f && h3_level_direct_loaded() && field_of_view_h3_scale(16, 9) > 0.0f)
			scale *= h3;
	}
#endif
	return scale;
}

/* Halo 3's lowered reticle (desktop). Halo 3's first-person view looks above
the aim: in halo3_tag_test the reticle sits 78.75 pixels under the middle of a
1280x720 frame (7/32 of the half height; 4.99 degrees at its 70.67-degree
view), the world's camera is an ordinary centred one (the flying camera put at
the first-person eye shows the same frame), and the weapon, held along the aim,
sits as much lower again (its display 90 pixels lower than this engine drew
it: the angle times the first-person weapon's own scale). Here: an on-foot,
unzoomed first-person view of a Halo 3 level is turned up over the aim by the
angle that puts the aim 7/32 of the half height under the middle
(field_of_view_h3_reticle_apply, main.c's set_window_camera_values); the
first-person weapon is built on the aim's frame, not the view's
(field_of_view_h3_reticle_aim, first_person_weapons.c); the crosshair is drawn
that much lower (field_of_view_h3_reticle_pixels, hud_weapon.c). The fraction
is measured at 720p and the tag test's one field of view: whether Halo 3 keeps
the fraction or the angle at another is not known. Zoomed, Halo 3's reticle is
the screen's middle. HALO_H3_LOWERED_RETICLE=0: the old view; =x: another
fraction */
static real h3_reticle_angles[FIELD_OF_VIEW_LOCAL_PLAYERS];

static real field_of_view_h3_reticle_fraction(
	void)
{
#if !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
	static real fraction = -1.0f;

	if (fraction < 0.0f)
	{
		char const *text = getenv("HALO_H3_LOWERED_RETICLE");

		fraction = text && atof(text) >= 0.0 && atof(text) < 0.9 ? (real)atof(text) : 7.0f / 32.0f;
	}
	/* (Halo 3: ODST: its reticle sits 69.5 pixels under the middle of a
	1280 x 720 frame in the ODST kit's own game - 0.193 of the half height,
	Halo 3's 0.21875 through ODST's 0.87 HUD frame. HALO_ODST_RETICLE=0: Halo 3's) */
	if (h3_level_direct_loaded() && h3_level_direct_odst() && !getenv("HALO_H3_LOWERED_RETICLE"))
	{
		static int odst_own = -1;

		if (odst_own < 0)
			odst_own = !(getenv("HALO_ODST_RETICLE") && !atoi(getenv("HALO_ODST_RETICLE")));
		if (odst_own)
			return 0.193f;
	}
	return h3_level_direct_loaded() ? fraction : 0.0f;
#else
	return 0.0f;
#endif
}

/* a window's view turned up over the aim (forward and up changed), if it is
one the reticle is lowered in; the angle kept for its weapon and crosshair */
void field_of_view_h3_reticle_apply(
	short local_player_index,
	real vertical_field_of_view,
	real_vector3d *forward,
	real_vector3d *up)
{
	real fraction;
	long unit_index;
	real angle, c, s;
	real_vector3d f, u;

	if (local_player_index < 0 || local_player_index >= FIELD_OF_VIEW_LOCAL_PLAYERS)
		return;
	h3_reticle_angles[local_player_index] = 0.0f;
	fraction = field_of_view_h3_reticle_fraction();
	if (fraction <= 0.0f || director_get_perspective(local_player_index) != _director_perspective_first_person ||
		player_control_get_zoom_level(local_player_index) != NONE)
	{
		return;
	}
	unit_index = player_control_get_unit_index(local_player_index);
	if (unit_index == NONE || unit_get(unit_index)->object.parent_object_index != NONE)
		return;
	angle = (real)atan(fraction * tan(vertical_field_of_view * 0.5f));
	c = (real)cos(angle);
	s = (real)sin(angle);
	f = *forward;
	u = *up;
	forward->i = f.i * c + u.i * s, forward->j = f.j * c + u.j * s, forward->k = f.k * c + u.k * s;
	up->i = u.i * c - f.i * s, up->j = u.j * c - f.j * s, up->k = u.k * c - f.k * s;
	h3_reticle_angles[local_player_index] = angle;
}

/* the aim's frame of a window's view turned up over it: forward and up turned
back down (FALSE: the view is the aim's) */
boolean field_of_view_h3_reticle_aim(
	short local_player_index,
	real_vector3d *forward,
	real_vector3d *up)
{
	real angle, c, s;
	real_vector3d f, u;

	if (local_player_index < 0 || local_player_index >= FIELD_OF_VIEW_LOCAL_PLAYERS || h3_reticle_angles[local_player_index] == 0.0f)
		return FALSE;
	angle = h3_reticle_angles[local_player_index];
	c = (real)cos(angle);
	s = (real)sin(angle);
	f = *forward;
	u = *up;
	forward->i = f.i * c - u.i * s, forward->j = f.j * c - u.j * s, forward->k = f.k * c - u.k * s;
	up->i = u.i * c + f.i * s, up->j = u.j * c + f.j * s, up->k = u.k * c + f.k * s;
	return TRUE;
}

/* how far under a window's middle its crosshair is drawn, in pixels of a
window half_height tall each side (0: at the middle) */
short field_of_view_h3_reticle_pixels(
	short local_player_index,
	short half_height)
{
	if (local_player_index < 0 || local_player_index >= FIELD_OF_VIEW_LOCAL_PLAYERS || h3_reticle_angles[local_player_index] == 0.0f)
		return 0;
	return (short)(field_of_view_h3_reticle_fraction() * (real)half_height + 0.5f);
}
