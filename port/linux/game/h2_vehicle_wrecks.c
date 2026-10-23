/*
H2_VEHICLE_WRECKS.C

port: Halo 2's damaged and destroyed vehicles on a Halo 2 level (the owner's
MCC frames: a hurt Warthog smokes; a dead one stays a wreck, burning -
yellow-orange flames over the engine, dark smoke over them - and the game
brings a new one back where it stood). This engine's vehicles play one
damaged effect and one destroyed effect (their collision model's,
h2_vehicles.c sets them), and the Xbox game never brings a vehicle back
(game_variant_options' vehicle_respawn_time: 0, never). Here, from the
units' update:
- a vehicle below half health smokes, a grey "smoke h generic animated"
  particle from its engine every H2_WRECK_SMOKE_PERIOD ticks (the damaged
  effect, once, was all);
- a dead one, a wreck, burns: two of the kit's "burning flame" particles over
  its engine every H2_WRECK_FIRE_PERIOD ticks and one dark "smoke h generic
  animated" particle every H2_WRECK_SOOT_PERIOD, for H2_WRECK_BURN_TICKS,
  then smoulders (the smoke alone) until
- H2_WRECK_RESPAWN_TICKS after it died, when (game_engine_update_purge, the
  host's, as the items it removes) the wreck goes and a new vehicle of its
  kind is placed where the first stood as the game began.
Particles only, the kit's (no tags of its own, nothing new drawn): a wreck's
are about 25 flames and 12 smoke puffs alive at once (each lives ~1-1.5 s), at
most H2_WRECKS_BURNING wrecks burn at once. HALO_H2_NO_WRECKS: none of it.
With Halo 2's effects made (h2_effects.c: the level has
h2\effects\objects\vehicles\warthog\looping_engine_smoke and ..._universal_smoke)
those instead of the kit's particles: Halo 2's own burning engine (fire,
fiery smoke, dark smoke) and hurt smoke, an effect every
H2_WRECK_EFFECT_PERIOD ticks (each emits for its event's 2 s) at the engine.
*/

#include "cseries.h"
#include "effects/effects.h"
#include "effects/particles.h"
#include "game/game.h"
#include "networking/network_game_globals.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

enum
{
	H2_WRECKS_MAXIMUM = 64,          /* the vehicles a level's wrecks and spawns are kept for */
	H2_WRECK_DEBRIS = 8,             /* bits of metal a vehicle throws off as it blows up */
	H2_WRECKS_BURNING = 6,           /* wrecks burning at once, at most (the rest smoulder) */
	H2_WRECK_SMOKE_PERIOD = 6,       /* ticks between a hurt vehicle's smoke puffs */
	H2_WRECK_FIRE_PERIOD = 3,        /* ticks between a wreck's flames */
	H2_WRECK_SOOT_PERIOD = 5,        /* ticks between a wreck's smoke puffs */
	H2_WRECK_BURN_TICKS = 20 * 30,   /* a wreck's flames: 20 seconds */
	H2_WRECK_RESPAWN_TICKS = 30 * 30, /* a new vehicle: 30 seconds after one died */
	H2_WRECK_EFFECT_PERIOD = 60       /* (Halo 2's effects) ticks between a wreck's burning effects: their event's length */
};

/* ---------- globals */

struct h2_wreck
{
	long vehicle;
	long died;                      /* game time; NONE: alive (hurt) */
	long next_smoke, next_fire, next_soot;
};

struct h2_wreck_spawn
{
	long vehicle;
	real_point3d position;
	real_vector3d forward, up;
};

static struct
{
	long scenario;                  /* (the level the particles were found in) */
	boolean halo2;
	long smoke, fire, soot, debris;
	long h2_burn, h2_smoke;         /* (Halo 2's effects, h2_effects.c; NONE: the kit's particles) */
	unsigned long seed;
	struct h2_wreck wrecks[H2_WRECKS_MAXIMUM];
	struct h2_wreck_spawn spawns[H2_WRECKS_MAXIMUM];
} h2_wrecks = { NONE };

/* ---------- private code */

static long h2_wrecks_tag(unsigned long group, char const *const *names)
{
	long i;

	for (i = 0; names[i]; i++)
	{
		long tag = tag_loaded(group, names[i]);

		if (tag != NONE)
			return tag;
	}
	return NONE;
}

static void h2_wrecks_level(void)
{
	static char const *const smoke[] = { "weapons\\frag grenade\\effects\\smoke", NULL };
	static char const *const fire[] = { "effects\\particles\\flash\\burning flame", NULL };
	static char const *const soot[] = { "effects\\particles\\air\\smoke h generic animated", "effects\\particles\\air\\smoke h generic animated2",
		"weapons\\frag grenade\\effects\\drifting smoke", NULL };
	static char const *const debris[] = { "effects\\particles\\solid\\metal chips", NULL };
	char const *name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : "";
	long i;

	if (h2_wrecks.scenario == global_scenario_index)
		return;
	h2_wrecks.scenario = global_scenario_index;
	h2_wrecks.halo2 = name && !strncmp(name, "h2\\", 3) && !getenv("HALO_H2_NO_WRECKS");
	h2_wrecks.smoke = h2_wrecks_tag('effe', smoke);
	h2_wrecks.fire = h2_wrecks_tag('part', fire);
	h2_wrecks.soot = h2_wrecks_tag('part', soot);
	h2_wrecks.debris = h2_wrecks_tag('part', debris);
	h2_wrecks.h2_burn = tag_loaded('effe', "h2\\effects\\objects\\vehicles\\warthog\\looping_engine_smoke");
	h2_wrecks.h2_smoke = tag_loaded('effe', "h2\\effects\\objects\\vehicles\\warthog\\looping_universal_smoke");
	for (i = 0; i < H2_WRECKS_MAXIMUM; i++)
		h2_wrecks.wrecks[i].vehicle = h2_wrecks.spawns[i].vehicle = NONE;
	if (h2_wrecks.halo2)
		platform_log("h2 wrecks: smoke %s, fire %s, soot %s", h2_wrecks.smoke != NONE ? tag_get_name(h2_wrecks.smoke) : "(none)",
			h2_wrecks.fire != NONE ? tag_get_name(h2_wrecks.fire) : "(none)", h2_wrecks.soot != NONE ? tag_get_name(h2_wrecks.soot) : "(none)");
}

/* the vehicle's slot of a table (vehicle the first field of its elements),
a free one given it when create; NONE */
static long h2_wrecks_slot(void *table, long element_size, long vehicle, boolean create)
{
	long i, free_slot = NONE;

	for (i = 0; i < H2_WRECKS_MAXIMUM; i++)
	{
		long *entry = (long *)((char *)table + element_size * i);

		if (*entry == vehicle)
			return i;
		if (free_slot == NONE && (*entry == NONE || !object_try_and_get(*entry)))
			free_slot = i;
	}
	if (create && free_slot != NONE)
		*(long *)((char *)table + element_size * free_slot) = vehicle;
	return create ? free_slot : NONE;
}

/* the hurt vehicle's smoke effect, at its middle, a little over it */
static void h2_wrecks_smoke(long object_index)
{
	struct object_datum *object = object_get(object_index);
	char const *names[1] = { "" };
	real_point3d point = object->object.bounding_sphere_center;
	real_vector3d up = { 0.0f, 0.0f, 1.0f };

	point.z += 0.3f;
	effect_new_unattached_from_markers(h2_wrecks.smoke, object_index, NULL, 1, names, &point, &up, 1.0f, 1.0f, NULL, NULL, FALSE);
}

/* (Halo 2's effects) one at the vehicle's engine (Halo 2's marker
"replace": the hood, facing the vehicle's way) */
static void h2_wrecks_effect(long definition, long object_index)
{
	struct object_datum *object = object_get(object_index);
	char const *names[1] = { "replace" };
	real_point3d point = object->object.position;
	real_vector3d forward = object->object.forward;

	point.x += 0.55f*forward.i + 0.35f*object->object.up.i;
	point.y += 0.55f*forward.j + 0.35f*object->object.up.j;
	point.z += 0.55f*forward.k + 0.35f*object->object.up.k;
	effect_new_unattached_from_markers(definition, object_index, NULL, 1, names, &point, &forward, 1.0f, 1.0f, NULL, NULL, FALSE);
}

/* 0..1, the wrecks' own (their particles are only drawn: nothing the game
state or the network sees) */
static real h2_wrecks_random(void)
{
	h2_wrecks.seed = h2_wrecks.seed * 1664525UL + 1013904223UL;
	return (real)((h2_wrecks.seed >> 8) & 0xFFFF) / 65535.0f;
}

/* a particle over the wreck's engine (forward_offset ahead of its origin, a
little over it), rising */
static void h2_wrecks_particle(long definition, struct object_datum *object, real forward_offset, real height, real radius, real rise,
	real_argb_color const *color)
{
	struct new_particle_data data;
	real along = forward_offset + 0.5f*(h2_wrecks_random() - 0.5f), across = 0.5f*(h2_wrecks_random() - 0.5f);
	real_vector3d const *forward = &object->object.forward, *up = &object->object.up;
	real_vector3d left;

	cross_product3d(up, forward, &left);
	csmemset(&data, 0, sizeof(data));
	data.definition_index = definition;
	data.object_index = NONE;
	data.node_index = NONE;
	data.local_player_index = NONE;
	data.position = object->object.position;
	data.position.x += forward->i*along + left.i*across + up->i*height;
	data.position.y += forward->j*along + left.j*across + up->j*height;
	data.position.z += forward->k*along + left.k*across + up->k*height;
	data.direction.k = 1.0f;
	data.velocity.i = 0.2f*(h2_wrecks_random() - 0.5f);
	data.velocity.j = 0.2f*(h2_wrecks_random() - 0.5f);
	data.velocity.k = rise*(0.7f + 0.6f*h2_wrecks_random());
	data.rotation = 6.2831853f*h2_wrecks_random();
	data.angular_velocity = h2_wrecks_random() - 0.5f;
	data.radius = radius*(0.75f + 0.5f*h2_wrecks_random());
	data.color = *color;
	particle_new(&data);
}

/* a bit of metal thrown up and out of the wreck */
static void h2_wrecks_debris(struct object_datum *object, real_argb_color const *color)
{
	struct new_particle_data data;
	real angle = 6.2831853f*h2_wrecks_random(), speed = 3.0f + 4.0f*h2_wrecks_random();

	csmemset(&data, 0, sizeof(data));
	data.definition_index = h2_wrecks.debris;
	data.object_index = NONE;
	data.node_index = NONE;
	data.local_player_index = NONE;
	data.position = object->object.bounding_sphere_center;
	data.direction.k = 1.0f;
	data.velocity.i = speed*0.6f*(real)cos(angle);
	data.velocity.j = speed*0.6f*(real)sin(angle);
	data.velocity.k = speed*(0.6f + 0.4f*h2_wrecks_random());
	data.rotation = 6.2831853f*h2_wrecks_random();
	data.angular_velocity = 4.0f*(h2_wrecks_random() - 0.5f);
	data.radius = 0.12f + 0.12f*h2_wrecks_random();
	data.color = *color;
	particle_new(&data);
}

/* ---------- public code */

/* (units.c, each unit's update) where a vehicle first stood; a hurt one's
smoke, a dead one's flames and smoke */
void h2_vehicle_wreck_update(long unit_index)
{
	struct object_datum *object = object_try_and_get(unit_index);
	long now = game_time_get(), slot, i, burning = 0;
	struct h2_wreck *wreck;
	real body;

	if (!object || object->object.type != _object_type_vehicle)
		return;
	h2_wrecks_level();
	if (!h2_wrecks.halo2)
		return;
	if (h2_wrecks_slot(h2_wrecks.spawns, sizeof(struct h2_wreck_spawn), unit_index, FALSE) == NONE &&
		(slot = h2_wrecks_slot(h2_wrecks.spawns, sizeof(struct h2_wreck_spawn), unit_index, TRUE)) != NONE)
	{
		h2_wrecks.spawns[slot].position = object->object.position;
		h2_wrecks.spawns[slot].forward = object->object.forward;
		h2_wrecks.spawns[slot].up = object->object.up;
	}
	body = object->object.body_vitality;
	if (body >= 0.5f)
		return;
	if ((slot = h2_wrecks_slot(h2_wrecks.wrecks, sizeof(struct h2_wreck), unit_index, FALSE)) == NONE)
	{
		if ((slot = h2_wrecks_slot(h2_wrecks.wrecks, sizeof(struct h2_wreck), unit_index, TRUE)) == NONE)
			return;
		h2_wrecks.wrecks[slot].died = NONE;
		h2_wrecks.wrecks[slot].next_smoke = h2_wrecks.wrecks[slot].next_fire = h2_wrecks.wrecks[slot].next_soot = now;
	}
	wreck = &h2_wrecks.wrecks[slot];
	/* (hurt: its smoke again and again) */
	if (body > 0.0f)
	{
		if (now >= wreck->next_smoke)
		{
			static real_argb_color const grey = { 0.8f, 0.3f, 0.29f, 0.28f };

			/* (Halo 2's hurt smoke, its effect a while; else grey smoke
			from the engine, the kit's smoke particle; else the frag grenade's
			smoke effect) */
			if (h2_wrecks.h2_smoke != NONE)
			{
				h2_wrecks_effect(h2_wrecks.h2_smoke, unit_index);
				wreck->next_smoke = now + H2_WRECK_EFFECT_PERIOD;
				return;
			}
			if (h2_wrecks.soot != NONE)
				h2_wrecks_particle(h2_wrecks.soot, object, 0.5f, 0.6f, 0.9f, 1.0f, &grey);
			else if (h2_wrecks.smoke != NONE)
				h2_wrecks_smoke(unit_index);
			wreck->next_smoke = now + H2_WRECK_SMOKE_PERIOD;
		}
		return;
	}
	/* (dead - a wreck -: flames over its engine, a few small flame
	particles every few ticks, while it burns and the wrecks burning are
	few, and dark smoke rising from them) */
	if (wreck->died == NONE)
	{
		wreck->died = now;
		/* (as it blows up, a few bits of metal thrown off it: Halo 2's
		explosion has its own) */
		if (h2_wrecks.debris != NONE && h2_wrecks.h2_burn == NONE)
		{
			static real_argb_color const metal = { 1.0f, 0.35f, 0.37f, 0.3f };

			for (i = 0; i < H2_WRECK_DEBRIS; i++)
				h2_wrecks_debris(object, &metal);
		}
	}
	for (i = 0; i < H2_WRECKS_MAXIMUM; i++)
	{
		if (i != slot && h2_wrecks.wrecks[i].vehicle != NONE && h2_wrecks.wrecks[i].died != NONE &&
			now - h2_wrecks.wrecks[i].died < H2_WRECK_BURN_TICKS && h2_wrecks.wrecks[i].died <= wreck->died)
			burning++;
	}
	/* (Halo 2's burning engine, its effect again and again; then its smoke) */
	if (h2_wrecks.h2_burn != NONE)
	{
		if (now >= wreck->next_fire)
		{
			boolean flames = now - wreck->died < H2_WRECK_BURN_TICKS && burning < H2_WRECKS_BURNING;

			if (flames || h2_wrecks.h2_smoke != NONE)
				h2_wrecks_effect(flames ? h2_wrecks.h2_burn : h2_wrecks.h2_smoke, unit_index);
			wreck->next_fire = now + (flames ? H2_WRECK_EFFECT_PERIOD : 2 * H2_WRECK_EFFECT_PERIOD);
		}
		return;
	}
	if (h2_wrecks.fire != NONE && now >= wreck->next_fire && now - wreck->died < H2_WRECK_BURN_TICKS && burning < H2_WRECKS_BURNING)
	{
		static real_argb_color const flame = { 1.0f, 1.0f, 0.8f, 0.45f };

		h2_wrecks_particle(h2_wrecks.fire, object, 0.65f, 0.3f, 0.35f, 0.45f, &flame);
		h2_wrecks_particle(h2_wrecks.fire, object, 0.4f, 0.35f, 0.25f, 0.7f, &flame);
		wreck->next_fire = now + H2_WRECK_FIRE_PERIOD;
	}
	if (h2_wrecks.soot != NONE && now >= wreck->next_soot)
	{
		static real_argb_color const soot = { 1.0f, 0.05f, 0.045f, 0.04f };

		h2_wrecks_particle(h2_wrecks.soot, object, 0.5f, 0.9f, 1.5f, 1.3f, &soot);
		if (now - wreck->died < H2_WRECK_BURN_TICKS)
			h2_wrecks_particle(h2_wrecks.soot, object, 0.3f, 1.4f, 1.2f, 1.6f, &soot);
		if (getenv("HALO_H2_DEBUG") && (now % 150) < H2_WRECK_SOOT_PERIOD)
			platform_log("h2 wrecks: %08lx dead %ld ticks, particles alive %d (of %d)", (unsigned long)unit_index, now - wreck->died,
				(int)particle_data->actual_count, (int)particle_data->maximum_count);
		/* (smouldering, once the flames are out: less of it) */
		wreck->next_soot = now + (now - wreck->died < H2_WRECK_BURN_TICKS ? H2_WRECK_SOOT_PERIOD : 3 * H2_WRECK_SOOT_PERIOD);
	}
}

/* (game_engine_update_purge, not on a client of the distributed netcode)
each wreck that has had its time removed, a new vehicle of its kind where the
first stood */
void h2_vehicle_wrecks_respawn(void)
{
	long now = game_time_get(), i;

	if (!h2_wrecks.halo2 || h2_wrecks.scenario != global_scenario_index || network_game_distributed_client())
		return;
	for (i = 0; i < H2_WRECKS_MAXIMUM; i++)
	{
		struct h2_wreck *wreck = &h2_wrecks.wrecks[i];
		struct object_datum *object;
		long spawn, vehicle;

		if (wreck->vehicle == NONE || wreck->died == NONE || now - wreck->died < H2_WRECK_RESPAWN_TICKS)
			continue;
		vehicle = wreck->vehicle;
		wreck->vehicle = NONE;
		if (!(object = object_try_and_get(vehicle)) || object->object.body_vitality > 0.0f)
			continue;
		spawn = h2_wrecks_slot(h2_wrecks.spawns, sizeof(struct h2_wreck_spawn), vehicle, FALSE);
		if (spawn != NONE)
		{
			struct object_placement_data data;
			long made;

			object_placement_data_new(&data, object->definition_index, NONE);
			data.position = h2_wrecks.spawns[spawn].position;
			data.forward = h2_wrecks.spawns[spawn].forward;
			data.up = h2_wrecks.spawns[spawn].up;
			made = object_new(&data);
			/* (the new one's place where the first stood, not where it
			first stands: it is placed, then settles) */
			h2_wrecks.spawns[spawn].vehicle = made;
			platform_log("h2 wrecks: %s %08lx gone, a new one %08lx at %.1f %.1f %.1f", tag_get_name(object->definition_index),
				(unsigned long)vehicle, (unsigned long)made, data.position.x, data.position.y, data.position.z);
		}
		object_delete(vehicle);
	}
}
