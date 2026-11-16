/*
RASTERIZER_XBOX_MODELS.C

symbols in this file:
0015A150 01b0:
	_D3DDevice_SetRenderState (0000)
0015A300 0050:
	_D3DDevice_SetTextureStageState (0000)
0015A350 03f0:
	_set_environment_shader_pixel_shader (0000)
0015A740 0220:
	_IDirect3DDevice8_SetRenderState@12 (0000)
0015A960 0060:
	_IDirect3DDevice8_SetTextureStageState@16 (0000)
0015A9C0 0010:
	_IDirect3DDevice8_SetVertexShaderConstant@16 (0000)
0015A9D0 0040:
	__rasterizer_models_begin (0000)
0015AA10 0080:
	__rasterizer_model_end (0000)
0015AA90 0030:
	__rasterizer_models_end (0000)
0015AAC0 0040:
	_rasterizer_model_ambient_reflection_tint (0000)
0015AB00 0c20:
	_rasterizer_model_draw_environment_shader (0000)
0015B720 01c0:
	__rasterizer_model_begin (0000)
0015B8E0 0510:
	__rasterizer_model_transparent_geometry_submit (0000)
0015BDF0 1430:
	__rasterizer_model_draw (0000)
00291818 0042:
	??_C@_0EC@KBJMJLJB@detail_mask?$DO?$DN0?5?$CG?$CG?5detail_mask?$DMNU@ (0000)
00291860 004e:
	??_C@_0EO@GAMPAHAK@detail_function?$DO?$DN0?5?$CG?$CG?5detail_fun@ (0000)
002918B0 0038:
	??_C@_0DI@FGKEFDJL@c?3?2halo?2SOURCE?2rasterizer?2xbox?2r@ (0000)
002918E8 0011:
	??_C@_0BB@BMPHCOIP@local_parameters?$AA@ (0000)
002918FC 002f:
	??_C@_0CP@IHIFHMCH@cc0_error?4blue?5?$DO?$DN0?40f?5?$CG?$CG?5cc0_err@ (0000)
0029192C 002f:
	??_C@_0CP@KGDHFBB@cc0_error?4green?$DO?$DN0?40f?5?$CG?$CG?5cc0_err@ (0000)
0029195C 002d:
	??_C@_0CN@LKMEOKHH@cc0_error?4red?5?$DO?$DN0?40f?5?$CG?$CG?5cc0_erro@ (0000)
0029198C 0023:
	??_C@_0CD@OECGPNGC@cc1?4blue?5?$DO?$DN0?40f?5?$CG?$CG?5cc1?4blue?5?$DM?$DN1?4@ (0000)
002919B0 0023:
	??_C@_0CD@DFKMLKHD@cc1?4green?$DO?$DN0?40f?5?$CG?$CG?5cc1?4green?$DM?$DN1?4@ (0000)
002919D4 0021:
	??_C@_0CB@CPJFGMCD@cc1?4red?5?$DO?$DN0?40f?5?$CG?$CG?5cc1?4red?5?$DM?$DN1?40f@ (0000)
002919F8 0023:
	??_C@_0CD@EPNLIMOH@cc0?4blue?5?$DO?$DN0?40f?5?$CG?$CG?5cc0?4blue?5?$DM?$DN1?4@ (0000)
00291A1C 0023:
	??_C@_0CD@JOFBMLPG@cc0?4green?$DO?$DN0?40f?5?$CG?$CG?5cc0?4green?$DM?$DN1?4@ (0000)
00291A40 0021:
	??_C@_0CB@PMOEFNHH@cc0?4red?5?$DO?$DN0?40f?5?$CG?$CG?5cc0?4red?5?$DM?$DN1?40f@ (0000)
00291A68 0074:
	??_C@_0HE@IBEOFMMD@global_window_parameters?4fog?4atm@ (0000)
00291ADC 0039:
	??_C@_0DJ@MAOJHDPF@group?9?$DOactive_camouflage_transpa@ (0000)
00291B18 0030:
	??_C@_0DA@GOHJDLCN@local_parameters?9?$DOeffect?4source_@ (0000)
00291B48 0032:
	??_C@_0DC@CEHNCDIC@shader_type_is_valid_for_model?$CIs@ (0000)
00291B7C 003b:
	??_C@_0DL@NALNBEEB@?$CD?$CD?$CD?5ERROR?5model?5effect?5type?5?$CD?$CFd?5@ (0000)
00291BB8 0045:
	??_C@_0EF@FGOGCHIG@diffuse_change_color?4blue?5?$DO?$DN0?40f@ (0000)
00291C00 0045:
	??_C@_0EF@PPFPLJEH@diffuse_change_color?4green?$DO?$DN0?40f@ (0000)
00291C48 0043:
	??_C@_0ED@PEIKOPIA@diffuse_change_color?4red?5?$DO?$DN0?40f?5@ (0000)
00291C8C 003b:
	??_C@_0DL@BIOGNNCB@external_color?9?$DOblue?5?$DO?$DN0?40f?5?$CG?$CG?5e@ (0000)
00291CC8 003b:
	??_C@_0DL@HMDMJINO@external_color?9?$DOgreen?$DO?$DN0?40f?5?$CG?$CG?5e@ (0000)
00291D04 0039:
	??_C@_0DJ@CNNDHOMN@external_color?9?$DOred?5?$DO?$DN0?40f?5?$CG?$CG?5ex@ (0000)
00291D40 004b:
	??_C@_0EL@GNHHGHCF@self_illumination_color?4blue?5?$DO?$DN0@ (0000)
00291D90 004b:
	??_C@_0EL@HBGILNPJ@self_illumination_color?4green?$DO?$DN0@ (0000)
00291DE0 0049:
	??_C@_0EJ@FOGGPAPE@self_illumination_color?4red?5?$DO?$DN0?4@ (0000)
00291E2C 003d:
	??_C@_0DN@HPMCIMLL@shader_model?9?$DOmodel?4self_illumin@ (0000)
00291E6C 0038:
	??_C@_0DI@PCENFHCM@local_model_effect_type?$DN?$DN_render@ (0000)
00291EA4 0026:
	??_C@_0CG@IGIAPBFN@shader?9?$DObase?4type?$DN?$DN_shader_type_@ (0000)
0030CEFB 0001:
	_local_pixel_shader_dirty_flag (0000)
00465D68 00bf:
	_rasterizer_models_globals (0000)
*/

/* ---------- headers */

#include "cseries.h"
#include "cseries/errors.h"
#define REAL_MATH_EXTERNAL_POINT_FROM_LINE3D
#include "bitmaps/bitmap_color_conversion.h"
#include "math/periodic_functions.h"
#include "math/real_math.h"
#undef REAL_MATH_EXTERNAL_POINT_FROM_LINE3D
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_geometry.h"
#include "rasterizer/rasterizer_models.h"
#include "rasterizer/rasterizer_transparent_geometry.h"
#include "render/render.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"

#include <xtl.h>

#include "interface/progress_bar_internal.h"
#include "rasterizer/xbox/rasterizer_xbox.h"
#include "rasterizer/xbox/rasterizer_xbox_draw_primitives.h"
#include "rasterizer/xbox/rasterizer_xbox_internal.h"
#include "rasterizer/xbox/rasterizer_xbox_models.h"

#ifdef HALO_LINUX
/* (port) HALO_RENDER_PROFILE=1: a model part's draw split - the textures
and render states, the shader choice and constant arithmetic, the constant
uploads, the state before the draw, and the draw itself (models.c reports
it with render_model's split), in the frames fine_profile.h picks */
#include "fine_profile.h"
#include "h2_materials.h"
#include "player_cosmetics.h"
#ifdef HALO_LINUX
#include "render_epoch.h"
#endif
void platform_log(const char *format, ...);
static int model_part_profile_on = -1;
static unsigned long long model_part_profile_us[6];
static unsigned long model_part_profile_parts;
/* (perf/vita-draw-cost) the full-state path's slot 0 split, in 1 part in 8
of the timed frames: the dispatch before it, the render states, the
textures with their stage states, the rest (the self-illumination's math) */
static unsigned long long model_part_slot0_us[4];
static unsigned long model_part_slot0_parts, model_part_slot0_counter;
/* (Halo 2 materials' per-pixel passes, rasterizer_model_h2_pass: the states
before them, each pass's program values, each pass's draw, the states after;
the calls and the passes drawn) */
static unsigned long long h2_pass_profile_us[7];
static unsigned long h2_pass_profile_calls, h2_pass_profile_draws;
#define MODEL_PART_PROFILE_ON() (model_part_profile_on > 0 && halo_fine_render_on)
#define MODEL_PART_NOW() (MODEL_PART_PROFILE_ON() ? halo_fine_render_now() : 0)
#define H2_PASS_ADD(slot, from) do { if (MODEL_PART_PROFILE_ON()) { unsigned long long now_ = halo_fine_render_now(); h2_pass_profile_us[slot] += now_ - (from); (from) = now_; } } while (0)
#define MODEL_PART_ADD(slot, from) do { if (MODEL_PART_PROFILE_ON()) { unsigned long long now_ = halo_fine_render_now(); model_part_profile_us[slot] += now_ - (from); (from) = now_; } } while (0)
extern unsigned char halo_texture_bind_profile;
extern unsigned long long halo_texture_bind_us[3];
extern unsigned long halo_texture_bind_counts[5];
extern unsigned long halo_texture_bind_fast_hits;
void halo_model_part_profile_report(unsigned long frames)
{
	if (model_part_profile_on > 0 && frames)
	{
		platform_log("texture binds (all passes, a frame; times from 1 bind in 16, x16): rasterizer_set_texture %.1f calls (%.1f from the bind table) %.2f ms (model parts' %.2f) | by bitmap %.2f ms: %.1f bound already this frame, %.1f looked up (streamed path %.2f ms: %.1f resident outside the cache, %.1f other)",
			(double)halo_texture_bind_counts[0] / frames, (double)halo_texture_bind_fast_hits / frames,
			halo_texture_bind_us[0] * 16 / 1000.0 / frames,
			model_part_profile_us[5] * 16 / 1000.0 / frames,
			halo_texture_bind_us[1] * 16 / 1000.0 / frames, (double)halo_texture_bind_counts[1] / frames,
			(double)halo_texture_bind_counts[2] / frames, halo_texture_bind_us[2] * 16 / 1000.0 / frames,
			(double)halo_texture_bind_counts[3] / frames, (double)halo_texture_bind_counts[4] / frames);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		{
			/* (port/linux/game/h2_hud.c: the stroke font's time and its kept strings) */
			extern unsigned long long h2_hud_text_stats_us __attribute__((weak));
			extern unsigned long h2_hud_text_profile_strings __attribute__((weak)), h2_hud_text_profile_kept __attribute__((weak));

			if (&h2_hud_text_stats_us && &h2_hud_text_profile_strings && h2_hud_text_profile_strings)
			{
				platform_log("h2 hud text (a frame): %.1f strings, %.1f from the kept quads, %.3f ms",
					(double)h2_hud_text_profile_strings / frames, (double)h2_hud_text_profile_kept / frames,
					h2_hud_text_stats_us / 1000.0 / frames);
				h2_hud_text_profile_strings = h2_hud_text_profile_kept = 0;
				h2_hud_text_stats_us = 0;
			}
		}
#endif
		{
			extern unsigned long halo_texture_bind_memo_checked, halo_texture_bind_memo_differed;

			if (halo_texture_bind_memo_checked)
				platform_log("texture-bind check: %lu resident binds kept compared with the lookup, %lu different",
					halo_texture_bind_memo_checked, halo_texture_bind_memo_differed);
		}
		memset(halo_texture_bind_us, 0, sizeof(halo_texture_bind_us));
		memset(halo_texture_bind_counts, 0, sizeof(halo_texture_bind_counts));
		halo_texture_bind_fast_hits = 0;
		{
			extern unsigned long halo_tg_draw_calls, halo_tg_draw_timed;
			extern unsigned long long halo_tg_draw_us;

			if (halo_tg_draw_timed)
				platform_log("transparent group draws (a frame): %.1f calls, %.2f ms in the draw calls (%.1f us a call, 1 in 8 timed)",
					(double)halo_tg_draw_calls / frames, (double)halo_tg_draw_us / halo_tg_draw_timed * halo_tg_draw_calls / 1000.0 / frames,
					(double)halo_tg_draw_us / halo_tg_draw_timed);
			halo_tg_draw_calls = halo_tg_draw_timed = 0;
			halo_tg_draw_us = 0;
		}
		if (model_part_slot0_parts)
			platform_log("model part slot 0 (us a full-state part, 1 in 8 timed, %lu timed): dispatch %.1f states %.1f textures %.1f rest %.1f",
				model_part_slot0_parts, (double)model_part_slot0_us[0] / model_part_slot0_parts,
				(double)model_part_slot0_us[1] / model_part_slot0_parts, (double)model_part_slot0_us[2] / model_part_slot0_parts,
				(double)model_part_slot0_us[3] / model_part_slot0_parts);
		memset(model_part_slot0_us, 0, sizeof(model_part_slot0_us));
		model_part_slot0_parts = 0;
		platform_log("model part split (ms/frame over %.1f parts/frame): textures+states %.2f shader+math %.2f constants %.2f pre-draw %.2f draw %.2f",
			(double)model_part_profile_parts / frames, model_part_profile_us[0] / 1000.0 / frames, model_part_profile_us[1] / 1000.0 / frames,
			model_part_profile_us[2] / 1000.0 / frames, model_part_profile_us[3] / 1000.0 / frames, model_part_profile_us[4] / 1000.0 / frames);
		memset(model_part_profile_us, 0, sizeof(model_part_profile_us));
		model_part_profile_parts = 0;
		if (h2_pass_profile_calls)
			platform_log("h2 pass split (ms/frame over %.1f parts, %.1f pass draws a frame): states %.2f program %.2f draw %.2f after %.2f",
				(double)h2_pass_profile_calls / frames, (double)h2_pass_profile_draws / frames,
				h2_pass_profile_us[0] / 1000.0 / frames, h2_pass_profile_us[1] / 1000.0 / frames,
				h2_pass_profile_us[2] / 1000.0 / frames, h2_pass_profile_us[3] / 1000.0 / frames);
		if (h2_pass_profile_calls)
			platform_log("h2 pass states (ms/frame): base map %.2f bump map %.2f pixel shader %.2f",
				h2_pass_profile_us[4] / 1000.0 / frames, h2_pass_profile_us[5] / 1000.0 / frames, h2_pass_profile_us[6] / 1000.0 / frames);
		memset(h2_pass_profile_us, 0, sizeof(h2_pass_profile_us));
		h2_pass_profile_calls = h2_pass_profile_draws = 0;
	}
}
#endif

/* ---------- constants */

enum
{
	_rasterizer_geometry_no_sort_bit = 0,
	_rasterizer_geometry_no_queue_bit = 1,
	_rasterizer_geometry_no_fog_bit = 2,
	_rasterizer_geometry_no_zbuffer_bit = 3,
	_rasterizer_geometry_atmospheric_fog_but_no_planar_fog_bit = 6,
	_rasterizer_geometry_first_person_bit = 7,
	RASTERIZER_STENCIL_MODE_WRITE = 1,
	RASTERIZER_STENCIL_MODE_REJECT = 2,
	_render_model_effect_type_none = 0,
	_render_model_effect_type_active_camouflage,
	_render_model_effect_type_modifier,
	_rasterizer_statistics_mode_summary = 1,
	_rasterizer_statistics_mode_enabled = 2,
	_rasterizer_vertex_shader_model = 10,
	NUMBER_OF_SHADER_MODEL_DETAIL_FUNCTIONS = 3,
	NUMBER_OF_SHADER_MODEL_DETAIL_MASKS = 9,
};

enum
{
	_shader_type_screen = 0,
	_shader_type_effect,
	_shader_type_decal,
	_shader_type_environment,
	_shader_type_model,
	_shader_type_transparent_generic,
	_shader_type_transparent_chicago,
	_shader_type_transparent_water,
	_shader_type_transparent_glass,
	_shader_type_transparent_meter,
	_shader_type_transparent_plasma,
};

enum
{
	NUMBER_OF_SHADER_ANIMATION_FUNCTIONS = 4,
	NUMBER_OF_SHADER_ANIMATION_SOURCES = 5,
};

enum
{
	_shader_model_self_illumination_no_random_phase_bit = 0,
};

enum
{
	_shader_detail_mask_none = 0,
};

enum
{
	_shader_environment_alpha_tested_bit = 0,
	_shader_environment_bump_map_is_specular_mask_bit,
	_shader_environment_true_atmospheric_fog_bit,
};

enum
{
	_shader_model_detail_after_reflection_bit = 0,
	_shader_model_two_sided_bit,
	_shader_model_not_alpha_tested_bit,
	_shader_model_alpha_blended_decal_bit,
	_shader_model_true_atmospheric_fog_bit,
	_shader_model_nocull_two_sided_bit,
};

enum
{
	_fog_definition_atmosphere_dominant_bit = 1,
};

enum
{
	_model_vertex_shader_permutation_planar_fog = 0,
	_model_vertex_shader_permutation_lights,
	_model_vertex_shader_permutation_reflection,
	_model_vertex_shader_permutation_reflection_one_node,
	NUMBER_OF_MODEL_VERTEX_SHADER_PERMUTATIONS
};

/* ---------- structures */

struct rasterizer_debug_options
{
	byte reserved00[2];
	short statistics_mode;
	byte reserved04[8];
	boolean draw_models;
	boolean draw_transparent_models;
	byte reserved0E[0xE];
	boolean fog;
	byte reserved1D[0x24];
	boolean active_camouflage;
	byte reserved42[0x12];
	unsigned long zbias;
};

struct rasterizer_model_skinning_parameters
{
	void const *node_matrices;
	short node_matrix_count;
	word pad06;
};

struct rasterizer_model_effect_parameters
{
	short type;
	word pad02;
	real intensity;
	byte reserved08[4];
	long source_object_index;
	real_point3d centroid;
	struct shader *shader;
	struct render_animation animation;
};

struct rasterizer_model_begin_parameters
{
	unsigned long geometry_flags;
	long unique_identifier;
	struct rasterizer_model_skinning_parameters skinning;
	struct render_lighting lighting;
	struct render_animation animation;
	struct rasterizer_model_effect_parameters effect;
	real_point3d centroid;
	real radius;
	real_vector2d base_map_scale;
};

struct shader_model_properties
{
	word flags;
	short type;
	byte reserved04[0xC];
	real translucency;
	byte reserved14[0x10];
	short change_color_source;
	byte reserved26[0x1E];
	word self_illumination_flags;
	short pad46;
	short self_illumination_color_source;
	short self_illumination_animation_function;
	real self_illumination_animation_period;
	real_rgb_color self_illumination_animation_color_lower_bound;
	real_rgb_color self_illumination_animation_color_upper_bound;
	byte reserved68[0xC];
	real map_u_scale;
	real map_v_scale;
	struct tag_reference base_map;
	byte reserved8C[8];
	struct tag_reference multipurpose_map;
	byte reservedA4[8];
	short detail_function;
	short detail_mask;
	real detail_map_scale;
	struct tag_reference detail_map;
	real detail_map_v_scale;
	byte reservedC8[0xC];
	struct shader_texture_animation texture_animation;
	byte reserved10C[8];
	real reflection_falloff_distance;
	real reflection_cutoff_distance;
	real perpendicular_brightness;
	real_rgb_color perpendicular_tint_color;
	real parallel_brightness;
	real_rgb_color parallel_tint_color;
	struct tag_reference reflection_cube_map;
};

struct shader_model_definition
{
	struct shader shader;
	struct shader_model_properties model;
};

struct shader_transparent_plasma_definition
{
	struct shader shader;
	byte reserved28[4];
	short intensity_exponent_source;
};

struct render_sort_filth
{
	short *previous_group_presorted_index_reference;
	short *next_group_presorted_index_reference;
	short group_index;
	short next_part_index;
	short part_index;
	word pad0A;
};

struct transparent_geometry_group
{
	unsigned long geometry_flags;
	long object_index;
	long source_object_index;
	struct shader *shader;
	short shader_permutation_index;
	word pad12;
	struct rasterizer_model_effect_parameters effect;
	real_vector2d model_base_map_scale;
	long dynamic_triangle_buffer_index;
	struct triangle_buffer const *triangle_buffer;
	long first_triangle_index;
	long triangle_count;
	long dynamic_vertex_buffer_index;
	struct vertex_buffer const *vertex_buffer;
	struct bitmap_data const *lightmap;
	real_matrix4x3 const *node_matrices;
	short node_matrix_count;
	word pad66;
	struct render_lighting const *lighting;
	struct render_animation const *animation;
	real z_sort;
	real_point3d centroid;
	real_plane3d plane;
	long sorted_index;
	short previous_group_presorted_index;
	short next_group_presorted_index;
	long active_camouflage_transparent_source_object_index;
	boolean sort_last;
	boolean cortana_hack;
	byte pad9E[2];
};

struct rasterizer_models_frame_statistics
{
	byte reserved000[0x14];
	unsigned long vertices_by_permutation[
		NUMBER_OF_MODEL_VERTEX_SHADER_PERMUTATIONS];
	byte reserved024[0xB0];
	unsigned long model_count;
	unsigned long model_vertex_count;
	unsigned long model_triangle_count;
	unsigned long model_draw_count;
	long transparent_model_vertex_count;
	long transparent_model_triangle_count;
	long transparent_model_maximum_triangle_count;
	long transparent_model_submit_count;
	byte reserved0F4[0x5C];
	unsigned long skinning_work;
	unsigned long lighting_work;
	unsigned long vertex_shader_work;
	unsigned long pushbuffer_words;
	unsigned long skinning_work_accumulated;
	unsigned long lighting_work_accumulated;
	unsigned long vertex_shader_work_accumulated;
};

struct pixel_shader_definition
{
	unsigned long alpha_inputs[8];
	unsigned long final_combiner_inputs_abcd;
	unsigned long final_combiner_inputs_efg;
	unsigned long constant_0[8];
	unsigned long constant_1[8];
	unsigned long alpha_outputs[8];
	unsigned long rgb_inputs[8];
	unsigned long compare_mode;
	unsigned long final_combiner_constant_0;
	unsigned long final_combiner_constant_1;
	unsigned long rgb_outputs[8];
	unsigned long combiner_count;
	unsigned long texture_modes;
	unsigned long dot_mapping;
	unsigned long input_texture;
	unsigned long c0_mapping;
	unsigned long c1_mapping;
	unsigned long final_combiner_constants;
};

struct shader_environment_diffuse_properties
{
	byte reserved00[0x1C];
	struct tag_reference base_map;
	byte reserved2C[0x18];
	short detail_map_function;
	short pad46;
	real primary_detail_map_scale;
	struct tag_reference primary_detail_map;
	byte reserved5C[0x44];
	real_rgb_color material_color;
	byte reservedAC[0xC];
	real bump_map_scale;
	struct tag_reference bump_map;
	real_vector2d runtime_bump_map_scale;
	byte reservedD4[0x40];
};

struct shader_environment_specular_properties
{
	word flags;
	short type;
	long unused04[4];
	real brightness;
	long unused18[5];
	real_rgb_color view_perpendicular_color;
	real_rgb_color view_parallel_color;
	long unused44[4];
};

struct shader_environment_reflection_properties
{
	word flags;
	short type;
	real lightmap_brightness_scale;
	byte reserved08[0x1C];
	real view_perpendicular_brightness;
	real view_parallel_brightness;
	byte reserved2C[0x28];
	struct tag_reference cube_map;
};

struct shader_environment_properties
{
	word flags;
	short type;
	real lens_flare_spacing;
	struct tag_reference lens_flare;
	long unused[11];
	struct shader_environment_diffuse_properties diffuse;
	byte reserved158[0xFC];
	struct shader_environment_specular_properties specular;
	struct shader_environment_reflection_properties reflection;
};

struct shader_environment_definition
{
	struct shader shader;
	struct shader_environment_properties environment;
};

typedef char verify_rasterizer_models_draw_models_offset[
	offsetof(struct rasterizer_debug_options, draw_models) == 0x0C
		? 1 : -1];
typedef char verify_rasterizer_models_active_camouflage_offset[
	offsetof(
		struct rasterizer_debug_options,
		active_camouflage) == 0x41 ? 1 : -1];
typedef char verify_rasterizer_model_parameters_skinning_offset[
	offsetof(struct rasterizer_model_begin_parameters, skinning) == 0x08
		? 1 : -1];
typedef char verify_rasterizer_model_parameters_lighting_offset[
	offsetof(struct rasterizer_model_begin_parameters, lighting) == 0x10
		? 1 : -1];
typedef char verify_rasterizer_model_parameters_effect_offset[
	offsetof(struct rasterizer_model_begin_parameters, effect) == 0x8C
		? 1 : -1];
typedef char verify_rasterizer_models_window_fog_offset[
	offsetof(struct rasterizer_window_begin_parameters, fog) == 0x1E8
		? 1 : -1];
typedef char verify_rasterizer_models_statistics_skinning_offset[
	offsetof(
		struct rasterizer_models_frame_statistics,
		skinning_work) == 0x150 ? 1 : -1];
typedef char verify_rasterizer_models_statistics_pushbuffer_offset[
	offsetof(
		struct rasterizer_models_frame_statistics,
		pushbuffer_words) == 0x15C ? 1 : -1];
typedef char verify_rasterizer_models_statistics_vertex_offset[
	offsetof(
		struct rasterizer_models_frame_statistics,
		model_vertex_count) == 0xD8 ? 1 : -1];
typedef char verify_rasterizer_model_parameters_position_offset[
	offsetof(struct rasterizer_model_begin_parameters, centroid) == 0xB4
		? 1 : -1];
typedef char verify_rasterizer_model_parameters_texture_scale_offset[
	offsetof(struct rasterizer_model_begin_parameters, base_map_scale) == 0xC4
		? 1 : -1];
typedef char verify_rasterizer_model_lighting_reflection_tint_offset[
	offsetof(struct rasterizer_model_begin_parameters, lighting.reflection_tint_color)
		== 0x5C ? 1 : -1];
typedef char verify_rasterizer_model_parameters_effect_source_offset[
	offsetof(
		struct rasterizer_model_begin_parameters,
		effect.source_object_index) == 0x98 ? 1 : -1];
typedef char verify_transparent_geometry_group_size[
	sizeof(struct transparent_geometry_group) == 0xA0 ? 1 : -1];
typedef char verify_transparent_geometry_group_z_sort_offset[
	offsetof(struct transparent_geometry_group, z_sort) == 0x70 ? 1 : -1];
typedef char verify_transparent_geometry_group_plane_offset[
	offsetof(struct transparent_geometry_group, plane) == 0x80 ? 1 : -1];
typedef char verify_transparent_geometry_group_cortana_hack_offset[
	offsetof(struct transparent_geometry_group, cortana_hack) == 0x9D
		? 1 : -1];
typedef char verify_rasterizer_models_statistics_transparent_offset[
	offsetof(
		struct rasterizer_models_frame_statistics,
		transparent_model_vertex_count) == 0xE4 ? 1 : -1];
typedef char verify_rasterizer_model_pixel_shader_size[
	sizeof(struct pixel_shader_definition) == 0xF0 ? 1 : -1];
typedef char verify_shader_environment_base_map_offset[
	offsetof(struct shader_environment_definition, environment.diffuse.base_map)
		== 0x88 ? 1 : -1];
typedef char verify_shader_environment_detail_function_offset[
	offsetof(
		struct shader_environment_definition,
		environment.diffuse.detail_map_function) == 0xB0 ? 1 : -1];
typedef char verify_shader_environment_bump_map_offset[
	offsetof(struct shader_environment_definition, environment.diffuse.bump_map)
		== 0x128 ? 1 : -1];
typedef char verify_shader_environment_specular_offset[
	offsetof(
		struct shader_environment_definition,
		environment.specular.view_perpendicular_color) == 0x2A8 ? 1 : -1];
typedef char verify_shader_environment_reflection_offset[
	offsetof(
		struct shader_environment_definition,
		environment.reflection.view_perpendicular_brightness) == 0x2F4 ? 1 : -1];
typedef char verify_shader_environment_cube_map_offset[
	offsetof(
		struct shader_environment_definition,
		environment.reflection.cube_map) == 0x324 ? 1 : -1];

typedef char verify_rasterizer_models_debug_options_zbias_offset[
	offsetof(struct rasterizer_debug_options, zbias) == 0x54
		? 1 : -1];
typedef char verify_rasterizer_model_parameters_effect_shader_offset[
	offsetof(struct rasterizer_model_begin_parameters, effect.shader) == 0xA8
		? 1 : -1];
typedef char verify_rasterizer_model_parameters_effect_animation_offset[
	offsetof(struct rasterizer_model_begin_parameters, effect.animation) == 0xAC
		? 1 : -1];
typedef char verify_rasterizer_models_statistics_vertex_shader_work_offset[
	offsetof(
		struct rasterizer_models_frame_statistics,
		vertex_shader_work) == 0x158 ? 1 : -1];
typedef char verify_rasterizer_models_statistics_vertex_shader_accum_offset[
	offsetof(
		struct rasterizer_models_frame_statistics,
		vertex_shader_work_accumulated) == 0x168 ? 1 : -1];
typedef char verify_shader_plasma_intensity_exponent_source_offset[
	offsetof(
		struct shader_transparent_plasma_definition,
		intensity_exponent_source) == 0x2C ? 1 : -1];
typedef char verify_shader_model_translucency_offset[
	offsetof(struct shader_model_definition, model.translucency) == 0x38
		? 1 : -1];
typedef char verify_shader_model_change_color_source_offset[
	offsetof(struct shader_model_definition, model.change_color_source) == 0x4C
		? 1 : -1];
typedef char verify_shader_model_self_illumination_flags_offset[
	offsetof(
		struct shader_model_definition,
		model.self_illumination_flags) == 0x6C ? 1 : -1];
typedef char verify_shader_model_self_illumination_period_offset[
	offsetof(
		struct shader_model_definition,
		model.self_illumination_animation_period) == 0x74 ? 1 : -1];
typedef char verify_shader_model_self_illumination_upper_bound_offset[
	offsetof(
		struct shader_model_definition,
		model.self_illumination_animation_color_upper_bound) == 0x84 ? 1 : -1];
typedef char verify_shader_model_map_u_scale_offset[
	offsetof(struct shader_model_definition, model.map_u_scale) == 0x9C
		? 1 : -1];
typedef char verify_shader_model_base_map_offset[
	offsetof(struct shader_model_definition, model.base_map.index) == 0xB0
		? 1 : -1];
typedef char verify_shader_model_multipurpose_map_offset[
	offsetof(struct shader_model_definition, model.multipurpose_map.index) ==
		0xC8 ? 1 : -1];
typedef char verify_shader_model_detail_function_offset[
	offsetof(struct shader_model_definition, model.detail_function) == 0xD4
		? 1 : -1];
typedef char verify_shader_model_detail_map_scale_offset[
	offsetof(struct shader_model_definition, model.detail_map_scale) == 0xD8
		? 1 : -1];
typedef char verify_shader_model_detail_map_offset[
	offsetof(struct shader_model_definition, model.detail_map.index) == 0xE8
		? 1 : -1];
typedef char verify_shader_model_detail_map_v_scale_offset[
	offsetof(struct shader_model_definition, model.detail_map_v_scale) == 0xEC
		? 1 : -1];
typedef char verify_shader_model_texture_animation_offset[
	offsetof(struct shader_model_definition, model.texture_animation) == 0xFC
		? 1 : -1];
typedef char verify_shader_model_reflection_falloff_offset[
	offsetof(
		struct shader_model_definition,
		model.reflection_falloff_distance) == 0x13C ? 1 : -1];
typedef char verify_shader_model_perpendicular_brightness_offset[
	offsetof(
		struct shader_model_definition,
		model.perpendicular_brightness) == 0x144 ? 1 : -1];
typedef char verify_shader_model_parallel_brightness_offset[
	offsetof(struct shader_model_definition, model.parallel_brightness) ==
		0x154 ? 1 : -1];
typedef char verify_shader_model_reflection_cube_map_offset[
	offsetof(
		struct shader_model_definition,
		model.reflection_cube_map.index) == 0x170 ? 1 : -1];

/* port: (first_person_weapons.c) a mirrored model is drawn (Halo 2's
dual-wielded left weapon): its triangles wind the other way */
extern boolean rasterizer_model_mirrored;
#define RASTERIZER_MODEL_CULL(cull) (rasterizer_model_mirrored ? ((cull)==D3DCULL_CCW ? D3DCULL_CW : D3DCULL_CCW) : (cull))

/* ---------- globals */

extern struct rasterizer_debug_options rasterizer_debug_options;
static struct render_animation const *transparent_geometry_cached_animation = NULL;
static struct render_lighting const *transparent_geometry_cached_lighting = NULL;
static short transparent_geometry_cached_node_matrix_count = 0;
static real_matrix4x3 const *transparent_geometry_cached_node_matrices = NULL;
static struct transparent_geometry_group immediate_transparent_geometry_group = {0};
static struct rasterizer_model_begin_parameters const *local_parameters = NULL;
static boolean local_parameters_queued_flag = FALSE;
static short local_model_effect_type = 0;
static boolean local_sky_flag = FALSE;
static boolean local_planar_fog_flag = FALSE;
static boolean local_environment_fog_screen_flag = FALSE;
static boolean local_do_not_change_z_stencil_states = FALSE;
static boolean local_reported_too_many_transparent_geometry_groups = FALSE;
static boolean local_pixel_shader_dirty_flag = TRUE;
#ifdef HALO_LINUX
/* (port) the first-person weapon's opaque parts held back while it is
drawn with the objects and drawn after the world instead (a Halo 2 scope's
screen: its copy of the screen has the world behind the weapon -
rasterizer_xbox_active_camouflage.c's rasterizer_scope_camera_*): its
models' parameters and parts kept as rasterizer_model_draw is called with
them, drawn again as they were by rasterizer_models_first_person_draw. A
part with an effect (a plasma overlay, the camouflage) is drawn as it was,
and the ones past the lists' room too */
enum
{
	MAXIMUM_FIRST_PERSON_HELD_MODELS = 8,
	MAXIMUM_FIRST_PERSON_HELD_PARTS = 128,
	MAXIMUM_FIRST_PERSON_HELD_NODES = 64,      /* (models.c's MAXIMUM_NODES_PER_MODEL) */
	MAXIMUM_FIRST_PERSON_HELD_ANIMATION = 4    /* (its function values and change colours) */
};
static boolean first_person_holding = FALSE;
static short first_person_held_model_count = 0;
static short first_person_held_part_count = 0;
static struct rasterizer_model_begin_parameters const *first_person_held_from = NULL;
static struct
{
	struct rasterizer_model_begin_parameters parameters;
	/* (the parameters' own, which point into the caller's frame) */
	real_matrix4x3 node_matrices[MAXIMUM_FIRST_PERSON_HELD_NODES];
	real values[MAXIMUM_FIRST_PERSON_HELD_ANIMATION];
	real_rgb_color colors[MAXIMUM_FIRST_PERSON_HELD_ANIMATION];
} first_person_held_models[MAXIMUM_FIRST_PERSON_HELD_MODELS];
static struct
{
	short model_index;
	short shader_permutation_index;
	struct shader *shader;
	struct triangle_buffer const *triangle_buffer;
	long dynamic_triangle_buffer_index;
	long triangle_count;
	struct vertex_buffer const *vertex_buffer;
	long dynamic_vertex_buffer_index;
} first_person_held_parts[MAXIMUM_FIRST_PERSON_HELD_PARTS];
#endif
#ifdef HALO_LINUX
/* (port) what a model's parts share, worked out at its first part and kept
until the next rasterizer_model_begin: the camera's distance to the model's
centroid, the fog's combiner colours (from that distance and the window's
fog), and the seeded phase of the self-illumination (from the model's
unique identifier) - each part worked them out again, the same */
static boolean local_model_constants_valid = FALSE;
static real local_model_camera_distance;
static boolean local_model_fog_valid = FALSE;
static pixel32 local_model_cc0_pixel, local_model_cc0_error_pixel, local_model_cc1_pixel;
static boolean local_model_phase_valid = FALSE;
static real local_model_self_illumination_phase;
/* (port) the last part drawn with all of its states set, in this model:
another part with the same shader, permutation and vertex type right after
it needs every state, texture and constant it set (they are made from the
shader, the model's parameters and the frame's time, the same), and is
drawn with them as they are. Not after a part that changed them again (a
two-sided part's second pass), submitted a fog screen or an effect, nor
with the statistics or the debug vertices on. */
static boolean local_part_state_valid = FALSE;
static struct shader *local_part_state_shader = NULL;
static short local_part_state_permutation = NONE;
static short local_part_state_vertex_type = NONE;
/* (port) the device's state serial (halo_d3d_state_serial) when the last
part had set its states: while it is the same, no other draw changed a
state since, and the states every part sets alike (the culling, the colour
writes, the blend function, the alpha reference, the stages' addressing and
filters) are as that part left them */
unsigned long halo_d3d_state_serial(void);
static boolean local_static_states_valid = FALSE;
static unsigned long local_static_states_serial;
static boolean local_static_states_prt;   /* (the PRT switch the states were set with: its pixel program differs) */
static boolean rasterizer_model_prt_on = FALSE;
#define MODEL_STATIC_STATE if (set_static_states)
#else
#define MODEL_STATIC_STATE
#endif
extern boolean rasterizer_model_cortana_hack;
extern struct rasterizer_window_begin_parameters global_window_parameters;
extern struct rasterizer_models_frame_statistics rasterizer_frame_statistics;
#ifdef HALO_LINUX
boolean rasterizer_debug_model_vertices_on(void);
#endif

/* ---------- public code */

#ifdef HALO_LINUX
/* port: (first_person_weapons.c) the next part sets every state (the
culling of a mirrored model's) */
void rasterizer_model_invalidate_states(
	void)
{
	local_part_state_valid = FALSE;
	local_static_states_valid = FALSE;
}
#endif

void rasterizer_model_ambient_reflection_tint(
	real alpha,
	real red,
	real green,
	real blue)
{
	if (global_rasterizer_model_ambient_reflection_tint)
	{
		global_rasterizer_model_ambient_reflection_tint->alpha = alpha;
		global_rasterizer_model_ambient_reflection_tint->red = red;
		global_rasterizer_model_ambient_reflection_tint->green = green;
		global_rasterizer_model_ambient_reflection_tint->blue = blue;
	}

	return;
}

/* ---------- private code */

void _rasterizer_models_begin(
	boolean sky)
{
	if (rasterizer_debug_options.draw_models)
	{
		local_pixel_shader_dirty_flag = TRUE;
#ifdef HALO_LINUX
		local_part_state_valid = FALSE;
		local_static_states_valid = FALSE;
#endif
		local_sky_flag = sky;
		if (sky)
		{
			rasterizer_profile_begin(_rasterizer_profile_model_sky);
		}
		else
		{
			rasterizer_profile_begin(_rasterizer_profile_models);
		}
	}

	return;
}

void _rasterizer_models_end(
	void)
{
	if (rasterizer_debug_options.draw_models)
	{
		if (local_sky_flag)
		{
			rasterizer_profile_end(_rasterizer_profile_model_sky);
		}
		else
		{
			rasterizer_profile_end(_rasterizer_profile_models);
		}
	}

	return;
}

#ifdef HALO_LINUX
static void rasterizer_model_prt_constants_off(void);
#endif

void _rasterizer_model_end(
	void)
{
	if (rasterizer_debug_options.draw_models)
	{
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			1491,
			local_parameters);
		if (local_environment_fog_screen_flag)
		{
			rasterizer_environment_fog_screen_model_end();
		}
		if (TEST_FLAG(
				local_parameters->geometry_flags,
				_rasterizer_geometry_first_person_bit) &&
			!local_do_not_change_z_stencil_states)
		{
			rasterizer_set_stencil_mode(RASTERIZER_STENCIL_MODE_REJECT);
			rasterizer_set_frustum_z(0.0f, 0.0f);
		}
		local_parameters = NULL;
#ifdef HALO_LINUX
		local_part_state_valid = FALSE;
		rasterizer_model_prt_constants_off();
#endif
	}

	return;
}

#ifdef HALO_LINUX
/* (port) a Halo 2 PRT model's per-vertex lighting (geometry flag bit 30):
Halo 2's own (its prt_lightmap vertex shader, function_23690 of the
decompilation): each vertex its PRT cluster and four PCA weights (in its
binormal and tangent, h2_level.c), the model its CPCA basis (models.c
hands it here), the light the lighting environment of the structure BSP
at the model's first node (h2_lighting_prt_object_sh) turned into that
node's frame and dotted with the basis (h2_lighting_prt_cluster_constants)
- four vec4 a cluster in the vertex shader's prt[] (D3DDevice_SetPrtConstants),
c[50].w the switch, c[50].x the scale; nv2a_vsh.c sums the vertex's. Halo
2's pass draws 2 x that x the base map (OUT_SCALE_BY_2): the dots are
doubled (HALO_H2_PRT_VERTEX_GAIN, 2). Off for every other model and with
HALO_H2_NO_PRT_VERTEX (the even lighting) */
#include "scenario/scenario.h"
#include "h2_lighting.h"
#include "models/model_definitions.h"
void WINAPI D3DDevice_SetPrtConstants(CONST float *data, DWORD count);
void WINAPI D3DDevice_SetPrtPalette(CONST float *rgb, DWORD count);

static float const *rasterizer_model_prt_basis;
static long rasterizer_model_prt_basis_count;

void rasterizer_model_prt_basis_set(float const *basis, long count)
{
	rasterizer_model_prt_basis = basis;
	rasterizer_model_prt_basis_count = count;
}

/* (port) the PRT switch off again, c[50] cleared: after each model, so that
nothing drawn after a PRT model - the transparent geometry, the effects,
the HUD's screen quads, whose vertex shaders take the same path (nv2a_vsh.c)
- has its colour replaced by the model's lighting. Left on, the last PRT
model's (the first-person weapon's) lighting coloured the Halo 2 HUD: grey
outdoors, black indoors, as the weapon's lighting faded to the room's */
static void rasterizer_model_prt_constants_off(
	void)
{
	float constants[4];

	if (rasterizer_model_prt_on)
	{
		memset(constants, 0, sizeof(constants));
		D3DDevice_SetVertexShaderConstant(50 - 96, constants, 1);
		rasterizer_model_prt_on = FALSE;
	}
}

static void rasterizer_model_prt_constants(
	struct rasterizer_model_begin_parameters const *parameters)
{
	static float gain = -1.0f;
	float constants[4], sh[3][9], clusters[128][4], position[3];
	real_matrix4x3 const *node = parameters->skinning.node_matrix_count > 0 && parameters->skinning.node_matrices ?
		&parameters->skinning.node_matrices[0] : NULL;
	long count;

	/* (prt_diffuse_scale, 1: the pass's 2x is the pixel stage's -
	RASTERIZER_MODEL_DIFFUSE_OUTPUT - after the vertex colour's clamp, as
	Halo 2's; HALO_H2_PRT_VERTEX_GAIN scales the whole vertex term,
	the baked colour with it) */
	if (gain < 0.0f)
		gain = getenv("HALO_H2_PRT_VERTEX_GAIN") ? (float)atof(getenv("HALO_H2_PRT_VERTEX_GAIN")) : 1.0f;
	if (!(parameters->geometry_flags & 0x40000000UL) || HALO_ENV_ONCE("HALO_H2_NO_PRT_VERTEX") ||
		parameters->effect.type != _render_model_effect_type_none || !rasterizer_model_prt_basis || !node)
	{
		rasterizer_model_prt_constants_off();
		return;
	}
	position[0] = node->position.x, position[1] = node->position.y, position[2] = node->position.z;
	if (!h2_lighting_prt_object_sh(global_structure_bsp_index, position, sh))
	{
		/* (Halo 2's own default with no samples: a white light straight down) */
		int c;

		memset(sh, 0, sizeof(sh));
		for (c = 0; c < 3; c++)
			sh[c][0] = 0.886f, sh[c][2] = 1.023f;
	}
	count = h2_lighting_prt_cluster_constants(sh, node, rasterizer_model_prt_basis, rasterizer_model_prt_basis_count, 1.0f, clusters, 128);
	if (count <= 0)
	{
		rasterizer_model_prt_constants_off();
		return;
	}
	D3DDevice_SetPrtConstants(&clusters[0][0], (DWORD)count);
	/* (the model's palette of baked vertex colours after its basis: Halo
	2's va_color, the vertex shader adds the vertex's) */
	{
		float const *b = rasterizer_model_prt_basis;
		long order = (long)b[0], nc = (long)b[1], pca = (long)b[2], palette = (long)b[3];
		long at = 4 + nc * (pca + 1) * order * order * 3;

		if (palette > 0 && palette <= 256 && at + 3 * palette <= rasterizer_model_prt_basis_count)
			D3DDevice_SetPrtPalette(b + at, (DWORD)palette);
		else
			D3DDevice_SetPrtPalette(NULL, 0);
	}
	constants[0] = gain;
	constants[1] = constants[2] = 0.0f;
	constants[3] = 1.0f;
	D3DDevice_SetVertexShaderConstant(50 - 96, constants, 1);
	rasterizer_model_prt_on = TRUE;
	if (HALO_ENV_ONCE("HALO_H2_DEBUG_PRT"))
	{
		static long logged = 0;

		if (logged++ < 40)
		{
			platform_log("rasterizer: PRT model %lx at %.1f %.1f %.1f: L00 %.2f %.2f %.2f, %ld clusters, mean 0 %.2f %.2f %.2f",
				(unsigned long)parameters->unique_identifier, position[0], position[1], position[2], sh[0][0], sh[1][0], sh[2][0],
				count / 4, clusters[0][0], clusters[0][1], clusters[0][2]);
			platform_log("rasterizer: PRT sh red %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f; node fwd %.2f %.2f %.2f left %.2f %.2f %.2f up %.2f %.2f %.2f scale %.2f; cluster 0: red pca %.2f %.2f %.2f %.2f",
				sh[0][0], sh[0][1], sh[0][2], sh[0][3], sh[0][4], sh[0][5], sh[0][6], sh[0][7], sh[0][8],
				node->forward.i, node->forward.j, node->forward.k, node->left.i, node->left.j, node->left.k, node->up.i, node->up.j, node->up.k, node->scale,
				clusters[1][0], clusters[1][1], clusters[1][2], clusters[1][3]);
		}
	}
}

/* (port, h2/render-accuracy) a placed Halo 2 scenery's part lit by its
vertices' baked light, as Halo 2's lightmap_pervertex pass lights it
(port/linux/game/h2_lighting.c's notes): each vertex's colour, from the
level's lightmap buckets, in an extra stream (register 13, stream 14 -
halo_d3d_stream_attribute; the decals' colour stream is 15) as twice the
light - this engine's model light, Halo 2's 2 L - in place of the ambient
and distant lights, whose constants are cleared for the part, its point
lights still added (nv2a_vsh.c, c[50].z the switch, .x the colour's gain,
.y the point lights'). Halo 2's relief term (its lightmap pass's
|I|(N.I - Iz)) and specular take the object's mean baked light, which
object_lights.c gives it. The desktop's GL renderer only; HALO_H2_BAKED_
OBJECTS=0: the object's light as it was */
#if !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
enum
{
	BAKED_STREAM = 14,
	BAKED_REGISTER = 13,
	BAKED_MAXIMUM_VERTICES = 65536
};
static D3DVertexBuffer *baked_buffer;
static float (*baked_light)[4];
static boolean baked_on;
void *halo_d3d_contiguous_alloc(unsigned long size);
void halo_d3d_stream_attribute(long reg, long stream);
#endif

boolean rasterizer_model_baked_part_begin(
	struct model const *model,
	long object_index,
	short geometry_index,
	short part_index,
	long vertex_count,
	long flags)
{
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
	(void)model, (void)object_index, (void)geometry_index, (void)part_index, (void)vertex_count, (void)flags;
	return FALSE;
#else
	static float gain = -1.0f;
	struct tag_block const *block = (struct tag_block const *)&model->unused2[3];
	struct render_lighting lighting;
	float constants[4];
	short light_index;

	(void)flags;
	if (gain < 0.0f)
		gain = getenv("HALO_H2_BAKED_GAIN") ? (float)atof(getenv("HALO_H2_BAKED_GAIN")) : 2.0f;
	if (!local_parameters || block->count < 8 || !block->address || vertex_count <= 0 || vertex_count > BAKED_MAXIMUM_VERTICES ||
		(model->flags & 0x40000000UL) || local_parameters->effect.type != _render_model_effect_type_none ||
		!h2_lighting_baked_objects())
	{
		return FALSE;
	}
	if (!baked_buffer)
	{
		baked_light = (float (*)[4])halo_d3d_contiguous_alloc(BAKED_MAXIMUM_VERTICES * sizeof(baked_light[0]));
		baked_buffer = baked_light ? (D3DVertexBuffer *)malloc(sizeof(D3DVertexBuffer)) : NULL;
		if (!baked_buffer)
			return FALSE;
		memset(baked_buffer, 0, sizeof(*baked_buffer));
		baked_buffer->Common = 1;
		baked_buffer->Data = (unsigned long)baked_light;
		baked_buffer->Lock = 0;
		IDirect3DVertexBuffer8_Register(baked_buffer, NULL);
	}
	if (!h2_lighting_baked_part(object_index, global_structure_bsp_index, (void const *)block->address, block->count,
		geometry_index, part_index, vertex_count, baked_light, 1.0f))
	{
		return FALSE;
	}
	/* (the part's ambient and distant lights out of its vertex light: the
	baked light stands for them; the point lights kept) */
	lighting = local_parameters->lighting;
	lighting.ambient_color.red = lighting.ambient_color.green = lighting.ambient_color.blue = 0.0f;
	for (light_index = 0; light_index < MAXIMUM_RENDERED_DISTANT_LIGHTS; light_index++)
	{
		lighting.distant_lights[light_index].color.red = 0.0f;
		lighting.distant_lights[light_index].color.green = 0.0f;
		lighting.distant_lights[light_index].color.blue = 0.0f;
	}
	rasterizer_set_model_lighting(&lighting);
	IDirect3DDevice8_SetStreamSource(global_d3d_device, BAKED_STREAM, baked_buffer, sizeof(baked_light[0]));
	halo_d3d_stream_attribute(BAKED_REGISTER, BAKED_STREAM);
	constants[0] = gain;
	constants[1] = 1.0f;
	constants[2] = 1.0f;
	constants[3] = 0.0f;
	D3DDevice_SetVertexShaderConstant(50 - 96, constants, 1);
	baked_on = TRUE;
	return TRUE;
#endif
}

void rasterizer_model_baked_part_end(
	void)
{
#if !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
	float constants[4];

	if (!baked_on)
		return;
	memset(constants, 0, sizeof(constants));
	D3DDevice_SetVertexShaderConstant(50 - 96, constants, 1);
	halo_d3d_stream_attribute(-1, 0);
	IDirect3DDevice8_SetStreamSource(global_d3d_device, BAKED_STREAM, NULL, 0);
	if (local_parameters)
		rasterizer_set_model_lighting(&local_parameters->lighting);
	baked_on = FALSE;
#endif
}
#endif

void _rasterizer_model_begin(
	struct rasterizer_model_begin_parameters const *parameters,
	boolean do_not_change_z_stencil_states)
{
	unsigned long skinning_work;
	unsigned long lighting_work;
	real camera_plane_distance;

	if (rasterizer_debug_options.draw_models)
	{
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			587,
			parameters);
		if (TEST_FLAG(
				parameters->geometry_flags,
				_rasterizer_geometry_first_person_bit) &&
			!do_not_change_z_stencil_states)
		{
			rasterizer_set_stencil_mode(RASTERIZER_STENCIL_MODE_WRITE);
			rasterizer_set_frustum_z(
				rasterizer_globals.first_person_weapon_near_clip_distance,
				rasterizer_globals.first_person_weapon_far_clip_distance);
		}

		local_parameters = parameters;
		local_parameters_queued_flag = FALSE;
#ifdef HALO_LINUX
		first_person_held_from = NULL;
		local_model_constants_valid = FALSE;
		local_model_fog_valid = FALSE;
		local_model_phase_valid = FALSE;
		local_part_state_valid = FALSE;
#endif
		local_do_not_change_z_stencil_states =
			do_not_change_z_stencil_states;

		if (rasterizer_debug_options.active_camouflage &&
			global_window_parameters.rasterizer_target == 0 &&
			parameters->effect.type == _render_model_effect_type_active_camouflage &&
			parameters->effect.intensity > 0.0f)
		{
			local_model_effect_type =
				_render_model_effect_type_active_camouflage;
		}
		else if (parameters->effect.type ==
			_render_model_effect_type_modifier)
		{
			local_model_effect_type =
				_render_model_effect_type_modifier;
		}
		else
		{
			skinning_work = rasterizer_frame_statistics.skinning_work;
			rasterizer_set_model_skinning(&parameters->skinning);
			skinning_work =
				rasterizer_frame_statistics.skinning_work - skinning_work;
			lighting_work = rasterizer_frame_statistics.lighting_work;
#ifdef HALO_LINUX
			/* (port) a shrunk model's normals are as short as its nodes:
			its lights long enough for that - a Halo 2 cinematic's ships,
			models shrunk by their animations, were black */
			{
				extern real rasterizer_model_normal_scale;
				extern boolean h2_scripts_level(void);

				rasterizer_model_normal_scale = h2_scripts_level() && parameters->skinning.node_matrix_count > 0 &&
					parameters->skinning.node_matrices ? ((real_matrix4x3 const *)parameters->skinning.node_matrices)[0].scale : 1.0f;
			}
#endif
			rasterizer_set_model_lighting(&parameters->lighting);
			rasterizer_frame_statistics.skinning_work_accumulated +=
				skinning_work;
			rasterizer_frame_statistics.lighting_work_accumulated +=
				rasterizer_frame_statistics.lighting_work - lighting_work;
			local_model_effect_type = _render_model_effect_type_none;
		}

#ifdef HALO_LINUX
		rasterizer_model_prt_constants(parameters);
#endif
		camera_plane_distance =
			global_window_parameters.camera.position.x *
				global_window_parameters.fog.plane.n.i +
			global_window_parameters.camera.position.y *
				global_window_parameters.fog.plane.n.j +
			global_window_parameters.camera.position.z *
				global_window_parameters.fog.plane.n.k -
			global_window_parameters.fog.plane.d;
		local_planar_fog_flag =
			global_window_parameters.fog.planar_mode &&
			!TEST_FLAG(
				parameters->geometry_flags,
				_rasterizer_geometry_no_fog_bit) &&
			(!TEST_FLAG(
				parameters->geometry_flags,
				_rasterizer_geometry_atmospheric_fog_but_no_planar_fog_bit) ||
			camera_plane_distance < 0.0f);

		if (!local_sky_flag &&
			rasterizer_environment_fog_screen_model_begin(parameters))
		{
			local_environment_fog_screen_flag = TRUE;
		}
		else
		{
			local_environment_fog_screen_flag = FALSE;
		}

		if (rasterizer_debug_options.statistics_mode ==
			_rasterizer_statistics_mode_enabled)
		{
			rasterizer_frame_statistics.model_count++;
		}
	}

	return;
}

/* ---------- private code */

/* (port) the diffuse stage's output - base x the vertex's light (+ the
reflection): as it is, or, for a Halo 2 PRT model, doubled: its pass
(H2EK shaders\shader_passes\prt\prt_scarab) draws OUT_SCALE_BY_2(D0 x
base) with D0 the clamped vertex light, so a lit surface reaches twice its
map; the vertex light alone, clamped, cannot (the Scarab's deck half its
real brightness, h2_lighting.c's PRT notes) */
#if defined(HALO_LINUX) && !defined(HALO_VITA) && !defined(HALO_GXM_NULL)
#define RASTERIZER_MODEL_DIFFUSE_OUTPUT (rasterizer_model_prt_on ? PS_COMBINEROUTPUT_SHIFTLEFT_1 : PS_COMBINEROUTPUT_IDENTITY)
#else
/* (the Vita's GXM programs carry no PRT vertex lighting - a PRT model
takes the even lighting of its environment there, already Halo 2's
colours times 2 (h2_lighting_sh_to_lighting) - so its pixel pass stays) */
#define RASTERIZER_MODEL_DIFFUSE_OUTPUT PS_COMBINEROUTPUT_IDENTITY
#endif

static void set_environment_shader_pixel_shader(
	pixel32 detail_color,
	short detail_function,
	short detail_mask,
	pixel32 base_color,
	pixel32 fog_color,
	pixel32 fog_error_color,
	pixel32 atmospheric_fog_color,
	boolean double_diffuse_intensity,
	boolean true_atmospheric_fog)
{
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
		106,
		detail_function>=0 && detail_function<NUMBER_OF_SHADER_MODEL_DETAIL_FUNCTIONS);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
		107,
		detail_mask>=0 && detail_mask<NUMBER_OF_SHADER_MODEL_DETAIL_MASKS);

#ifdef HALO_LINUX
	/* (port) the whole pixel shader set again (local_pixel_shader_dirty_flag,
	below) starts from a cleared definition. pixel_shader is the rasterizer's
	one shared definition (rasterizer_xbox.h): this shader sets the eight
	combiners' colour halves and the first three alpha halves, and
	rasterizer_set_pixel_shader writes all eight, so the alpha halves of
	stages 3 to 7 (and the constants it leaves) were whatever the last
	other user had left there. The menus' widget bitmaps are drawn with the
	Xbox interface's plasma (ui_widget.c draw_bitmap_in_rect: the dynamic
	screen geometry's min blend of two maps, rasterizer_xbox_dynavobgeom.c),
	which fills alpha stages 3, 4 and 6; with Halo 3 CUSTOMIZATION's last
	row, VIBRATION, focused, the frame's widgets left those there for the
	next frame's models, whose stages 3 to 6 then ran them over the alpha
	the colour stages read: the preview's Spartan lost its visor's
	reflection and its shading, and a program of its own was compiled for
	it (Ben 10 and xal, insider.17).
	Cleared, they are the zeros every other frame drew with */
	if (local_pixel_shader_dirty_flag)
	{
		memset(&pixel_shader, 0, sizeof(pixel_shader));
	}
#endif

	{
		unsigned long detail_mask_alpha_inputs[
			NUMBER_OF_SHADER_MODEL_DETAIL_MASKS] =
			{
				PS_REGISTER_ONE,
				PS_REGISTER_R1 | PS_INPUTMAPPING_UNSIGNED_INVERT,
				PS_REGISTER_R1,
				PS_REGISTER_R0 | PS_CHANNEL_ALPHA |
					PS_INPUTMAPPING_UNSIGNED_INVERT,
				PS_REGISTER_R0 | PS_CHANNEL_ALPHA,
				PS_REGISTER_T1 | PS_CHANNEL_ALPHA |
					PS_INPUTMAPPING_UNSIGNED_INVERT,
				PS_REGISTER_T1 | PS_CHANNEL_ALPHA,
				PS_REGISTER_T2 | PS_CHANNEL_ALPHA |
					PS_INPUTMAPPING_UNSIGNED_INVERT,
				PS_REGISTER_T2 | PS_CHANNEL_ALPHA,
			};
		unsigned long detail_function_alpha_inputs[
			NUMBER_OF_SHADER_MODEL_DETAIL_FUNCTIONS] =
			{
				PS_REGISTER_ONE_HALF,
				PS_REGISTER_ONE,
				PS_REGISTER_ONE_HALF,
			};

		pixel_shader.constant_0[2] = base_color;
		pixel_shader.constant_0[1] = detail_color;
		pixel_shader.rgb_inputs[3] = PS_COMBINERINPUTS(
			detail_mask_alpha_inputs[detail_mask] ^
				PS_INPUTMAPPING_UNSIGNED_INVERT,
			detail_function_alpha_inputs[detail_function],
			detail_mask_alpha_inputs[detail_mask],
			PS_REGISTER_T1);
	}

	if (double_diffuse_intensity)
	{
		unsigned long detail_function_rgb_inputs[
			NUMBER_OF_SHADER_MODEL_DETAIL_FUNCTIONS] =
			{
				PS_COMBINERINPUTS(
					PS_REGISTER_R0,
					PS_REGISTER_T1,
					PS_REGISTER_R0,
					PS_REGISTER_T1),
				PS_COMBINERINPUTS(
					PS_REGISTER_R0,
					PS_REGISTER_T1,
					PS_REGISTER_ZERO,
					PS_REGISTER_ZERO),
				PS_COMBINERINPUTS(
					PS_REGISTER_R0,
					PS_REGISTER_ONE,
					PS_REGISTER_T1 | PS_INPUTMAPPING_EXPAND_NORMAL,
					PS_REGISTER_ONE),
			};

		pixel_shader.rgb_inputs[6] = PS_COMBINERINPUTS(
			PS_REGISTER_T0,
			PS_REGISTER_V0,
			PS_REGISTER_T3,
			PS_REGISTER_R1 | PS_CHANNEL_ALPHA);
		pixel_shader.rgb_outputs[6] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_R0,
			RASTERIZER_MODEL_DIFFUSE_OUTPUT);
		pixel_shader.rgb_inputs[7] =
			detail_function_rgb_inputs[detail_function];
		pixel_shader.rgb_outputs[7] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_R0,
			PS_COMBINEROUTPUT_IDENTITY);
	}
	else
	{
		unsigned long detail_function_rgb_inputs[
			NUMBER_OF_SHADER_MODEL_DETAIL_FUNCTIONS] =
			{
				PS_COMBINERINPUTS(
					PS_REGISTER_T0,
					PS_REGISTER_T1,
					PS_REGISTER_T0,
					PS_REGISTER_T1),
				PS_COMBINERINPUTS(
					PS_REGISTER_T0,
					PS_REGISTER_T1,
					PS_REGISTER_ZERO,
					PS_REGISTER_ZERO),
				PS_COMBINERINPUTS(
					PS_REGISTER_T0,
					PS_REGISTER_ONE,
					PS_REGISTER_T1 | PS_INPUTMAPPING_EXPAND_NORMAL,
					PS_REGISTER_ONE),
			};

		pixel_shader.rgb_inputs[6] =
			detail_function_rgb_inputs[detail_function];
		pixel_shader.rgb_outputs[6] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_T0,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_inputs[7] = PS_COMBINERINPUTS(
			PS_REGISTER_T0,
			PS_REGISTER_V0,
			PS_REGISTER_T3,
			PS_REGISTER_R1 | PS_CHANNEL_ALPHA);
		pixel_shader.rgb_outputs[7] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_R0,
			RASTERIZER_MODEL_DIFFUSE_OUTPUT);
	}

	if (true_atmospheric_fog)
	{
		pixel_shader.final_combiner_inputs_abcd = PS_COMBINERINPUTS(
			PS_REGISTER_FOG | PS_CHANNEL_ALPHA |
				PS_INPUTMAPPING_UNSIGNED_INVERT,
			PS_REGISTER_R0,
			PS_REGISTER_FOG,
			PS_REGISTER_ZERO);
		pixel_shader.final_combiner_inputs_efg = PS_COMBINERINPUTS(
			PS_REGISTER_ZERO,
			PS_REGISTER_ZERO,
			PS_REGISTER_T0 | PS_CHANNEL_ALPHA,
			0);
	}
	else
	{
		pixel_shader.constant_0[5] = fog_error_color;
		pixel_shader.constant_1[5] = atmospheric_fog_color;
		pixel_shader.final_combiner_constant_0 = fog_color;
		pixel_shader.final_combiner_constant_1 = atmospheric_fog_color;
		pixel_shader.final_combiner_inputs_abcd = PS_COMBINERINPUTS(
			PS_REGISTER_V0 | PS_CHANNEL_ALPHA |
				PS_INPUTMAPPING_UNSIGNED_INVERT,
			PS_REGISTER_EF_PROD,
			PS_REGISTER_C0,
			PS_REGISTER_R1);
		pixel_shader.final_combiner_inputs_efg = PS_COMBINERINPUTS(
			PS_REGISTER_R0,
			PS_REGISTER_C0 | PS_CHANNEL_ALPHA,
			PS_REGISTER_T0 | PS_CHANNEL_ALPHA,
			0);
	}

	if (local_pixel_shader_dirty_flag)
	{
		pixel_shader.texture_modes = PS_TEXTUREMODES(
			PS_TEXTUREMODES_PROJECT2D,
			PS_TEXTUREMODES_PROJECT2D,
			PS_TEXTUREMODES_PROJECT2D,
			PS_TEXTUREMODES_CUBEMAP);
		pixel_shader.combiner_count = PS_COMBINERCOUNT(
			8,
			PS_COMBINERCOUNT_UNIQUE_C0 | PS_COMBINERCOUNT_UNIQUE_C1);
		pixel_shader.constant_0[0] = 0x00FF0000;
		pixel_shader.constant_1[0] = 0x0000FF00;
		pixel_shader.alpha_inputs[0] = PS_COMBINERINPUTS(
			PS_REGISTER_T2,
			PS_REGISTER_ONE,
			PS_REGISTER_ZERO,
			PS_REGISTER_ZERO);
		pixel_shader.alpha_outputs[0] = PS_COMBINEROUTPUTS(
			PS_REGISTER_R0,
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_inputs[0] = PS_COMBINERINPUTS(
			PS_REGISTER_T2,
			PS_REGISTER_C1,
			PS_REGISTER_T2,
			PS_REGISTER_C0);
		pixel_shader.rgb_outputs[0] = PS_COMBINEROUTPUTS(
			PS_REGISTER_R0,
			PS_REGISTER_R1,
			PS_REGISTER_DISCARD,
			PS_COMBINEROUTPUT_AB_DOT_PRODUCT |
				PS_COMBINEROUTPUT_CD_DOT_PRODUCT);
		pixel_shader.alpha_inputs[1] = PS_COMBINERINPUTS(
			PS_REGISTER_R0 | PS_CHANNEL_ALPHA,
			PS_REGISTER_ONE,
			PS_REGISTER_ZERO,
			PS_REGISTER_ZERO);
		pixel_shader.alpha_outputs[1] = PS_COMBINEROUTPUTS(
			PS_REGISTER_T1,
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_inputs[1] = PS_COMBINERINPUTS(
			PS_REGISTER_V0,
			PS_REGISTER_ONE,
			PS_REGISTER_R0,
			PS_REGISTER_C0);
		pixel_shader.rgb_outputs[1] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_V0,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.alpha_inputs[2] = PS_COMBINERINPUTS(
			PS_REGISTER_R0,
			PS_REGISTER_ONE,
			PS_REGISTER_R1,
			PS_REGISTER_V1 | PS_CHANNEL_ALPHA);
		pixel_shader.alpha_outputs[2] = PS_COMBINEROUTPUTS(
			PS_REGISTER_R0,
			PS_REGISTER_R1,
			PS_REGISTER_DISCARD,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_inputs[2] = PS_COMBINERINPUTS(
			PS_REGISTER_R0 | PS_CHANNEL_ALPHA |
				PS_INPUTMAPPING_UNSIGNED_INVERT,
			PS_REGISTER_ONE,
			PS_REGISTER_R0 | PS_CHANNEL_ALPHA,
			PS_REGISTER_C0);
		pixel_shader.rgb_outputs[2] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_R0,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_outputs[3] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_T1,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_inputs[4] = PS_COMBINERINPUTS(
			PS_REGISTER_T3,
			PS_REGISTER_V1,
			PS_REGISTER_V0,
			PS_REGISTER_R0);
		pixel_shader.rgb_outputs[4] = PS_COMBINEROUTPUTS(
			PS_REGISTER_T3,
			PS_REGISTER_V0,
			PS_REGISTER_DISCARD,
			PS_COMBINEROUTPUT_IDENTITY);
		pixel_shader.rgb_inputs[5] = PS_COMBINERINPUTS(
			PS_REGISTER_C1,
			PS_REGISTER_ONE,
			PS_REGISTER_V0 | PS_CHANNEL_ALPHA,
			PS_REGISTER_C0 | PS_INPUTMAPPING_SIGNED_NEGATE);
		pixel_shader.rgb_outputs[5] = PS_COMBINEROUTPUTS(
			PS_REGISTER_DISCARD,
			PS_REGISTER_DISCARD,
			PS_REGISTER_R1,
			PS_COMBINEROUTPUT_IDENTITY);
		rasterizer_set_pixel_shader(&pixel_shader);
		local_pixel_shader_dirty_flag = FALSE;
	}
	else
	{
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSCONSTANT0_1,
			pixel_shader.constant_0[1]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSCONSTANT0_2,
			pixel_shader.constant_0[2]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSCONSTANT0_5,
			pixel_shader.constant_0[5]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSCONSTANT1_5,
			pixel_shader.constant_1[5]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBINPUTS3,
			pixel_shader.rgb_inputs[3]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBINPUTS6,
			pixel_shader.rgb_inputs[6]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBOUTPUTS6,
			pixel_shader.rgb_outputs[6]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBINPUTS7,
			pixel_shader.rgb_inputs[7]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBOUTPUTS7,
			pixel_shader.rgb_outputs[7]);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSFINALCOMBINERCONSTANT0,
			pixel_shader.final_combiner_constant_0);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSFINALCOMBINERCONSTANT1,
			pixel_shader.final_combiner_constant_1);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSFINALCOMBINERINPUTSABCD,
			pixel_shader.final_combiner_inputs_abcd);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSFINALCOMBINERINPUTSEFG,
			pixel_shader.final_combiner_inputs_efg);

		if (rasterizer_debug_options.statistics_mode ==
			_rasterizer_statistics_mode_enabled)
		{
			rasterizer_frame_statistics.pushbuffer_words += 44;
		}
	}

	return;
}

void rasterizer_model_draw_environment_shader(
	struct shader *shader,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index)
{
	struct shader_environment_definition *shader_environment;
	real_vector3d camera_to_model;
	real vertex_constants[3][4];
	real specular_constants[2][4];
	real perpendicular_brightness;
	real_rgb_color perpendicular_color;
	real parallel_brightness;
	real_rgb_color parallel_color;
	real detail_map_scale;
	pixel32 cc0_pixel;
	pixel32 cc1_pixel;
	pixel32 cc0_error_pixel;
	short vertex_shader_permutation;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
		245,
		global_d3d_device);

	if (rasterizer_debug_options.draw_models)
	{
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			251,
			local_parameters);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			252,
			shader);

		shader_environment = (struct shader_environment_definition *)
			shader_get_and_verify_type(shader, _shader_type_environment);

		camera_to_model.i = local_parameters->centroid.x -
			global_window_parameters.camera.position.x;
		camera_to_model.j = local_parameters->centroid.y -
			global_window_parameters.camera.position.y;
		camera_to_model.k = local_parameters->centroid.z -
			global_window_parameters.camera.position.z;

		if (TEST_FLAG(
				local_parameters->geometry_flags,
				_rasterizer_geometry_no_zbuffer_bit))
		{
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZENABLE,
				FALSE);
		}
		else
		{
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZENABLE,
				TRUE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZWRITEENABLE,
				TRUE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZFUNC,
				D3DCMP_LESSEQUAL);
		}

		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ZBIAS,
			0);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_CULLMODE,
			RASTERIZER_MODEL_CULL(D3DCULL_CCW));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_COLORWRITEENABLE,
			D3DCOLORWRITEENABLE_RED |
			D3DCOLORWRITEENABLE_GREEN |
			D3DCOLORWRITEENABLE_BLUE);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ALPHABLENDENABLE,
			FALSE);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_SRCBLEND,
			D3DBLEND_SRCALPHA);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_DESTBLEND,
			D3DBLEND_INVSRCALPHA);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_BLENDOP,
			D3DBLENDOP_ADD);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ALPHATESTENABLE,
			TEST_FLAG(
				shader_environment->environment.flags,
				_shader_environment_alpha_tested_bit));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ALPHAREF,
			0x7F);

		rasterizer_set_texture(
			0,
			0,
			1,
			shader_environment->environment.diffuse.base_map.index,
			shader_permutation_index);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

		rasterizer_set_texture(
			1,
			0,
			2,
			shader_environment->environment.diffuse.primary_detail_map.index,
			shader_permutation_index);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 1, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

		rasterizer_set_texture(
			2,
			0,
			1,
			TEST_FLAG(
				shader_environment->environment.flags,
				_shader_environment_alpha_tested_bit) ?
				shader_environment->environment.diffuse.bump_map.index :
				NONE,
			shader_permutation_index);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 2, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 2, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 2, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 2, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 2, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

		rasterizer_set_texture(
			3,
			2,
			0,
			shader_environment->environment.reflection.cube_map.index,
			shader_permutation_index);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 3, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 3, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 3, D3DTSS_ADDRESSW, D3DTADDRESS_CLAMP);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 3, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 3, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(
			global_d3d_device, 3, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

		if (!TEST_FLAG(
				shader_environment->environment.flags,
				_shader_environment_true_atmospheric_fog_bit))
		{
			if (local_planar_fog_flag)
			{
				vertex_shader_permutation =
					_model_vertex_shader_permutation_planar_fog;
			}
			else if (local_parameters->lighting.point_light_count > 0)
			{
				vertex_shader_permutation =
					_model_vertex_shader_permutation_lights;
			}
			else if (shader_environment->environment.reflection.cube_map.index ==
					NONE &&
				local_parameters->skinning.node_matrix_count <= 1)
			{
				vertex_shader_permutation =
					_model_vertex_shader_permutation_reflection_one_node;
			}
			else
			{
				vertex_shader_permutation =
					_model_vertex_shader_permutation_reflection;
			}
		}
		else
		{
			vertex_shader_permutation =
				_model_vertex_shader_permutation_reflection;
		}

		rasterizer_set_vertex_shader_permutation(
			_rasterizer_vertex_shader_model,
			vertex_buffer ?
				vertex_buffer->type :
				rasterizer_dynamic_vertices_get_type(
					dynamic_vertex_buffer_index),
			vertex_shader_permutation);

		if (rasterizer_debug_options.statistics_mode >=
			_rasterizer_statistics_mode_summary)
		{
			rasterizer_frame_statistics.vertices_by_permutation[
				vertex_shader_permutation] += vertex_buffer->count;
		}

		perpendicular_brightness =
			shader_environment->environment.reflection.view_perpendicular_brightness *
			local_parameters->lighting.reflection_tint_color.alpha;
		perpendicular_color.red =
			shader_environment->environment.specular.view_perpendicular_color.red *
			local_parameters->lighting.reflection_tint_color.red;
		perpendicular_color.green =
			shader_environment->environment.specular.view_perpendicular_color.green *
			local_parameters->lighting.reflection_tint_color.green;
		perpendicular_color.blue =
			shader_environment->environment.specular.view_perpendicular_color.blue *
			local_parameters->lighting.reflection_tint_color.blue;
		parallel_brightness =
			shader_environment->environment.reflection.view_parallel_brightness *
			local_parameters->lighting.reflection_tint_color.alpha;
		parallel_color.red =
			shader_environment->environment.specular.view_parallel_color.red *
			local_parameters->lighting.reflection_tint_color.red;
		parallel_color.green =
			shader_environment->environment.specular.view_parallel_color.green *
			local_parameters->lighting.reflection_tint_color.green;
		parallel_color.blue =
			shader_environment->environment.specular.view_parallel_color.blue *
			local_parameters->lighting.reflection_tint_color.blue;

		detail_map_scale =
			shader_environment->environment.diffuse.primary_detail_map_scale;
		vertex_constants[0][0] = detail_map_scale;
		vertex_constants[0][1] = detail_map_scale;
		vertex_constants[0][2] = 1.0f;
		vertex_constants[0][3] = 1.0f;
		vertex_constants[1][0] = local_parameters->base_map_scale.i;
		vertex_constants[1][1] = 0.0f;
		vertex_constants[1][2] = 0.0f;
		vertex_constants[1][3] = 0.0f;
		vertex_constants[2][0] = 0.0f;
		vertex_constants[2][1] = local_parameters->base_map_scale.j;
		vertex_constants[2][2] = 0.0f;
		vertex_constants[2][3] = 0.0f;
		specular_constants[0][0] =
			perpendicular_color.red - parallel_color.red;
		specular_constants[0][1] =
			perpendicular_color.green - parallel_color.green;
		specular_constants[0][2] =
			perpendicular_color.blue - parallel_color.blue;
		specular_constants[0][3] =
			perpendicular_brightness - parallel_brightness;
		specular_constants[1][0] = parallel_color.red;
		specular_constants[1][1] = parallel_color.green;
		specular_constants[1][2] = parallel_color.blue;
		specular_constants[1][3] = parallel_brightness;
		IDirect3DDevice8_SetVertexShaderConstant(
			global_d3d_device,
			-84,
			vertex_constants,
			3);
		IDirect3DDevice8_SetVertexShaderConstant(
			global_d3d_device,
			-81,
			specular_constants,
			2);

		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			436,
			global_window_parameters.fog.atmospheric_maximum_distance>global_window_parameters.fog.atmospheric_minimum_distance);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			437,
			global_window_parameters.fog.atmospheric_maximum_distance>0.0f);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			438,
			global_window_parameters.fog.planar_maximum_distance>0.0f);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			439,
			global_window_parameters.fog.planar_maximum_depth>0.0f);

		if (rasterizer_debug_options.fog &&
			!TEST_FLAG(
				local_parameters->geometry_flags,
				_rasterizer_geometry_no_fog_bit))
		{
			real planar_fog_fraction;
			real fog_density;
			real_argb_color cc0;
			real_rgb_color cc1;
			real_argb_color cc0_error;

			planar_fog_fraction = PIN(
				(global_window_parameters.camera.position.x *
					global_window_parameters.fog.plane.n.i +
				global_window_parameters.camera.position.y *
					global_window_parameters.fog.plane.n.j +
				global_window_parameters.camera.position.z *
					global_window_parameters.fog.plane.n.k -
				global_window_parameters.fog.plane.d) /
				global_window_parameters.fog.atmospheric_maximum_distance,
				0.0f,
				1.0f);
			fog_density = PIN(
				(camera_to_model.i *
					global_window_parameters.camera.forward.i +
				camera_to_model.j *
					global_window_parameters.camera.forward.j +
				camera_to_model.k *
					global_window_parameters.camera.forward.k -
				global_window_parameters.fog.atmospheric_minimum_distance) /
				(global_window_parameters.fog.atmospheric_maximum_distance -
				global_window_parameters.fog.atmospheric_minimum_distance),
				0.0f,
				1.0f) *
				global_window_parameters.fog.atmospheric_maximum_density;

			if (TEST_FLAG(
					global_window_parameters.fog.fog_definition_flags,
					_fog_definition_atmosphere_dominant_bit))
			{
				planar_fog_fraction = 1.0f;
			}

			cc0.alpha = 1.0f - fog_density;
			cc0.red = global_window_parameters.fog.planar_color.red -
				fog_density *
				(global_window_parameters.fog.planar_color.red *
					planar_fog_fraction +
				global_window_parameters.fog.atmospheric_color.red *
					(1.0f - planar_fog_fraction));
			cc0.green = global_window_parameters.fog.planar_color.green -
				fog_density *
				(global_window_parameters.fog.planar_color.green *
					planar_fog_fraction +
				global_window_parameters.fog.atmospheric_color.green *
					(1.0f - planar_fog_fraction));
			cc0.blue = global_window_parameters.fog.planar_color.blue -
				fog_density *
				(global_window_parameters.fog.planar_color.blue *
					planar_fog_fraction +
				global_window_parameters.fog.atmospheric_color.blue *
					(1.0f - planar_fog_fraction));

			cc0_error.red = PIN(-cc0.red, 0.0f, 1.0f);
			cc0_error.green = PIN(-cc0.green, 0.0f, 1.0f);
			cc0_error.blue = PIN(-cc0.blue, 0.0f, 1.0f);

			cc0.red = PIN(cc0.red, 0.0f, 1.0f);
			cc0.green = PIN(cc0.green, 0.0f, 1.0f);
			cc0.blue = PIN(cc0.blue, 0.0f, 1.0f);

			cc1.red = global_window_parameters.fog.atmospheric_color.red *
				fog_density;
			cc1.green = global_window_parameters.fog.atmospheric_color.green *
				fog_density;
			cc1.blue = global_window_parameters.fog.atmospheric_color.blue *
				fog_density;

			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				478,
				cc0.red >=0.0f && cc0.red <=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				479,
				cc0.green>=0.0f && cc0.green<=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				480,
				cc0.blue >=0.0f && cc0.blue <=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				481,
				cc1.red >=0.0f && cc1.red <=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				482,
				cc1.green>=0.0f && cc1.green<=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				483,
				cc1.blue >=0.0f && cc1.blue <=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				484,
				cc0_error.red >=0.0f && cc0_error.red <=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				485,
				cc0_error.green>=0.0f && cc0_error.green<=1.0f);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				486,
				cc0_error.blue >=0.0f && cc0_error.blue <=1.0f);

			cc0_pixel = real_argb_color_to_pixel32(&cc0);
			cc0_error_pixel = real_rgb_color_to_pixel32(&cc0_error.rgb);
			cc1_pixel = real_rgb_color_to_pixel32(&cc1);
		}
		else
		{
			cc0_pixel = 0xFF000000;
			cc0_error_pixel = 0xFF000000;
			cc1_pixel = 0xFF000000;
		}

		set_environment_shader_pixel_shader(
			0,
			shader_environment->environment.diffuse.detail_map_function,
			_shader_detail_mask_none,
			0xFFFFFFFF,
			cc0_pixel,
			cc0_error_pixel,
			cc1_pixel,
			FALSE,
			(boolean)TEST_FLAG(
				shader_environment->environment.flags,
				_shader_environment_true_atmospheric_fog_bit));

		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_CULLMODE,
			RASTERIZER_MODEL_CULL(D3DCULL_CCW));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBINPUTS0,
			PS_COMBINERINPUTS(
				PS_REGISTER_T2,
				PS_REGISTER_C1,
				PS_REGISTER_T0 | PS_CHANNEL_ALPHA,
				PS_REGISTER_T1 | PS_CHANNEL_ALPHA));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBOUTPUTS0,
			PS_COMBINEROUTPUTS(
				PS_REGISTER_R0,
				PS_REGISTER_R1,
				PS_REGISTER_DISCARD,
				PS_COMBINEROUTPUT_AB_DOT_PRODUCT));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSFINALCOMBINERINPUTSEFG,
			PS_COMBINERINPUTS(
				PS_REGISTER_R0,
				PS_REGISTER_C0 | PS_CHANNEL_ALPHA,
				PS_REGISTER_T2 | PS_CHANNEL_ALPHA,
				0));

		rasterizer_draw(
			triangle_buffer,
			dynamic_triangle_buffer_index,
			0,
			triangle_count,
			vertex_buffer,
			dynamic_vertex_buffer_index);

		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBINPUTS0,
			PS_COMBINERINPUTS(
				PS_REGISTER_T2,
				PS_REGISTER_C1,
				PS_REGISTER_T2,
				PS_REGISTER_C0));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSRGBOUTPUTS0,
			PS_COMBINEROUTPUTS(
				PS_REGISTER_R0,
				PS_REGISTER_R1,
				PS_REGISTER_DISCARD,
				PS_COMBINEROUTPUT_AB_DOT_PRODUCT |
					PS_COMBINEROUTPUT_CD_DOT_PRODUCT));
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_PSFINALCOMBINERINPUTSEFG,
			PS_COMBINERINPUTS(
				PS_REGISTER_R0,
				PS_REGISTER_C0 | PS_CHANNEL_ALPHA,
				PS_REGISTER_T0 | PS_CHANNEL_ALPHA,
				0));

		if (rasterizer_debug_options.statistics_mode ==
			_rasterizer_statistics_mode_enabled)
		{
			rasterizer_frame_statistics.pushbuffer_words += 24;
			rasterizer_frame_statistics.model_draw_count++;
			rasterizer_frame_statistics.model_triangle_count += triangle_count;
			rasterizer_frame_statistics.model_vertex_count +=
				rasterizer_frame_statistics_count_static_vertices(
					triangle_buffer,
					vertex_buffer);
		}
	}

	return;
}

/* (port) Halo 2's plasma self-illumination over a model part just drawn
(the fusion coils: h2_materials_render.c). Its time is the object function
random_time's (0.3 to 0.5 by a 1 s wave): no object's function reaches here,
so every coil runs the same phase; their health colours are the whole ones */
static void rasterizer_model_h2_plasma_illum(
	struct shader_model_definition const *shader_model,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index)
{
	unsigned long colours[3];
	real wave = (real)sin(global_frame_parameters.game_time_sec * 6.2831853f);

	csmemcpy(colours, (unsigned char const *)shader_model + H2_MODEL_PLASMA_ILLUM_COLOUR_OFFSET, sizeof(colours));
	/* (a three-channel glow that flashes, 'H2TC': each channel its low colour
	half the period, its other the rest - Halo 2's function is periodic,
	its bounds -18 and 18 clamped to 0 and 1) */
	if (!csmemcmp((unsigned char const *)shader_model + H2_MODEL_PLASMA_ILLUM_MAGIC_OFFSET, "H2TC", 4))
	{
		real period;

		csmemcpy(&period, (unsigned char const *)shader_model + H2_MODEL_THREE_FLASH_PERIOD_OFFSET, sizeof(period));
		if (period > 0.0f && sin(global_frame_parameters.game_time_sec * 6.2831853f / period) > 0.0f)
			csmemcpy(colours, (unsigned char const *)shader_model + H2_MODEL_THREE_FLASH_HIGH_OFFSET, sizeof(colours));
		wave = 16.0f;
	}
	rasterizer_set_texture(0, 0, 1, shader_model->model.multipurpose_map.index, shader_permutation_index);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
	csmemset(&pixel_shader, 0, sizeof(pixel_shader));
	pixel_shader.texture_modes = PS_TEXTUREMODES(PS_TEXTUREMODES_PROJECT2D, PS_TEXTUREMODES_NONE,
		PS_TEXTUREMODES_NONE, PS_TEXTUREMODES_NONE);
	pixel_shader.combiner_count = PS_COMBINERCOUNT(1, 0);
	rasterizer_set_pixel_shader(&pixel_shader);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHATESTENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_BLENDOP, D3DBLENDOP_ADD);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_SRCBLEND, D3DBLEND_ONE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_DESTBLEND, D3DBLEND_ONE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZWRITEENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, 1);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_COLORWRITEENABLE,
		D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
	h2_material_model_plasma_illum_program(colours, 0.4f + 0.1f * wave);
	rasterizer_draw(
		triangle_buffer,
		dynamic_triangle_buffer_index,
		0,
		triangle_count,
		vertex_buffer,
		dynamic_vertex_buffer_index);
	h2_material_model_plasma_illum_program(NULL, 0.0f);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZWRITEENABLE, TRUE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, 0);
	local_pixel_shader_dirty_flag = TRUE;
#ifdef HALO_LINUX
	local_part_state_valid = FALSE;
	local_static_states_valid = FALSE;
#endif
}

/* (port) a Halo 2 material's per-pixel pass over a model part just drawn
(port/linux/game/h2_materials.h; the desktop's full tier): the bump map lit
by the model's lights as a 2x modulate of what was drawn, then the main
light's specular added - the device's own GLSL program for both
(h2_materials_custom_program). The states it sets are the part's next time
(the pixel shader and the part's states marked to be set again) */
static void rasterizer_model_h2_pass(
	struct shader_model_definition const *shader_model,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index)
{
	struct h2_model_material_extension const *extension = h2_material_model_extension_get(shader_model);
	struct render_lighting const *lighting = &local_parameters->lighting;
	static float uniforms[3][H2_MODEL_PASS_UNIFORMS][4];
	float directions[2][3], colors[2][3], ambient[3], camera[3];
	short light_count = lighting->distant_light_count > 2 ? 2 : lighting->distant_light_count;
	short light_index;
	int pass;
#ifdef HALO_LINUX
	unsigned long long pass_from = MODEL_PART_NOW();

	if (MODEL_PART_PROFILE_ON())
		h2_pass_profile_calls++;
#endif

	/* (a cinematic's lights: object_lights.c's mark) */
	{
		extern boolean h2_material_model_pass_cinematic, h2_material_model_pass_cinematic_hull;

		h2_material_model_pass_cinematic = lighting->shadow_color.blue == 1.0009765625f;
		h2_material_model_pass_cinematic_hull = lighting->shadow_color.green == 1.0009765625f;
	}
	for (light_index = 0; light_index < light_count; light_index++)
	{
		directions[light_index][0] = lighting->distant_lights[light_index].direction.i;
		directions[light_index][1] = lighting->distant_lights[light_index].direction.j;
		directions[light_index][2] = lighting->distant_lights[light_index].direction.k;
		colors[light_index][0] = lighting->distant_lights[light_index].color.red;
		colors[light_index][1] = lighting->distant_lights[light_index].color.green;
		colors[light_index][2] = lighting->distant_lights[light_index].color.blue;
	}
	ambient[0] = lighting->ambient_color.red;
	ambient[1] = lighting->ambient_color.green;
	ambient[2] = lighting->ambient_color.blue;
	camera[0] = global_window_parameters.camera.position.x;
	camera[1] = global_window_parameters.camera.position.y;
	camera[2] = global_window_parameters.camera.position.z;

	rasterizer_set_texture(0, 0, 1, shader_model->model.base_map.index, shader_permutation_index);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
#ifdef HALO_LINUX
	H2_PASS_ADD(4, pass_from);
#endif
	rasterizer_set_texture(1, 0, 3, (long)extension->bump_map, shader_permutation_index);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
#ifdef HALO_LINUX
	H2_PASS_ADD(5, pass_from);
#endif
	/* (the texture stages read: 2D maps on 0 and 1 - the program is the
	pass's own) */
	csmemset(&pixel_shader, 0, sizeof(pixel_shader));
	pixel_shader.texture_modes = PS_TEXTUREMODES(PS_TEXTUREMODES_PROJECT2D, PS_TEXTUREMODES_PROJECT2D,
		PS_TEXTUREMODES_NONE, PS_TEXTUREMODES_NONE);
	pixel_shader.combiner_count = PS_COMBINERCOUNT(1, 0);
	rasterizer_set_pixel_shader(&pixel_shader);
#ifdef HALO_LINUX
	H2_PASS_ADD(6, pass_from);
#endif
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHATESTENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_BLENDOP, D3DBLENDOP_ADD);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZWRITEENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, 1);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_COLORWRITEENABLE,
		D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
	/* (a multiplayer player's armour: Halo 2's secondary colour, the object's
	change colour D, over the map's green mask; ambient in its place: the
	pass's colour) */
	if ((extension->flags & _h2_model_material_secondary_bit) && shader_model->model.multipurpose_map.index != NONE)
	{
		float secondary[3];

		secondary[0] = local_parameters->animation.colors[3].red;
		secondary[1] = local_parameters->animation.colors[3].green;
		secondary[2] = local_parameters->animation.colors[3].blue;
		rasterizer_set_texture(0, 0, 1, shader_model->model.multipurpose_map.index, shader_permutation_index);
		IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_SRCBLEND, D3DBLEND_DESTCOLOR);
		IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_DESTBLEND, D3DBLEND_ZERO);
#ifdef HALO_LINUX
		H2_PASS_ADD(0, pass_from);
#endif
		h2_material_model_pass_program(extension, (float const (*)[3])directions, (float const (*)[3])colors,
			light_count, secondary, camera, _h2_model_pass_secondary, uniforms[2]);
#ifdef HALO_LINUX
		H2_PASS_ADD(1, pass_from);
#endif
		rasterizer_draw(
			triangle_buffer,
			dynamic_triangle_buffer_index,
			0,
			triangle_count,
			vertex_buffer,
			dynamic_vertex_buffer_index);
#ifdef HALO_LINUX
		H2_PASS_ADD(2, pass_from);
		if (MODEL_PART_PROFILE_ON())
			h2_pass_profile_draws++;
#endif
		rasterizer_set_texture(0, 0, 1, shader_model->model.base_map.index, shader_permutation_index);
	}
	for (pass = _h2_model_pass_relief; pass <= _h2_model_pass_specular; pass++)
	{
		/* (no specular: a shader whose specular type is none, or a black
		specular colour; first-person geometry: Halo 2's first-person
		implementation of its light pass) */
		int mode = pass;

		if (pass == _h2_model_pass_specular &&
			(!(extension->specular_color & 0xFFFFFF) || extension->specular_type == _h2_specular_type_none))
			break;
		if (pass == _h2_model_pass_specular &&
			TEST_FLAG(local_parameters->geometry_flags, _rasterizer_geometry_first_person_bit))
			mode = _h2_model_pass_specular_first_person;
		IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_SRCBLEND,
			pass == _h2_model_pass_relief ? D3DBLEND_DESTCOLOR : D3DBLEND_ONE);
		IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_DESTBLEND,
			pass == _h2_model_pass_relief ? D3DBLEND_SRCCOLOR : D3DBLEND_ONE);
		/* (HALO_H2_MODEL_DEBUG: the bump normals drawn as they are) */
		if (pass == _h2_model_pass_relief && HALO_ENV_ONCE("HALO_H2_MODEL_DEBUG"))
		{
			IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_SRCBLEND, D3DBLEND_ONE);
			IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_DESTBLEND, D3DBLEND_ZERO);
		}
#ifdef HALO_LINUX
		H2_PASS_ADD(0, pass_from);
#endif
		h2_material_model_pass_program(extension, (float const (*)[3])directions, (float const (*)[3])colors,
			light_count, ambient, camera, mode, uniforms[pass]);
#ifdef HALO_LINUX
		H2_PASS_ADD(1, pass_from);
#endif
		rasterizer_draw(
			triangle_buffer,
			dynamic_triangle_buffer_index,
			0,
			triangle_count,
			vertex_buffer,
			dynamic_vertex_buffer_index);
#ifdef HALO_LINUX
		H2_PASS_ADD(2, pass_from);
		if (MODEL_PART_PROFILE_ON())
			h2_pass_profile_draws++;
#endif
	}
	h2_material_model_pass_program(extension, NULL, NULL, 0, NULL, NULL, 0, NULL);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZWRITEENABLE, TRUE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, 0);
	local_pixel_shader_dirty_flag = TRUE;
#ifdef HALO_LINUX
	local_part_state_valid = FALSE;
	local_static_states_valid = FALSE;
	H2_PASS_ADD(3, pass_from);
#endif
}

/* (port) a visor in the player's own colour (player_cosmetics.h): Halo 2's
and Halo 3's visor materials show their base map's own gold under a reflection
too faint to tint, where Halo CE's visor takes the colour through its
reflection (above). Over the part just drawn, at equal depth: first the drawn
visor times what turns its baked hue into the colour (up to 2x a channel, its
own lighting, shine and reflection kept), then the lit part of the colour that
that cannot reach added. Before the material's own specular pass, which then
goes on top as it always does. Gold, or no choice, is never here */
/* (1 loses to the part in the menus' coarser depth range, 2 is enough there: 3 */
#define VISOR_PASS_ZBIAS 3
static void rasterizer_model_visor_pass(
	struct shader_model_definition const *shader_model,
	short shader_permutation_index,
	real_rgb_color const *tint,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index)
{
	struct h2_model_material_extension const *extension = h2_material_model_extension_get(shader_model);
	struct render_lighting const *lighting = &local_parameters->lighting;
	static float uniforms[H2_MODEL_PASS_UNIFORMS][4];
	float directions[2][3], colors[2][3], ambient[3], colour[3];
	short light_count = lighting->distant_light_count > 2 ? 2 : lighting->distant_light_count;
	short light_index, pass;

	for (light_index = 0; light_index < light_count; light_index++)
	{
		directions[light_index][0] = lighting->distant_lights[light_index].direction.i;
		directions[light_index][1] = lighting->distant_lights[light_index].direction.j;
		directions[light_index][2] = lighting->distant_lights[light_index].direction.k;
		colors[light_index][0] = lighting->distant_lights[light_index].color.red;
		colors[light_index][1] = lighting->distant_lights[light_index].color.green;
		colors[light_index][2] = lighting->distant_lights[light_index].color.blue;
	}
	ambient[0] = lighting->ambient_color.red;
	ambient[1] = lighting->ambient_color.green;
	ambient[2] = lighting->ambient_color.blue;
	colour[0] = tint->red;
	colour[1] = tint->green;
	colour[2] = tint->blue;
	rasterizer_set_texture(0, 0, 1, shader_model->model.base_map.index, shader_permutation_index);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
	rasterizer_set_texture(1, 0, 3, (long)extension->bump_map, shader_permutation_index);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, 1, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
	csmemset(&pixel_shader, 0, sizeof(pixel_shader));
	pixel_shader.texture_modes = PS_TEXTUREMODES(PS_TEXTUREMODES_PROJECT2D, PS_TEXTUREMODES_PROJECT2D,
		PS_TEXTUREMODES_NONE, PS_TEXTUREMODES_NONE);
	pixel_shader.combiner_count = PS_COMBINERCOUNT(1, 0);
	rasterizer_set_pixel_shader(&pixel_shader);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHATESTENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, TRUE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_BLENDOP, D3DBLENDOP_ADD);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZWRITEENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, VISOR_PASS_ZBIAS);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_COLORWRITEENABLE,
		D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
	for (pass = 0; pass < 2; pass++)
	{
		float camera[3];

		camera[0] = colour[0];
		camera[1] = colour[1];
		camera[2] = colour[2];
		IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_SRCBLEND, pass ? D3DBLEND_ONE : D3DBLEND_DESTCOLOR);
		IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_DESTBLEND, pass ? D3DBLEND_ONE : D3DBLEND_SRCCOLOR);
		h2_material_model_pass_program(extension, (float const (*)[3])directions, (float const (*)[3])colors,
			light_count, ambient, camera, pass ? _h2_model_pass_visor_add : _h2_model_pass_visor, uniforms);
		rasterizer_draw(
			triangle_buffer,
			dynamic_triangle_buffer_index,
			0,
			triangle_count,
			vertex_buffer,
			dynamic_vertex_buffer_index);
	}
	h2_material_model_pass_program(extension, NULL, NULL, 0, NULL, NULL, 0, NULL);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ALPHABLENDENABLE, FALSE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZWRITEENABLE, TRUE);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_ZBIAS, 0);
	local_pixel_shader_dirty_flag = TRUE;
#ifdef HALO_LINUX
	local_part_state_valid = FALSE;
	local_static_states_valid = FALSE;
#endif
}

void _rasterizer_model_draw(
	struct shader *shader,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index)
{
	struct shader_transparent_plasma_definition const *plasma;
	short intensity_exponent_source;
	struct transparent_geometry_group *group;
	struct shader_model_definition *shader_model;
	boolean alpha_blended_decal;
	real_vector3d camera_to_model;
	real camera_distance;
	real reflection_fraction;
	real_rgb_color self_illumination_color;
	real_rgb_color const *external_color;
	real_rgb_color diffuse_change_color;
	unsigned long vertex_shader_work;
	short vertex_shader_permutation;
	real_argb_color perpendicular;
	real_argb_color parallel;
	real_vector4d vertex_constants[3];
	real specular_constants[2][4];
	pixel32 cc0_pixel;
	pixel32 cc0_error_pixel;
	pixel32 cc1_pixel;
	unsigned long seed;
	real self_illumination_phase;
	real self_illumination_animation_fraction;
#ifdef HALO_LINUX
	unsigned long long part_from, part_binds_from, slot0_at = 0;
	boolean slot0_sampled = FALSE;
	short part_vertex_type;
	boolean set_static_states = TRUE;

	if (model_part_profile_on < 0) { const char *e = getenv("HALO_RENDER_PROFILE"); model_part_profile_on = e && atoi(e) != 0; halo_texture_bind_profile = (unsigned char)(model_part_profile_on > 0); }
	part_from = MODEL_PART_NOW();
	part_binds_from = halo_texture_bind_us[0];
	if (MODEL_PART_PROFILE_ON())
		model_part_profile_parts++;
#endif

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
		671,
		global_d3d_device);

#ifdef HALO_LINUX
	/* (port) the first-person weapon's opaque part held back (above) */
	if (first_person_holding &&
		local_parameters &&
		TEST_FLAG(local_parameters->geometry_flags, _rasterizer_geometry_first_person_bit) &&
		!local_parameters->effect.shader &&
		local_model_effect_type == _render_model_effect_type_none &&
		first_person_held_part_count < MAXIMUM_FIRST_PERSON_HELD_PARTS)
	{
		if (first_person_held_from != local_parameters &&
			first_person_held_model_count < MAXIMUM_FIRST_PERSON_HELD_MODELS &&
			local_parameters->skinning.node_matrix_count >= 0 &&
			local_parameters->skinning.node_matrix_count <= MAXIMUM_FIRST_PERSON_HELD_NODES)
		{
			struct rasterizer_model_begin_parameters *held = &first_person_held_models[first_person_held_model_count].parameters;

			*held = *local_parameters;
			if (local_parameters->skinning.node_matrices && local_parameters->skinning.node_matrix_count > 0)
			{
				csmemcpy(first_person_held_models[first_person_held_model_count].node_matrices, local_parameters->skinning.node_matrices,
					local_parameters->skinning.node_matrix_count * sizeof(real_matrix4x3));
				held->skinning.node_matrices = first_person_held_models[first_person_held_model_count].node_matrices;
			}
			if (local_parameters->animation.values)
			{
				csmemcpy(first_person_held_models[first_person_held_model_count].values, local_parameters->animation.values,
					sizeof(first_person_held_models[0].values));
				held->animation.values = first_person_held_models[first_person_held_model_count].values;
			}
			if (local_parameters->animation.colors)
			{
				csmemcpy(first_person_held_models[first_person_held_model_count].colors, local_parameters->animation.colors,
					sizeof(first_person_held_models[0].colors));
				held->animation.colors = first_person_held_models[first_person_held_model_count].colors;
			}
			first_person_held_model_count++;
			first_person_held_from = local_parameters;
		}
		if (first_person_held_from == local_parameters)
		{
			first_person_held_parts[first_person_held_part_count].model_index = first_person_held_model_count - 1;
			first_person_held_parts[first_person_held_part_count].shader = shader;
			first_person_held_parts[first_person_held_part_count].shader_permutation_index = shader_permutation_index;
			first_person_held_parts[first_person_held_part_count].triangle_buffer = triangle_buffer;
			first_person_held_parts[first_person_held_part_count].dynamic_triangle_buffer_index = dynamic_triangle_buffer_index;
			first_person_held_parts[first_person_held_part_count].triangle_count = triangle_count;
			first_person_held_parts[first_person_held_part_count].vertex_buffer = vertex_buffer;
			first_person_held_parts[first_person_held_part_count].dynamic_vertex_buffer_index = dynamic_vertex_buffer_index;
			first_person_held_part_count++;
			return;
		}
	}
#endif

	if (rasterizer_debug_options.draw_models)
	{
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			675,
			local_parameters);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
			676,
			shader);

		if (local_parameters->effect.shader)
		{
#ifdef HALO_LINUX
			local_part_state_valid = FALSE;
#endif
			intensity_exponent_source = NONE;

			if (local_parameters->effect.shader->base.type ==
				_shader_type_transparent_plasma)
			{
				plasma = (struct shader_transparent_plasma_definition const *)
					shader_get_and_verify_type(
						local_parameters->effect.shader,
						_shader_type_transparent_plasma);
				intensity_exponent_source = plasma->intensity_exponent_source;
			}

			if (intensity_exponent_source < 1 ||
				intensity_exponent_source >
					NUMBER_OF_SHADER_ANIMATION_FUNCTIONS ||
				!local_parameters->effect.animation.values ||
				local_parameters->effect.animation.values[
					intensity_exponent_source-1] != 0.0f)
			{
				group = _rasterizer_model_transparent_geometry_submit(
					local_parameters->effect.shader,
					shader_permutation_index,
					triangle_buffer,
					dynamic_triangle_buffer_index,
					triangle_count,
					vertex_buffer,
					dynamic_vertex_buffer_index,
					&local_parameters->centroid,
					NULL);

				if (group)
				{
					group->animation = rasterizer_memory_alloc(
						&local_parameters->effect.animation,
						sizeof(struct render_animation));
				}
			}
		}

		if (local_model_effect_type == _render_model_effect_type_active_camouflage)
		{
			/* port: camouflage draws a part as a model shader; a Custom
			Edition map's model can have parts of other shader types (an
			environment shader on a first-person weapon), which are not drawn
			while camouflaged rather than misread as model shaders */
			if (shader->base.type != _shader_type_model)
				return;
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				729,
				shader->base.type==_shader_type_model);

#ifdef HALO_LINUX
			local_part_state_valid = FALSE;
#endif
			rasterizer_model_transparent_geometry_submit(
				shader,
				shader_permutation_index,
				triangle_buffer,
				dynamic_triangle_buffer_index,
				triangle_count,
				vertex_buffer,
				dynamic_vertex_buffer_index,
				&local_parameters->centroid,
				NULL);
			rasterizer_active_camouflage_set_visibility(TRUE);
		}
		else if (local_model_effect_type == _render_model_effect_type_none)
		{
			if (shader->base.type == _shader_type_environment)
			{
#ifdef HALO_LINUX
				local_part_state_valid = FALSE;
#endif
				rasterizer_model_draw_environment_shader(
					shader,
					shader_permutation_index,
					triangle_buffer,
					dynamic_triangle_buffer_index,
					triangle_count,
					vertex_buffer,
					dynamic_vertex_buffer_index);
			}
			else
			{
				shader_model = (struct shader_model_definition *)
					shader_get_and_verify_type(shader, _shader_type_model);
				alpha_blended_decal = (boolean)TEST_FLAG(
					shader_model->model.flags,
					_shader_model_alpha_blended_decal_bit);

				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					771,
					local_model_effect_type==_render_model_effect_type_none);

#ifdef HALO_LINUX
				part_vertex_type = vertex_buffer ?
					vertex_buffer->type :
					rasterizer_dynamic_vertices_get_type(dynamic_vertex_buffer_index);
				if (local_part_state_valid &&
					local_part_state_shader == shader &&
					local_part_state_permutation == shader_permutation_index &&
					local_part_state_vertex_type == part_vertex_type)
				{
					/* (the last part's states, textures and constants are this
					one's: only the draw) */
					MODEL_PART_ADD(3, part_from);
					rasterizer_draw(
						triangle_buffer,
						dynamic_triangle_buffer_index,
						0,
						triangle_count,
						vertex_buffer,
						dynamic_vertex_buffer_index);
					MODEL_PART_ADD(4, part_from);
					goto part_drawn;
				}
				local_part_state_valid = FALSE;
				slot0_sampled = MODEL_PART_PROFILE_ON() && !(++model_part_slot0_counter & 7);
				if (slot0_sampled)
				{
					slot0_at = halo_fine_render_now();
					model_part_slot0_us[0] += slot0_at - part_from;
					model_part_slot0_parts++;
				}
				set_static_states = !local_static_states_valid ||
					halo_d3d_state_serial() != local_static_states_serial ||
					local_static_states_prt != rasterizer_model_prt_on;

				if (local_model_constants_valid)
				{
					camera_distance = local_model_camera_distance;
				}
				else
#endif
				{
				vector_from_points3d(
					&global_window_parameters.camera.position,
					&local_parameters->centroid,
					&camera_to_model);
				camera_distance = dot_product3d(
					&camera_to_model,
					&global_window_parameters.camera.forward);
#ifdef HALO_LINUX
				local_model_camera_distance = camera_distance;
				local_model_constants_valid = TRUE;
#endif
				}

				if (shader_model->model.reflection_cutoff_distance != 0.0f)
				{
					reflection_fraction = PIN(
						(camera_distance -
							shader_model->model.reflection_cutoff_distance)/
						(shader_model->model.reflection_falloff_distance -
							shader_model->model.reflection_cutoff_distance),
						0.0f,
						1.0f);
				}
				else
				{
					reflection_fraction = 1.0f;
				}

				if (TEST_FLAG(
						local_parameters->geometry_flags,
						_rasterizer_geometry_no_zbuffer_bit))
				{
					IDirect3DDevice8_SetRenderState(
						global_d3d_device,
						D3DRS_ZENABLE,
						FALSE);
					IDirect3DDevice8_SetRenderState(
						global_d3d_device,
						D3DRS_ZBIAS,
						0);
				}
				else
				{
					IDirect3DDevice8_SetRenderState(
						global_d3d_device,
						D3DRS_ZENABLE,
						TRUE);
					IDirect3DDevice8_SetRenderState(
						global_d3d_device,
						D3DRS_ZWRITEENABLE,
						!alpha_blended_decal);
					IDirect3DDevice8_SetRenderState(
						global_d3d_device,
						D3DRS_ZFUNC,
						D3DCMP_LESSEQUAL);
					IDirect3DDevice8_SetRenderState(
						global_d3d_device,
						D3DRS_ZBIAS,
						alpha_blended_decal ?
							rasterizer_debug_options.zbias :
							0);
				}

				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_CULLMODE,
					RASTERIZER_MODEL_CULL(D3DCULL_CCW));
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_COLORWRITEENABLE,
					D3DCOLORWRITEENABLE_RED |
					D3DCOLORWRITEENABLE_GREEN |
					D3DCOLORWRITEENABLE_BLUE);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ALPHABLENDENABLE,
					alpha_blended_decal);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_SRCBLEND,
					D3DBLEND_SRCALPHA);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_DESTBLEND,
					D3DBLEND_INVSRCALPHA);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_BLENDOP,
					D3DBLENDOP_ADD);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ALPHATESTENABLE,
					!alpha_blended_decal &&
					!TEST_FLAG(
						shader_model->model.flags,
						_shader_model_not_alpha_tested_bit));
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ALPHAREF,
					0x7F);

				if (slot0_sampled)
				{
					unsigned long long now_ = halo_fine_render_now();

					model_part_slot0_us[1] += now_ - slot0_at;
					slot0_at = now_;
				}
				rasterizer_set_texture(
					0,
					0,
					1,
					shader_model->model.base_map.index,
					shader_permutation_index);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

				rasterizer_set_texture(
					1,
					0,
					2,
					shader_model->model.detail_map.index,
					shader_permutation_index);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 1, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 1, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device, 1, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

				rasterizer_set_texture(
					2,
					0,
					1,
					shader_model->model.multipurpose_map.index,
					shader_permutation_index);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					2, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					2, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					2, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					2, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					2, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

				rasterizer_set_texture(
					3,
					2,
					0,
					shader_model->model.reflection_cube_map.index,
					shader_permutation_index);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					3, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					3, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					3, D3DTSS_ADDRESSW, D3DTADDRESS_CLAMP);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					3, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					3, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
				MODEL_STATIC_STATE
				SetTextureStageStateSmart(
					3, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);

				if (slot0_sampled)
				{
					unsigned long long now_ = halo_fine_render_now();

					model_part_slot0_us[2] += now_ - slot0_at;
					slot0_at = now_;
				}
				seed = local_parameters->unique_identifier;
				if (TEST_FLAG(
						shader_model->model.self_illumination_flags,
						_shader_model_self_illumination_no_random_phase_bit))
				{
					self_illumination_phase = 0.0f;
				}
				else
				{
#ifdef HALO_LINUX
					if (local_model_phase_valid)
					{
						self_illumination_phase = local_model_self_illumination_phase;
					}
					else
					{
						self_illumination_phase = real_seed_random(&seed);
						local_model_self_illumination_phase = self_illumination_phase;
						local_model_phase_valid = TRUE;
					}
#else
					self_illumination_phase = real_seed_random(&seed);
#endif
				}

				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					864,
					shader_model->model.self_illumination_animation_period!=0.0f);

				self_illumination_animation_fraction =
					periodic_function_evaluate(
						shader_model->model.
							self_illumination_animation_function,
						global_frame_parameters.game_time_sec/
							shader_model->model.
								self_illumination_animation_period +
							self_illumination_phase);
				self_illumination_color.red =
					shader_model->model.
						self_illumination_animation_color_lower_bound.red +
					(shader_model->model.
							self_illumination_animation_color_upper_bound.red -
						shader_model->model.
							self_illumination_animation_color_lower_bound.red) *
					self_illumination_animation_fraction;
				self_illumination_color.green =
					shader_model->model.
						self_illumination_animation_color_lower_bound.green +
					(shader_model->model.
							self_illumination_animation_color_upper_bound.green -
						shader_model->model.
							self_illumination_animation_color_lower_bound.green) *
					self_illumination_animation_fraction;
				self_illumination_color.blue =
					shader_model->model.
						self_illumination_animation_color_lower_bound.blue +
					(shader_model->model.
							self_illumination_animation_color_upper_bound.blue -
						shader_model->model.
							self_illumination_animation_color_lower_bound.blue) *
					self_illumination_animation_fraction;

				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					876,
					self_illumination_color.red >=0.0f && self_illumination_color.red <=1.0f);
				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					877,
					self_illumination_color.green>=0.0f && self_illumination_color.green<=1.0f);
				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					878,
					self_illumination_color.blue >=0.0f && self_illumination_color.blue <=1.0f);

				if (shader_model->model.self_illumination_color_source>0 &&
					shader_model->model.self_illumination_color_source<
						NUMBER_OF_SHADER_ANIMATION_SOURCES)
				{
					external_color = &local_parameters->animation.colors[
						shader_model->model.self_illumination_color_source-1];

					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						887,
						external_color->red >=0.0f && external_color->red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						888,
						external_color->green>=0.0f && external_color->green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						889,
						external_color->blue >=0.0f && external_color->blue <=1.0f);

					self_illumination_color.red *= external_color->red;
					self_illumination_color.green *= external_color->green;
					self_illumination_color.blue *= external_color->blue;
				}

				if (shader_model->model.change_color_source>0 &&
					shader_model->model.change_color_source<
						NUMBER_OF_SHADER_ANIMATION_SOURCES)
				{
					diffuse_change_color = local_parameters->animation.colors[
						shader_model->model.change_color_source-1];

					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						904,
						diffuse_change_color.red >=0.0f && diffuse_change_color.red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						905,
						diffuse_change_color.green>=0.0f && diffuse_change_color.green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						906,
						diffuse_change_color.blue >=0.0f && diffuse_change_color.blue <=1.0f);
				}
				else
				{
					diffuse_change_color = *global_real_rgb_white;
				}

				vertex_shader_work =
					rasterizer_frame_statistics.vertex_shader_work;

				if (!TEST_FLAG(
						shader_model->model.flags,
						_shader_model_true_atmospheric_fog_bit))
				{
					if (local_planar_fog_flag)
					{
						vertex_shader_permutation =
							_model_vertex_shader_permutation_planar_fog;
					}
					else if (local_parameters->lighting.point_light_count>0)
					{
						vertex_shader_permutation =
							_model_vertex_shader_permutation_lights;
					}
					else if (local_parameters->skinning.node_matrix_count<=1 &&
						(shader_model->model.multipurpose_map.index==NONE ||
						(shader_model->model.detail_mask==
								_shader_detail_mask_none &&
							self_illumination_color.red==0.0f &&
							self_illumination_color.green==0.0f &&
							self_illumination_color.blue==0.0f &&
							diffuse_change_color.red==1.0f &&
							diffuse_change_color.green==1.0f &&
							diffuse_change_color.blue==1.0f)) &&
						(shader_model->model.reflection_cube_map.index==NONE ||
							!(reflection_fraction>0.0f)))
					{
						vertex_shader_permutation =
							_model_vertex_shader_permutation_reflection_one_node;
					}
					else
					{
						vertex_shader_permutation =
							_model_vertex_shader_permutation_reflection;
					}
				}
				else
				{
					vertex_shader_permutation =
						_model_vertex_shader_permutation_reflection;
				}

#ifdef HALO_LINUX
				MODEL_PART_ADD(0, part_from);
				model_part_profile_us[5] += halo_texture_bind_us[0] - part_binds_from;
				if (slot0_sampled)
					model_part_slot0_us[3] += part_from - slot0_at;
#endif
				rasterizer_set_vertex_shader_permutation(
					_rasterizer_vertex_shader_model,
					vertex_buffer ?
						vertex_buffer->type :
						rasterizer_dynamic_vertices_get_type(
							dynamic_vertex_buffer_index),
					vertex_shader_permutation);

				if (rasterizer_debug_options.statistics_mode >=
					_rasterizer_statistics_mode_summary)
				{
					rasterizer_frame_statistics.vertex_shader_work_accumulated +=
						rasterizer_frame_statistics.vertex_shader_work -
						vertex_shader_work;
					rasterizer_frame_statistics.vertices_by_permutation[
						vertex_shader_permutation] += vertex_buffer->count;
				}

				perpendicular.alpha = reflection_fraction*
					shader_model->model.perpendicular_brightness*
					local_parameters->lighting.reflection_tint_color.alpha;
				perpendicular.red =
					shader_model->model.perpendicular_tint_color.red*
					local_parameters->lighting.reflection_tint_color.red;
				perpendicular.green =
					shader_model->model.perpendicular_tint_color.green*
					local_parameters->lighting.reflection_tint_color.green;
				perpendicular.blue =
					shader_model->model.perpendicular_tint_color.blue*
					local_parameters->lighting.reflection_tint_color.blue;
				parallel.alpha = reflection_fraction*
					shader_model->model.parallel_brightness*
					local_parameters->lighting.reflection_tint_color.alpha;
				parallel.red =
					shader_model->model.parallel_tint_color.red*
					local_parameters->lighting.reflection_tint_color.red;
				parallel.green =
					shader_model->model.parallel_tint_color.green*
					local_parameters->lighting.reflection_tint_color.green;
				parallel.blue =
					shader_model->model.parallel_tint_color.blue*
					local_parameters->lighting.reflection_tint_color.blue;
				/* (port: a Halo 2 material's environment map, as bright as Halo 2
				draws it - its envmap pass doubles the lit brightness: the full
				tier's gain, h2_materials.h) */
				{
					real gain = h2_material_model_environment_gain(h2_material_model_extension_get(shader_model));

					perpendicular.alpha = PIN(perpendicular.alpha * gain, 0.0f, 1.0f);
					parallel.alpha = PIN(parallel.alpha * gain, 0.0f, 1.0f);
				}

#ifdef HALO_LINUX
				/* port: the platform's visor colour (player_cosmetics.h): the
				stock cyborg visor's gold is its reflection's tint, a constant
				of the stock shader - the same program, another colour */
				{
					real_rgb_color visor;

					if (player_cosmetics_visor_tint(shader_model, shader_model->model.reflection_cube_map.index,
						shader_model->model.base_map.index, shader_model->model.multipurpose_map.index, &visor))
					{
						perpendicular.red = visor.red * local_parameters->lighting.reflection_tint_color.red;
						perpendicular.green = visor.green * local_parameters->lighting.reflection_tint_color.green;
						perpendicular.blue = visor.blue * local_parameters->lighting.reflection_tint_color.blue;
						parallel.red = perpendicular.red;
						parallel.green = perpendicular.green;
						parallel.blue = perpendicular.blue;
					}
				}
#endif
				vertex_constants[0].n[0] = shader_model->model.detail_map_scale;
				vertex_constants[0].n[1] = shader_model->model.detail_map_scale*
					shader_model->model.detail_map_v_scale;
				vertex_constants[0].n[2] = 1.0f;
				vertex_constants[0].n[3] = 1.0f;
				vertex_constants[1].n[0] = 1.0f;
				vertex_constants[1].n[1] = 0.0f;
				vertex_constants[1].n[2] = 0.0f;
				vertex_constants[1].n[3] = 0.0f;
				vertex_constants[2].n[0] = 0.0f;
				vertex_constants[2].n[1] = 1.0f;
				vertex_constants[2].n[2] = 0.0f;
				vertex_constants[2].n[3] = 0.0f;
				specular_constants[0][0] = perpendicular.red - parallel.red;
				specular_constants[0][1] = perpendicular.green - parallel.green;
				specular_constants[0][2] = perpendicular.blue - parallel.blue;
				specular_constants[0][3] = perpendicular.alpha - parallel.alpha;
				specular_constants[1][0] = parallel.red;
				specular_constants[1][1] = parallel.green;
				specular_constants[1][2] = parallel.blue;
				specular_constants[1][3] = parallel.alpha;

				shader_texture_animation_evaluate(
					&shader_model->model.texture_animation,
					&local_parameters->animation,
					local_parameters->base_map_scale.i*
						shader_model->model.map_u_scale,
					local_parameters->base_map_scale.j*
						shader_model->model.map_v_scale,
					0.0f,
					0.0f,
					0.0f,
					global_frame_parameters.game_time_sec,
					&vertex_constants[1],
					&vertex_constants[2]);
				vertex_constants[2].n[2] = shader_model->model.translucency;

#ifdef HALO_LINUX
				MODEL_PART_ADD(1, part_from);
#endif
				IDirect3DDevice8_SetVertexShaderConstant(
					global_d3d_device,
					-84,
					vertex_constants,
					3);
				IDirect3DDevice8_SetVertexShaderConstant(
					global_d3d_device,
					-81,
					specular_constants,
					2);

				if (global_rasterizer_model_ambient_reflection_tint &&
					(global_rasterizer_model_ambient_reflection_tint->alpha>0.0f ||
					global_rasterizer_model_ambient_reflection_tint->red>0.0f ||
					global_rasterizer_model_ambient_reflection_tint->green>0.0f ||
					global_rasterizer_model_ambient_reflection_tint->blue>0.0f))
				{
					specular_constants[0][0] = 0.0f;
					specular_constants[0][1] = 0.0f;
					specular_constants[0][2] = 0.0f;
					specular_constants[0][3] = 0.0f;
					specular_constants[1][0] =
						global_rasterizer_model_ambient_reflection_tint->alpha;
					specular_constants[1][1] =
						global_rasterizer_model_ambient_reflection_tint->red;
					specular_constants[1][2] =
						global_rasterizer_model_ambient_reflection_tint->green;
					specular_constants[1][3] =
						global_rasterizer_model_ambient_reflection_tint->blue;

					IDirect3DDevice8_SetVertexShaderConstant(
						global_d3d_device,
						-81,
						specular_constants,
						2);
				}

				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					1074,
					global_window_parameters.fog.atmospheric_maximum_distance>global_window_parameters.fog.atmospheric_minimum_distance);
				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					1075,
					global_window_parameters.fog.atmospheric_maximum_distance>0.0f);
				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					1076,
					global_window_parameters.fog.planar_maximum_distance>0.0f);
				match_assert(
					"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
					1077,
					global_window_parameters.fog.planar_maximum_depth>0.0f);

#ifdef HALO_LINUX
				MODEL_PART_ADD(2, part_from);
				if (local_model_fog_valid)
				{
					cc0_pixel = local_model_cc0_pixel;
					cc0_error_pixel = local_model_cc0_error_pixel;
					cc1_pixel = local_model_cc1_pixel;
				}
				else
				{
#endif
				if (rasterizer_debug_options.fog &&
					!TEST_FLAG(
						local_parameters->geometry_flags,
						_rasterizer_geometry_no_fog_bit))
				{
					real_plane3d const *fog_plane =
						&global_window_parameters.fog.plane;
					real camera_plane_distance;
					real planar_fog_fraction;
					real fog_density;
					real_argb_color cc0;
					real_rgb_color cc1;
					real_rgb_color cc0_error;

					camera_plane_distance = plane3d_distance_to_point(
						fog_plane,
						&global_window_parameters.camera.position);
					planar_fog_fraction = PIN(
						camera_plane_distance/
						global_window_parameters.fog.atmospheric_maximum_distance,
						0.0f,
						1.0f);
					fog_density = PIN(
						(camera_distance -
						global_window_parameters.fog.atmospheric_minimum_distance)/
						(global_window_parameters.fog.atmospheric_maximum_distance -
						global_window_parameters.fog.atmospheric_minimum_distance),
						0.0f,
						1.0f) *
						global_window_parameters.fog.atmospheric_maximum_density;

					if (TEST_FLAG(
							global_window_parameters.fog.fog_definition_flags,
						_fog_definition_atmosphere_dominant_bit))
					{
						planar_fog_fraction = 1.0f;
					}

					cc0.alpha = 1.0f - fog_density;
					cc0.red = global_window_parameters.fog.planar_color.red -
						fog_density *
						(global_window_parameters.fog.atmospheric_color.red *
							(1.0f - planar_fog_fraction) +
						global_window_parameters.fog.planar_color.red *
							planar_fog_fraction);
					cc0.green = global_window_parameters.fog.planar_color.green -
						fog_density *
						(global_window_parameters.fog.atmospheric_color.green *
							(1.0f - planar_fog_fraction) +
						global_window_parameters.fog.planar_color.green *
							planar_fog_fraction);
					cc0.blue = global_window_parameters.fog.planar_color.blue -
						fog_density *
						(global_window_parameters.fog.atmospheric_color.blue *
							(1.0f - planar_fog_fraction) +
						global_window_parameters.fog.planar_color.blue *
							planar_fog_fraction);

					cc0_error.red = PIN(-cc0.red, 0.0f, 1.0f);
					cc0_error.green = PIN(-cc0.green, 0.0f, 1.0f);
					cc0_error.blue = PIN(-cc0.blue, 0.0f, 1.0f);

					cc0.red = PIN(cc0.red, 0.0f, 1.0f);
					cc0.green = PIN(cc0.green, 0.0f, 1.0f);
					cc0.blue = PIN(cc0.blue, 0.0f, 1.0f);

					cc1.red = global_window_parameters.fog.atmospheric_color.red *
						fog_density;
					cc1.green = global_window_parameters.fog.atmospheric_color.green *
						fog_density;
					cc1.blue = global_window_parameters.fog.atmospheric_color.blue *
						fog_density;

					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1115,
						cc0.red >=0.0f && cc0.red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1116,
						cc0.green>=0.0f && cc0.green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1117,
						cc0.blue >=0.0f && cc0.blue <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1118,
						cc1.red >=0.0f && cc1.red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1119,
						cc1.green>=0.0f && cc1.green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1120,
						cc1.blue >=0.0f && cc1.blue <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1121,
						cc0_error.red >=0.0f && cc0_error.red <=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1122,
						cc0_error.green>=0.0f && cc0_error.green<=1.0f);
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1123,
						cc0_error.blue >=0.0f && cc0_error.blue <=1.0f);

					cc0_pixel = real_argb_color_to_pixel32(&cc0);
					cc0_error_pixel = real_rgb_color_to_pixel32(&cc0_error);
					cc1_pixel = real_rgb_color_to_pixel32(&cc1);
				}
				else
				{
					cc1_pixel = 0xFF000000;
					cc0_error_pixel = 0xFF000000;
					cc0_pixel = 0xFF000000;
				}
#ifdef HALO_LINUX
				local_model_cc0_pixel = cc0_pixel;
				local_model_cc0_error_pixel = cc0_error_pixel;
				local_model_cc1_pixel = cc1_pixel;
				local_model_fog_valid = TRUE;
				}
#endif

				set_environment_shader_pixel_shader(
					real_rgb_color_to_pixel32(&self_illumination_color),
					shader_model->model.detail_function,
					shader_model->model.detail_mask,
					real_rgb_color_to_pixel32(&diffuse_change_color),
					cc0_pixel,
					cc0_error_pixel,
					cc1_pixel,
					(boolean)TEST_FLAG(
						shader_model->model.flags,
						_shader_model_detail_after_reflection_bit),
					(boolean)TEST_FLAG(
						shader_model->model.flags,
						_shader_model_true_atmospheric_fog_bit));

				MODEL_STATIC_STATE
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_CULLMODE,
					RASTERIZER_MODEL_CULL(D3DCULL_CCW));

#ifdef HALO_LINUX
				local_static_states_serial = halo_d3d_state_serial();
				local_static_states_prt = rasterizer_model_prt_on;
				local_static_states_valid = TRUE;
				MODEL_PART_ADD(3, part_from);
#endif
				rasterizer_draw(
					triangle_buffer,
					dynamic_triangle_buffer_index,
					0,
					triangle_count,
					vertex_buffer,
					dynamic_vertex_buffer_index);
#ifdef HALO_LINUX
				MODEL_PART_ADD(4, part_from);
#endif

				if (rasterizer_debug_options.statistics_mode ==
					_rasterizer_statistics_mode_enabled)
				{
					rasterizer_frame_statistics.model_draw_count++;
					rasterizer_frame_statistics.model_triangle_count +=
						triangle_count;
					rasterizer_frame_statistics.model_vertex_count +=
						rasterizer_frame_statistics_count_static_vertices(
							triangle_buffer,
							vertex_buffer);
				}

				if (TEST_FLAG(
						shader_model->model.flags,
						_shader_model_two_sided_bit))
				{
#ifdef HALO_LINUX
					/* (port) the second pass's constants are the first's but
					for the winding's sign: the texture transform (registers 1
					and 2), evaluated from the same shader, parameters and time,
					is the one the first pass left there */
					vertex_constants[0].n[3] = -1.0f;
#else
					vertex_constants[0].n[0] =
						shader_model->model.detail_map_scale;
					vertex_constants[0].n[1] =
						shader_model->model.detail_map_scale*
						shader_model->model.detail_map_v_scale;
					vertex_constants[0].n[2] = 1.0f;
					vertex_constants[0].n[3] = -1.0f;
					vertex_constants[1].n[0] = 1.0f;
					vertex_constants[1].n[1] = 0.0f;
					vertex_constants[1].n[2] = 0.0f;
					vertex_constants[1].n[3] = 0.0f;
					vertex_constants[2].n[0] = 0.0f;
					vertex_constants[2].n[1] = 1.0f;
					vertex_constants[2].n[2] = 0.0f;
					vertex_constants[2].n[3] = 0.0f;

					shader_texture_animation_evaluate(
						&shader_model->model.texture_animation,
						&local_parameters->animation,
						local_parameters->base_map_scale.i*
							shader_model->model.map_u_scale,
						local_parameters->base_map_scale.j*
							shader_model->model.map_v_scale,
						0.0f,
						0.0f,
						0.0f,
						global_frame_parameters.game_time_sec,
						&vertex_constants[1],
						&vertex_constants[2]);
					vertex_constants[2].n[2] =
						shader_model->model.translucency;
#endif

					IDirect3DDevice8_SetVertexShaderConstant(
						global_d3d_device,
						-84,
						vertex_constants,
						3);
					SetRenderStateSmart(D3DRS_CULLMODE, RASTERIZER_MODEL_CULL(D3DCULL_CW));

#ifdef HALO_LINUX
					MODEL_PART_ADD(3, part_from);
#endif
					rasterizer_draw(
						triangle_buffer,
						dynamic_triangle_buffer_index,
						0,
						triangle_count,
						vertex_buffer,
						dynamic_vertex_buffer_index);
#ifdef HALO_LINUX
					MODEL_PART_ADD(4, part_from);
#endif

					if (rasterizer_debug_options.statistics_mode ==
						_rasterizer_statistics_mode_enabled)
					{
						rasterizer_frame_statistics.model_draw_count++;
						rasterizer_frame_statistics.model_triangle_count +=
							triangle_count;
						rasterizer_frame_statistics.model_vertex_count +=
							rasterizer_frame_statistics_count_static_vertices(
								triangle_buffer,
								vertex_buffer);
					}
				}
#ifdef HALO_LINUX
				/* (the part's states stand for the next part with the same
				shader, unless something follows that changes them) */
				if (!TEST_FLAG(shader_model->model.flags, _shader_model_two_sided_bit) &&
					!local_environment_fog_screen_flag &&
					!local_parameters->effect.shader &&
					rasterizer_debug_options.statistics_mode == 0 &&
					!rasterizer_debug_model_vertices_on())
				{
					local_part_state_valid = TRUE;
					local_part_state_shader = shader;
					local_part_state_permutation = shader_permutation_index;
					local_part_state_vertex_type = part_vertex_type;
				}
			part_drawn:;
#endif
				/* (port: Halo 2's plasma self-illumination - h2_materials.h) */
				if (h2_material_plasma_illum_available() &&
					(!csmemcmp((unsigned char const *)shader_model + H2_MODEL_PLASMA_ILLUM_MAGIC_OFFSET, "H2PI", 4) ||
						!csmemcmp((unsigned char const *)shader_model + H2_MODEL_PLASMA_ILLUM_MAGIC_OFFSET, "H2TC", 4)) &&
					(vertex_buffer ? vertex_buffer->type : rasterizer_dynamic_vertices_get_type(dynamic_vertex_buffer_index)) ==
						_rasterizer_vertex_type_model_compressed)
				{
					rasterizer_model_h2_plasma_illum(
						shader_model,
						shader_permutation_index,
						triangle_buffer,
						dynamic_triangle_buffer_index,
						triangle_count,
						vertex_buffer,
						dynamic_vertex_buffer_index);
				}
				/* (port: a Halo 2 or 3 visor in the player's colour - above) */
				{
					struct h2_model_material_extension const *visor_extension = h2_material_model_extension_get(shader_model);
					real_rgb_color visor_tint;


					if (visor_extension &&
						h2_material_plasma_illum_available() && h2_material_model_pass_wanted(visor_extension, TRUE) &&
						(vertex_buffer ? vertex_buffer->type : rasterizer_dynamic_vertices_get_type(dynamic_vertex_buffer_index)) ==
							_rasterizer_vertex_type_model_compressed &&
						player_cosmetics_visor_tint(shader_model, shader_model->model.reflection_cube_map.index,
							shader_model->model.base_map.index, shader_model->model.multipurpose_map.index, &visor_tint))
					{
						rasterizer_model_visor_pass(
							shader_model,
							shader_permutation_index,
							&visor_tint,
							triangle_buffer,
							dynamic_triangle_buffer_index,
							triangle_count,
							vertex_buffer,
							dynamic_vertex_buffer_index);
					}
				}
				/* (port: a Halo 2 material's per-pixel pass - h2_materials.h) */
				if (h2_material_model_pass_wanted(
					h2_material_model_extension_get(shader_model),
					(vertex_buffer ? vertex_buffer->type : rasterizer_dynamic_vertices_get_type(dynamic_vertex_buffer_index)) ==
						_rasterizer_vertex_type_model_compressed) &&
					TEST_FLAG(shader_model->model.flags, _shader_model_not_alpha_tested_bit) &&
					!alpha_blended_decal)
				{
					rasterizer_model_h2_pass(
						shader_model,
						shader_permutation_index,
						triangle_buffer,
						dynamic_triangle_buffer_index,
						triangle_count,
						vertex_buffer,
						dynamic_vertex_buffer_index);
				}
			}

			if (local_environment_fog_screen_flag)
			{
				rasterizer_environment_fog_screen_model_submit(
					shader,
					shader_permutation_index,
					triangle_buffer,
					dynamic_triangle_buffer_index,
					triangle_count,
					vertex_buffer,
					dynamic_vertex_buffer_index);
			}
		}
		else
		{
			error(
				_error_silent,
				"### ERROR model effect type #%d can't render opaque shader",
				local_model_effect_type);
		}
	}

	return;
}

#ifdef HALO_LINUX
/* (port) a Halo 2 level's model drawn with a modifier shader (its shield
damaged shader - the Enforcer's frontal shields, whose own parts are all
transparent): its transparent parts drawn over by it too, as Halo 2 draws an
object's shield damaged shader over its whole render model; the modifier's
intensity source at zero draws nothing, as for an opaque part. Halo CE's
levels: only opaque parts, as Halo CE did */
void rasterizer_model_transparent_modifier_submit(
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index)
{
	extern boolean h2_scripts_level(void);
	short source = NONE;
	struct transparent_geometry_group *group;

	if (!local_parameters || !local_parameters->effect.shader || !h2_scripts_level() ||
		local_model_effect_type != _render_model_effect_type_none)
	{
		return;
	}
	if (local_parameters->effect.shader->base.type == _shader_type_transparent_plasma)
	{
		source = ((struct shader_transparent_plasma_definition const *)shader_get_and_verify_type(
			local_parameters->effect.shader, _shader_type_transparent_plasma))->intensity_exponent_source;
	}
	if (source >= 1 && source <= NUMBER_OF_SHADER_ANIMATION_FUNCTIONS && local_parameters->effect.animation.values &&
		local_parameters->effect.animation.values[source - 1] == 0.0f)
	{
		return;
	}
	group = _rasterizer_model_transparent_geometry_submit(local_parameters->effect.shader, shader_permutation_index,
		triangle_buffer, dynamic_triangle_buffer_index, triangle_count, vertex_buffer, dynamic_vertex_buffer_index,
		&local_parameters->centroid, NULL);
	if (group)
		group->animation = rasterizer_memory_alloc(&local_parameters->effect.animation, sizeof(struct render_animation));
}
#endif

struct transparent_geometry_group *_rasterizer_model_transparent_geometry_submit(
	struct shader *shader,
	short shader_permutation_index,
	struct triangle_buffer const *triangle_buffer,
	long dynamic_triangle_buffer_index,
	long triangle_count,
	struct vertex_buffer const *vertex_buffer,
	long dynamic_vertex_buffer_index,
	real_point3d const *centroid,
	struct render_sort_filth *sort_filth)
{
	struct transparent_geometry_group *submitted_group = NULL;
	struct transparent_geometry_group *group;
	unsigned long geometry_flags;
	real_vector3d relative_centroid;
	real_plane3d plane;
	boolean alpha_blended_decal;
	boolean submit_decals;

#ifdef HALO_LINUX
	/* (a submission may draw now: the states are not the last part's) */
	local_part_state_valid = FALSE;
#endif
	if (rasterizer_debug_options.draw_models &&
		rasterizer_debug_options.draw_transparent_models)
	{
		alpha_blended_decal =
			shader &&
			shader->base.type==_shader_type_model &&
			TEST_FLAG(
				((struct shader_model_definition *)shader_get_and_verify_type(
					shader,
					_shader_type_model))->model.flags,
				_shader_model_alpha_blended_decal_bit);

		if (local_model_effect_type!=_render_model_effect_type_active_camouflage ||
			(shader &&
			shader->base.type==_shader_type_model &&
			((struct shader_model_definition *)shader_get_and_verify_type(
				shader,
				_shader_type_model))->model.flags))
		{
			submit_decals = TRUE;
		}
		else
		{
			submit_decals = FALSE;
		}

		if (!alpha_blended_decal)
		{
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				1301,
				shader);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				1302,
				shader_type_is_valid_for_model(shader->base.type));
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				1303,
				centroid);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
				1304,
				local_parameters);

			group = NULL;
			geometry_flags = local_parameters->geometry_flags;

			if (submit_decals)
			{
				if (shader_is_decal(shader))
				{
					SET_FLAG(
						geometry_flags,
						_rasterizer_geometry_no_sort_bit,
						TRUE);
					SET_FLAG(
						geometry_flags,
						_rasterizer_geometry_no_queue_bit,
						TRUE);
				}

				if (TEST_FLAG(
						geometry_flags,
						_rasterizer_geometry_no_queue_bit))
				{
					group = &immediate_transparent_geometry_group;
					group->sorted_index = NONE;
				}
			}

			if (!group)
			{
				if (local_model_effect_type==
						_render_model_effect_type_active_camouflage &&
					shader->base.type!=_shader_type_model)
				{
					group = rasterizer_transparent_geometry_new_group2();
				}
				else
				{
					submitted_group =
						rasterizer_transparent_geometry_new_group();
					group = submitted_group;
				}

				/* port: (and only with a group: none when they ran out, whose
				references stay NULL below) */
#ifdef HALO_LINUX
				if (sort_filth && group)
#else
				if (sort_filth)
#endif
				{
					sort_filth->group_index =
						rasterizer_transparent_geometry_get_group_presorted_index(
							group);
					sort_filth->previous_group_presorted_index_reference =
						&group->previous_group_presorted_index;
					sort_filth->next_group_presorted_index_reference =
						&group->next_group_presorted_index;
				}
			}

			if (group)
			{
				plane.n.i = 0.0f;
				plane.n.j = 0.0f;
				plane.n.k = 0.0f;
				plane.d = 0.0f;

				group->geometry_flags = geometry_flags;
				group->object_index = local_parameters->unique_identifier;
				if (local_parameters->effect.type==_render_model_effect_type_none)
				{
					group->source_object_index = 0;
					group->centroid = *centroid;
				}
				else
				{
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1356,
						local_parameters->effect.source_object_index!=0);
					group->source_object_index =
						local_parameters->effect.source_object_index;
					group->centroid = local_parameters->effect.centroid;
				}
				group->shader = shader;
				group->shader_permutation_index = shader_permutation_index;
				group->effect = local_parameters->effect;
				group->dynamic_triangle_buffer_index = dynamic_triangle_buffer_index;
				group->triangle_buffer = triangle_buffer;
				group->first_triangle_index = 0;
				group->triangle_count = triangle_count;
				group->dynamic_vertex_buffer_index = dynamic_vertex_buffer_index;
				group->vertex_buffer = vertex_buffer;
				group->lightmap = NULL;
				vector_from_points3d(
					&global_window_parameters.camera.position,
					&group->centroid,
					&relative_centroid);
				group->z_sort = -dot_product3d(
					&global_window_parameters.camera.forward,
					&relative_centroid);
				group->plane = plane;
				group->model_base_map_scale.i = local_parameters->base_map_scale.i;
				group->model_base_map_scale.j = local_parameters->base_map_scale.j;
				group->previous_group_presorted_index = NONE;
				group->next_group_presorted_index = NONE;
				if (local_model_effect_type==
						_render_model_effect_type_active_camouflage &&
					shader->base.type!=_shader_type_model)
				{
					group->active_camouflage_transparent_source_object_index =
						local_parameters->effect.source_object_index;
					match_assert(
						"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_models.c",
						1389,
						group->active_camouflage_transparent_source_object_index);
				}
				else
				{
					group->active_camouflage_transparent_source_object_index = 0;
				}
				group->cortana_hack = rasterizer_model_cortana_hack;

				if (TEST_FLAG(
						geometry_flags,
						_rasterizer_geometry_no_queue_bit))
				{
					group->node_matrices =
						local_parameters->skinning.node_matrices;
					group->node_matrix_count =
						local_parameters->skinning.node_matrix_count;
					group->lighting = &local_parameters->lighting;
					group->animation = &local_parameters->animation;

					rasterizer_transparent_geometry_groups_begin();
					rasterizer_transparent_geometry_group_draw(group, FALSE);
					rasterizer_transparent_geometry_groups_end();
					local_pixel_shader_dirty_flag = TRUE;
				}
				else
				{
					if (!local_parameters_queued_flag)
					{
						transparent_geometry_cached_node_matrices =
							rasterizer_memory_alloc_const(
								local_parameters->skinning.node_matrices,
								local_parameters->skinning.node_matrix_count*
									sizeof(real_matrix4x3));
						transparent_geometry_cached_node_matrix_count =
							local_parameters->skinning.node_matrix_count;
						transparent_geometry_cached_lighting =
							rasterizer_memory_alloc_const(
								&local_parameters->lighting,
								sizeof(struct render_lighting));
						transparent_geometry_cached_animation =
							rasterizer_memory_alloc_const(
								&local_parameters->animation,
								sizeof(struct render_animation));
						local_parameters_queued_flag = TRUE;
					}

					group->node_matrices = transparent_geometry_cached_node_matrices;
					group->node_matrix_count =
						transparent_geometry_cached_node_matrix_count;
					group->lighting = transparent_geometry_cached_lighting;
					group->animation = transparent_geometry_cached_animation;
				}

				if (rasterizer_debug_options.statistics_mode==
					_rasterizer_statistics_mode_enabled)
				{
					rasterizer_frame_statistics.transparent_model_submit_count++;
					rasterizer_frame_statistics.transparent_model_triangle_count +=
						triangle_count;
					if (triangle_count>
						rasterizer_frame_statistics.transparent_model_maximum_triangle_count)
					{
						rasterizer_frame_statistics.transparent_model_maximum_triangle_count =
							triangle_count;
					}
					rasterizer_frame_statistics.transparent_model_vertex_count +=
						rasterizer_frame_statistics_count_static_vertices(
							triangle_buffer,
							vertex_buffer);
				}
			}
			else if (!local_reported_too_many_transparent_geometry_groups)
			{
				error(
					_error_silent,
					"### ERROR too many transparent geometry groups");
				local_reported_too_many_transparent_geometry_groups = TRUE;
			}
		}
		else if (sort_filth)
		{
			sort_filth->group_index = NONE;
			sort_filth->previous_group_presorted_index_reference = NULL;
			sort_filth->next_group_presorted_index_reference = NULL;
		}
	}

	return submitted_group;
}

#ifdef HALO_LINUX
/* (port) the first-person weapon's opaque parts held back from now
(TRUE: the lists emptied) or no longer (FALSE) */
void rasterizer_models_first_person_hold(
	boolean hold)
{
	if (hold)
	{
		first_person_held_model_count = 0;
		first_person_held_part_count = 0;
	}
	first_person_holding = hold;
	first_person_held_from = NULL;

	return;
}

short rasterizer_models_first_person_held_count(
	void)
{
	return first_person_holding ? 0 : first_person_held_part_count;
}

/* (port) the held parts drawn as they would have been (the window's
target), the lists emptied: TRUE if there were any */
boolean rasterizer_models_first_person_draw(
	void)
{
	short part_index;
	short model_index = NONE;

	if (first_person_holding || first_person_held_part_count <= 0)
	{
		first_person_held_part_count = 0;
		first_person_held_model_count = 0;
		return FALSE;
	}
	rasterizer_models_begin(FALSE);
	for (part_index = 0; part_index < first_person_held_part_count; part_index++)
	{
		if (first_person_held_parts[part_index].model_index != model_index)
		{
			if (model_index != NONE)
				rasterizer_model_end();
			model_index = first_person_held_parts[part_index].model_index;
			rasterizer_model_begin(&first_person_held_models[model_index].parameters, FALSE);
		}
		rasterizer_model_draw(
			first_person_held_parts[part_index].shader,
			first_person_held_parts[part_index].shader_permutation_index,
			first_person_held_parts[part_index].triangle_buffer,
			first_person_held_parts[part_index].dynamic_triangle_buffer_index,
			first_person_held_parts[part_index].triangle_count,
			first_person_held_parts[part_index].vertex_buffer,
			first_person_held_parts[part_index].dynamic_vertex_buffer_index);
	}
	if (model_index != NONE)
		rasterizer_model_end();
	rasterizer_models_end();
	first_person_held_part_count = 0;
	first_person_held_model_count = 0;

	return TRUE;
}
#endif

