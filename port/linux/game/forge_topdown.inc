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

#define TOPDOWN_VERSION 1
/* the saved picture's side, in pixels */
#define TOPDOWN_PIXELS 1024
/* the camera's height over the ground */
#define TOPDOWN_HEIGHT 600.f
/* the picture's square round the minimap's: the minimap turns, so its
corners reach this much further */
#define TOPDOWN_MARGIN 1.42f
/* frames the camera is left to settle (the level's detail, the fog gone) */
#define TOPDOWN_SETTLE_FRAMES 5
/* the read back given this long */
#define TOPDOWN_WAIT_MILLISECONDS 4000
/* a picture's tries (the field of view set again if the first missed) */
#define TOPDOWN_MOST_TRIES 3
/* a game's own picture made this long after its start (the map's
detail in) */
#define TOPDOWN_AUTOMATIC_DELAY_TICKS (TICKS_PER_SECOND / 2)
/* the turned picture (the minimap's and the overlay's), pixels a side */
#define TOPDOWN_TURNED_PIXELS 512

/* frames the camera stands on the ground first (the level's part it is in
is the one whose visibility is drawn from above) */
#define TOPDOWN_ANCHOR_FRAMES 3

enum
{
	_topdown_idle = 0,
	_topdown_anchor,
	_topdown_settle,
	_topdown_wait,
};

/* ---------- globals */

static struct
{
	short state;
	short frames;
	short tries;
	unsigned long asked_at;
	char map[FORGE_FILE_MAP_NAME_SIZE];
	/* what the frame is to show: the square's middle and half side, the
	ground's height */
	real_point2d center;
	real half;
	real ground;
	real field_of_view;
	/* the camera's offset from the middle (the square put at the frame's
	right, clear of the multiplayer HUD's messages at its left), and the
	ground spot it stands on first */
	real_point2d offset;
	real_point3d anchor;
	boolean pvs_was;
	/* where the camera was (put back after) */
	boolean flying;
	real_point3d camera_position;
	real_vector3d camera_forward;
	/* where the ground's points fell on the frame read (0 to 1 of it): the
	middle, and a step east and a step north */
	real_point2d at_center, at_east, at_north;
	real step;
	/* the last frame's camera (forge_render_world's, as it draws) */
	boolean seen;
	struct render_camera seen_camera;
	struct render_frustum seen_frustum;
	/* (forge skirmish topdown all) every multiplayer map's in turn: the
	next map's index */
	boolean all;
	short all_next;
	short all_made;
	/* this game's own picture tried (made once a game, when it had none) */
	boolean automatic_done;
	/* the picture shown (the minimap's, the overlay's): its map's, read
	once; and the turned one made from it */
	char shown_map[FORGE_FILE_MAP_NAME_SIZE];
	boolean shown_read;
	unsigned char *pixels;
	int width, height;
	real x0, y0, side;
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
	forge_topdown.seen = TRUE;
}

/* whether a game may go on with what it does after its picture (made, or
none needed) */
static boolean forge_topdown_waited(
	void)
{
	return !forge_topdown_busy() && forge_topdown.automatic_done;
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

/* the camera over the middle, looking straight down, north up */
static void forge_topdown_camera_set(
	void)
{
	real_point3d position;
	real_vector3d forward, up;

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
	position.x = forge_topdown.center.x + forge_topdown.offset.x;
	position.y = forge_topdown.center.y + forge_topdown.offset.y;
	position.z = forge_topdown.ground + TOPDOWN_HEIGHT;
	forward.i = 0.f;
	forward.j = 0.f;
	forward.k = -1.f;
	up.i = 0.f;
	up.j = 1.f;
	up.k = 0.f;
	scripted_camera_set_camera_point_absolute(&position, &forward, &up, forge_topdown.field_of_view, 0);
}

/* the open ground's cell nearest the middle, a little over it */
static void forge_topdown_anchor_find(
	void)
{
	long cell, best = NONE;
	real best_distance = REAL_MAX;

	forge_topdown.anchor.x = forge_topdown.center.x;
	forge_topdown.anchor.y = forge_topdown.center.y;
	forge_topdown.anchor.z = forge_topdown.ground + 2.f;
	for (cell = 0; forge_skirmish_grid.built && cell < SKIRMISH_GRID_SIDE * SKIRMISH_GRID_SIDE; cell++)
	{
		long x = cell % SKIRMISH_GRID_SIDE, y = cell / SKIRMISH_GRID_SIDE;
		real dx, dy;

		if (x >= forge_skirmish_grid.width || y >= forge_skirmish_grid.height ||
			forge_skirmish_grid.heights[cell] == SKIRMISH_GRID_NONE ||
			forge_skirmish_grid.piece_sizes[forge_skirmish_grid.piece[cell]] < SKIRMISH_GRID_SMALL_PIECE)
		{
			continue;
		}
		dx = forge_skirmish_grid.x0 + ((real)x + 0.5f) * forge_skirmish_grid.cell - forge_topdown.center.x;
		dy = forge_skirmish_grid.y0 + ((real)y + 0.5f) * forge_skirmish_grid.cell - forge_topdown.center.y;
		if (dx * dx + dy * dy < best_distance)
		{
			best_distance = dx * dx + dy * dy;
			best = cell;
		}
	}
	if (best != NONE)
	{
		forge_topdown.anchor.x = forge_skirmish_grid.x0 + ((real)(best % SKIRMISH_GRID_SIDE) + 0.5f) * forge_skirmish_grid.cell;
		forge_topdown.anchor.y = forge_skirmish_grid.y0 + ((real)(best / SKIRMISH_GRID_SIDE) + 0.5f) * forge_skirmish_grid.cell;
		forge_topdown.anchor.z = forge_skirmish_grid.heights[best] + 1.5f;
	}
}

/* the fog drawn as it is now, at once */
static void forge_topdown_fog_restart(
	void)
{
	forge_environment_fog_restart();
}

/* a ground point's place on the last frame drawn (0 to 1 across and down
its view); FALSE when off it */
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
	point.z = forge_topdown.ground;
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

/* the camera put back where it was, the fog and the HUD as they were */
static void forge_topdown_finish(
	char const *why)
{
	director_script_camera(FALSE);
	if (forge_topdown.flying)
		director_forge_camera(forge_globals.local_player_index, TRUE, &forge_topdown.camera_position, &forge_topdown.camera_forward);
	scripted_show_hud(TRUE);
	structures_use_pvs_for_vs = forge_topdown.pvs_was;
	forge_topdown.state = _topdown_idle;
	forge_topdown_fog_restart();
	if (why)
		platform_log("topdown: %s: %s", forge_topdown.map, why);
}

/* the picture started for the map loaded; FALSE when it can't be */
static boolean forge_topdown_start(
	void)
{
	char const *map = forge_skirmish_layout_map();
	real square;

#ifndef HALO_CAPTURE
	platform_log("topdown: this build has no frame read back");
	return FALSE;
#endif
	if (forge_topdown_busy() || !map[0] || !forge_globals.game_active || game_connection() != _game_connection_local ||
		local_player_get_player_index(forge_globals.local_player_index) == NONE)
	{
		return FALSE;
	}
	if (!forge_topdown_frame(&forge_topdown.center, &forge_topdown.half, &forge_topdown.ground))
	{
		platform_log("topdown: %s: no ground found", map);
		return FALSE;
	}
	snprintf(forge_topdown.map, sizeof(forge_topdown.map), "%s", map);
	/* (where the camera is, put back after: the monitor's and the
	commander's fly) */
	forge_topdown.flying = (forge_globals.active || forge_skirmish_commander()) &&
		forge_camera_get(&forge_topdown.camera_position, &forge_topdown.camera_forward);
	/* (the field of view that shows the square from the height: the
	vertical's tangent; checked on the frame and set again) */
	square = forge_topdown_square_half() * 1.04f;
	forge_topdown.field_of_view = 2.f * (real)atan(square / TOPDOWN_HEIGHT);
	forge_topdown.tries = 0;
	forge_topdown.frames = 0;
	forge_topdown.seen = FALSE;
	forge_topdown.offset.x = forge_topdown.offset.y = 0.f;
	/* (first on the open ground nearest the middle: from high above, out of
	the level, the game draws what that spot sees - by the level's visibility
	sets alone, not its portals, which a camera outside it has none of) */
	forge_topdown_anchor_find();
	forge_topdown.pvs_was = structures_use_pvs_for_vs;
	structures_use_pvs_for_vs = TRUE;
	forge_topdown.state = _topdown_anchor;
	director_script_camera(TRUE);
	forge_topdown_camera_set();
	scripted_show_hud(FALSE);
	forge_topdown_fog_restart();
	platform_log("topdown: %s: over %.1f %.1f (ground %.1f), %.0f world units a side, field of view %.2f degrees", map,
		forge_topdown.center.x, forge_topdown.center.y, forge_topdown.ground, square * 2.f,
		forge_topdown.field_of_view * 180.f / 3.14159265f);
	return TRUE;
}

/* a pixel of the frame, by its place (bilinear) */
static void forge_topdown_sample(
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
		out[0] = out[1] = out[2] = out[3] = 0;
		return;
	}
	for (channel = 0; channel < 3; channel++)
	{
		unsigned char const *p = rgba + (y0 * width + x0) * 4 + channel;
		real top = p[0] + (p[4] - p[0]) * fx;
		real bottom = p[width * 4] + (p[width * 4 + 4] - p[width * 4]) * fx;

		out[channel] = (unsigned char)PIN(top + (bottom - top) * fy + 0.5f, 0.f, 255.f);
	}
	out[3] = 255;
}

/* the text beside the picture: its square, then the layout played kept */
static void forge_topdown_text_write(
	char const *map,
	real x0,
	real y0,
	real side,
	real ground)
{
	static char text[FORGE_STORE_TEXT_MAXIMUM + 1];
	static char old[FORGE_STORE_TEXT_MAXIMUM + 1];
	int used;
	char const *next = old;

	used = snprintf(text, sizeof(text), "topdown %d\nmap %s\nsquare %.3f %.3f %.3f\nground %.3f\n", TOPDOWN_VERSION, map, x0, y0,
		side, ground);
	/* (the layout's lines kept) */
	if (forge_store_topdown_text_read(map, old, sizeof(old)) > 0)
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
	forge_store_topdown_text_write(map, text);
}

/* the frame read back: the square cut out, set straight, saved */
static boolean forge_topdown_save(
	unsigned char const *rgba,
	long width,
	long height)
{
	unsigned char *picture;
	real half = forge_topdown_square_half();
	real x0 = forge_topdown.center.x - half, y0 = forge_topdown.center.y - half, side = half * 2.f;
	/* (the frame's place of a ground point: from the three points' places) */
	real ex = (forge_topdown.at_east.x - forge_topdown.at_center.x) / forge_topdown.step;
	real ey = (forge_topdown.at_east.y - forge_topdown.at_center.y) / forge_topdown.step;
	real nx = (forge_topdown.at_north.x - forge_topdown.at_center.x) / forge_topdown.step;
	real ny = (forge_topdown.at_north.y - forge_topdown.at_center.y) / forge_topdown.step;
	long row, column;
	boolean saved;

	picture = malloc((size_t)TOPDOWN_PIXELS * TOPDOWN_PIXELS * 4);
	if (!picture)
		return FALSE;
	for (row = 0; row < TOPDOWN_PIXELS; row++)
	{
		real dy = (y0 + side * (1.f - ((real)row + 0.5f) / (real)TOPDOWN_PIXELS)) - forge_topdown.center.y;

		for (column = 0; column < TOPDOWN_PIXELS; column++)
		{
			real dx = (x0 + side * ((real)column + 0.5f) / (real)TOPDOWN_PIXELS) - forge_topdown.center.x;

			forge_topdown_sample(rgba, width, height, forge_topdown.at_center.x + ex * dx + nx * dy,
				forge_topdown.at_center.y + ey * dx + ny * dy, picture + (row * TOPDOWN_PIXELS + column) * 4);
		}
	}
	saved = forge_store_topdown_write(forge_topdown.map, picture, TOPDOWN_PIXELS, TOPDOWN_PIXELS);
	free(picture);
	if (saved)
	{
		forge_topdown_text_write(forge_topdown.map, x0, y0, side, forge_topdown.ground);
		/* (shown again from the file) */
		forge_topdown.shown_map[0] = 0;
		platform_log("topdown: %s: saved, %.1f %.1f to %.1f %.1f (%.3f world units a pixel; frame %ldx%ld)", forge_topdown.map, x0,
			y0, x0 + side, y0 + side, side / (real)TOPDOWN_PIXELS, width, height);
	}
	return saved;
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

			forge_topdown.automatic_done = TRUE;
			if (forge_topdown.all || (map[0] && !forge_store_topdown_exists(map)))
				forge_topdown_start();
		}
		break;
	case _topdown_anchor:
		forge_topdown_camera_set();
		if (++forge_topdown.frames < TOPDOWN_ANCHOR_FRAMES || !forge_topdown.seen)
			break;
		forge_topdown.frames = 0;
		forge_topdown.seen = FALSE;
		forge_topdown.state = _topdown_settle;
		forge_topdown_camera_set();
		break;
	case _topdown_settle:
		forge_topdown_camera_set();
		if (++forge_topdown.frames < TOPDOWN_SETTLE_FRAMES || !forge_topdown.seen)
			break;
		/* (where the ground fell on the last frame) */
		forge_topdown.step = forge_topdown.half * 0.5f;
		if (!forge_topdown_on_frame(forge_topdown.center.x, forge_topdown.center.y, &forge_topdown.at_center) ||
			!forge_topdown_on_frame(forge_topdown.center.x + forge_topdown.step, forge_topdown.center.y, &forge_topdown.at_east) ||
			!forge_topdown_on_frame(forge_topdown.center.x, forge_topdown.center.y + forge_topdown.step, &forge_topdown.at_north))
		{
			platform_log("topdown: the frame's camera at %.1f %.1f %.1f looking %.2f %.2f %.2f, field of view %.3f, near %.2f far %.1f",
				forge_topdown.seen_camera.position.x, forge_topdown.seen_camera.position.y, forge_topdown.seen_camera.position.z,
				forge_topdown.seen_camera.forward.i, forge_topdown.seen_camera.forward.j, forge_topdown.seen_camera.forward.k,
				forge_topdown.seen_camera.vertical_field_of_view, forge_topdown.seen_camera.z_near, forge_topdown.seen_camera.z_far);
			forge_topdown_finish("the ground isn't on the frame");
			break;
		}
		/* (the square's top and bottom on it: the field of view set again
		when they aren't, or when it shows far more; then the square moved to
		the frame's right) */
		{
			real per_unit_down = (real)fabs(forge_topdown.at_north.y - forge_topdown.at_center.y) / forge_topdown.step;
			real per_unit_across = (real)fabs(forge_topdown.at_east.x - forge_topdown.at_center.x) / forge_topdown.step;
			real reach = per_unit_down * forge_topdown_square_half();
			real across = per_unit_across * forge_topdown_square_half();
			real target = MAX(0.5f, 1.f - across - 0.01f);

			if ((reach > 0.495f || reach < 0.42f) && ++forge_topdown.tries < TOPDOWN_MOST_TRIES)
			{
				real tangent_now = (real)tan(forge_topdown.field_of_view * 0.5f);

				forge_topdown.field_of_view = 2.f * (real)atan(tangent_now * reach / 0.47f);
				forge_topdown.field_of_view = PIN(forge_topdown.field_of_view, 0.01f, 1.5f);
				forge_topdown.frames = 0;
				forge_topdown.seen = FALSE;
				platform_log("topdown: %s: the square reached %.2f of the frame: field of view %.2f degrees", forge_topdown.map,
					reach * 2.f, forge_topdown.field_of_view * 180.f / 3.14159265f);
				break;
			}
			if ((real)fabs(forge_topdown.at_center.x - target) > 0.004f && per_unit_across > 0.f &&
				++forge_topdown.tries < TOPDOWN_MOST_TRIES + 2)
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
#ifdef HALO_CAPTURE
		{
			unsigned char *stale;
			long width, height;

			/* (none left over) */
			if (capture_pixels_take(&stale, &width, &height))
				capture_pixels_free(stale);
			capture_request_pixels();
		}
#endif
		forge_topdown.asked_at = system_milliseconds();
		forge_topdown.state = _topdown_wait;
		break;
	case _topdown_wait:
		forge_topdown_camera_set();
#ifdef HALO_CAPTURE
		{
			unsigned char *rgba;
			long width, height;

			if (capture_pixels_take(&rgba, &width, &height))
			{
				boolean saved = forge_topdown_save(rgba, width, height);

				capture_pixels_free(rgba);
				forge_topdown_finish(saved ? "made" : "not saved");
				if (forge_topdown.all)
					forge_topdown.all_made += saved;
				break;
			}
		}
#endif
		if (system_milliseconds() - forge_topdown.asked_at > TOPDOWN_WAIT_MILLISECONDS)
			forge_topdown_finish("the frame wasn't read back");
		break;
	}
	/* (all: the next map's Forge game once this one's is made) */
	if (forge_topdown.all && forge_topdown.state == _topdown_idle && forge_topdown.automatic_done && !forge_globals.game_requested)
	{
		char why[160];

		while (forge_topdown.all_next < forge_map_count() && forge_maps[forge_topdown.all_next].campaign)
			forge_topdown.all_next++;
		if (forge_topdown.all_next >= forge_map_count())
		{
			forge_topdown.all = FALSE;
			platform_log("topdown: every multiplayer map's done (%d made)", (int)forge_topdown.all_made);
			forge_skirmish_notice("Map pictures made: %d", (int)forge_topdown.all_made);
			return;
		}
		platform_log("topdown: next, %s", forge_map_short(forge_topdown.all_next));
		if (!forge_game_start(forge_topdown.all_next++, NULL, why, sizeof(why)))
			platform_log("topdown: %s", why);
	}
}

/* "forge skirmish topdown [all]" */
static boolean forge_topdown_command(
	char const *rest)
{
	char why[160];

	if (!strcmp(rest, "all"))
	{
		forge_topdown.all = TRUE;
		forge_topdown.all_next = 0;
		forge_topdown.all_made = 0;
		while (forge_topdown.all_next < forge_map_count() && forge_maps[forge_topdown.all_next].campaign)
			forge_topdown.all_next++;
		if (forge_topdown.all_next >= forge_map_count())
		{
			forge_topdown.all = FALSE;
			console_warning("no multiplayer maps");
			return FALSE;
		}
		platform_log("topdown: every multiplayer map's picture, from %s", forge_map_short(forge_topdown.all_next));
		if (!forge_game_start(forge_topdown.all_next++, NULL, why, sizeof(why)))
		{
			forge_topdown.all = FALSE;
			console_warning(why);
			return FALSE;
		}
		return TRUE;
	}
	if (rest[0])
	{
		console_warning("forge skirmish topdown [all]");
		return FALSE;
	}
	if (!forge_topdown_start())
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

/* the picture turned as the minimap is (forge_skirmish_from_minimap): its
pixels, side and serial; NULL for none */
static unsigned char const *forge_topdown_turned(
	int *side,
	int *serial)
{
	real_point2d center;
	real half;
	int row, column;

	if (!forge_topdown_shown(forge_skirmish_layout_map()) || !forge_skirmish_minimap_frame(&center, &half))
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
	char const *next = old;
	int used = 0;
	short index;

	if (!map[0] || !forge_skirmish.active)
		return;
	/* (its picture's lines kept) */
	if (forge_store_topdown_text_read(map, old, sizeof(old)) > 0)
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
		forge_store_topdown_text_write(map, text);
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
	if (map_index < 0 || map_index >= forge_map_count() || forge_maps[map_index].campaign)
		return FALSE;
	if (!forge_topdown_lobby.valid || forge_topdown_lobby.map_index != map_index)
	{
		struct forge_skirmish_preview *made = &forge_topdown_lobby.preview;
		char const *map = forge_map_short(map_index);
		real_point2d points[FORGE_SKIRMISH_MAXIMUM_POINTS], bases[2];
		char letters[FORGE_SKIRMISH_MAXIMUM_POINTS];
		boolean found[2] = { FALSE, FALSE };
		short count = 0, index, entry;
		real inner_half, cx, cy;

		csmemset(made, 0, sizeof(*made));
		forge_topdown_lobby.valid = TRUE;
		forge_topdown_lobby.map_index = map_index;
		/* (the picture: the minimap's square of it, the middle) */
		if (forge_topdown_shown(map))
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
			if (forge_store_topdown_text_read(map, text, sizeof(text)) >= 0)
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
