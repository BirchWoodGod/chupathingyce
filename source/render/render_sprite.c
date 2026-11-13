/*
RENDER_SPRITE.C

symbols in this file:
0017C760 0130:
	_code_0017c760 (0000)
0017C890 0070:
	_code_0017c890 (0000)
0017C900 0090:
	_build_sprite_prepare_for_window (0000)
0017C990 0180:
	_code_0017c990 (0000)
0017CB10 00a0:
	_build_sprites_begin (0000)
0017CBB0 0130:
	_build_sprites_end (0000)
0017CCE0 01e0:
	_code_0017cce0 (0000)
0017CEC0 0070:
	_build_sprite_compute_vertex_fade (0000)
0017CF30 0610:
	_build_sprite (0000)
0017D540 0280:
	_build_sprite_rotational (0000)
002A00F4 0004:
	_one_over_full_circle (0000)
002A00F8 001b:
	??_C@_0BL@MGMOMNLP@perpendicular?5to?5direction?$AA@ (0000)
002A0114 0016:
	??_C@_0BG@KINAGGNG@parallel?5to?5direction?$AA@ (0000)
002A012C 000e:
	??_C@_0O@GDBPHPAN@screen?5facing?$AA@ (0000)
002A013C 0019:
	??_C@_0BJ@NOODAMK@?$CBuntransformed_direction?$AA@ (0000)
002A0158 0016:
	??_C@_0BG@PMLDPFAJ@transformed_direction?$AA@ (0000)
002A0170 0013:
	??_C@_0BD@IDBJDPKL@transformed_origin?$AA@ (0000)
002A0184 0015:
	??_C@_0BF@ILAHHFNF@untransformed_origin?$AA@ (0000)
002A019C 0026:
	??_C@_0CG@EFAPFCGE@c?3?2halo?2SOURCE?2render?2render_spr@ (0000)
002A01C4 0022:
	??_C@_0CC@MKHFOGBB@?5?5?5coverage?3?5?$CF?41f?5big?5sprites?3?5?$CF@ (0000)
002A01E8 0031:
	??_C@_0DB@IJJJGION@build_sprite?5failed?5to?5allocate?5@ (0000)
002A021C 0010:
	??_C@_0BA@BMIFFLPI@group?9?$DOvertices?$AA@ (0000)
002A022C 003d:
	??_C@_0DN@EKFLFNFF@a?5build_sprites_begin?5call?5can?5a@ (0000)
002A026C 002c:
	??_C@_0CM@LNKKNFPA@?$CBTEST_FLAG?$CIflags?0?5_build_sprites@ (0000)
002A0298 0041:
	??_C@_0EB@NNMLIIBJ@?$CD?$CD?$CD?5ERROR?5sprites?5rendered?5with?5@ (0000)
002A02DC 0031:
	??_C@_0DB@ILMICBDJ@TEST_FLAG?$CIdata?9?$DOflags?0?5_build_sp@ (0000)
002A0310 003b:
	??_C@_0DL@OIGDNGND@build_sprite?5only?5supports?5norma@ (0000)
002A034C 0024:
	??_C@_0CE@EJDAIAFL@build_sprite?5sprite?5count?5exceed@ (0000)
002A0370 004c:
	??_C@_0EM@DGAJPPIN@the?5bitmap?5group?5?$CFs?5sequence?5?$CFd?5@ (0000)
002A03C0 0068:
	??_C@_0GI@GFCEGJMK@mode?$DN?$DN_build_sprite_normal?5?$HM?$HM?5?$CIu@ (0000)
002A0428 0004:
	__real@3ecf817a (0000)
002A042C 001f:
	??_C@_0BP@HLIODOFJ@untransformed_axis_of_rotation?$AA@ (0000)
0030E778 0018:
	_data_0030e778 (0000)
	_global_sprite_render_orientations_enum (000c)
004C0518 0001:
	_bss_004c0518 (0000)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#ifdef HALO_LINUX
#include <stdlib.h>
#include <string.h>
#endif
#include "bitmaps/bitmap_group.h"
#include "cseries/errors.h"
#include "interface/hud_draw.h"
#include "bitmaps/bitmap_color_conversion.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer.h"
#include "render/render.h"
#include "render/render_cameras_internal.h"
#include "render/render_debug.h"
#include "render/render_sprite.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum build_sprites_internal_flags
{
	_build_sprites_valid_bit = NUMBER_OF_BUILD_SPRITES_FLAGS,
#ifdef HALO_LINUX
	/* (port) a Halo 2 particle model's batch (build_sprites_mesh_begin) */
	_build_sprites_mesh_bit,
#endif
};

enum
{
	MAXIMUM_BUILD_SPRITE_GROUPS = 8,
};

#ifdef HALO_LINUX
enum
{
	BUILD_SPRITE_MESH_MODELS = 64,
	BUILD_SPRITE_MESH_INDICES = 8192,
	/* (a particle's model made on the stack, then copied whole) */
	BUILD_SPRITE_MESH_LOCAL_VERTICES = 256,
	BUILD_SPRITE_MESH_LOCAL_INDICES = 1536,
};

/* (port) a particle model batch's room (build_sprites_mesh_begin): each
particle's model as its vertices once and its triangles as indices into
them, a dynamic triangle buffer beside each group's vertices - no longer
each triangle a quad of four vertices (its last twice), which capped a
group at 4096 quads and the frame's particle vertices at the unlit pool:
Turf's steam drew ~300 of its ~780 particles. The same triangles in the
same order, the same vertices: the same picture where nothing was left out */
static struct
{
	long maximum_vertices;
	long maximum_triangles;
	long triangle_buffer_index[MAXIMUM_BUILD_SPRITE_GROUPS];
	short *triangles[MAXIMUM_BUILD_SPRITE_GROUPS];
	long vertex_count[MAXIMUM_BUILD_SPRITE_GROUPS];
	long triangle_count[MAXIMUM_BUILD_SPRITE_GROUPS];
	/* (the batch's mesh, made once at its begin: each model's lowest and
	highest vertex and its indices less its lowest - a particle's then a
	copy with its first vertex added; models past the tables' room, or a
	mesh past them, are scanned a particle as before) */
	void const *mesh;
	short model_count;
	unsigned short model_low[BUILD_SPRITE_MESH_MODELS], model_high[BUILD_SPRITE_MESH_MODELS];
	short model_first[BUILD_SPRITE_MESH_MODELS];
	unsigned short rebased[BUILD_SPRITE_MESH_INDICES];
} build_sprite_mesh_room;

/* (the particles' profile, render_particles.c) the models refused for want
of room since asked */
static unsigned long build_sprite_mesh_refused_count;
#endif


enum
{
	_shader_effect_uses_nonlinear_tint_bit = 1,
};

enum
{
	_rasterizer_geometry_no_sort_bit = 0,
	_rasterizer_geometry_no_queue_bit,
	_rasterizer_geometry_no_fog_bit,
	_rasterizer_geometry_no_zbuffer_bit,
	_rasterizer_geometry_sky_bit,
	_rasterizer_geometry_viewspace_bit,
	_rasterizer_geometry_atmospheric_fog_but_no_planar_fog_bit,
	_rasterizer_geometry_first_person_bit,
	_rasterizer_geometry_parts_define_local_nodes_bit,
	NUMBER_OF_RASTERIZER_GEOMETRY_FLAGS
};

/* ---------- macros */

/* ---------- structures */

struct build_sprite_vertex
{
	real_point3d point;
	real_point2d texture_coordinates;
	pixel32 color;
};

typedef char build_sprite_vertex_size_assert[
	sizeof(struct build_sprite_vertex) == 0x18 ? 1 : -1];

struct build_sprite_globals_data
{
	boolean initialized;
	boolean debug_flag;
	word pad02;
	real screen_coverage;
	short big_sprite_count;
	word pad0A;
	real screen_area_scale;
	real_vector3d viewer_space_world_up;
	real_vector3d viewer_space_world_forward;
};

typedef char build_sprite_globals_data_size_assert[
	sizeof(struct build_sprite_globals_data) == 0x28 ? 1 : -1];

/* ---------- prototypes */

void *_texture_cache_bitmap_get_hardware_format(
	struct bitmap_data *bitmap,
	boolean block,
	boolean load);

static void build_sprite_transform_origin_and_direction(
	struct build_sprite_data const *data,
	unsigned long flags,
	real_point3d const *untransformed_origin,
	real_vector3d const *untransformed_direction,
	real_point3d *transformed_origin,
	real_vector3d *transformed_direction);
static void build_sprite_compute_scale(
	struct build_sprite_data const *data,
	short mode,
	unsigned long flags,
	real_point3d const *origin,
	struct bitmap_data const *bitmap,
	real *scale);
static short build_sprite_get_group(
	struct build_sprite_data *data,
	struct bitmap_data *bitmap);
static void build_sprite_compute_basis(
	struct build_sprite_data const *data,
	short mode,
	unsigned long flags,
	real_point3d const *origin,
	real_vector3d const *transformed_direction,
	real_matrix4x3 *basis);

#ifdef HALO_LINUX
/* (port) a Halo 2 particle's corner, in the bitmap's widths: its sprite's
longer side is 2 x size whatever the sprite (Halo 2's particle draw, decomp
function_224550: the corners -1..1 x size, the shorter side by its aspect,
about the pivot) */
static void sprite_true_aspect(struct bitmap_group_sprite const *sprite, struct bitmap_data const *bitmap, real *x, real *y);
#endif

/* ---------- globals */

extern boolean debug_sprites;
extern struct build_sprite_globals_data build_sprite_globals;

static char *sprite_render_orientation_names[NUMBER_OF_BUILD_SPRITE_ORIENTATIONS] =
{
	"screen facing",
	"parallel to direction",
	"perpendicular to direction",
};

struct tag_enum_definition global_sprite_render_orientations_enum =
{
	NUMBER_OF_BUILD_SPRITE_ORIENTATIONS,
	sprite_render_orientation_names,
	NULL,
};

real const one_over_full_circle = 1.f / (2.f*_pi);

#ifdef HALO_LINUX
/* (port) Trimmed sprites: a particle's quad cut to the part of its texture
that can colour anything (port/vita/platform/vita_textures.c: the texels
that are not zero in the channels the shader's blend reads, with the
filter's reach at every mip level), as a rectangle or that rectangle with
its corners cut along the diagonals (an octagon, drawn as up to three
quads). The rest of the quad sampled zero alpha (alpha blend) or zero
colour (add, subtract, max) everywhere: those pixels left the framebuffer
as it was, and the GPU shades fewer of them. The smoke and flame sprites of
a firefight are most of the effects' fill (triage/fx-status.md). Only
sprites whose cut quad shades its pixels as the whole quad did: the fog the
vertex program gives the corners linear across the sprite (planar fog is
not: sprite_trim_fog_linear), at least 32 pixels across, not point
sampled. The rest differ from the whole quad's only by the interpolation's
rounding (Vita3K at fixed ticks: under 0.2% of a frame's pixels, nearly all
by 1 of 255; triage/fx2-status.md). HALO_SPRITE_TRIM=0 off, 1 rectangles,
2 octagons (the default); HALO_SPRITE_TRIM_MIN_PIXELS=n the smallest.
Only the Vita's texture translator (vita_textures.c, also the gxm-null
harness's) finds the texels; the OpenGL builds' (xbox_textures.c) answers
that it has none, and their sprites are drawn whole. */
#include <stdlib.h>
struct vita_sprite_texels { int empty; float x0, y0, x1, y1, sum0, sum1, difference0, difference1; };
extern int vita_sprite_texel_bounds_available(void);
extern int vita_sprite_texel_bounds(const void *resource, const float bounds[4], int channels,
	struct vita_sprite_texels *texels, float *width, float *height);

static int sprite_trim_mode = -1;
static real sprite_trim_minimum_pixels;
/* (HALO_EFFECT_STATS) the effects' quad area kept, weighted by screen coverage */
double sprite_trim_area_full, sprite_trim_area_kept;
/* (perf/vita-gpu-effects, HALO_RENDER_PROFILE) render_particles sets the
first while a sampled particle's sprite is built: the trim's time adds up */
unsigned char build_sprite_split_sample;
unsigned long long build_sprite_split_trim_us;
unsigned long long vita_host_time_us(void);
unsigned long sprite_trim_sprites, sprite_trim_trimmed, sprite_trim_empty, sprite_trim_fogged, sprite_trim_small;

static int sprite_trim_enabled(void)
{
	if (sprite_trim_mode < 0)
	{
		const char *setting = getenv("HALO_SPRITE_TRIM");

		sprite_trim_mode = setting ? atoi(setting) : 2;
		setting = getenv("HALO_SPRITE_TRIM_MIN_PIXELS");
		sprite_trim_minimum_pixels = setting ? (real)atof(setting) : 32.f;
		if (!vita_sprite_texel_bounds_available())
			sprite_trim_mode = 0;
	}
	return sprite_trim_mode;
}

/* the channels whose zero leaves the framebuffer as it was under the
effect shader's blend function (rasterizer_set_framebuffer_blend_function;
the effect combiners multiply the texel by the tint, the fade and the fog,
rasterizer_xbox_transparent_geometry.c): 1 alpha, 2 colour, 3 both, 0 none */
static int sprite_trim_channels(struct shader_effect_definition const *shader)
{
	/* (only an effect shader is drawn with the effect combiners: type 1,
	rasterizer_xbox_transparent_geometry.c) */
	if (!shader || shader->shader.base.type != 1)
		return 0;
	/* point sampled (primary_map_flags bit 0): a pixel next to a texel
	boundary would flip to the other texel on the cut quad's slightly
	different interpolation */
	if (TEST_FLAG(shader->primary_map_flags, 0))
		return 0;
	switch (shader->framebuffer_blend_function)
	{
	case 0: return 1; /* alpha blend: src*a + dst*(1 - a) */
	case 3: /* add: src + dst */
	case 4: /* subtract: dst - src */
	case 6: return 2; /* component max */
	case 7: return 3; /* alpha multiply add: src + dst*(1 - a) */
	default: return 0; /* multiply, double multiply, component min: zero is not neutral */
	}
}

/* a z-sprite (the secondary map anchored to the sprite: a soft particle)
takes its depth texture's coordinates from a stream of fixed corner values,
four a quad (rasterizer_xbox_transparent_geometry.c's texcoord_stream). This
port's pixel programs leave the depth replace out (nv2a_psh_cg.c dot_zw), so
those coordinates colour nothing; a z-sprite is cut to a rectangle only, one
quad a sprite as before, so the stream's quads stay the sprites' */
static boolean sprite_trim_zsprite(struct shader_effect_definition const *shader)
{
	return shader && shader->secondary_map.index != NONE && shader->secondary_map_anchor == 2;
}

/* the polygon (UV, up to 8 points, in order) of the sprite rectangle that
is drawn; 0 points when nothing is */
static short sprite_trim_polygon(
	struct bitmap_group_sprite const *sprite,
	struct vita_sprite_texels const *texels,
	real width,
	real height,
	boolean octagon,
	real_point2d points[8])
{
	real_point2d buffer[2][12];
	short count = 4, plane;
	real u0 = MIN(sprite->bounds.x0, sprite->bounds.x1), u1 = MAX(sprite->bounds.x0, sprite->bounds.x1);
	real v0 = MIN(sprite->bounds.y0, sprite->bounds.y1), v1 = MAX(sprite->bounds.y0, sprite->bounds.y1);
	real x0 = MAX(texels->x0, u0*width), x1 = MIN(texels->x1, u1*width);
	real y0 = MAX(texels->y0, v0*height), y1 = MIN(texels->y1, v1*height);
	real_point2d *in = buffer[0], *out = buffer[1];
	short index;

	if (texels->empty || x0 >= x1 || y0 >= y1)
		return 0;
	/* the original's vertex order: (x0, y1) (x1, y1) (x1, y0) (x0, y0) */
	in[0].x = x0; in[0].y = y1;
	in[1].x = x1; in[1].y = y1;
	in[2].x = x1; in[2].y = y0;
	in[3].x = x0; in[3].y = y0;
	for (plane = 0; octagon && plane < 4; plane++)
	{
		/* a*x + b*y >= c */
		real a = plane < 2 ? 1.f : 1.f, b = plane < 2 ? 1.f : -1.f, c, sign = (plane & 1) ? -1.f : 1.f;
		short out_count = 0;

		c = plane == 0 ? texels->sum0 : plane == 1 ? texels->sum1 : plane == 2 ? texels->difference0 : texels->difference1;
		for (index = 0; index < count; index++)
		{
			real_point2d const *p = &in[index], *q = &in[(index + 1) % count];
			real dp = sign*(a*p->x + b*p->y - c), dq = sign*(a*q->x + b*q->y - c);

			if (dp >= 0.f)
				out[out_count++] = *p;
			if ((dp >= 0.f) != (dq >= 0.f))
			{
				real t = dp/(dp - dq);

				out[out_count].x = p->x + (q->x - p->x)*t;
				out[out_count].y = p->y + (q->y - p->y)*t;
				out_count++;
			}
		}
		count = out_count;
		{
			real_point2d *swap = in; in = out; out = swap;
		}
		if (count < 3)
			return 0;
	}
	if (count > 8)
		count = 8;
	for (index = 0; index < count; index++)
	{
		points[index].x = in[index].x/width;
		points[index].y = in[index].y/height;
	}
	return count;
}

extern struct rasterizer_window_begin_parameters global_window_parameters;

/* the fog the effect vertex shader gives a sprite's corners (the
rasterizer's fog constants, rasterizer_xbox.c): the atmospheric term is
linear in the view depth, clamped to [0, 1]; the planar terms (depth below
the fog plane, view depth over the planar distance) are clamped and
squared. A cut quad interpolates the fog of its own corners, so it shades
as the whole quad did only where those terms are linear across the sprite:
TRUE when each is constant or (the atmospheric one) unclamped at all four
corners. A screen-facing sprite has one view depth; the planar fog's plane
depth still varies across it */
static boolean sprite_trim_fog_linear(
	struct build_sprite_vertex const *corners)
{
	struct render_fog const *fog = &global_window_parameters.fog;
	struct render_camera const *camera = &global_window_parameters.camera;
	real view_distance = dot_product3d((real_vector3d const *)&camera->position, &camera->forward);
	real atmospheric_range = fog->atmospheric_maximum_distance - fog->atmospheric_minimum_distance;
	short below[3] = { 0, 0, 0 }, above[3] = { 0, 0, 0 }, corner;

	for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
	{
		real_point3d world;
		real depth, term[3];
		short index;

		matrix4x3_transform_point(&global_window_parameters.frustum.view_to_world, &corners[corner].point, &world);
		depth = dot_product3d((real_vector3d const *)&world, &camera->forward) - view_distance;
		term[0] = atmospheric_range > 0.f ? (depth - fog->atmospheric_minimum_distance)/atmospheric_range : 0.f;
		term[1] = fog->planar_maximum_depth > 0.f ?
			(fog->plane.d - dot_product3d((real_vector3d const *)&world, &fog->plane.n))/fog->planar_maximum_depth : 0.f;
		term[2] = fog->planar_maximum_distance > 0.f ? depth/fog->planar_maximum_distance : 0.f;
		for (index = 0; index < 3; index++)
		{
			if (term[index] <= 0.f)
				below[index]++;
			if (term[index] >= 1.f)
				above[index]++;
		}
	}
	/* atmospheric: no corner clamped, or all on one side */
	if (fog->atmospheric_maximum_density > 0.f &&
		(below[0] || above[0]) && below[0] != NUMBER_OF_VERTICES_PER_QUADRILATERAL &&
		above[0] != NUMBER_OF_VERTICES_PER_QUADRILATERAL)
		return FALSE;
	/* planar (squared): every corner clamped to the same side */
	if (fog->planar_maximum_density > 0.f &&
		((below[1] != NUMBER_OF_VERTICES_PER_QUADRILATERAL && above[1] != NUMBER_OF_VERTICES_PER_QUADRILATERAL) ||
		(below[2] != NUMBER_OF_VERTICES_PER_QUADRILATERAL && above[2] != NUMBER_OF_VERTICES_PER_QUADRILATERAL)))
		return FALSE;
	return TRUE;
}

static real sprite_trim_polygon_area(real_point2d const *points, short count)
{
	real area = 0.f;
	short index;

	for (index = 0; index < count; index++)
		area += points[index].x*points[(index + 1) % count].y - points[(index + 1) % count].x*points[index].y;
	return area < 0.f ? -area/2.f : area/2.f;
}
#endif

/* ---------- public code */

#ifdef HALO_LINUX
/* (perf/vita-gpu-effects) the trim's outline of a sprite - its texture's
hardware format, its texels' bounds, the polygon cut to them
(vita_sprite_texel_bounds, sprite_trim_polygon) - kept for the rest of the
window: every particle of a kind shares its sprites, and each one looked
the texture up, hashed its bounds and cut the polygon again. The same
outline, so the same quads. HALO_VITA_GPU_PARTICLES=0: each worked out
again, as before */
struct sprite_trim_memo
{
	unsigned long window;
	void const *bitmap;
	void const *sprite;
	unsigned char channels, octagon, resource_known, polygon_known;
	short point_count;
	void *resource;
	real_point2d points[8];
};
enum { SPRITE_TRIM_MEMO_ENTRIES = 256 };
static struct sprite_trim_memo sprite_trim_memos[SPRITE_TRIM_MEMO_ENTRIES];
static unsigned long sprite_trim_memo_window = 1;
int halo_vita_gpu_particles(void);
unsigned long sprite_trim_memo_checked, sprite_trim_memo_differed;

static int sprite_trim_memo_check(void)
{
	static int check = -1;

	if (check < 0)
		check = getenv("HALO_SPRITE_TRIM_MEMO_CHECK") && atoi(getenv("HALO_SPRITE_TRIM_MEMO_CHECK"));
	return check;
}

static struct sprite_trim_memo *sprite_trim_memo_find(void const *bitmap, void const *sprite, int channels, boolean octagon)
{
	unsigned long key = ((unsigned long)sprite >> 2) * 2654435761UL ^ ((unsigned long)bitmap >> 4) ^ (unsigned long)channels << 1 ^ octagon;
	struct sprite_trim_memo *memo = &sprite_trim_memos[(key >> 7) % SPRITE_TRIM_MEMO_ENTRIES];

	if (!halo_vita_gpu_particles())
		return NULL;
	if (memo->window != sprite_trim_memo_window || memo->bitmap != bitmap || memo->sprite != sprite ||
		memo->channels != channels || memo->octagon != octagon)
	{
		memo->window = sprite_trim_memo_window;
		memo->bitmap = bitmap;
		memo->sprite = sprite;
		memo->channels = (unsigned char)channels;
		memo->octagon = (unsigned char)octagon;
		memo->resource_known = memo->polygon_known = FALSE;
	}
	return memo;
}
#endif

void build_sprites_begin(
	struct build_sprite_data *data,
	short maximum_sprite_count,
	long bitmap_group_index,
	struct shader_effect_definition const *shader,
	unsigned long flags)
{
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 335, shader);
	match_assert(
		"c:\\halo\\SOURCE\\render\\render_sprite.c",
		336,
		!TEST_FLAG(flags, _build_sprites_valid_bit));

	data->bitmap_group_index = bitmap_group_index;
	data->flags = flags;
#ifdef HALO_LINUX
	SET_FLAG(data->flags, _build_sprites_mesh_bit, FALSE);
#endif
	data->shader = shader;
	data->group_count = 0;
	data->sprite_count = 0;
	data->maximum_sprite_count = maximum_sprite_count;
	data->centroid = *global_origin3d;
#ifdef HALO_LINUX
	/* (port) the groups whose vertices have room for trimmed sprites'
	octagons (build_sprite_get_group) */
	data->pad22 = 0;
#endif
	SET_FLAG(data->flags, _build_sprites_valid_bit, TRUE);
	return;
}

#ifdef HALO_LINUX
/* (perf/zan-render) HALO_SPRITE_VIEW_CULL=1 (the default): a batch of sprites
whose every vertex is beyond one side of the view (the frustum's world
planes, a thousandth of a unit kept) is not drawn - none of its quads can
reach the screen (Zanzibar: the Gauss Warthog's effects' sprites out of view,
~19 batches a frame at two of the fixed views, each a transparent group's
setup and draw). Built and their particles marked drawn as before (the
game's particles_update reads that), only the draw left out. Not the
first-person weapon's (its own depth range) nor a particle model's batch.
0: every batch drawn, as before (re-read at @set) */
static int build_sprites_view_cull_enabled(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen = ~0UL;
	static int enabled = 1;

	if (settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_SPRITE_VIEW_CULL");

		settings_seen = halo_settings_generation;
		enabled = !setting || !*setting || atoi(setting) != 0;
	}
	return enabled;
}

void platform_log(const char *format, ...);
static unsigned long build_sprites_culled, build_sprites_kept;

/* the batch's view-space vertices all beyond one of the frustum's planes */
static boolean build_sprites_group_outside(struct build_sprite_group const *group, long vertex_count)
{
	struct build_sprite_vertex const *vertices = (struct build_sprite_vertex const *)group->vertices;
	short plane_index;
	long vertex;
	static real_point3d world[4 * 512];

	if (!vertices || vertex_count <= 0 || vertex_count > (long)NUMBEROF(world))
		return FALSE;
	for (vertex = 0; vertex < vertex_count; vertex++)
		matrix4x3_transform_point(&render.frustum.view_to_world, &vertices[vertex].point, &world[vertex]);
	for (plane_index = 0; plane_index < 6; plane_index++)
	{
		real_plane3d const *plane = &render.frustum.world_planes[plane_index];

		for (vertex = 0; vertex < vertex_count; vertex++)
		{
			if (!(plane->n.i * world[vertex].x + plane->n.j * world[vertex].y + plane->n.k * world[vertex].z - plane->d > 0.001f))
				break;
		}
		if (vertex == vertex_count)
			return TRUE;
	}
	return FALSE;
}

void build_sprites_view_cull_report(void)
{
	static unsigned long frames;

	if (++frames % 300 == 0)
	{
		if (getenv("HALO_RENDER_PROFILE") && atoi(getenv("HALO_RENDER_PROFILE")))
			platform_log("sprite view cull: %.1f batches a frame drawn, %.1f out of view left out",
				build_sprites_kept / 300.0, build_sprites_culled / 300.0);
		build_sprites_kept = build_sprites_culled = 0;
	}
}
#endif

void build_sprites_end(
	struct build_sprite_data *data)
{
	real one_over_sprite_count = 1.f / data->sprite_count;
	short group_index;

	match_assert(
		"c:\\halo\\SOURCE\\render\\render_sprite.c",
		358,
		TEST_FLAG(data->flags, _build_sprites_valid_bit));

	data->centroid.x *= one_over_sprite_count;
	data->centroid.y *= one_over_sprite_count;
	data->centroid.z *= one_over_sprite_count;
	matrix4x3_transform_point(&render.frustum.view_to_world, &data->centroid, &data->centroid);

	for (group_index = 0; group_index < data->group_count; group_index++)
	{
		struct build_sprite_group *group = &data->groups[group_index];

		if (group->sprite_count)
		{
			rasterizer_dynamic_vertices_unlock(group->vertex_buffer_index);
#ifdef HALO_LINUX
			if (TEST_FLAG(data->flags, _build_sprites_mesh_bit))
			{
				/* (port) a particle model batch: its triangles indexed */
				unsigned long geometry_flags = FLAG(_rasterizer_geometry_viewspace_bit);
				long triangle_buffer_index = build_sprite_mesh_room.triangle_buffer_index[group_index];

				SET_FLAG(
					geometry_flags,
					_rasterizer_geometry_first_person_bit,
					TEST_FLAG(data->flags, _build_sprites_first_person_bit));
				rasterizer_dynamic_triangles_unlock(triangle_buffer_index);
				rasterizer_dynamic_unlit_geometry_draw(
					(struct shader const *)data->shader,
					group->bitmap,
					NULL,
					triangle_buffer_index,
					group->vertex_buffer_index,
					build_sprite_mesh_room.triangle_count[group_index],
					&data->centroid,
					geometry_flags);
				rasterizer_dynamic_triangles_delete(triangle_buffer_index);
				rasterizer_dynamic_vertices_delete(group->vertex_buffer_index);
				continue;
			}
#endif
			if (TEST_FLAG(data->flags, _build_sprites_screen_space_bit))
			{
				match_vassert(
					"c:\\halo\\SOURCE\\render\\render_sprite.c",
					377,
					FALSE,
					"### ERROR sprites rendered with screen geometry -- tell Bernie!!");
				rasterizer_dynamic_screen_geometry_draw(
					0,
					-NUMBER_OF_VERTICES_PER_QUADRILATERAL,
					group->vertex_buffer_index,
					2 * group->sprite_count);
			}
			else
			{
				unsigned long geometry_flags = FLAG(_rasterizer_geometry_viewspace_bit);

#ifdef HALO_LINUX
				if (!TEST_FLAG(data->flags, _build_sprites_first_person_bit) && build_sprites_view_cull_enabled())
				{
					if (build_sprites_group_outside(group,
						NUMBER_OF_VERTICES_PER_QUADRILATERAL * (long)(group->sprite_count + group->pad0A)))
					{
						build_sprites_culled++;
						rasterizer_dynamic_vertices_delete(group->vertex_buffer_index);
						continue;
					}
					build_sprites_kept++;
				}
#endif
				SET_FLAG(
					geometry_flags,
					_rasterizer_geometry_first_person_bit,
					TEST_FLAG(data->flags, _build_sprites_first_person_bit));
				rasterizer_dynamic_unlit_geometry_draw(
					(struct shader const *)data->shader,
					group->bitmap,
					NULL,
					-NUMBER_OF_VERTICES_PER_QUADRILATERAL,
					group->vertex_buffer_index,
#ifdef HALO_LINUX
					/* (port) and the trimmed sprites' extra quads */
					2 * (group->sprite_count + group->pad0A),
#else
					2 * group->sprite_count,
#endif
					&data->centroid,
					geometry_flags);
			}
			rasterizer_dynamic_vertices_delete(group->vertex_buffer_index);
		}
	}

	SET_FLAG(data->flags, _build_sprites_valid_bit, FALSE);
	return;
}

#ifdef HALO_LINUX
#include "h2_particle_styles.h"

void platform_log(const char *format, ...);

static int mesh_check_on(void)
{
	static int on = -1;

	if (on < 0)
		on = getenv("HALO_SPRITE_MESH_CHECK") && atoi(getenv("HALO_SPRITE_MESH_CHECK"));
	return on;
}

static void mesh_check_count(int differs)
{
	static unsigned long corners, different;

	corners++;
	different += differs ? 1 : 0;
	if (corners % 100000 == 0 || (differs && different <= 4))
		platform_log("sprite mesh check: %lu corners, %lu made differently", corners, different);
}

short build_sprite_mesh_quads(
	void const *mesh)
{
	struct h2_particle_mesh const *header = (struct h2_particle_mesh const *)mesh;
	unsigned short const *models = (unsigned short const *)(header + 1);
	long most = 0;
	short model;

	for (model = 0; model < (short)header->model_count; model++)
	{
		if (models[2*model + 1] > most)
			most = models[2*model + 1];
	}
	return (short)(most/3);
}

/* (port) a batch of a particle model's particles (build_sprite_mesh): room
for each particle's model as vertices once and triangles indexed (the
batch's indices are 16 bits from its first vertex: at most 65536 of them) */
void build_sprites_mesh_begin(
	struct build_sprite_data *data,
	short particle_count,
	void const *mesh,
	long bitmap_group_index,
	struct shader_effect_definition const *shader,
	unsigned long flags)
{
	struct h2_particle_mesh const *header = (struct h2_particle_mesh const *)mesh;
	unsigned short const *models = (unsigned short const *)(header + 1);
	real const *vertices = (real const *)(models + 2*header->model_count);
	unsigned short const *indices = (unsigned short const *)(vertices + 5*header->vertex_count);
	long most_vertices = 1, most_triangles = 1;
	short model;

	long rebased_count = 0;

	build_sprite_mesh_room.mesh = mesh;
	build_sprite_mesh_room.model_count = 0;
	for (model = 0; model < (short)header->model_count; model++)
	{
		long first = models[2*model], count = models[2*model + 1]/3*3, k;
		unsigned short low = 0xFFFF, high = 0;

		for (k = 0; k < count; k++)
		{
			unsigned short index = indices[first + k];

			if (index >= header->vertex_count)
				index = 0;
			if (index < low)
				low = index;
			if (index > high)
				high = index;
		}
		if (count > 0 && high - low + 1 > most_vertices)
			most_vertices = high - low + 1;
		if (count/3 > most_triangles)
			most_triangles = count/3;
		/* (its row in the tables, while they have room) */
		if (model == build_sprite_mesh_room.model_count && model < BUILD_SPRITE_MESH_MODELS &&
			rebased_count + count <= BUILD_SPRITE_MESH_INDICES && count > 0)
		{
			build_sprite_mesh_room.model_low[model] = low;
			build_sprite_mesh_room.model_high[model] = high;
			build_sprite_mesh_room.model_first[model] = (short)rebased_count;
			for (k = 0; k < count; k++)
			{
				unsigned short index = indices[first + k];

				build_sprite_mesh_room.rebased[rebased_count + k] =
					(unsigned short)((index >= header->vertex_count ? 0 : index) - low);
			}
			rebased_count += count;
			build_sprite_mesh_room.model_count = (short)(model + 1);
		}
	}
	build_sprites_begin(data, particle_count, bitmap_group_index, shader, flags);
	SET_FLAG(data->flags, _build_sprites_mesh_bit, TRUE);
	build_sprite_mesh_room.maximum_vertices = (long)particle_count*most_vertices;
	if (build_sprite_mesh_room.maximum_vertices > 65536)
		build_sprite_mesh_room.maximum_vertices = 65536;
	build_sprite_mesh_room.maximum_triangles = (long)particle_count*most_triangles;
}

unsigned long build_sprite_mesh_refused(
	void)
{
	unsigned long refused = build_sprite_mesh_refused_count;

	build_sprite_mesh_refused_count = 0;
	return refused;
}

void build_sprite_quad(
	struct build_sprite_data *data,
	real_point3d const corners[4],
	real_point2d const coordinates[4],
	real_argb_color const *color)
{
	struct bitmap_group *bitmap_group = bitmap_group_get(data->bitmap_group_index);
	struct bitmap_group_sequence *sequence;
	struct bitmap_group_sprite *sprite;
	struct bitmap_data *bitmap;
	struct build_sprite_group *group;
	short group_index, corner;
	struct build_sprite_vertex *out;
	pixel32 pixel;

	if (TEST_FLAG(data->flags, _build_sprites_screen_space_bit) || bitmap_group->sequences.count < 1)
		return;
	sequence = TAG_BLOCK_GET_ELEMENT(&bitmap_group->sequences, 0, struct bitmap_group_sequence);
	if (sequence->first_bitmap_index == NONE || sequence->sprites.count < 1)
		return;
	sprite = TAG_BLOCK_GET_ELEMENT(&sequence->sprites, 0, struct bitmap_group_sprite);
	if (sprite->bitmap_index == NONE)
		return;
	bitmap = TAG_BLOCK_GET_ELEMENT(&bitmap_group->bitmaps, sprite->bitmap_index, struct bitmap_data);
	group_index = build_sprite_get_group(data, bitmap);
	if (group_index == NONE)
		return;
	group = &data->groups[group_index];
	if (group->sprite_count + group->pad0A + 1 > data->maximum_sprite_count)
		return;
	pixel = real_argb_color_to_pixel32(color ? color : global_real_argb_white);
	out = &((struct build_sprite_vertex *)group->vertices)[NUMBER_OF_VERTICES_PER_QUADRILATERAL*(group->sprite_count + group->pad0A)];
	for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++, out++)
	{
		real_point3d point;

		matrix4x3_transform_point(&render.frustum.world_to_view, &corners[corner], &point);
		out->point = point;
		out->texture_coordinates.x = coordinates[corner].x;
		out->texture_coordinates.y = coordinates[corner].y;
		out->color = pixel;
		data->centroid.x += point.x*0.25f;
		data->centroid.y += point.y*0.25f;
		data->centroid.z += point.z*0.25f;
	}
	group->sprite_count++;
	data->sprite_count++;
}

void build_sprite_mesh(
	struct build_sprite_data *data,
	void const *mesh,
	short model,
	short orientation,
	short sequence_index,
	short sprite_index,
	real_point3d const *untransformed_origin,
	real_vector3d const *untransformed_direction,
	real rotation,
	real scale,
	real_argb_color const *color,
	real fade)
{
	struct h2_particle_mesh const *header = (struct h2_particle_mesh const *)mesh;
	unsigned short const *models = (unsigned short const *)(header + 1);
	real const *vertices = (real const *)(models + 2*header->model_count);
	unsigned short const *indices = (unsigned short const *)(vertices + 5*header->vertex_count);
	struct bitmap_group *bitmap_group = bitmap_group_get(data->bitmap_group_index);
	struct bitmap_group_sequence *sequence;
	struct bitmap_group_sprite *sprite;
	struct bitmap_data *bitmap;
	struct build_sprite_group *group;
	short group_index, first, count, triangle, triangle_count;
	real_point3d origin;
	real_vector3d direction, axes[3];
	real_vector3d rotated[2];
	real sine_value, cosine_value, alpha;
	pixel32 pixel;
	real u0, u1, v0, v1;

	if (!color)
		color = global_real_argb_white;
	if (header->model_count == 0 || TEST_FLAG(data->flags, _build_sprites_screen_space_bit) ||
		sequence_index < 0 || sequence_index >= bitmap_group->sequences.count)
		return;
	sequence = TAG_BLOCK_GET_ELEMENT(&bitmap_group->sequences, sequence_index, struct bitmap_group_sequence);
	if (sequence->first_bitmap_index == NONE || sprite_index < 0 || sprite_index >= sequence->sprites.count)
		return;
	sprite = TAG_BLOCK_GET_ELEMENT(&sequence->sprites, sprite_index, struct bitmap_group_sprite);
	if (sprite->bitmap_index == NONE)
		return;
	bitmap = TAG_BLOCK_GET_ELEMENT(&bitmap_group->bitmaps, sprite->bitmap_index, struct bitmap_data);
	group_index = build_sprite_get_group(data, bitmap);
	if (group_index == NONE)
		return;
	group = &data->groups[group_index];
	model = (short)(model % (short)header->model_count);
	if (model < 0)
		model = 0;
	first = (short)models[2*model];
	count = (short)models[2*model + 1];
	triangle_count = (short)(count/3);
	/* (room: its triangles as quads after the group's sprites and their
	extra quads, within the vertices build_sprites_begin's count made; a
	model batch's: its vertices and triangles after the batch's) */
	if (triangle_count <= 0)
		return;
	if (TEST_FLAG(data->flags, _build_sprites_mesh_bit) && mesh == build_sprite_mesh_room.mesh &&
		model < build_sprite_mesh_room.model_count)
	{
		if (build_sprite_mesh_room.vertex_count[group_index] + (build_sprite_mesh_room.model_high[model] -
				build_sprite_mesh_room.model_low[model] + 1) > build_sprite_mesh_room.maximum_vertices ||
			build_sprite_mesh_room.triangle_count[group_index] + triangle_count > build_sprite_mesh_room.maximum_triangles)
		{
			build_sprite_mesh_refused_count++;
			return;
		}
	}
	else if (TEST_FLAG(data->flags, _build_sprites_mesh_bit))
	{
		unsigned short low = 0xFFFF, high = 0;
		long k;

		for (k = 0; k < 3*(long)triangle_count; k++)
		{
			unsigned short index = indices[first + k];

			if (index >= header->vertex_count)
				index = 0;
			if (index < low)
				low = index;
			if (index > high)
				high = index;
		}
		if (build_sprite_mesh_room.vertex_count[group_index] + (high - low + 1) > build_sprite_mesh_room.maximum_vertices ||
			build_sprite_mesh_room.triangle_count[group_index] + triangle_count > build_sprite_mesh_room.maximum_triangles)
		{
			build_sprite_mesh_refused_count++;
			return;
		}
	}
	else if (group->sprite_count + group->pad0A + triangle_count > data->maximum_sprite_count)
	{
		build_sprite_mesh_refused_count++;
		return;
	}

	build_sprite_transform_origin_and_direction(data, 0, untransformed_origin, untransformed_direction, &origin, &direction);
	/* its axes in view space: z along its direction (perpendicular: its
	face toward the direction - a blast ring flat on the ground) or x
	(parallel), else the world's up; spun about that axis */
	if (orientation == _build_sprite_normal || magnitude_squared3d(&direction) < 1.0e-8f)
	{
		matrix4x3_transform_normal(&render.frustum.world_to_view, global_up3d, &direction);
		orientation = _build_sprite_perpendicular;
	}
	normalize3d(&direction);
	{
		real_vector3d any = fabs(direction.k) < 0.9f ? *global_up3d : *global_forward3d;
		real_vector3d side, other;

		cross_product3d(&direction, &any, &side);
		normalize3d(&side);
		cross_product3d(&direction, &side, &other);
		sine_cosine(rotation, &sine_value, &cosine_value);
		rotated[0].i = side.i*cosine_value + other.i*sine_value;
		rotated[0].j = side.j*cosine_value + other.j*sine_value;
		rotated[0].k = side.k*cosine_value + other.k*sine_value;
		rotated[1].i = other.i*cosine_value - side.i*sine_value;
		rotated[1].j = other.j*cosine_value - side.j*sine_value;
		rotated[1].k = other.k*cosine_value - side.k*sine_value;
	}
	if (orientation == _build_sprite_parallel)
	{
		axes[0] = direction;
		axes[1] = rotated[0];
		axes[2] = rotated[1];
	}
	else
	{
		axes[0] = rotated[0];
		axes[1] = rotated[1];
		axes[2] = direction;
	}

	pixel = real_argb_color_to_pixel32(color);
	if (data->shader && data->shader->framebuffer_blend_function &&
		!TEST_FLAG(data->shader->flags, _shader_effect_uses_nonlinear_tint_bit))
		alpha = fade*255.f;
	else
		alpha = (real)(pixel>>24)*fade;
	pixel = (pixel & 0x00ffffff) | ((unsigned long)(byte)alpha<<24);
	u0 = sprite->bounds.x0;
	u1 = sprite->bounds.x1;
	v0 = sprite->bounds.y0;
	v1 = sprite->bounds.y1;

	if (TEST_FLAG(data->flags, _build_sprites_mesh_bit) && mesh == build_sprite_mesh_room.mesh &&
		model < build_sprite_mesh_room.model_count && !mesh_check_on() &&
		build_sprite_mesh_room.model_high[model] - build_sprite_mesh_room.model_low[model] + 1 <= BUILD_SPRITE_MESH_LOCAL_VERTICES &&
		3*(long)triangle_count <= BUILD_SPRITE_MESH_LOCAL_INDICES)
	{
		/* (the same with the batch's tables: the model's vertices made on the
		stack by the same expressions, its indices its rebased ones plus the
		batch's first vertex, each copied whole into the batch's buffers -
		one stream of writes, not a scattered store each) */
		long base = build_sprite_mesh_room.vertex_count[group_index];
		unsigned short low = build_sprite_mesh_room.model_low[model], high = build_sprite_mesh_room.model_high[model];
		unsigned short const *rebased = &build_sprite_mesh_room.rebased[build_sprite_mesh_room.model_first[model]];
		struct build_sprite_vertex local_vertices[BUILD_SPRITE_MESH_LOCAL_VERTICES];
		unsigned short local_indices[BUILD_SPRITE_MESH_LOCAL_INDICES];
		struct build_sprite_vertex *out = local_vertices;
		long k, index_count = 3*(long)triangle_count;
		unsigned short which;

		for (which = low; ; which++, out++)
		{
			real const *v = &vertices[5*which];
			real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;

			out->point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
			out->point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
			out->point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
			out->texture_coordinates.x = u0 + (u1 - u0)*v[3];
			out->texture_coordinates.y = v0 + (v1 - v0)*v[4];
			out->color = pixel;
			if (which == high)
				break;
		}
		for (k = 0; k < index_count; k++)
			local_indices[k] = (unsigned short)(rebased[k] + base);
		{
			static int fast_check = -1;

			if (fast_check < 0)
				fast_check = getenv("HALO_SPRITE_MESH_FAST_CHECK") && atoi(getenv("HALO_SPRITE_MESH_FAST_CHECK"));
			if (fast_check)
			{
				/* (HALO_SPRITE_MESH_FAST_CHECK=1: each vertex and index as the
				scanning path makes them, compared bit for bit) */
				for (k = 0; k < index_count; k++)
				{
					unsigned short index = indices[first + k];

					if (index >= header->vertex_count)
						index = 0;
					mesh_check_count(local_indices[k] != (unsigned short)(short)(base + (index - low)));
				}
				for (which = low; ; which++)
				{
					real const *v = &vertices[5*which];
					real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;
					struct build_sprite_vertex before;

					memset(&before, 0, sizeof(before));
					before.point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
					before.point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
					before.point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
					before.texture_coordinates.x = u0 + (u1 - u0)*v[3];
					before.texture_coordinates.y = v0 + (v1 - v0)*v[4];
					before.color = pixel;
					mesh_check_count(memcmp(&before, &local_vertices[which - low], sizeof(before)) != 0);
					if (which == high)
						break;
				}
			}
		}
		csmemcpy(&((struct build_sprite_vertex *)group->vertices)[base], local_vertices,
			sizeof(local_vertices[0])*(size_t)(high - low + 1));
		csmemcpy(build_sprite_mesh_room.triangles[group_index] + 3*build_sprite_mesh_room.triangle_count[group_index],
			local_indices, sizeof(local_indices[0])*(size_t)index_count);
		build_sprite_mesh_room.vertex_count[group_index] += high - low + 1;
		build_sprite_mesh_room.triangle_count[group_index] += triangle_count;
		data->centroid.x += origin.x;
		data->centroid.y += origin.y;
		data->centroid.z += origin.z;
		group->sprite_count++;
		data->sprite_count++;
		return;
	}

	if (TEST_FLAG(data->flags, _build_sprites_mesh_bit))
	{
		/* (a model batch: the model's vertices, low to high, each made by
		the corners' expressions on the same values - the same bits - and
		its triangles' indices into them, after the batch's) */
		long base = build_sprite_mesh_room.vertex_count[group_index];
		short *out_triangles = build_sprite_mesh_room.triangles[group_index] + 3*build_sprite_mesh_room.triangle_count[group_index];
		struct build_sprite_vertex *out = &((struct build_sprite_vertex *)group->vertices)[base];
		unsigned short low = 0xFFFF, high = 0, which;
		long k;

		for (k = 0; k < 3*(long)triangle_count; k++)
		{
			unsigned short index = indices[first + k];

			if (index >= header->vertex_count)
				index = 0;
			if (index < low)
				low = index;
			if (index > high)
				high = index;
		}
		for (which = low; ; which++, out++)
		{
			real const *v = &vertices[5*which];
			real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;

			out->point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
			out->point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
			out->point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
			out->texture_coordinates.x = u0 + (u1 - u0)*v[3];
			out->texture_coordinates.y = v0 + (v1 - v0)*v[4];
			out->color = pixel;
			if (which == high)
				break;
		}
		for (k = 0; k < 3*(long)triangle_count; k++)
		{
			unsigned short index = indices[first + k];

			if (index >= header->vertex_count)
				index = 0;
			out_triangles[k] = (short)(base + (index - low));
			if (mesh_check_on())
			{
				/* (HALO_SPRITE_MESH_CHECK=1: each triangle's corner as the
				quads made it, compared bit for bit with the vertex its index
				names) */
				real const *v = &vertices[5*index];
				real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;
				struct build_sprite_vertex before;

				memset(&before, 0, sizeof(before));
				before.point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
				before.point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
				before.point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
				before.texture_coordinates.x = u0 + (u1 - u0)*v[3];
				before.texture_coordinates.y = v0 + (v1 - v0)*v[4];
				before.color = pixel;
				mesh_check_count(memcmp(&before, &((struct build_sprite_vertex *)group->vertices)[out_triangles[k]],
					sizeof(before)) != 0);
			}
		}
		build_sprite_mesh_room.vertex_count[group_index] += high - low + 1;
		build_sprite_mesh_room.triangle_count[group_index] += triangle_count;
		data->centroid.x += origin.x;
		data->centroid.y += origin.y;
		data->centroid.z += origin.z;
		group->sprite_count++;
		data->sprite_count++;
		return;
	}

	{
		short vertex_index = NUMBER_OF_VERTICES_PER_QUADRILATERAL*(group->sprite_count + group->pad0A);
		struct build_sprite_vertex *out = &((struct build_sprite_vertex *)group->vertices)[vertex_index];
		/* (each of the mesh's vertices made once a particle, the first time a
		corner names it, and copied to every corner that names it - the same
		expressions on the same values, so the same bits as made at each
		corner, as before: a mesh's vertices are shared by its triangles and
		each triangle is a quad of four corners, ~4 corners a vertex. Turf's
		steam and smoke: ~34,000 corners a frame, the particles' build 13 ms
		of the Vita's render) */
		enum { MESH_MADE_MAXIMUM = 1024 };
		static struct build_sprite_vertex made[MESH_MADE_MAXIMUM];
		static unsigned long made_stamp[MESH_MADE_MAXIMUM], stamp;
		unsigned short vertex_count = header->vertex_count;

		if (vertex_count <= MESH_MADE_MAXIMUM && ++stamp != 0)
		{
			for (triangle = 0; triangle < triangle_count; triangle++)
			{
				short corner;

				for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
				{
					unsigned short index = indices[first + 3*triangle + (corner < 3 ? corner : 2)];
					unsigned short which = index < vertex_count ? index : 0;
					struct build_sprite_vertex *vertex = &made[which];

					if (made_stamp[which] != stamp)
					{
						real const *v = &vertices[5*which];
						real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;

						vertex->point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
						vertex->point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
						vertex->point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
						vertex->texture_coordinates.x = u0 + (u1 - u0)*v[3];
						vertex->texture_coordinates.y = v0 + (v1 - v0)*v[4];
						vertex->color = pixel;
						made_stamp[which] = stamp;
					}
					*out = *vertex;
					if (mesh_check_on())
					{
						/* (HALO_SPRITE_MESH_CHECK=1: each corner made as
						before, compared bit for bit) */
						real const *v = &vertices[5*which];
						real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;
						struct build_sprite_vertex before;

						memset(&before, 0, sizeof(before));
						before.point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
						before.point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
						before.point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
						before.texture_coordinates.x = u0 + (u1 - u0)*v[3];
						before.texture_coordinates.y = v0 + (v1 - v0)*v[4];
						before.color = pixel;
						mesh_check_count(memcmp(&before, out, sizeof(before)) != 0);
					}
					out++;
				}
			}
		}
		else
		{
			if (!stamp)
				memset(made_stamp, 0, sizeof(made_stamp));
			for (triangle = 0; triangle < triangle_count; triangle++)
			{
				short corner;

				for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
				{
					unsigned short index = indices[first + 3*triangle + (corner < 3 ? corner : 2)];
					real const *v = &vertices[5*(index < header->vertex_count ? index : 0)];
					real x = v[0]*scale, y = v[1]*scale, z = v[2]*scale;

					out->point.x = origin.x + axes[0].i*x + axes[1].i*y + axes[2].i*z;
					out->point.y = origin.y + axes[0].j*x + axes[1].j*y + axes[2].j*z;
					out->point.z = origin.z + axes[0].k*x + axes[1].k*y + axes[2].k*z;
					out->texture_coordinates.x = u0 + (u1 - u0)*v[3];
					out->texture_coordinates.y = v0 + (v1 - v0)*v[4];
					out->color = pixel;
					out++;
				}
			}
		}
	}
	data->centroid.x += origin.x;
	data->centroid.y += origin.y;
	data->centroid.z += origin.z;
	group->sprite_count++;
	group->pad0A += triangle_count - 1;
	data->sprite_count++;
	return;
}
#endif

void build_sprite_prepare_for_window(void)
{
	char string[512];

	build_sprites_view_cull_report();

	if (debug_sprites)
	{
		sprintf(
			string,
			"   coverage: %.1f big sprites: %d",
			build_sprite_globals.screen_coverage,
			build_sprite_globals.big_sprite_count);
		render_debug_string(FALSE, string);
	}

	build_sprite_globals.screen_coverage = 0.f;
	build_sprite_globals.big_sprite_count = 0;
#ifdef HALO_LINUX
	sprite_trim_memo_window++;
#endif
	matrix4x3_transform_normal(
		&render.frustum.world_to_view,
		global_up3d,
		&build_sprite_globals.viewer_space_world_up);
	matrix4x3_transform_normal(
		&render.frustum.world_to_view,
		global_left3d,
		&build_sprite_globals.viewer_space_world_forward);
	return;
}

real build_sprite_compute_vertex_fade(
	short fade_mode,
	real_point3d const *viewer_space_point,
	real_vector3d const *viewer_space_normal)
{
	real fade = 1.f;

	if (fade_mode)
	{
		fade = fabs(dot_product3d(viewer_space_normal, (real_vector3d const *)viewer_space_point) /
			magnitude3d((real_vector3d const *)viewer_space_point));

		if (fade_mode == 2)
			fade = 1.f - fade;
	}

	return fade;
}

void build_sprite(
	struct build_sprite_data *data,
	short mode,
	short sequence_index,
	short sprite_index,
	real_point3d const *untransformed_origin,
	real_vector3d const *untransformed_direction,
	real rotation,
	real scale,
	real_argb_color const *color,
	real fade,
	unsigned long flags)
{
	struct bitmap_group *bitmap_group = bitmap_group_get(data->bitmap_group_index);

	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 418, untransformed_origin);
	match_assert(
		"c:\\halo\\SOURCE\\render\\render_sprite.c",
		419,
		mode==_build_sprite_normal ||
			(untransformed_direction && magnitude_squared3d(untransformed_direction)));

	if (!color)
		color = global_real_argb_white;

	if (data->sprite_count<data->maximum_sprite_count)
	{
		if (sequence_index>=0 && sequence_index<bitmap_group->sequences.count)
		{
		struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
			&bitmap_group->sequences,
			sequence_index,
			struct bitmap_group_sequence);

		if (sequence->first_bitmap_index!=NONE &&
			sprite_index>=0 && sprite_index<sequence->sprites.count)
		{
			struct bitmap_group_sprite *sprite = TAG_BLOCK_GET_ELEMENT(
				&sequence->sprites,
				sprite_index,
				struct bitmap_group_sprite);
			struct bitmap_data *bitmap;
			short group_index;

			match_vassert(
				"c:\\halo\\SOURCE\\render\\render_sprite.c",
				435,
				sprite->bitmap_index!=NONE,
				csprintf(
					temporary,
					"the bitmap group %s sequence %d sprite %d references bitmap -1 (tell matt).",
					tag_get_name(data->bitmap_group_index),
					sequence_index,
					sprite_index));

			bitmap = TAG_BLOCK_GET_ELEMENT(
				&bitmap_group->bitmaps,
				sprite->bitmap_index,
				struct bitmap_data);
			group_index = build_sprite_get_group(data, bitmap);
			if (group_index!=NONE)
			{
				struct build_sprite_group *group = &data->groups[group_index];

				if (group->sprite_count<data->maximum_sprite_count)
				{
#ifdef HALO_LINUX
					/* (port) after the trimmed sprites' extra quads */
					short vertex_index = NUMBER_OF_VERTICES_PER_QUADRILATERAL*(group->sprite_count + group->pad0A);
					short first_vertex_index = vertex_index;
					word extra_quads_before = group->pad0A;
					real trim_fraction = 1.f;
#else
					short vertex_index = NUMBER_OF_VERTICES_PER_QUADRILATERAL*group->sprite_count;
#endif
					real rotation_sine = 0.f;
					real rotation_cosine = 1.f;
					real_rectangle3d bounds = *global_null_rectangle3d;
					real_point3d transformed_origin;
					real_vector3d transformed_direction;
					real_matrix4x3 basis;
					pixel32 pixel;
					real alpha;
					short vertex;

					if (rotation!=0.f)
					{
#ifdef HALO_LINUX
						sine_cosine(rotation, &rotation_sine, &rotation_cosine);
#else
						rotation_sine = sine(rotation);
						rotation_cosine = cosine(rotation);
#endif
					}

					build_sprite_transform_origin_and_direction(
						data,
						flags,
						untransformed_origin,
						untransformed_direction,
						&transformed_origin,
						&transformed_direction);
					build_sprite_compute_basis(
						data,
						mode,
						flags,
						&transformed_origin,
						&transformed_direction,
						&basis);
					build_sprite_compute_scale(data, mode, flags, &transformed_origin, bitmap, &scale);

					if (data->shader &&
						data->shader->framebuffer_fade_mode &&
						mode!=_build_sprite_normal)
					{
						cross_product3d(&basis.forward, &basis.left, &basis.up);
						fade *= build_sprite_compute_vertex_fade(
							data->shader->framebuffer_fade_mode,
							&transformed_origin,
							&basis.up);
					}

					pixel = real_argb_color_to_pixel32(color);
					if (data->shader &&
						data->shader->framebuffer_blend_function &&
						!TEST_FLAG(
							data->shader->flags,
							_shader_effect_uses_nonlinear_tint_bit))
					{
						alpha = fade*255.f;
					}
					else
					{
						alpha = (real)(pixel>>24)*fade;
					}
					pixel = (pixel & 0x00ffffff) | ((unsigned long)(byte)alpha<<24);

					for (vertex = 0; vertex<NUMBER_OF_VERTICES_PER_QUADRILATERAL; vertex++)
					{
						real u = (((vertex>>1)^vertex)&1)
							? sprite->bounds.x1
							: sprite->bounds.x0;
						real v = (vertex&2) ? sprite->bounds.y0 : sprite->bounds.y1;
						real offset_x = u - (sprite->bounds.x0 + sprite->registration_point.x);
						real offset_y = (sprite->registration_point.y + sprite->bounds.y0) - v;
						real x, y;

#ifdef HALO_LINUX
						if (TEST_FLAG(flags, _build_sprite_true_aspect_bit) && bitmap->width > 0)
							sprite_true_aspect(sprite, bitmap, &offset_x, &offset_y);
#endif
						x = offset_x*rotation_cosine - offset_y*rotation_sine;
						y = offset_y*rotation_cosine + offset_x*rotation_sine;

						if (TEST_FLAG(flags, _build_sprite_u_mirror_bit))
							x = -x;
						if (TEST_FLAG(flags, _build_sprite_v_mirror_bit))
							y = -y;

						if (TEST_FLAG(data->flags, _build_sprites_screen_space_bit))
						{
							struct dynamic_screen_vertex *screen_vertex =
								&((struct dynamic_screen_vertex *)group->vertices)[vertex_index];

							screen_vertex->position.x = x*scale + transformed_origin.x;
							screen_vertex->position.y = y*scale + transformed_origin.y;
							screen_vertex->texture_coordinates.x = u;
							screen_vertex->texture_coordinates.y = v;
							screen_vertex->color = pixel;
						}
						else
						{
							struct build_sprite_vertex *sprite_vertex =
								&((struct build_sprite_vertex *)group->vertices)[vertex_index];
							real_point3d point;

							point.x = (basis.forward.i*x + basis.left.i*y)*scale +
								transformed_origin.x;
							point.y = (basis.forward.j*x + basis.left.j*y)*scale +
								transformed_origin.y;
							point.z = (basis.forward.k*x + basis.left.k*y)*scale +
								transformed_origin.z;
							if (point.x<bounds.x0)
								bounds.x0 = point.x;
							if (point.x>bounds.x1)
								bounds.x1 = point.x;
							if (point.y<bounds.y0)
								bounds.y0 = point.y;
							if (point.y>bounds.y1)
								bounds.y1 = point.y;
							if (point.z<bounds.z0)
								bounds.z0 = point.z;
							if (point.z>bounds.z1)
								bounds.z1 = point.z;
							sprite_vertex->point = point;
							sprite_vertex->texture_coordinates.x = u;
							sprite_vertex->texture_coordinates.y = v;
							sprite_vertex->color = pixel;
						}
						vertex_index++;
					}

#ifdef HALO_LINUX
					unsigned long long trim_at = build_sprite_split_sample ? vita_host_time_us() : 0;

					if (!TEST_FLAG(data->flags, _build_sprites_screen_space_bit) && sprite_trim_enabled())
					{
						int channels = sprite_trim_channels(data->shader);
						boolean octagon = sprite_trim_mode >= 2 && TEST_FLAG(data->pad22, group_index);
						struct sprite_trim_memo *memo = channels ? sprite_trim_memo_find(bitmap, sprite, channels, octagon) : NULL;
						void *resource;
						struct vita_sprite_texels texels;
						float texture_width, texture_height;
						float rectangle[4];
						real_point2d points[8];
						short point_count = -1;

						if (!channels)
							resource = NULL;
						else if (memo && memo->resource_known)
							resource = memo->resource;
						else
						{
							resource = _texture_cache_bitmap_get_hardware_format(bitmap, FALSE, FALSE);
							if (memo)
							{
								memo->resource = resource;
								memo->resource_known = TRUE;
							}
						}

						rectangle[0] = sprite->bounds.x0;
						rectangle[1] = sprite->bounds.y0;
						rectangle[2] = sprite->bounds.x1;
						rectangle[3] = sprite->bounds.y1;
						/* (perf/vita-gpu-effects: the small test first - most
						particle sprites are under the size, and the fog test
						transforms four corners; either one leaves the quad
						whole, so the same quads. HALO_VITA_GPU_PARTICLES=0 the
						fog first, as before) */
						boolean small_first = halo_vita_gpu_particles();

						if (small_first)
						{
							if (resource)
							{
								/* (only sprites at least HALO_SPRITE_TRIM_MIN_PIXELS
								across on screen, default 32, in front of the near
								plane: a small sprite's cut corners land on the
								GPU's sub-pixel grid apart from where its texels
								map, and its edge pixels sample a little elsewhere;
								small sprites are little of the fill) */
								struct build_sprite_vertex const *corners =
									&((struct build_sprite_vertex *)group->vertices)[first_vertex_index];
								real x0 = 1.0e30f, x1 = -1.0e30f, y0 = 1.0e30f, y1 = -1.0e30f;
								short corner;

								for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
								{
									real depth = -corners[corner].point.z;
									real x, y;

									if (depth <= render.frustum.z_near)
									{
										x0 = y0 = 0.f;
										x1 = y1 = -1.f;
										break;
									}
									x = corners[corner].point.x*render.frustum.projection_world_to_screen.i/depth;
									y = corners[corner].point.y*render.frustum.projection_world_to_screen.j/depth;
									x0 = MIN(x0, x); x1 = MAX(x1, x);
									y0 = MIN(y0, y); y1 = MAX(y1, y);
								}
								if (x1 - x0 < sprite_trim_minimum_pixels || y1 - y0 < sprite_trim_minimum_pixels)
								{
									resource = NULL;
									sprite_trim_small++;
								}
							}
							/* (only where the cut quad's corners get the fog the
							whole quad interpolates to there) */
							if (resource && !sprite_trim_fog_linear(
								&((struct build_sprite_vertex *)group->vertices)[first_vertex_index]))
							{
								resource = NULL;
								sprite_trim_fogged++;
							}
						}
						else
						{
						/* (only where the cut quad's corners get the fog the
						whole quad interpolates to there) */
						if (resource && !sprite_trim_fog_linear(
							&((struct build_sprite_vertex *)group->vertices)[first_vertex_index]))
						{
							resource = NULL;
							sprite_trim_fogged++;
						}
						if (resource)
						{
							/* (only sprites at least HALO_SPRITE_TRIM_MIN_PIXELS
							across on screen, default 32, in front of the near
							plane: a small sprite's cut corners land on the
							GPU's sub-pixel grid apart from where its texels
							map, and its edge pixels sample a little elsewhere;
							small sprites are little of the fill) */
							struct build_sprite_vertex const *corners =
								&((struct build_sprite_vertex *)group->vertices)[first_vertex_index];
							real x0 = 1.0e30f, x1 = -1.0e30f, y0 = 1.0e30f, y1 = -1.0e30f;
							short corner;

							for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
							{
								real depth = -corners[corner].point.z;
								real x, y;

								if (depth <= render.frustum.z_near)
								{
									x0 = y0 = 0.f;
									x1 = y1 = -1.f;
									break;
								}
								x = corners[corner].point.x*render.frustum.projection_world_to_screen.i/depth;
								y = corners[corner].point.y*render.frustum.projection_world_to_screen.j/depth;
								x0 = MIN(x0, x); x1 = MAX(x1, x);
								y0 = MIN(y0, y); y1 = MAX(y1, y);
							}
							if (x1 - x0 < sprite_trim_minimum_pixels || y1 - y0 < sprite_trim_minimum_pixels)
							{
								resource = NULL;
								sprite_trim_small++;
							}
						}
						}
						if (resource && memo && memo->polygon_known)
						{
							point_count = memo->point_count;
							if (point_count > 0)
								memcpy(points, memo->points, point_count * sizeof(points[0]));
							/* (HALO_SPRITE_TRIM_MEMO_CHECK=1: worked out again and
							compared, the differences counted in the sprite-trim line) */
							if (sprite_trim_memo_check())
							{
								real_point2d again[8];
								short again_count = -1;
								void *again_resource = _texture_cache_bitmap_get_hardware_format(bitmap, FALSE, FALSE);

								if (again_resource &&
									vita_sprite_texel_bounds(again_resource, rectangle, channels, &texels, &texture_width, &texture_height))
									again_count = sprite_trim_polygon(sprite, &texels, texture_width, texture_height, octagon, again);
								sprite_trim_memo_checked++;
								if (again_resource != resource || again_count != point_count ||
									(point_count > 0 && memcmp(again, points, point_count * sizeof(points[0]))))
									sprite_trim_memo_differed++;
							}
						}
						else if (resource)
						{
							if (vita_sprite_texel_bounds(resource, rectangle, channels, &texels, &texture_width, &texture_height))
								point_count = sprite_trim_polygon(sprite, &texels, texture_width, texture_height, octagon, points);
							if (memo)
							{
								memo->point_count = point_count;
								if (point_count > 0)
									memcpy(memo->points, points, point_count * sizeof(points[0]));
								memo->polygon_known = TRUE;
							}
						}
						sprite_trim_sprites++;
						if (point_count >= 0)
						{
							struct build_sprite_vertex *sprite_vertices =
								&((struct build_sprite_vertex *)group->vertices)[first_vertex_index];
							real full_area = (real)fabs((sprite->bounds.x1 - sprite->bounds.x0)*(sprite->bounds.y1 - sprite->bounds.y0));
							short quad_count = point_count >= 4 ? (point_count - 1)/2 : 1;
							short quad, corner;

							sprite_trim_trimmed++;
							if (!point_count)
							{
								/* nothing can show: four copies of one point */
								sprite_trim_empty++;
								trim_fraction = 0.f;
								for (corner = 1; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
									sprite_vertices[corner] = sprite_vertices[0];
							}
							else
							{
								struct build_sprite_vertex first_vertex = sprite_vertices[0];

								trim_fraction = full_area > 0.f ? sprite_trim_polygon_area(points, point_count)/full_area : 1.f;
								for (quad = 0; quad < quad_count; quad++)
								{
									for (corner = 0; corner < NUMBER_OF_VERTICES_PER_QUADRILATERAL; corner++)
									{
										/* a fan from point 0: (0 1 2 3) (0 3 4 5) (0 5 6 7) */
										short point_index = corner == 0 ? 0 : MIN(2*quad + corner, point_count - 1);
										struct build_sprite_vertex *sprite_vertex =
											&sprite_vertices[quad*NUMBER_OF_VERTICES_PER_QUADRILATERAL + corner];
										real u = points[point_index].x;
										real v = points[point_index].y;
										real offset_x = u - (sprite->bounds.x0 + sprite->registration_point.x);
										real offset_y = (sprite->registration_point.y + sprite->bounds.y0) - v;
										real x, y;

#ifdef HALO_LINUX
										if (TEST_FLAG(flags, _build_sprite_true_aspect_bit) && bitmap->width > 0)
											sprite_true_aspect(sprite, bitmap, &offset_x, &offset_y);
#endif
										x = offset_x*rotation_cosine - offset_y*rotation_sine;
										y = offset_y*rotation_cosine + offset_x*rotation_sine;

										if (TEST_FLAG(flags, _build_sprite_u_mirror_bit))
											x = -x;
										if (TEST_FLAG(flags, _build_sprite_v_mirror_bit))
											y = -y;
										sprite_vertex->point.x = (basis.forward.i*x + basis.left.i*y)*scale +
											transformed_origin.x;
										sprite_vertex->point.y = (basis.forward.j*x + basis.left.j*y)*scale +
											transformed_origin.y;
										sprite_vertex->point.z = (basis.forward.k*x + basis.left.k*y)*scale +
											transformed_origin.z;
										sprite_vertex->texture_coordinates.x = u;
										sprite_vertex->texture_coordinates.y = v;
										sprite_vertex->color = first_vertex.color;
									}
								}
								group->pad0A += quad_count - 1;
								vertex_index = first_vertex_index + quad_count*NUMBER_OF_VERTICES_PER_QUADRILATERAL;
							}
						}
					}
					if (trim_at)
						build_sprite_split_trim_us += vita_host_time_us() - trim_at;
#endif
					data->centroid.x += transformed_origin.x;
					data->centroid.y += transformed_origin.y;
					data->centroid.z += transformed_origin.z;
					group->sprite_count++;
					data->sprite_count++;

					if (!TEST_FLAG(data->flags, _build_sprites_screen_space_bit))
					{
						real coverage = render_frustum_cube_view_fraction(&render.frustum, &bounds);

						build_sprite_globals.screen_coverage += coverage;
#ifdef HALO_LINUX
						sprite_trim_area_full += coverage;
						sprite_trim_area_kept += coverage*trim_fraction;
#endif
						if (coverage>0.5f && build_sprite_globals.big_sprite_count++>10)
						{
							group->sprite_count--;
							data->sprite_count--;
#ifdef HALO_LINUX
							group->pad0A = extra_quads_before;
							vertex_index = first_vertex_index + NUMBER_OF_VERTICES_PER_QUADRILATERAL;
#endif
						}

						if (debug_sprites)
						{
							struct build_sprite_vertex *vertices =
								(struct build_sprite_vertex *)group->vertices;
							real_point3d point0;
							real_point3d point1;
							real_point3d point2;
							real_point3d point3;

							matrix4x3_transform_point(
								&render.frustum.view_to_world,
								&vertices[vertex_index - 4].point,
								&point0);
							matrix4x3_transform_point(
								&render.frustum.view_to_world,
								&vertices[vertex_index - 3].point,
								&point1);
							matrix4x3_transform_point(
								&render.frustum.view_to_world,
								&vertices[vertex_index - 2].point,
								&point2);
							matrix4x3_transform_point(
								&render.frustum.view_to_world,
								&vertices[vertex_index - 1].point,
								&point3);
							rasterizer_debug_line(&point0, &point1, global_real_argb_white);
							rasterizer_debug_line(&point0, &point2, global_real_argb_white);
							rasterizer_debug_line(&point2, &point3, global_real_argb_white);
							rasterizer_debug_line(&point3, &point1, global_real_argb_white);
						}
					}
				}
			}
		}
		}
	}
	else
	{
		error(_error_silent, "build_sprite sprite count exceeded.");
	}
	return;
}

void build_sprite_rotational(
	struct build_sprite_data *data,
	unsigned long flags,
	short sequence_index,
	short sprite_index,
	real_point3d const *untransformed_origin,
	real_vector3d const *untransformed_axis_of_rotation,
	real rotation,
	real scale,
	real_argb_color const *color,
	real fade)
{
	real_point3d transformed_origin;
	real_vector3d transformed_axis_of_rotation;
	real const quarter_circle = _pi/2;
	real fraction;
	real angle;
	real sprite_rotation;

	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 646, data);
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 647, untransformed_origin);
	match_assert(
		"c:\\halo\\SOURCE\\render\\render_sprite.c",
		648,
		untransformed_axis_of_rotation);

	if (!color)
		color = global_real_argb_white;

	build_sprite_transform_origin_and_direction(
		data,
		flags & FLAG(_build_sprite_rotational_viewer_space_bit),
		untransformed_origin,
		untransformed_axis_of_rotation,
		&transformed_origin,
		&transformed_axis_of_rotation);

	angle = angle_between_vectors3d(
		(real_vector3d const *)&transformed_origin,
		&transformed_axis_of_rotation) - quarter_circle;
	fraction = angle*angle/(quarter_circle*quarter_circle);
	fraction = PIN(fraction, 0.f, 1.f);
	/* port: the edge-on sprite is in the next sequence and the face-on in
	this one, which a Custom Edition map's bitmap may not have, or have no
	sprites in (foundation's, Hornets Nest's): without the next, the face-on
	sprite alone; without this one, neither (each read past the bitmap's
	sequences and took a sprite modulo a count of zero) */
	{
		struct tag_block const *sequences = &bitmap_group_get(data->bitmap_group_index)->sequences;

		if (!VALID_INDEX(sequence_index, sequences->count) ||
			TAG_BLOCK_GET_ELEMENT(sequences, sequence_index, struct bitmap_group_sequence)->sprites.count <= 0)
		{
			return;
		}
		if (sequence_index+1 >= sequences->count ||
			TAG_BLOCK_GET_ELEMENT(sequences, sequence_index+1, struct bitmap_group_sequence)->sprites.count <= 0)
		{
			fraction = 0.f;
		}
	}

	if (fraction>0.05f)
	{
		struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
			&bitmap_group_get(data->bitmap_group_index)->sequences,
			sequence_index+1,
			struct bitmap_group_sequence);
		short sprite_count = (short)sequence->sprites.count;
		unsigned long edge_flags = FLAG(_build_sprite_viewer_space_bit);
		short edge_sprite_index;

		if (TEST_FLAG(flags, _build_sprite_rotational_sideways_rotation_animates_bit))
		{
			edge_sprite_index = (short)(fmod(
				sprite_count*one_over_full_circle*rotation + 0.5f,
				(real)sprite_count) + sprite_index);
			sprite_rotation = 0.f;
			if (angle<0.f)
				edge_sprite_index = sprite_count-sprite_index;
		}
		else
		{
			edge_sprite_index = sprite_index;
			sprite_rotation = rotation;
			if (angle<0.f)
				SET_FLAG(edge_flags, _build_sprite_u_mirror_bit, TRUE);
		}

		build_sprite(
			data,
			_build_sprite_normal,
			sequence_index+1,
			edge_sprite_index,
			&transformed_origin,
			NULL,
			sprite_rotation,
			scale,
			color,
			fraction*fade,
			edge_flags);
	}

	fraction = 1.f-fraction;
	if (fraction>0.05f)
	{
		struct bitmap_group_sequence *sequence = TAG_BLOCK_GET_ELEMENT(
			&bitmap_group_get(data->bitmap_group_index)->sequences,
			sequence_index,
			struct bitmap_group_sequence);
		short sprite_count = (short)sequence->sprites.count;

		build_sprite(
			data,
			_build_sprite_normal,
			sequence_index,
			(short)fmod(
				sprite_count*one_over_full_circle*rotation + 0.5f,
				(real)sprite_count),
			&transformed_origin,
			NULL,
			arctangent(
				transformed_axis_of_rotation.j,
				transformed_axis_of_rotation.i),
			scale,
			color,
			fraction*fade,
			FLAG(_build_sprite_viewer_space_bit));
	}
	return;
}

/* ---------- private code */

static void build_sprite_transform_origin_and_direction(
	struct build_sprite_data const *data,
	unsigned long flags,
	real_point3d const *untransformed_origin,
	real_vector3d const *untransformed_direction,
	real_point3d *transformed_origin,
	real_vector3d *transformed_direction)
{
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 74, data);
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 75, untransformed_origin);
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 76, transformed_origin);
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 77, transformed_direction);

	if (TEST_FLAG(data->flags, _build_sprites_screen_space_bit))
	{
		real_vector3d unused_view_vector;

		render_camera_screen_to_view(
			&render.camera,
			&render.frustum,
			(real_point2d const *)untransformed_origin,
			&unused_view_vector);
		match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 84, !untransformed_direction);
	}
	else if (TEST_FLAG(flags, _build_sprite_viewer_space_bit))
	{
		*transformed_origin = *untransformed_origin;
		if (untransformed_direction)
			*transformed_direction = *untransformed_direction;
	}
	else
	{
		matrix4x3_transform_point(
			&render.frustum.world_to_view,
			untransformed_origin,
			transformed_origin);
		if (untransformed_direction)
			matrix4x3_transform_normal(
				&render.frustum.world_to_view,
				untransformed_direction,
				transformed_direction);
	}
	return;
}

#ifdef HALO_LINUX
static void sprite_true_aspect(struct bitmap_group_sprite const *sprite, struct bitmap_data const *bitmap, real *x, real *y)
{
	real aspect = (real)bitmap->height/(real)bitmap->width;
	real across = sprite->bounds.x1 - sprite->bounds.x0;
	real down = (sprite->bounds.y1 - sprite->bounds.y0)*aspect;
	real longest = across > down ? across : down;

	*y *= aspect;
	if (longest > 0.f)
	{
		*x /= longest;
		*y /= longest;
	}
}
#endif

static void build_sprite_compute_scale(
	struct build_sprite_data const *data,
	short mode,
	unsigned long flags,
	real_point3d const *origin,
	struct bitmap_data const *bitmap,
	real *scale)
{
	if (TEST_FLAG(data->flags, _build_sprites_screen_space_bit))
	{
		if (*scale == 0.f)
			*scale = 1.f;
	}
	else if (mode == _build_sprite_normal && *scale == 0.f)
	{
		*scale = -(origin->z / render.frustum.projection_world_to_screen.i);
	}

	*scale = bitmap->width * *scale;
	return;
}

static short build_sprite_get_group(
	struct build_sprite_data *data,
	struct bitmap_data *bitmap)
{
	/* Name, type and function scope from the 2003 PC demo PDB and the HCEX PDB (static local
	   unsigned char warned). Neither PDB records the block: placing it at the top of the function
	   is unattested. January corroborates: its one-byte .bss is referenced only here. */
	static boolean warned;
	short group_index;

	for (group_index = 0; group_index < data->group_count; group_index++)
	{
		if (data->groups[group_index].bitmap == bitmap)
			break;
	}

	match_vassert(
		"c:\\halo\\SOURCE\\render\\render_sprite.c",
		275,
		group_index < data->group_count ||
			data->group_count < MAXIMUM_BUILD_SPRITE_GROUPS,
		csprintf(
			temporary,
			"a build_sprites_begin call can accomodate at most %d bitmaps",
			MAXIMUM_BUILD_SPRITE_GROUPS));

	if (group_index < data->group_count ||
		data->group_count < MAXIMUM_BUILD_SPRITE_GROUPS)
	{
		if (group_index >= data->group_count)
		{
			struct build_sprite_group *group = &data->groups[group_index];

			data->group_count++;
			group->bitmap = bitmap;
			if (_texture_cache_bitmap_get_hardware_format(bitmap, FALSE, TRUE))
			{
				rasterizer_globals.current_lock_operation = _rasterizer_lock_sprite;
#ifdef HALO_LINUX
				/* (port) room for every sprite as an octagon's three quads
				when sprites are trimmed (above); one quad each if that much
				is not free */
				group->vertex_buffer_index = NONE;
				group->pad0A = 0;
				if (TEST_FLAG(data->flags, _build_sprites_mesh_bit))
				{
					/* (a particle model batch: its vertices and its triangles) */
					long triangle_buffer_index = NONE;

					build_sprite_mesh_room.vertex_count[group_index] = 0;
					build_sprite_mesh_room.triangle_count[group_index] = 0;
					build_sprite_mesh_room.triangles[group_index] = NULL;
					group->vertex_buffer_index = rasterizer_dynamic_vertices_new(6, build_sprite_mesh_room.maximum_vertices);
					if (group->vertex_buffer_index != NONE)
						triangle_buffer_index = rasterizer_dynamic_triangles_new(build_sprite_mesh_room.maximum_triangles);
					if (triangle_buffer_index != NONE)
						build_sprite_mesh_room.triangles[group_index] = rasterizer_dynamic_triangles_lock(triangle_buffer_index);
					if (!build_sprite_mesh_room.triangles[group_index] && group->vertex_buffer_index != NONE)
					{
						if (triangle_buffer_index != NONE)
						{
							rasterizer_dynamic_triangles_unlock(triangle_buffer_index);
							rasterizer_dynamic_triangles_delete(triangle_buffer_index);
						}
						rasterizer_dynamic_vertices_delete(group->vertex_buffer_index);
						group->vertex_buffer_index = NONE;
					}
					build_sprite_mesh_room.triangle_buffer_index[group_index] = triangle_buffer_index;
				}
				else if (!TEST_FLAG(data->flags, _build_sprites_screen_space_bit) && sprite_trim_enabled() >= 2 &&
					sprite_trim_channels(data->shader) && !sprite_trim_zsprite(data->shader) &&
					data->maximum_sprite_count <= 2700 &&
					rasterizer_dynamic_vertices_available(6) >=
						3*NUMBER_OF_VERTICES_PER_QUADRILATERAL*(long)data->maximum_sprite_count + 4096)
				{
					group->vertex_buffer_index = rasterizer_dynamic_vertices_new(
						6, 3*NUMBER_OF_VERTICES_PER_QUADRILATERAL*data->maximum_sprite_count);
					if (group->vertex_buffer_index != NONE)
						SET_FLAG(data->pad22, group_index, TRUE);
				}
				if (group->vertex_buffer_index == NONE && !TEST_FLAG(data->flags, _build_sprites_mesh_bit))
#endif
				group->vertex_buffer_index = rasterizer_dynamic_vertices_new(
					TEST_FLAG(data->flags, _build_sprites_screen_space_bit) ? 8 : 6,
					NUMBER_OF_VERTICES_PER_QUADRILATERAL*data->maximum_sprite_count);
				if (group->vertex_buffer_index != NONE)
				{
					group->vertices = rasterizer_dynamic_vertices_lock(
						group->vertex_buffer_index);
					match_assert(
						"c:\\halo\\SOURCE\\render\\render_sprite.c",
						294,
						group->vertices);
				}
				else
				{
					if (!warned)
					{
						error(
							_error_silent,
							"build_sprite failed to allocate dynamic vertices");
						warned = TRUE;
					}
					group->vertices = NULL;
				}
				rasterizer_globals.current_lock_operation = _rasterizer_lock_none;
			}
			else
			{
				group->vertices = NULL;
			}
			group->sprite_count = 0;
		}
	}
	else
	{
		group_index = NONE;
	}

	if (group_index != NONE && !data->groups[group_index].vertices)
	{
		group_index = NONE;
	}

	return group_index;
}

static void build_sprite_compute_basis(
	struct build_sprite_data const *data,
	short mode,
	unsigned long flags,
	real_point3d const *origin,
	real_vector3d const *transformed_direction,
	real_matrix4x3 *basis)
{
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 116, data);
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 117, origin);
	match_assert("c:\\halo\\SOURCE\\render\\render_sprite.c", 118, basis);

	if (TEST_FLAG(data->flags, _build_sprites_screen_space_bit))
	{
		match_vassert(
			"c:\\halo\\SOURCE\\render\\render_sprite.c",
			122,
			mode == _build_sprite_normal,
			"build_sprite only supports normal sprites in screen space.");
	}
	else if (mode == _build_sprite_normal)
	{
		basis->forward.i = 1.f;
		basis->forward.j = 0.f;
		basis->forward.k = 0.f;
		basis->left.i = 0.f;
		basis->left.j = 1.f;
		basis->left.k = 0.f;
	}
	else if (mode == _build_sprite_parallel)
	{
		basis->forward = *transformed_direction;
		normalize3d(&basis->forward);
		cross_product3d((real_vector3d const *)origin, &basis->forward, &basis->left);
		normalize3d(&basis->left);
	}
	else if (mode == _build_sprite_perpendicular)
	{
		real_vector3d const *reference = &build_sprite_globals.viewer_space_world_up;
		real dot = dot_product3d(transformed_direction, reference);

		if (dot*dot > magnitude_squared3d(transformed_direction)*0.99f)
			reference = &build_sprite_globals.viewer_space_world_forward;

		cross_product3d(transformed_direction, reference, &basis->forward);
		normalize3d(&basis->forward);
		basis->left = basis->forward;
		basis->up = *transformed_direction;
		normalize3d(&basis->up);
		rotate_vector_about_axis(&basis->left, &basis->up, -1.f, 0.f);
	}
	else
	{
		match_vassert("c:\\halo\\SOURCE\\render\\render_sprite.c", 172, FALSE, NULL);
	}
	return;
}
