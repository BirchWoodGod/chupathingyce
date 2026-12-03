/*
FORGE_TOPDOWN.INC

The map seen from straight above (included by forge.c, after
forge_skirmish.inc, for its statics): a picture of the map's playable
ground, made by the game itself from the player's own map, the Skirmish
minimap's background, the commander's map overlay's and the Skirmish
lobby's map preview.

Made in a Forge or Skirmish game: the camera is put high over the middle of
the Skirmish squads' map's ground (its walkable cells' bounds, the
minimap's square), looking straight down through a narrow field of view
(the scripted camera's, which takes any), the outdoor fog, the HUD, the
Forge and Skirmish drawings and the menus left out for those few frames;
the frame is read back (capture.c's capture_request_pixels: the same read
back as a screenshot's, without the GPU waited for) and the square cut out
of it, set straight (north up) with the camera's own projection, and saved
with what the game can make again (forge_store_topdown_write:
<cache>/topdown/<map>.png), its place in the world in <map>.txt beside it:

	topdown 1
	map bloodgulch
	square x0 y0 side       the picture's west, south and side (world units)
	ground z                the height it was set straight at

followed by the last Skirmish layout played there (the lobby's preview
shows it): "point L x y z radius", "base player|enemy x y z".

It is made the first time a Forge or Skirmish game of the map starts with
none (a Skirmish game's before its armies are placed), and by the console's
"forge skirmish topdown [all]" (all: every multiplayer map's in turn, a
Forge game of each). Under a second; the picture shows for those frames.

SPDX-FileCopyrightText: 2026 BirchWoodGod
SPDX-FileCopyrightText: 2026 The Chupathingy contributors
SPDX-License-Identifier: GPL-3.0-or-later
*/

/* (camera_scripting.c, director.c) */
void scripted_camera_set_camera_point_absolute(real_point3d const *position, real_vector3d const *forward,
	real_vector3d const *up, real field_of_view, word transition_time);
void director_script_camera(boolean scripted);

#ifdef HALO_CAPTURE
void capture_request_pixels(void);
int capture_pixels_take(unsigned char **rgba, long *width, long *height);
void capture_pixels_free(unsigned char *rgba);
#endif

/* ---------- constants */

#define TOPDOWN_VERSION 2
/* the saved picture's side, in pixels (forge skirmish topdown ... <pixels>
for more: drawn in tiles) */
#define TOPDOWN_PIXELS 1024
#define TOPDOWN_MOST_PIXELS 4096
/* a tile's most pixels a side (a frame's height has about this many) */
#define TOPDOWN_TILE_PIXELS 1024
/* the camera's height over the ground */
#define TOPDOWN_HEIGHT 600.f
/* (a huge map's - b30's island and sea - higher: this many half sides) */
#define TOPDOWN_HEIGHT_HALVES 2.2f
/* frames a frame is waited for before the picture is given up */
#define TOPDOWN_MOST_SETTLE_FRAMES 120
/* the picture's square round the minimap's: the minimap turns, so its
corners reach this much further */
#define TOPDOWN_MARGIN 1.42f
/* frames the camera is left to settle (the level's detail, the fog gone) */
#define TOPDOWN_SETTLE_FRAMES 5
/* frames the camera is left after the near plane moved (the background) */
#define TOPDOWN_BACKGROUND_FRAMES 3
/* frames a campaign map's next bsp is given to load */
#define TOPDOWN_BSP_FRAMES 30
/* the read back given this long */
#define TOPDOWN_WAIT_MILLISECONDS 4000
/* a tile's tries (the field of view and the camera set again) */
#define TOPDOWN_MOST_TRIES 5
/* a game's own picture made this long after its start (the map's
detail in) */
#define TOPDOWN_AUTOMATIC_DELAY_TICKS (TICKS_PER_SECOND / 2)
/* the turned picture (the minimap's and the overlay's), pixels a side */
#define TOPDOWN_TURNED_PIXELS 512
/* frames the camera stands inside the level first (the cluster it is in
then sees every other while the picture is made) */
#define TOPDOWN_ANCHOR_FRAMES 3
/* (the cutaway) the columns looked down, a side; the floors' most; a
floor's cut this far over it; layers this far apart are two floors; a map
is roofed when this share of its columns have a floor under another */
#define TOPDOWN_COLUMNS 96
#define TOPDOWN_MOST_FLOORS 4
#define TOPDOWN_CUT 1.0f
#define TOPDOWN_LAYER_GAP 0.8f
#define TOPDOWN_ROOFED_SHARE 0.4f
/* (a roofed map's inside) a walk's most step from one column's floor to the next's */
#define TOPDOWN_INSIDE_STEP 0.9f
/* a roof is this near over a floor (a sky's ceiling is far higher; a big
hall's, Damnation's or Hang 'Em High's, as high as this) */
#define TOPDOWN_ROOF_REACH 25.f
/* the most skies whose indoor fog is left out */
#define TOPDOWN_MOST_SKIES 16
/* everything not of the map: one dark colour, on every map */
#define TOPDOWN_BACKGROUND_RED 14
#define TOPDOWN_BACKGROUND_GREEN 16
#define TOPDOWN_BACKGROUND_BLUE 20

enum
{
	_topdown_idle = 0,
	_topdown_bsp_wait,
	_topdown_anchor,
	_topdown_settle,
	_topdown_wait,
	_topdown_background_settle,
	_topdown_background_wait,
};

/* ---------- globals */

static struct
{
	short state;
	short frames;
	short tries;
	unsigned long asked_at;
	char map[FORGE_FILE_MAP_NAME_SIZE];
	/* the files' name: the map's, and _bsp<N> on a map of several bsps */
	char stem[FORGE_FILE_MAP_NAME_SIZE];
	/* what the picture shows: the square's middle and half side (the
	minimap's), the ground's height */
	real_point2d center;
	real half;
	real ground;
	real field_of_view;
	/* the tile drawn now (of tiles a side), its square, and the camera's
	offset from its middle (the square put at the frame's right, clear of
	the multiplayer HUD's messages at its left) */
	short tiles;
	short tile;
	short side_pixels;
	real_point2d tile_center;
	real tile_half;
	real_point2d offset;
	/* the cutaway: the floors (lowest first), the one drawn now, the one
	the plain picture is; roofed: drawn cut over a floor */
	boolean roofed;
	/* (a roofed map) the columns over the level's inside: a walkable floor
	in it or the next column; what is outside them (the rock round the
	level's walls, its outside faces) drawn as background */
	boolean clipped;
	unsigned char inside[TOPDOWN_COLUMNS * TOPDOWN_COLUMNS];
	short floor_count;
	real floors[TOPDOWN_MOST_FLOORS];
	short floor;
	short main_floor;
	/* the spot inside the level the camera stands on first, and that
	spot's cluster's visibility set (all set while the picture is made, put
	back after) */
	real_point3d anchor;
	unsigned long *pvs;
	unsigned long pvs_saved[MAXIMUM_CLUSTERS_PER_STRUCTURE / LONG_BITS];
	long pvs_bytes;
	boolean pvs_was;
	real near_was, far_was;
	/* the scenario's first sky's indoor fog (indoors, where no sky is seen):
	none while the picture is made, put back after */
	short indoor_count;
	struct sky *indoor_skies[TOPDOWN_MOST_SKIES];
	struct sky_atmospheric_fog indoor_fog_was[TOPDOWN_MOST_SKIES];
	/* the anchor's cluster's fog plane (none while drawing) */
	struct structure_cluster *fog_cluster;
	short fog_reference_was;
	/* where the camera was (put back after) */
	boolean flying;
	real_point3d camera_position;
	real_vector3d camera_forward;
	/* where the ground's points fell on the frame read (0 to 1 of it): the
	tile's middle, and a step east and a step north */
	real_point2d at_center, at_east, at_north;
	real step;
	/* the frame of the map, kept while its background is drawn; the
	picture made, tile by tile */
	unsigned char *frame;
	long frame_width, frame_height;
	unsigned char *out;
	/* a campaign map's bsps, each in turn: the next, how many */
	boolean every_bsp;
	short bsp_next;
	short bsp_count;
	/* the last frame's camera (forge_render_world's, as it draws) */
	boolean seen;
	long seen_cluster;
	short seen_rendered;
	short seen_surfaces;
	struct render_camera seen_camera;
	struct render_frustum seen_frustum;
	/* (forge skirmish topdown all) every map's in turn: the next map's
	index, how many pictures made, their side */
	boolean all;
	short all_next;
	short all_made;
	short all_pixels;
	/* this game's own picture tried (made once a game, when it had none) */
	boolean automatic_done;
	/* the picture shown (the minimap's, the overlay's): its file's name,
	read once; and the turned one made from it */
	char shown_map[FORGE_FILE_MAP_NAME_SIZE + 8];
	boolean shown_read;
	unsigned char *pixels;
	int width, height;
	real x0, y0, side;
	short shown_floor_count;
	real shown_floors[TOPDOWN_MOST_FLOORS];
	unsigned char turned[TOPDOWN_TURNED_PIXELS * TOPDOWN_TURNED_PIXELS * 4];
	boolean turned_valid;
	real turned_yaw, turned_cx, turned_cy, turned_half;
	int turned_serial;
	int serial_next;
} forge_topdown;

/* the outdoor fog while the picture is made: none */
static struct sky_atmospheric_fog const forge_topdown_no_fog;

/* ---------- private code */

/* whether a picture is being made (forge.c leaves its drawings out, the
menus theirs) */
static boolean forge_topdown_busy(
	void)
{
	return forge_topdown.state != _topdown_idle;
}

/* (forge_render_world, as the frame draws) the camera it is drawn with */
static void forge_topdown_render_seen(
	void)
{
	forge_topdown.seen_camera = render.camera;
	forge_topdown.seen_frustum = render.frustum;
	forge_topdown.seen_cluster = render.cluster_index;
	forge_topdown.seen_rendered = render.rendered_cluster_count;
	forge_topdown.seen_surfaces = render.environment_surface_count;
	forge_topdown.seen = TRUE;
}

/* whether a game may go on with what it does after its picture (made, or
none needed) */
static boolean forge_topdown_waited(
	void)
{
	return !forge_topdown_busy() && forge_topdown.automatic_done;
}

/* the files' name of a map's bsp: the map's, with _bsp<N> when it has
several */
static void forge_topdown_stem(
	char const *map,
	short bsp_index,
	char *stem,
	int size)
{
	struct scenario *scenario = global_scenario_get();

	if (scenario && scenario->structure_bsp_references.count > 1 && bsp_index >= 0)
		snprintf(stem, (size_t)size, "%s_bsp%d", map, (int)bsp_index);
	else
		snprintf(stem, (size_t)size, "%s", map);
}

/* the map's ground's square (the minimap's), its ground's height; FALSE for
none */
static boolean forge_topdown_frame(
	real_point2d *center,
	real *half,
	real *ground)
{
	long cell, count = 0;
	double sum = 0.0;

	if (!forge_skirmish_grid.built)
		forge_skirmish_grid_build();
	if (!forge_skirmish_minimap_frame(center, half))
		return FALSE;
	/* (the ground's height: the walkable cells' middle) */
	for (cell = 0; cell < SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE; cell++)
	{
		if (forge_skirmish_grid.built && cell % SKIRMISH_GRID_SIDE < forge_skirmish_grid.width &&
			cell / SKIRMISH_GRID_SIDE < forge_skirmish_grid.height && forge_skirmish_grid.heights[cell] != SKIRMISH_GRID_NONE)
		{
			sum += forge_skirmish_grid.heights[cell];
			count++;
		}
	}
	*ground = count ? (real)(sum / (double)count) : 0.f;
	return *half > 1.f;
}

/* the level's floors, looked down at in columns over the square: every
surface facing up a biped walks on, one under another. Roofed when enough
columns' top floors have structure a little over them: the floors then
gathered by height (the plain picture's the top one's cut); the anchor a spot just over a floor near the middle */
static void forge_topdown_floors(
	void)
{
	static float layers[TOPDOWN_COLUMNS * TOPDOWN_COLUMNS][6];
	static unsigned char layer_counts[TOPDOWN_COLUMNS * TOPDOWN_COLUMNS];
	struct structure_bsp *bsp = global_structure_bsp_get();
	real half = forge_topdown.half * TOPDOWN_MARGIN;
	long column, with_hits = 0, layered = 0;
	real best_anchor = REAL_MAX, main_anchor_z;
	/* (the floors' heights: a histogram of quarter units) */
	static long bins[2048];
	real bins_z0;
	long total = 0;
	short index;

	forge_topdown.roofed = FALSE;
	forge_topdown.clipped = FALSE;
	forge_topdown.floor_count = 1;
	forge_topdown.floors[0] = forge_topdown.ground;
	forge_topdown.main_floor = 0;
	forge_topdown.anchor.x = forge_topdown.center.x;
	forge_topdown.anchor.y = forge_topdown.center.y;
	forge_topdown.anchor.z = forge_topdown.ground + 0.5f;
	if (!bsp)
		return;
	bins_z0 = bsp->world_bounds.z0;
	csmemset(bins, 0, sizeof(bins));
	for (column = 0; column < TOPDOWN_COLUMNS * TOPDOWN_COLUMNS; column++)
	{
		real_point3d from;
		real_vector3d down;
		struct collision_result collision;
		short count = 0;

		from.x = forge_topdown.center.x - half + 2.f * half * ((real)(column % TOPDOWN_COLUMNS) + 0.5f) / (real)TOPDOWN_COLUMNS;
		from.y = forge_topdown.center.y - half + 2.f * half * ((real)(column / TOPDOWN_COLUMNS) + 0.5f) / (real)TOPDOWN_COLUMNS;
		from.z = bsp->world_bounds.z1 - 0.01f;
		while (count < 6 && from.z > bsp->world_bounds.z0)
		{
			down.i = down.j = 0.f;
			down.k = bsp->world_bounds.z0 - from.z;
			if (!collision_test_vector(FLAG(_collision_test_structure_bit) | FLAG(_collision_test_front_facing_surfaces_bit),
				&from, &down, NONE, &collision))
			{
				break;
			}
			if (collision.plane.n.k > 0.7f && (!count || layers[column][count - 1] - collision.point.z > TOPDOWN_LAYER_GAP))
				layers[column][count++] = (float)collision.point.z;
			from.z = collision.point.z - 0.02f;
		}
		layer_counts[column] = (unsigned char)count;
		with_hits += count > 0;
		/* (a roof: the structure a little over the top floor; the level's
		outside is solid to collision, so a roof is found from under it) */
		if (count)
		{
			real_point3d floor_point;
			real_vector3d up;

			floor_point.x = from.x;
			floor_point.y = from.y;
			floor_point.z = layers[column][0] + 0.3f;
			up.i = up.j = 0.f;
			up.k = TOPDOWN_ROOF_REACH;
			layered += collision_test_vector(FLAG(_collision_test_structure_bit), &floor_point, &up, NONE, &collision);
		}
	}
	if (!with_hits)
		return;
	forge_topdown.roofed = (real)layered >= TOPDOWN_ROOFED_SHARE * (real)with_hits;
	if (!forge_topdown.roofed)
	{
		platform_log("topdown: %s: open (%ld of %ld columns under a roof): drawn whole", forge_topdown.stem, layered, with_hits);
		return;
	}
	for (column = 0; column < TOPDOWN_COLUMNS * TOPDOWN_COLUMNS; column++)
	{
		short layer;

		for (layer = 0; layer < layer_counts[column]; layer++)
		{
			long bin = (long)((layers[column][layer] - bins_z0) * 4.f);

			if (bin >= 0 && bin < (long)NUMBEROF(bins))
			{
				bins[bin]++;
				total++;
			}
		}
	}
	/* (the floors: the fullest heights, each with what is near it taken
	out, while they hold enough) */
	forge_topdown.floor_count = 0;
	while (forge_topdown.floor_count < TOPDOWN_MOST_FLOORS)
	{
		long best = 0, bin, weight = 0;
		double sum = 0.0;

		for (bin = 1; bin < (long)NUMBEROF(bins); bin++)
		{
			if (bins[bin] > bins[best])
				best = bin;
		}
		for (bin = MAX(0, best - 2); bin <= MIN((long)NUMBEROF(bins) - 1, best + 2); bin++)
		{
			weight += bins[bin];
			sum += (double)bins[bin] * ((double)bin + 0.5);
		}
		if (!total || (real)weight < 0.08f * (real)total)
			break;
		forge_topdown.floors[forge_topdown.floor_count++] = bins_z0 + (real)(sum / (double)weight) / 4.f;
		for (bin = MAX(0, best - 6); bin <= MIN((long)NUMBEROF(bins) - 1, best + 6); bin++)
			bins[bin] = 0;
	}
	if (!forge_topdown.floor_count)
	{
		forge_topdown.floor_count = 1;
		forge_topdown.floors[0] = forge_topdown.ground;
	}
	/* (lowest first; the plain picture the fullest, the first found) */
	{
		real main_z = forge_topdown.floors[0];
		short a, b;

		for (a = 0; a < forge_topdown.floor_count; a++)
		{
			for (b = (short)(a + 1); b < forge_topdown.floor_count; b++)
			{
				if (forge_topdown.floors[b] < forge_topdown.floors[a])
				{
					real swap = forge_topdown.floors[a];

					forge_topdown.floors[a] = forge_topdown.floors[b];
					forge_topdown.floors[b] = swap;
				}
			}
		}
		/* (the plain picture: cut over the top floor, every floor's plan
		seen from above; the anchor on the fullest) */
		for (index = 0; index < forge_topdown.floor_count; index++)
		{
			if (forge_topdown.floors[index] == main_z)
				forge_topdown.anchor.z = main_z;
		}
		forge_topdown.main_floor = (short)(forge_topdown.floor_count - 1);
	}
	/* (the anchor: on the fullest floor, nearest the middle) */
	main_anchor_z = forge_topdown.anchor.z;
	for (column = 0; column < TOPDOWN_COLUMNS * TOPDOWN_COLUMNS; column++)
	{
		short layer;

		for (layer = 0; layer < layer_counts[column]; layer++)
		{
			real x = forge_topdown.center.x - half + 2.f * half * ((real)(column % TOPDOWN_COLUMNS) + 0.5f) / (real)TOPDOWN_COLUMNS;
			real y = forge_topdown.center.y - half + 2.f * half * ((real)(column / TOPDOWN_COLUMNS) + 0.5f) / (real)TOPDOWN_COLUMNS;
			real distance = (x - forge_topdown.center.x) * (x - forge_topdown.center.x) +
				(y - forge_topdown.center.y) * (y - forge_topdown.center.y);

			if ((real)fabs(layers[column][layer] - main_anchor_z) < 0.5f && distance < best_anchor)
			{
				best_anchor = distance;
				forge_topdown.anchor.x = x;
				forge_topdown.anchor.y = y;
				forge_topdown.anchor.z = layers[column][layer] + 0.5f;
			}
		}
	}
	/* (the level's inside: the floors a walk reaches from the anchor, one
	column to the next a step up or down at most, and the columns next to
	them, so the walls round them stay; rock outside the level, seen through
	its windows, isn't reached) */
	{
		static unsigned char reached[TOPDOWN_COLUMNS * TOPDOWN_COLUMNS][6];
		static long queue[TOPDOWN_COLUMNS * TOPDOWN_COLUMNS * 6];
		static unsigned char walked[TOPDOWN_COLUMNS * TOPDOWN_COLUMNS];
		long inside = 0, head = 0, tail = 0, seed, walked_count = 0;
		long sx = (long)((forge_topdown.anchor.x - (forge_topdown.center.x - half)) / (2.f * half) * (real)TOPDOWN_COLUMNS);
		long sy = (long)((forge_topdown.anchor.y - (forge_topdown.center.y - half)) / (2.f * half) * (real)TOPDOWN_COLUMNS);
		short layer;

		csmemset(reached, 0, sizeof(reached));
		csmemset(walked, 0, sizeof(walked));
		/* (from where players start, inside the level for sure; the anchor
		when none is over this bsp's floors) */
		{
			struct scenario *scenario = global_scenario_get();
			long players = scenario ? scenario->players.count : 0;
			long flags = scenario ? scenario->netgame_flags.count : 0;
			long items = scenario ? scenario->netgame_equipment.count : 0;
			long start, starts = players + flags + items;

			for (start = 0; start <= starts; start++)
			{
				real px = forge_topdown.anchor.x, py = forge_topdown.anchor.y, pz = forge_topdown.anchor.z - 0.5f;
				real_point3d const *position = NULL;

				/* (and every game type's spot and item, so that parts of the
				level a teleporter or a jump reaches are walked too) */
				if (start < players)
					position = &TAG_BLOCK_GET_ELEMENT(&scenario->players, start, struct player_starting_location)->position;
				else if (start < players + flags)
					position = &TAG_BLOCK_GET_ELEMENT(&scenario->netgame_flags, start - players, struct scenario_netgame_flag)->position;
				else if (start < starts)
					position = &TAG_BLOCK_GET_ELEMENT(&scenario->netgame_equipment, start - players - flags,
						struct scenario_netgame_equipment)->position;
				else if (tail)
					break;
				if (position)
				{
					px = position->x;
					py = position->y;
					pz = position->z;
				}
				sx = (long)((px - (forge_topdown.center.x - half)) / (2.f * half) * (real)TOPDOWN_COLUMNS);
				sy = (long)((py - (forge_topdown.center.y - half)) / (2.f * half) * (real)TOPDOWN_COLUMNS);
				if (sx < 0 || sy < 0 || sx >= TOPDOWN_COLUMNS || sy >= TOPDOWN_COLUMNS)
					continue;
				seed = sy * TOPDOWN_COLUMNS + sx;
				for (layer = 0; layer < layer_counts[seed]; layer++)
				{
					if (!reached[seed][layer] && layers[seed][layer] < pz + 1.5f && layers[seed][layer] > pz - 1.5f)
					{
						reached[seed][layer] = 1;
						queue[tail++] = seed * 6 + layer;
						break;
					}
				}
			}
		}
		while (head < tail)
		{
			long node = queue[head++], from = node / 6;
			long cx = from % TOPDOWN_COLUMNS, cy = from / TOPDOWN_COLUMNS;
			real z = layers[from][node % 6];
			short way;

			walked[from] = 1;
			for (way = 0; way < 4; way++)
			{
				long nx = cx + (way == 0) - (way == 1), ny = cy + (way == 2) - (way == 3), next;

				if (nx < 0 || ny < 0 || nx >= TOPDOWN_COLUMNS || ny >= TOPDOWN_COLUMNS)
					continue;
				next = ny * TOPDOWN_COLUMNS + nx;
				for (layer = 0; layer < layer_counts[next]; layer++)
				{
					if (!reached[next][layer] && (real)fabs(layers[next][layer] - z) <= TOPDOWN_INSIDE_STEP)
					{
						reached[next][layer] = 1;
						queue[tail++] = next * 6 + layer;
					}
				}
			}
		}
		for (seed = 0; seed < TOPDOWN_COLUMNS * TOPDOWN_COLUMNS; seed++)
			walked_count += walked[seed];
		for (column = 0; column < TOPDOWN_COLUMNS * TOPDOWN_COLUMNS; column++)
		{
			long cx = column % TOPDOWN_COLUMNS, cy = column / TOPDOWN_COLUMNS, nx, ny;
			unsigned char near = 0;

			for (ny = MAX(0, cy - 1); ny <= MIN(TOPDOWN_COLUMNS - 1, cy + 1) && !near; ny++)
			{
				for (nx = MAX(0, cx - 1); nx <= MIN(TOPDOWN_COLUMNS - 1, cx + 1) && !near; nx++)
					near = walked[ny * TOPDOWN_COLUMNS + nx];
			}
			forge_topdown.inside[column] = near;
			inside += near;
		}
		/* (kept whole when the walk found little of what has floors: the
		anchor on an island of its own) */
		forge_topdown.clipped = (real)walked_count >= 0.25f * (real)with_hits && inside < TOPDOWN_COLUMNS * TOPDOWN_COLUMNS;
		platform_log("topdown: %s: %ld of %ld columns with floors walked to, %ld inside the level%s", forge_topdown.stem, walked_count,
			with_hits, inside, forge_topdown.clipped ? ": the rest drawn as background" : ": drawn whole");
	}
	platform_log("topdown: %s: roofed (%ld of %ld columns under a roof): %d floors, the plain picture's at %.2f",
		forge_topdown.stem, layered, with_hits, (int)forge_topdown.floor_count, forge_topdown.floors[forge_topdown.main_floor]);
}

/* the camera's height over the ground: higher for a huge map, so that the
field of view stays narrow */
static real forge_topdown_height(
	void)
{
	return MAX(TOPDOWN_HEIGHT, forge_topdown.half * TOPDOWN_MARGIN * TOPDOWN_HEIGHT_HALVES);
}

/* the camera's place over the tile drawn now */
static void forge_topdown_camera_position(
	real_point3d *position)
{
	position->x = forge_topdown.tile_center.x + forge_topdown.offset.x;
	position->y = forge_topdown.tile_center.y + forge_topdown.offset.y;
	position->z = forge_topdown.ground + forge_topdown_height();
}

/* the near and far planes: a roofed map's cut just over the floor drawn
(all over it left out); the background's past everything */
static void forge_topdown_planes_set(
	void)
{
	struct structure_bsp *bsp = global_structure_bsp_get();
	real camera_z = forge_topdown.ground + forge_topdown_height();

	rasterizer_globals.near_clip_distance = forge_topdown.near_was;
	/* (the anchor's view as ever; from above, far enough for the ground) */
	rasterizer_globals.far_clip_distance = forge_topdown.state == _topdown_anchor ? forge_topdown.far_was :
		MAX(forge_topdown.far_was, forge_topdown_height() * 2.f);
	if (forge_topdown.state == _topdown_background_settle || forge_topdown.state == _topdown_background_wait)
	{
		real below = bsp ? camera_z - bsp->world_bounds.z0 + 50.f : forge_topdown_height() * 3.f;

		rasterizer_globals.near_clip_distance = below;
		rasterizer_globals.far_clip_distance = MAX(forge_topdown.far_was, below * 2.f);
	}
	else if (forge_topdown.roofed && forge_topdown.state != _topdown_anchor)
	{
		rasterizer_globals.near_clip_distance = camera_z - (forge_topdown.floors[forge_topdown.floor] + TOPDOWN_CUT);
		rasterizer_globals.far_clip_distance = MAX(forge_topdown.far_was, forge_topdown_height() * 3.f);
	}
}

/* the camera over the tile, looking straight down, north up (first
standing at the anchor) */
static void forge_topdown_camera_set(
	void)
{
	real_point3d position;
	real_vector3d forward, up;

	forge_topdown_planes_set();
	if (forge_topdown.state == _topdown_anchor)
	{
		position = forge_topdown.anchor;
		forward.i = 1.f;
		forward.j = 0.f;
		forward.k = 0.f;
		up.i = 0.f;
		up.j = 0.f;
		up.k = 1.f;
		scripted_camera_set_camera_point_absolute(&position, &forward, &up, 1.2f, 0);
		return;
	}
	forge_topdown_camera_position(&position);
	forward.i = 0.f;
	forward.j = 0.f;
	forward.k = -1.f;
	up.i = 0.f;
	up.j = 1.f;
	up.k = 0.f;
	scripted_camera_set_camera_point_absolute(&position, &forward, &up, forge_topdown.field_of_view, 0);
}

/* the fog drawn as it is now, at once */
static void forge_topdown_fog_restart(
	void)
{
	forge_environment_fog_restart();
}

/* a point's place on the last frame drawn (0 to 1 across and down its
view), at the height the picture is set straight at; FALSE when off it */
static boolean forge_topdown_on_frame(
	real x,
	real y,
	real_point2d *at)
{
	struct render_camera const *camera = &forge_topdown.seen_camera;
	real width = (real)(camera->viewport_bounds.x1 - camera->viewport_bounds.x0);
	real height = (real)(camera->viewport_bounds.y1 - camera->viewport_bounds.y0);
	real_point3d point;
	real_point2d screen;

	point.x = x;
	point.y = y;
	point.z = forge_topdown.roofed ? forge_topdown.floors[forge_topdown.floor] : forge_topdown.ground;
	if (width <= 0.f || height <= 0.f || !render_camera_world_to_screen(camera, &forge_topdown.seen_frustum, &point, &screen))
		return FALSE;
	at->x = (screen.x - (real)camera->viewport_bounds.x0) / width;
	at->y = (screen.y - (real)camera->viewport_bounds.y0) / height;
	return TRUE;
}

/* the picture's square's half side */
static real forge_topdown_square_half(
	void)
{
	return forge_topdown.half * TOPDOWN_MARGIN;
}

/* the anchor's cluster's visibility set put back */
static void forge_topdown_pvs_restore(
	void)
{
	if (forge_topdown.fog_cluster)
		forge_topdown.fog_cluster->fog_reference = forge_topdown.fog_reference_was;
	forge_topdown.fog_cluster = NULL;
	if (forge_topdown.pvs)
		csmemcpy(forge_topdown.pvs, forge_topdown.pvs_saved, (size_t)forge_topdown.pvs_bytes);
	forge_topdown.pvs = NULL;
}

/* the scenario's skies' indoor fog (drawn where no sky is seen) left out
while the picture is made (the outdoor fog is forge_outdoor_fog's), or put
back */
static void forge_topdown_indoor_fog(
	boolean off)
{
	struct scenario *scenario = global_scenario_get();
	short index;

	if (off && !forge_topdown.indoor_count && scenario)
	{
		for (index = 0; index < (short)scenario->sky_references.count && index < TOPDOWN_MOST_SKIES; index++)
		{
			struct tag_reference const *reference = TAG_BLOCK_GET_ELEMENT(&scenario->sky_references, index, struct tag_reference);
			struct sky *sky = reference->index != NONE ? sky_definition_get(reference->index) : NULL;

			forge_topdown.indoor_skies[index] = sky;
			if (sky)
			{
				/* (pushed far past the camera rather than none: a fog of no
				density makes the game draw nothing, "something is wrong with
				the fog") */
				forge_topdown.indoor_fog_was[index] = sky->indoor_fog;
				sky->indoor_fog.maximum_density = MIN(sky->indoor_fog.maximum_density, 0.99f);
				sky->indoor_fog.start_distance = 20000.f;
				sky->indoor_fog.opaque_distance = 40000.f;
			}
			forge_topdown.indoor_count = (short)(index + 1);
		}
	}
	else if (!off)
	{
		for (index = 0; index < forge_topdown.indoor_count; index++)
		{
			if (forge_topdown.indoor_skies[index])
			{
				forge_topdown.indoor_skies[index]->indoor_fog = forge_topdown.indoor_fog_was[index];
			}
		}
		forge_topdown.indoor_count = 0;
	}
	forge_topdown_fog_restart();
}

/* the camera put back where it was, the fog, the planes and the HUD as
they were */
static void forge_topdown_finish(
	char const *why)
{
	forge_topdown_indoor_fog(FALSE);
	forge_topdown_pvs_restore();
	rasterizer_globals.near_clip_distance = forge_topdown.near_was;
	rasterizer_globals.far_clip_distance = forge_topdown.far_was;
	if (forge_topdown.frame)
		free(forge_topdown.frame);
	forge_topdown.frame = NULL;
	if (forge_topdown.out)
		free(forge_topdown.out);
	forge_topdown.out = NULL;
	director_script_camera(FALSE);
	if (forge_topdown.flying)
		director_forge_camera(forge_globals.local_player_index, TRUE, &forge_topdown.camera_position, &forge_topdown.camera_forward);
	scripted_show_hud(TRUE);
	structures_use_pvs_for_vs = forge_topdown.pvs_was;
	forge_topdown.state = _topdown_idle;
	forge_topdown_fog_restart();
	if (why)
		platform_log("topdown: %s: %s", forge_topdown.stem, why);
}

/* the tile drawn now: its square, the camera's field of view for it */
static void forge_topdown_tile_start(
	void)
{
	short tiles = forge_topdown.tiles;
	real half = forge_topdown_square_half();
	short column = (short)(forge_topdown.tile % tiles), row = (short)(forge_topdown.tile / tiles);

	forge_topdown.tile_half = half / (real)tiles;
	forge_topdown.tile_center.x = forge_topdown.center.x - half + forge_topdown.tile_half * (real)(2 * column + 1);
	forge_topdown.tile_center.y = forge_topdown.center.y + half - forge_topdown.tile_half * (real)(2 * row + 1);
	if (forge_topdown.field_of_view <= 0.f)
		forge_topdown.field_of_view = 2.f * (real)atan(forge_topdown.tile_half * 1.04f / forge_topdown_height());
	forge_topdown.tries = 0;
	forge_topdown.frames = 0;
	forge_topdown.seen = FALSE;
	forge_topdown.state = _topdown_settle;
}

/* the bsp loaded made ready: its square, floors, anchor; the camera to its
anchor */
static boolean forge_topdown_bsp_start(
	void)
{
	forge_skirmish_grid.built = FALSE;
	forge_topdown_stem(forge_topdown.map, global_structure_bsp_index_get(), forge_topdown.stem, sizeof(forge_topdown.stem));
	if (!forge_topdown_frame(&forge_topdown.center, &forge_topdown.half, &forge_topdown.ground))
	{
		platform_log("topdown: %s: no ground found", forge_topdown.stem);
		return FALSE;
	}
	forge_topdown_floors();
	if (forge_topdown.out)
		free(forge_topdown.out);
	forge_topdown.out = malloc((size_t)forge_topdown.side_pixels * (size_t)forge_topdown.side_pixels * 4);
	if (!forge_topdown.out)
		return FALSE;
	forge_topdown.floor = 0;
	forge_topdown.field_of_view = 0.f;
	forge_topdown.offset.x = forge_topdown.offset.y = 0.f;
	forge_topdown.frames = 0;
	forge_topdown.seen = FALSE;
	forge_topdown_pvs_restore();
	structures_use_pvs_for_vs = forge_topdown.pvs_was;
	forge_topdown_indoor_fog(TRUE);
	forge_topdown.state = _topdown_anchor;
	forge_topdown_camera_set();
	platform_log("topdown: %s: over %.1f %.1f (ground %.1f), %.0f world units a side, %d pixels in %d tiles a side%s", forge_topdown.stem,
		forge_topdown.center.x, forge_topdown.center.y, forge_topdown.ground, forge_topdown_square_half() * 2.f,
		(int)forge_topdown.side_pixels, (int)forge_topdown.tiles, forge_topdown.roofed ? ", cut away over each floor" : "");
	return TRUE;
}

/* the picture started for the map loaded (every bsp of a campaign map's,
when every_bsp); FALSE when it can't be */
static boolean forge_topdown_start(
	boolean every_bsp,
	short pixels)
{
	char const *map = forge_skirmish_layout_map();
	struct scenario *scenario = global_scenario_get();

#ifndef HALO_CAPTURE
	platform_log("topdown: this build has no frame read back");
	return FALSE;
#endif
	if (forge_topdown_busy() || !map[0] || !forge_globals.game_active || game_connection() != _game_connection_local ||
		local_player_get_player_index(forge_globals.local_player_index) == NONE)
	{
		return FALSE;
	}
	snprintf(forge_topdown.map, sizeof(forge_topdown.map), "%s", map);
	forge_topdown.side_pixels = (short)PIN(pixels > 0 ? pixels : TOPDOWN_PIXELS, 256, TOPDOWN_MOST_PIXELS);
	forge_topdown.tiles = (short)((forge_topdown.side_pixels + TOPDOWN_TILE_PIXELS - 1) / TOPDOWN_TILE_PIXELS);
	forge_topdown.bsp_count = scenario ? (short)scenario->structure_bsp_references.count : 1;
	forge_topdown.every_bsp = every_bsp && forge_topdown.bsp_count > 1;
	forge_topdown.bsp_next = 0;
	/* (where the camera is, put back after: the monitor's and the
	commander's fly) */
	forge_topdown.flying = (forge_globals.active || forge_skirmish_commander()) &&
		forge_camera_get(&forge_topdown.camera_position, &forge_topdown.camera_forward);
	forge_topdown.near_was = rasterizer_globals.near_clip_distance;
	forge_topdown.far_was = rasterizer_globals.far_clip_distance;
	forge_topdown.pvs_was = structures_use_pvs_for_vs;
	forge_topdown.pvs = NULL;
	director_script_camera(TRUE);
	scripted_show_hud(FALSE);
	forge_topdown_fog_restart();
	snprintf(forge_topdown.stem, sizeof(forge_topdown.stem), "%s", map);
	if (forge_topdown.every_bsp)
	{
		/* (the first bsp loaded, then each in turn) */
		forge_topdown.state = _topdown_bsp_wait;
		forge_topdown.frames = 0;
		if (global_structure_bsp_index_get() != 0)
			scenario_switch_structure_bsp(0);
		forge_topdown.bsp_next = 1;
		return TRUE;
	}
	if (!forge_topdown_bsp_start())
	{
		forge_topdown_finish("not made");
		return FALSE;
	}
	return TRUE;
}

/* a pixel of the frame, by its place (bilinear); FALSE off it */
static boolean forge_topdown_sample(
	unsigned char const *rgba,
	long width,
	long height,
	real u,
	real v,
	unsigned char *out)
{
	real x = u * (real)width - 0.5f, y = v * (real)height - 0.5f;
	long x0 = (long)floor(x), y0 = (long)floor(y);
	real fx = x - (real)x0, fy = y - (real)y0;
	short channel;

	if (x0 < 0 || y0 < 0 || x0 + 1 >= width || y0 + 1 >= height)
	{
		out[0] = TOPDOWN_BACKGROUND_RED;
		out[1] = TOPDOWN_BACKGROUND_GREEN;
		out[2] = TOPDOWN_BACKGROUND_BLUE;
		out[3] = 255;
		return FALSE;
	}
	for (channel = 0; channel < 3; channel++)
	{
		unsigned char const *p = rgba + (y0 * width + x0) * 4 + channel;
		real top = p[0] + (p[4] - p[0]) * fx;
		real bottom = p[width * 4] + (p[width * 4 + 4] - p[width * 4]) * fx;

		out[channel] = (unsigned char)PIN(top + (bottom - top) * fy + 0.5f, 0.f, 255.f);
	}
	out[3] = 255;
	return TRUE;
}

/* the text beside the picture: its square, its floors, then the layout
played kept */
static void forge_topdown_text_write(
	char const *stem,
	real x0,
	real y0,
	real side,
	real ground)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
	static char old[FORGE_STORE_TEXT_MAXIMUM + 1];
	int used;
	char const *next = old;
	short index;

	used = snprintf(text, sizeof(text), "topdown %d\nmap %s\nsquare %.3f %.3f %.3f\nground %.3f\npixels %d\n", TOPDOWN_VERSION,
		forge_topdown.map, x0, y0, side, ground, (int)forge_topdown.side_pixels);
	if (forge_topdown.roofed)
	{
		used += snprintf(text + used, sizeof(text) - (size_t)used, "main %d\n", (int)forge_topdown.main_floor);
		for (index = 0; index < forge_topdown.floor_count; index++)
			used += snprintf(text + used, sizeof(text) - (size_t)used, "floor %d %.3f\n", (int)index, forge_topdown.floors[index]);
	}
	/* (the layout's lines kept) */
	if (forge_store_topdown_text_read(stem, old, sizeof(old)) > 0)
	{
		while (*next && used < (int)sizeof(text) - 1)
		{
			char const *end = strchr(next, '\n');
			int length = end ? (int)(end - next) : (int)strlen(next);

			if ((length > 6 && !strncmp(next, "point ", 6)) || (length > 5 && !strncmp(next, "base ", 5)))
				used += snprintf(text + used, sizeof(text) - (size_t)used, "%.*s\n", length, next);
			next += length + (end ? 1 : 0);
		}
	}
	forge_store_topdown_text_write(stem, text);
}

/* the frame's place of a point: from the three points' places */
static void forge_topdown_frame_place(
	real x,
	real y,
	real *u,
	real *v)
{
	real ex = (forge_topdown.at_east.x - forge_topdown.at_center.x) / forge_topdown.step;
	real ey = (forge_topdown.at_east.y - forge_topdown.at_center.y) / forge_topdown.step;
	real nx = (forge_topdown.at_north.x - forge_topdown.at_center.x) / forge_topdown.step;
	real ny = (forge_topdown.at_north.y - forge_topdown.at_center.y) / forge_topdown.step;
	real dx = x - forge_topdown.tile_center.x, dy = y - forge_topdown.tile_center.y;

	*u = forge_topdown.at_center.x + ex * dx + nx * dy;
	*v = forge_topdown.at_center.y + ey * dx + ny * dy;
}

/* the tile's part of the picture from the frame of the map and that of
its background: what is the same in both is background, in its one colour */
static void forge_topdown_tile_put(
	unsigned char const *background,
	long width,
	long height)
{
	real half = forge_topdown_square_half(), side = half * 2.f;
	real x0 = forge_topdown.center.x - half, y0 = forge_topdown.center.y - half;
	short tiles = forge_topdown.tiles, tile_pixels = (short)(forge_topdown.side_pixels / tiles);
	long first_column = (long)(forge_topdown.tile % tiles) * tile_pixels, first_row = (long)(forge_topdown.tile / tiles) * tile_pixels;
	long last_column = forge_topdown.tile % tiles == tiles - 1 ? forge_topdown.side_pixels : first_column + tile_pixels;
	long last_row = forge_topdown.tile / tiles == tiles - 1 ? forge_topdown.side_pixels : first_row + tile_pixels;
	long row, column;

	for (row = first_row; row < last_row; row++)
	{
		real y = y0 + side * (1.f - ((real)row + 0.5f) / (real)forge_topdown.side_pixels);

		for (column = first_column; column < last_column; column++)
		{
			real x = x0 + side * ((real)column + 0.5f) / (real)forge_topdown.side_pixels;
			unsigned char *out = forge_topdown.out + (row * forge_topdown.side_pixels + column) * 4;
			unsigned char behind[4];
			real u, v;

			if (forge_topdown.clipped)
			{
				long cx = (long)((real)TOPDOWN_COLUMNS * (x - x0) / side), cy = (long)((real)TOPDOWN_COLUMNS * (y - y0) / side);

				if (cx < 0 || cy < 0 || cx >= TOPDOWN_COLUMNS || cy >= TOPDOWN_COLUMNS ||
					!forge_topdown.inside[cy * TOPDOWN_COLUMNS + cx])
				{
					out[0] = TOPDOWN_BACKGROUND_RED;
					out[1] = TOPDOWN_BACKGROUND_GREEN;
					out[2] = TOPDOWN_BACKGROUND_BLUE;
					out[3] = 255;
					continue;
				}
			}
			forge_topdown_frame_place(x, y, &u, &v);
			if (forge_topdown_sample(forge_topdown.frame, forge_topdown.frame_width, forge_topdown.frame_height, u, v, out) &&
				(!background || (forge_topdown_sample(background, width, height, u, v, behind) &&
				ABS((int)out[0] - (int)behind[0]) + ABS((int)out[1] - (int)behind[1]) + ABS((int)out[2] - (int)behind[2]) <= 24)))
			{
				if (background)
				{
					out[0] = TOPDOWN_BACKGROUND_RED;
					out[1] = TOPDOWN_BACKGROUND_GREEN;
					out[2] = TOPDOWN_BACKGROUND_BLUE;
				}
			}
		}
	}
}

/* a floor's picture saved (the plain one's too, when it is the main floor
or the map has one) */
static boolean forge_topdown_save(
	void)
{
	real half = forge_topdown_square_half();
	real x0 = forge_topdown.center.x - half, y0 = forge_topdown.center.y - half, side = half * 2.f;
	char name[FORGE_FILE_MAP_NAME_SIZE + 8];
	boolean saved = TRUE;

	/* (a picture with nothing of the map in it isn't kept: a10's bsps, drawn
black from above - not understood yet, 2026-12-03) */
	{
		long pixel, count = (long)forge_topdown.side_pixels * forge_topdown.side_pixels, map_pixels = 0;

		for (pixel = 0; pixel < count; pixel++)
		{
			unsigned char const *p = forge_topdown.out + pixel * 4;

			map_pixels += p[0] + p[1] + p[2] > TOPDOWN_BACKGROUND_RED + TOPDOWN_BACKGROUND_GREEN + TOPDOWN_BACKGROUND_BLUE + 24;
		}
		if (map_pixels < count / 200)
		{
			platform_log("topdown: %s: floor %d: nothing of the map drawn: not saved", forge_topdown.stem, (int)forge_topdown.floor);
			return FALSE;
		}
	}
	if (forge_topdown.roofed && forge_topdown.floor_count > 1)
	{
		snprintf(name, sizeof(name), "%s_floor%d", forge_topdown.stem, (int)forge_topdown.floor);
		saved = forge_store_topdown_write(name, forge_topdown.out, forge_topdown.side_pixels, forge_topdown.side_pixels);
		if (saved)
			forge_topdown_text_write(name, x0, y0, side, forge_topdown.floors[forge_topdown.floor]);
	}
	if (forge_topdown.floor == forge_topdown.main_floor)
	{
		saved = forge_store_topdown_write(forge_topdown.stem, forge_topdown.out, forge_topdown.side_pixels, forge_topdown.side_pixels) && saved;
		if (saved)
			forge_topdown_text_write(forge_topdown.stem, x0, y0, side, forge_topdown.roofed ?
				forge_topdown.floors[forge_topdown.main_floor] : forge_topdown.ground);
	}
	/* (shown again from the file) */
	forge_topdown.shown_map[0] = 0;
	platform_log("topdown: %s: floor %d of %d %s, %.1f %.1f to %.1f %.1f (%.3f world units a pixel)", forge_topdown.stem,
		(int)forge_topdown.floor, (int)forge_topdown.floor_count, saved ? "saved" : "not saved", x0, y0, x0 + side, y0 + side,
		side / (real)forge_topdown.side_pixels);
	return saved;
}

/* the frame asked for (none left over) */
static void forge_topdown_ask_frame(
	void)
{
#ifdef HALO_CAPTURE
	unsigned char *stale;
	long width, height;

	if (capture_pixels_take(&stale, &width, &height))
		capture_pixels_free(stale);
	capture_request_pixels();
#endif
	forge_topdown.asked_at = system_milliseconds();
}

/* the frame read back, copied to the game's memory; FALSE not yet */
static boolean forge_topdown_take_frame(
	unsigned char **copy,
	long *width,
	long *height)
{
#ifdef HALO_CAPTURE
	unsigned char *rgba;

	if (capture_pixels_take(&rgba, width, height))
	{
		*copy = malloc((size_t)*width * (size_t)*height * 4);
		if (*copy)
			csmemcpy(*copy, rgba, (size_t)*width * (size_t)*height * 4);
		capture_pixels_free(rgba);
		return *copy != NULL;
	}
#endif
	return FALSE;
}

/* after a floor's picture: the next floor's, the next bsp's, or done */
static void forge_topdown_next(
	void)
{
	if (++forge_topdown.floor < (forge_topdown.roofed ? forge_topdown.floor_count : 1))
	{
		forge_topdown.tile = 0;
		forge_topdown_tile_start();
		return;
	}
	if (forge_topdown.all)
		forge_topdown.all_made++;
	forge_topdown_pvs_restore();
	if (forge_topdown.every_bsp && forge_topdown.bsp_next < forge_topdown.bsp_count)
	{
		platform_log("topdown: %s: bsp %d next", forge_topdown.map, (int)forge_topdown.bsp_next);
		forge_topdown_indoor_fog(FALSE);
		structures_use_pvs_for_vs = forge_topdown.pvs_was;
		scenario_switch_structure_bsp(forge_topdown.bsp_next++);
		forge_topdown.frames = 0;
		forge_topdown.state = _topdown_bsp_wait;
		return;
	}
	forge_topdown_finish("made");
}

/* (forge_update, each frame) the picture's steps */
static void forge_topdown_update(
	void)
{
	if (!forge_globals.game_active || game_connection() != _game_connection_local)
	{
		if (forge_topdown_busy())
			forge_topdown_finish("the game ended");
		return;
	}
	switch (forge_topdown.state)
	{
	case _topdown_idle:
		if ((forge_topdown.all || !forge_topdown.automatic_done) && game_in_progress() &&
			game_time_get() > TOPDOWN_AUTOMATIC_DELAY_TICKS && !forge_globals.game_requested &&
			(forge_globals.active || forge_skirmish.active) && !forge_menu_game_open())
		{
			char const *map = forge_skirmish_layout_map();
			char stem[FORGE_FILE_MAP_NAME_SIZE];

			forge_topdown.automatic_done = TRUE;
			forge_topdown_stem(map, global_structure_bsp_index_get(), stem, sizeof(stem));
			if (forge_topdown.all)
				forge_topdown_start(TRUE, forge_topdown.all_pixels);
			else if (map[0] && !forge_store_topdown_exists(stem))
				forge_topdown_start(FALSE, TOPDOWN_PIXELS);
		}
		break;
	case _topdown_bsp_wait:
		/* (a campaign map's next bsp loading) */
		if (++forge_topdown.frames < TOPDOWN_BSP_FRAMES)
			break;
		if (!forge_topdown_bsp_start())
			forge_topdown_next();
		break;
	case _topdown_anchor:
		forge_topdown_camera_set();
		if (forge_topdown.frames > TOPDOWN_MOST_SETTLE_FRAMES)
		{
			forge_topdown_finish("the frame was never drawn");
			break;
		}
		if (++forge_topdown.frames < TOPDOWN_ANCHOR_FRAMES || !forge_topdown.seen)
			break;
		/* (the cluster it stands in sees every other while the picture is
		made: its visibility set all set, put back after) */
		{
			struct structure_bsp *bsp = global_structure_bsp_get();

			/* (only a set the map has: not the engine's empty one) */
			if (bsp && forge_topdown.seen_cluster >= 0 && forge_topdown.seen_cluster < bsp->clusters.count &&
				bsp->clusters.count <= MAXIMUM_CLUSTERS_PER_STRUCTURE &&
				(forge_topdown.seen_cluster + 1) * (long)BIT_VECTOR_SIZE_IN_BYTES(bsp->clusters.count) <= bsp->cluster_data.size)
			{
				unsigned long *pvs = structure_bsp_get_cluster_pvs(bsp, (short)forge_topdown.seen_cluster);

				if (pvs)
				{
					/* (the visibility sets alone, from here: with a cluster
					the camera is in, never none, which has no set) */
					structures_use_pvs_for_vs = TRUE;
					/* (and no fog plane: its fog fills the frame from up here) */
					forge_topdown.fog_cluster = TAG_BLOCK_GET_ELEMENT(&bsp->clusters, (short)forge_topdown.seen_cluster,
						struct structure_cluster);
					forge_topdown.fog_reference_was = forge_topdown.fog_cluster->fog_reference;
					forge_topdown.fog_cluster->fog_reference = NONE;
					forge_topdown.pvs_bytes = (long)BIT_VECTOR_SIZE_IN_BYTES(bsp->clusters.count);
					forge_topdown.pvs_bytes = MIN(forge_topdown.pvs_bytes, (long)sizeof(forge_topdown.pvs_saved));
					csmemcpy(forge_topdown.pvs_saved, pvs, (size_t)forge_topdown.pvs_bytes);
					csmemset(pvs, 0xFF, (size_t)forge_topdown.pvs_bytes);
					forge_topdown.pvs = pvs;
				}
			}
			if (!forge_topdown.pvs)
				platform_log("topdown: %s: the anchor is in no cluster: only what it sees is drawn", forge_topdown.stem);
		}
		forge_topdown.tile = 0;
		forge_topdown_tile_start();
		forge_topdown_camera_set();
		break;
	case _topdown_settle:
		forge_topdown_camera_set();
		if (forge_topdown.frames > TOPDOWN_MOST_SETTLE_FRAMES)
		{
			forge_topdown_finish("the frame was never drawn");
			break;
		}
		if (++forge_topdown.frames < TOPDOWN_SETTLE_FRAMES || !forge_topdown.seen)
			break;
		/* (where the tile fell on the last frame) */
		forge_topdown.step = forge_topdown.tile_half * 0.5f;
		if (!forge_topdown_on_frame(forge_topdown.tile_center.x, forge_topdown.tile_center.y, &forge_topdown.at_center) ||
			!forge_topdown_on_frame(forge_topdown.tile_center.x + forge_topdown.step, forge_topdown.tile_center.y,
				&forge_topdown.at_east) ||
			!forge_topdown_on_frame(forge_topdown.tile_center.x, forge_topdown.tile_center.y + forge_topdown.step,
				&forge_topdown.at_north))
		{
			forge_topdown_finish("the ground isn't on the frame");
			break;
		}
		/* (the tile's top and bottom on it: the field of view set again
		when they aren't, or when it shows far more; then the tile moved to
		the frame's right) */
		{
			real per_unit_down = (real)fabs(forge_topdown.at_north.y - forge_topdown.at_center.y) / forge_topdown.step;
			real per_unit_across = (real)fabs(forge_topdown.at_east.x - forge_topdown.at_center.x) / forge_topdown.step;
			real reach = per_unit_down * forge_topdown.tile_half;
			real across = per_unit_across * forge_topdown.tile_half;
			real target = MAX(0.5f, 1.f - across - 0.01f);

			if ((reach > 0.495f || reach < 0.42f) && ++forge_topdown.tries < TOPDOWN_MOST_TRIES)
			{
				real tangent_now = (real)tan(forge_topdown.field_of_view * 0.5f);

				forge_topdown.field_of_view = 2.f * (real)atan(tangent_now * reach / 0.47f);
				forge_topdown.field_of_view = PIN(forge_topdown.field_of_view, 0.01f, 1.5f);
				forge_topdown.frames = 0;
				forge_topdown.seen = FALSE;
				break;
			}
			if (((real)fabs(forge_topdown.at_center.x - target) > 0.004f || (real)fabs(forge_topdown.at_center.y - 0.5f) > 0.004f) &&
				per_unit_across > 0.f && ++forge_topdown.tries < TOPDOWN_MOST_TRIES)
			{
				/* (the camera east moves the ground west on the frame) */
				real ex = (forge_topdown.at_east.x - forge_topdown.at_center.x) / forge_topdown.step;
				real ey = (forge_topdown.at_east.y - forge_topdown.at_center.y) / forge_topdown.step;
				real nx = (forge_topdown.at_north.x - forge_topdown.at_center.x) / forge_topdown.step;
				real ny = (forge_topdown.at_north.y - forge_topdown.at_center.y) / forge_topdown.step;
				real du = forge_topdown.at_center.x - target, dv = forge_topdown.at_center.y - 0.5f;
				real determinant = ex * ny - nx * ey;

				if (determinant != 0.f)
				{
					forge_topdown.offset.x += (du * ny - nx * dv) / determinant;
					forge_topdown.offset.y += (ex * dv - du * ey) / determinant;
				}
				forge_topdown.frames = 0;
				forge_topdown.seen = FALSE;
				break;
			}
		}
		if (!forge_topdown.tile)
		{
			platform_log("topdown: %s: the frame's camera: near %.1f far %.1f, cluster %ld (%d drawn of %ld, %d surfaces), planar fog %d (%.1f)", forge_topdown.stem,
				forge_topdown.seen_camera.z_near, forge_topdown.seen_camera.z_far, forge_topdown.seen_cluster,
				(int)forge_topdown.seen_rendered, global_structure_bsp_get() ? global_structure_bsp_get()->clusters.count : 0L,
				(int)forge_topdown.seen_surfaces, (int)render.fog.planar_mode, render.fog.planar_maximum_distance);
		}
		forge_topdown_ask_frame();
		forge_topdown.state = _topdown_wait;
		break;
	case _topdown_wait:
		forge_topdown_camera_set();
		if (forge_topdown.frame)
			free(forge_topdown.frame);
		forge_topdown.frame = NULL;
		if (forge_topdown_take_frame(&forge_topdown.frame, &forge_topdown.frame_width, &forge_topdown.frame_height))
		{
			/* (then the same frame with nothing of the map in it: the
			background, to tell from the map) */
			forge_topdown.state = _topdown_background_settle;
			forge_topdown.frames = 0;
			forge_topdown_camera_set();
			break;
		}
		if (system_milliseconds() - forge_topdown.asked_at > TOPDOWN_WAIT_MILLISECONDS)
			forge_topdown_finish("the frame wasn't read back");
		break;
	case _topdown_background_settle:
		forge_topdown_camera_set();
		if (++forge_topdown.frames < TOPDOWN_BACKGROUND_FRAMES)
			break;
		forge_topdown_ask_frame();
		forge_topdown.state = _topdown_background_wait;
		break;
	case _topdown_background_wait:
		forge_topdown_camera_set();
		{
			unsigned char *background = NULL;
			long width, height;

			if (forge_topdown_take_frame(&background, &width, &height))
			{
				forge_topdown_tile_put(width == forge_topdown.frame_width && height == forge_topdown.frame_height ? background : NULL,
					width, height);
				if (background)
					free(background);
				if (forge_topdown.frame)
					free(forge_topdown.frame);
				forge_topdown.frame = NULL;
				if (++forge_topdown.tile < forge_topdown.tiles * forge_topdown.tiles)
				{
					forge_topdown_tile_start();
					forge_topdown_camera_set();
					break;
				}
				forge_topdown_save();
				forge_topdown_next();
				break;
			}
		}
		if (system_milliseconds() - forge_topdown.asked_at > TOPDOWN_WAIT_MILLISECONDS)
			forge_topdown_finish("the frame wasn't read back");
		break;
	}
	/* (all: the next map's Forge game once this one's is made) */
	if (forge_topdown.all && forge_topdown.state == _topdown_idle && forge_topdown.automatic_done && !forge_globals.game_requested)
	{
		char why[160];

		if (forge_topdown.all_next >= forge_map_count())
		{
			forge_topdown.all = FALSE;
			platform_log("topdown: every map's done (%d bsps made)", (int)forge_topdown.all_made);
			forge_skirmish_notice("Map pictures made: %d", (int)forge_topdown.all_made);
			return;
		}
		platform_log("topdown: next, %s", forge_map_short(forge_topdown.all_next));
		if (!forge_game_start(forge_topdown.all_next++, NULL, why, sizeof(why)))
			platform_log("topdown: %s", why);
	}
}

/* "forge skirmish topdown [all] [pixels]" */
static boolean forge_topdown_command(
	char const *rest)
{
	char why[160], word[16];
	char const *at = rest;
	boolean all = FALSE;
	short pixels = TOPDOWN_PIXELS;

	short first = 0;

	while (forge_word(&at, word, sizeof(word)))
	{
		if (!strcmp(word, "all"))
			all = TRUE;
		else if (all && forge_map_of_word(word) != NONE)
			first = forge_map_of_word(word);
		else if (atoi(word) >= 256)
			pixels = (short)MIN(atoi(word), TOPDOWN_MOST_PIXELS);
		else
		{
			console_warning("forge skirmish topdown [all [first map]] [pixels]");
			return FALSE;
		}
	}
	if (all)
	{
		forge_topdown.all = TRUE;
		forge_topdown.all_next = first;
		forge_topdown.all_made = 0;
		forge_topdown.all_pixels = pixels;
		if (!forge_map_count())
		{
			forge_topdown.all = FALSE;
			console_warning("no maps");
			return FALSE;
		}
		platform_log("topdown: every map's picture (%d pixels), from %s", (int)pixels, forge_map_short(first));
		if (!forge_game_start(forge_topdown.all_next++, NULL, why, sizeof(why)))
			platform_log("topdown: %s", why);
		return TRUE;
	}
	if (!forge_topdown_start(TRUE, pixels))
	{
		console_warning("topdown: only in a Forge or Skirmish game, once it has started");
		return FALSE;
	}
	return TRUE;
}

/* ---------- public code */

boolean forge_topdown_hiding(
	void)
{
	return forge_topdown_busy();
}

/* (forge_map_loaded) a new game: its own picture tried once */
static void forge_topdown_map_loaded(
	void)
{
	if (forge_topdown_busy())
		forge_topdown_finish("the map changed");
	forge_topdown.automatic_done = FALSE;
	/* (the squads' map is the last map's: made again for this one) */
	forge_skirmish_grid.built = FALSE;
}

static struct sky_atmospheric_fog const *forge_topdown_fog(
	void)
{
	return &forge_topdown_no_fog;
}

/* ---- the picture shown */

/* the map's picture read (once a map), and its square; FALSE for none */
static boolean forge_topdown_shown(
	char const *map)
{
	if (!map || !map[0])
		return FALSE;
	if (strcmp(forge_topdown.shown_map, map))
	{
		static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
		char const *line;
		float x0, y0, side;

		forge_store_topdown_free(forge_topdown.pixels);
		forge_topdown.pixels = NULL;
		forge_topdown.turned_valid = FALSE;
		snprintf(forge_topdown.shown_map, sizeof(forge_topdown.shown_map), "%s", map);
		if (forge_store_topdown_text_read(map, text, sizeof(text)) < 0)
			return FALSE;
		line = strstr(text, "\nsquare ");
		if (!line || sscanf(line + 1, "square %f %f %f", &x0, &y0, &side) != 3 || !(side > 1.f))
			return FALSE;
		forge_topdown.pixels = forge_store_topdown_read(map, &forge_topdown.width, &forge_topdown.height);
		if (!forge_topdown.pixels)
			return FALSE;
		forge_topdown.x0 = x0;
		forge_topdown.y0 = y0;
		forge_topdown.side = side;
		forge_topdown.serial_next++;
		platform_log("topdown: %s: picture read (%dx%d)", map, forge_topdown.width, forge_topdown.height);
	}
	return forge_topdown.pixels != NULL;
}

/* the game's picture's file: the map's (its bsp's), on a roofed map with
floors the floor nearest the commander's camera (the Spartan's in first
person) */
static char const *forge_topdown_game_picture(
	void)
{
	static char stem[FORGE_FILE_MAP_NAME_SIZE], floors_of[FORGE_FILE_MAP_NAME_SIZE], name[FORGE_FILE_MAP_NAME_SIZE + 8];
	static short floor_count;
	static real floors[TOPDOWN_MOST_FLOORS];
	char const *map = forge_skirmish_layout_map();
	real z = forge_skirmish.focus.z, best = REAL_MAX;
	short index, nearest = 0;

	if (!map[0])
		return "";
	forge_topdown_stem(map, global_structure_bsp_index_get(), stem, sizeof(stem));
	if (strcmp(floors_of, stem))
	{
		static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
		char const *line;

		snprintf(floors_of, sizeof(floors_of), "%s", stem);
		floor_count = 0;
		if (forge_store_topdown_text_read(stem, text, sizeof(text)) >= 0)
		{
			for (line = text; line && *line && floor_count < TOPDOWN_MOST_FLOORS; line = strchr(line, '\n') ? strchr(line, '\n') + 1 : NULL)
			{
				int floor_index;
				float floor_z;

				if (sscanf(line, "floor %d %f", &floor_index, &floor_z) == 2 && floor_index == floor_count)
					floors[floor_count++] = floor_z;
			}
		}
	}
	if (floor_count < 2)
		return stem;
	if (!forge_skirmish_commander())
	{
		long unit_index = forge_skirmish_player_unit();
		real_point3d origin;

		if (unit_index != NONE && object_try_and_get(unit_index))
		{
			object_get_origin(unit_index, &origin);
			z = origin.z;
		}
	}
	for (index = 0; index < floor_count; index++)
	{
		/* (a floor counts from a little under it: standing on it) */
		real distance = (real)fabs(z - floors[index] - 0.3f);

		if (distance < best)
		{
			best = distance;
			nearest = index;
		}
	}
	snprintf(name, sizeof(name), "%s_floor%d", stem, (int)nearest);
	return name;
}

/* the picture turned as the minimap is (forge_skirmish_from_minimap): its
pixels, side and serial; NULL for none */
static unsigned char const *forge_topdown_turned(
	int *side,
	int *serial)
{
	real_point2d center;
	real half;
	int row, column;

	if (!forge_topdown_shown(forge_topdown_game_picture()) || !forge_skirmish_minimap_frame(&center, &half))
		return NULL;
	if (!forge_topdown.turned_valid || (real)fabs(forge_topdown.turned_yaw - forge_skirmish.yaw) > 0.003f ||
		forge_topdown.turned_cx != center.x || forge_topdown.turned_cy != center.y || forge_topdown.turned_half != half)
	{
		real cosine_yaw = cosine(forge_skirmish.yaw), sine_yaw = sine(forge_skirmish.yaw);

		for (row = 0; row < TOPDOWN_TURNED_PIXELS; row++)
		{
			real ahead = (0.5f - ((real)row + 0.5f) / (real)TOPDOWN_TURNED_PIXELS) * 2.f * half;

			for (column = 0; column < TOPDOWN_TURNED_PIXELS; column++)
			{
				real across = (((real)column + 0.5f) / (real)TOPDOWN_TURNED_PIXELS - 0.5f) * 2.f * half;
				real x = center.x + across * sine_yaw + ahead * cosine_yaw;
				real y = center.y - across * cosine_yaw + ahead * sine_yaw;

				forge_topdown_sample(forge_topdown.pixels, forge_topdown.width, forge_topdown.height,
					(x - forge_topdown.x0) / forge_topdown.side, 1.f - (y - forge_topdown.y0) / forge_topdown.side,
					forge_topdown.turned + (row * TOPDOWN_TURNED_PIXELS + column) * 4);
			}
		}
		forge_topdown.turned_valid = TRUE;
		forge_topdown.turned_yaw = forge_skirmish.yaw;
		forge_topdown.turned_cx = center.x;
		forge_topdown.turned_cy = center.y;
		forge_topdown.turned_half = half;
		forge_topdown.turned_serial = 0x70D00000 + (++forge_topdown.serial_next & 0xFFFFF);
	}
	*side = TOPDOWN_TURNED_PIXELS;
	*serial = forge_topdown.turned_serial;
	return forge_topdown.turned;
}

/* ---- the layout kept, and the lobby's preview */

/* (a Skirmish game's armies and points placed) the layout played written
beside the map's picture: its points and bases, for the lobby's preview */
static void forge_topdown_layout_keep(
	void)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
	static char old[FORGE_STORE_TEXT_MAXIMUM + 1];
	char const *map = forge_skirmish_layout_map();
	char stem[FORGE_FILE_MAP_NAME_SIZE];
	char const *next = old;
	int used = 0;
	short index;

	if (!map[0] || !forge_skirmish.active)
		return;
	/* (beside the picture of the bsp played: a campaign mission's is
	<map>_bsp<N>) */
	forge_topdown_stem(map, global_structure_bsp_index_get(), stem, sizeof(stem));
	/* (its picture's lines kept) */
	if (forge_store_topdown_text_read(stem, old, sizeof(old)) > 0)
	{
		while (*next && used < (int)sizeof(text) - 1)
		{
			char const *end = strchr(next, '\n');
			int length = end ? (int)(end - next) : (int)strlen(next);

			if (!(length > 6 && !strncmp(next, "point ", 6)) && !(length > 5 && !strncmp(next, "base ", 5)) && length > 0)
				used += snprintf(text + used, sizeof(text) - (size_t)used, "%.*s\n", length, next);
			next += length + (end ? 1 : 0);
		}
	}
	else
	{
		used = snprintf(text, sizeof(text), "topdown %d\nmap %s\n", TOPDOWN_VERSION, map);
	}
	for (index = 0; index < forge_skirmish.point_count && used < (int)sizeof(text) - 1; index++)
	{
		struct skirmish_point const *point = &forge_skirmish.points[index];

		used += snprintf(text + used, sizeof(text) - (size_t)used, "point %c %.3f %.3f %.3f %.1f\n", (char)('A' + index),
			point->position.x, point->position.y, point->position.z, point->radius);
	}
	for (index = 0; index < NUMBER_OF_SKIRMISH_SIDES && used < (int)sizeof(text) - 1; index++)
	{
		used += snprintf(text + used, sizeof(text) - (size_t)used, "base %s %.3f %.3f %.3f\n",
			skirmish_layout_side_words[index], forge_skirmish.bases[index].x, forge_skirmish.bases[index].y,
			forge_skirmish.bases[index].z);
	}
	if (used < (int)sizeof(text))
		forge_store_topdown_text_write(stem, text);
}

/* a map's picture's name for the lobby: the map's, else its first bsp's (a
campaign mission's, where its Skirmish is played) */
static char const *forge_topdown_lobby_stem(
	char const *map)
{
	static char stem[FORGE_FILE_MAP_NAME_SIZE];

	snprintf(stem, sizeof(stem), "%s_bsp0", map);
	if (!forge_store_topdown_exists(map) && forge_store_topdown_exists(stem))
		return stem;
	return map;
}

/* a layout's points and bases read from text ("point L x y z ...", "base
player|enemy x y z ..."): how many points */
static short forge_topdown_layout_parse(
	char const *text,
	real_point2d *points,
	char *letters,
	real_point2d *bases,
	boolean *bases_found)
{
	char const *next = text;
	short count = 0;

	while (next && *next)
	{
		char const *end = strchr(next, '\n');
		char line[160], which[16];
		int length = end ? (int)(end - next) : (int)strlen(next);
		float x, y;

		snprintf(line, sizeof(line), "%.*s", MIN(length, (int)sizeof(line) - 1), next);
		next = end ? end + 1 : NULL;
		if (sscanf(line, "point %15s %f %f", which, &x, &y) == 3 && which[0] >= 'A' &&
			which[0] < 'A' + FORGE_SKIRMISH_MAXIMUM_POINTS && count < FORGE_SKIRMISH_MAXIMUM_POINTS)
		{
			points[count].x = x;
			points[count].y = y;
			letters[count++] = which[0];
		}
		else if (sscanf(line, "base %15s %f %f", which, &x, &y) == 3)
		{
			short side = !strcmp(which, "player") ? 0 : !strcmp(which, "enemy") ? 1 : NONE;

			if (side != NONE)
			{
				bases[side].x = x;
				bases[side].y = y;
				bases_found[side] = TRUE;
			}
		}
	}
	return count;
}

#define TOPDOWN_PREVIEW_PIXELS 384

static struct
{
	boolean valid;
	short map_index;
	struct forge_skirmish_preview preview;
	unsigned char pixels[TOPDOWN_PREVIEW_PIXELS * TOPDOWN_PREVIEW_PIXELS * 4];
	/* each map's saved Skirmish layout: 0 not looked, 1 none, 2 saved; its
	points */
	unsigned char saved[NUMBEROF(forge_maps)];
	short saved_points[NUMBEROF(forge_maps)];
	int serial;
} forge_topdown_lobby;

void forge_skirmish_lobby_refresh(
	void)
{
	forge_topdown_lobby.valid = FALSE;
	csmemset(forge_topdown_lobby.saved, 0, sizeof(forge_topdown_lobby.saved));
	/* (a picture made since: read again) */
	forge_topdown.shown_map[0] = 0;
}

boolean forge_skirmish_layout_saved(
	short map_index)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];

	if (map_index < 0 || map_index >= forge_map_count() || map_index >= (short)NUMBEROF(forge_maps))
		return FALSE;
	if (!forge_topdown_lobby.saved[map_index])
	{
		real_point2d points[FORGE_SKIRMISH_MAXIMUM_POINTS], bases[2];
		char letters[FORGE_SKIRMISH_MAXIMUM_POINTS];
		boolean found[2] = { FALSE, FALSE };
		boolean saved = forge_store_text_read(forge_map_short(map_index), SKIRMISH_LAYOUT_FILE, text, sizeof(text)) >= 0;

		forge_topdown_lobby.saved[map_index] = saved ? 2 : 1;
		forge_topdown_lobby.saved_points[map_index] = saved ? forge_topdown_layout_parse(text, points, letters, bases, found) : 0;
	}
	return forge_topdown_lobby.saved[map_index] == 2;
}

short forge_skirmish_layout_source(
	short map_index)
{
	char const *map = map_index != NONE ? forge_map_short(map_index) : "";
	short entry;

	if (forge_skirmish_layout_saved(map_index))
		return FORGE_SKIRMISH_PREVIEW_SAVED;
	if (map[0] && forge_skirmish_layout_builtin(map))
		return FORGE_SKIRMISH_PREVIEW_BUILT_IN;
	for (entry = 0; entry < (short)NUMBEROF(skirmish_map_points); entry++)
	{
		if (!_stricmp(skirmish_map_points[entry].map, map))
			return FORGE_SKIRMISH_PREVIEW_BUILT_IN;
	}
	return FORGE_SKIRMISH_PREVIEW_NONE;
}

short forge_skirmish_auto_points(
	short map_index)
{
	char const *map = map_index != NONE ? forge_map_short(map_index) : "";
	short entry;

	if (forge_skirmish_layout_saved(map_index) && forge_topdown_lobby.saved_points[map_index] > 0)
		return forge_topdown_lobby.saved_points[map_index];
	if (map[0] && forge_skirmish_layout_builtin(map))
	{
		real_point2d points[FORGE_SKIRMISH_MAXIMUM_POINTS], bases[2];
		char letters[FORGE_SKIRMISH_MAXIMUM_POINTS];
		boolean found[2] = { FALSE, FALSE };
		short count = forge_topdown_layout_parse(forge_skirmish_layout_builtin(map), points, letters, bases, found);

		if (count > 0)
			return count;
	}
	for (entry = 0; entry < (short)NUMBEROF(skirmish_map_points); entry++)
	{
		if (!_stricmp(skirmish_map_points[entry].map, map))
			return skirmish_map_points[entry].count;
	}
	return 3;
}

boolean forge_skirmish_preview_get(
	short map_index,
	struct forge_skirmish_preview *preview)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];

	csmemset(preview, 0, sizeof(*preview));
	if (map_index < 0 || map_index >= forge_map_count() || !forge_skirmish_map_playable(map_index))
		return FALSE;
	if (!forge_topdown_lobby.valid || forge_topdown_lobby.map_index != map_index)
	{
		struct forge_skirmish_preview *made = &forge_topdown_lobby.preview;
		char const *map = forge_map_short(map_index);
		char const *stem = forge_topdown_lobby_stem(map);
		real_point2d points[FORGE_SKIRMISH_MAXIMUM_POINTS], bases[2];
		char letters[FORGE_SKIRMISH_MAXIMUM_POINTS];
		boolean found[2] = { FALSE, FALSE };
		short count = 0, index, entry;
		real inner_half, cx, cy;

		csmemset(made, 0, sizeof(*made));
		forge_topdown_lobby.valid = TRUE;
		forge_topdown_lobby.map_index = map_index;
		/* (the picture: the minimap's square of it, the middle) */
		if (forge_topdown_shown(stem))
		{
			int row, column;

			inner_half = forge_topdown.side * 0.5f / TOPDOWN_MARGIN;
			cx = forge_topdown.x0 + forge_topdown.side * 0.5f;
			cy = forge_topdown.y0 + forge_topdown.side * 0.5f;
			for (row = 0; row < TOPDOWN_PREVIEW_PIXELS; row++)
			{
				for (column = 0; column < TOPDOWN_PREVIEW_PIXELS; column++)
				{
					real x = cx - inner_half + 2.f * inner_half * ((real)column + 0.5f) / (real)TOPDOWN_PREVIEW_PIXELS;
					real y = cy + inner_half - 2.f * inner_half * ((real)row + 0.5f) / (real)TOPDOWN_PREVIEW_PIXELS;

					forge_topdown_sample(forge_topdown.pixels, forge_topdown.width, forge_topdown.height,
						(x - forge_topdown.x0) / forge_topdown.side, 1.f - (y - forge_topdown.y0) / forge_topdown.side,
						forge_topdown_lobby.pixels + (row * TOPDOWN_PREVIEW_PIXELS + column) * 4);
				}
			}
			made->pixels = forge_topdown_lobby.pixels;
			made->width = made->height = TOPDOWN_PREVIEW_PIXELS;
			made->serial = 0x70E00000 + (++forge_topdown_lobby.serial & 0xFFFFF);
			/* (the layout: saved, else the last played, else the map's own) */
			if (forge_store_text_read(map, SKIRMISH_LAYOUT_FILE, text, sizeof(text)) >= 0)
			{
				count = forge_topdown_layout_parse(text, points, letters, bases, found);
				made->layout = FORGE_SKIRMISH_PREVIEW_SAVED;
			}
			if (forge_store_topdown_text_read(stem, text, sizeof(text)) >= 0)
			{
				real_point2d last_points[FORGE_SKIRMISH_MAXIMUM_POINTS], last_bases[2];
				char last_letters[FORGE_SKIRMISH_MAXIMUM_POINTS];
				boolean last_found[2] = { FALSE, FALSE };
				short last_count = forge_topdown_layout_parse(text, last_points, last_letters, last_bases, last_found);

				if (!count && last_count)
				{
					count = last_count;
					csmemcpy(points, last_points, sizeof(points));
					csmemcpy(letters, last_letters, sizeof(letters));
					made->layout = FORGE_SKIRMISH_PREVIEW_LAST_PLAYED;
				}
				for (index = 0; index < 2; index++)
				{
					if (!found[index] && last_found[index])
					{
						bases[index] = last_bases[index];
						found[index] = TRUE;
					}
				}
			}
			if (!count && forge_skirmish_layout_builtin(map))
			{
				boolean builtin_found[2] = { FALSE, FALSE };
				real_point2d builtin_bases[2];

				count = forge_topdown_layout_parse(forge_skirmish_layout_builtin(map), points, letters, builtin_bases, builtin_found);
				for (index = 0; index < 2; index++)
				{
					if (!found[index] && builtin_found[index])
					{
						bases[index] = builtin_bases[index];
						found[index] = TRUE;
					}
				}
				if (count)
					made->layout = FORGE_SKIRMISH_PREVIEW_BUILT_IN;
			}
			if (!count)
			{
				for (entry = 0; entry < (short)NUMBEROF(skirmish_map_points) && _stricmp(skirmish_map_points[entry].map, map); entry++)
					;
				for (index = 0; entry < (short)NUMBEROF(skirmish_map_points) && index < skirmish_map_points[entry].count; index++)
				{
					points[count].x = skirmish_map_points[entry].points[index].x;
					points[count].y = skirmish_map_points[entry].points[index].y;
					letters[count++] = (char)('A' + index);
				}
				if (count)
					made->layout = FORGE_SKIRMISH_PREVIEW_BUILT_IN;
			}
			for (index = 0; index < count; index++)
			{
				made->point_x[index] = (float)((points[index].x - (cx - inner_half)) / (2.f * inner_half));
				made->point_y[index] = (float)(1.f - (points[index].y - (cy - inner_half)) / (2.f * inner_half));
				made->point_letter[index] = letters[index];
			}
			made->point_count = count;
			for (index = 0; index < 2; index++)
			{
				made->base_shown[index] = found[index];
				made->base_x[index] = (float)((bases[index].x - (cx - inner_half)) / (2.f * inner_half));
				made->base_y[index] = (float)(1.f - (bases[index].y - (cy - inner_half)) / (2.f * inner_half));
			}
		}
	}
	*preview = forge_topdown_lobby.preview;
	return TRUE;
}
