/*
H2_VEHICLE_DAMAGE.C

port: Halo 2's vehicle model destruction on a Halo 2 level. A Halo 2
vehicle's model (its hlmt) has damage sections - the Warthog's hull, each
wheel, its windshield and bumper; the Ghost's hull, seat and wings - each a
share of the vehicle's vitality; as a section's health falls past its
responses' thresholds the section's region of the render model takes another
permutation (dented, burnt, torn; a bumper gone) and a piece of it is thrown
off (Halo 2's garbage: a hubcap, a fender, the bumper, a wing's shell), and
as the vehicle dies its main section's responses leave the wreck (the
Warthog's burnt hull and bare wheel rims, the Ghost's torn seat).

This engine's vehicle has its Halo 2 regions and their permutations (the
converter's, h2_vehicles.c: the Warthog's sides one region, an object's 8),
each region's middle and radius in its unused fields; a damage to a vehicle's
body (damage.c's object_damage_body) comes here with the point it was dealt
at: the section whose region's middle is nearest takes it all, those within
0.4 units (1.2 m) farther less of it; a section's health crossing a response's
threshold sets that response's region's permutation (only ever a worse one)
and throws its piece - this engine's garbage (h2\vehicles\debris\<name>,
which goes after 10 to 20 seconds; at most H2VD_MAXIMUM_DEBRIS at once, the
oldest removed). The sections and responses are Halo 2's (its hlmts'
damage info, zanzibar's Warthog and Ghost), written out here.
HALO_H2_NO_VEHICLE_DAMAGE: none of it.
*/

#include "cseries.h"
#include "game/game.h"
#include "models/model_definitions.h"
#include "objects/damage.h"
#include "objects/object_definitions.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"

#include "h2_particle_styles.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ---------- constants */

enum
{
	H2VD_MAXIMUM_VEHICLES = 64,
	H2VD_MAXIMUM_SECTIONS = 8,
	H2VD_MAXIMUM_RESPONSES = 6,
	H2VD_MAXIMUM_DEBRIS = 16,          /* (the room; at most h2vd_debris_cap() at once) */
	H2VD_DEATH = H2VD_MAXIMUM_SECTIONS      /* (fired: the main section's responses, the vehicle's death) */
};

/* (world units: 3 m) a damage's share of the sections farther than the
nearest: none past this much farther */
#define H2VD_FALLOFF 0.4f

/* ---------- structures */

/* a response: as its section's health falls to threshold, its region's
permutation (by name; NULL none) and a piece thrown from that region (NULL
none) */
struct h2vd_response
{
	float threshold;
	char const *region;
	char const *permutation;
	char const *debris;
};

struct h2vd_section
{
	char const *region;         /* where it is: that region's middle */
	float vitality;             /* its share of the vehicle's */
	struct h2vd_response responses[H2VD_MAXIMUM_RESPONSES];
};

struct h2vd_kind
{
	char const *region;         /* a region of its model's that says it is one */
	struct h2vd_section sections[H2VD_MAXIMUM_SECTIONS];
	struct h2vd_response death[H2VD_MAXIMUM_RESPONSES + 4];
};

/* ---------- globals */

/* (Halo 2's hlmts: objects\vehicles\warthog\warthog's - its tire sections
the wheels', its sides' sections the hull's: the converter's regions - and
objects\vehicles\ghost\ghost's; the permutations their states' names) */
static struct h2vd_kind const h2vd_kinds[] =
{
	{
		"lf wheel",
		{
			{ "hull", 0.5f, {
				{ 0.25f, "hull", "medium", NULL }, { 0.25f, "sides", "medium", NULL },
				{ 0.0f, "hull", "major", "sailpanel" }, { 0.0f, "sides", "major", "winch" } } },
			{ "windshield", 0.05f, { { 0.5f, "windshield", "minor", NULL }, { 0.0f, "windshield", "medium", NULL } } },
			{ "lf wheel", 0.125f, { { 0.75f, "lf wheel", "minor", "hubcap" }, { 0.25f, "lf wheel", "medium", NULL },
				{ 0.0f, "lf wheel", "major", "lf fender" } } },
			{ "rf wheel", 0.125f, { { 0.75f, "rf wheel", "minor", "hubcap" }, { 0.5f, "rf wheel", "medium", NULL },
				{ 0.25f, "rf wheel", "major", "rf fender" } } },
			{ "lb wheel", 0.125f, { { 0.75f, "lb wheel", "minor", "hubcap" }, { 0.5f, "lb wheel", "medium", NULL },
				{ 0.25f, "lb wheel", "major", "lb fender" } } },
			{ "rb wheel", 0.125f, { { 0.75f, "rb wheel", "minor", "hubcap" }, { 0.5f, "rb wheel", "medium", NULL },
				{ 0.25f, "rb wheel", "major", "rb fender" } } },
			{ "bumper", 0.05f, { { 0.75f, "bumper", "medium", NULL }, { 0.0f, "bumper", "gone", "bumper" } } },
		},
		{
			{ 0.0f, "windshield", "medium", NULL }, { 0.0f, "hull", "destroyed", NULL }, { 0.0f, "sides", "major", NULL },
			/* (Halo 2's main section takes the wheels to "destroyed" - bare
			rims - and each wheel's tires_destroyed effect throws its tire,
			Halo 2's garbage tire: the owner's playtest, "the tires don't
			fall off the warthog like they are supposed to") */
			{ 0.0f, "lf wheel", "destroyed", "tire" }, { 0.0f, "rb wheel", "destroyed", "tire" },
			{ 0.0f, "rf wheel", "destroyed", "tire" }, { 0.0f, "lb wheel", "destroyed", "tire" },
		},
	},
	{
		"l wing",
		{
			{ "hull", 0.5f, {
				{ 0.25f, "hull", "medium", NULL }, { 0.25f, "l gun", "medium", NULL }, { 0.25f, "r gun", "medium", NULL },
				{ 0.0f, "hull", "major", "hull shell" }, { 0.0f, "l gun", "major", NULL }, { 0.0f, "r gun", "major", NULL } } },
			{ "seat", 0.5f, { { 0.25f, "seat", "medium", NULL }, { 0.0f, "seat", "major", NULL } } },
			{ "l wing", 0.25f, { { 0.75f, "l wing", "medium", NULL }, { 0.25f, "l wing", "major", "l wing shell" },
				{ 0.0f, "l wing", "destroyed", NULL } } },
			{ "r wing", 0.25f, { { 0.75f, "r wing", "medium", NULL }, { 0.25f, "r wing", "major", "r wing shell" },
				{ 0.0f, "r wing", "destroyed", NULL } } },
		},
		{
			{ 0.0f, "seat", "destroyed", "seat" }, { 0.0f, "l wing", "medium", NULL }, { 0.0f, "r wing", "medium", NULL },
			{ 0.0f, "hull", "medium", NULL },
		},
	},
};

/* a permutation's damage, for "only ever a worse one" */
static char const *const h2vd_order[] = { "base", "minor", "medium", "major", "destroyed", "gone", NULL };

static struct
{
	struct
	{
		long vehicle;
		short kind;
		float health[H2VD_MAXIMUM_SECTIONS];
		unsigned long fired[H2VD_MAXIMUM_SECTIONS + 1];     /* each section's responses fired (bit each), the death's */
	} vehicles[H2VD_MAXIMUM_VEHICLES];
	long debris[H2VD_MAXIMUM_DEBRIS];   /* (oldest first) */
	struct
	{
		long object;
		long born;                  /* game time */
		short bounces;
		real last_k;                /* its last tick's vertical speed */
		real launch;                /* the speed it was thrown at (a tick's) */
		real_point3d from;
	} motion[H2VD_MAXIMUM_DEBRIS];      /* (each thrown piece's settling: h2_vehicle_damage_debris_update) */
	long scenario;
	unsigned long generation;
	boolean halo2;
	unsigned long seed;
} h2vd = { { { 0 } }, { 0 }, NONE };

/* ---------- private code */

/* (render_epoch.c) counted up each time the game state is replaced: a
new map, a revert, a network game's start - the objects' datum indices are
used again for new objects */
extern unsigned long halo_map_generation;

/* debris at once: a dead Warthog throws its hubcaps, fenders, bumper, hood
and four tires (the Vita's capped effects tier fewer, the oldest going) */
static long h2vd_debris_cap(void)
{
	return h2_particle_style_tier() == H2_PARTICLE_STYLE_TIER_CAPPED ? 8 : H2VD_MAXIMUM_DEBRIS;
}

static void h2vd_level(void)
{
	char const *name;
	long i;

	if (h2vd.scenario == global_scenario_index && h2vd.generation == halo_map_generation)
		return;
	h2vd.scenario = global_scenario_index;
	h2vd.generation = halo_map_generation;
	name = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : "";
	h2vd.halo2 = name && !strncmp(name, "h2\\", 3) && !getenv("HALO_H2_NO_VEHICLE_DAMAGE");
	for (i = 0; i < H2VD_MAXIMUM_VEHICLES; i++)
		h2vd.vehicles[i].vehicle = NONE;
	for (i = 0; i < H2VD_MAXIMUM_DEBRIS; i++)
		h2vd.debris[i] = h2vd.motion[i].object = NONE;
}

static struct model *h2vd_model(struct object_datum *object)
{
	struct object_definition *definition = object_definition_get(object->definition_index);

	return definition->object.model.index != NONE ? model_definition_get(definition->object.model.index) : NULL;
}

/* the model's region of that name; NONE */
static short h2vd_region(struct model *model, char const *name)
{
	short i;

	for (i = 0; i < MIN(model->regions.count, MAXIMUM_REGIONS_PER_OBJECT); i++)
	{
		if (!strcmp(TAG_BLOCK_GET_ELEMENT(&model->regions, i, struct model_region)->name, name))
			return i;
	}
	return NONE;
}

/* a region's middle and radius (the converter's, its unused fields) */
static void h2vd_region_sphere(struct model *model, short region, real_point3d *center, real *radius)
{
	struct model_region *r = TAG_BLOCK_GET_ELEMENT(&model->regions, region, struct model_region);
	real const *fields = (real const *)r->unused;

	center->x = fields[0];
	center->y = fields[1];
	center->z = fields[2];
	*radius = fields[3];
}

static long h2vd_rank(char const *permutation)
{
	long i;

	for (i = 0; h2vd_order[i] && strcmp(h2vd_order[i], permutation); i++)
		;
	return i;
}

/* the object's point in its model's space */
static void h2vd_local(struct object_datum *object, real_point3d const *world, real_point3d *local)
{
	real_vector3d const *forward = &object->object.forward, *up = &object->object.up;
	real_vector3d left, d;

	cross_product3d(up, forward, &left);
	d.i = world->x - object->object.position.x;
	d.j = world->y - object->object.position.y;
	d.k = world->z - object->object.position.z;
	local->x = dot_product3d(&d, forward);
	local->y = dot_product3d(&d, &left);
	local->z = dot_product3d(&d, up);
}

static void h2vd_world(struct object_datum *object, real_point3d const *local, real_point3d *world)
{
	real_vector3d const *forward = &object->object.forward, *up = &object->object.up;
	real_vector3d left;

	cross_product3d(up, forward, &left);
	world->x = object->object.position.x + forward->i*local->x + left.i*local->y + up->i*local->z;
	world->y = object->object.position.y + forward->j*local->x + left.j*local->y + up->j*local->z;
	world->z = object->object.position.z + forward->k*local->x + left.k*local->y + up->k*local->z;
}

/* 0..1, the game's own (the same on every machine that runs the game) */
static real h2vd_random(void)
{
	h2vd.seed = h2vd.seed * 1664525UL + 1013904223UL;
	return (real)((h2vd.seed >> 8) & 0xFFFF) / 65535.0f;
}

/* a piece thrown off the vehicle from its region's middle: up and out,
tumbling */
static void h2vd_debris(long vehicle_index, struct object_datum *object, struct model *model, short region, char const *name)
{
	char path[96];
	long definition, made, i;
	struct object_placement_data data;
	real_point3d local, from;
	real radius, out, speed;

	snprintf(path, sizeof(path), "h2\\vehicles\\debris\\%s", name);
	definition = tag_loaded('garb', path);
	if (definition == NONE)
		return;
	h2vd_region_sphere(model, region, &local, &radius);
	h2vd_world(object, &local, &from);
	object_placement_data_new(&data, definition, NONE);
	data.position = from;
	data.position.z += 0.08f;
	out = sqrtf(local.x * local.x + local.y * local.y);
	/* (a tick's: about 2 to 4 m a second out, 6 up) */
	speed = (0.6f + 0.6f*h2vd_random()) / 30.0f;
	{
		real_point3d direction = { out > 0.05f ? local.x / out : h2vd_random() - 0.5f, out > 0.05f ? local.y / out : h2vd_random() - 0.5f, 0.0f };
		real_point3d world_direction, origin = { 0.0f, 0.0f, 0.0f }, world_origin;

		h2vd_world(object, &direction, &world_direction);
		h2vd_world(object, &origin, &world_origin);
		data.translational_velocity.i = (world_direction.x - world_origin.x) * speed + object->object.translational_velocity.i;
		data.translational_velocity.j = (world_direction.y - world_origin.y) * speed + object->object.translational_velocity.j;
		data.translational_velocity.k = (1.6f + 0.8f*h2vd_random()) / 30.0f + object->object.translational_velocity.k;
	}
	data.forward = object->object.forward;
	data.up = object->object.up;
	data.angular_velocity.i = 0.3f*(h2vd_random() - 0.5f);
	data.angular_velocity.j = 0.3f*(h2vd_random() - 0.5f);
	data.angular_velocity.k = 0.3f*(h2vd_random() - 0.5f);
	/* (the oldest gone when there are as many as there may be) */
	for (i = 0; i < h2vd_debris_cap() && h2vd.debris[i] != NONE && object_try_and_get(h2vd.debris[i]); i++)
		;
	if (i == h2vd_debris_cap())
	{
		object_delete(h2vd.debris[0]);
		memmove(&h2vd.debris[0], &h2vd.debris[1], sizeof(h2vd.debris[0]) * (h2vd_debris_cap() - 1));
		i = h2vd_debris_cap() - 1;
	}
	else
	{
		long k, n = 0;

		/* (the ones gone already out of the list) */
		for (k = 0; k < H2VD_MAXIMUM_DEBRIS; k++)
		{
			if (h2vd.debris[k] != NONE && object_try_and_get(h2vd.debris[k]))
				h2vd.debris[n++] = h2vd.debris[k];
		}
		for (k = n; k < H2VD_MAXIMUM_DEBRIS; k++)
			h2vd.debris[k] = NONE;
		i = n;
	}
	made = object_new(&data);
	h2vd.debris[i] = made;
	/* (its settling followed) */
	{
		long m, free_motion = NONE;

		for (m = 0; m < H2VD_MAXIMUM_DEBRIS; m++)
		{
			if (h2vd.motion[m].object == NONE || !object_try_and_get(h2vd.motion[m].object))
			{
				free_motion = m;
				break;
			}
		}
		if (free_motion != NONE && made != NONE)
		{
			h2vd.motion[free_motion].object = made;
			h2vd.motion[free_motion].born = game_time_get();
			h2vd.motion[free_motion].bounces = 0;
			h2vd.motion[free_motion].last_k = data.translational_velocity.k;
			h2vd.motion[free_motion].from = data.position;
			h2vd.motion[free_motion].launch = magnitude3d(&data.translational_velocity);
		}
	}
	if (getenv("HALO_H2_DEBUG"))
		platform_log("h2 vehicle damage: %08lx threw %s (%08lx)", (unsigned long)vehicle_index, name, (unsigned long)made);
}

/* a response fired: its region's permutation (if worse) and its piece */
static void h2vd_respond(long vehicle_index, struct object_datum *object, struct model *model, struct h2vd_response const *response)
{
	short region = h2vd_region(model, response->region), p;
	struct model_region *r;

	if (region == NONE)
		return;
	r = TAG_BLOCK_GET_ELEMENT(&model->regions, region, struct model_region);
	if (response->permutation)
	{
		for (p = 0; p < MIN(r->permutations.count, MAXIMUM_PERMUTATIONS_PER_MODEL_REGION); p++)
		{
			char const *name = TAG_BLOCK_GET_ELEMENT(&r->permutations, p, struct model_region_permutation)->name;

			if (!strcmp(name, response->permutation))
			{
				char const *now = TAG_BLOCK_GET_ELEMENT(&r->permutations, object->object.region_permutations[region],
					struct model_region_permutation)->name;

				if (h2vd_rank(response->permutation) > h2vd_rank(now))
					object->object.region_permutations[region] = (byte)p;
				break;
			}
		}
	}
	if (response->debris)
		h2vd_debris(vehicle_index, object, model, region, response->debris);
	if (getenv("HALO_H2_DEBUG"))
		platform_log("h2 vehicle damage: %08lx %s -> %s", (unsigned long)vehicle_index, response->region,
			response->permutation ? response->permutation : "(as it is)");
}

/* the vehicle's state; NONE if it is not one of the kinds */
static long h2vd_slot(long vehicle_index, struct object_datum *object, struct model *model)
{
	long i, free_slot = NONE;
	short kind;

	for (i = 0; i < H2VD_MAXIMUM_VEHICLES; i++)
	{
		if (h2vd.vehicles[i].vehicle == vehicle_index)
			return i;
		if (free_slot == NONE && (h2vd.vehicles[i].vehicle == NONE || !object_try_and_get(h2vd.vehicles[i].vehicle)))
			free_slot = i;
	}
	for (kind = 0; kind < (short)NUMBEROF(h2vd_kinds) && h2vd_region(model, h2vd_kinds[kind].region) == NONE; kind++)
		;
	if (free_slot == NONE || kind == (short)NUMBEROF(h2vd_kinds))
		return NONE;
	csmemset(&h2vd.vehicles[free_slot], 0, sizeof(h2vd.vehicles[free_slot]));
	h2vd.vehicles[free_slot].vehicle = vehicle_index;
	h2vd.vehicles[free_slot].kind = kind;
	for (i = 0; i < H2VD_MAXIMUM_SECTIONS; i++)
		h2vd.vehicles[free_slot].health[i] = 1.0f;
	h2vd.seed ^= (unsigned long)vehicle_index * 2654435761UL;
	if (getenv("HALO_H2_DEBUG"))
	{
		short r;

		for (r = 0; r < MIN(model->regions.count, MAXIMUM_REGIONS_PER_OBJECT); r++)
		{
			real_point3d center;
			real radius;

			h2vd_region_sphere(model, r, &center, &radius);
			platform_log("h2 vehicle damage: %08lx region %s at %.2f %.2f %.2f radius %.2f, %d permutations", (unsigned long)vehicle_index,
				TAG_BLOCK_GET_ELEMENT(&model->regions, r, struct model_region)->name, center.x, center.y, center.z, radius,
				(int)TAG_BLOCK_GET_ELEMENT(&model->regions, r, struct model_region)->permutations.count);
		}
	}
	return free_slot;
}

/* ---------- public code */

/* (damage.c's object_damage_body, a vehicle's) damage - of its body's
maximum - dealt at point: its sections' share and their responses; its
death's, when its body is gone */
void h2_vehicle_damage_body(long vehicle_index, real damage, real_point3d const *point)
{
	struct object_datum *object = object_try_and_get(vehicle_index);
	struct model *model;
	struct h2vd_kind const *kind;
	long slot, s, nearest = NONE;
	real distance[H2VD_MAXIMUM_SECTIONS], least = 1e30f;
	real_point3d local;

	if (!object || object->object.type != _object_type_vehicle)
		return;
	h2vd_level();
	if (!h2vd.halo2 || !(model = h2vd_model(object)) || (slot = h2vd_slot(vehicle_index, object, model)) == NONE)
		return;
	kind = &h2vd_kinds[h2vd.vehicles[slot].kind];
	h2vd_local(object, point, &local);
	for (s = 0; s < H2VD_MAXIMUM_SECTIONS; s++)
	{
		short region = kind->sections[s].region ? h2vd_region(model, kind->sections[s].region) : NONE;
		real_point3d center;
		real radius, dx, dy, dz;

		distance[s] = 1e30f;
		if (region == NONE)
			continue;
		h2vd_region_sphere(model, region, &center, &radius);
		dx = local.x - center.x;
		dy = local.y - center.y;
		dz = local.z - center.z;
		distance[s] = sqrtf(dx * dx + dy * dy + dz * dz);
		if (distance[s] < least)
		{
			least = distance[s];
			nearest = s;
		}
	}
	for (s = 0; s < H2VD_MAXIMUM_SECTIONS && damage > 0.0f && nearest != NONE; s++)
	{
		struct h2vd_section const *section = &kind->sections[s];
		real share = 1.0f - (distance[s] - least) / H2VD_FALLOFF, r;
		long k;

		if (!section->region || share <= 0.0f || section->vitality <= 0.0f)
			continue;
		h2vd.vehicles[slot].health[s] -= damage * share / section->vitality;
		for (k = 0; k < H2VD_MAXIMUM_RESPONSES && section->responses[k].region; k++)
		{
			r = section->responses[k].threshold;
			if (h2vd.vehicles[slot].health[s] <= r && !(h2vd.vehicles[slot].fired[s] & (1UL << k)))
			{
				h2vd.vehicles[slot].fired[s] |= 1UL << k;
				h2vd_respond(vehicle_index, object, model, &section->responses[k]);
			}
		}
	}
	/* (its death: a body below none, this engine's - not a Ghost held at
	none warming up, h2_vehicle_wrecks.c) */
	if (object->object.body_vitality < 0.0f && !h2vd.vehicles[slot].fired[H2VD_DEATH])
	{
		long k;

		h2vd.vehicles[slot].fired[H2VD_DEATH] = 1;
		for (k = 0; k < (long)NUMBEROF(kind->death) && kind->death[k].region; k++)
			h2vd_respond(vehicle_index, object, model, &kind->death[k]);
	}
}

/* (main.c's @hit) the damage dealt the vehicle at a point of its model's
(forward, left, up) */
void h2_vehicle_damage_test_hit(long vehicle_index, long damage_definition_index, real const *at)
{
	struct object_datum *object = object_try_and_get(vehicle_index);
	struct damage_data damage;
	real_point3d local, world;

	if (!object)
		return;
	local.x = at[0];
	local.y = at[1];
	local.z = at[2];
	h2vd_world(object, &local, &world);
	damage_data_new(&damage, damage_definition_index);
	damage.origin = damage.epicenter = world;
	/* (from the point toward the vehicle's centre: its push's way) */
	vector_from_points3d(&world, &object->object.position, &damage.direction);
	if (normalize3d(&damage.direction) == 0.0f)
		damage.direction = *global_up3d;
	scenario_location_from_point(&damage.location, &damage.origin);
	object_cause_damage(&damage, vehicle_index, NONE, NONE, NONE, NULL);
}

/* (h2_vehicle_wrecks.c) how damaged the vehicle's region of that name looks:
0 its base permutation, 1 minor, 2 medium, 3 major, 4 destroyed, 5 gone;
-1 none (not a Halo 2 level's vehicle, no such region) */
long h2_vehicle_damage_state(long vehicle_index, char const *region_name)
{
	struct object_datum *object = object_try_and_get(vehicle_index);
	struct model *model;
	struct model_region *r;
	short region;
	byte permutation;

	if (!object || object->object.type != _object_type_vehicle)
		return -1;
	h2vd_level();
	if (!h2vd.halo2 || !(model = h2vd_model(object)) || (region = h2vd_region(model, region_name)) == NONE)
		return -1;
	r = TAG_BLOCK_GET_ELEMENT(&model->regions, region, struct model_region);
	permutation = object->object.region_permutations[region];
	if (permutation >= MIN(r->permutations.count, MAXIMUM_PERMUTATIONS_PER_MODEL_REGION))
		return 0;
	{
		long rank = h2vd_rank(TAG_BLOCK_GET_ELEMENT(&r->permutations, permutation, struct model_region_permutation)->name);

		/* (a name not in the order: its undamaged look) */
		return rank < (long)NUMBEROF(h2vd_order) - 1 ? rank : 0;
	}
}

/* (game_engine.c, each tick) the pieces thrown off the vehicles settle as
Halo 2's do - a few metres from the wreck, a bounce or two, then still. Halo
2 throws them at its effects' velocity bounds (a tire 1.5 to 3 world units a
second in a 35 degree cone, a hubcap 1.8 to 1.95, the Ghost's seat 2 to 5);
this engine's garbage, light, was then thrown again by the vehicle's own
explosion beside it - as a grenade at its feet throws a weapon -, and slid
and bounced on ("even the debris just shoots around the map", the owner).
Each piece's speed is held to Halo 2's most (H2VD_DEBRIS_SPEED), a bounce
takes half its speed along the ground, and after its third (or two
seconds) it slows to a stop within a second */
#define H2VD_DEBRIS_SPEED (5.0f / 30.0f)      /* world units a tick: the Ghost seat's 5 a second */
#define H2VD_DEBRIS_RISE (3.0f / 30.0f)       /* (its upward speed) */
void h2_vehicle_damage_debris_update(void)
{
	long m, now = game_time_get();
	/* (HALO_H2_DEBRIS_FREE: none of it, a test's - the trace alone) */
	boolean free_flight = getenv("HALO_H2_DEBRIS_FREE") != NULL;

	if (!h2vd.halo2 || h2vd.scenario != global_scenario_index || h2vd.generation != halo_map_generation)
		return;
	for (m = 0; m < H2VD_MAXIMUM_DEBRIS; m++)
	{
		struct object_datum *object;
		real_vector3d *v;
		real flat, k;

		if (h2vd.motion[m].object == NONE)
			continue;
		if (!(object = object_try_and_get(h2vd.motion[m].object)) || object->object.parent_object_index != NONE)
		{
			h2vd.motion[m].object = NONE;
			continue;
		}
		v = &object->object.translational_velocity;
		/* (bounced: falling last tick, rising or stopped now) */
		if (h2vd.motion[m].last_k < -0.02f && v->k > h2vd.motion[m].last_k + 0.02f)
			h2vd.motion[m].bounces++;
		if (free_flight)
			;
		else if (h2vd.motion[m].last_k < -0.02f && v->k > h2vd.motion[m].last_k + 0.02f)
		{
			v->i *= 0.5f;
			v->j *= 0.5f;
			v->k *= 0.5f;
			object->object.angular_velocity.i *= 0.6f;
			object->object.angular_velocity.j *= 0.6f;
			object->object.angular_velocity.k *= 0.6f;
		}
		/* (its first second: no faster than it was thrown - the vehicle's
		own explosion, beside it as it is thrown, adds nothing; then Halo
		2's most) */
		{
			real most = now - h2vd.motion[m].born < 30 ? MIN(H2VD_DEBRIS_SPEED, h2vd.motion[m].launch) : H2VD_DEBRIS_SPEED;
			real speed = magnitude3d(v);

			if (!free_flight && speed > most && speed > 0.0f)
			{
				v->i *= most / speed;
				v->j *= most / speed;
				v->k *= most / speed;
			}
			if (!free_flight && v->k > H2VD_DEBRIS_RISE)
				v->k = H2VD_DEBRIS_RISE;
		}
		flat = sqrtf(v->i * v->i + v->j * v->j);
		/* (settling: its third bounce, or two seconds on) */
		if (!free_flight && (h2vd.motion[m].bounces >= 3 || now - h2vd.motion[m].born > 2 * 30))
		{
			v->i *= 0.85f;
			v->j *= 0.85f;
			if (v->k > 0.0f)
				v->k *= 0.85f;
			object->object.angular_velocity.i *= 0.8f;
			object->object.angular_velocity.j *= 0.8f;
			object->object.angular_velocity.k *= 0.8f;
		}
		k = v->k;
		if (getenv("HALO_H2_DEBRIS_TRACE") && ((now - h2vd.motion[m].born) % 5) == 0)
		{
			real dx = object->object.position.x - h2vd.motion[m].from.x, dy = object->object.position.y - h2vd.motion[m].from.y;

			platform_log("h2 vehicle damage: debris %08lx %s t+%ld from its place %.2f (%.1f m) up %.2f speed %.3f/%.3f bounces %d",
				(unsigned long)h2vd.motion[m].object, tag_get_name(object->definition_index), now - h2vd.motion[m].born,
				sqrtf(dx * dx + dy * dy), 3.0f * sqrtf(dx * dx + dy * dy), object->object.position.z - h2vd.motion[m].from.z,
				sqrtf(v->i * v->i + v->j * v->j), v->k, (int)h2vd.motion[m].bounces);
		}
		h2vd.motion[m].last_k = k;
		/* (followed five seconds) */
		if (now - h2vd.motion[m].born > 5 * 30)
			h2vd.motion[m].object = NONE;
	}
}
