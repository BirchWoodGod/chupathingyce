/*
RENDER_OBJECTS.C

symbols in this file:
0017A740 00a0:
	_object_get_render_bounding_sphere (0000)
0017A7E0 0040:
	_render_objects_initialize (0000)
0017A820 0010:
	_render_objects_initialize_for_new_map (0000)
0017A830 0020:
	_render_objects_dispose_from_old_map (0000)
0017A850 0010:
	_render_objects_dispose (0000)
0017A860 0070:
	_code_0017a860 (0000)
0017A8D0 00b0:
	_code_0017a8d0 (0000)
0017A980 0060:
	_code_0017a980 (0000)
0017A9E0 0480:
	_code_0017a9e0 (0000)
0017AE60 00a0:
	_code_0017ae60 (0000)
0017AF00 00d0:
	_code_0017af00 (0000)
0017AFD0 00b0:
	_code_0017afd0 (0000)
0017B080 0100:
	_code_0017b080 (0000)
0017B180 0060:
	_code_0017b180 (0000)
0017B1E0 02d0:
	_code_0017b1e0 (0000)
0017B4B0 0320:
	_code_0017b4b0 (0000)
0017B7D0 0130:
	_code_0017b7d0 (0000)
0017B900 0050:
	_object_get_cached_render_lighting (0000)
0017B950 0270:
	_code_0017b950 (0000)
0017BBC0 0030:
	_code_0017bbc0 (0000)
0017BBF0 00c0:
	_render_objects (0000)
0017BCB0 0070:
	_render_object_shadows (0000)
0029FEB0 0016:
	??_C@_0BG@FKOKPMPP@render_object_shadows?$AA@ (0000)
0029FEC8 000f:
	??_C@_0P@LMDLJPAO@render_objects?$AA@ (0000)
0029FED8 001c:
	??_C@_0BM@HFAFBIOC@cached_object_render_states?$AA@ (0000)
0029FEF4 0027:
	??_C@_0CH@NBGGJMPB@c?3?2halo?2SOURCE?2render?2render_obj@ (0000)
0029FF1C 001c:
	??_C@_0BM@GFBNGBOK@cached?5object?5render?5states?$AA@ (0000)
0029FF38 0023:
	??_C@_0CD@FKDHABCL@MAXIMUM_RENDERED_OBJECTS?5exceede@ (0000)
0029FF5C 000c:
	??_C@_0M@EIIDIBKF@inactive?5?$CFs?$AA@ (0000)
0029FF68 0022:
	??_C@_0CC@IDEANNOJ@?$CD?$CD?$CD?5ERROR?5invalid?5modifier?5shade@ (0000)
0029FF8C 000f:
	??_C@_0P@POPICHFJ@data?9?$DOlighting?$AA@ (0000)
0029FF9C 0014:
	??_C@_0BE@MCONOJLA@parent_model_effect?$AA@ (0000)
0029FFB0 0091:
	??_C@_0JB@OHAJFPFN@state?9?$DOlighting?4point_light_indi@ (0000)
002A0044 002f:
	??_C@_0CP@MCHIMIAE@state?9?$DOdesired_lighting?4distant_@ (0000)
002A0074 0004:
	__real@4111745c (0000)
002A0078 0004:
	__real@3e428f5c (0000)
0030D588 0bf8:
	_render_shadows (0000)
004C0078 047e:
	_bss_004c0078 (0000)
	_debug_inactive_objects (047c)
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries/errors.h"
#include "cseries/profile.h"
#include "memory/data.h"
#include "math/real_math.h"
#include "bitmaps/bitmaps.h"
#include "render/render.h"
#include "render/render_objects.h"
#include "render/render_cameras_internal.h"
#include "render/render_debug.h"
#include "objects/objects.h"
#include "objects/object_definitions.h"
#ifdef HALO_LINUX
void player_looks_draw(long object_index, long *model_index, real_matrix4x3 const **node_matrices, char const **region_permutations,
	real_rgb_color const **change_colors);
#endif
#include "objects/object_lights.h"
#include "objects/object_lights_rendering.h"
#include "objects/widgets/widgets.h"
#include "units/units.h"
#include "models/models.h"
#include "models/model_definitions.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"
#include "game/players.h"
#include "interface/first_person_weapons.h"
#include "camera/director.h"
#include "cutscene/cinematics.h"
#include "tag_files/tag_files.h"
#include "saved games/game_state.h"
#ifdef HALO_LINUX
#include "render_epoch.h"
#include "h2_shadows.h"
#include "rasterizer/rasterizer_models.h"
#include "rasterizer/rasterizer_active_camouflage.h"
#endif

/* ---------- constants */

enum
{
#ifdef HALO_LINUX
	/* the native builds' larger render state cache (halo_port_capacity.h) */
	MAXIMUM_CACHED_OBJECT_RENDER_STATES = HALO_PORT_MAXIMUM_CACHED_OBJECT_RENDER_STATES,
#else
	MAXIMUM_CACHED_OBJECT_RENDER_STATES = 256,
#endif
	NUMBER_OF_SHADOW_VOLUME_PLANES = 6,
	MAXIMUM_OBJECT_RENDER_STATE_AGE = 1000,
	OBJECT_RENDER_STATE_LARGE_INTERVAL = 3,
	OBJECT_RENDER_STATE_SMALL_INTERVAL = 10,
};

enum
{
	_render_model_effect_type_none = 0,
	_render_model_effect_type_active_camouflage,
	_render_model_effect_type_modifier,
};

enum
{
	_render_model_shadow_bit = 1,
	_render_model_no_planar_fog_bit,
};

enum
{
	_render_planar_fog_mode_normal = 1,
};

#define OBJECT_RENDER_STATE_LARGE_PIXELS 400.f
#define OBJECT_RENDER_STATE_SMALL_PIXELS 100.f

#define OBJECT_SHADOW_MINIMUM_PIXELS 30.f
#ifdef HALO_LINUX
/* (HALO_VITA_SHADOWS=1, Near only: render_object_shadows) */
#define OBJECT_SHADOW_NEAR_MINIMUM_PIXELS 60.f
#endif
#define OBJECT_SHADOW_MINIMUM_DARKNESS 0.19f

#define OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA 0.03f
#define OBJECT_LIGHTING_MAXIMUM_SHADOW_VECTOR_DELTA 0.012f

/* ---------- macros */

#define object_render_state_get(index) \
	((struct object_render_state *)datum_get(cached_object_render_states, (index)))

/* ---------- structures */

struct render_model_effect
{
	short type;
	word pad;
	real intensity;
	real parameter;
	long source_object_index;
	real_point3d source_object_centroid;
	struct shader const *modifier_shader;
	struct render_animation modifier_animation;
};

struct object_render_data
{
	long object_index;
	struct render_lighting *lighting;
	boolean shadow;
	boolean no_planar_fog;
	word pad;
	real_matrix4x3 shadow_matrix;
	real shadow_bounding_radius;
	long unused44;
};

struct object_render_state
{
	struct datum_header header;
	long object_index;
	long refresh_frame_index;
	long render_scene_index;
	long render_frame_index;
	struct render_lighting lighting;
	struct render_lighting desired_lighting;
	real level_of_detail_pixels;
};

#ifdef HALO_LINUX
/* (port) per render state (by its slot): the scene its dynamic lights were
last searched in (HALO_LIGHTING_REFRESH_DIVISOR) and the lights found, as
light datum indices; render-side, never saved. The lights are put into each
scene's rasterizer light indices every scene (object_render_state_refresh):
those are numbered afresh every scene, in the order the lights are
submitted, and an index kept from an earlier scene named whichever light
was submitted there now, or none - the flashlight lit an object one frame
and another light (or none) the next. */
#define DYNAMIC_SCENE_SLOTS 4096
static struct
{
	long scene_index;
	short light_count;
	long light_indices[MAXIMUM_RENDERED_POINT_LIGHTS];
} dynamic_lights[DYNAMIC_SCENE_SLOTS];
#endif

struct render_object_globals
{
	short rendered_object_count;
	word pad;
	long rendered_object_indices[MAXIMUM_RENDERED_OBJECTS];
};

struct rasterizer_debug_options
{
	byte unused00[0xE];
	boolean draw_first_person_weapon_first;
};

typedef char render_model_effect_size_assert[
	sizeof(struct render_model_effect) == 0x28 ? 1 : -1];
typedef char object_render_data_size_assert[
	sizeof(struct object_render_data) == 0x48 ? 1 : -1];
typedef char object_render_state_size_assert[
	sizeof(struct object_render_state) == 0x100 ? 1 : -1];
#ifdef HALO_LINUX
/* the native builds render up to MAXIMUM_RENDERED_OBJECTS (objects.h) */
typedef char render_object_globals_size_assert[
	sizeof(struct render_object_globals) == 4 + MAXIMUM_RENDERED_OBJECTS * sizeof(long) ? 1 : -1];
#else
typedef char render_object_globals_size_assert[
	sizeof(struct render_object_globals) == 0x404 ? 1 : -1];
#endif

/* ---------- prototypes */
#ifdef HALO_LINUX
real const *h2_vehicle_render_values(long object_index, real const *values);
#endif

static boolean object_is_first_person_camera(
	long object_index);
static void find_rendered_objects(
	void);
#ifdef HALO_LINUX
static void flicker_check_found(void);
#endif
static real object_get_level_of_detail_pixels(
	long object_index);
static void render_object_list(
	struct object_render_data *data,
	struct render_model_effect const *parent_model_effect,
	long object_index);
static void interpolate_real_rgb_color(
	union real_rgb_color *color,
	union real_rgb_color const *desired_color,
	real maximum_delta);
static void interpolate_real_argb_color(
	union real_argb_color *color,
	union real_argb_color const *desired_color,
	real maximum_delta);
static void interpolate_normal(
	real_vector3d *normal,
	real_vector3d const *desired_normal,
	real maximum_delta);
static boolean render_object_shadow_begin(
	struct object_render_data *data,
	real level_of_detail);
static void shadow_volume_plane_pair(
	real_vector3d const *normal,
	real_point3d const *point,
	real_plane3d *plane,
	real_plane3d *opposite_plane);
static void render_object_shadow_end(
	struct object_render_data *data);
static void object_render_state_refresh(
	long render_state_index,
	long object_index,
	real level_of_detail_pixels,
	boolean rebuild);
static long object_get_cached_render_state(
	long object_index,
	real level_of_detail_pixels);
static void render_object(
	struct object_render_data *data);
static void process_rendered_objects(
	struct object_render_data *data);

boolean scripted_camera_object_is_first_person_camera(
	long object_index);
short structure_visibility_find_objects(
	long *object_indices,
	short maximum_object_count,
	long (*get_first_object_function)(long *reference_index, short cluster_index),
	long (*get_next_object_function)(long *reference_index),
	void (*get_bounding_sphere_function)(long object_index, real_point3d *center, real *radius),
	boolean (*unmarked_function)(long object_index),
	boolean (*mark_function)(long object_index));
void rasterizer_models_begin(
	boolean sky);
void rasterizer_models_end(
	void);
void rasterizer_environment_shadows_begin(
	void);
void rasterizer_environment_shadows_end(
	void);
boolean rasterizer_environment_shadow_begin(
	long object_index,
	real_matrix4x3 const *shadow_matrix,
	union real_rgb_color const *shadow_color,
	real object_bounding_radius,
	real *shadow_bounding_radius);
void rasterizer_environment_shadow_end(
	void);
boolean editor_preprocess_rendered_object(
	long object_index,
	struct render_lighting const *lighting);

extern struct rasterizer_debug_options rasterizer_debug_options;
extern boolean debug_objects;
extern short debug_rasterizer_light_count;

/* ---------- globals */

boolean render_shadows = TRUE;

static struct profile_section render_objects_section =
	{ "render_objects", NONE, TRUE };
static struct profile_section render_object_shadows_section =
	{ "render_object_shadows", NONE, TRUE };

struct data_array *cached_object_render_states;

static struct render_object_globals render_object_globals = { 0 };

boolean debug_inactive_objects = FALSE;

static boolean reported_rendered_object_overflow = FALSE;

/* ---------- public code */

void render_objects_initialize(
	void)
{
	cached_object_render_states = game_state_data_new(
		"cached object render states",
		MAXIMUM_CACHED_OBJECT_RENDER_STATES,
		sizeof(struct object_render_state));
	match_assert("c:\\halo\\SOURCE\\render\\render_objects.c", 125, cached_object_render_states);
#ifdef HALO_LINUX
	/* (the render's alone: the tick only clears an object's index into it) */
	halo_epoch_reader_owned(cached_object_render_states);
#endif

	return;
}

void render_objects_initialize_for_new_map(
	void)
{
	data_make_valid(cached_object_render_states);

	return;
}

void render_objects_dispose_from_old_map(
	void)
{
	if (cached_object_render_states && cached_object_render_states->valid)
	{
		data_make_invalid(cached_object_render_states);
	}

	return;
}

void render_objects_dispose(
	void)
{
	cached_object_render_states = NULL;

	return;
}

struct render_lighting *object_get_cached_render_lighting(
	long object_index,
	real level_of_detail_pixels)
{
	static struct render_lighting lighting_storage;
	long render_state_index = object_get_cached_render_state(
		object_index,
		level_of_detail_pixels);

	if (render_state_index != NONE)
	{
		return &object_render_state_get(render_state_index)->lighting;
	}

	lights_prepare_for_object_static(object_index, &lighting_storage);
	lights_prepare_for_object_dynamic(object_index, &lighting_storage);

	return &lighting_storage;
}

#ifdef HALO_LINUX
/* HALO_RENDER_PROFILE=1: inside render_objects (render.c times the phases),
in the frames fine_profile.h picks (HALO_PROFILE_SAMPLE) */
#include <stdlib.h>
#include "fine_profile.h"
#include "player_cosmetics.h"
void platform_log(const char *format, ...);
void halo_render_model_profile_report(unsigned long frames);
enum
{
	_objects_profile_find,
	_objects_profile_first_person,
	_objects_profile_objects,
	_objects_profile_refresh,
	_objects_profile_models,
	_objects_profile_shadow_models,
	_objects_profile_lighting,
	_objects_profile_widgets,
	_objects_profile_shadow_pass,
	/* (perf/ce-fights-30) the shadow pass's parts: each shadow's begin (its
	target and states), the structure's surfaces found and drawn under it,
	and the end (the shadow map's blur, rasterizer_environment_shadow_end) */
	_objects_profile_shadow_begin,
	_objects_profile_shadow_structure,
	_objects_profile_shadow_end,
	NUMBER_OF_OBJECTS_PROFILE_SLOTS
};
static unsigned long long objects_profile_us[NUMBER_OF_OBJECTS_PROFILE_SLOTS];
static unsigned long objects_profile_frames, objects_profile_objects, objects_profile_models, objects_profile_shadow_models;
static int objects_profile_enabled = -1;
#define OBJECTS_PROFILE_ON() (objects_profile_enabled > 0 && halo_fine_render_on)
#define OBJECTS_PROFILE_ADD(slot, before) do { if (OBJECTS_PROFILE_ON()) objects_profile_us[slot] += halo_fine_render_now() - (before); } while (0)
static unsigned long long objects_profile_now(void) { return OBJECTS_PROFILE_ON() ? halo_fine_render_now() : 0; }
static unsigned long long objects_refresh_before;
#define OBJECTS_REFRESH_BEGIN() (objects_refresh_before = objects_profile_now())
#define OBJECTS_REFRESH_END() OBJECTS_PROFILE_ADD(_objects_profile_refresh, objects_refresh_before)
#else
#define OBJECTS_REFRESH_BEGIN() ((void)0)
#define OBJECTS_REFRESH_END() ((void)0)
#endif

#ifdef HALO_LINUX
/* (perf/ce-fights-30) the frames objects were last found to be drawn in
(find_rendered_objects; the render's thread writes, the tick reads) */
static volatile unsigned long render_objects_drawn_counter = 1;
static volatile unsigned long render_objects_drawn_frame[MAXIMUM_OBJECTS_PER_MAP];

/* (bipeds.c) whether the object, or what it is attached to, was drawn in
the last frames frames */
boolean render_objects_drawn_recently(long object_index, long frames)
{
	short depth;

	for (depth = 0; depth < 8 && object_index != NONE; depth++)
	{
		long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);
		struct object_datum *object;
		unsigned long drawn;

		if (absolute_index < 0 || absolute_index >= MAXIMUM_OBJECTS_PER_MAP)
			return TRUE;
		drawn = render_objects_drawn_frame[absolute_index];
		if (drawn && render_objects_drawn_counter - drawn <= (unsigned long)frames)
			return TRUE;
		object = object_try_and_get(object_index);
		if (!object)
			return TRUE;
		object_index = object->object.parent_object_index;
	}
	return FALSE;
}
#endif

void render_objects(
	void)
{
	struct object_render_data data;
	boolean first_person_pass = FALSE;
#ifdef HALO_LINUX
	unsigned long long before;

	if (objects_profile_enabled < 0) { const char *e = getenv("HALO_RENDER_PROFILE"); objects_profile_enabled = e && atoi(e) != 0; }
#endif

	profile_enter(render_objects_section);

	rasterizer_models_begin(FALSE);
#ifdef HALO_LINUX
	before = objects_profile_now();
	find_rendered_objects();
	flicker_check_found();
	OBJECTS_PROFILE_ADD(_objects_profile_find, before);
	if (OBJECTS_PROFILE_ON())
		objects_profile_objects += render_object_globals.rendered_object_count;
#else
	find_rendered_objects();
#endif

	data.shadow = FALSE;

	do
	{
		if (first_person_pass != rasterizer_debug_options.draw_first_person_weapon_first)
		{
#ifdef HALO_LINUX
			before = objects_profile_now();
			/* (a Halo 2 scope's screen drawn last window: the weapon's
			opaque parts drawn after the world - rasterizer_scope_camera_*) */
			rasterizer_models_first_person_hold(rasterizer_scope_camera_hold_first_person());
			first_person_weapon_draw();
			rasterizer_models_first_person_hold(FALSE);
			OBJECTS_PROFILE_ADD(_objects_profile_first_person, before);
#else
			first_person_weapon_draw();
#endif
		}
		else
		{
#ifdef HALO_LINUX
			before = objects_profile_now();
			process_rendered_objects(&data);
			OBJECTS_PROFILE_ADD(_objects_profile_objects, before);
#else
			process_rendered_objects(&data);
#endif
		}

		first_person_pass = !first_person_pass;
	}
	while (first_person_pass);

	rasterizer_models_end();
#ifdef HALO_LINUX
	if (objects_profile_enabled > 0 && ++objects_profile_frames % 300 == 0)
	{
		/* (per timed frame; "walk" is the objects pass less its models,
		lighting and widgets: the object list, LOD and effects) */
		static struct halo_fine_mark mark;
		unsigned long timed = halo_fine_render_since(&mark);
		double per = timed ? 1.0 / (timed * 1000.0) : 0.0;
		long long walk = (long long)objects_profile_us[_objects_profile_objects] - (long long)objects_profile_us[_objects_profile_models] -
			(long long)objects_profile_us[_objects_profile_lighting] - (long long)objects_profile_us[_objects_profile_widgets];

		platform_log("objects-profile (ms/frame): find %.2f first_person %.2f objects %.2f (models %.2f, lighting %.2f, widgets %.2f, walk %.2f; light refresh in both passes %.2f) | shadow pass %.2f (models %.2f, begins %.2f, structure %.2f, ends %.2f) | %.1f objects, %.1f models, %.1f shadow models a frame | %s",
			objects_profile_us[_objects_profile_find] * per, objects_profile_us[_objects_profile_first_person] * per,
			objects_profile_us[_objects_profile_objects] * per, objects_profile_us[_objects_profile_models] * per,
			objects_profile_us[_objects_profile_lighting] * per, objects_profile_us[_objects_profile_widgets] * per, walk * per,
			objects_profile_us[_objects_profile_refresh] * per,
			objects_profile_us[_objects_profile_shadow_pass] * per, objects_profile_us[_objects_profile_shadow_models] * per,
			objects_profile_us[_objects_profile_shadow_begin] * per, objects_profile_us[_objects_profile_shadow_structure] * per,
			objects_profile_us[_objects_profile_shadow_end] * per,
			timed ? (double)objects_profile_objects / timed : 0.0, timed ? (double)objects_profile_models / timed : 0.0,
			timed ? (double)objects_profile_shadow_models / timed : 0.0, mark.note);
		memset(objects_profile_us, 0, sizeof(objects_profile_us));
		halo_render_model_profile_report(timed);
		objects_profile_objects = objects_profile_models = objects_profile_shadow_models = 0;
	}
#endif

	profile_exit(render_objects_section);

	return;
}

#ifdef HALO_LINUX
/* (port, after Bruno Santana's Vita build) HALO_VITA_SHADOWS, the objects'
shadows: 2 (the default) as the Xbox; 1 (Near only) only for objects over
60 pixels across (the Xbox's 30; the shadow fades in over the 15 pixels
above it as before); 0 none (the pass is skipped). At every level an object
too small for a shadow is passed over before its lighting is prepared
(render_object), so the objects Hide distant objects dropped are not lit
for the shadow pass either */
static int render_object_shadow_quality(
	void)
{
	static int quality = -1;
	static unsigned long settings_seen;
	extern volatile unsigned long halo_settings_generation;

	if (quality < 0 || settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_VITA_SHADOWS");

		settings_seen = halo_settings_generation;
		quality = setting && *setting ? atoi(setting) : 2;
		if (quality < 0 || quality > 2)
			quality = 2;
	}
	return quality;
}
#endif

void render_object_shadows(
	void)
{
	profile_enter(render_object_shadows_section);

#ifdef HALO_LINUX
	/* (and on a Halo 2 level, its own setting: h2_shadows.h) */
	if (render_shadows && render_object_shadow_quality() > 0 &&
		(!h2_shadows_level() || h2_shadows_tier() != _h2_shadows_off))
#else
	if (render_shadows)
#endif
	{
		struct object_render_data data;

		rasterizer_environment_shadows_begin();

		data.shadow = TRUE;
#ifdef HALO_LINUX
		{
			unsigned long long shadow_before = objects_profile_now();

			process_rendered_objects(&data);
			OBJECTS_PROFILE_ADD(_objects_profile_shadow_pass, shadow_before);
		}
#else
		process_rendered_objects(&data);
#endif

		rasterizer_environment_shadows_end();
	}

	profile_exit(render_object_shadows_section);

	return;
}

/* ---------- private code */

static boolean object_is_first_person_camera(
	long object_index)
{
	long unit_index = (local_player_get_player_index(render.local_player_index) == NONE)
		? NONE
		: player_get(local_player_get_player_index(render.local_player_index))->unit_index;

	return (unit_index == object_index &&
		director_get_perspective(render.local_player_index) ==
			_director_perspective_first_person) ||
		scripted_camera_object_is_first_person_camera(object_index);
}

#ifdef HALO_LINUX
/* (port) with the tick on its thread, the clusters' object lists as the
finished tick left them rather than the running tick's, which has every
moving object out of its clusters for a moment each tick
(render_interpolation.c, "the threaded tick's cluster lists") */
static long render_cluster_get_first_collideable_object(long *iterator, short cluster_index)
{
	return render_tick_cluster_list_first(_tick_cluster_list_collideable, iterator, cluster_index);
}

static long render_cluster_get_next_collideable_object(long *iterator)
{
	return render_tick_cluster_list_next(_tick_cluster_list_collideable, iterator);
}

static long render_cluster_get_first_noncollideable_object(long *iterator, short cluster_index)
{
	return render_tick_cluster_list_first(_tick_cluster_list_noncollideable, iterator, cluster_index);
}

static long render_cluster_get_next_noncollideable_object(long *iterator)
{
	return render_tick_cluster_list_next(_tick_cluster_list_noncollideable, iterator);
}
#endif

#ifdef HALO_LINUX
/* (port, perf/h2-render-cost) Halo 2's disappear distance: a Halo 2 level's
scenery, crate or machine whose Halo 2 model (hlmt) gives one (0x28; its
begin fade 0x2C - h2_level.c writes both in the model tag's unused words at
0x88, 'h2ld') is not drawn past it, as Halo 2 draws it: faded out by then.
Only an object standing alone (no parent, no children: a vehicle's riders
are its children, a crate has none). The distance from the camera, scaled
down by a zoom (the view's vertical field of view narrower than the widest
seen: a scope sees as far as its magnification, never less far than
unzoomed). HALO_H2_DISAPPEAR=0 off (drawn at every distance, as before),
1 (default) on, 2 counted only: "h2 disappear" every 300 frames */
static int render_h2_disappear_mode(void)
{
	static int mode = -1;
	static unsigned long settings_seen;
	extern volatile unsigned long halo_settings_generation;

	if (mode < 0 || settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_H2_DISAPPEAR");

		settings_seen = halo_settings_generation;
		mode = setting && *setting ? atoi(setting) : 1;
	}
	return mode;
}

static unsigned long h2_disappear_frames, h2_disappear_found, h2_disappear_with, h2_disappear_past, h2_disappear_fading;
static real h2_disappear_widest_tangent;

static boolean render_object_past_h2_disappear(
	long object_index)
{
	struct object_datum const *object;
	struct object_definition const *definition;
	struct model const *model;
	unsigned long const *words;
	real disappear, begin_fade, distance, tangent;
	real_vector3d to;
	int mode = render_h2_disappear_mode();

	if (mode <= 0 || render.camera.mirrored)
		return FALSE;
	h2_disappear_found++;
	object = object_try_and_get(object_index);
	if (!object || object->object.parent_object_index != NONE || object->object.first_child_object_index != NONE)
		return FALSE;
	definition = object_definition_get(object->definition_index);
	if (!definition || definition->object.model.index == NONE)
		return FALSE;
	model = model_definition_get(definition->object.model.index);
	words = (unsigned long const *)model->unused2;
	if (words[20] != 0x68326C64UL)
		return FALSE;
	disappear = ((real const *)words)[21];
	begin_fade = ((real const *)words)[22];
	if (!(disappear > 0.0f))
		return FALSE;
	h2_disappear_with++;
	to.i = object->object.bounding_sphere_center.x - render.camera.position.x;
	to.j = object->object.bounding_sphere_center.y - render.camera.position.y;
	to.k = object->object.bounding_sphere_center.z - render.camera.position.z;
	distance = (real)sqrt(to.i * to.i + to.j * to.j + to.k * to.k);
	tangent = (real)tan(0.5f * render.camera.vertical_field_of_view);
	if (tangent > h2_disappear_widest_tangent)
		h2_disappear_widest_tangent = tangent;
	if (h2_disappear_widest_tangent > 0.0f && tangent < h2_disappear_widest_tangent)
		distance *= tangent / h2_disappear_widest_tangent;
	if (distance > begin_fade && distance <= disappear)
		h2_disappear_fading++;
	if (distance <= disappear)
		return FALSE;
	h2_disappear_past++;
	return mode == 1;
}

static void render_object_h2_disappear_report(
	void)
{
	if (render_h2_disappear_mode() <= 0 || ++h2_disappear_frames < 300)
		return;
	platform_log("h2 disappear (a frame, mode %d): %.1f objects found, %.1f with Halo 2's distance, %.1f past it (%s), %.1f fading; view %.1f degrees high (widest %.1f)",
		render_h2_disappear_mode(), h2_disappear_found / 300.0, h2_disappear_with / 300.0, h2_disappear_past / 300.0,
		render_h2_disappear_mode() == 1 ? "not drawn" : "drawn", h2_disappear_fading / 300.0,
		render.camera.vertical_field_of_view * 57.29578f, 2.0f * (real)atan(h2_disappear_widest_tangent) * 57.29578f);
	h2_disappear_frames = h2_disappear_found = h2_disappear_with = h2_disappear_past = h2_disappear_fading = 0;
}
#endif

#ifdef HALO_LINUX
static void object_census_frame(void);
#endif

static void find_rendered_objects(
	void)
{
	long (*get_first_collideable)(long *, short) = cluster_get_first_collideable_object;
	long (*get_next_collideable)(long *) = cluster_get_next_collideable_object;
	long (*get_first_noncollideable)(long *, short) = cluster_get_first_noncollideable_object;
	long (*get_next_noncollideable)(long *) = cluster_get_next_noncollideable_object;

#ifdef HALO_LINUX
	if (render_tick_cluster_lists_active(_tick_cluster_list_collideable) &&
		render_tick_cluster_lists_active(_tick_cluster_list_noncollideable))
	{
		get_first_collideable = render_cluster_get_first_collideable_object;
		get_next_collideable = render_cluster_get_next_collideable_object;
		get_first_noncollideable = render_cluster_get_first_noncollideable_object;
		get_next_noncollideable = render_cluster_get_next_noncollideable_object;
	}
#endif
	object_marker_begin();

	render_object_globals.rendered_object_count = structure_visibility_find_objects(
		render_object_globals.rendered_object_indices,
		MAXIMUM_RENDERED_OBJECTS,
		get_first_collideable,
		get_next_collideable,
		object_get_render_bounding_sphere,
		object_unmarked_function,
		object_mark_function);

	render_object_globals.rendered_object_count += structure_visibility_find_objects(
		&render_object_globals.rendered_object_indices[
			render_object_globals.rendered_object_count],
		MAXIMUM_RENDERED_OBJECTS - render_object_globals.rendered_object_count,
		get_first_noncollideable,
		get_next_noncollideable,
		object_get_render_bounding_sphere,
		object_unmarked_function,
		object_mark_function);

#ifdef HALO_LINUX
	/* port: the dead bodies' ragdolls, found in the clusters they lie in,
	wherever the game has their bodies (port/linux/game/ragdolls.c,
	render_interpolation.c) */
	{
		short render_ragdolls_find(long *result, short maximum, boolean (*unmarked)(long object_index),
			long (*mark)(long object_index));

		render_object_globals.rendered_object_count += render_ragdolls_find(
			&render_object_globals.rendered_object_indices[render_object_globals.rendered_object_count],
			MAXIMUM_RENDERED_OBJECTS - render_object_globals.rendered_object_count,
			object_unmarked_function,
			object_mark_function);
	}
#endif
	object_marker_end();
#ifdef HALO_LINUX
	/* port: a Halo 2 level's scripts' hidden objects (object_hide,
	port/linux/game/h2_scripts.c) left out */
	{
		extern boolean h2_scripts_object_hidden(long object_index);
		short from, to;

		for (from = 0, to = 0; from < render_object_globals.rendered_object_count; from++)
		{
			if (!h2_scripts_object_hidden(render_object_globals.rendered_object_indices[from]) &&
				!render_object_past_h2_disappear(render_object_globals.rendered_object_indices[from]))
				render_object_globals.rendered_object_indices[to++] = render_object_globals.rendered_object_indices[from];
		}
		render_object_globals.rendered_object_count = to;
		render_object_h2_disappear_report();
		if (!render.camera.mirrored)
			object_census_frame();
	}
	/* (perf/vita-native-2) what is drawn: the tick samples the render-only
	nodes of these (port/linux/game/h2_render_only.c) */
	{
		extern void h2_render_only_frame_begin(void);
		extern void h2_render_only_drawn(long object_index);
		short index;

		h2_render_only_frame_begin();
		for (index = 0; index < render_object_globals.rendered_object_count; index++)
			h2_render_only_drawn(render_object_globals.rendered_object_indices[index]);
	}
	/* (perf/ce-fights-30) every object found to be drawn, by frame, for the
	tick's far-biped cut (bipeds.c biped_far_cut_skip) */
	{
		short index;

		render_objects_drawn_counter++;
		for (index = 0; index < render_object_globals.rendered_object_count; index++)
		{
			long absolute_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(render_object_globals.rendered_object_indices[index]);

			if (absolute_index >= 0 && absolute_index < MAXIMUM_OBJECTS_PER_MAP)
				render_objects_drawn_frame[absolute_index] = render_objects_drawn_counter;
		}
	}
#endif

	if (render_object_globals.rendered_object_count == MAXIMUM_RENDERED_OBJECTS &&
		!reported_rendered_object_overflow)
	{
		error(_error_silent, "MAXIMUM_RENDERED_OBJECTS exceeded.");
		reported_rendered_object_overflow = TRUE;
	}

	return;
}

#ifdef HALO_LINUX
/* (debug) HALO_FLICKER_LOG=1: an object the render found in the frames on
either side of one but not in it, or drew (render_model) on either side but
not in it, is logged with what the frame in between saw of it: whether it
still existed, its map connection and clusters, whether its clusters' lists
held it, its sphere against the view - to tell a one-frame flicker's cause */
static int flicker_log_enabled = -1;
static unsigned long flicker_frame;
static unsigned long *flicker_found_frame, *flicker_drawn_frame;
static short *flicker_identifier;
static char (*flicker_why)[200];
static char (*flicker_why_drawn)[200];

static boolean flicker_log_wanted(void)
{
	if (flicker_log_enabled < 0)
	{
		const char *setting = getenv("HALO_FLICKER_LOG");

		flicker_log_enabled = setting && atoi(setting) != 0;
		if (flicker_log_enabled)
		{
			flicker_found_frame = calloc(MAXIMUM_OBJECTS_PER_MAP, sizeof(*flicker_found_frame));
			flicker_drawn_frame = calloc(MAXIMUM_OBJECTS_PER_MAP, sizeof(*flicker_drawn_frame));
			flicker_identifier = calloc(MAXIMUM_OBJECTS_PER_MAP, sizeof(*flicker_identifier));
			flicker_why = calloc(MAXIMUM_OBJECTS_PER_MAP, sizeof(*flicker_why));
			flicker_why_drawn = calloc(MAXIMUM_OBJECTS_PER_MAP, sizeof(*flicker_why_drawn));
			if (!flicker_found_frame || !flicker_drawn_frame || !flicker_identifier || !flicker_why || !flicker_why_drawn)
				flicker_log_enabled = 0;
		}
	}
	return flicker_log_enabled > 0 && render.window_index == 0 && !render.camera.mirrored;
}

static void flicker_describe(long object_index, char *why, size_t size)
{
	struct object_datum *object = object_try_and_get(object_index);
	struct object_header_datum *header = object_header_try_and_get(object_index);
	int listed = 0, rendered_clusters = 0, clusters = 0;
	long reference;
	short cluster_index;
	struct cluster_partition *partition;
	boolean visible;

	if (!object || !header)
	{
		snprintf(why, size, "gone");
		return;
	}
	partition = TEST_FLAG(object->object.flags, _object_has_collision_model_bit) ?
		&collideable_object_cluster_partition : &noncollideable_object_cluster_partition;
	for (cluster_index = (short)cluster_partition_get_first_cluster(partition, &reference, object->object.first_cluster_reference_index);
		cluster_index != NONE;
		cluster_index = (short)cluster_partition_get_next_cluster(partition, &reference))
	{
		long rendered_index;

		clusters++;
		for (rendered_index = 0; rendered_index < render.rendered_cluster_count; rendered_index++)
		{
			if (rendered_cluster_get(rendered_index)->cluster_index == cluster_index)
			{
				long iterator, datum;

				rendered_clusters++;
				for (datum = cluster_partition_get_first_datum(partition, &iterator, cluster_index); datum != NONE;
					datum = cluster_partition_get_next_datum(partition, &iterator))
				{
					if (datum == object_index)
						listed++;
				}
			}
		}
	}
	visible = render_frustum_sphere_visible(&render.frustum, &object->object.bounding_sphere_center,
		object->object.bounding_sphere_radius);
	snprintf(why, size, "type %d parent %08lx flags %08lx header %02x connected %d clusters %d rendered %d listed %d visible %d invisible %d",
		object->object.type, (unsigned long)object->object.parent_object_index, (unsigned long)object->object.flags,
		header->flags, TEST_FLAG(object->object.flags, _object_connected_to_map_bit) ? 1 : 0,
		clusters, rendered_clusters, listed, visible ? 1 : 0, TEST_FLAG(object->object.flags, _object_invisible_bit) ? 1 : 0);
}

/* after find_rendered_objects: the found list against the last two frames */
static void flicker_check_found(void)
{
	short index;
	struct object_iterator iterator;
	struct object_datum *object;

	if (!flicker_log_wanted())
		return;
	flicker_frame++;
	for (index = 0; index < render_object_globals.rendered_object_count; index++)
	{
		long object_index = render_object_globals.rendered_object_indices[index];
		long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);

		if (absolute < 0 || absolute >= MAXIMUM_OBJECTS_PER_MAP)
			continue;
		if (flicker_identifier[absolute] == DATUM_INDEX_TO_IDENTIFIER(object_index) &&
			flicker_found_frame[absolute] == flicker_frame - 2)
		{
			object = object_try_and_get(object_index);
			platform_log("flicker: frame %lu: object %08lx (%s) not found in the frame before: %s",
				flicker_frame, (unsigned long)object_index,
				object ? tag_name_strip_path(tag_get_name(object->definition_index)) : "?", flicker_why[absolute]);
		}
		flicker_identifier[absolute] = (short)DATUM_INDEX_TO_IDENTIFIER(object_index);
		flicker_found_frame[absolute] = flicker_frame;
	}
	/* (found last frame, not now: what this frame sees of it) */
	object_iterator_new(&iterator, _object_mask_all, 0);
	while ((object = (struct object_datum *)object_iterator_next(&iterator)) != NULL)
	{
		long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.index);

		if (absolute < MAXIMUM_OBJECTS_PER_MAP && flicker_found_frame[absolute] == flicker_frame - 1 &&
			flicker_identifier[absolute] == DATUM_INDEX_TO_IDENTIFIER(iterator.index))
		{
			flicker_describe(iterator.index, flicker_why[absolute], sizeof(flicker_why[absolute]));
		}
	}
}

/* render_object_list: whether render_model drew the object, and why not */
static void flicker_note_drawn(long object_index, boolean drawn, real pixels, real minimum)
{
	long absolute = DATUM_INDEX_TO_ABSOLUTE_INDEX(object_index);

	if (!flicker_log_wanted() || absolute < 0 || absolute >= MAXIMUM_OBJECTS_PER_MAP)
		return;
	if (drawn)
	{
		if (flicker_drawn_frame[absolute] == flicker_frame - 2 && flicker_identifier[absolute] == DATUM_INDEX_TO_IDENTIFIER(object_index))
		{
			struct object_datum *object = object_try_and_get(object_index);

			platform_log("flicker: frame %lu: object %08lx (%s) found but not drawn in the frame before: %s",
				flicker_frame, (unsigned long)object_index,
				object ? tag_name_strip_path(tag_get_name(object->definition_index)) : "?", flicker_why_drawn[absolute]);
		}
		flicker_drawn_frame[absolute] = flicker_frame;
	}
	else
		snprintf(flicker_why_drawn[absolute], sizeof(flicker_why_drawn[absolute]), "%.1f pixels, minimum %.1f", pixels, minimum);
}

/* (port) an object's bounding sphere where it is drawn: with the tick on its
thread, as its pose has it (port/linux/game/render_interpolation.c), so the
detail level, the shadow and the centroid follow the drawn object rather
than the tick running alongside */
static void render_object_get_bounding_sphere(
	long object_index,
	real_point3d *center,
	real *radius)
{
	if (!render_tick_pose_bounding_sphere(object_index, center, radius))
	{
		object_get_bounding_sphere(object_index, center, radius);
	}
}
#endif

static real object_get_level_of_detail_pixels(
	long object_index)
{
	real_point3d center;
	real radius;

	if (cinematic_in_progress() &&
		TEST_FLAG((object_try_and_get(object_index) ? object_try_and_get(object_index)->object.flags : 0), _object_movie_star_bit))
	{
		return REAL_MAX;
	}

#ifdef HALO_LINUX
	render_object_get_bounding_sphere(object_index, &center, &radius);
#else
	object_get_bounding_sphere(object_index, &center, &radius);
#endif

	return render_frustum_sphere_diameter_in_pixels(&render.frustum, &center, radius);
}

#ifdef HALO_LINUX
/* (port) HALO_MIN_OBJECT_PIXELS=n, a handheld quality setting
(render_object_list) */
static real render_object_minimum_pixels(
	void)
{
	static real minimum_pixels = -1.0f;
	static unsigned long settings_seen;
	extern volatile unsigned long halo_settings_generation;

	if (minimum_pixels < 0.0f || settings_seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_MIN_OBJECT_PIXELS");

		settings_seen = halo_settings_generation;
		minimum_pixels = setting ? (real)atof(setting) : 0.0f;
		if (minimum_pixels < 0.0f)
			minimum_pixels = 0.0f;
	}
	return minimum_pixels;
}

/* (port, perf/zanzibar-performance-30) HALO_OBJECT_CENSUS=1, measuring
only: the models render_object_list drew, by definition, with the draws
they recorded and their size on screen (the game's 480 lines), and every
draw by the size of the object that made it; a line every 300 frames
("object census"). Off (the default), nothing here runs */
void halo_render_draw_counts(unsigned long *stream, unsigned long *immediate);
#define OBJECT_CENSUS_SLOTS 128
#define OBJECT_CENSUS_BANDS 8
static struct
{
	int on;
	unsigned long frames, frame_seen;
	long definition[OBJECT_CENSUS_SLOTS];
	/* (the name when the slot was taken: a report after a map change names
	the last map's tags, by then no tags at all) */
	char name[OBJECT_CENSUS_SLOTS][40];
	unsigned long models[OBJECT_CENSUS_SLOTS], draws[OBJECT_CENSUS_SLOTS];
	double pixels[OBJECT_CENSUS_SLOTS];
	unsigned long band_draws[OBJECT_CENSUS_BANDS], band_models[OBJECT_CENSUS_BANDS];
} object_census = { -1 };
static const real object_census_band_top[OBJECT_CENSUS_BANDS] = { 12.f, 16.f, 24.f, 32.f, 48.f, 64.f, 128.f, 1e30f };

static int object_census_on(void)
{
	if (object_census.on < 0)
	{
		const char *setting = getenv("HALO_OBJECT_CENSUS");

		object_census.on = setting && atoi(setting) > 0;
	}
	return object_census.on;
}

static unsigned long object_census_draws_now(void)
{
	unsigned long stream, immediate;

	halo_render_draw_counts(&stream, &immediate);
	return stream + immediate;
}

static void object_census_report(void)
{
	char line[2048];
	int order[OBJECT_CENSUS_SLOTS], count = 0, i, j, n = 0;
	double frames = (double)object_census.frames;

	for (i = 0; i < OBJECT_CENSUS_SLOTS; i++)
		if (object_census.models[i])
			order[count++] = i;
	for (i = 1; i < count; i++)
		for (j = i; j > 0 && object_census.draws[order[j]] > object_census.draws[order[j - 1]]; j--)
		{
			int t = order[j];

			order[j] = order[j - 1];
			order[j - 1] = t;
		}
	for (i = 0; i < count && i < 24; i++)
	{
		int k = order[i];

		n += snprintf(line + n, sizeof(line) - n, " | %s %.1f models %.1f draws %.0f px",
			object_census.name[k], object_census.models[k] / frames,
			object_census.draws[k] / frames, object_census.pixels[k] / (double)object_census.models[k]);
		if (n >= (int)sizeof(line) - 64)
			break;
	}
	platform_log("object census (a frame, by draws):%s", line);
	n = 0;
	for (i = 0; i < OBJECT_CENSUS_BANDS; i++)
		n += snprintf(line + n, sizeof(line) - n, " <%.0f: %.1f models %.1f draws", object_census_band_top[i],
			object_census.band_models[i] / frames, object_census.band_draws[i] / frames);
	platform_log("object census by size (px):%s", line);
	memset(object_census.definition, 0, sizeof(object_census.definition));
	memset(object_census.models, 0, sizeof(object_census.models));
	memset(object_census.draws, 0, sizeof(object_census.draws));
	memset(object_census.pixels, 0, sizeof(object_census.pixels));
	memset(object_census.band_draws, 0, sizeof(object_census.band_draws));
	memset(object_census.band_models, 0, sizeof(object_census.band_models));
	object_census.frames = 0;
}

static void object_census_note(long definition_index, real pixels, unsigned long draws)
{
	unsigned long hash = (unsigned long)definition_index * 2654435761UL;
	int i, slot = -1, band;

	for (i = 0; i < OBJECT_CENSUS_SLOTS; i++)
	{
		int k = (int)((hash + (unsigned long)i) % OBJECT_CENSUS_SLOTS);

		if (object_census.models[k] && object_census.definition[k] == definition_index)
		{
			slot = k;
			break;
		}
		if (!object_census.models[k])
		{
			slot = k;
			object_census.definition[k] = definition_index;
			snprintf(object_census.name[k], sizeof(object_census.name[k]), "%s",
				tag_name_strip_path(tag_get_name(definition_index)));
			break;
		}
	}
	if (slot < 0)
		return;
	object_census.models[slot]++;
	object_census.draws[slot] += draws;
	object_census.pixels[slot] += pixels;
	for (band = 0; band < OBJECT_CENSUS_BANDS - 1 && pixels >= object_census_band_top[band]; band++)
		;
	object_census.band_models[band]++;
	object_census.band_draws[band] += draws;
}

/* (render_objects' frame: one per call of render_object_list's first list) */
static void object_census_frame(void)
{
	if (!object_census_on())
		return;
	if (++object_census.frames >= 300)
		object_census_report();
}

/* (port) HALO_MIN_OBJECT_PIXELS' exceptions (render_object_list) */
static boolean render_object_kept_whatever_its_size(
	struct object_datum const *object,
	struct object_definition const *definition,
	real minimum_pixels)
{
	long parent_index = object->object.parent_object_index;
	short depth;

	if (TEST_FLAG(model_transparency_flags(definition->object.model.index), _model_transparency_every_distance_bit))
		return TRUE;
	/* (the topmost parent's sphere: the unit holding the weapon, the
	vehicle carrying the unit) */
	for (depth = 0; parent_index != NONE && depth < 8; depth++)
	{
		struct object_datum const *parent = object_try_and_get(parent_index);

		if (!parent)
			return FALSE;
		if (parent->object.parent_object_index == NONE)
			return object_get_level_of_detail_pixels(parent_index) >= minimum_pixels;
		parent_index = parent->object.parent_object_index;
	}
	return FALSE;
}
#endif

#ifdef HALO_LINUX
/* port: port/linux/game/first_person_legs.c (from OpenCE) */
boolean first_person_legs_wanted(long object_index);
real_matrix4x3 const *first_person_legs_node_matrices(long object_index, real_matrix4x3 const *nodes);
void first_person_legs_drawn(void);
#endif

static void render_object_list(
	struct object_render_data *data,
	struct render_model_effect const *parent_model_effect,
	long object_index)
{
	while (object_index != NONE)
	{
#ifdef HALO_LINUX
		/* (port) the child and sibling links are the tick's; a link to an
		object gone since ends the walk this frame (render_epoch.h) */
		struct object_datum *object = object_try_and_get(object_index);

		if (!object)
			break;
#else
		struct object_datum *object = object_get(object_index);
#endif

#ifdef HALO_LINUX
		/* port: the player's own legs, seen looking down in first person
		(display.first_person_legs; port/linux/game/first_person_legs.c, from
		OpenCE): its body drawn from the waist down, nothing it carries. Not
		in mirrors or the shadow pass; off, nothing here changes */
		boolean legs = !data->shadow && !render.camera.mirrored &&
			object_is_first_person_camera(object_index) && first_person_legs_wanted(object_index);
		real_matrix4x3 const *node_matrices = legs ?
			first_person_legs_node_matrices(object_index, object_get_node_matrices(object_index)) :
			NULL;

		if (!node_matrices)
			legs = FALSE;
		if (!object_is_first_person_camera(object_index) || render.camera.mirrored || legs)
#else
		if (!object_is_first_person_camera(object_index) || render.camera.mirrored)
#endif
		{
			struct render_model_effect model_effect;

			if (!data->shadow)
			{
				match_assert(
					"c:\\halo\\SOURCE\\render\\render_objects.c",
					390,
					parent_model_effect);

				model_effect = *parent_model_effect;

				/* a modifier effect is not inherited by an object's children */
				if (parent_model_effect->type == _render_model_effect_type_modifier)
				{
					model_effect.type = _render_model_effect_type_none;
					model_effect.modifier_shader = NULL;
					model_effect.modifier_animation.values = NULL;
					model_effect.modifier_animation.colors = NULL;
				}
				else
				{
					/* January copies the parent effect again on this path (a second block copy in
					   both the PC and Xbox builds) */
					model_effect = *parent_model_effect;
				}
			}

			if (!TEST_FLAG(object->object.flags, _object_invisible_bit))
			{
				struct object_definition *definition =
					object_definition_get(object->definition_index);
				real level_of_detail_pixels = object_get_level_of_detail_pixels(object_index);
#ifdef HALO_LINUX
				/* (port) the sphere of the pose drawn (render_object_get_bounding_sphere) */
				real_point3d drawn_center;
				real drawn_radius;

				render_object_get_bounding_sphere(object_index, &drawn_center, &drawn_radius);
#endif

				match_assert(
					"c:\\halo\\SOURCE\\render\\render_objects.c",
					415,
					data->lighting);

				if (!data->shadow)
				{
					if (definition->object.modifier_shader.index != NONE)
					{
						model_effect.modifier_shader = shader_definition_get(
							definition->object.modifier_shader.index);
						if (shader_type_is_valid_for_modifier(
							model_effect.modifier_shader->base.type))
						{
							model_effect.modifier_animation.colors =
								object->object.outgoing_change_colors;
							model_effect.modifier_animation.values =
								object->object.outgoing_function_values;
						}
						else
						{
							error(
								_error_silent,
								"### ERROR invalid modifier shader",
								model_effect.modifier_shader->base.type);
							model_effect.modifier_shader = NULL;
						}
					}

					if (TEST_FLAG(_object_mask_unit, object->object.type))
					{
						struct unit_datum *unit = unit_get(object_index);

						if (unit->unit.active_camouflage > 0.f)
						{
							model_effect.type =
								_render_model_effect_type_active_camouflage;
							model_effect.source_object_index = object_index;
							model_effect.source_object_centroid =
								object->object.bounding_sphere_center;
							model_effect.intensity = unit->unit.active_camouflage;
							model_effect.parameter =
								unit->unit.active_camouflage_super_amount;
						}
					}
#ifdef HALO_LINUX
					/* (port) a Halo 2 biped's overshield (h2_biped.c): while its
					shields are overcharged its model drawn over with Halo 2's
					overshield plasma, in place of the stock shield's, coloured
					by the overcharge (of two more shields) - and, third person,
					dimmed to a quarter under the camouflage, as its shader's
					active_camo_brightness has it */
					if (object->object.shield_vitality > 1.f && TEST_FLAG(_object_mask_unit, object->object.type))
					{
						extern long h2_bipeds_overshield_shader(long definition_index);
						extern void h2_bipeds_overshield_colour(float amount, float colour[3]);
						static real_rgb_color overshield_colors[32][4];
						static real overshield_values[32][4];
						static long overshield_slot = 0;
						long shader_index = h2_bipeds_overshield_shader(object->definition_index);

						if (shader_index != NONE)
						{
							long slot = overshield_slot++ & 31;
							float colour[3];
							real camouflage = unit_get(object_index)->unit.active_camouflage;

							h2_bipeds_overshield_colour((object->object.shield_vitality - 1.f) * 0.5f, colour);
							overshield_colors[slot][0].red = colour[0];
							overshield_colors[slot][0].green = colour[1];
							overshield_colors[slot][0].blue = colour[2];
							overshield_values[slot][0] = PIN(1.f - camouflage + 0.25f, 0.f, 1.f);
							overshield_values[slot][1] = overshield_values[slot][2] = overshield_values[slot][3] = 0.f;
							model_effect.modifier_shader = shader_definition_get(shader_index);
							model_effect.modifier_animation.colors = overshield_colors[slot];
							model_effect.modifier_animation.values = overshield_values[slot];
						}
					}
#endif

					if (TEST_FLAG(
						definition->object.flags,
						_object_transparency_self_occludes_bit))
					{
						model_effect.type = _render_model_effect_type_modifier;
						model_effect.source_object_index = object_index;
						model_effect.source_object_centroid =
							object->object.bounding_sphere_center;
					}

					{
						struct object_header_datum *object_header =
							object_header_get(object_index);
						char name[512];
						real_point3d text_point;

						if (debug_inactive_objects &&
							object->object.parent_object_index == NONE &&
							!TEST_FLAG(object_header->flags, _object_header_active_bit) &&
							definition->object.model.index != NONE)
						{
							/* point_from_line3d(center, global_up3d, 0.2f, &text_point), expanded so this
							   object does not emit the real_math.h point_from_line3d COMDAT */
							real_point3d const *center = &object->object.bounding_sphere_center;

							text_point.x = global_up3d->i * 0.2f + center->x;
							text_point.y = global_up3d->j * 0.2f + center->y;
							text_point.z = global_up3d->k * 0.2f + center->z;

							sprintf(
								name,
								"inactive %s",
								tag_name_strip_path(tag_get_name(object->definition_index)));

							render_debug_point(
								FALSE,
								center,
								object->object.bounding_sphere_radius,
								global_real_argb_blue);
							render_debug_string_at_point(
								FALSE,
								&text_point,
								name,
								global_real_argb_blue);
						}
					}

					{
					unsigned long long model_before = objects_profile_now();
					/* (port) HALO_MIN_OBJECT_PIXELS=n (a handheld quality setting):
					an object whose bounding sphere spans fewer pixels than n is
					not drawn (its children, lights and effects still are). The
					pixels are the game's own (its 480 lines whatever the render
					resolution). Always drawn: a model with transparent parts and
					no detail levels (the Xbox draws those parts at any distance;
					the object's sphere is often its solid base alone: the
					Covenant field generator's is 0.5 for a dome twice that, so at
					Small the dome went at ~50 m, and came and went as the view
					turned, the test measuring depth along the view), and a child
					whose topmost parent is big enough (a held weapon is drawn
					whenever its holder is) */
					real minimum_pixels = render_object_minimum_pixels();
					boolean big_enough;

					big_enough = level_of_detail_pixels >= minimum_pixels ||
						render_object_kept_whatever_its_size(object, definition, minimum_pixels);
					flicker_note_drawn(object_index, big_enough, level_of_detail_pixels, minimum_pixels);
					/* (port) no lighting: process_rendered_objects found this
					object invisible with no children a moment ago, and the
					threaded tick has since shown it or given it a child (the
					flags and links read here are the running tick's). The Xbox
					never got here; render_model reads the lighting (a NULL
					read, a crash on the Vita): the object is drawn from the
					next frame */
					if (big_enough && !data->lighting)
					{
						static int noted;

						if (noted < 8)
						{
							noted++;
							platform_log("render: object %08lx (%s) shown during the frame's walk, no lighting yet: drawn from the next frame",
								(unsigned long)object_index, tag_name_strip_path(tag_get_name(object->definition_index)));
						}
						big_enough = FALSE;
					}
					if (big_enough && OBJECTS_PROFILE_ON())
						objects_profile_models++;
#ifdef HALO_LINUX
					/* (the platform's visor colour: player_cosmetics.h) */
					player_cosmetics_render_object_begin(object_index);
					/* (what a player wears: player_looks.h) */
					{
						long drawn_model = definition->object.model.index;
						real_matrix4x3 const *drawn_nodes = legs ? node_matrices : object_get_node_matrices(object_index);
						/* (all its regions': a side table's past the datum's, objects.h) */
						byte all_permutations[OBJECT_REGIONS_WITH_STATE];
						char const *drawn_permutations = (char const *)object_region_permutations_all(object_index, all_permutations);
						real_rgb_color const *drawn_colors = object->object.outgoing_change_colors;

						player_looks_draw(object_index, &drawn_model, &drawn_nodes, &drawn_permutations, &drawn_colors);
#endif
#ifdef HALO_LINUX
					unsigned long census_draws = object_census_on() && !data->shadow ? object_census_draws_now() : 0;
#endif
					if (big_enough)
					render_model(
#ifdef HALO_LINUX
						drawn_model,
#else
						definition->object.model.index,
#endif
						level_of_detail_pixels,
#ifdef HALO_LINUX
						drawn_nodes,
						drawn_permutations,
						drawn_colors,
#else
						object_get_node_matrices(object_index),
						object->object.region_permutations,
						object->object.outgoing_change_colors,
#endif
#ifdef HALO_LINUX
						h2_vehicle_render_values(object_index, object->object.outgoing_function_values),
#else
						object->object.outgoing_function_values,
#endif
						data->lighting,
#ifdef HALO_LINUX
						&drawn_center,
						drawn_radius,
#else
						&object->object.bounding_sphere_center,
						object->object.bounding_sphere_radius,
#endif
						&model_effect,
						object_index,
						object->object.forced_shader_permutation_index,
						data->no_planar_fog ? FLAG(_render_model_no_planar_fog_bit) : 0);
#ifdef HALO_LINUX
					if (big_enough && object_census_on() && !data->shadow)
						object_census_note(object->definition_index, level_of_detail_pixels,
							object_census_draws_now() - census_draws);
					}
					player_cosmetics_render_object_end();
#endif
					OBJECTS_PROFILE_ADD(_objects_profile_models, model_before);
#ifdef HALO_LINUX
					if (big_enough && legs)
						first_person_legs_drawn();
#endif
					}

					if (debug_objects)
					{
						object_type_render_debug(object_index);
					}
				}
				else
				{
					{
					unsigned long long model_before = objects_profile_now();
#ifdef HALO_LINUX
					long drawn_model = definition->object.model.index;
					real_matrix4x3 const *drawn_nodes = object_get_node_matrices(object_index);
					/* (all its regions': a side table's past the datum's, objects.h) */
					byte all_permutations[OBJECT_REGIONS_WITH_STATE];
					char const *drawn_permutations = (char const *)object_region_permutations_all(object_index, all_permutations);
					real_rgb_color const *drawn_colors = object->object.outgoing_change_colors;

					player_looks_draw(object_index, &drawn_model, &drawn_nodes, &drawn_permutations, &drawn_colors);
#endif
					render_model(
#ifdef HALO_LINUX
						drawn_model,
						level_of_detail_pixels * 0.3f,
						drawn_nodes,
						drawn_permutations,
						drawn_colors,
#else
						definition->object.model.index,
						level_of_detail_pixels * 0.3f,
						object_get_node_matrices(object_index),
						object->object.region_permutations,
						object->object.outgoing_change_colors,
#endif
#ifdef HALO_LINUX
						h2_vehicle_render_values(object_index, object->object.outgoing_function_values),
#else
						object->object.outgoing_function_values,
#endif
						data->lighting,
#ifdef HALO_LINUX
						&drawn_center,
						drawn_radius,
#else
						&object->object.bounding_sphere_center,
						object->object.bounding_sphere_radius,
#endif
						NULL,
						object_index,
						object->object.forced_shader_permutation_index,
						FLAG(_render_model_shadow_bit));
					OBJECTS_PROFILE_ADD(_objects_profile_shadow_models, model_before);
					if (OBJECTS_PROFILE_ON())
						objects_profile_shadow_models++;
					}
				}
			}

#ifdef HALO_LINUX
			if (!data->shadow && !legs && object->object.first_widget_index != NONE)
#else
			if (!data->shadow && object->object.first_widget_index != NONE)
#endif
			{
				struct render_animation animation;

				animation.colors = object->object.outgoing_change_colors;
				animation.values = object->object.outgoing_function_values;
#ifdef HALO_LINUX
				{
					unsigned long long widgets_before = objects_profile_now();

					widgets_render(object_index, data->lighting, &animation);
					OBJECTS_PROFILE_ADD(_objects_profile_widgets, widgets_before);
				}
#else
				widgets_render(object_index, data->lighting, &animation);
#endif
			}

#ifdef HALO_LINUX
			if (object->object.first_child_object_index != NONE && !legs)
#else
			if (object->object.first_child_object_index != NONE)
#endif
			{
				render_object_list(
					data,
					data->shadow ? NULL : &model_effect,
					object->object.first_child_object_index);
			}
		}

		object_index = object->object.next_object_index;
	}

	return;
}

static void interpolate_real_rgb_color(
	union real_rgb_color *color,
	union real_rgb_color const *desired_color,
	real maximum_delta)
{
	color->red += PIN(
		desired_color->red - color->red,
		-maximum_delta,
		maximum_delta);

	color->green += PIN(
		desired_color->green - color->green,
		-maximum_delta,
		maximum_delta);

	color->blue += PIN(
		desired_color->blue - color->blue,
		-maximum_delta,
		maximum_delta);

	return;
}

static void interpolate_real_argb_color(
	union real_argb_color *color,
	union real_argb_color const *desired_color,
	real maximum_delta)
{
	color->alpha += PIN(
		desired_color->alpha - color->alpha,
		-maximum_delta,
		maximum_delta);

	color->red += PIN(
		desired_color->red - color->red,
		-maximum_delta,
		maximum_delta);

	color->green += PIN(
		desired_color->green - color->green,
		-maximum_delta,
		maximum_delta);

	color->blue += PIN(
		desired_color->blue - color->blue,
		-maximum_delta,
		maximum_delta);

	return;
}

static void interpolate_normal(
	real_vector3d *normal,
	real_vector3d const *desired_normal,
	real maximum_delta)
{
	normal->i += PIN(
		desired_normal->i - normal->i,
		-maximum_delta,
		maximum_delta);

	normal->j += PIN(
		desired_normal->j - normal->j,
		-maximum_delta,
		maximum_delta);

	normal->k += PIN(
		desired_normal->k - normal->k,
		-maximum_delta,
		maximum_delta);

	normalize3d(normal);

	return;
}

#ifdef HALO_LINUX
/* (port: render_object_shadow_begin) an object's radius for its shadow:
its own, or as far as its nodes reach from the centre and a share past
them (a node is a joint: the body around it, a helmet over the head's, a
bumper past the wheels'), the object's children's (a held weapon, a rider)
not counted - theirs are their own shadows */
static real render_object_shadow_radius(
	long object_index,
	real_point3d const *center,
	real radius)
{
	struct object_datum *object = object_get(object_index);
	struct object_definition *definition = object_definition_get(object->definition_index);
	real_matrix4x3 const *node_matrices = object_get_node_matrices(object_index);
	struct model *model;
	real farthest = 0.0f;
	short node_index;

	if (!node_matrices || definition->object.model.index == NONE)
	{
		return radius;
	}
	model = model_definition_get(definition->object.model.index);
	for (node_index = 0; node_index < model->nodes.count && node_index < MAXIMUM_NODES_PER_MODEL; node_index++)
	{
		real distance = distance3d(center, &node_matrices[node_index].position);

		if (distance > farthest)
		{
			farthest = distance;
		}
	}
	farthest = farthest * 1.15f + 0.2f;
	return farthest > radius ? farthest : radius;
}
#endif

static boolean render_object_shadow_begin(
	struct object_render_data *data,
	real level_of_detail)
{
	real_point3d center;
	real radius;
	real_vector3d shadow_right;
	union real_rgb_color shadow_color;
	struct object_datum *object;
	real shadow_intensity = level_of_detail;

#ifdef HALO_LINUX
	render_object_get_bounding_sphere(data->object_index, &center, &radius);
	/* (port) a Halo 2 level's object: its tag's bounding radius is short
	of its model (a Spartan's 0.25-0.45 for a body near 2 high, a
	Warthog's 1.1): the shadow texture, the object seen along the sun
	within the radius, held only its middle. The radius reaches its nodes'
	farthest, and past it (h2_shadows.h) */
	if (h2_shadows_active() != _h2_shadows_off)
	{
		radius = render_object_shadow_radius(data->object_index, &center, radius);
	}
#else
	object_get_bounding_sphere(data->object_index, &center, &radius);
#endif

#ifdef HALO_LINUX
	/* (port) on a Halo 2 level, its full tier: from the level's sun, as
	long as its height makes the shadow (h2_shadows.h); the lighting's
	own shadow vector kept for the object's light */
	{
		real_vector3d shadow_vector = data->lighting->shadow_vector;

		shadow_color = data->lighting->shadow_color;
		h2_shadows_object(shadow_vector.n, shadow_color.n);
		perpendicular3d(&shadow_vector, &shadow_right);
		normalize3d(&shadow_right);
		matrix4x3_from_point_and_vectors(
			&data->shadow_matrix,
			&center,
			&shadow_right,
			&shadow_vector);
	}
#else
	perpendicular3d(&data->lighting->shadow_vector, &shadow_right);
	normalize3d(&shadow_right);
	matrix4x3_from_point_and_vectors(
		&data->shadow_matrix,
		&center,
		&shadow_right,
		&data->lighting->shadow_vector);

	shadow_color = data->lighting->shadow_color;
#endif

	object = object_get(data->object_index);
	if (TEST_FLAG(_object_mask_unit, object->object.type))
	{
		struct unit_datum *unit = unit_get(data->object_index);

		if (unit->unit.active_camouflage > 0.f)
		{
			shadow_intensity = (1.f - unit->unit.active_camouflage) * level_of_detail;
		}
	}

	shadow_color.red = shadow_color.red * shadow_intensity + (1.f - shadow_intensity);
	shadow_color.green = shadow_color.green * shadow_intensity + (1.f - shadow_intensity);
	shadow_color.blue = shadow_color.blue * shadow_intensity + (1.f - shadow_intensity);

	return rasterizer_environment_shadow_begin(
		data->object_index,
		&data->shadow_matrix,
		&shadow_color,
		radius,
		&data->shadow_bounding_radius);
}

static void shadow_volume_plane_pair(
	real_vector3d const *normal,
	real_point3d const *point,
	real_plane3d *plane,
	real_plane3d *opposite_plane)
{
	plane->n = *normal;
	plane->d = dot_product3d(normal, (real_vector3d const *)point);
	negate_vector3d(&plane->n, &opposite_plane->n);
	opposite_plane->d = -plane->d;

	return;
}

static void render_object_shadow_end(
	struct object_render_data *data)
{
	real_plane3d shadow_volume_planes[NUMBER_OF_SHADOW_VOLUME_PLANES];
	real_rectangle3d shadow_volume_bounds;

	shadow_volume_plane_pair(
		&data->shadow_matrix.up,
		&data->shadow_matrix.position,
		&shadow_volume_planes[0],
		&shadow_volume_planes[1]);
	shadow_volume_planes[0].d -= data->shadow_bounding_radius * 0.5f;
	shadow_volume_planes[1].d -= data->shadow_bounding_radius * 4.f;

	shadow_volume_plane_pair(
		&data->shadow_matrix.forward,
		&data->shadow_matrix.position,
		&shadow_volume_planes[2],
		&shadow_volume_planes[3]);
	shadow_volume_planes[2].d -= data->shadow_bounding_radius;
	shadow_volume_planes[3].d -= data->shadow_bounding_radius;

	shadow_volume_plane_pair(
		&data->shadow_matrix.left,
		&data->shadow_matrix.position,
		&shadow_volume_planes[4],
		&shadow_volume_planes[5]);
	shadow_volume_planes[4].d -= data->shadow_bounding_radius;
	shadow_volume_planes[5].d -= data->shadow_bounding_radius;

	shadow_volume_bounds.x1 =
		ABS(data->shadow_matrix.forward.i) + ABS(data->shadow_matrix.left.i);
	shadow_volume_bounds.x0 = -shadow_volume_bounds.x1;
	shadow_volume_bounds.y1 =
		ABS(data->shadow_matrix.forward.j) + ABS(data->shadow_matrix.left.j);
	shadow_volume_bounds.y0 = -shadow_volume_bounds.y1;
	shadow_volume_bounds.z1 =
		ABS(data->shadow_matrix.forward.k) + ABS(data->shadow_matrix.left.k);
	shadow_volume_bounds.z0 = -shadow_volume_bounds.z1;

	shadow_volume_bounds.x0 += (data->shadow_matrix.up.i <= 0.f)
		? data->shadow_matrix.up.i * 4.f
		: data->shadow_matrix.up.i * -0.5f;
	shadow_volume_bounds.x1 += (data->shadow_matrix.up.i > 0.f)
		? data->shadow_matrix.up.i * 4.f
		: data->shadow_matrix.up.i * -0.5f;
	shadow_volume_bounds.y0 += (data->shadow_matrix.up.j <= 0.f)
		? data->shadow_matrix.up.j * 4.f
		: data->shadow_matrix.up.j * -0.5f;
	shadow_volume_bounds.y1 += (data->shadow_matrix.up.j > 0.f)
		? data->shadow_matrix.up.j * 4.f
		: data->shadow_matrix.up.j * -0.5f;
	shadow_volume_bounds.z0 += data->shadow_matrix.up.k * 4.f;
	shadow_volume_bounds.z1 -= data->shadow_matrix.up.k * 0.5f;

	shadow_volume_bounds.x0 = shadow_volume_bounds.x0 * data->shadow_bounding_radius +
		data->shadow_matrix.position.x;
	shadow_volume_bounds.x1 = shadow_volume_bounds.x1 * data->shadow_bounding_radius +
		data->shadow_matrix.position.x;
	shadow_volume_bounds.y0 = shadow_volume_bounds.y0 * data->shadow_bounding_radius +
		data->shadow_matrix.position.y;
	shadow_volume_bounds.y1 = shadow_volume_bounds.y1 * data->shadow_bounding_radius +
		data->shadow_matrix.position.y;
	shadow_volume_bounds.z0 = shadow_volume_bounds.z0 * data->shadow_bounding_radius +
		data->shadow_matrix.position.z;
	shadow_volume_bounds.z1 = shadow_volume_bounds.z1 * data->shadow_bounding_radius +
		data->shadow_matrix.position.z;

#ifdef HALO_LINUX
	{
	unsigned long long before = objects_profile_now();
#endif
	structure_render_shadow(
		&data->shadow_matrix.position,
		data->shadow_bounding_radius * 4.f,
		&shadow_volume_bounds,
		NUMBER_OF_SHADOW_VOLUME_PLANES,
		shadow_volume_planes);
#ifdef HALO_LINUX
	OBJECTS_PROFILE_ADD(_objects_profile_shadow_structure, before);
	before = objects_profile_now();
#endif

	rasterizer_environment_shadow_end();
#ifdef HALO_LINUX
	OBJECTS_PROFILE_ADD(_objects_profile_shadow_end, before);
	}
#endif

	return;
}

static void object_render_state_refresh(
	long render_state_index,
	long object_index,
	real level_of_detail_pixels,
	boolean rebuild)
{
	struct object_render_state *state = object_render_state_get(render_state_index);
	long scene_age = render.scene_index - state->render_scene_index;
	long render_age = render.frame_index - state->render_frame_index;
#ifdef HALO_LINUX
	/* The native builds draw several frames per tick
	(port/linux/game/render_interpolation.c), and a refresh moves the lighting
	a fixed step toward its target: refresh at the intervals in ticks the
	Xbox refreshed at in frames, so lighting changes as fast as it did. */
	long refresh_age = game_time_get() - state->refresh_frame_index;
#else
	long refresh_age = render.frame_index - state->refresh_frame_index;
#endif
	boolean refresh = FALSE;
#ifdef HALO_LINUX
	/* (port) an object a Halo 2 cinematic lights: its lights are the script's,
	which change at once, a stationary or a far away object's too (03a's
	Pelicans stayed black for a scene, lit by the scene before's) */
	{
		extern boolean h2_scripts_object_cinematic_lit(long object_index);

		if (h2_scripts_object_cinematic_lit(object_index))
			rebuild = TRUE;
	}
	/* (port) HALO_LIGHTING_REFRESH_DIVISOR=n (a handheld quality setting):
	an object's lighting is refreshed every n-th time it would have been -
	the static (lightmap) part at n times the intervals, the dynamic point
	light search every n-th scene for objects below the large size - and
	moves toward its target as before; the game state is untouched */
	static long refresh_divisor = -1;
	static unsigned long settings_seen;
	extern volatile unsigned long halo_settings_generation;

	if (refresh_divisor < 0 || settings_seen != halo_settings_generation)
	{
		settings_seen = halo_settings_generation;
		const char *setting = getenv("HALO_LIGHTING_REFRESH_DIVISOR");
		refresh_divisor = setting && atoi(setting) > 1 ? atoi(setting) : 1;
	}
#endif

	if (refresh_age < 0 || scene_age < 0)
	{
		scene_age = 1;
		refresh_age = 1;
	}

	if (TEST_FLAG(object_get(object_index)->object.flags, _object_static_lighting_recompute_bit))
	{
		if (level_of_detail_pixels > OBJECT_RENDER_STATE_LARGE_PIXELS)
		{
#ifdef HALO_LINUX
			refresh = refresh_age >= refresh_divisor;
#else
			refresh = refresh_age > 0;
#endif
		}
		else if (level_of_detail_pixels > OBJECT_RENDER_STATE_SMALL_PIXELS)
		{
#ifdef HALO_LINUX
			refresh = refresh_age > OBJECT_RENDER_STATE_LARGE_INTERVAL * refresh_divisor;
#else
			refresh = refresh_age > OBJECT_RENDER_STATE_LARGE_INTERVAL;
#endif
		}
		else
		{
#ifdef HALO_LINUX
			refresh = refresh_age > OBJECT_RENDER_STATE_SMALL_INTERVAL * refresh_divisor;
#else
			refresh = refresh_age > OBJECT_RENDER_STATE_SMALL_INTERVAL;
#endif
		}
	}

	if (refresh &&
		render_age > 1 &&
		TEST_FLAG(
			object_get(object_index)->object.flags,
			_object_static_lighting_recompute_bit))
	{
		rebuild = TRUE;
	}

	if (rebuild || refresh)
	{
		state->object_index = object_index;
		lights_prepare_for_object_static(object_index, &state->desired_lighting);
		state->level_of_detail_pixels = level_of_detail_pixels;
#ifdef HALO_LINUX
		state->refresh_frame_index = game_time_get();
#else
		state->refresh_frame_index = render.frame_index;
#endif
	}

#ifdef HALO_LINUX
	{
		static int datum_cache = -1;
		long slot = (unsigned long)(render_state_index & 0xffff) % DYNAMIC_SCENE_SLOTS;

		if (datum_cache < 0)
		{
			/* (HALO_LIGHT_DATUM_CACHE=0: the rasterizer indices are kept
			between searches, as in 1.0.3 beta 2 - the A/B switch) */
			const char *setting = getenv("HALO_LIGHT_DATUM_CACHE");

			datum_cache = !setting || atoi(setting) != 0;
		}
		if (rebuild || render.scene_index - dynamic_lights[slot].scene_index >=
			(level_of_detail_pixels > OBJECT_RENDER_STATE_LARGE_PIXELS ? 1 : refresh_divisor) ||
			render.scene_index < dynamic_lights[slot].scene_index)
		{
			if (datum_cache)
				lights_find_for_object_dynamic(object_index, dynamic_lights[slot].light_indices,
					&dynamic_lights[slot].light_count);
			else
				lights_prepare_for_object_dynamic(object_index, &state->desired_lighting);
			dynamic_lights[slot].scene_index = render.scene_index;
		}
		/* (every scene, and after a static refresh: that overwrites the
		whole desired lighting, its point lights with the level's default
		none, and the object went dark until its next search) */
		if (datum_cache)
			lights_translate_for_object_dynamic(dynamic_lights[slot].light_indices,
				dynamic_lights[slot].light_count, &state->desired_lighting);
	}
#else
	if (rebuild || scene_age > 0)
	{
		lights_prepare_for_object_dynamic(object_index, &state->desired_lighting);
	}
#endif

	if (!rebuild && !refresh)
	{
		if (scene_age > 0)
		{
			state->lighting.point_light_count = state->desired_lighting.point_light_count;
			state->lighting.point_light_indices[0] =
				state->desired_lighting.point_light_indices[0];
			state->lighting.point_light_indices[1] =
				state->desired_lighting.point_light_indices[1];
		}
	}
	else if (!rebuild && object_light_interpolate)
	{
		real_vector3d velocity;
		struct render_lighting *lighting = &state->lighting;
		struct render_lighting *desired_lighting = &state->desired_lighting;

		match_assert(
			"c:\\halo\\SOURCE\\render\\render_objects.c",
			635,
			state->desired_lighting.distant_light_count==2);

		object_get_velocities(object_index, &velocity, NULL);
		if (velocity.i != 0.f ||
			velocity.j != 0.f ||
			velocity.k != 0.f ||
			object_try_and_get_and_verify_type(object_index, _object_mask_machine))
		{
			interpolate_real_rgb_color(
				&lighting->ambient_color,
				&desired_lighting->ambient_color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_real_argb_color(
				&lighting->reflection_tint_color,
				&desired_lighting->reflection_tint_color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_real_rgb_color(
				&lighting->distant_lights[0].color,
				&desired_lighting->distant_lights[0].color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_normal(
				&lighting->distant_lights[0].direction,
				&desired_lighting->distant_lights[0].direction,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_real_rgb_color(
				&lighting->distant_lights[1].color,
				&desired_lighting->distant_lights[1].color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_normal(
				&lighting->distant_lights[1].direction,
				&desired_lighting->distant_lights[1].direction,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
			interpolate_normal(
				&lighting->shadow_vector,
				&desired_lighting->shadow_vector,
				OBJECT_LIGHTING_MAXIMUM_SHADOW_VECTOR_DELTA);
			interpolate_real_rgb_color(
				&lighting->shadow_color,
				&desired_lighting->shadow_color,
				OBJECT_LIGHTING_MAXIMUM_COLOR_DELTA);
		}

		state->lighting.point_light_count = state->desired_lighting.point_light_count;
		state->lighting.point_light_indices[0] =
			state->desired_lighting.point_light_indices[0];
		state->lighting.point_light_indices[1] =
			state->desired_lighting.point_light_indices[1];
	}
	else
	{
		state->lighting = state->desired_lighting;
	}

	{
		short point_light_index;

		for (point_light_index = 0;
			point_light_index < state->lighting.point_light_count;
			point_light_index++)
		{
#ifdef HALO_LINUX
			/* (port) a cached index into this frame's submitted lights can
			be stale when the tick deleted the light meanwhile
			(render_epoch.h): dropped rather than asserted */
			if (state->lighting.point_light_indices[point_light_index] < 0 ||
				state->lighting.point_light_indices[point_light_index] >= debug_rasterizer_light_count)
			{
				short remaining = point_light_index + 1;

				for (; remaining < state->lighting.point_light_count; remaining++)
					state->lighting.point_light_indices[remaining - 1] = state->lighting.point_light_indices[remaining];
				state->lighting.point_light_count--;
				point_light_index--;
				continue;
			}
#endif
			match_assert(
				"c:\\halo\\SOURCE\\render\\render_objects.c",
				690,
				state->lighting.point_light_indices[point_light_index]>=0 &&
					state->lighting.point_light_indices[point_light_index]<debug_rasterizer_light_count);
		}
	}

	state->render_scene_index = render.scene_index;
	state->render_frame_index = render.frame_index;
#ifdef HALO_LINUX
	/* (port: the tick asks before cosmetic work, objects.c) */
	object_note_drawn(object_index);
#endif

	return;
}

static long object_get_cached_render_state(
	long object_index,
	real level_of_detail_pixels)
{
	struct object_datum *object = object_get(object_index);
	long render_state_index = NONE;

	if (object->object.cached_render_state_index != NONE &&
		object_render_state_get(object->object.cached_render_state_index)->object_index ==
			object_index)
	{
		render_state_index = object->object.cached_render_state_index;
	}

	if (render_state_index == NONE)
	{
		render_state_index = datum_new(cached_object_render_states);
		if (render_state_index == NONE)
		{
			real oldest_age = REAL_MIN;
			long index;

			for (index = data_next_index(cached_object_render_states, NONE);
				index != NONE;
				index = data_next_index(cached_object_render_states, index))
			{
				real age = (real)(render.scene_index -
					object_render_state_get(index)->render_scene_index);

				if (age < 0.f)
				{
					age = MAXIMUM_OBJECT_RENDER_STATE_AGE;
				}

				if (age > oldest_age)
				{
					oldest_age = age;
					render_state_index = index;
				}
			}
		}

		if (render_state_index != NONE)
		{
			OBJECTS_REFRESH_BEGIN();
			object_render_state_refresh(
				render_state_index,
				object_index,
				level_of_detail_pixels,
				TRUE);
			OBJECTS_REFRESH_END();
			object->object.cached_render_state_index = render_state_index;
		}
	}
	else
	{
		OBJECTS_REFRESH_BEGIN();
		object_render_state_refresh(
			render_state_index,
			object_index,
			level_of_detail_pixels,
			FALSE);
		OBJECTS_REFRESH_END();
	}

	return render_state_index;
}

static void render_object(
	struct object_render_data *data)
{
	if (data->shadow)
	{
		struct object_datum *object = object_get(data->object_index);
#ifdef HALO_LINUX
		/* (HALO_VITA_SHADOWS, render_object_shadows) */
		real shadow_minimum_pixels = render_object_shadow_quality() == 1 ?
			OBJECT_SHADOW_NEAR_MINIMUM_PIXELS : OBJECT_SHADOW_MINIMUM_PIXELS;
#else
		real shadow_minimum_pixels = OBJECT_SHADOW_MINIMUM_PIXELS;
#endif

		if (!object_is_first_person_camera(data->object_index) &&
			!TEST_FLAG(object->object.flags, _object_shadowless_bit) &&
			(!TEST_FLAG(object->object.flags, _object_invisible_bit) ||
				object->object.first_child_object_index != NONE))
		{
			real level_of_detail_pixels;
			real shadow_darkness;

#ifdef HALO_LINUX
			/* (an object too small for a shadow is passed over before its
			lighting is prepared, not after: the shadow drawn is the same) */
			if (object_get_level_of_detail_pixels(data->object_index) <= shadow_minimum_pixels)
			{
				return;
			}
#endif
			data->lighting = object_get_cached_render_lighting(
				data->object_index,
				object_get_level_of_detail_pixels(data->object_index));

			level_of_detail_pixels = object_get_level_of_detail_pixels(data->object_index);
			shadow_darkness = 1.f - real_rgb_color_brightness(&data->lighting->shadow_color);

			if (level_of_detail_pixels > shadow_minimum_pixels &&
				shadow_darkness > OBJECT_SHADOW_MINIMUM_DARKNESS)
			{
				real size_fraction =
					(level_of_detail_pixels - shadow_minimum_pixels) * 0.06666667f;
				real darkness_fraction =
					(shadow_darkness - OBJECT_SHADOW_MINIMUM_DARKNESS) * 9.0909081f;

				size_fraction = PIN(size_fraction, 0.f, 1.f);
				darkness_fraction = PIN(darkness_fraction, 0.f, 1.f);

#ifdef HALO_LINUX
				unsigned long long shadow_begin_before = objects_profile_now();
				boolean shadow_begun = render_object_shadow_begin(data, darkness_fraction * size_fraction);

				OBJECTS_PROFILE_ADD(_objects_profile_shadow_begin, shadow_begin_before);
				if (shadow_begun)
#else
				if (render_object_shadow_begin(data, darkness_fraction * size_fraction))
#endif
				{
					render_object_list(data, NULL, data->object_index);
					render_object_shadow_end(data);
				}
			}
		}
	}
	else
	{
		struct object_datum *object = object_get(data->object_index);
		boolean needs_lighting;
#ifdef HALO_LINUX
		real level_of_detail_pixels = object_get_level_of_detail_pixels(data->object_index);

		/* (port, after Bruno Santana's Vita build) HALO_MIN_OBJECT_PIXELS: an
		object too small to draw (render_object_list's test, its exceptions
		too) with no children and no widgets draws nothing at all, so it is
		dropped here, before its lighting and render state are prepared
		(render_object_list dropped it after them) */
		if (level_of_detail_pixels < render_object_minimum_pixels() &&
			object->object.first_child_object_index == NONE &&
			object->object.first_widget_index == NONE &&
			!render_object_kept_whatever_its_size(object, object_definition_get(object->definition_index),
				render_object_minimum_pixels()))
		{
			flicker_note_drawn(data->object_index, FALSE, level_of_detail_pixels, render_object_minimum_pixels());
			return;
		}
#endif

		if (!TEST_FLAG(object->object.flags, _object_invisible_bit) ||
			object->object.first_child_object_index != NONE ||
			widgets_need_lighting(object->object.first_widget_index))
		{
			needs_lighting = TRUE;
		}
		else
		{
			needs_lighting = FALSE;
		}

		if (needs_lighting || object->object.first_widget_index != NONE)
		{
			struct object_definition *definition =
				object_definition_get(object->definition_index);

			if (needs_lighting)
			{
#ifdef HALO_LINUX
				unsigned long long lighting_before = objects_profile_now();
#endif
				data->lighting = object_get_cached_render_lighting(
					data->object_index,
#ifdef HALO_LINUX
					level_of_detail_pixels);
				OBJECTS_PROFILE_ADD(_objects_profile_lighting, lighting_before);
#else
					object_get_level_of_detail_pixels(data->object_index));
#endif
			}
			else
			{
				data->lighting = NULL;
			}

			if (editor_preprocess_rendered_object(data->object_index, data->lighting))
			{
				struct render_model_effect model_effect;

				model_effect.type = _render_model_effect_type_none;
				model_effect.modifier_shader = NULL;
				model_effect.modifier_animation.values = NULL;
				model_effect.modifier_animation.colors = NULL;

				data->no_planar_fog =
					render.fog.planar_mode != _render_planar_fog_mode_normal ||
					plane3d_distance_to_point(
						&render.fog.plane,
						&object->object.bounding_sphere_center) >
						definition->object.bounding_radius;

				render_object_list(data, &model_effect, data->object_index);
			}
		}
	}

	return;
}

static void process_rendered_objects(
	struct object_render_data *data)
{
	short rendered_object_index;

	for (rendered_object_index = 0;
		rendered_object_index < render_object_globals.rendered_object_count;
		rendered_object_index++)
	{
		data->object_index =
			render_object_globals.rendered_object_indices[rendered_object_index];
		render_object(data);
	}

	return;
}
