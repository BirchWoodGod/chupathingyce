/*
OBJECT_LIGHTS.C

symbols in this file:
00128730 0030:
	_texture_cache_bitmap_load (0000)
00128760 0020:
	_shade_scalar (0000)
00128780 0040:
	_shade_vector2d (0000)
001287C0 0060:
	_shade_vector3d (0000)
00128820 0100:
	_sample_lightmap (0000)
00128920 00f0:
	_sample_diffuse_texture (0000)
00128A10 0020:
	_should_render_lights (0000)
00128A30 00c0:
	_lights_initialize (0000)
00128AF0 0010:
	_lights_dispose (0000)
00128B00 0030:
	_lights_initialize_for_new_map (0000)
00128B30 0020:
	_lights_dispose_from_old_map (0000)
00128B50 0010:
	_lights_enable (0000)
00128B60 0040:
	_light_delete (0000)
00128BA0 0060:
	_light_build_cluster_array (0000)
00128C00 00d0:
	_object_get_self_illumination (0000)
00128CD0 0260:
	_light_particle (0000)
00128F30 0060:
	_light_disconnect_from_map (0000)
00128F90 00b0:
	_lights_disconnect_from_structure_bsp (0000)
00129040 0020:
	_light_attenuation (0000)
00129060 00a0:
	_brighten_real_rgb_color (0000)
00129100 0020:
	_cluster_get_first_light (0000)
00129120 0020:
	_cluster_get_next_light (0000)
00129140 0040:
	_light_marker_begin (0000)
00129180 0060:
	_light_unmarked (0000)
001291E0 0060:
	_light_mark (0000)
00129240 0040:
	_light_marker_end (0000)
00129280 0110:
	_render_debug_light (0000)
00129390 00e0:
	_lights_queue_lens_flare (0000)
00129470 0230:
	_find_point_lights_for_object_in_cluster (0000)
001296A0 0400:
	_build_distant_lights (0000)
00129AA0 00f0:
	_light_compute_bounding_sphere (0000)
00129B90 00e0:
	_light_get_bounding_sphere (0000)
00129C70 01d0:
	_lights_render_diffuse (0000)
00129E40 0150:
	_lights_render_specular (0000)
00129F90 02d0:
	_lights_illumination_at_point (0000)
0012A260 0110:
	_lights_prepare_for_object_dynamic (0000)
0012A370 03b0:
	_lights_distant_lighting_at_point (0000)
0012A720 0280:
	_light_reconnect_to_map (0000)
0012A9A0 0060:
	_lights_reconnect_to_structure_bsp (0000)
0012AA00 00e0:
	_light_new (0000)
0012AAE0 00f0:
	_light_new_unattached (0000)
0012ABD0 0960:
	_lights_preprocess_scene (0000)
0012B530 0340:
	_lights_prepare_for_object_static (0000)
002896C0 00b0:
	_default_object_lighting (0000)
00289770 0021:
	??_C@_0CB@NDAECIIM@c?3?2halo?2source?2objects?2objects?4h@ (0000)
00289798 00b9:
	??_C@_0LJ@HECDDFBP@material?9?$DOlightmap_vertices?4type@ (0000)
00289854 0027:
	??_C@_0CH@GHJLLMCD@c?3?2halo?2SOURCE?2objects?2object_li@ (0000)
00289880 0095:
	??_C@_0JF@BFHNCHBA@material?9?$DOvertices?4type?$DN?$DN_raster@ (0000)
00289918 002c:
	??_C@_0CM@CCFOPHPG@couldn?8t?5allocate?5memory?5for?5obj@ (0000)
00289944 0014:
	??_C@_0BE@MMBBLMKK@lights_game_globals?$AA@ (0000)
00289958 000b:
	??_C@_0L@PNIBKHKO@light_data?$AA@ (0000)
00289964 000f:
	??_C@_0P@MLOLKFEJ@lights?5globals?$AA@ (0000)
00289974 0007:
	??_C@_06IDBEMGIK@lights?$AA@ (0000)
0028997C 003b:
	??_C@_0DL@OAOFOGFN@TEST_FLAG?$CIlight?9?$DOflags?0?5_point_l@ (0000)
002899B8 0023:
	??_C@_0CD@CEANBCDI@?$CBlights_globals?4marker_initializ@ (0000)
002899DC 0022:
	??_C@_0CC@DMOOLGHL@lights_globals?4marker_initialize@ (0000)
00289A00 0004:
	__real@3f34fdf4 (0000)
00289A04 003c:
	??_C@_0DM@NOKGCMAM@?$CBTEST_FLAG?$CIlight?9?$DOflags?0?5_point_@ (0000)
00289A40 002a:
	??_C@_0CK@JMHDKADE@lens_flare_parameters?4light_iden@ (0000)
00289A6C 0035:
	??_C@_0DF@MMLEIBDB@light?9?$DOcolor?4blue?5?$DO?$DN0?40f?5?$CG?$CG?5ligh@ (0000)
00289AA4 0035:
	??_C@_0DF@KFPEGOCE@light?9?$DOcolor?4green?$DO?$DN0?40f?5?$CG?$CG?5ligh@ (0000)
00289ADC 0033:
	??_C@_0DD@NIPJINKE@light?9?$DOcolor?4red?5?$DO?$DN0?40f?5?$CG?$CG?5light@ (0000)
00289B10 0004:
	__real@bf3504f3 (0000)
0030B388 0605:
	_data_0030b388 (0000)
	_object_light_ambient_base (05f8)
	_object_light_ambient_scale (05fc)
	_object_light_secondary_scale (0600)
	_object_light_interpolate (0604)
00456E94 0004:
	_lights_game_globals (0000)
*/

/* ---------- headers */

/* objects.h lies in this unit's own directory, so January's __FILE__ for it was the absolute
   path (see OBJECTS_H_FILE in objects.h) */
#define OBJECTS_H_FILE "c:\\halo\\source\\objects\\objects.h"

#ifdef HALO_LINUX
#include "h2_lighting.h"
#include "h2_world.h"
#ifdef HALO_LINUX
#include "../../port/linux/game/h2_level_fast.h" /* (perf/ce-floor-2) the Halo 2 level tests inline */
#endif
#endif
#include "cseries/cseries.h"
#ifdef HALO_LINUX
#include "render_epoch.h"
#endif
#ifdef HALO_LINUX
/* (port) a light's flags are written by both the tick (connected to the
map) and the render (attached to the first-person weapon): a plain
read-modify-write from either loses the other's bit, and the tick then
reconnects a light it believes disconnected (the assertion at 0x4F9) */
#define LIGHT_SET_FLAG(light, bit, value) \
	((void)((value) ? __atomic_fetch_or(&(light)->flags, FLAG(bit), __ATOMIC_RELAXED) : \
		__atomic_fetch_and(&(light)->flags, ~FLAG(bit), __ATOMIC_RELAXED)))
#else
#define LIGHT_SET_FLAG(light, bit, value) SET_FLAG((light)->flags, bit, value)
#endif

#include "cseries/errors.h"
#include "cseries/profile.h"
#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_group_lookup.h"
#include "bitmaps/bitmaps_sampling.h"
#include "bitmaps/bitmap_utilities.h"
#include "effects/decals.h"
#include "math/real_math.h"
#include "cache/texture_cache.h"
#include "game/game.h"
#include "game/game_engine.h"
#include "interface/first_person_weapons.h"
#include "math/periodic_functions.h"
#include "memory/data.h"
#include "objects/light_definitions.h"
#include "objects/object_lights.h"
#include "objects/object_lights_rendering.h"
#include "objects/objects.h"
#include "render/render.h"
#include "render/render_debug.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_environment.h"
#include "rasterizer/rasterizer_geometry.h"
#include "rasterizer/rasterizer_geometry_environment.h"
#include "rasterizer/rasterizer_lights.h"
#include "saved games/game_state.h"
#include "scenario/scenario.h"
#include "scenario/sky_definitions.h"
#include <string.h>
#include "shaders/shader_definitions.h"
#include "structures/cluster_partitions.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_render.h"
#include "structures/structure_render_lights.h"
#include "structures/structures.h"
#include "structures/structure_vector_tests.h"
#include "structures/structure_visibility.h"
#include "tag_files/tag_groups.h"
#include "models/model_definitions.h"
#include "units/units.h"
#ifdef HALO_LINUX
#include <stdlib.h>
#include <string.h>
#include "cache/cache_files.h"
#include "game/players.h"
void platform_log(const char *format, ...);
#endif
#ifdef HALO_LINUX
/* (HALO_TICK_PROFILE=2) objects_update's phases: objects_phases.h */
#include "objects_phases.h"
#include "ptick.h"

/* (port, ptick.h) the list half of light_reconnect_to_map, below */
void light_reconnect_to_map_list_half(long light_index);
/* (ptick.c; below) a light's placing sphere, its datum's position offset */
int halo_ptick_light_sphere(long light_index, void *center, float *radius);
unsigned long halo_ptick_light_position_offset(void);
#else
#define HALO_OBJECTS_PHASE_PUSH(phase) ((void)0)
#define HALO_OBJECTS_PHASE_POP() ((void)0)
#endif

/* port: port/linux/src (halo.log) */
void platform_log(const char *format, ...);

/* ---------- constants */

enum
{
	_light_definition_dynamic_bit = 0,
	_light_definition_no_specular_bit,
	_light_definition_dont_light_own_object_bit,
	_light_definition_supersize_in_first_person_bit,
	_light_definition_is_first_person_flashlight_bit,
	_light_definition_dont_fade_active_camouflage_bit,
};

enum
{
	_point_light_dynamic_bit = 0,
	_point_light_connects_to_map_bit = 1,
	_point_light_connected_to_map_bit = 2,
	_point_light_attached_to_first_person_weapon_bit = 3,
	/* port: a lasting light on an object's node (light_new_lasting): never
	retired by its transition, at its full intensity */
	_point_light_lasting_bit = 4,
};

enum
{
	MAXIMUM_CLUSTERS_PER_LIGHT = 512,
	LENS_FLARE_FIRST_PERSON_MARKER_FLAG = FLAG(7),
};

enum
{
	_distant_lighting_raycast_sideways_bit = 0,
	_distant_lighting_block_on_textures_bit,
	_distant_lighting_brighten_bit,
};

enum
{
	NUMBER_OF_LIGHTMAP_SAMPLE_SIDEWAYS_RAYCASTS = 4,
};

enum
{
	LENS_FLARE_DEFINITION_TAG = 'lens',
};

enum
{
	_shader_type_environment = 3,
};

/* ---------- macros */

#define light_get(index) \
	((struct light_datum *)datum_get(light_data, (index)))

#define light_definition_get(index) \
	((struct point_light_definition *)tag_get(LIGHT_DEFINITION_TAG, (index)))

#define lens_flare_definition_get(index) \
	((struct lens_flare_definition *)tag_get(LENS_FLARE_DEFINITION_TAG, (index)))

#define shader_environment_definition_get(shader) \
	((struct shader_environment_definition *)shader_get_and_verify_type( \
		(shader), \
		_shader_type_environment))

#define structure_material_get_vertex(material, vertex_index) \
	((struct environment_vertex_compressed const *)(material)->compressed_vertex_data.address \
		+ (vertex_index))

#define structure_material_get_lightmap_vertex(material, vertex_index) \
	((struct environment_lightmap_vertex_compressed const *) \
		((struct environment_vertex_compressed const *)(material)->compressed_vertex_data.address \
			+ (material)->vertices.count) \
		+ (vertex_index))

/* ---------- structures */

struct environment_vertex_compressed
{
	real_point3d position;
	unsigned long normal;
	unsigned long binormal;
	unsigned long tangent;
	real_point2d texcoord;
};

struct environment_lightmap_vertex_compressed
{
	unsigned long incident_radiosity;
	short lightmap_u;
	short lightmap_v;
};

struct shader_environment_definition
{
	struct shader shader;
	byte reserved28[0x60];
	struct tag_reference base_map;
};

struct lights_game_globals
{
	boolean render_lights;
	byte reserved01[3];
};

struct point_light_definition
{
	long flags;
	real radius;
	real radius_modifier_lower_bound;
	real radius_modifier_upper_bound;
	real falloff_angle;
	real cutoff_angle;
	real lens_flare_radius;
	real runtime_cosine_falloff_angle;
	real runtime_cosine_cutoff_angle;
	real specular_radius_multiplier;
	real runtime_sine_cutoff_angle;
	byte reserved2C[0x8];
	unsigned long color_interpolation_flags;
	real_argb_color color_lower_bound;
	real_argb_color color_upper_bound;
	byte reserved58[0x54];
	struct tag_reference lens_flare;
	byte reservedBC[0x38];
	real transition_duration;
	word reservedF8;
	short falloff_function;
	byte reservedFC[0x8];
};

struct light_datum
{
	struct datum_header header;
	word flags;
	long definition_index;
	long rasterizer_light_index;
	long marker;
	long cluster_reference;
	real_rgb_color color;
	byte reserved20[0xC];
	long object_index;
	real_point3d position;
	real_vector3d forward;
	real_vector3d up;
	real radius;
	long parent_light_index;
	short attachment_marker_index;
	short function_index;
	union
	{
		short color_function_index;
		struct
		{
			real_point3d relative_position;
			real_vector3d relative_forward;
		} node;
	};
	real intensity_scale;
};

/* (port: rasterizer_lights.c) the next flare's size, its shrunk object's */
extern real rasterizer_lens_flare_radius_scale;

struct rasterizer_lens_flare_submit_parameters
{
	struct lens_flare_definition *definition;
	real_point3d position;
	unsigned long compressed_direction;
	unsigned long compressed_up;
	unsigned long compressed_light_color;
	short light_identifier;
	short light_index;
	short lens_flare_index;
	byte compressed_window_index;
	byte compressed_light_scale;
	long internal_occlusion_pixels;
};

struct lights_globals
{
	boolean marker_initialized;
	byte pad1[3];
	long marker;
	short scene_point_light_count;
	short padA;
	long scene_point_lights[128];
	struct rasterizer_lens_flare_submit_parameters queued_lens_flares[8];
	short queued_lens_flare_count;
	short pad34E;
};

typedef char verify_lights_game_globals_size[
	sizeof(struct lights_game_globals) == 0x4 ? 1 : -1];
typedef char verify_light_datum_flags_offset[
	offsetof(struct light_datum, flags) == 0x2 ? 1 : -1];
typedef char verify_light_datum_cluster_reference_offset[
	offsetof(struct light_datum, cluster_reference) == 0x10 ? 1 : -1];
typedef char verify_light_definition_lens_flare_offset[
	offsetof(struct point_light_definition, lens_flare) == 0xAC ? 1 : -1];
typedef char verify_light_definition_color_offset[
	offsetof(struct point_light_definition, color_interpolation_flags) == 0x34 ? 1 : -1];
typedef char verify_light_definition_transition_duration_offset[
	offsetof(struct point_light_definition, transition_duration) == 0xF4 ? 1 : -1];
typedef char verify_light_definition_falloff_function_offset[
	offsetof(struct point_light_definition, falloff_function) == 0xFA ? 1 : -1];
typedef char verify_light_datum_size[
	sizeof(struct light_datum) == 0x7C ? 1 : -1];
typedef char verify_rasterizer_light_submit_parameters_size[
	sizeof(struct rasterizer_light_submit_parameters) == 0x38 ? 1 : -1];
typedef char verify_lights_globals_size[
	sizeof(struct lights_globals) == 0x350 ? 1 : -1];

/* ---------- prototypes */

#ifdef HALO_LINUX
/* (port) the last lightmap sample under an object: its lightmap's bitmap
and coordinate (h3_object_light.c reads Halo 3's lightprobe there) */
static struct
{
	boolean valid;
	short bitmap;
	float u, v;
} h3_lightmap_sample;
#endif

static boolean should_render_lights(
	void);
static void light_marker_begin(
	void);
static void light_marker_end(
	void);
static boolean light_unmarked(
	long light_index);
static boolean light_mark(
	long light_index);
static long cluster_get_first_light(
	long *reference_index,
	short cluster_index);
#ifdef HALO_LINUX
static long render_cluster_get_first_light(long *iterator, short cluster_index);
static long render_cluster_get_next_light(long *iterator);
#endif
static long cluster_get_next_light(
	long *reference_index);
static void find_point_lights_for_object_in_cluster(
	long object_index,
	short cluster_index,
	real_point3d const *center,
	real radius,
	long *light_indices,
	real *light_intensities,
	real *light_attenuations,
	short *light_count,
	short maximum_light_count);
static void shade_vector3d(
	real_vector3d const *vertex0,
	real_vector3d const *vertex1,
	real_vector3d const *vertex2,
	real b,
	real c,
	real_vector3d *result);
static void brighten_real_rgb_color(
	real_rgb_color *color,
	real fraction);
static void build_distant_lights(
	long flags,
	real_vector3d const *surface_normal,
	real_rgb_color const *diffuse_color,
	real_vector3d const *radiosity_normal,
	real radiosity_accuracy,
	real_rgb_color const *lightmap_color,
	struct render_lighting *lighting);
static short light_build_cluster_array(
	long light_index,
	short maximum_count,
	short *cluster_indices);
static void light_compute_bounding_sphere(
	long light_index,
	boolean maximum,
	boolean specular,
	boolean lens_flare_only,
	real_point3d *position,
	real *radius);
static void render_debug_light(
	long light_index);
static void light_get_bounding_sphere(
	long light_index,
	real_point3d *position,
	real *radius);

/* ---------- globals */

struct render_lighting const default_object_lighting =
{
	{ 0.2f, 0.2f, 0.2f },
	2,
	0,
	{
		{ { 1.0f, 1.0f, 1.0f }, { -0.577f, -0.577f, -0.577f } },
		{ { 0.4f, 0.4f, 0.5f }, { 0.0f, 0.0f, 1.0f } },
	},
	0,
	0,
	{ 0, 0 },
	{ 0.5f, 1.0f, 1.0f, 1.0f },
	{ 0.0f, 0.0f, -1.0f },
	{ 0.0f, 0.0f, 0.0f },
};

static real_vector3d const lightmap_sample_raycast_down = { 0.0f, 0.0f, -10.0f };
static real_vector3d const lightmap_sample_raycast_sideways[NUMBER_OF_LIGHTMAP_SAMPLE_SIDEWAYS_RAYCASTS] =
{
	{ -10.0f, 0.0f, 0.0f },
	{ 10.0f, 0.0f, 0.0f },
	{ 0.0f, -10.0f, 0.0f },
	{ 0.0f, 10.0f, 0.0f },
};

static struct profile_section lights_section = { "render_lights", NONE, TRUE };

real object_light_ambient_base = 0.03f;
real object_light_ambient_scale = 0.4f;
real object_light_secondary_scale = 1.0f;
boolean object_light_interpolate = TRUE;

extern boolean debug_lights;
extern boolean debug_object_lights;
extern struct data_array *light_data;
extern struct cluster_partition light_cluster_partition;
struct lights_game_globals *lights_game_globals = NULL;
extern short debug_rasterizer_light_count;
struct lights_globals lights_globals;

/* ---------- public code */

void *texture_cache_bitmap_load(
	struct bitmap_data *bitmap)
{
	void *hardware_format;

	profile_texture_start();
	hardware_format = _texture_cache_bitmap_get_hardware_format(
		bitmap,
		TRUE,
		TRUE);
	profile_texture_end();

	return hardware_format;
}

static real shade_scalar(
	real scalar0,
	real scalar1,
	real scalar2,
	real b,
	real c)
{
	return (scalar1 - scalar0) * b + (scalar2 - scalar0) * c + scalar0;
}

static void shade_vector2d(
	real_point2d const *vertex0,
	real_point2d const *vertex1,
	real_point2d const *vertex2,
	real b,
	real c,
	real_point2d *result)
{
	result->x = shade_scalar(vertex0->x, vertex1->x, vertex2->x, b, c);
	result->y = shade_scalar(vertex0->y, vertex1->y, vertex2->y, b, c);

	return;
}

static void shade_vector3d(
	real_vector3d const *vertex0,
	real_vector3d const *vertex1,
	real_vector3d const *vertex2,
	real b,
	real c,
	real_vector3d *result)
{
	result->i = shade_scalar(vertex0->i, vertex1->i, vertex2->i, b, c);
	result->j = shade_scalar(vertex0->j, vertex1->j, vertex2->j, b, c);
	result->k = shade_scalar(vertex0->k, vertex1->k, vertex2->k, b, c);

	return;
}

void sample_lightmap(
	struct structure_material *material,
	struct bitmap_data *bitmap,
	struct structure_surface const *surface,
	real s,
	real t,
	real_rgb_color *color)
{
	real_point2d texcoords[3];
	real_point2d texcoord;

	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		143,
		material->lightmap_vertices.type==_rasterizer_vertex_type_environment_lightmap_uncompressed || material->lightmap_vertices.type==_rasterizer_vertex_type_environment_lightmap_compressed);
	environment_lightmap_vertex_compressed_get_texcoord(
		structure_material_get_lightmap_vertex(material, surface->vertex_indices[0]),
		&texcoords[0]);
	environment_lightmap_vertex_compressed_get_texcoord(
		structure_material_get_lightmap_vertex(material, surface->vertex_indices[1]),
		&texcoords[1]);
	environment_lightmap_vertex_compressed_get_texcoord(
		structure_material_get_lightmap_vertex(material, surface->vertex_indices[2]),
		&texcoords[2]);
	shade_vector2d(
		&texcoords[0],
		&texcoords[1],
		&texcoords[2],
		s,
		t,
		&texcoord);
	pixel32_to_real_rgb_color(
		bitmap_2d_get_pixel(bitmap, &texcoord, 1.0f),
		color);
#ifdef HALO_LINUX
	/* (port) the coordinate sampled, for a Halo 3 level's object
	(h3_object_light.c) */
	h3_lightmap_sample.u = texcoord.x;
	h3_lightmap_sample.v = texcoord.y;
#endif
#ifdef HALO_LINUX
	/* (port) a Halo 2 level's black texel - an atlas page's gutter, or a
	face the lightmap left unlit, under the object: the lit texels about it
	(a 5 by 5 texel neighbourhood's, black ones left out) */
	if (h2_lighting_overbright() && color->red + color->green + color->blue < 0.01f && bitmap->width > 0 &&
		!getenv("HALO_H2_SAMPLE_ONE_TEXEL"))
	{
		real_rgb_color sum = { 0 };
		long lit = 0, dx, dy;

		for (dy = -2; dy <= 2; dy++)
		{
			for (dx = -2; dx <= 2; dx++)
			{
				real_point2d at;
				real_rgb_color tap;

				at.x = texcoord.x + (real)dx / bitmap->width;
				at.y = texcoord.y + (real)dy / bitmap->height;
				pixel32_to_real_rgb_color(bitmap_2d_get_pixel(bitmap, &at, 1.0f), &tap);
				if (tap.red + tap.green + tap.blue >= 0.01f)
				{
					sum.red += tap.red;
					sum.green += tap.green;
					sum.blue += tap.blue;
					lit++;
				}
			}
		}
		if (lit)
		{
			color->red = sum.red / lit;
			color->green = sum.green / lit;
			color->blue = sum.blue / lit;
		}
	}
#endif
#ifdef HALO_LINUX
	if (HALO_ENV_ONCE("HALO_H2_SAMPLE_LOG"))
	{
		static int count;

		if ((count++ & 31) == 0)
			error(_error_silent, "lightmap sample: uv %.4f %.4f bitmap %dx%d format %d flags %04x mips %d base %p: %.3f %.3f %.3f",
				texcoord.x, texcoord.y, bitmap->width, bitmap->height, bitmap->format, bitmap->flags, bitmap->mipmap_count,
				bitmap->base_address, color->red, color->green, color->blue);
	}
#endif

	return;
}

void sample_diffuse_texture(
	struct structure_material *material,
	struct bitmap_data *bitmap,
	struct structure_surface const *surface,
	real s,
	real t,
	real_rgb_color *color)
{
	real_point2d texcoords[3];
	real_point2d texcoord;

	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		167,
		material->vertices.type==_rasterizer_vertex_type_environment_uncompressed || material->vertices.type==_rasterizer_vertex_type_environment_compressed);
	environment_vertex_compressed_get_texcoord(
		structure_material_get_vertex(material, surface->vertex_indices[0]),
		&texcoords[0]);
	environment_vertex_compressed_get_texcoord(
		structure_material_get_vertex(material, surface->vertex_indices[1]),
		&texcoords[1]);
	environment_vertex_compressed_get_texcoord(
		structure_material_get_vertex(material, surface->vertex_indices[2]),
		&texcoords[2]);
	shade_vector2d(
		&texcoords[0],
		&texcoords[1],
		&texcoords[2],
		s,
		t,
		&texcoord);
	pixel32_to_real_rgb_color(
		bitmap_2d_get_pixel(bitmap, &texcoord, 0.3f),
		color);

	return;
}

static boolean should_render_lights(
	void)
{
	if (lights_game_globals->render_lights && game_engine_allow_dynamic_lighting())
	{
		return TRUE;
	}

	return FALSE;
}

void lights_initialize(
	void)
{
	light_data = game_state_data_new(
		"lights",
		MAXIMUM_LIGHTS_PER_MAP,
		sizeof(struct light_datum));
	lights_game_globals = game_state_malloc(
		"lights globals",
		NULL,
		sizeof(struct lights_game_globals));
	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0xC2,
		light_data);
	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0xC3,
		lights_game_globals);
	lights_game_globals->render_lights = TRUE;
	if (light_data)
	{
		cluster_partition_new(&light_cluster_partition, "light");
#ifdef HALO_LINUX
		light_cluster_partition.datum_data = light_data;
		halo_epoch_guard_constructions(light_data);
#endif
	}
	else
	{
		error(_error_silent, "couldn't allocate memory for object lights.");
	}

	return;
}

void lights_dispose(
	void)
{
	cluster_partition_delete(&light_cluster_partition);

	return;
}

void lights_initialize_for_new_map(
	void)
{
	data_make_valid(light_data);
	lights_game_globals->render_lights = TRUE;
	cluster_partition_make_valid(&light_cluster_partition);

	return;
}

void lights_dispose_from_old_map(
	void)
{
	data_make_invalid(light_data);
	cluster_partition_make_invalid(&light_cluster_partition);
#ifdef HALO_LINUX
	/* port: the sky's lens flares queued in the old map's last frame
	(render_sky.c) point at its lens flare tags, which the next map's first
	frame would submit: the Xbox maps' tags lie where the next map's do,
	but a Custom Edition map's go with it (a joiner whose host left a game
	on one crashed in rasterizer_lens_flare_submit on the menu's map) */
	lights_globals.queued_lens_flare_count = 0;
#endif

	return;
}

/* port: the lights array out of order in a map (game_state.c's
game_state_check_data_arrays reports how): Sentry's NATIVE-7 found it made
for no map, every light lost, and the next light made or looked up crashed.
Lights are only seen, so they all go: the array is made again, valid and
empty, its clusters' references with it, and the objects let go of the
lights they had (their attachments, light_delete and
object_get_self_illumination take none for lost). Lights made from then on
are as ever. Whether it did. */
boolean lights_port_recover(
	void)
{
	struct data_array *data = light_data;
	struct object_iterator iterator;
	struct object_datum *object;

	if (data->signature == 'd@t@' && data->data == (void *)(data + 1) && data->valid && data->next_identifier &&
		data->maximum_count == MAXIMUM_LIGHTS_PER_MAP && data->size == sizeof(struct light_datum) &&
		data->count >= 0 && data->count <= data->maximum_count &&
		data->actual_count >= 0 && data->actual_count <= data->count &&
		data->first_free_absolute_index >= 0 && data->first_free_absolute_index <= data->maximum_count)
	{
		return FALSE;
	}
	/* (how, and since when) */
	game_state_check_data_arrays();
	data_initialize(data, "lights", MAXIMUM_LIGHTS_PER_MAP, sizeof(struct light_datum));
	lights_initialize_for_new_map();
	object_iterator_new(&iterator, _object_mask_all, 0);
	while ((object = object_iterator_next(&iterator)) != NULL)
	{
		struct object_definition *definition = object_definition_get(object->definition_index);
		short attachment_count = (short)MIN(definition->object.attachments.count, MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT);
		short attachment_index;

		for (attachment_index = 0; attachment_index < attachment_count; attachment_index++)
		{
			if (object->object.attachment_types[attachment_index] == _object_attachment_type_light)
				object->object.attachment_indices[attachment_index] = NONE;
		}
	}
	platform_log("lights: the lights were out of order and all of them were let go");

	return TRUE;
}

boolean lights_enable(
	boolean enable)
{
	lights_game_globals->render_lights = enable;

	return enable;
}

long light_new(
	long definition_index,
	long object_index,
	short object_attachment_index,
	short object_function_index,
	short object_change_color_index)
{
#ifdef HALO_LINUX
	unsigned long epoch_scope = halo_epoch_scope_begin();
#endif
	struct point_light_definition *definition = light_definition_get(definition_index);
	long light_index = NONE;

	if (TEST_FLAG(definition->flags, _light_definition_dynamic_bit)
		|| definition->lens_flare.index != NONE)
	{
		light_index = datum_new(light_data);
		/* port: no light if the new one can't be had (data.c's data_usable) */
		if (light_index != NONE && !datum_try_and_get(light_data, light_index))
			light_index = NONE;
		if (light_index != NONE)
		{
			struct light_datum *light = light_get(light_index);

			light->definition_index = definition_index;
			light->object_index = object_index;
			light->attachment_marker_index = object_attachment_index;
			/* port: a function and a change color the object holds, or none
			(an attachment's references in a map; retail's are none to d for
			the function, none to b for the color) */
			light->function_index = object_function_index;
			light->color_function_index = object_change_color_index;
			if ((object_function_index!=NONE && !VALID_INDEX(object_function_index, NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS)) ||
				(object_change_color_index!=NONE && !VALID_INDEX(object_change_color_index, NUMBER_OF_OBJECT_CHANGE_COLORS)))
			{
				static boolean reference_reported = FALSE;

				if (!reference_reported)
				{
					reference_reported = TRUE;
					error(
						_error_silent,
						"### ERROR light %s is attached with function #%d and change color #%d; the bad one is none",
						tag_get_name(definition_index),
						object_function_index,
						object_change_color_index);
				}
				if (!VALID_INDEX(object_function_index, NUMBER_OF_OUTGOING_OBJECT_FUNCTIONS))
				{
					light->function_index = NONE;
				}
				if (!VALID_INDEX(object_change_color_index, NUMBER_OF_OBJECT_CHANGE_COLORS))
				{
					light->color_function_index = NONE;
				}
			}
			light->flags = 0;
			LIGHT_SET_FLAG(light, _point_light_dynamic_bit, TEST_FLAG(definition->flags, _light_definition_dynamic_bit));
			LIGHT_SET_FLAG(light, _point_light_connects_to_map_bit, TEST_FLAG(light->flags, _point_light_dynamic_bit) || definition->lens_flare.index != NONE);
			light->cluster_reference = NONE;
			light->parent_light_index = NONE;
			light_reconnect_to_map(light_index);
			light->marker = lights_globals.marker - 1;
		}
	}

#ifdef HALO_LINUX
	/* complete: a render may use it (render_epoch.h) */
	halo_epoch_scope_ready(epoch_scope);
#endif
	return light_index;
}

long light_new_unattached(
	long definition_index,
	long object_index,
	short object_node_index,
	real_point3d const *position,
	real_vector3d const *direction,
	real scale)
{
	long light_index = datum_new(light_data);

	if (light_index != NONE)
	{
		struct light_datum *light = light_get(light_index);
		struct point_light_definition *definition = light_definition_get(definition_index);

		light->flags = 0;
		light->parent_light_index = game_time_get();
		light->definition_index = definition_index;
		light->object_index = object_index;
		light->intensity_scale = scale;
		light->cluster_reference = NONE;
		LIGHT_SET_FLAG(light, _point_light_dynamic_bit, TRUE);
		LIGHT_SET_FLAG(light, _point_light_connects_to_map_bit, TRUE);
		if (object_index == NONE)
		{
			light->position = *position;
			light->forward = *direction;
		}
		else
		{
			light->attachment_marker_index = object_node_index;
			light->node.relative_position = *position;
			light->node.relative_forward = *direction;
		}
		light_reconnect_to_map(light_index);
		light->marker = lights_globals.marker - 1;
	}

	return light_index;
}

#ifdef HALO_LINUX
/* (port) a lasting light on an object's node: as an effect's (moved with
the node every frame, the render's interpolated pose - a swinging lamp's),
never retired, at its full intensity; light_delete lets it go. A Halo 2
level's hanging lights' spotlights (ragdolls_props.c) */
long light_new_lasting(
	long definition_index,
	long object_index,
	short object_node_index,
	real_point3d const *position,
	real_vector3d const *direction,
	real scale)
{
	long light_index = light_new_unattached(definition_index, object_index, object_node_index, position, direction, scale);

	if (light_index != NONE)
		LIGHT_SET_FLAG(light_get(light_index), _point_light_lasting_bit, TRUE);
	return light_index;
}

/* (port) whether a light index is still a light of that definition */
boolean light_valid(
	long light_index,
	long definition_index)
{
	struct light_datum *light = light_index != NONE && light_data ?
		(struct light_datum *)datum_try_and_get(light_data, light_index) : NULL;

	return light && light->definition_index == definition_index;
}
#endif

#ifdef HALO_LINUX
/* (port) The unattached lights' upkeep, which the game does at the start of
every rendered window (lights_preprocess_scene below): an effect's light
(light_new_unattached keeps its creation time in parent_light_index) is
disconnected from its clusters and deleted once its transition is over,
and one riding an object is moved with it.

With the tick on its own thread (tick_thread.c) the render is the reader
of the render epoch, and this is game state mutation: the render thread's
datum_delete is not deferred, so the reference nodes were freed at once
(the array's count shrinking past them) while the tick walked the same
cluster's light list - unit_refresh_illumination ->
lights_illumination_at_point -> cluster_partition_get_next_datum met a node
datum_get no longer returned and loaded through NULL. Every grenade and
plasma burst makes such a light, so throwing one crashed the Vita (b30,
data abort in cluster_partition_next_ready_datum with the game thread in
datum_delete on the light cluster reference array). The render thread's
reconnects also took nodes from the free list the tick allocates from.

So when threaded the tick does the upkeep, once per frame after its update
(tick_thread.c), as the epoch's mutator: the deletes are tombstoned until
the join, the reconnected nodes are published like every other light's,
and the render still reaches the retired light through the nodes it saw
(drawing it one frame longer at worst). Unthreaded, the render does it,
as on the Xbox. */
void lights_update_unattached(
	void)
{
	long current_time;
	long light_index;

	if (!light_data || !light_data->valid)
		return;
	current_time = game_time_get();
	for (light_index = data_next_index(light_data, NONE);
		light_index != NONE;
		light_index = data_next_index(light_data, light_index))
	{
		struct light_datum *light = light_get(light_index);

		if (light->parent_light_index != NONE)
		{
			struct point_light_definition *definition = light_definition_get(
				light->definition_index);
			real elapsed = (real)(current_time - light->parent_light_index);

			if (elapsed > definition->transition_duration && !TEST_FLAG(light->flags, _point_light_lasting_bit))
			{
				cluster_partition_disconnect(
					&light_cluster_partition,
					light_index,
					&light_get(light_index)->cluster_reference);
				datum_delete(light_data, light_index);
			}
			else if (object_try_and_get(light->object_index))
			{
				light_disconnect_from_map(light_index);
				light_reconnect_to_map(light_index);
			}
		}
	}

	return;
}

/* (port, debug) HALO_STRESS_LIGHTS=n: the tick makes n short-lived effect
lights (light_new_unattached, as an explosion's light part does) around
the first local player every frame, whose own illumination walks his
cluster's light list every tick: the retiring of such lights while the tick
walks is what crashed on the Vita when a grenade went off, and this makes
it happen hundreds of times a second */
void lights_stress_update(
	void)
{
	static int wanted = -1;
	static long definitions[32];
	static short definition_count;
	static unsigned long generation;
	long player_index;
	long unit_index;
	short index;

	if (wanted < 0)
	{
		const char *setting = getenv("HALO_STRESS_LIGHTS");

		wanted = setting ? atoi(setting) : 0;
	}
	if (wanted <= 0 || !light_data || !light_data->valid)
		return;
	if (generation != halo_map_generation)
	{
		struct tag_iterator iterator;
		long tag_index;

		generation = halo_map_generation;
		definition_count = 0;
		tag_iterator_new(&iterator, LIGHT_DEFINITION_TAG);
		while ((tag_index = tag_iterator_next(&iterator)) != NONE && definition_count < NUMBEROF(definitions))
		{
			struct point_light_definition *definition = light_definition_get(tag_index);

			/* (game ticks, as lights_update_unattached compares them) */
			if (definition->transition_duration > 0.0f && definition->transition_duration < 90.0f)
			{
				definitions[definition_count++] = tag_index;
			}
		}
		platform_log("HALO_STRESS_LIGHTS: %d lights a frame from %d short-lived light definitions", wanted, definition_count);
	}
	player_index = local_player_get_player_index(0);
	if (!definition_count || player_index == NONE)
		return;
	unit_index = player_get(player_index)->unit_index;
	if (unit_index == NONE || !object_try_and_get(unit_index))
		return;
	for (index = 0; index < wanted; index++)
	{
		struct object_datum *object = object_get(unit_index);
		real_point3d position = object->object.position;
		real_vector3d direction = { 0.0f, 0.0f, -1.0f };

		position.x += (real)(rand() % 200 - 100) / 50.0f;
		position.y += (real)(rand() % 200 - 100) / 50.0f;
		position.z += (real)(rand() % 100) / 50.0f;
		light_new_unattached(definitions[rand() % definition_count], NONE, NONE, &position, &direction, 1.0f);
	}

	return;
}
#endif

#ifdef HALO_LINUX
/* (tick_hash.c, HALO_TICK_HASH_MASK=2) what the render writes into the
lights, each frame, saved and cleared or put back: the light marker's stamp
(the scene's light query and each lit object's), the light's index among
the frame's lights and its first-person weapon flag (lights_preprocess_scene),
in every slot the array has used (a light deleted keeps them) */
int halo_tick_hash_light_render_fields(long *saved, int maximum, int restore)
{
	short absolute_index;
	int count = 0;

	for (absolute_index = 0; absolute_index < light_data->count && count + 3 <= maximum; absolute_index++)
	{
		struct light_datum *light = (struct light_datum *)((char *)light_data->data + light_data->size * absolute_index);

		if (restore)
		{
			light->marker = saved[count++];
			light->rasterizer_light_index = saved[count++];
			light->flags = (word)saved[count++];
		}
		else
		{
			saved[count++] = light->marker;
			saved[count++] = light->rasterizer_light_index;
			saved[count++] = light->flags;
			light->marker = 0;
			light->rasterizer_light_index = 0;
			light->flags &= (word)~FLAG(_point_light_attached_to_first_person_weapon_bit);
		}
	}
	return count;
}
#endif

#ifdef HALO_LINUX
/* (port) a Vita quality setting: HALO_MAX_SCENE_LIGHTS caps the dynamic
lights a frame has. Each gets its own additive pass over the environment
(diffuse and specular), a blended full draw the tile renderer cannot
hide-surface-remove, the GPU's whole cost in a fight. After Bruno Santana's
Vita build the cap is at the source (lights_preprocess_scene): the lights
past it are not submitted to the rasterizer, so they get no pass over the
environment and light no object either (before, only the passes were
capped, every object still lit by every light). Their colour and radius
are still worked out each frame (the tick reads the radius the render
writes: capping the scene's light query itself left the radius stale and
the game state then differed from the uncapped run's) and
their lens flares drawn. The query walks the clusters seen outwards from
the camera's, so the lights kept are mostly the nearest. Unset or 0: no
cap, as the Xbox. */
#include <stdlib.h>
static short lights_scene_maximum(
	void)
{
	static int maximum = -1;
	static unsigned long settings_seen;
	extern volatile unsigned long halo_settings_generation;

	if (maximum < 0 || settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_MAX_SCENE_LIGHTS");

		settings_seen = halo_settings_generation;
		maximum = setting ? atoi(setting) : 0;
		if (maximum <= 0 || maximum > MAXIMUM_RENDERED_LIGHTS)
			maximum = MAXIMUM_RENDERED_LIGHTS;
	}
	return (short)maximum;
}

/* (port) a local player's flashlight: the first-person flashlight light
(the cyborg's characters\cyborg\flashlight_cyborg has the flag) of a unit a
player on this machine drives - not another player's, whose flashlights a
network game has many of */
static boolean lights_local_flashlight(
	struct light_datum const *light,
	struct point_light_definition const *definition)
{
	long unit_index, player_index;

	if (!TEST_FLAG(definition->flags, _light_definition_is_first_person_flashlight_bit) ||
		light->object_index == NONE || !object_try_and_get(light->object_index))
	{
		return FALSE;
	}
	unit_index = object_get_ultimate_parent(light->object_index);
	player_index = unit_index != NONE ? player_index_from_unit_index(unit_index) : NONE;
	return player_index != NONE && player_get(player_index)->local_player_index != NONE;
}

/* (port, debug) HALO_LIGHTS_LOG=1: once a second, the frame's lights - in
view, submitted, the cap - and each light's tag, its place in the scene's
list, its object and whether it was submitted (=2: every light) */
static int lights_log_level(void)
{
	static int level = -1;

	if (level < 0)
	{
		const char *setting = getenv("HALO_LIGHTS_LOG");

		level = setting ? atoi(setting) : 0;
	}
	return level;
}
#endif

void lights_preprocess_scene(
	void)
{
	long current_time = game_time_get();
	long light_index;
	short rendered_cluster_index;
	short scene_light_index;
	short queued_lens_flare_index;
#ifdef HALO_LINUX
	/* (the local players' flashlights submitted past the cap) */
	short exempt_submitted = 0;
#endif

	profile_enter(lights_section);
	debug_rasterizer_light_count = 0;
#ifdef HALO_LINUX
	/* (the tick thread does it when there is one: above) */
	if (!halo_epoch_threaded)
		lights_update_unattached();
#endif
	/* port: the lights in order before they are drawn (a frame can come
	between ticks: lights_port_recover); not while the tick thread may be
	changing them (it does it at each tick's start and end: game.c) */
#ifdef HALO_LINUX
	if (!halo_epoch_threaded)
#endif
		lights_port_recover();
	for (light_index = data_next_index(light_data, NONE);
		light_index != NONE;
		light_index = data_next_index(light_data, light_index))
	{
		struct light_datum *light = light_get(light_index);

#ifdef HALO_LINUX
		/* (a light the tick is constructing: datum_new) */
		if (!light)
			continue;
#endif
		LIGHT_SET_FLAG(light, _point_light_attached_to_first_person_weapon_bit, FALSE);
		light->rasterizer_light_index = NONE;
#ifndef HALO_LINUX
		if (light->parent_light_index != NONE)
		{
			struct point_light_definition *definition = light_definition_get(
				light->definition_index);
			real elapsed = (real)(current_time - light->parent_light_index);

			if (elapsed > definition->transition_duration && !TEST_FLAG(light->flags, _point_light_lasting_bit))
			{
				cluster_partition_disconnect(
					&light_cluster_partition,
					light_index,
					&light_get(light_index)->cluster_reference);
				datum_delete(light_data, light_index);
			}
			else if (object_try_and_get(light->object_index))
			{
				light_disconnect_from_map(light_index);
				light_reconnect_to_map(light_index);
			}
		}
#endif
	}

	light_marker_begin();
	lights_globals.scene_point_light_count = structure_visibility_find_objects(
		lights_globals.scene_point_lights,
		MAXIMUM_RENDERED_LIGHTS,
#ifdef HALO_LINUX
		/* (port) with the tick on its thread, the lights' cluster lists as
		the finished tick left them (render_interpolation.c, "the threaded
		tick's cluster lists") */
		render_tick_cluster_lists_active(_tick_cluster_list_light) ? render_cluster_get_first_light : cluster_get_first_light,
		render_tick_cluster_lists_active(_tick_cluster_list_light) ? render_cluster_get_next_light : cluster_get_next_light,
#else
		cluster_get_first_light,
		cluster_get_next_light,
#endif
		light_get_bounding_sphere,
		light_unmarked,
		light_mark);
	light_marker_end();
	rasterizer_lights_begin();
	for (rendered_cluster_index = 0;
		rendered_cluster_index < render.rendered_cluster_count;
		rendered_cluster_index++)
	{
		rasterizer_lens_flare_submit_for_cluster(
			rendered_cluster_get(rendered_cluster_index)->cluster_index);
	}

	for (scene_light_index = 0;
		scene_light_index < lights_globals.scene_point_light_count;
		scene_light_index++)
	{
		long scene_light_handle = lights_globals.scene_point_lights[scene_light_index];
		struct light_datum *light = light_get(scene_light_handle);
		struct point_light_definition *definition = light_definition_get(
			light->definition_index);
		struct object_datum *object;
		real intensity;
		real inverse_intensity;
		real lens_flare_scale = 1.0f;

		render_debug_light(scene_light_handle);
		object = light->object_index != NONE
			? object_try_and_get(light->object_index)
			: NULL;
		if (light->parent_light_index == NONE)
		{
			real_rgb_color const *color;

			match_assert(
				"c:\\halo\\SOURCE\\objects\\object_lights.c",
				0x1AC,
				object);
			object_get_function_value(
				light->object_index,
				light->function_index,
				&intensity);
			color = light->color_function_index == NONE
				? global_real_rgb_white
				: &object->object.outgoing_change_colors[light->color_function_index];
			rgb_colors_interpolate_and_scale(
				&light->color,
				definition->color_interpolation_flags,
				&definition->color_lower_bound,
				&definition->color_upper_bound,
				color,
				intensity);
		}
		else if (TEST_FLAG(light->flags, _point_light_lasting_bit))
		{
			/* port: a lasting light: its full intensity */
			intensity = light->intensity_scale;
			rgb_colors_interpolate(
				&light->color,
				definition->color_interpolation_flags,
				&definition->color_lower_bound.rgb,
				&definition->color_upper_bound.rgb,
				intensity);
		}
		else
		{
			intensity = (1.0f - transition_function_evaluate(
				definition->falloff_function,
				(real)(current_time - light->parent_light_index)
					/ definition->transition_duration))
				* light->intensity_scale;
			rgb_colors_interpolate(
				&light->color,
				definition->color_interpolation_flags,
				&definition->color_lower_bound.rgb,
				&definition->color_upper_bound.rgb,
				intensity);
		}

		inverse_intensity = 1.0f - intensity;
		match_assert(
			"c:\\halo\\SOURCE\\objects\\object_lights.c",
			0x1BB,
			light->color.red >=0.0f && light->color.red <=1.0f);
		match_assert(
			"c:\\halo\\SOURCE\\objects\\object_lights.c",
			0x1BC,
			light->color.green>=0.0f && light->color.green<=1.0f);
		match_assert(
			"c:\\halo\\SOURCE\\objects\\object_lights.c",
			0x1BD,
			light->color.blue >=0.0f && light->color.blue <=1.0f);

		if (object)
		{
			long ultimate_parent_index = object_get_ultimate_parent(
				light->object_index);
			struct object_datum *ultimate_parent = object_get(
				ultimate_parent_index);

			if (TEST_FLAG(_object_mask_unit, ultimate_parent->object.type))
			{
				struct unit_datum *parent_unit = unit_get(ultimate_parent_index);

				if (parent_unit->unit.active_camouflage > 0.0f
					&& !TEST_FLAG(
						light_definition_get(light->definition_index)->flags,
						_light_definition_dont_fade_active_camouflage_bit))
				{
					lens_flare_scale = 1.0f - parent_unit->unit.active_camouflage;
					light->color.red *= lens_flare_scale;
					light->color.green *= lens_flare_scale;
					light->color.blue *= lens_flare_scale;
					match_assert(
						"c:\\halo\\SOURCE\\objects\\object_lights.c",
						0x1D1,
						light->color.red >=0.0f && light->color.red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\objects\\object_lights.c",
						0x1D2,
						light->color.green>=0.0f && light->color.green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\objects\\object_lights.c",
						0x1D3,
						light->color.blue >=0.0f && light->color.blue <=1.0f);
				}
			}
		}

		if (light->color.red != 0.0f
			|| light->color.green != 0.0f
			|| light->color.blue != 0.0f)
		{
			if (TEST_FLAG(light->flags, _point_light_dynamic_bit))
			{
				light->radius = (definition->radius_modifier_lower_bound * inverse_intensity
					+ definition->radius_modifier_upper_bound * intensity)
					* definition->radius;
#ifdef HALO_LINUX
				/* (HALO_MAX_SCENE_LIGHTS, above: the lights past the cap are
				not submitted; their colour and radius are worked out as
				before, the game reads them. A local player's flashlight is
				never one of them, nor counted against the cap: Ben 10,
				insider.18, c10 on Performance (4 lights) - the flashlight was
				on but lit the world only looking some ways, where fewer of
				the lights the walk finds before it were in view) */
				boolean exempt = light->radius != 0.0f && lights_local_flashlight(light, definition);

				if (light->radius != 0.0f &&
					(exempt || debug_rasterizer_light_count - exempt_submitted < lights_scene_maximum()))
#else
				if (light->radius != 0.0f)
#endif
				{
					struct rasterizer_light_submit_parameters light_parameters;

					light_parameters.definition = light_definition_get(
						light->definition_index);
					light_parameters.position = light->position;
					light_parameters.forward = light->forward;
					light_parameters.up = light->up;
					light_parameters.radius = light->radius;
					light_parameters.color = light->color;
#ifdef HALO_LINUX
					/* (h2/render-accuracy: a Halo 2 light's brightness animation
					- Cairo's emergency lights flash -, the drawn light's alone:
					h2_lighting.h h2_light_animation_scale) */
					{
						real animation = h2_light_animation_scale(definition, (real)game_time_get() / 30.0f);

						light_parameters.color.red *= animation;
						light_parameters.color.green *= animation;
						light_parameters.color.blue *= animation;
					}
#endif
					match_assert(
						"c:\\halo\\SOURCE\\objects\\object_lights.c",
						0x1EE,
						light->color.red >=0.0f && light->color.red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\objects\\object_lights.c",
						0x1EF,
						light->color.green>=0.0f && light->color.green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\objects\\object_lights.c",
						0x1F0,
						light->color.blue >=0.0f && light->color.blue <=1.0f);

					if (light->parent_light_index == NONE)
					{
						boolean adjusted = FALSE;

						if (TEST_FLAG(
							definition->flags,
							_light_definition_is_first_person_flashlight_bit))
						{
							first_person_weapon_center_flashlight(
								light->object_index,
								&light_parameters.position,
								&light_parameters.forward,
								&light_parameters.up);
							adjusted = TRUE;
						}
						else if (object->object.type == _object_type_weapon
							&& object->object.parent_object_index != NONE)
						{
							adjusted = first_person_weapon_adjust_light(
								light->object_index,
								object_get_attachment_marker_name(
									light->object_index,
									light->attachment_marker_index),
								&light_parameters.position,
								&light_parameters.forward,
								&light_parameters.up);
						}
						if (adjusted)
						{
							LIGHT_SET_FLAG(light, _point_light_attached_to_first_person_weapon_bit, TRUE);
						}
					}

					light->rasterizer_light_index = rasterizer_light_submit(
						&light_parameters);
					debug_rasterizer_light_count = light->rasterizer_light_index + 1;
#ifdef HALO_LINUX
					if (exempt && light->rasterizer_light_index != NONE)
						exempt_submitted++;
#endif
				}
			}
			else
			{
				light->radius = definition->radius;
			}

			if (definition->lens_flare.index != NONE
#ifdef HALO_LINUX
				/* (port) a Halo 2 flare "only in third person" (its flags' top
				bit, h2_effects.c) on a weapon a local player holds in first
				person: the plasma weapons' vent flares - not drawn */
				&& !((*(word const *)((char const *)lens_flare_definition_get(definition->lens_flare.index) + 0x30) & 0x8000) &&
					object && object->object.type == _object_type_weapon &&
					first_person_weapon_get_local_index(light->object_index) != NONE)
#endif
				)
			{
				struct rasterizer_lens_flare_submit_parameters lens_flare_parameters;

				lens_flare_parameters.definition = lens_flare_definition_get(
					definition->lens_flare.index);
#ifdef HALO_LINUX
				{
					/* (its flare flashes with it: h2_light_animation_scale) */
					real animation = h2_light_animation_scale(definition, (real)game_time_get() / 30.0f);
					real_rgb_color flare_color;

					flare_color.red = light->color.red * animation;
					flare_color.green = light->color.green * animation;
					flare_color.blue = light->color.blue * animation;
					lens_flare_parameters.compressed_light_color =
						real_a_rgb_color_to_pixel32(lens_flare_scale, &flare_color);
				}
#else
				lens_flare_parameters.compressed_light_color =
					real_a_rgb_color_to_pixel32(lens_flare_scale, &light->color);
#endif
				lens_flare_parameters.compressed_light_scale =
					compress_real_to_int8(intensity);
				lens_flare_parameters.compressed_window_index = (byte)render.window_index;
				lens_flare_parameters.light_index =
					(short)DATUM_INDEX_TO_ABSOLUTE_INDEX(scene_light_handle);
				lens_flare_parameters.light_identifier =
					(short)DATUM_INDEX_TO_IDENTIFIER(scene_light_handle);
				match_assert(
					"c:\\halo\\SOURCE\\objects\\object_lights.c",
					0x21C,
					lens_flare_parameters.light_identifier!=0);
				if (lens_flare_parameters.light_identifier == NONE)
				{
					lens_flare_parameters.light_identifier = 0;
				}

				if (light->parent_light_index == NONE)
				{
					char const *marker_name = object_get_attachment_marker_name(
						light->object_index,
						light->attachment_marker_index);
					struct object_marker markers[MAXIMUM_LENS_FLARES_PER_LIGHT];
					short marker_count = 0;
					short marker_index;

					if (object->object.type == _object_type_weapon
						&& object->object.parent_object_index != NONE)
					{
						marker_count = first_person_weapon_get_marker_by_name_render(
							light->object_index,
							marker_name,
							markers,
							MAXIMUM_LENS_FLARES_PER_LIGHT);
						if (marker_count > 0)
						{
							lens_flare_parameters.compressed_window_index |=
								LENS_FLARE_FIRST_PERSON_MARKER_FLAG;
						}
					}
					if (!marker_count)
					{
						marker_count = object_get_marker_by_name(
							light->object_index,
							marker_name,
							markers,
							MAXIMUM_LENS_FLARES_PER_LIGHT);
					}

					for (marker_index = 0;
						marker_index < marker_count;
						marker_index++)
					{
						lens_flare_parameters.position = markers[marker_index].matrix.position;
						/* (port) a Halo 2 cinematic's shrunk ship: its flares
						as small as it (world size, drawn about the camera) */
						{
							extern boolean h2_scripts_level(void);

							rasterizer_lens_flare_radius_scale = h2_scripts_level_fast() && markers[marker_index].matrix.scale > 0.0f &&
								markers[marker_index].matrix.scale < 1.0f ? markers[marker_index].matrix.scale : 1.0f;
						}
						lens_flare_parameters.compressed_direction =
							compress_real_vector3d_to_int32_clamp(
								&markers[marker_index].matrix.forward);
						lens_flare_parameters.compressed_up =
							compress_real_vector3d_to_int32_clamp(
								&markers[marker_index].matrix.up);
						lens_flare_parameters.lens_flare_index = marker_index;
						rasterizer_lens_flare_submit(&lens_flare_parameters);
						rasterizer_lens_flare_radius_scale = 1.0f;
					}
				}
				else
				{
					lens_flare_parameters.position = light->position;
					lens_flare_parameters.compressed_direction =
						compress_real_vector3d_to_int32_clamp(&light->forward);
					lens_flare_parameters.compressed_up =
						compress_real_vector3d_to_int32_clamp(&light->up);
					lens_flare_parameters.lens_flare_index = 0;
					rasterizer_lens_flare_submit(&lens_flare_parameters);
				}
			}
		}
	}

	for (queued_lens_flare_index = 0;
		queued_lens_flare_index < lights_globals.queued_lens_flare_count;
		queued_lens_flare_index++)
	{
		rasterizer_lens_flare_submit(
			&lights_globals.queued_lens_flares[queued_lens_flare_index]);
	}
	lights_globals.queued_lens_flare_count = 0;
	rasterizer_lights_end();
	#ifdef HALO_LINUX
	if (lights_log_level() > 0)
	{
		static unsigned long last_ms;
		unsigned long now_ms = system_milliseconds();

		if (now_ms - last_ms >= 1000)
		{
			short index;

			last_ms = now_ms;
			platform_log("lights: %d in view, %d submitted (cap %d)", lights_globals.scene_point_light_count,
				debug_rasterizer_light_count, lights_scene_maximum());
			for (index = 0; index < lights_globals.scene_point_light_count; index++)
			{
				struct light_datum *light = light_get(lights_globals.scene_point_lights[index]);
				struct point_light_definition *definition = light ? light_definition_get(light->definition_index) : NULL;
				struct object_datum *object = light && light->object_index != NONE ? object_try_and_get(light->object_index) : NULL;
				long parent = object ? object_get_ultimate_parent(light->object_index) : NONE;

				if (!light || !definition)
					continue;
				if (lights_log_level() < 2 && !TEST_FLAG(definition->flags, _light_definition_is_first_person_flashlight_bit) &&
					!(parent != NONE && player_index_from_unit_index(parent) != NONE))
				{
					continue;
				}
				platform_log("lights:   %d: %s flags %x, object type %d, a player's %s, radius %.2f, %s", index,
					tag_get_name(light->definition_index), (unsigned)definition->flags, object ? object->object.type : -1,
					parent != NONE && player_index_from_unit_index(parent) != NONE ? "yes" : "no", light->radius,
					light->rasterizer_light_index != NONE ? "submitted" : "NOT submitted");
			}
		}
	}
#endif
	profile_exit(lights_section);

	return;
}

void light_delete(
	long light_index)
{
	struct light_datum *light = datum_try_and_get(light_data, light_index);

	/* port: not one let go of (lights_port_recover) */
	if (!light)
		return;
#ifdef HALO_LINUX
	/* (ptick.h) the serial side's deletion: an event for the pending
	speculations' illumination queries, the relink bracketed */
	if (TEST_FLAG(light->flags, _point_light_connects_to_map_bit))
	{
		real_point3d center;
		real radius;

		if (halo_ptick_light_sphere(light_index, &center, &radius))
			halo_ptick_relink_event(&center, radius);
	}
	halo_ptick_relink_begin();
#endif
	cluster_partition_disconnect(
		&light_cluster_partition,
		light_index,
		&light->cluster_reference);
#ifdef HALO_LINUX
	halo_ptick_relink_end();
#endif
	datum_delete(light_data, light_index);

	return;
}

real object_get_self_illumination(
	long object_index)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *definition = object_definition_get(object->definition_index);
	real illumination = 0.0f;
	short attachment_index = 0;
	/* port: the attachments attachments_new made (a map's count; past them
	the types and indices were the object's other fields; retail has up to
	8) */
	short attachment_count = (short)MIN(definition->object.attachments.count, MAXIMUM_NUMBER_OF_ATTACHMENTS_PER_OBJECT);

	if (attachment_count > 0)
	{
		do
		{
			if (object->object.attachment_types[attachment_index] == _object_attachment_type_light
				&& object->object.attachment_indices[attachment_index] != NONE)
			{
				struct light_datum *light = datum_try_and_get(light_data, object->object.attachment_indices[attachment_index]);

				/* (port: not one let go of: lights_port_recover) */
				if (light)
					illumination += real_rgb_color_brightness(&light->color);
			}
			attachment_index++;
		}
		while (attachment_index < attachment_count);
	}

	if (object->object.first_child_object_index != NONE)
	{
		illumination += object_get_self_illumination(object->object.first_child_object_index);
	}
	if (object->object.next_object_index != NONE)
	{
		illumination += object_get_self_illumination(object->object.next_object_index);
	}

	return illumination;
}

void lights_queue_lens_flare(
	long lens_flare_definition_index,
	real_point3d const *position,
	real_vector3d const *direction,
	real_vector3d const *up,
	real_rgb_color const *color,
	real scale)
{
	if (lights_globals.queued_lens_flare_count < MAXIMUM_QUEUED_LENS_FLARES
		&& (color->red != 0.0f || color->green != 0.0f || color->blue != 0.0f))
	{
		struct rasterizer_lens_flare_submit_parameters *lens_flare_parameters =
			&lights_globals.queued_lens_flares[lights_globals.queued_lens_flare_count];

		lens_flare_parameters->compressed_light_color = real_a_rgb_color_to_pixel32(1.0f, color);
		lens_flare_parameters->compressed_light_scale = compress_real_to_int8(scale);
		lens_flare_parameters->definition = lens_flare_definition_get(lens_flare_definition_index);
		lens_flare_parameters->position = *position;
		lens_flare_parameters->compressed_direction = compress_real_vector3d_to_int32_clamp(direction);
		lens_flare_parameters->compressed_up = compress_real_vector3d_to_int32_clamp(up);
		lens_flare_parameters->compressed_window_index = (byte)render.window_index;
		lens_flare_parameters->light_index = NONE;
		lens_flare_parameters->light_identifier = NONE;
		lens_flare_parameters->lens_flare_index = lights_globals.queued_lens_flare_count;
		lights_globals.queued_lens_flare_count++;
	}

	return;
}

#ifdef HALO_LINUX
/* (port) the light a converted Halo 2 level's own decal (a sign, a
hazard stripe: structure_runtime_decals.c) is drawn in: the lightmap where
the ray from origin along direction meets the structure, its luminance as
Halo 2 lights its lit decals (halo2-decomp unknown_180d80.cpp: the cluster
query's colour, 0.299 red 0.587 green 0.114 blue), the overbright tier's
lightmap doubled as the environment's is (checked against the owner's MCC
shots of Zanzibar's generator room: its hazard sign and caution label).
FALSE on this engine's own levels (their decals' colours as they are) */
boolean structure_decal_light(
	real_point3d const *origin,
	real_vector3d const *direction,
	real_rgb_color *light)
{
	short lightmap_index;
	short material_index;
	long surface_index;
	real s;
	real t;
	real_point3d collision_point;
	struct structure_bsp *structure = global_structure_bsp_get();
	struct structure_lightmap *lightmap;
	struct structure_material *material;
	struct bitmap_data *lightmap_bitmap;
	real luminance;
	char const *scenario = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;

	/* (a converted level's scenario is h2\<name>: h2_level.c) */
	if (!scenario || scenario[0] != 'h' || strncmp(scenario, "h2\\", 3)) /* (perf/ce-floor-3: the first character inline) */
		return FALSE;
	/* (where the lightmap under it cannot be read - the classic tier's
	structure, a ray that meets nothing - an interior's light, about what
	the overbright tier finds on Zanzibar's walls) */
	light->red = light->green = light->blue = 0.6f;
	if (!h2_lighting_overbright() ||
		!structure_test_vector(origin, direction, &collision_point, &lightmap_index, &material_index, &surface_index, &s, &t) ||
		structure->lightmap_group.index == NONE || lightmap_index < 0 || lightmap_index >= structure->lightmaps.count)
	{
		return TRUE;
	}
	lightmap = TAG_BLOCK_GET_ELEMENT(&structure->lightmaps, lightmap_index, struct structure_lightmap);
	if (lightmap->bitmap_index == NONE || material_index < 0 || material_index >= lightmap->materials.count ||
		surface_index < 0 || surface_index >= structure->surfaces.count)
	{
		return TRUE;
	}
	material = TAG_BLOCK_GET_ELEMENT(&lightmap->materials, material_index, struct structure_material);
	lightmap_bitmap = bitmap_group_try_and_get_bitmap(structure->lightmap_group.index, lightmap->bitmap_index);
	if (!lightmap_bitmap || !texture_cache_bitmap_load(lightmap_bitmap))
		return TRUE;
	sample_lightmap(material, lightmap_bitmap,
		TAG_BLOCK_GET_ELEMENT(&structure->surfaces, surface_index, struct structure_surface), s, t, light);
	{
		float c[3];

		c[0] = light->red, c[1] = light->green, c[2] = light->blue;
		h2_lighting_object_lightmap_color(c);
		/* (and doubled again: the light a surface facing it has, as the
		environment's lightmap pass gives it - Halo 2's lightmap times one
		plus its incident intensity, about one, h2_level.c lightmaps_begin) */
		luminance = 2.0f * (0.299f * c[0] + 0.587f * c[1] + 0.114f * c[2]);
	}
	luminance = PIN(luminance, 0.0f, 1.0f);
	light->red = light->green = light->blue = luminance;

	return TRUE;
}

#endif

#ifdef HALO_LINUX
/* (port) the light a converted Halo 2 level's particle takes from the
lightmap under it (Halo 2's "receive lightmap lighting" particles: the
dust, rocks, impact bursts and blood, h2_effects.c): the lightmap's colour
there as Halo 2's lit things are drawn in it - the overbright tier's texel
doubled (h2_lighting_object_lightmap_color), then doubled again as a
surface facing the light is (structure_decal_light's) - clamped to one.
This engine's own reading (the texel plus a tenth) left them about half as
bright as the ground: the dirt clumps black. Where it cannot be read, an
interior's light. FALSE on this engine's own levels */
static boolean light_particle_halo2(
	real_point3d const *position,
	real_rgb_color *light,
	boolean block)
{
	short lightmap_index;
	short material_index;
	long surface_index;
	real s;
	real t;
	real_point3d collision_point;
	struct structure_bsp *structure;
	struct structure_lightmap *lightmap;
	struct structure_material *material;
	struct bitmap_data *lightmap_bitmap;
	char const *scenario = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;
	float c[3];
	short k;

	/* (a converted level's scenario is h2\<name>: h2_level.c) */
	if (!scenario || scenario[0] != 'h' || strncmp(scenario, "h2\\", 3) || HALO_ENV_ONCE("HALO_H2_PARTICLE_LIGHT_OLD"))
		return FALSE;
	light->red = light->green = light->blue = 0.6f;
	structure = global_structure_bsp_get();
	if (!h2_lighting_overbright() ||
		!structure_test_vector(position, &lightmap_sample_raycast_down, &collision_point, &lightmap_index, &material_index, &surface_index, &s, &t) ||
		structure->lightmap_group.index == NONE || lightmap_index < 0 || lightmap_index >= structure->lightmaps.count)
	{
		return TRUE;
	}
	lightmap = TAG_BLOCK_GET_ELEMENT(&structure->lightmaps, lightmap_index, struct structure_lightmap);
	if (lightmap->bitmap_index == NONE || material_index < 0 || material_index >= lightmap->materials.count ||
		surface_index < 0 || surface_index >= structure->surfaces.count)
	{
		return TRUE;
	}
	material = TAG_BLOCK_GET_ELEMENT(&lightmap->materials, material_index, struct structure_material);
	lightmap_bitmap = bitmap_group_try_and_get_bitmap(structure->lightmap_group.index, lightmap->bitmap_index);
	if (!lightmap_bitmap || !((block && texture_cache_bitmap_load(lightmap_bitmap)) ||
		_texture_cache_bitmap_get_hardware_format(lightmap_bitmap, FALSE, FALSE)))
	{
		return TRUE;
	}
	sample_lightmap(material, lightmap_bitmap,
		TAG_BLOCK_GET_ELEMENT(&structure->surfaces, surface_index, struct structure_surface), s, t, light);
	c[0] = light->red, c[1] = light->green, c[2] = light->blue;
	h2_lighting_object_lightmap_color(c);
	for (k = 0; k < 3; k++)
		c[k] = PIN(2.0f * c[k], 0.0f, 1.0f);
	light->red = c[0], light->green = c[1], light->blue = c[2];
	return TRUE;
}
#endif

void light_particle(
	real_point3d const *position,
	real_rgb_color *light,
	real_rgb_color *diffuse,
	boolean block)
{
	short lightmap_index;
	short material_index;
	long surface_index;
	real s;
	real t;
	real_point3d collision_point;

	*light = *global_real_rgb_grey;
	*diffuse = *global_real_rgb_grey;
#ifdef HALO_LINUX
	if (light_particle_halo2(position, light, block))
		return;
#endif
	if (structure_test_vector(
		position,
		&lightmap_sample_raycast_down,
		&collision_point,
		&lightmap_index,
		&material_index,
		&surface_index,
		&s,
		&t))
	{
		struct structure_bsp *structure = global_structure_bsp_get();
		struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(
			&structure->lightmaps,
			lightmap_index,
			struct structure_lightmap);
		struct structure_material *material = TAG_BLOCK_GET_ELEMENT(
			&lightmap->materials,
			material_index,
			struct structure_material);
		struct shader *shader = shader_definition_get(material->shader.index);

		if (shader->base.type == _shader_type_environment)
		{
			struct shader_environment_definition *shader_environment =
				shader_environment_definition_get(shader);

			if (structure->lightmap_group.index != NONE
				&& shader_environment->base_map.index != NONE
				&& lightmap->bitmap_index != NONE)
			{
				struct bitmap_data *lightmap_bitmap = bitmap_group_try_and_get_bitmap(
					structure->lightmap_group.index,
					lightmap->bitmap_index);
				struct bitmap_data *diffuse_bitmap = bitmap_group_try_and_get_bitmap(
					shader_environment->base_map.index,
					(short)(material->permutation_index
						% bitmap_group_get(shader_environment->base_map.index)->bitmaps.count));
				struct structure_surface const *surface = NULL;

				if (lightmap_bitmap
					&& ((block && texture_cache_bitmap_load(lightmap_bitmap))
						|| _texture_cache_bitmap_get_hardware_format(lightmap_bitmap, FALSE, FALSE)))
				{
					surface = TAG_BLOCK_GET_ELEMENT(
						&structure->surfaces,
						surface_index,
						struct structure_surface);
					sample_lightmap(material, lightmap_bitmap, surface, s, t, light);
					light->red = MIN(light->red + 0.1f, 1.0f);
					light->green = MIN(light->green + 0.1f, 1.0f);
					light->blue = MIN(light->blue + 0.1f, 1.0f);
				}

				if (diffuse_bitmap
					&& ((block && texture_cache_bitmap_load(diffuse_bitmap))
						|| _texture_cache_bitmap_get_hardware_format(diffuse_bitmap, FALSE, FALSE)))
				{
					if (!surface)
					{
						surface = TAG_BLOCK_GET_ELEMENT(
							&structure->surfaces,
							surface_index,
							struct structure_surface);
					}
					sample_diffuse_texture(material, diffuse_bitmap, surface, s, t, diffuse);
				}
			}
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port, ptick.h) the list half of light_disconnect_from_map, replayed at a
speculation's commit (its flag was cleared during the run) */
void light_disconnect_from_map_list_half(
	long light_index)
{
	struct light_datum *light = light_get(light_index);

	if (TEST_FLAG(light->flags, _point_light_connects_to_map_bit))
	{
		real_point3d center;
		real radius;

		/* (ptick.h) the sphere it leaves the lists with (a replay at a commit
		records the snapshot's position too), for the pending speculations'
		illumination queries; the relink bracketed for the helpers' walks */
		if (halo_ptick_light_sphere(light_index, &center, &radius))
			halo_ptick_relink_event(&center, radius);
		halo_ptick_relink_begin();
		cluster_partition_disconnect(
			&light_cluster_partition,
			light_index,
			&light->cluster_reference);
		halo_ptick_relink_end();
	}
}
#endif

void light_disconnect_from_map(
	long light_index)
{
	HALO_OBJECTS_PHASE_PUSH(_objects_phase_lights);
	struct light_datum *light = light_get(light_index);

#ifdef HALO_LINUX
	/* (port, ptick.h) a speculative run: the light's own flag now (the
	update's later tests of it must see what the serial run's would), the
	list half recorded for the commit */
	if (HALO_PTICK_SPECULATING())
	{
		if (TEST_FLAG(light->flags, _point_light_connects_to_map_bit))
		{
			halo_ptick_defer_object(_ptick_deferred_light_disconnect, light_index);
			LIGHT_SET_FLAG(light, _point_light_connected_to_map_bit, FALSE);
		}
		HALO_OBJECTS_PHASE_POP();
		return;
	}
#endif

	if (TEST_FLAG(light->flags, _point_light_connects_to_map_bit))
	{
		match_assert(
			"c:\\halo\\SOURCE\\objects\\object_lights.c",
			0x4D0,
			TEST_FLAG(light->flags, _point_light_connected_to_map_bit));
		cluster_partition_disconnect(
			&light_cluster_partition,
			light_index,
			&light->cluster_reference);
		LIGHT_SET_FLAG(light, _point_light_connected_to_map_bit, FALSE);
	}

	HALO_OBJECTS_PHASE_POP();
	return;
}

void lights_disconnect_from_structure_bsp(
	void)
{
	long light_index;

	for (light_index = data_next_index(light_data, NONE);
		light_index != NONE;
		light_index = data_next_index(light_data, light_index))
	{
		struct light_datum *light = light_get(light_index);

		if (TEST_FLAG(light->flags, _point_light_connected_to_map_bit))
		{
			light_disconnect_from_map(light_index);
			LIGHT_SET_FLAG(light, _point_light_connected_to_map_bit, TRUE);
		}
	}

	return;
}

void lights_reconnect_to_structure_bsp(
	void)
{
	long light_index;

	for (light_index = data_next_index(light_data, NONE);
		light_index != NONE;
		light_index = data_next_index(light_data, light_index))
	{
		struct light_datum *light = light_get(light_index);

		if (TEST_FLAG(light->flags, _point_light_connected_to_map_bit))
		{
			LIGHT_SET_FLAG(light, _point_light_connected_to_map_bit, FALSE);
			light_reconnect_to_map(light_index);
		}
	}

	return;
}

static void light_marker_begin(
	void)
{
#ifdef HALO_LINUX
	halo_marker_lock(_halo_marker_light);
#endif
	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0x664,
		!lights_globals.marker_initialized);
	lights_globals.marker++;
	lights_globals.marker_initialized = TRUE;

	return;
}

static boolean light_mark(
	long light_index)
{
	struct light_datum *light = light_get(light_index);

	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0x67F,
		lights_globals.marker_initialized);
	if (light->marker != lights_globals.marker)
	{
		light->marker = lights_globals.marker;
		return TRUE;
	}

	return FALSE;
}

static boolean light_unmarked(
	long light_index)
{
#ifdef HALO_LINUX
	/* (port) a render walking clusters while the tick creates and deletes
	lights (render_epoch.h): a light it cannot get is treated as marked */
	struct light_datum *light = datum_try_and_get(light_data, light_index);

	if (!light)
		return FALSE;
#else
	struct light_datum *light = light_get(light_index);
#endif

	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0x66F,
		lights_globals.marker_initialized);
	if (light->marker != lights_globals.marker)
	{
		return TRUE;
	}

	return FALSE;
}

static void light_marker_end(
	void)
{
	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0x68E,
		lights_globals.marker_initialized);
	lights_globals.marker_initialized = FALSE;
#ifdef HALO_LINUX
	halo_marker_unlock(_halo_marker_light);
#endif

	return;
}

static void render_debug_light(
	long light_index)
{
	if (debug_lights)
	{
		struct light_datum *light = light_get(light_index);
		struct point_light_definition *definition = light_definition_get(light->definition_index);
		real radius = definition->radius_modifier_upper_bound * definition->radius;
		real_argb_color color = *global_real_argb_orange;

		render_debug_sphere(
			TRUE,
			&light->position,
			definition->lens_flare_radius,
			global_real_argb_white);
		render_debug_sphere(
			TRUE,
			&light->position,
			light->radius,
			&color);
		color.red *= 0.8f;
		color.green *= 0.8f;
		color.blue *= 0.8f;
		if (!TEST_FLAG(definition->flags, _light_definition_no_specular_bit))
		{
			radius *= definition->specular_radius_multiplier;
			render_debug_sphere(
				TRUE,
				&light->position,
				definition->specular_radius_multiplier * light->radius,
				&color);
		}
		color.red *= 0.8f;
		color.green *= 0.8f;
		color.blue *= 0.8f;
		render_debug_sphere(
			TRUE,
			&light->position,
			radius,
			&color);
	}

	return;
}

/* ---------- private code */

static real light_attenuation(
	real radius,
	real distance)
{
	return 1.0f - (distance * distance) / (radius * radius);
}

static void brighten_real_rgb_color(
	real_rgb_color *color,
	real fraction)
{
	real maximum = MAX(color->red, MAX(color->green, color->blue));
	real scale = fraction + 1.0f;
	real scaled_maximum = scale * maximum;

	if (scaled_maximum > 1.0f)
	{
		scale = 1.0f / maximum;
	}
	else if (scaled_maximum < fraction)
	{
		scale = fraction / maximum;
	}

	color->red *= scale;
	color->green *= scale;
	color->blue *= scale;

	return;
}

#ifdef HALO_LINUX
static long render_cluster_get_first_light(
	long *iterator,
	short cluster_index)
{
	return render_tick_cluster_list_first(_tick_cluster_list_light, iterator, cluster_index);
}

static long render_cluster_get_next_light(
	long *iterator)
{
	return render_tick_cluster_list_next(_tick_cluster_list_light, iterator);
}
#endif

static long cluster_get_first_light(
	long *reference_index,
	short cluster_index)
{
	return cluster_partition_get_first_datum(
		&light_cluster_partition,
		reference_index,
		cluster_index);
}

static long cluster_get_next_light(
	long *reference_index)
{
	return cluster_partition_get_next_datum(
		&light_cluster_partition,
		reference_index);
}

static void light_compute_bounding_sphere(
	long light_index,
	boolean maximum,
	boolean specular,
	boolean lens_flare_only,
	real_point3d *position,
	real *radius)
{
	struct light_datum *light = light_get(light_index);
	struct point_light_definition *definition = light_definition_get(light->definition_index);
	real light_radius = maximum
		? definition->radius_modifier_upper_bound * definition->radius
		: light->radius;

	if (!TEST_FLAG(definition->flags, _light_definition_no_specular_bit)
		&& (specular || maximum))
	{
		light_radius *= definition->specular_radius_multiplier;
	}

	if (lens_flare_only && light_radius < definition->lens_flare_radius)
	{
		*position = light->position;
		*radius = definition->lens_flare_radius;
	}
	else if (definition->cutoff_angle < _pi / 2)
	{
		if (definition->cutoff_angle < _pi / 4)
		{
			light_radius = *radius = light_radius / definition->runtime_cosine_cutoff_angle;
			position->x = light_radius * light->forward.i + light->position.x;
			position->y = light_radius * light->forward.j + light->position.y;
			position->z = light_radius * light->forward.k + light->position.z;
		}
		else
		{
			*radius = light_radius * definition->runtime_sine_cutoff_angle;
			light_radius *= definition->runtime_cosine_cutoff_angle;
			position->x = light_radius * light->forward.i + light->position.x;
			position->y = light_radius * light->forward.j + light->position.y;
			position->z = light_radius * light->forward.k + light->position.z;
		}
	}
	else
	{
		*position = light->position;
		*radius = light_radius;
	}

	return;
}

static short light_build_cluster_array(
	long light_index,
	short maximum_count,
	short *cluster_indices)
{
	struct light_datum *light = light_get(light_index);
	short cluster_count = 0;
	short cluster_index;
	long reference_index;

	for (cluster_index = (short)cluster_partition_get_first_cluster(
			&light_cluster_partition,
			&reference_index,
			light->cluster_reference);
		cluster_count < maximum_count;
		cluster_index = (short)cluster_partition_get_next_cluster(
			&light_cluster_partition,
			&reference_index))
	{
		if (cluster_index == NONE)
		{
			break;
		}
		cluster_indices[cluster_count++] = cluster_index;
	}

	return cluster_count;
}

static void light_get_bounding_sphere(
	long light_index,
	real_point3d *position,
	real *radius)
{
	light_compute_bounding_sphere(
		light_index,
		TRUE,
		FALSE,
		TRUE,
		position,
		radius);

	return;
}

#define SCENE_LIGHT_COUNT() lights_globals.scene_point_light_count

#ifdef HALO_LINUX
/* (port, perf/h2-render-cost) HALO_RENDER_PROFILE: the dynamic lights' diffuse
pass on the structure, every 300 frames - the lights drawn a frame, their
draws, and the light definitions that drew most (draws a frame, lights a
frame, each light's mean radius) */
#include <stdlib.h>
void halo_render_draw_counts(unsigned long *stream, unsigned long *immediate);
void platform_log(char const *format, ...);
#define LIGHT_CENSUS_SLOTS 64
static struct
{
	int on;
	unsigned long frames, lights, draws;
	struct { long definition; unsigned long lights, draws; double radius; } slots[LIGHT_CENSUS_SLOTS];
} light_census = { -1 };

static void light_census_add(long definition_index, unsigned long draws, real radius)
{
	int k;

	light_census.lights++;
	light_census.draws += draws;
	for (k = 0; k < LIGHT_CENSUS_SLOTS; k++)
	{
		if (light_census.slots[k].definition == definition_index || !light_census.slots[k].lights)
		{
			light_census.slots[k].definition = definition_index;
			light_census.slots[k].lights++;
			light_census.slots[k].draws += draws;
			light_census.slots[k].radius += radius;
			return;
		}
	}
}

static void light_census_frame(void)
{
	char line[1200];
	int n = 0, shown, k;

	if (++light_census.frames < 300)
		return;
	for (shown = 0; shown < 6; shown++)
	{
		int best = -1;

		for (k = 0; k < LIGHT_CENSUS_SLOTS; k++)
			if (light_census.slots[k].lights && (best < 0 || light_census.slots[k].draws > light_census.slots[best].draws))
				best = k;
		if (best < 0)
			break;
		n += snprintf(line + n, sizeof(line) - n, " | %s %.1f draws %.2f lights r %.1f",
			tag_name_strip_path(tag_get_name(light_census.slots[best].definition)), light_census.slots[best].draws / 300.0,
			light_census.slots[best].lights / 300.0, light_census.slots[best].radius / (double)light_census.slots[best].lights);
		light_census.slots[best].lights = 0;
	}
	platform_log("light census (a frame): %.2f dynamic lights drew on the structure, %.1f draws%s",
		light_census.lights / 300.0, light_census.draws / 300.0, n ? line : "");
	memset(&light_census.slots, 0, sizeof(light_census.slots));
	light_census.frames = light_census.lights = light_census.draws = 0;
}
#endif

void lights_render_diffuse(
	void)
{
	short cluster_indices[MAXIMUM_CLUSTERS_PER_LIGHT];
	short light_index;

	rasterizer_environment_diffuse_lights_begin();
	if (should_render_lights())
	{
		for (light_index = 0;
			light_index < SCENE_LIGHT_COUNT();
			light_index++)
		{
			struct light_datum *light = light_get(
				lights_globals.scene_point_lights[light_index]);

			if (TEST_FLAG(light->flags, _point_light_dynamic_bit)
				&& light->rasterizer_light_index != NONE)
			{
				boolean skip_clusters = TEST_FLAG(light->flags,
						_point_light_attached_to_first_person_weapon_bit)
					&& TEST_FLAG(light_definition_get(light->definition_index)->flags,
						_light_definition_supersize_in_first_person_bit);
				short cluster_count = 0;
				real_point3d center;
				real radius;

				if (!skip_clusters)
				{
					cluster_count = light_build_cluster_array(
						lights_globals.scene_point_lights[light_index],
						MAXIMUM_CLUSTERS_PER_LIGHT,
						cluster_indices);
				}
				light_compute_bounding_sphere(
					lights_globals.scene_point_lights[light_index],
					FALSE,
					FALSE,
					FALSE,
					&center,
					&radius);
#ifdef HALO_LINUX
				unsigned long census_stream = 0, census_immediate = 0;

				if (light_census.on < 0)
					light_census.on = getenv("HALO_RENDER_PROFILE") && atoi(getenv("HALO_RENDER_PROFILE")) > 0;
				if (light_census.on)
					halo_render_draw_counts(&census_stream, &census_immediate);
#endif
				structure_render_diffuse_light(
					light->rasterizer_light_index,
					&center,
					radius,
					cluster_count,
					skip_clusters ? NULL : cluster_indices);
#ifdef HALO_LINUX
				/* (HALO_H2_LIGHT_LIST=N, tests: every Nth frame the dynamic
				lights drawn on the environment - light tag, owner, place,
				radius, colour) */
				{
					static long list_every = -1, list_frame;

					if (list_every < 0)
						list_every = getenv("HALO_H2_LIGHT_LIST") ? atol(getenv("HALO_H2_LIGHT_LIST")) : 0;
					if (list_every > 0 && light_index == 0)
						list_frame++;
					if (list_every > 0 && list_frame % list_every == 0)
					{
						struct object_datum *owner = light->object_index != NONE ? object_get(light->object_index) : NULL;

						platform_log("light list: frame %ld: %s on %s at %.2f %.2f %.2f r %.2f colour %.2f %.2f %.2f",
							list_frame, tag_get_name(light->definition_index),
							owner ? tag_get_name(owner->definition_index) : "-", center.x, center.y, center.z, radius,
							light->color.red, light->color.green, light->color.blue);
					}
				}
				if (light_census.on)
				{
					unsigned long stream_now, immediate_now;

					halo_render_draw_counts(&stream_now, &immediate_now);
					light_census_add(light->definition_index, stream_now + immediate_now - census_stream - census_immediate, radius);
				}
#endif
			}
		}
	}
	rasterizer_environment_diffuse_lights_end();
#ifdef HALO_LINUX
	if (light_census.on > 0)
		light_census_frame();
#endif

	return;
}

void lights_render_specular(
	void)
{
	short cluster_indices[MAXIMUM_CLUSTERS_PER_LIGHT];
	short light_index;

#ifdef HALO_LINUX
	/* (port, perf/ce-fights-30: a preset cut) HALO_SPECULAR_LIGHTS=n: the
	dynamic lights' specular pass (each light another pass over the
	structure it reaches: plasma bolts in Halo CE's fights, 10-20 ms of the
	Vita's GPU in b30's interior) drawn for the n lights nearest the camera
	(their sphere's edge), the first-person weapon's always; -1 (the
	default) every light, as the Xbox. Their diffuse pass is untouched.
	Drawing only. Read again when a setting changes (@set) */
	static int specular_cap = -2;
	static unsigned long specular_settings_seen;
	extern volatile unsigned long halo_settings_generation;
	unsigned char specular_chosen[NUMBEROF(lights_globals.scene_point_lights)];
	short chosen_count = 0;

	if (specular_cap < -1 || specular_settings_seen != halo_settings_generation)
	{
		char const *setting = getenv("HALO_SPECULAR_LIGHTS");

		specular_settings_seen = halo_settings_generation;
		specular_cap = setting && *setting ? atoi(setting) : -1;
		if (specular_cap < -1)
			specular_cap = -1;
	}
	memset(specular_chosen, specular_cap < 0, sizeof(specular_chosen));
	if (specular_cap >= 0 && should_render_lights())
	{
		real distances[NUMBEROF(lights_globals.scene_point_lights)];
		short count = SCENE_LIGHT_COUNT() < (short)NUMBEROF(lights_globals.scene_point_lights) ? SCENE_LIGHT_COUNT() :
			(short)NUMBEROF(lights_globals.scene_point_lights);

		for (light_index = 0; light_index < count; light_index++)
		{
			struct light_datum *light = light_get(lights_globals.scene_point_lights[light_index]);
			real_point3d center;
			real radius;

			light_compute_bounding_sphere(lights_globals.scene_point_lights[light_index], FALSE, TRUE, FALSE, &center, &radius);
			distances[light_index] = (real)sqrt(distance_squared3d(&center, &render.camera.position)) - radius;
			if (TEST_FLAG(light->flags, _point_light_attached_to_first_person_weapon_bit))
				specular_chosen[light_index] = 1;
		}
		while (chosen_count < specular_cap)
		{
			short best = NONE;

			for (light_index = 0; light_index < count; light_index++)
				if (!specular_chosen[light_index] && (best == NONE || distances[light_index] < distances[best]))
					best = light_index;
			if (best == NONE)
				break;
			specular_chosen[best] = 1;
			chosen_count++;
		}
	}
#endif
	rasterizer_environment_specular_lights_begin();
	if (should_render_lights())
	{
		for (light_index = 0;
			light_index < SCENE_LIGHT_COUNT();
			light_index++)
		{
			struct light_datum *light = light_get(
				lights_globals.scene_point_lights[light_index]);

			if (TEST_FLAG(light->flags, _point_light_dynamic_bit)
				&& light->rasterizer_light_index != NONE
#ifdef HALO_LINUX
				&& (light_index >= (short)NUMBEROF(lights_globals.scene_point_lights) || specular_chosen[light_index])
#endif
				&& !TEST_FLAG(light_definition_get(light->definition_index)->flags,
					_light_definition_no_specular_bit))
			{
				boolean skip_clusters = TEST_FLAG(light->flags,
						_point_light_attached_to_first_person_weapon_bit)
					&& TEST_FLAG(light_definition_get(light->definition_index)->flags,
						_light_definition_supersize_in_first_person_bit);
				short cluster_count = 0;
				real_point3d center;
				real radius;

				if (!skip_clusters)
				{
					cluster_count = light_build_cluster_array(
						lights_globals.scene_point_lights[light_index],
						MAXIMUM_CLUSTERS_PER_LIGHT,
						cluster_indices);
				}
				light_compute_bounding_sphere(
					lights_globals.scene_point_lights[light_index],
					FALSE,
					TRUE,
					FALSE,
					&center,
					&radius);
				structure_render_specular_light(
					light->rasterizer_light_index,
					&center,
					radius,
					cluster_count,
					skip_clusters ? NULL : cluster_indices);
			}
		}
	}
	rasterizer_environment_specular_lights_end();

	return;
}

#ifdef HALO_LINUX
/* (port) HALO_LIGHT_CLUSTER_CACHE (1, the default; 0 off; 2 verify): the
clusters each light's bounding sphere was last found to span, kept by the
light. A weapon's, a unit's or a vehicle's lights are taken out of their
clusters and put back every tick their object's lighting is recomputed
(objects.c, object_connect_lights: ~250 a tick in a 15-bot Blood Gulch),
moved or not, each with a walk of the structure's portals from its cluster
(structure_clusters_in_sphere, through cluster_partition_reconnect). That
walk's answer is a function of the structure bsp, the cluster it starts in,
the sphere's center and its radius alone, so a light put back with all four
as when it was last put back (bit for bit; the bsp by
halo_structure_bsp_generation) spans the clusters it spanned then, in the
same order, and is put back into them without the walk; anything else walks
as before, and its answer is kept. The lists are changed as before (each
light taken out and added last), so every walk of a cluster's lights finds
them in the same order. Verify walks a kept answer again and compares it
(light_cluster_cache_mismatches, said in halo.log). */
enum
{
	/* by the light's absolute index (the local game's 896 lights mostly fit) */
	LIGHT_CLUSTER_CACHE_ENTRIES = 1024,
	/* the most clusters an answer kept spans (one spanning more walks) */
	LIGHT_CLUSTER_CACHE_CLUSTERS = 12
};

struct light_cluster_cache_entry
{
	long light_index;
	unsigned long structure_bsp_generation;
	real_point3d position;
	real radius;
	short location_cluster_index;
	short cluster_count;
	short cluster_indices[LIGHT_CLUSTER_CACHE_CLUSTERS];
};

/* (lines_profile.c: HALO_TICK_PROFILE) */
unsigned long light_cluster_cache_hits, light_cluster_cache_misses, light_cluster_cache_mismatches;

static short light_clusters_in_sphere(
	long light_index,
	real_point3d const *position,
	real radius,
	struct location const *location,
	short *cluster_indices)
{
	extern unsigned long halo_structure_bsp_generation;
	static int mode = -1;
	static struct light_cluster_cache_entry *entries;
	struct light_cluster_cache_entry *entry;
	short cluster_count;

	if (mode < 0)
	{
		char const *setting = getenv("HALO_LIGHT_CLUSTER_CACHE");

		mode = setting && *setting ? atoi(setting) : 1;
		if (mode)
		{
			entries = (struct light_cluster_cache_entry *)calloc(LIGHT_CLUSTER_CACHE_ENTRIES, sizeof(*entries));
			if (!entries)
				mode = 0;
		}
	}
	if (!mode)
		return cluster_partition_clusters_in_sphere(position, radius, location, cluster_indices);

	entry = &entries[DATUM_INDEX_TO_ABSOLUTE_INDEX(light_index) % LIGHT_CLUSTER_CACHE_ENTRIES];
	if (entry->light_index == light_index &&
		entry->structure_bsp_generation == halo_structure_bsp_generation &&
		entry->location_cluster_index == location->cluster_index &&
		!memcmp(&entry->position, position, sizeof(entry->position)) &&
		!memcmp(&entry->radius, &radius, sizeof(entry->radius)))
	{
		light_cluster_cache_hits++;
		csmemcpy(cluster_indices, entry->cluster_indices, entry->cluster_count * sizeof(*cluster_indices));
		cluster_count = entry->cluster_count;
		if (mode == 2)
		{
			short walked_indices[CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS];
			short walked_count = cluster_partition_clusters_in_sphere(position, radius, location, walked_indices);

			if (walked_count != cluster_count ||
				memcmp(walked_indices, cluster_indices, cluster_count * sizeof(*cluster_indices)))
			{
				if (light_cluster_cache_mismatches++ < 8)
				{
					platform_log("light cluster cache: light 0x%08lx kept %d clusters, the walk found %d",
						(unsigned long)light_index, (int)cluster_count, (int)walked_count);
				}
				csmemcpy(cluster_indices, walked_indices, walked_count * sizeof(*cluster_indices));
				cluster_count = walked_count;
			}
		}
		return cluster_count;
	}

	light_cluster_cache_misses++;
	cluster_count = cluster_partition_clusters_in_sphere(position, radius, location, cluster_indices);
	if (cluster_count <= LIGHT_CLUSTER_CACHE_CLUSTERS)
	{
		entry->light_index = light_index;
		entry->structure_bsp_generation = halo_structure_bsp_generation;
		entry->position = *position;
		entry->radius = radius;
		entry->location_cluster_index = location->cluster_index;
		entry->cluster_count = cluster_count;
		csmemcpy(entry->cluster_indices, cluster_indices, cluster_count * sizeof(*cluster_indices));
	}
	else
	{
		entry->light_index = NONE;
	}
	return cluster_count;
}
#endif

#ifdef HALO_LINUX
static void light_reconnect_to_map_list_half_body(long light_index); /* (perf/ce-floor) */
#endif

void light_reconnect_to_map(
	long light_index)
{
	HALO_OBJECTS_PHASE_PUSH(_objects_phase_lights);
	struct light_datum *light = light_get(light_index);
	struct point_light_definition *definition = light_definition_get(light->definition_index);
	struct object_marker markers[1];
	struct location location;
	real_point3d position;
	real radius;

	if (light->parent_light_index == NONE)
	{
		object_get_marker_by_name(
			light->object_index,
			object_get_attachment_marker_name(light->object_index, light->attachment_marker_index),
			markers,
			1);
		light->position = markers[0].matrix.position;
		light->forward = markers[0].matrix.forward;
		light->up = markers[0].matrix.up;
	}
	else if (object_try_and_get(light->object_index))
	{
		real_matrix4x3 *node_matrix = object_get_node_matrix(light->object_index, light->attachment_marker_index);

		matrix4x3_transform_point(node_matrix, &light->node.relative_position, &light->position);
		matrix4x3_transform_normal(node_matrix, &light->node.relative_forward, &light->forward);
		perpendicular3d(&light->forward, &light->up);
		normalize3d(&light->up);
	}

#ifdef HALO_LINUX
	/* (port, ptick.h) the shared-list half: now, or recorded for the commit
	(the position above is the light's own, written now) */
	if (HALO_PTICK_SPECULATING())
	{
		if (TEST_FLAG(light->flags, _point_light_connects_to_map_bit))
		{
			halo_ptick_defer_object(_ptick_deferred_lights, light_index);
			LIGHT_SET_FLAG(light, _point_light_connected_to_map_bit, TRUE);
		}
		HALO_OBJECTS_PHASE_POP();
		return;
	}
	/* (perf/ce-floor) the list half's body: inside this function's lights
	phase, no second push of it (two clock reads a reconnect on a profiled
	run, the floor check's) */
	light_reconnect_to_map_list_half_body(light_index);
	HALO_OBJECTS_PHASE_POP();
	return;
}

/* (port, ptick.h) the half of light_reconnect_to_map that relinks the light into
the light cluster partition (above) */
void light_reconnect_to_map_list_half(
	long light_index)
{
	HALO_OBJECTS_PHASE_PUSH(_objects_phase_lights);
	light_reconnect_to_map_list_half_body(light_index);
	HALO_OBJECTS_PHASE_POP();
}

static void light_reconnect_to_map_list_half_body(
	long light_index)
{
	struct light_datum *light = light_get(light_index);
	struct location location;
	real_point3d position;
	real radius;

#endif
	if (TEST_FLAG(light->flags, _point_light_connects_to_map_bit))
	{
		light_compute_bounding_sphere(
			light_index,
			TRUE,
			FALSE,
			TRUE,
			&position,
			&radius);
		/* (ptick: a replay at a commit finds the flag already set by the run) */
		if (light->object_index != NONE && object_try_and_get(light->object_index))
		{
			object_get_location(light->object_index, &location);
		}
		else
		{
			scenario_location_from_point(&location, &position);
		}
#ifdef HALO_LINUX
		/* (port) cluster_partition_reconnect, the clusters the light's
		sphere spans kept while it stays (light_clusters_in_sphere) */
		{
			short cluster_indices[CLUSTER_PARTITION_MAXIMUM_SPHERE_CLUSTERS];
			short cluster_count;

			HALO_OBJECTS_PHASE_PUSH(_objects_phase_map);
			cluster_count = light_clusters_in_sphere(light_index, &position, radius, &location, cluster_indices);
			/* (ptick.h) the sphere it enters the lists with; the relink bracketed */
			halo_ptick_relink_event(&position, radius);
			halo_ptick_relink_begin();
			cluster_partition_reconnect_to_clusters(
				&light_cluster_partition,
				light_index,
				&light->cluster_reference,
				cluster_count,
				cluster_indices);
			halo_ptick_relink_end();
			HALO_OBJECTS_PHASE_POP();
		}
#else
		cluster_partition_reconnect(
			&light_cluster_partition,
			light_index,
			&light->cluster_reference,
			&position,
			radius,
			&location);
#endif
		LIGHT_SET_FLAG(light, _point_light_connected_to_map_bit, TRUE);
	}

	return;
}

#ifdef HALO_LINUX
/* (port) HALO_DARK_LIGHTS (1, the default; 0 off). Every unit's, weapon's
and vehicle's attached lights are taken off the map and put back every
tick the object's lighting is recomputed (objects.c, object_connect_lights:
the dynamic lighting flag is never cleared), each with its marker found by
name, its sphere's clusters walked and its cluster references remade. In a
multiplayer game most of them are dark: the players' flashlights off, the
weapons' muzzle flashes between shots (a 32-player crossplay game of moving
stand-ins: 60% of the lights put back, the rest the plasma weapons'
flares; the lights were 15-20% of a client's tick,
triage/perf-111-crossplay.md). The render alone reads the lights' cluster
lists (lights_preprocess_scene, lights_find_for_object_dynamic; the units'
illumination is debug only, units.c), and it passes over a dark light: one
whose colour, worked out from its object's function value and change
colour as lights_preprocess_scene works it out, is black is given no
rasterizer light, no lens flare and no new radius, and an object it
reaches takes nothing from it (rasterizer_light_index NONE). So an
attached light that is dark when its object's lighting is recomputed -
after the object's function values, the values the render reads - is left
off the map (taken off if it was on), its marker not looked up, and is put
back as before the tick its colour is not black. What a dark light no
longer does: take one of the MAXIMUM_RENDERED_LIGHTS (128) places of a
scene's visible lights, which only a scene of more than 128 showed.
Unattached lights (effects') and a light whose object it cannot get are
put back as before. */
static boolean light_attached_dark(
	struct light_datum const *light)
{
	struct point_light_definition *definition;
	struct object_datum *object;
	real_rgb_color const *change_color;
	real_rgb_color color;
	real intensity;

	if (light->parent_light_index != NONE || light->object_index == NONE)
		return FALSE;
	object = object_try_and_get(light->object_index);
	if (!object)
		return FALSE;
	definition = light_definition_get(light->definition_index);
	object_get_function_value(light->object_index, light->function_index, &intensity);
	change_color = light->color_function_index == NONE
		? global_real_rgb_white
		: &object->object.outgoing_change_colors[light->color_function_index];
	rgb_colors_interpolate_and_scale(
		&color,
		definition->color_interpolation_flags,
		&definition->color_lower_bound,
		&definition->color_upper_bound,
		change_color,
		intensity);
	return color.red == 0.0f && color.green == 0.0f && color.blue == 0.0f;
}

static boolean light_dark_lights_enabled(
	void)
{
	static int enabled = -1;

	if (enabled < 0)
	{
		char const *setting = getenv("HALO_DARK_LIGHTS");

		enabled = setting && *setting ? atoi(setting) != 0 : 1;
	}
	return enabled;
}

/* (ptick.c) an attached light's datum and size, for the tree's snapshot */
void *halo_ptick_light_datum(long light_index, long *size)
{
	/* (an object's unused attachment slots read as light 0: not a light) */
	*size = light_data->size;
	return datum_try_and_get(light_data, light_index);
}

/* (ptick.c) the sphere the lists place a light by (its maximum radius: the
definition's, constant for the light) */
int halo_ptick_light_sphere(long light_index, void *center, float *radius)
{
	if (!datum_try_and_get(light_data, light_index))
		return 0;
	light_compute_bounding_sphere(light_index, TRUE, FALSE, TRUE, (real_point3d *)center, radius);
	return 1;
}

/* (ptick.c) where a light datum keeps its position (a snapshot's bytes) */
unsigned long halo_ptick_light_position_offset(void)
{
	return (unsigned long)offsetof(struct light_datum, position);
}

void light_attached_reconnect(
	long light_index,
	boolean disconnect,
	boolean reconnect)
{
	struct light_datum *light = light_get(light_index);
	boolean connects = TEST_FLAG(light->flags, _point_light_connects_to_map_bit);

	/* (one left off the map below has nothing to take off) */
	if (disconnect && (!connects || TEST_FLAG(light->flags, _point_light_connected_to_map_bit)))
		light_disconnect_from_map(light_index);
	if (reconnect && !(connects && light_dark_lights_enabled() && light_attached_dark(light)))
		light_reconnect_to_map(light_index);

	return;
}
#endif

static void find_point_lights_for_object_in_cluster(
	long object_index,
	short cluster_index,
	real_point3d const *center,
	real radius,
	long *light_indices,
	real *light_intensities,
	real *light_attenuations,
	short *light_count,
	short maximum_light_count)
{
	long light_index;
	long reference_index;

	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		0x544,
		lights_globals.marker_initialized);
#ifdef HALO_LINUX
	/* (port) with the tick on its thread, the cluster's lights as the
	finished tick left them, like lights_preprocess_scene's walk (the
	running tick takes the flashlight out of its clusters and back every
	tick the player moves: a search in that window missed it, and the
	object it lit was drawn dark that frame); the live list on the tick
	thread (lights_illumination_at_point) */
	boolean tick_lists = lights_render_snapshot_enabled() &&
		render_tick_cluster_lists_active(_tick_cluster_list_light);

	for (light_index = tick_lists ?
			render_tick_cluster_list_first(_tick_cluster_list_light, &reference_index, cluster_index) :
			cluster_partition_get_first_datum(&light_cluster_partition, &reference_index, cluster_index);
		light_index != NONE;
		light_index = tick_lists ?
			render_tick_cluster_list_next(_tick_cluster_list_light, &reference_index) :
			cluster_partition_get_next_datum(&light_cluster_partition, &reference_index))
#else
	for (light_index = cluster_partition_get_first_datum(&light_cluster_partition, &reference_index, cluster_index);
		light_index != NONE;
		light_index = cluster_partition_get_next_datum(&light_cluster_partition, &reference_index))
#endif
	{
		if (light_unmarked(light_index))
		{
			struct light_datum *light = light_get(light_index);

			if (light->rasterizer_light_index != NONE
				&& (light->object_index != object_index
					|| !TEST_FLAG(light_definition_get(light->definition_index)->flags,
						_light_definition_dont_light_own_object_bit)))
			{
				real distance = distance3d(&light->position, center);

				if (distance < radius + light->radius)
				{
					real attenuation = light_attenuation(light->radius, distance);
					real intensity = real_rgb_color_brightness(&light->color) * attenuation;
					short index;

					if (*light_count < maximum_light_count)
					{
						index = (*light_count)++;
					}
					else
					{
						real minimum_intensity = REAL_MAX;
						short dimmest_index = NONE;

						for (index = 0; index < *light_count; index++)
						{
							if (minimum_intensity > light_intensities[index])
							{
								minimum_intensity = light_intensities[index];
								dimmest_index = index;
							}
						}

						if (minimum_intensity < intensity)
						{
							index = dimmest_index;
						}
					}

					if (index < maximum_light_count)
					{
						light_indices[index] = light_index;
						light_intensities[index] = intensity;
						light_attenuations[index] = attenuation;
					}
				}
			}
			light_mark(light_index);
		}
	}

	return;
}

void lights_illumination_at_point(
	real_point3d const *point,
	struct location const *location,
	real_rgb_color *color)
{
	*color = *global_real_rgb_black;
#ifdef HALO_LINUX
	/* (ptick.h) a speculative run's illumination query: the point against the
	lights relinked since; its walk over the light lists bracketed */
	halo_ptick_query_sphere(point, 0.0f);
	halo_ptick_walk_begin();
#endif
	{
		short lightmap_index;
		short material_index;
		long surface_index;
		real s;
		real t;
		real_point3d collision_point;

		if (structure_test_vector(
			point,
			&lightmap_sample_raycast_down,
			&collision_point,
			&lightmap_index,
			&material_index,
			&surface_index,
			&s,
			&t))
		{
			struct structure_bsp *structure = global_structure_bsp_get();
			struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(
				&structure->lightmaps,
				lightmap_index,
				struct structure_lightmap);
			struct structure_material *material = TAG_BLOCK_GET_ELEMENT(
				&lightmap->materials,
				material_index,
				struct structure_material);

			if (structure->lightmap_group.index != NONE
				&& lightmap->bitmap_index != NONE)
			{
				struct bitmap_data *bitmap = bitmap_group_try_and_get_bitmap(
					structure->lightmap_group.index,
					lightmap->bitmap_index);
				struct structure_surface const *surface = TAG_BLOCK_GET_ELEMENT(
					&structure->surfaces,
					surface_index,
					struct structure_surface);

				match_assert(
					"c:\\halo\\SOURCE\\objects\\object_lights.c",
					854,
					material->lightmap_vertices.type==_rasterizer_vertex_type_environment_lightmap_uncompressed || material->lightmap_vertices.type==_rasterizer_vertex_type_environment_lightmap_compressed);
				if (_texture_cache_bitmap_get_hardware_format(bitmap, FALSE, FALSE))
				{
					sample_lightmap(material, bitmap, surface, s, t, color);
				}
			}
		}
	}

	if (location->cluster_index != NONE)
	{
		long light_indices[MAXIMUM_RENDERED_POINT_LIGHTS];
		real light_intensities[MAXIMUM_RENDERED_POINT_LIGHTS];
		real light_attenuations[MAXIMUM_RENDERED_POINT_LIGHTS];
		short light_count = 0;
		short light_index;

		light_marker_begin();
		find_point_lights_for_object_in_cluster(
			NONE,
			location->cluster_index,
			point,
			0.0f,
			light_indices,
			light_intensities,
			light_attenuations,
			&light_count,
			MAXIMUM_RENDERED_POINT_LIGHTS);
		light_marker_end();
		for (light_index = 0; light_index < light_count; light_index++)
		{
			struct light_datum *light = light_get(light_indices[light_index]);

			if (TEST_FLAG(light->flags, _point_light_dynamic_bit))
			{
				color->red += light->color.red * light_attenuations[light_index];
				color->green += light->color.green * light_attenuations[light_index];
				color->blue += light->color.blue * light_attenuations[light_index];
			}
		}
	}

	color->red = PIN(color->red, 0.0f, 1.0f);
	color->green = PIN(color->green, 0.0f, 1.0f);
	color->blue = PIN(color->blue, 0.0f, 1.0f);
#ifdef HALO_LINUX
	halo_ptick_walk_end();
#endif

	return;
}

#ifdef HALO_LINUX
/* (port) HALO_LIGHT_SNAPSHOT=0: the render's per-object light search walks
the live cluster lists again (the A/B switch for the walk below) */
boolean lights_render_snapshot_enabled(
	void)
{
	static int enabled = -1;

	if (enabled < 0)
	{
		const char *setting = getenv("HALO_LIGHT_SNAPSHOT");

		enabled = !setting || atoi(setting) != 0;
	}
	return enabled;
}

/* (port) the search of lights_prepare_for_object_dynamic, as light datum
indices: what the render caches between searches (render_objects.c,
HALO_LIGHTING_REFRESH_DIVISOR), since the rasterizer light indices it
translates them into are only this scene's */
void lights_find_for_object_dynamic(
	long object_index,
	long *light_indices,
	short *light_count)
{
	struct object_cluster_iterator iterator;
	real_point3d center;
	real radius;
	real light_intensities[MAXIMUM_RENDERED_POINT_LIGHTS];
	real light_attenuations[MAXIMUM_RENDERED_POINT_LIGHTS];
	short const *tick_clusters;
	short tick_cluster_count;
	short cluster_index;

	object_get_bounding_sphere(object_index, &center, &radius);
	*light_count = 0;
	light_marker_begin();
	/* (with the tick on its thread, the clusters the object was in when the
	tick drawn ended: the live references are empty while the running tick
	has the object out of the map to move it) */
	if (lights_render_snapshot_enabled() &&
		render_tick_object_clusters(object_get_ultimate_parent(object_index), &tick_clusters, &tick_cluster_count))
	{
		for (cluster_index = 0; cluster_index < tick_cluster_count; cluster_index++)
		{
			find_point_lights_for_object_in_cluster(
				object_index,
				tick_clusters[cluster_index],
				&center,
				radius,
				light_indices,
				light_intensities,
				light_attenuations,
				light_count,
				MAXIMUM_RENDERED_POINT_LIGHTS);
		}
	}
	else
	{
		for (cluster_index = object_get_first_cluster(&iterator, object_index);
			cluster_index != NONE;
			cluster_index = object_get_next_cluster(&iterator, object_index))
		{
			find_point_lights_for_object_in_cluster(
				object_index,
				cluster_index,
				&center,
				radius,
				light_indices,
				light_intensities,
				light_attenuations,
				light_count,
				MAXIMUM_RENDERED_POINT_LIGHTS);
		}
	}
	light_marker_end();

	return;
}

/* (port) ... and into this scene's rasterizer lights: a light deleted
since, or not submitted this scene (lights_preprocess_scene), is left out */
void lights_translate_for_object_dynamic(
	long const *light_indices,
	short light_count,
	struct render_lighting *lighting)
{
	short index;

	lighting->point_light_count = 0;
	for (index = 0; index < light_count; index++)
	{
		struct light_datum *light = datum_try_and_get(light_data, light_indices[index]);

		if (light && light->rasterizer_light_index != NONE &&
			light->rasterizer_light_index < debug_rasterizer_light_count)
		{
			lighting->point_light_indices[lighting->point_light_count++] = light->rasterizer_light_index;
		}
	}

	return;
}

void lights_prepare_for_object_dynamic(
	long object_index,
	struct render_lighting *lighting)
{
	long light_indices[MAXIMUM_RENDERED_POINT_LIGHTS];
	short light_count;

	lights_find_for_object_dynamic(object_index, light_indices, &light_count);
	lights_translate_for_object_dynamic(light_indices, light_count, lighting);

	return;
}
#else
void lights_prepare_for_object_dynamic(
	long object_index,
	struct render_lighting *lighting)
{
	struct object_cluster_iterator iterator;
	real_point3d center;
	real radius;
	real light_intensities[MAXIMUM_RENDERED_POINT_LIGHTS];
	real light_attenuations[MAXIMUM_RENDERED_POINT_LIGHTS];
	short cluster_index;
	short light_index;

	object_get_bounding_sphere(object_index, &center, &radius);
	lighting->point_light_count = 0;
	light_marker_begin();
	for (cluster_index = object_get_first_cluster(&iterator, object_index);
		cluster_index != NONE;
		cluster_index = object_get_next_cluster(&iterator, object_index))
	{
		find_point_lights_for_object_in_cluster(
			object_index,
			cluster_index,
			&center,
			radius,
			lighting->point_light_indices,
			light_intensities,
			light_attenuations,
			&lighting->point_light_count,
			MAXIMUM_RENDERED_POINT_LIGHTS);
	}
	light_marker_end();
	for (light_index = 0; light_index < lighting->point_light_count; light_index++)
	{
		lighting->point_light_indices[light_index] =
			light_get(lighting->point_light_indices[light_index])->rasterizer_light_index;
	}

	return;
}
#endif

static void build_distant_lights(
	long flags,
	real_vector3d const *surface_normal,
	real_rgb_color const *diffuse_color,
	real_vector3d const *radiosity_normal,
	real radiosity_accuracy,
	real_rgb_color const *lightmap_color,
	struct render_lighting *lighting)
{
	real brightness = real_rgb_color_brightness(lightmap_color);
	real accuracy, horizontal_length, ambient;

	lighting->ambient_color.red = lightmap_color->red * object_light_ambient_scale + object_light_ambient_base;
	lighting->ambient_color.green = lightmap_color->green * object_light_ambient_scale + object_light_ambient_base;
	lighting->ambient_color.blue = lightmap_color->blue * object_light_ambient_scale + object_light_ambient_base;
	lighting->distant_light_count = 2;
	lighting->distant_lights[0].color = *lightmap_color;
	lighting->distant_lights[0].direction.i = -radiosity_normal->i;
	lighting->distant_lights[0].direction.j = -radiosity_normal->j;
	lighting->distant_lights[0].direction.k = -radiosity_normal->k;
	lighting->distant_lights[1].color.red = diffuse_color->red * object_light_secondary_scale * brightness;
	lighting->distant_lights[1].color.green = diffuse_color->green * object_light_secondary_scale * brightness;
	lighting->distant_lights[1].color.blue = diffuse_color->blue * object_light_secondary_scale * brightness;
	lighting->distant_lights[1].direction = *surface_normal;
	lighting->reflection_tint_color.alpha = PIN(brightness * 1.5f + 0.25f, 0.0f, 1.0f);
	lighting->reflection_tint_color.red = PIN(diffuse_color->red * 3.0f + 0.5f, 0.0f, 1.0f);
	lighting->reflection_tint_color.green = PIN(diffuse_color->green * 3.0f + 0.5f, 0.0f, 1.0f);
	lighting->reflection_tint_color.blue = PIN(diffuse_color->blue * 3.0f + 0.5f, 0.0f, 1.0f);
	lighting->reflection_tint_color.red *= PIN(lightmap_color->red * 2.0f + 0.25f, 0.0f, 1.0f);
	lighting->reflection_tint_color.green *= PIN(lightmap_color->green * 2.0f + 0.25f, 0.0f, 1.0f);
	lighting->reflection_tint_color.blue *= PIN(lightmap_color->blue * 2.0f + 0.25f, 0.0f, 1.0f);
	accuracy = power(radiosity_accuracy, 0.25f);
	lighting->shadow_vector.i = lighting->distant_lights[0].direction.i * accuracy;
	lighting->shadow_vector.j = lighting->distant_lights[0].direction.j * accuracy;
	horizontal_length = magnitude2d((real_vector2d *)&lighting->shadow_vector);
	if (horizontal_length < 0.707f)
	{
		lighting->shadow_vector.k = -square_root(1.0f - horizontal_length * horizontal_length);
	}
	else
	{
		lighting->shadow_vector.k = -0.707f;
		horizontal_length = 0.707f / horizontal_length;
		lighting->shadow_vector.i *= horizontal_length;
		lighting->shadow_vector.j *= horizontal_length;
	}
	ambient = (1.0f - radiosity_accuracy) * 0.5f;
	lighting->shadow_color.red = PIN(1.0f - lighting->distant_lights[0].color.red * 1.3f + ambient,
		object_light_ambient_base, 1.0f);
	lighting->shadow_color.green = PIN(1.0f - lighting->distant_lights[0].color.green * 1.3f + ambient,
		object_light_ambient_base, 1.0f);
	lighting->shadow_color.blue = PIN(1.0f - lighting->distant_lights[0].color.blue * 1.3f + ambient,
		object_light_ambient_base, 1.0f);
#ifdef HALO_LINUX
	/* (port) a Halo 2 level's object: Halo 2's light under it shared out
	as ambient, sun and bounce (h2_lighting.h) */
	{
		real_rgb_color terms[4];

		if (h2_lighting_object_terms(lightmap_color->n, radiosity_accuracy, diffuse_color->n,
			terms[0].n, terms[1].n, terms[2].n, terms[3].n))
		{
			lighting->ambient_color = terms[0];
			lighting->distant_lights[0].color = terms[1];
			lighting->distant_lights[1].color = terms[2];
			lighting->shadow_color = terms[3];
			/* (Halo 2's secondary light from the side away from the primary:
			its direction the primary's turned back) */
			if (h2_lighting_object_halo2())
			{
				lighting->distant_lights[1].direction = *radiosity_normal;
				/* (Halo 2's reflection: its "object env brightness" doubled by
				its pass, whatever the light - lightmap_env's D0a= 2 R1b T0a,
				R1= $lightmap_object_env_brightness; the map, the shader's tints
				and the fresnel alone colour it) */
				lighting->reflection_tint_color.alpha = 2.0f * h2_lighting_object_env();
				lighting->reflection_tint_color.red = 1.0f;
				lighting->reflection_tint_color.green = 1.0f;
				lighting->reflection_tint_color.blue = 1.0f;
			}
		}
	}
#endif
	if (TEST_FLAG(flags, _distant_lighting_brighten_bit))
	{
		brighten_real_rgb_color(&lighting->ambient_color, 0.2f);
		brighten_real_rgb_color(&lighting->distant_lights[0].color, 0.3f);
		brighten_real_rgb_color(&lighting->distant_lights[1].color, 0.2f);
		brighten_real_rgb_color(&lighting->reflection_tint_color.rgb, 0.5f);
		lighting->reflection_tint_color.alpha = 1.0f;
	}

	return;
}

#ifdef HALO_LINUX
static void build_distant_lights(long flags, real_vector3d const *surface_normal, real_rgb_color const *diffuse_color,
	real_vector3d const *radiosity_normal, real radiosity_accuracy, real_rgb_color const *lightmap_color, struct render_lighting *lighting);

/* (port, h2/render-accuracy) whether objects sample the world read from the map
(HALO_H2_OBJECT_WORLD_SAMPLE: 1 on, 0 off; default on the desktop, off on the
Vita and its null build - each sample walks the world's runs: not measured on
the Vita, which this lane leaves as it was) */
static boolean h2_world_sample_on(void)
{
	static int on = -1;

	if (on < 0)
	{
		char const *setting = getenv("HALO_H2_OBJECT_WORLD_SAMPLE");

#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		on = setting && atoi(setting) != 0;
#else
		on = !setting || atoi(setting) != 0;
#endif
	}
	return on;
}

/* (port, h2/render-accuracy) Halo 2's object light sample on a level whose
world is read from its map: lights_distant_lighting_at_point's below */
static boolean h2_world_lightmap_sample(long flags, real_point3d const *position, struct render_lighting *lighting)
{
	float point[3], height, s, t, rgb[3];
	void const *vertex[3], *lightmap_vertex[3];
	short atlas;
	long shader_tag, k;
	real_point2d coordinates[3], at, lightmap_at;
	real_vector3d normals[3], surface_normal, radiosity_normal;
	real lengths[3], accuracy;
	real_rgb_color lightmap_color, diffuse_color;

	point[0] = position->x, point[1] = position->y, point[2] = position->z;
	if (!h2_world_surface_below(point, -lightmap_sample_raycast_down.k, &height, &atlas, vertex, lightmap_vertex, &s, &t, &shader_tag))
	{
		if (h2_lighting_trace_on)
			platform_log("h2 trace: no world surface under %.3f %.3f %.3f", point[0], point[1], point[2]);
		return FALSE;
	}
	for (k = 0; k < 3; k++)
		environment_lightmap_vertex_compressed_get_texcoord(lightmap_vertex[k], &coordinates[k]);
	shade_vector2d(&coordinates[0], &coordinates[1], &coordinates[2], s, t, &at);
	lightmap_at = at;
	if (!h2_world_atlas_texel(atlas, at.x, at.y, rgb))
		return FALSE;
	lightmap_color.red = rgb[0], lightmap_color.green = rgb[1], lightmap_color.blue = rgb[2];
	/* (a per-vertex lit instance's triangle - h2_level.c section_vertex_lit:
	its corners at three texels' centres of a 2 x 2 block, a texel apart -:
	Halo 2's colour there is its vertices' baked colours interpolated at the
	hit (h2_draw_lighting_ray_query's per-vertex stream), not the nearest
	texel's; and a dark one is its own, not its neighbours') */
	if (h2_world_vertex_lit_triangle(atlas, coordinates))
	{
		float corner[3][3];

		for (k = 0; k < 3; k++)
		{
			if (!h2_world_atlas_texel(atlas, coordinates[k].x, coordinates[k].y, corner[k]))
				return FALSE;
		}
		lightmap_color.red = shade_scalar(corner[0][0], corner[1][0], corner[2][0], s, t);
		lightmap_color.green = shade_scalar(corner[0][1], corner[1][1], corner[2][1], s, t);
		lightmap_color.blue = shade_scalar(corner[0][2], corner[1][2], corner[2][2], s, t);
		if (h2_lighting_trace_on)
			platform_log("h2 trace: per-vertex lit triangle: corners %.3f %.3f %.3f / %.3f %.3f %.3f / %.3f %.3f %.3f", corner[0][0],
				corner[0][1], corner[0][2], corner[1][0], corner[1][1], corner[1][2], corner[2][0], corner[2][1], corner[2][2]);
	}
	/* (a black texel - a page's gutter, a face left unlit: the lit texels
	about it, a 5 by 5 neighbourhood, as sample_lightmap does) */
	else if (rgb[0] + rgb[1] + rgb[2] < 0.01f && !getenv("HALO_H2_SAMPLE_ONE_TEXEL"))
	{
		struct bitmap_data *bitmap = h2_world_atlas_bitmap(atlas);
		real_rgb_color sum = { 0 };
		long lit = 0, dx, dy;

		for (dy = -2; bitmap && dy <= 2; dy++)
		{
			for (dx = -2; dx <= 2; dx++)
			{
				float tap[3];

				if (h2_world_atlas_texel(atlas, at.x + (real)dx / bitmap->width, at.y + (real)dy / bitmap->height, tap) &&
					tap[0] + tap[1] + tap[2] >= 0.01f)
				{
					sum.red += tap[0], sum.green += tap[1], sum.blue += tap[2];
					lit++;
				}
			}
		}
		if (lit)
			lightmap_color.red = sum.red / lit, lightmap_color.green = sum.green / lit, lightmap_color.blue = sum.blue / lit;
	}
	h2_lighting_object_lightmap_color(lightmap_color.n);
	/* (the surface's colour there: its shader's base map; Halo 2's default 0.5 without one) */
	diffuse_color.red = diffuse_color.green = diffuse_color.blue = 0.5f;
	if (shader_tag != NONE && shader_tag != -2)
	{
		struct shader *shader = shader_definition_get(shader_tag);

		if (h2_lighting_trace_on && shader->base.type != _shader_type_environment)
			platform_log("h2 trace: hit shader %s type %d", tag_get_name(shader_tag), (int)shader->base.type);
		if (shader->base.type == _shader_type_environment)
		{
			struct shader_environment_definition *environment = shader_environment_definition_get(shader);
			struct bitmap_data *diffuse = environment->base_map.index != NONE ?
				bitmap_group_try_and_get_bitmap(environment->base_map.index, 0) : NULL;

			if (h2_lighting_trace_on)
				platform_log("h2 trace: hit shader %s type %d base map %ld bitmap %p loaded %d", tag_get_name(shader_tag), (int)shader->base.type,
					(long)environment->base_map.index, (void *)diffuse, diffuse ? texture_cache_bitmap_load(diffuse) != NULL : 0);
			if (diffuse && texture_cache_bitmap_load(diffuse))
			{
				for (k = 0; k < 3; k++)
					environment_vertex_compressed_get_texcoord(vertex[k], &coordinates[k]);
				shade_vector2d(&coordinates[0], &coordinates[1], &coordinates[2], s, t, &at);
				pixel32_to_real_rgb_color(bitmap_2d_get_pixel(diffuse, &at, 0.3f), &diffuse_color);
			}
		}
	}
	for (k = 0; k < 3; k++)
		environment_vertex_compressed_get_normal(vertex[k], &normals[k]);
	shade_vector3d(&normals[0], &normals[1], &normals[2], s, t, &surface_normal);
	normalize3d(&surface_normal);
	for (k = 0; k < 3; k++)
	{
		environment_lightmap_vertex_compressed_get_incident_radiosity(lightmap_vertex[k], &normals[k]);
		lengths[k] = normalize3d(&normals[k]);
	}
	shade_vector3d(&normals[0], &normals[1], &normals[2], s, t, &radiosity_normal);
	accuracy = shade_scalar(lengths[0], lengths[1], lengths[2], s, t);
	normalize3d(&radiosity_normal);
	if (h2_lighting_trace_on)
		platform_log("h2 trace: world hit under %.3f %.3f %.3f at height %.3f (atlas %d, st %.3f %.3f, lightmap uv %.4f %.4f, shader %ld): L %.3f %.3f %.3f albedo %.3f %.3f %.3f s %.3f incident %.2f %.2f %.2f normal %.2f %.2f %.2f",
			point[0], point[1], point[2], height, (int)atlas, s, t, lightmap_at.x, lightmap_at.y, shader_tag, lightmap_color.red, lightmap_color.green,
			lightmap_color.blue, diffuse_color.red, diffuse_color.green, diffuse_color.blue, accuracy, radiosity_normal.i,
			radiosity_normal.j, radiosity_normal.k, surface_normal.i, surface_normal.j, surface_normal.k);
	build_distant_lights(flags, &surface_normal, &diffuse_color, &radiosity_normal, accuracy, &lightmap_color, lighting);
	return TRUE;
}
#endif


boolean lights_distant_lighting_at_point(
	long flags,
	real_point3d const *position,
	struct render_lighting *lighting)
{
	boolean result = FALSE;
	real s;
	real t;
	short lightmap_index;
	short material_index;
	real lengths[3];
	long surface_index;
	real_rgb_color lightmap_color;
	real_vector3d normals[3];
	real_vector3d radiosity_normal;
	real_vector3d surface_normal;
	real_rgb_color diffuse_color;
	real_point3d collision_point;
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	real_vector3d const *raycasts;
	short raycast_count;
	short raycast_index;

#ifdef HALO_LINUX
	/* (port) a Halo 2 level's object: its cluster's sky's outdoor ambient
	(h2_level.c writes Halo 2's into this engine's sky, 0x48) the sky light
	h2_lighting_object_terms gives it */
	if (h2_lighting_overbright())
	{
		struct location location;
		float sky_ambient[3] = { 0.0f, 0.0f, 0.0f };

		scenario_location_from_point(&location, position);
		if (location.cluster_index != NONE && VALID_INDEX(location.cluster_index, structure_bsp->clusters.count))
		{
			short sky_index = TAG_BLOCK_GET_ELEMENT(&structure_bsp->clusters, location.cluster_index, struct structure_cluster)->sky_index;
			struct sky *sky = sky_index != NONE ? scenario_get_sky(sky_index) : NULL;

			if (sky)
				memcpy(sky_ambient, (char const *)sky + 0x48, sizeof(sky_ambient));
		}
		h2_lighting_object_sky(sky_ambient);
	}
#endif
	if (structure_bsp->default_lighting.ambient_color.red != 0.0f)
	{
		*lighting = structure_bsp->default_lighting;
		lighting->distant_light_count = 2;
	}
	else
	{
		*lighting = default_object_lighting;
	}
	if (TEST_FLAG(flags, _distant_lighting_raycast_sideways_bit))
	{
		raycasts = lightmap_sample_raycast_sideways;
		raycast_count = NUMBER_OF_LIGHTMAP_SAMPLE_SIDEWAYS_RAYCASTS;
	}
	else
	{
		raycasts = &lightmap_sample_raycast_down;
		raycast_count = 1;
	}
#ifdef HALO_LINUX
	if (h2_lighting_trace_on)
		platform_log("h2 trace: sampling at %.3f %.3f %.3f (%d rays)", position->x, position->y, position->z, (int)raycast_count);
	/* (port, h2/render-accuracy) a Halo 2 level whose world is read from its
	map (h2_world.h): its structure BSP a stub - no surfaces, no lightmaps -,
	the engine's ray below finds nothing and every object took the BSP's
	default light (Cairo's crates, Zanzibar's supply cases lit as in the
	open). Halo 2's ray (the decompilation's d1850 -> d2a50 -> d1d10): the
	first solid surface under the object's centre - structure or instance -,
	the lightmap's colour at the hit (h2_bitmap_lightmap_rgb), the surface's
	material colour there and its incident direction, interpolated: here the
	world's render triangle under the point, its atlas texel, its shader's
	base map, its lightmap vertices' incident directions.
	HALO_H2_OBJECT_WORLD_SAMPLE=0: none, as before */
	if (raycasts == &lightmap_sample_raycast_down && h2_lighting_overbright() && h2_world_active() && h2_world_sample_on() &&
		h2_world_lightmap_sample(flags, position, lighting))
	{
		return TRUE;
	}
#endif
	for (raycast_index = 0; raycast_index < raycast_count; raycast_index++)
	{
		if (structure_test_vector(
			position,
			&raycasts[raycast_index],
			&collision_point,
			&lightmap_index,
			&material_index,
			&surface_index,
			&s,
			&t))
		{
			struct structure_lightmap *lightmap;
			struct structure_material *material;
			struct shader *shader;
#ifdef HALO_LINUX
			boolean over_floor = FALSE;
#endif

#ifdef HALO_LINUX
			/* (port) a Halo 2 level's rendered ground, above a collision floor
			(h2_object_lighting.c) */
			if (raycasts == &lightmap_sample_raycast_down)
			{
				real height;

				if (h2_lighting_surface_below_point(position, 10.0f, collision_point.z + 0.5f, &lightmap_index, &material_index,
					&surface_index, &s, &t, &height))
				{
					collision_point.z = height;
					over_floor = TRUE;
				}
			}
#endif
			structure_bsp = global_structure_bsp_get();
			lightmap = TAG_BLOCK_GET_ELEMENT(
				&structure_bsp->lightmaps,
				lightmap_index,
				struct structure_lightmap);
			material = TAG_BLOCK_GET_ELEMENT(
				&lightmap->materials,
				material_index,
				struct structure_material);
			shader = shader_definition_get(material->shader.index);
#ifdef HALO_LINUX
			if (h2_lighting_trace_on)
				platform_log("h2 trace: ray from %.3f %.3f %.3f hit %.3f %.3f %.3f lightmap %d material %d surface %ld: shader type %d, bsp lightmap group %ld, lightmap bitmap %d",
					position->x, position->y, position->z, collision_point.x, collision_point.y, collision_point.z, (int)lightmap_index,
					(int)material_index, surface_index, (int)shader->base.type, (long)structure_bsp->lightmap_group.index, (int)lightmap->bitmap_index);
#endif
			if (shader->base.type == _shader_type_environment)
			{
				struct shader_environment_definition *shader_environment =
					shader_environment_definition_get(shader);

				if (structure_bsp->lightmap_group.index != NONE
					&& lightmap->bitmap_index != NONE
					&& shader_environment->base_map.index != NONE)
				{
					struct structure_surface const *surface = TAG_BLOCK_GET_ELEMENT(
						&structure_bsp->surfaces,
						surface_index,
						struct structure_surface);
					struct bitmap_data *lightmap_bitmap = bitmap_group_try_and_get_bitmap(
						structure_bsp->lightmap_group.index,
						lightmap->bitmap_index);
					struct bitmap_data *diffuse_bitmap = bitmap_group_try_and_get_bitmap(
						shader_environment->base_map.index,
						(short)(material->permutation_index
							% bitmap_group_get(shader_environment->base_map.index)->bitmaps.count));

					if (lightmap_bitmap != NULL
						&& diffuse_bitmap != NULL
						&& texture_cache_bitmap_load(lightmap_bitmap) != NULL
						&& texture_cache_bitmap_load(diffuse_bitmap) != NULL)
					{
						real radiosity_accuracy;

						sample_diffuse_texture(
							material,
							diffuse_bitmap,
							surface,
							s,
							t,
							&diffuse_color);
						sample_lightmap(
							material,
							lightmap_bitmap,
							surface,
							s,
							t,
							&lightmap_color);
#ifdef HALO_LINUX
						/* (port) a Halo 2 level's texel is half its light
						(h2_lighting.h) */
						h2_lighting_object_lightmap_color(lightmap_color.n);
						h3_lightmap_sample.valid = TRUE;
						h3_lightmap_sample.bitmap = lightmap->bitmap_index;
						/* (a cinematic BSP's street: its full sun, 1.16 on 03a's
						road, whitened the Warthogs; a fit to MCC's frame) */
						if (over_floor)
						{
							real top = MAX(lightmap_color.red, MAX(lightmap_color.green, lightmap_color.blue));

							if (top > 0.35f)
							{
								lightmap_color.red *= 0.35f / top;
								lightmap_color.green *= 0.35f / top;
								lightmap_color.blue *= 0.35f / top;
							}
						}
#endif
						environment_vertex_compressed_get_normal(
							structure_material_get_vertex(material, surface->vertex_indices[0]),
							&normals[0]);
						environment_vertex_compressed_get_normal(
							structure_material_get_vertex(material, surface->vertex_indices[1]),
							&normals[1]);
						environment_vertex_compressed_get_normal(
							structure_material_get_vertex(material, surface->vertex_indices[2]),
							&normals[2]);
						shade_vector3d(
							&normals[0],
							&normals[1],
							&normals[2],
							s,
							t,
							&surface_normal);
						normalize3d(&surface_normal);
						environment_lightmap_vertex_compressed_get_incident_radiosity(
							structure_material_get_lightmap_vertex(material, surface->vertex_indices[0]),
							&normals[0]);
						environment_lightmap_vertex_compressed_get_incident_radiosity(
							structure_material_get_lightmap_vertex(material, surface->vertex_indices[1]),
							&normals[1]);
						environment_lightmap_vertex_compressed_get_incident_radiosity(
							structure_material_get_lightmap_vertex(material, surface->vertex_indices[2]),
							&normals[2]);
						lengths[0] = normalize3d(&normals[0]);
						lengths[1] = normalize3d(&normals[1]);
						lengths[2] = normalize3d(&normals[2]);
						shade_vector3d(
							&normals[0],
							&normals[1],
							&normals[2],
							s,
							t,
							&radiosity_normal);
						radiosity_accuracy = shade_scalar(lengths[0], lengths[1], lengths[2], s, t);
						normalize3d(&radiosity_normal);
#ifdef HALO_LINUX
						if (h2_lighting_trace_on)
							platform_log("h2 trace: sample at %.3f %.3f %.3f hit %.3f %.3f %.3f%s lightmap %d material %d surface %ld st %.3f %.3f: L %.3f %.3f %.3f albedo %.3f %.3f %.3f s %.3f incident %.2f %.2f %.2f normal %.2f %.2f %.2f",
								position->x, position->y, position->z, collision_point.x, collision_point.y, collision_point.z,
								over_floor ? " (render surface)" : "", (int)lightmap_index, (int)material_index, surface_index, s, t,
								lightmap_color.red, lightmap_color.green, lightmap_color.blue, diffuse_color.red, diffuse_color.green,
								diffuse_color.blue, radiosity_accuracy, radiosity_normal.i, radiosity_normal.j, radiosity_normal.k,
								surface_normal.i, surface_normal.j, surface_normal.k);
#endif
						if (debug_object_lights)
						{
							real_argb_color color;

							color.rgb = lightmap_color;
							color.alpha = 1.0f;
							render_debug_point(
								TRUE,
								position,
								0.5f,
								&color);
							render_debug_vector(
								TRUE,
								position,
								&radiosity_normal,
								radiosity_accuracy,
								&color);
						}
						build_distant_lights(
							flags,
							&surface_normal,
							&diffuse_color,
							&radiosity_normal,
							radiosity_accuracy,
							&lightmap_color,
							lighting);
						result = TRUE;
#ifdef HALO_LINUX
						/* (port) a static Halo 2 object over a dark texel - its
						own shadow in the lightmap under it (Halo 2 lights its
						scenery from baked light of its own): not a sample; with
						none the BSP's lighting environment lights it */
						if (h2_lighting_object_reject(lightmap_color.n))
						{
							*lighting = structure_bsp->default_lighting;
							lighting->distant_light_count = 2;
							result = FALSE;
						}
#endif
					}
				}
			}

			break;
		}
	}

	return result;
}

boolean menu_scene_objects_lighting(long object_index, struct render_lighting *lighting);

#ifdef HALO_LINUX
static void lights_prepare_for_object_static_sampled(long object_index, struct render_lighting *lighting);

/* (port, h2/render-accuracy) a placed Halo 2 scenery lit by its baked light
(port/linux/game/h2_lighting.h - the lightmap's scenery object info): its
lights the mean of its vertices' baked colours, twice them as this engine's
model light is Halo 2's 2 L, shared out by its mean incident direction's
length - Halo 2's directionality: the directed part from that direction,
the rest ambient, no secondary light; its reflection and shadow as sampled.
rasterizer_xbox_models.c lights each vertex by its own colour instead,
where it can; these lights are the relief and specular passes' */
void lights_prepare_for_object_static(
	long object_index,
	struct render_lighting *lighting)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition const *definition = object_definition_get(object->definition_index);
	float color[3], incident[3];
	char const *trace = HALO_ENV_ONCE("HALO_H2_OBJECT_TRACE");

	/* (a test's: HALO_H2_OBJECT_TRACE=<name part> logs every step of the
	objects so named - h2_lighting.c's terms too) */
	h2_lighting_trace_on = trace && *trace && strstr(tag_get_name(object->definition_index), trace) != NULL;
	if (h2_lighting_trace_on)
		platform_log("h2 trace: object %08lx %s centre %.3f %.3f %.3f radius %.3f flags %08lx change colours %.2f %.2f %.2f | %.2f %.2f %.2f | %.2f %.2f %.2f | %.2f %.2f %.2f (definition's %d)",
			(unsigned long)object_index, tag_get_name(object->definition_index), object->object.bounding_sphere_center.x,
			object->object.bounding_sphere_center.y, object->object.bounding_sphere_center.z, object->object.bounding_sphere_radius,
			(unsigned long)object->object.flags,
			object->object.outgoing_change_colors[0].red, object->object.outgoing_change_colors[0].green, object->object.outgoing_change_colors[0].blue,
			object->object.outgoing_change_colors[1].red, object->object.outgoing_change_colors[1].green, object->object.outgoing_change_colors[1].blue,
			object->object.outgoing_change_colors[2].red, object->object.outgoing_change_colors[2].green, object->object.outgoing_change_colors[2].blue,
			object->object.outgoing_change_colors[3].red, object->object.outgoing_change_colors[3].green, object->object.outgoing_change_colors[3].blue,
			(int)definition->object.change_colors.count);
	h3_lightmap_sample.valid = FALSE;
	lights_prepare_for_object_static_sampled(object_index, lighting);
#if !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
	/* (port) a Halo 3 level's object: its lights from Halo 3's own probes
	(h3_object_light.c; HALO_H3_OBJECT_LIGHT=0: as sampled) */
	{
		extern boolean h3_level_direct_loaded(void);
		extern boolean h3_object_light(long object_index, struct render_lighting *lighting, boolean sampled,
			short lightmap_bitmap, float u, float v);

		if (h3_level_direct_loaded() &&
			h3_object_light(object_index, lighting, h3_lightmap_sample.valid, h3_lightmap_sample.bitmap,
				h3_lightmap_sample.u, h3_lightmap_sample.v))
		{
			return;
		}
	}
#endif
	if (h2_lighting_trace_on)
	{
		platform_log("h2 trace: lighting ambient %.3f %.3f %.3f | d0 %.3f %.3f %.3f dir %.2f %.2f %.2f | d1 %.3f %.3f %.3f dir %.2f %.2f %.2f | reflection %.3f %.3f %.3f a %.3f | shadow %.3f %.3f %.3f",
			lighting->ambient_color.red, lighting->ambient_color.green, lighting->ambient_color.blue,
			lighting->distant_lights[0].color.red, lighting->distant_lights[0].color.green, lighting->distant_lights[0].color.blue,
			lighting->distant_lights[0].direction.i, lighting->distant_lights[0].direction.j, lighting->distant_lights[0].direction.k,
			lighting->distant_lights[1].color.red, lighting->distant_lights[1].color.green, lighting->distant_lights[1].color.blue,
			lighting->distant_lights[1].direction.i, lighting->distant_lights[1].direction.j, lighting->distant_lights[1].direction.k,
			lighting->reflection_tint_color.red, lighting->reflection_tint_color.green, lighting->reflection_tint_color.blue,
			lighting->reflection_tint_color.alpha, lighting->shadow_color.red, lighting->shadow_color.green, lighting->shadow_color.blue);
		h2_lighting_trace_on = FALSE;
	}
	if (definition->object.model.index != NONE && h2_lighting_overbright() &&
		h2_lighting_baked_object(object_index, global_structure_bsp_index))
	{
		struct model const *model = model_definition_get(definition->object.model.index);
		struct tag_block const *block = (struct tag_block const *)&model->unused2[3];
		static float gain = -1.0f;

		if (gain < 0.0f)
			gain = getenv("HALO_H2_BAKED_GAIN") ? (float)atof(getenv("HALO_H2_BAKED_GAIN")) : 2.0f;
		if (block->count >= 8 && block->address &&
			h2_lighting_baked_summary(object_index, global_structure_bsp_index, (void const *)block->address, block->count, color, incident))
		{
			real a = square_root(incident[0] * incident[0] + incident[1] * incident[1] + incident[2] * incident[2]);
			int c;

			a = PIN(a, 0.0f, 1.0f);
			lighting->distant_light_count = 2;
			for (c = 0; c < 3; c++)
			{
				lighting->ambient_color.n[c] = PIN(gain * color[c] * (1.0f - a), 0.0f, 1.0f);
				lighting->distant_lights[0].color.n[c] = PIN(gain * color[c] * a, 0.0f, 1.0f);
				lighting->distant_lights[1].color.n[c] = 0.0f;
			}
			if (a > 0.001f)
			{
				lighting->distant_lights[0].direction.i = -incident[0] / a;
				lighting->distant_lights[0].direction.j = -incident[1] / a;
				lighting->distant_lights[0].direction.k = -incident[2] / a;
			}
		}
	}
}

static void lights_prepare_for_object_static_sampled(
	long object_index,
	struct render_lighting *lighting)
#else
void lights_prepare_for_object_static(
	long object_index,
	struct render_lighting *lighting)
#endif
{
	struct object_datum *object = object_get(object_index);
	long flags = 0;
	struct render_lighting sample;
	short sample_count;
	short corner_index;
	boolean sampled;

	match_assert(
		"c:\\halo\\SOURCE\\objects\\object_lights.c",
		970,
		lighting);
	/* (port) the Halo 3 menus' characters light themselves: ui.map's space
	has no lightmap under them (menu_scene_objects.c) */
	if (menu_scene_objects_lighting(object_index, lighting))
		return;
#ifdef HALO_LINUX
	/* (port) a Halo 2 cinematic's lit object: its lights the script's
	(h2_scripts.c: cinematic_lighting_set_*), HALO_H2_CINEMATIC_LIGHT_GAIN
	times them */
	{
		extern boolean h2_scripts_cinematic_lighting(long object_index, float ambient[3], float primary_direction[3],
			float primary[3], float secondary_direction[3], float secondary[3]);
		float ambient[3], directions[2][3], colours[2][3];

		struct object_definition const *lit_definition = object_definition_get(object->definition_index);

		/* (a PRT model - the Scarab - is lit by its BSP's lighting environment
		whatever the cutscene's lights: 03a's Scarab stood black against them,
		grey in MCC, f0130) */
		if (!(lit_definition->object.model.index != NONE &&
				(model_definition_get(lit_definition->object.model.index)->flags & 0x80000000UL) && h2_lighting_overbright()) &&
			h2_scripts_cinematic_lighting(object_index, ambient, directions[0], colours[0], directions[1], colours[1]))
		{
			static float gain = -1.0f;
			int k, c;

			if (gain < 0.0f)
				gain = getenv("HALO_H2_CINEMATIC_LIGHT_GAIN") ? (float)atof(getenv("HALO_H2_CINEMATIC_LIGHT_GAIN")) : 2.0f;
			csmemset(lighting, 0, sizeof(struct render_lighting));
			lighting->distant_light_count = 2;
			for (c = 0; c < 3; c++)
				lighting->ambient_color.n[c] = PIN(ambient[c] * gain, 0.0f, 1.0f);
			for (k = 0; k < 2; k++)
			{
				for (c = 0; c < 3; c++)
				{
					lighting->distant_lights[k].color.n[c] = PIN(colours[k][c] * gain, 0.0f, 1.0f);
					lighting->distant_lights[k].direction.n[c] = directions[k][c];
				}
			}
			lighting->shadow_vector = lighting->distant_lights[0].direction;
			lighting->shadow_color.red = lighting->shadow_color.green = 1.0f;
			/* (the mark of a cinematic's lights: h2_material_model_pass_program;
			green, a hull's rather than a body's or what it holds) */
			lighting->shadow_color.blue = 1.0009765625f;
			if (!((_object_mask_biped | _object_mask_weapon) & FLAG(object_get(object_index)->object.type)))
				lighting->shadow_color.green = 1.0009765625f;
			lighting->reflection_tint_color.alpha = 1.0f;
			lighting->reflection_tint_color.red = lighting->reflection_tint_color.green = lighting->reflection_tint_color.blue = 1.0f;
			return;
		}
	}
#endif
#ifdef HALO_LINUX
	/* (port) a Halo 2 PRT object (its model flagged by h2_level.c - the
	Scarab, the flywheels, the windmill): lit by its BSP's lighting
	environment, Halo 2's spherical harmonics as the BSP's default lighting
	(h2_lighting_prt_environment), times HALO_H2_PRT_LIGHT_GAIN */
	{
		struct object_definition const *definition = object_definition_get(object->definition_index);
		struct structure_bsp *bsp = global_structure_bsp_get();

		if (definition->object.model.index != NONE && bsp && h2_lighting_overbright() &&
			(model_definition_get(definition->object.model.index)->flags & 0x80000000UL))
		{
			static float gain = -1.0f;
			int k, c;

			if (gain < 0.0f)
				gain = getenv("HALO_H2_PRT_LIGHT_GAIN") ? (float)atof(getenv("HALO_H2_PRT_LIGHT_GAIN")) : 1.0f;
			*lighting = bsp->default_lighting;
			lighting->distant_light_count = 2;
			/* (Halo 2's: the lighting environment at the object - the nearest
			of its BSP's samples and the one across from it, blended
			(h2_lighting_prt_object); the BSP's average only with none) */
			{
				float environment[16];

				if (h2_lighting_prt_object(global_structure_bsp_index, object->object.position.n, environment))
				{
					for (c = 0; c < 3; c++)
					{
						lighting->ambient_color.n[c] = environment[c];
						lighting->distant_lights[0].color.n[c] = environment[4 + c];
						lighting->distant_lights[0].direction.n[c] = environment[7 + c];
						lighting->distant_lights[1].color.n[c] = environment[10 + c];
						lighting->distant_lights[1].direction.n[c] = environment[13 + c];
					}
				}
			}
			for (c = 0; c < 3; c++)
			{
				lighting->ambient_color.n[c] = PIN(lighting->ambient_color.n[c] * gain, 0.0f, 1.0f);
				for (k = 0; k < 2; k++)
					lighting->distant_lights[k].color.n[c] = PIN(lighting->distant_lights[k].color.n[c] * gain, 0.0f, 1.0f);
			}
			lighting->shadow_vector = lighting->distant_lights[0].direction;
			lighting->shadow_color.red = lighting->shadow_color.green = lighting->shadow_color.blue = 1.0f;
			lighting->reflection_tint_color.alpha = 1.0f;
			lighting->reflection_tint_color.red = lighting->reflection_tint_color.green = lighting->reflection_tint_color.blue = 1.0f;
			return;
		}
	}
#endif
	if (TEST_FLAG(object->object.flags, _object_static_lighting_raycast_sideways_bit))
	{
		SET_FLAG(flags, _distant_lighting_raycast_sideways_bit, TRUE);
	}
	if (TEST_FLAG(object_definition_get(object->definition_index)->object.flags,
		_object_artificially_bright_bit))
	{
		SET_FLAG(flags, _distant_lighting_brighten_bit, TRUE);
	}
#ifdef HALO_LINUX
	h2_lighting_object_type(object->object.type);
#endif
	sampled = lights_distant_lighting_at_point(
		flags,
		&object->object.bounding_sphere_center,
		lighting);
	if (TEST_FLAG(object->object.flags, _object_static_lighting_recompute_bit))
	{
		return;
	}
	if (sampled)
	{
		sample_count = 1;
	}
	else
	{
		sample_count = 0;
		csmemset(lighting, 0, sizeof(struct render_lighting));
		lighting->distant_light_count = 2;
	}
#ifdef HALO_LINUX
	/* (port, h2/render-accuracy) a Halo 2 level's object: lit from ONE sample,
	its centre's - Halo 2's record (decompilation object_update_recovery.c
	h2_object_lighting_descriptor, retail d1850) takes the one ray from the
	object's centre (object+0x30, the point h2_object_lighting_refresh
	measures its movement from); it averages no corners. This engine's four
	corner samples at 0.7 of the bounding radius drew a big object standing
	in sun next to shade with the shade's light mixed in (Ascension's
	antennas, radius 5.6: centre L 1.36, a corner 0.39; until session 16 of
	h2/render-accuracy). The corners stay as the fallback when the centre
	finds nothing. HALO_H2_OBJECT_CORNER_SAMPLES=1: the corners as before;
	the Vita and its null build keep them (not measured there) */
	if (sampled && h2_lighting_overbright())
	{
		static int corners = -1;

		if (corners < 0)
		{
			char const *setting = getenv("HALO_H2_OBJECT_CORNER_SAMPLES");

#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
			corners = !setting || atoi(setting) != 0;
#else
			corners = setting && atoi(setting) != 0;
#endif
		}
		if (!corners)
			return;
	}
#endif
	for (corner_index = 0; corner_index < 4; corner_index++)
	{
		real_point3d point;

		point.x = (TEST_FLAG(corner_index, 0) ? 0.70710678f : -0.70710678f)
			* object->object.bounding_sphere_radius
			+ object->object.bounding_sphere_center.x;
		point.y = (TEST_FLAG(corner_index, 1) ? 0.70710678f : -0.70710678f)
			* object->object.bounding_sphere_radius
			+ object->object.bounding_sphere_center.y;
		point.z = object->object.bounding_sphere_center.z;
		if (lights_distant_lighting_at_point(
			flags,
			&point,
			&sample))
		{
			sample_count++;
			lighting->ambient_color.red += sample.ambient_color.red;
			lighting->ambient_color.green += sample.ambient_color.green;
			lighting->ambient_color.blue += sample.ambient_color.blue;
			lighting->reflection_tint_color.alpha += sample.reflection_tint_color.alpha;
			lighting->reflection_tint_color.red += sample.reflection_tint_color.red;
			lighting->reflection_tint_color.green += sample.reflection_tint_color.green;
			lighting->reflection_tint_color.blue += sample.reflection_tint_color.blue;
			lighting->distant_lights[0].color.red += sample.distant_lights[0].color.red;
			lighting->distant_lights[0].color.green += sample.distant_lights[0].color.green;
			lighting->distant_lights[0].color.blue += sample.distant_lights[0].color.blue;
			lighting->distant_lights[0].direction.i += sample.distant_lights[0].direction.i;
			lighting->distant_lights[0].direction.j += sample.distant_lights[0].direction.j;
			lighting->distant_lights[0].direction.k += sample.distant_lights[0].direction.k;
			lighting->distant_lights[1].color.red += sample.distant_lights[1].color.red;
			lighting->distant_lights[1].color.green += sample.distant_lights[1].color.green;
			lighting->distant_lights[1].color.blue += sample.distant_lights[1].color.blue;
			lighting->distant_lights[1].direction.i += sample.distant_lights[1].direction.i;
			lighting->distant_lights[1].direction.j += sample.distant_lights[1].direction.j;
			lighting->distant_lights[1].direction.k += sample.distant_lights[1].direction.k;
			lighting->shadow_color.red += sample.shadow_color.red;
			lighting->shadow_color.green += sample.shadow_color.green;
			lighting->shadow_color.blue += sample.shadow_color.blue;
			lighting->shadow_vector.i += sample.shadow_vector.i;
			lighting->shadow_vector.j += sample.shadow_vector.j;
			lighting->shadow_vector.k += sample.shadow_vector.k;
		}
	}
	if (sample_count > 1)
	{
		real scale = 1.0f / sample_count;

		lighting->ambient_color.red *= scale;
		lighting->ambient_color.green *= scale;
		lighting->ambient_color.blue *= scale;
		lighting->reflection_tint_color.alpha *= scale;
		lighting->reflection_tint_color.red *= scale;
		lighting->reflection_tint_color.green *= scale;
		lighting->reflection_tint_color.blue *= scale;
		lighting->distant_lights[0].color.red *= scale;
		lighting->distant_lights[0].color.green *= scale;
		lighting->distant_lights[0].color.blue *= scale;
		scale_vector3d(&lighting->distant_lights[0].direction, scale, &lighting->distant_lights[0].direction);
		normalize3d(&lighting->distant_lights[0].direction);
		lighting->distant_lights[1].color.red *= scale;
		lighting->distant_lights[1].color.green *= scale;
		lighting->distant_lights[1].color.blue *= scale;
		scale_vector3d(&lighting->distant_lights[1].direction, scale, &lighting->distant_lights[1].direction);
		normalize3d(&lighting->distant_lights[1].direction);
		lighting->shadow_color.red *= scale;
		lighting->shadow_color.green *= scale;
		lighting->shadow_color.blue *= scale;
		scale_vector3d(&lighting->shadow_vector, scale, &lighting->shadow_vector);
		normalize3d(&lighting->shadow_vector);
	}
	else if (sample_count == 0)
	{
		*lighting = sample;
	}

	return;
}
