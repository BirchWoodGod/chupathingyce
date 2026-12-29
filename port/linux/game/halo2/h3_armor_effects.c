/*
H3_ARMOR_EFFECTS.C

See h3_armor_effects.h. A Halo 3 multiplayer biped's attachments (obje
0xBC, 0x20 each: the attached tag, its marker 0x10, its primary scale 0x18)
are made as the object is and run at their marker for as long as the model
has one there. The map's mp_masterchief carries fx\flaming_ninja at the
marker flaming_ninja, scaled by alive, and its render model has that marker
only in the chest region's mp_bungie permutation (on the head node): the
staff chest's flame, which burns while its wearer lives.

Here: as the level is made, each effect attachment of the players' bipeds
whose marker only armour permutations have (render model 0x0C regions,
0x10 each: the name, its permutations 4, 0x18 each, the name first; 0x30
nodes, 0x60 each, the name first; 0x3C marker groups, 0x10 each: the name,
its markers 4, 0x24 each: region, permutation and node bytes, the place 4,
the turn 0x10) is kept - the region, the permutation, the node's name, the
marker's place and turn on it - and its effect is made by h3_effects.inc
("h3\\<its name>", with its loop alone, "... loop"). Each pass, a player's
unit wearing that permutation, alive, gets the effect at the node of that
name on this engine's model (its own head: the kit's skeleton is the
Spartan's here, so the marker's place on the node is a STAND-IN for its
place on Halo 3's head), its loop again as it ends; one that stops wearing
it, or dies, has it stopped.

Who may wear the piece is the armour's own rule (h3_armor.c): a local
player's proofs, a host's check of a joiner's player, a bot none; a
joiner's view of another machine's player follows the piece its host
decided (the host put base in place of one not proven, h3_appearance.c).
So the flame never burns on a player who has not proven the piece, even on
a copy that forces it onto its own look. Not in its wearer's own
first-person view (whether Halo 3 drew it there is not known: left out, as
this engine's developer flames are).

Looks only: the effects are this machine's own, as the map's other
effects; nothing is sent. HALO_H3_ARMOR_EFFECTS=0: none of it.
HALO_H3_ARMOR_LOG=1: each start and stop.
*/

#include "cseries.h"
#include "effects/effects.h"
#include "game/game.h"
#include "game/players.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "models/model_definitions.h"
#include "objects/objects.h"
#include "objects/object_definitions.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"
#include "units/biped_definitions.h"
#include "units/units.h"
#include "h3_cache.h"
#include "h3_appearance.h"
#include "h3_armor.h"
#include "h3_armor_effects.h"
#include "halo2_mode.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);
int bots_player_is_bot(long player_index);
boolean local_player_is_first_person(short local_player_index);
extern struct data_array *effect_data;

enum
{
	H3AE_MODELS = 2,
	H3AE_MAXIMUM = 4,
	H3AE_SHOWN = 64,
	H3AE_NAME = 32,

	H3AE_OBJE_MODEL = 0x34,
	H3AE_OBJE_ATTACHMENTS = 0xBC,
	H3AE_ATTACHMENT_SIZE = 0x20,
	H3AE_MODE_REGIONS = 0x0C,
	H3AE_MODE_NODES = 0x30,
	H3AE_MODE_MARKER_GROUPS = 0x3C,
};

/* the players' bipeds on Halo 3's maps, as h3_appearance.h's models: the Spartan, the Elite */
static char const *const h3ae_bipeds[H3AE_MODELS] =
{
	"objects\\characters\\masterchief\\mp_masterchief\\mp_masterchief",
	"objects\\characters\\elite\\mp_elite\\mp_elite",
};

struct h3ae_effect
{
	int model;
	long source;
	char effect_name[160], loop_name[168];
	char region[H3AE_NAME], permutation[H3AE_NAME], node[H3AE_NAME];
	real_point3d point;
	real_vector3d forward;
	boolean alive_only;
	long effect_tag, loop_tag;
};

static struct
{
	long count;
	struct h3ae_effect effects[H3AE_MAXIMUM];
	long resolved_scenario;
	boolean resolved;
	/* what burns: a unit, which effect, its effect datum, seen this pass */
	struct
	{
		long unit_index;
		long which;
		long effect_index;
		boolean seen;
	} shown[H3AE_SHOWN];
} h3ae;

static boolean h3ae_on(void)
{
	char const *setting = getenv("HALO_H3_ARMOR_EFFECTS");

	return !setting || atoi(setting) != 0;
}

static boolean h3ae_log(void)
{
	static int log = -1;

	if (log < 0)
		log = getenv("HALO_H3_ARMOR_LOG") != NULL;
	return log != 0;
}

static void h3ae_copy(char *out, char const *text)
{
	snprintf(out, H3AE_NAME, "%s", text ? text : "");
}

/* a render model's marker group named marker: its first marker if each of them is an armour permutation's (a region's
permutation past its first, the model's own); FALSE otherwise */
static boolean h3ae_armour_marker(struct h3_cache *cache, unsigned long mode, char const *marker, struct h3ae_effect *e)
{
	long group_count, region_count, node_count, g;
	unsigned long groups, regions, nodes;

	if (!h3_cache_block(cache, mode + H3AE_MODE_MARKER_GROUPS, 0x10, &group_count, &groups) ||
		!h3_cache_block(cache, mode + H3AE_MODE_REGIONS, 0x10, &region_count, &regions) ||
		!h3_cache_block(cache, mode + H3AE_MODE_NODES, 0x60, &node_count, &nodes))
	{
		return FALSE;
	}
	for (g = 0; g < group_count; g++)
	{
		unsigned long group = groups + 0x10 * (unsigned long)g, markers, m, permutations;
		long count, k, permutation_count;
		unsigned char const *bytes;
		real_quaternion q;
		real_matrix4x3 turn;
		real_point3d zero = { 0.0f, 0.0f, 0.0f };
		char const *name = h3_cache_string(cache, h3_cache_read32(cache, group));

		if (!name || strcmp(name, marker) || !h3_cache_block(cache, group + 4, 0x24, &count, &markers) || count < 1)
			continue;
		for (k = 0; k < count; k++)
		{
			bytes = h3_cache_at(cache, markers + 0x24 * (unsigned long)k, 4);
			if (!bytes || bytes[0] >= region_count || bytes[1] == 0 || bytes[1] == 0xFF)
				return FALSE;
		}
		m = markers;
		bytes = h3_cache_at(cache, m, 4);
		if (!h3_cache_block(cache, regions + 0x10 * (unsigned long)bytes[0] + 4, 0x18, &permutation_count, &permutations) ||
			bytes[1] >= permutation_count || bytes[2] >= node_count)
		{
			return FALSE;
		}
		h3ae_copy(e->region, h3_cache_string(cache, h3_cache_read32(cache, regions + 0x10 * (unsigned long)bytes[0])));
		h3ae_copy(e->permutation, h3_cache_string(cache, h3_cache_read32(cache, permutations + 0x18 * (unsigned long)bytes[1])));
		h3ae_copy(e->node, h3_cache_string(cache, h3_cache_read32(cache, nodes + 0x60 * (unsigned long)bytes[2])));
		e->point.x = h3_cache_readf(cache, m + 4);
		e->point.y = h3_cache_readf(cache, m + 8);
		e->point.z = h3_cache_readf(cache, m + 0xC);
		q.v.i = h3_cache_readf(cache, m + 0x10);
		q.v.j = h3_cache_readf(cache, m + 0x14);
		q.v.k = h3_cache_readf(cache, m + 0x18);
		q.w = h3_cache_readf(cache, m + 0x1C);
		if (q.v.i * q.v.i + q.v.j * q.v.j + q.v.k * q.v.k + q.w * q.w < 0.5f)
			q.v.i = q.v.j = q.v.k = 0.0f, q.w = 1.0f;
		/* (Halo 3's turn is this engine's quaternion's inverse, as h3_equipment.c's markers) */
		q.v.i = -q.v.i, q.v.j = -q.v.j, q.v.k = -q.v.k;
		matrix4x3_from_point_and_quaternion(&turn, &zero, &q);
		e->forward = turn.forward;
		return e->region[0] && e->permutation[0] && e->node[0];
	}
	return FALSE;
}

/* the effect tags of the level, by name (made as the level is: found once it plays) */
static void h3ae_resolve(void)
{
	long k;

	if (h3ae.resolved && h3ae.resolved_scenario == global_scenario_index)
		return;
	h3ae.resolved = TRUE;
	h3ae.resolved_scenario = global_scenario_index;
	for (k = 0; k < H3AE_SHOWN; k++)
		h3ae.shown[k].unit_index = NONE;
	for (k = 0; k < h3ae.count; k++)
	{
		h3ae.effects[k].effect_tag = tag_loaded('effe', h3ae.effects[k].effect_name);
		h3ae.effects[k].loop_tag = h3ae.effects[k].effect_tag != NONE ? tag_loaded('effe', h3ae.effects[k].loop_name) : NONE;
		if (h3ae_log())
			platform_log("h3 armor: effect %s at %s (%s %s, node %s): %s%s", h3ae.effects[k].effect_name, h3ae.effects[k].region,
				h3ae.effects[k].region, h3ae.effects[k].permutation, h3ae.effects[k].node,
				h3ae.effects[k].effect_tag != NONE ? "made" : "not made", h3ae.effects[k].loop_tag != NONE ? ", its loop too" : "");
	}
}

/* whether a player may wear a model's permutation: its proofs where this machine knows them (a local player's, or the
host's check of a joiner's), a bot none; a joiner's view of another machine's player, the piece its host decided */
static boolean h3ae_allowed(long player_index, int model, char const *permutation)
{
	struct player_datum *player = player_get(player_index);
	unsigned proofs;

	if (bots_player_is_bot(player_index))
		proofs = 0;
	else if (player->local_player_index != NONE)
		proofs = h3_armor_proofs_local(player->local_player_index);
	else if (game_connection() != _game_connection_network_client)
		proofs = h3_armor_proofs_player(player->network_player_data.machine_index, player->network_player_data.controller_index);
	else
		return TRUE;
	return h3_armor_open(model, permutation, proofs);
}

static long h3ae_slot(long unit_index, long which, boolean make)
{
	long k, free_slot = NONE;

	for (k = 0; k < H3AE_SHOWN; k++)
	{
		if (h3ae.shown[k].unit_index == unit_index && h3ae.shown[k].which == which)
			return k;
		if (h3ae.shown[k].unit_index == NONE && free_slot == NONE)
			free_slot = k;
	}
	if (make && free_slot != NONE)
	{
		h3ae.shown[free_slot].unit_index = unit_index;
		h3ae.shown[free_slot].which = which;
		h3ae.shown[free_slot].effect_index = NONE;
	}
	return make ? free_slot : NONE;
}

static void h3ae_stop(long slot)
{
	long effect = h3ae.shown[slot].effect_index;

	if (effect != NONE && datum_try_and_get(effect_data, effect))
		effect_stop(effect, FALSE);
	if (h3ae_log())
		platform_log("h3 armor: unit %08lx: %s stopped", (unsigned long)h3ae.shown[slot].unit_index,
			h3ae.effects[h3ae.shown[slot].which].effect_name);
	h3ae.shown[slot].unit_index = NONE;
	h3ae.shown[slot].effect_index = NONE;
}

/* the effect started at its node: the marker's place and turn on the node, in the level */
static long h3ae_play(long unit_index, struct h3ae_effect const *e, long tag)
{
	struct object_datum *object = object_get(unit_index);
	struct model const *model = model_definition_get(object_definition_get(object->definition_index)->object.model.index);
	struct biped_definition const *biped = (struct biped_definition const *)tag_get('bipd', object->definition_index);
	real_matrix4x3 const *node;
	real_point3d point;
	real_vector3d forward;
	char const *names[1] = { "" };
	short n, at = NONE;

	for (n = 0; model && n < model->nodes.count && at == NONE; n++)
	{
		if (!strcmp(TAG_BLOCK_GET_ELEMENT(&model->nodes, n, struct model_node)->name, e->node))
			at = n;
	}
	if (at == NONE && !strcmp(e->node, "head") && biped)
		at = biped->biped.runtime_head_node_index;
	if (at == NONE || !(node = object_get_node_matrix(unit_index, at)))
		return NONE;
	matrix4x3_transform_point(node, &e->point, &point);
	matrix4x3_transform_normal(node, &e->forward, &forward);
	if (normalize3d(&forward) == 0.0f)
		forward = e->forward;
	return effect_new_attached_from_markers(tag, unit_index, unit_index, at, 1, names, &point, &forward, 1.0f, 1.0f, NULL, NULL);
}

/* ---------- public code */

void h3_armor_effects_gather(struct h3_cache *cache)
{
	int model;

	memset(&h3ae, 0, sizeof(h3ae));
	h3ae.resolved_scenario = NONE;
	for (model = 0; model < H3AE_SHOWN; model++)
		h3ae.shown[model].unit_index = NONE;
	if (!cache || !h3ae_on())
		return;
	for (model = 0; model < H3AE_MODELS; model++)
	{
		long biped = h3_cache_find_tag(cache, 'bipd', h3ae_bipeds[model]), count, k;
		unsigned long attachments;
		struct h3_cache_tag b, hlmt, mode;

		if (biped == NONE || !h3_cache_tag_get(cache, biped, &b) || !b.address ||
			!h3_cache_tag_get(cache, h3_cache_reference(cache, b.address + H3AE_OBJE_MODEL), &hlmt) || !hlmt.address ||
			!h3_cache_tag_get(cache, h3_cache_reference(cache, hlmt.address), &mode) || !mode.address ||
			!h3_cache_block(cache, b.address + H3AE_OBJE_ATTACHMENTS, H3AE_ATTACHMENT_SIZE, &count, &attachments))
		{
			continue;
		}
		for (k = 0; k < count && h3ae.count < H3AE_MAXIMUM; k++)
		{
			unsigned long a = attachments + H3AE_ATTACHMENT_SIZE * (unsigned long)k;
			struct h3ae_effect *e = &h3ae.effects[h3ae.count];
			char const *marker = h3_cache_string(cache, h3_cache_read32(cache, a + 0x10)), *scale, *name;
			long source = h3_cache_reference(cache, a);

			if (h3_cache_read32(cache, a) != 'effe' || source == NONE || !marker || !marker[0] ||
				!(name = h3_cache_tag_name(cache, source)))
			{
				continue;
			}
			memset(e, 0, sizeof(*e));
			if (!h3ae_armour_marker(cache, mode.address, marker, e))
				continue;
			scale = h3_cache_string(cache, h3_cache_read32(cache, a + 0x18));
			e->model = model;
			e->source = source;
			e->alive_only = scale && !strcmp(scale, "alive");
			e->effect_tag = e->loop_tag = NONE;
			snprintf(e->effect_name, sizeof(e->effect_name), "h3\\%s", name);
			snprintf(e->loop_name, sizeof(e->loop_name), "%s loop", e->effect_name);
			h3ae.count++;
			platform_log("h3 level: armour effect %s at '%s': the %s's %s %s, on its %s", name, marker,
				model ? "Elite" : "Spartan", e->region, e->permutation, e->node);
		}
	}
}

long h3_armor_effects_effect(long k)
{
	return k >= 0 && k < h3ae.count ? h3ae.effects[k].source : NONE;
}

void h3_armor_effects_unit(long player_index, long unit_index, int model)
{
	struct object_datum *object;
	struct model const *definition;
	struct player_datum *player;
	long k;

	if (!h3ae.count || unit_index == NONE || !(object = object_try_and_get(unit_index)))
		return;
	h3ae_resolve();
	definition = model_definition_get(object_definition_get(object->definition_index)->object.model.index);
	player = player_get(player_index);
	for (k = 0; k < h3ae.count; k++)
	{
		struct h3ae_effect const *e = &h3ae.effects[k];
		boolean worn = FALSE;
		long r, slot;

		if (e->model != model || e->effect_tag == NONE)
			continue;
		for (r = 1; definition && r < definition->regions.count && r < MAXIMUM_REGIONS_PER_OBJECT && !worn; r++)
		{
			struct model_region const *region = TAG_BLOCK_GET_ELEMENT(&definition->regions, r, struct model_region);
			byte p = object->object.region_permutations[r];

			worn = !strcmp(region->name, e->region) && p > 0 && p < region->permutations.count &&
				!strcmp(TAG_BLOCK_GET_ELEMENT(&region->permutations, p, struct model_region_permutation)->name, e->permutation);
		}
		if (worn && e->alive_only && TEST_FLAG(object->object.damage_flags, _object_dead_bit))
			worn = FALSE;
		if (worn && player->local_player_index != NONE && local_player_is_first_person(player->local_player_index))
			worn = FALSE;
		if (worn && !h3ae_allowed(player_index, model, e->permutation))
			worn = FALSE;
		slot = h3ae_slot(unit_index, k, worn);
		if (slot == NONE)
			continue;
		if (!worn)
		{
			h3ae_stop(slot);
			continue;
		}
		h3ae.shown[slot].seen = TRUE;
		if (h3ae.shown[slot].effect_index == NONE || !datum_try_and_get(effect_data, h3ae.shown[slot].effect_index))
		{
			boolean again = h3ae.shown[slot].effect_index != NONE;

			h3ae.shown[slot].effect_index = h3ae_play(unit_index, e, again && e->loop_tag != NONE ? e->loop_tag : e->effect_tag);
			if (h3ae_log() && !again)
				platform_log("h3 armor: unit %08lx (player %ld): %s burns: %08lx", (unsigned long)unit_index,
					(long)DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index), e->effect_name, (unsigned long)h3ae.shown[slot].effect_index);
		}
	}
}

void h3_armor_effects_pass_end(void)
{
	long k;

	for (k = 0; k < H3AE_SHOWN && h3ae.count; k++)
	{
		if (h3ae.shown[k].unit_index == NONE)
			continue;
		if (!h3ae.shown[k].seen)
			h3ae_stop(k);
		else
			h3ae.shown[k].seen = FALSE;
	}
}
