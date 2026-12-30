/*
H3_SUN_SHADOWS.C

The sun's shadow map on a Halo 3 level (h3_sun_shadows.h): when it is
wanted, the level's sun, and how strongly each object is in it.

An object's share is Halo 3's own: render_object_calculate_alphas
(summers-aaron/halo-3-xbox-360 f0728e3, render_objects_static_lighting.cpp)
fades a lightmap shadow by its object's probe - the dominant light's
intensity held to 2..8, less 2, over 6 - so an object in shade casts none.
Halo 3 casts along each object's own dominant light; one map from the sun
takes an object only where that light is within 60 degrees of the sun's
across the ground (or either is nearly straight down).

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* ---------- headers */

#include "h3_sun_shadows.h"
#include "render/render.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---------- prototypes */

boolean h3_level_direct_loaded(void);
const char *config_string(const char *name);
void platform_log(const char *format, ...);
int h3_object_light_level_sun(float toward[3]);
int h3_object_light_dominant_of(long object_index, float direction[3], float *intensity);

/* (render_epoch.c: changes with every map and game state replaced) */
extern unsigned long halo_map_generation;
extern volatile unsigned long halo_settings_generation;

/* ---------- globals */

static struct
{
	unsigned long generation;
	boolean sun_found;
	real_vector3d sun;
	unsigned long settings_seen;
	int wanted;
	int log;
	float strength;
} h3_sun_shadows_globals = { 0, FALSE, { 0 }, 0, -1, -1, -1.0f };

/* ---------- public code */

boolean h3_sun_shadows_wanted(void)
{
	if (!h3_level_direct_loaded())
		return FALSE;
	if (h3_sun_shadows_globals.wanted < 0 || h3_sun_shadows_globals.settings_seen != halo_settings_generation)
	{
		char const *value = getenv("HALO_H3_SUN_SHADOWS");
		char const *lighting;

		h3_sun_shadows_globals.settings_seen = halo_settings_generation;
		if (value && *value)
			h3_sun_shadows_globals.wanted = atoi(value) != 0;
		else
			h3_sun_shadows_globals.wanted = (lighting = config_string("display.lighting")) == NULL || strcmp(lighting, "xbox") != 0;
	}
	return h3_sun_shadows_globals.wanted != 0;
}

boolean h3_sun_shadows_sun(real_vector3d *toward)
{
	if (h3_sun_shadows_globals.generation != halo_map_generation)
	{
		float v[3];

		h3_sun_shadows_globals.generation = halo_map_generation;
		h3_sun_shadows_globals.sun_found = h3_object_light_level_sun(v) != 0;
		if (h3_sun_shadows_globals.sun_found)
		{
			h3_sun_shadows_globals.sun.i = v[0];
			h3_sun_shadows_globals.sun.j = v[1];
			h3_sun_shadows_globals.sun.k = v[2];
		}
		if (h3_sun_shadows_globals.log < 0)
		{
			char const *value = getenv("HALO_H3_SUN_SHADOWS_LOG");

			h3_sun_shadows_globals.log = value && *value && atoi(value) != 0;
		}
		if (h3_sun_shadows_globals.log)
		{
			platform_log("h3 sun shadows: the level's sun %s %.3f %.3f %.3f", h3_sun_shadows_globals.sun_found ? "found:" : "not found",
				h3_sun_shadows_globals.sun.i, h3_sun_shadows_globals.sun.j, h3_sun_shadows_globals.sun.k);
		}
	}
	if (!h3_sun_shadows_globals.sun_found)
		return FALSE;
	*toward = h3_sun_shadows_globals.sun;
	return TRUE;
}

float h3_sun_shadows_object_share(long object_index, real_vector3d const *sun)
{
	float direction[3], intensity, share, light_length, sun_length;

	if (!h3_object_light_dominant_of(object_index, direction, &intensity))
		return -1.0f;
	/* (Halo 3's fade by the dominant light: none at 2 and under, whole at 8) */
	share = intensity < 2.0f ? 0.0f : intensity > 8.0f ? 1.0f : (intensity - 2.0f) / 6.0f;
	light_length = sqrtf(direction[0] * direction[0] + direction[1] * direction[1]);
	sun_length = sqrtf(sun->i * sun->i + sun->j * sun->j);
	if (share > 0.0f && direction[2] < 0.0f)
		share = 0.0f;
	if (share > 0.0f && light_length >= 0.1f && sun_length >= 0.1f &&
		direction[0] * sun->i + direction[1] * sun->j < 0.5f * light_length * sun_length)
	{
		share = 0.0f;
	}
	if (h3_sun_shadows_globals.log > 0)
	{
		static int count;

		if (count++ % 600 == 0)
			platform_log("h3 sun shadows: an object's dominant light %.3f %.3f %.3f, intensity %.2f: share %.2f",
				direction[0], direction[1], direction[2], intensity, share);
	}
	return share;
}

float h3_sun_shadows_strength(void)
{
	if (h3_sun_shadows_globals.strength < 0.0f)
	{
		char const *value = getenv("HALO_H3_SUN_SHADOWS_STRENGTH");
		float strength = value && *value ? (float)atof(value) : 0.8f;

		h3_sun_shadows_globals.strength = strength < 0.0f ? 0.0f : strength > 1.0f ? 1.0f : strength;
	}
	return h3_sun_shadows_globals.strength;
}
