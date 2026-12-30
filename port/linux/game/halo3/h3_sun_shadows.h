/*
H3_SUN_SHADOWS.H

The sun's shadow map on a Halo 3 level (bgfx's device only: the shadow map
of port/linux/game/halo2/h2_sun_shadows.c, cast from the level's own sun).
Halo 3 shades the light of the level and its objects where a biped's,
vehicle's or weapon's shadow falls, along the light that object's own probe
is lit from most, and a shadow is as dark as that light is strong. Here one
map from the level's sun, as its probes hold it, takes every object the sun
lights, each in the map as Halo 3 would cast it, and shades the level and
the objects (themselves too) where they fall in it. Objects the sun does not
light keep this engine's projected shadows, in their own direction.

display.lighting "enhanced" and "max" (not "xbox"); HALO_H3_SUN_SHADOWS=0
none, 1 on whatever display.lighting is. HALO_H3_SUN_SHADOWS_STRENGTH: the
share of the light a full shadow takes (0.8: measured, the original's
Chopper's shadow on Sandtrap's sunlit sand holds 0.16..0.2 of the sand's
light beside it). HALO_H3_SUN_SHADOWS_LOG=1: the sun found and each
object's share, now and then.

SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

#ifndef __H3_SUN_SHADOWS_H
#define __H3_SUN_SHADOWS_H

#include "cseries.h"
#include "math/real_math.h"

/* whether a Halo 3 level is in and its sun's shadow map is wanted */
boolean h3_sun_shadows_wanted(void);

/* the level's sun, toward it (unit): FALSE none found */
boolean h3_sun_shadows_sun(real_vector3d *toward);

/* how strongly an object casts and takes the sun's shadow, 0..1, from its probe: Halo 3's share of a shadow by the
dominant light's intensity, and none where that light is not the sun's; under 0 its probe is not known */
float h3_sun_shadows_object_share(long object_index, real_vector3d const *sun);

/* the share of the light a full shadow takes */
float h3_sun_shadows_strength(void);

#endif
