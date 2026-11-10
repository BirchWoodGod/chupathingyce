/*
FORGE_CANVAS.INC

The mode layouts' CANVAS (forge_files.h, version 11; included by forge.c
after forge_campaign.inc): which of the map's OWN placed things a layout
takes away - Ark Editor's BLANK CANVAS, "only the level geometry remains".
The owner's rule holds: the player's map files are never changed. The map
is read as it is; what changes is which of its scenario's placements this
game makes:

- the scenario's objects (scenery - a Halo 2 level's crates with it -,
  bipeds, vehicles, weapons, equipment, machines, controls, light fixtures,
  sound scenery) are all made by object_new_from_scenario (objects.c), at
  the map's load, at a BSP's first load, at a new round, by a script: it
  asks forge_canvas_placement_removed first, so a placement taken away is
  never made, in the editor or in a Firefight, Command or Forge game played
  on the layout, on a Halo CE map or a Halo 2 level made in memory;
- a multiplayer map's item spawns (the netgame equipment, made by the game
  engine on their timers - game_engine.c - or by Halo 2's rules -
  h2_rules.c) ask forge_canvas_item_removed.

The state is a bit a placement (its category and its index in the
scenario's block), set from the layout as its map loads (before the map's
objects are placed) and saved with it; nothing of it is in the game state
or any map. A game without such a layout has none: every test above is one
flag read.

The layout editor (the forge_editor_* functions at the end: Ark Editor on
the PC) lists the placements, takes one or a whole category away or puts
them back while the map is up - the objects deleted or made at once -, and
keeps which object each placement made (only then: the table is not
allocated in a game).

A network Forge game has no canvas (its clients are not sent one).
*/

/* (h2_campaign.h) the BSPs a Halo 2 level's placement is in */
boolean h2_campaign_placement_bsps(struct scenario_object_datum const *placement, unsigned short *bsps);

/* ---------- constants */

#define FORGE_CANVAS_INDICES (FORGE_FILE_CANVAS_MAXIMUM_INDEX + 1)
#define FORGE_CANVAS_BYTES (FORGE_CANVAS_INDICES / 8)

/* ---------- structures */

/* (the editor's) the placement an object was made from */
struct forge_canvas_made
{
	long object_index;
	unsigned short index;
	unsigned char category;
	unsigned char used;
};

/* (the editor's) the objects by their absolute index, and the bits as they
were last applied to the world */
struct forge_canvas_tracking
{
	struct forge_canvas_made made[MAXIMUM_OBJECTS_PER_MAP];
	unsigned char applied[NUMBER_OF_FORGE_CANVAS_CATEGORIES][FORGE_CANVAS_BYTES];
};

/* ---------- globals */

static struct
{
	/* a placement at least is taken away */
	boolean active;
	/* an item spawn at least is asked for at once */
	boolean any_due;
	unsigned char removed[NUMBER_OF_FORGE_CANVAS_CATEGORIES][FORGE_CANVAS_BYTES];
	unsigned char due[FORGE_CANVAS_BYTES];
	struct forge_canvas_tracking *tracking;
} forge_canvas;

static short const forge_canvas_object_types[NUMBER_OF_FORGE_CANVAS_CATEGORIES] =
{
	_object_type_scenery, _object_type_biped, _object_type_vehicle, _object_type_weapon, _object_type_equipment,
	_object_type_machine, _object_type_control, _object_type_light_fixture, _object_type_sound_scenery, NONE,
};

static char const *const forge_canvas_category_names[NUMBER_OF_FORGE_CANVAS_CATEGORIES] =
{
	"Scenery & crates", "Bipeds", "Vehicles", "Weapons", "Equipment", "Doors & machines", "Controls", "Light fixtures",
	"Sound scenery", "Item spawns",
};

/* ---------- private code */

#define FORGE_CANVAS_BIT(bits, index) (((bits)[(index) >> 3] >> ((index) & 7)) & 1)
#define FORGE_CANVAS_BIT_SET(bits, index, on) do { if (on) (bits)[(index) >> 3] |= (unsigned char)(1 << ((index) & 7)); \
	else (bits)[(index) >> 3] &= (unsigned char)~(1 << ((index) & 7)); } while (0)

/* a category's placements: the scenario's block, its elements' size and
(the objects') their palette */
static struct tag_block *forge_canvas_block(
	short category,
	long *element_size,
	struct tag_block **palette)
{
	struct scenario *scenario = global_scenario_index != NONE ? global_scenario_get() : NULL;

	if (palette)
		*palette = NULL;
	if (!scenario || category < 0 || category >= NUMBER_OF_FORGE_CANVAS_CATEGORIES)
		return NULL;
	if (category == _forge_canvas_items)
	{
		*element_size = (long)sizeof(struct scenario_netgame_equipment);
		return &scenario->netgame_equipment;
	}
	if (palette)
		*palette = scenario_get_object_type_scenario_palette(scenario, forge_canvas_object_types[category]);
	return scenario_get_object_type_scenario_datums(scenario, forge_canvas_object_types[category], element_size);
}

static long forge_canvas_count(
	short category)
{
	long element_size;
	struct tag_block *block = forge_canvas_block(category, &element_size, NULL);

	return block ? MIN(block->count, FORGE_CANVAS_INDICES) : 0;
}

/* the category and index of one of the scenario's object placements */
static boolean forge_canvas_placement_find(
	struct scenario_object_datum const *placement,
	short *category,
	long *index)
{
	short at;

	for (at = 0; at < NUMBER_OF_FORGE_CANVAS_CATEGORIES; at++)
	{
		long element_size;
		struct tag_block *block;
		char const *first;

		if (forge_canvas_object_types[at] == NONE)
			continue;
		block = forge_canvas_block(at, &element_size, NULL);
		if (!block || block->count <= 0 || !block->address || element_size <= 0)
			continue;
		first = (char const *)block->address;
		if ((char const *)placement >= first && (char const *)placement < first + (size_t)block->count * (size_t)element_size)
		{
			*category = at;
			*index = (long)(((char const *)placement - first) / element_size);
			return TRUE;
		}
	}
	return FALSE;
}

static void forge_canvas_refresh_active(
	void)
{
	short category;
	long index;

	forge_canvas.active = FALSE;
	for (category = 0; category < NUMBER_OF_FORGE_CANVAS_CATEGORIES && !forge_canvas.active; category++)
		for (index = 0; index < FORGE_CANVAS_BYTES; index++)
			if (forge_canvas.removed[category][index])
			{
				forge_canvas.active = TRUE;
				break;
			}
}

/* the bits from a file's canvas: the categories taken away whole all set,
then each entry kept or taken away */
static void forge_canvas_from_file(
	struct forge_file_canvas const *canvas)
{
	short category;
	short index;

	csmemset(forge_canvas.removed, 0, sizeof(forge_canvas.removed));
	for (category = 0; category < NUMBER_OF_FORGE_CANVAS_CATEGORIES; category++)
		if (canvas->categories & (1 << category))
			csmemset(forge_canvas.removed[category], 0xFF, FORGE_CANVAS_BYTES);
	for (index = 0; index < canvas->entry_count && index < FORGE_FILE_MAXIMUM_CANVAS_ENTRIES; index++)
	{
		struct forge_file_canvas_entry const *entry = &canvas->entries[index];

		if (entry->category < NUMBER_OF_FORGE_CANVAS_CATEGORIES && entry->index < FORGE_CANVAS_INDICES)
			FORGE_CANVAS_BIT_SET(forge_canvas.removed[entry->category], entry->index, !entry->kept);
	}
	forge_canvas_refresh_active();
}

/* a file's canvas from the bits, over this map's placements: a category
more than half gone is written as taken away whole with its kept ones, any
other as its single ones (one way for each state: saved, loaded and saved
again it is the same bytes). FALSE when the entries do not fit */
static boolean forge_canvas_to_file(
	struct forge_file_canvas *canvas)
{
	short category;

	csmemset(canvas, 0, sizeof(*canvas));
	for (category = 0; category < NUMBER_OF_FORGE_CANVAS_CATEGORIES; category++)
	{
		long count = forge_canvas_count(category);
		long gone = 0;
		long index;
		boolean whole;

		for (index = 0; index < count; index++)
			gone += FORGE_CANVAS_BIT(forge_canvas.removed[category], index);
		if (!gone)
			continue;
		whole = gone * 2 > count;
		if (whole)
			canvas->categories |= (unsigned short)(1 << category);
		for (index = 0; index < count; index++)
		{
			boolean removed = FORGE_CANVAS_BIT(forge_canvas.removed[category], index);

			if (removed == whole)
				continue;
			if (canvas->entry_count >= FORGE_FILE_MAXIMUM_CANVAS_ENTRIES)
				return FALSE;
			canvas->entries[canvas->entry_count].category = (unsigned char)category;
			canvas->entries[canvas->entry_count].kept = (unsigned char)whole;
			canvas->entries[canvas->entry_count].index = (unsigned short)index;
			canvas->entry_count++;
		}
	}
	return TRUE;
}

/* (forge_variant_capture, a save) the canvas into the layout */
static boolean forge_canvas_capture(
	struct forge_file_layout *layout,
	char *why,
	int why_size)
{
	if (!forge_canvas_to_file(&layout->canvas))
	{
		csmemset(&layout->canvas, 0, sizeof(layout->canvas));
		snprintf(why, (size_t)why_size, "%s", "Too many single map objects removed or restored: remove or restore a whole category.");
		return FALSE;
	}
	if (layout->canvas.categories || layout->canvas.entry_count)
		layout->flags |= FORGE_FILE_FLAG_CANVAS;
	return TRUE;
}

/* (forge_map_loaded, before the map's objects are placed) the canvas of
the game's layout, or none; the editor's table when an editor is on */
static void forge_canvas_map_loaded(
	struct forge_file_layout const *layout)
{
	csmemset(forge_canvas.removed, 0, sizeof(forge_canvas.removed));
	csmemset(forge_canvas.due, 0, sizeof(forge_canvas.due));
	forge_canvas.active = FALSE;
	forge_canvas.any_due = FALSE;
	if (layout && (layout->flags & FORGE_FILE_FLAG_CANVAS))
	{
		if (forge_net_hosting() || game_connection() != _game_connection_local)
			platform_log("forge canvas: a network game: the layout's canvas is not applied (the map's own objects stay)");
		else
		{
			forge_canvas_from_file(&layout->canvas);
			platform_log("forge canvas: the layout takes away the map's own placements: categories %04x, %d single entr%s "
				"(the map's files are not changed: the placements are not made in this game)", layout->canvas.categories,
				layout->canvas.entry_count, layout->canvas.entry_count == 1 ? "y" : "ies");
		}
	}
	if (ark_editor_enabled() && forge_globals.game_active)
	{
		if (!forge_canvas.tracking)
			forge_canvas.tracking = (struct forge_canvas_tracking *)malloc(sizeof(*forge_canvas.tracking));
	}
	if (forge_canvas.tracking)
	{
		csmemset(forge_canvas.tracking->made, 0, sizeof(forge_canvas.tracking->made));
		csmemcpy(forge_canvas.tracking->applied, forge_canvas.removed, sizeof(forge_canvas.removed));
	}
}

static struct forge_canvas_made *forge_canvas_made_of(
	short category,
	long index)
{
	long at;

	if (!forge_canvas.tracking)
		return NULL;
	for (at = 0; at < MAXIMUM_OBJECTS_PER_MAP; at++)
	{
		struct forge_canvas_made *made = &forge_canvas.tracking->made[at];

		if (made->used && made->category == category && made->index == index)
		{
			if (object_try_and_get(made->object_index))
				return made;
			made->used = FALSE;
		}
	}
	return NULL;
}

/* one of the scenario's object placements made now, as the map's load
makes it (never one a script makes, nor one of another BSP's) */
static long forge_canvas_placement_make(
	short category,
	long index)
{
	long element_size;
	struct tag_block *palette;
	struct tag_block *block = forge_canvas_block(category, &element_size, &palette);
	struct scenario_object_datum *placement;
	short object_type = forge_canvas_object_types[category];
	unsigned short h2_bsps;

	if (!block || !palette || index < 0 || index >= block->count || object_type == NONE)
		return NONE;
	placement = (struct scenario_object_datum *)tag_block_get_element_with_size(block, index, element_size);
	if (TEST_FLAG(placement->placement_flags, _scenario_object_placement_not_automatic_bit))
		return NONE;
	if (TEST_FLAG(_object_mask_remove_on_bsp_switch, object_type) && !TEST_FLAG(placement->on_bsp_flags, global_structure_bsp_index))
		return NONE;
	if (h2_campaign_placement_bsps(placement, &h2_bsps) && !TEST_FLAG(h2_bsps, global_structure_bsp_index))
		return NONE;
	if (object_type == _object_type_vehicle && (!custom_edition_vehicle_placement_allowed(placement) ||
		!game_engine_vehicle_placement_allowed(placement, palette)))
	{
		return NONE;
	}
	return object_new_from_scenario(placement, palette);
}

/* (the editor's) the bits as they are now put on the world: the objects of
placements newly taken away deleted, the placements newly back made (the
item spawns: asked of the engine, which makes them within the second) */
static void forge_canvas_apply(
	long *deleted_count,
	long *made_count)
{
	struct forge_canvas_tracking *tracking = forge_canvas.tracking;
	long deleted = 0, made = 0;
	short category;
	long at;

	forge_canvas_refresh_active();
	if (tracking)
	{
		for (at = 0; at < MAXIMUM_OBJECTS_PER_MAP; at++)
		{
			struct forge_canvas_made *entry = &tracking->made[at];

			if (!entry->used)
				continue;
			if (!object_try_and_get(entry->object_index))
			{
				entry->used = FALSE;
				continue;
			}
			if (FORGE_CANVAS_BIT(forge_canvas.removed[entry->category], entry->index))
			{
				object_delete(entry->object_index);
				entry->used = FALSE;
				deleted++;
			}
		}
		for (category = 0; category < NUMBER_OF_FORGE_CANVAS_CATEGORIES; category++)
		{
			long count = forge_canvas_count(category);
			long index;

			if (!memcmp(tracking->applied[category], forge_canvas.removed[category], FORGE_CANVAS_BYTES))
				continue;
			for (index = 0; index < count; index++)
			{
				if (!FORGE_CANVAS_BIT(tracking->applied[category], index) || FORGE_CANVAS_BIT(forge_canvas.removed[category], index))
					continue;
				if (category == _forge_canvas_items)
				{
					FORGE_CANVAS_BIT_SET(forge_canvas.due, index, TRUE);
					forge_canvas.any_due = TRUE;
					made++;
				}
				else if (forge_canvas_placement_make(category, index) != NONE)
					made++;
			}
		}
		csmemcpy(tracking->applied, forge_canvas.removed, sizeof(forge_canvas.removed));
	}
	if (deleted_count)
		*deleted_count = deleted;
	if (made_count)
		*made_count = made;
}

/* ---------- public code: the engine's questions */

boolean forge_canvas_placement_removed(
	struct scenario_object_datum const *placement)
{
	short category;
	long index;

	if (!forge_canvas.active)
		return FALSE;
	if (!forge_canvas_placement_find(placement, &category, &index) || index >= FORGE_CANVAS_INDICES)
		return FALSE;
	return FORGE_CANVAS_BIT(forge_canvas.removed[category], index) != 0;
}

void forge_canvas_placement_made(
	struct scenario_object_datum const *placement,
	long object_index)
{
	short category;
	long index;
	struct forge_canvas_made *made;

	if (!forge_canvas.tracking || object_index == NONE)
		return;
	if (!forge_canvas_placement_find(placement, &category, &index) || index >= FORGE_CANVAS_INDICES)
		return;
	made = &forge_canvas.tracking->made[(unsigned short)object_index % MAXIMUM_OBJECTS_PER_MAP];
	made->object_index = object_index;
	made->category = (unsigned char)category;
	made->index = (unsigned short)index;
	made->used = TRUE;
}

boolean forge_canvas_item_removed(
	long equipment_index)
{
	if (!forge_canvas.active || equipment_index < 0 || equipment_index >= FORGE_CANVAS_INDICES)
		return FALSE;
	return FORGE_CANVAS_BIT(forge_canvas.removed[_forge_canvas_items], equipment_index) != 0;
}

boolean forge_canvas_item_due(
	long equipment_index)
{
	if (!forge_canvas.any_due || equipment_index < 0 || equipment_index >= FORGE_CANVAS_INDICES ||
		!FORGE_CANVAS_BIT(forge_canvas.due, equipment_index))
	{
		return FALSE;
	}
	FORGE_CANVAS_BIT_SET(forge_canvas.due, equipment_index, FALSE);
	return TRUE;
}

void forge_canvas_item_made(
	long equipment_index,
	long object_index)
{
	struct forge_canvas_made *made;

	if (!forge_canvas.tracking || object_index == NONE || equipment_index < 0 || equipment_index >= FORGE_CANVAS_INDICES)
		return;
	made = &forge_canvas.tracking->made[(unsigned short)object_index % MAXIMUM_OBJECTS_PER_MAP];
	made->object_index = object_index;
	made->category = _forge_canvas_items;
	made->index = (unsigned short)equipment_index;
	made->used = TRUE;
}

/* ---------- public code: the layout editor's API (forge.h) */

char const *forge_editor_canvas_category_name(
	short category)
{
	return category >= 0 && category < NUMBER_OF_FORGE_CANVAS_CATEGORIES ? forge_canvas_category_names[category] : "";
}

long forge_editor_map_object_count(
	short category)
{
	return forge_editor_active() ? forge_canvas_count(category) : 0;
}

void forge_editor_canvas_counts(
	short category,
	long *total,
	long *removed)
{
	long count = forge_editor_map_object_count(category);
	long gone = 0;
	long index;

	for (index = 0; index < count; index++)
		gone += FORGE_CANVAS_BIT(forge_canvas.removed[category], index);
	if (total)
		*total = count;
	if (removed)
		*removed = gone;
}

boolean forge_editor_map_object_get(
	short category,
	long index,
	boolean find_object,
	struct forge_editor_map_object *object)
{
	long element_size;
	struct tag_block *palette;
	struct tag_block *block = forge_editor_active() ? forge_canvas_block(category, &element_size, &palette) : NULL;
	long tag_index = NONE;
	char const *name;
	char const *last;

	if (!block || index < 0 || index >= MIN(block->count, FORGE_CANVAS_INDICES))
		return FALSE;
	csmemset(object, 0, sizeof(*object));
	object->category = category;
	object->index = index;
	object->removed = FORGE_CANVAS_BIT(forge_canvas.removed[category], index) != 0;
	object->object_index = NONE;
	if (category == _forge_canvas_items)
	{
		struct scenario_netgame_equipment const *equipment = (struct scenario_netgame_equipment const *)
			tag_block_get_element_with_size(block, index, element_size);

		object->position = equipment->position;
		object->yaw = RADIANS_TO_DEGREES(equipment->facing);
		object->automatic = TRUE;
		tag_index = equipment->item_collection.index;
	}
	else
	{
		struct scenario_object_datum const *placement = (struct scenario_object_datum const *)
			tag_block_get_element_with_size(block, index, element_size);

		object->position = placement->position;
		object->yaw = RADIANS_TO_DEGREES(placement->rotation.yaw);
		object->automatic = !TEST_FLAG(placement->placement_flags, _scenario_object_placement_not_automatic_bit);
		if (palette && VALID_INDEX(placement->palette_entry_index, palette->count))
			tag_index = TAG_BLOCK_GET_ELEMENT(palette, placement->palette_entry_index, struct scenario_object_palette_entry)->reference.index;
		else
			object->automatic = FALSE;
	}
	object->tag_index = tag_index;
	name = tag_index != NONE ? tag_get_name(tag_index) : NULL;
	last = name ? strrchr(name, '\\') : NULL;
	snprintf(object->name, sizeof(object->name), "%s", name ? (last ? last + 1 : name) : "(none)");
	if (find_object)
	{
		struct forge_canvas_made *made = forge_canvas_made_of(category, index);

		if (made)
			object->object_index = made->object_index;
	}
	return TRUE;
}

boolean forge_editor_map_object_remove(
	short category,
	long index,
	boolean removed)
{
	long deleted, made;

	if (!forge_editor_active() || index < 0 || index >= forge_canvas_count(category))
		return FALSE;
	if ((FORGE_CANVAS_BIT(forge_canvas.removed[category], index) != 0) == (removed != FALSE))
		return FALSE;
	FORGE_CANVAS_BIT_SET(forge_canvas.removed[category], index, removed);
	forge_canvas_apply(&deleted, &made);
	platform_log("forge canvas: %s #%ld %s (%ld object%s deleted, %ld made)", forge_canvas_category_names[category], index,
		removed ? "taken away" : "put back", deleted, deleted == 1 ? "" : "s", made);
	return TRUE;
}

long forge_editor_canvas_category_set(
	short category,
	boolean removed)
{
	long count = forge_canvas_count(category);
	long changed = 0;
	long deleted, made;
	long index;

	if (!forge_editor_active() || category < 0 || category >= NUMBER_OF_FORGE_CANVAS_CATEGORIES)
		return 0;
	for (index = 0; index < count; index++)
		changed += (FORGE_CANVAS_BIT(forge_canvas.removed[category], index) != 0) != (removed != FALSE);
	/* (the whole category's bits: placements past this map's count too, as
	a file's whole category reads back) */
	csmemset(forge_canvas.removed[category], removed ? 0xFF : 0, FORGE_CANVAS_BYTES);
	forge_canvas_apply(&deleted, &made);
	platform_log("forge canvas: %s %s: %ld placement%s (%ld object%s deleted, %ld made)", forge_canvas_category_names[category],
		removed ? "taken away" : "put back", changed, changed == 1 ? "" : "s", deleted, deleted == 1 ? "" : "s", made);
	return changed;
}

boolean forge_editor_canvas_get(
	struct forge_file_canvas *canvas)
{
	if (!forge_editor_active())
	{
		csmemset(canvas, 0, sizeof(*canvas));
		return FALSE;
	}
	return forge_canvas_to_file(canvas);
}

void forge_editor_canvas_set(
	struct forge_file_canvas const *canvas)
{
	long deleted, made;

	if (!forge_editor_active())
		return;
	forge_canvas_from_file(canvas);
	forge_canvas_apply(&deleted, &made);
	if (deleted || made)
		platform_log("forge canvas: set: %ld object%s deleted, %ld made", deleted, deleted == 1 ? "" : "s", made);
}

boolean forge_editor_map_object_pick(
	real_point3d const *origin,
	real_vector3d const *direction,
	real *distance,
	short *category,
	long *index)
{
	struct forge_canvas_tracking *tracking = forge_canvas.tracking;
	struct collision_result collision;
	real_vector3d unit = *direction;
	real reach = magnitude3d(&unit);
	real best_t = 0.f;
	struct forge_canvas_made const *best = NULL;
	long at;

	if (!forge_editor_active() || !tracking || reach < 0.001f)
		return FALSE;
	unit.i /= reach;
	unit.j /= reach;
	unit.k /= reach;
	/* (what the ray meets first: an object with collision - scenery, a
	vehicle, a machine -, unless the map's structure is nearer) */
	if (collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit) |
		FLAG(_collision_test_objects_bit) | _collision_test_objects_all_types_flags, origin, direction, NONE, &collision))
	{
		reach = reach * collision.t + 0.05f;
		if (collision.object_index != NONE)
		{
			struct forge_canvas_made const *made = &tracking->made[(unsigned short)collision.object_index % MAXIMUM_OBJECTS_PER_MAP];

			if (made->used && made->object_index == collision.object_index)
			{
				best = made;
				best_t = reach;
			}
		}
	}
	/* (the small things with no collision of their own - weapons,
	equipment, items, sound scenery: the nearest whose middle the ray passes) */
	for (at = 0; at < MAXIMUM_OBJECTS_PER_MAP; at++)
	{
		struct forge_canvas_made const *made = &tracking->made[at];
		struct object_datum *object;
		real_vector3d to;
		real t, off2, radius;

		if (!made->used || (object = object_try_and_get(made->object_index)) == NULL)
			continue;
		if (made->category != _forge_canvas_weapons && made->category != _forge_canvas_equipment &&
			made->category != _forge_canvas_items && made->category != _forge_canvas_sound_scenery &&
			made->category != _forge_canvas_light_fixtures && made->category != _forge_canvas_bipeds)
		{
			continue;
		}
		radius = MAX(0.35f, MIN(object->object.bounding_sphere_radius, 1.f));
		to.i = object->object.bounding_sphere_center.x - origin->x;
		to.j = object->object.bounding_sphere_center.y - origin->y;
		to.k = object->object.bounding_sphere_center.z - origin->z;
		t = dot_product3d(&to, &unit);
		if (t < 0.f || t > reach)
			continue;
		off2 = dot_product3d(&to, &to) - t * t;
		if (off2 > radius * radius)
			continue;
		if (!best || t < best_t)
		{
			best = made;
			best_t = t;
		}
	}
	if (!best)
		return FALSE;
	if (distance)
		*distance = best_t;
	*category = best->category;
	*index = best->index;
	return TRUE;
}

void forge_editor_cost_get(
	struct forge_editor_cost *cost)
{
	struct objects_information information;
	short category;

	csmemset(cost, 0, sizeof(*cost));
	if (!forge_editor_active())
		return;
	objects_information_get(&information);
	cost->objects_alive = information.object_count;
	cost->objects_maximum = MAXIMUM_OBJECTS_PER_MAP;
	cost->object_memory_used = information.used_memory;
	cost->markers = forge_globals.spawn_count;
	cost->placed = forge_globals.placed_count;
	for (category = 0; category < NUMBER_OF_FORGE_CANVAS_CATEGORIES; category++)
	{
		long total, removed;

		forge_editor_canvas_counts(category, &total, &removed);
		cost->map_total += total;
		cost->map_removed += removed;
	}
}
