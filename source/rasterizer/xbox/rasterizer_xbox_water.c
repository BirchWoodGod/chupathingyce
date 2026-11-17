/*
RASTERIZER_XBOX_WATER.C

symbols in this file:
001688F0 01b0:
	_D3DDevice_SetRenderState (0000)
00168AA0 0050:
	_D3DDevice_SetTextureStageState (0000)
00168AF0 0020:
	_rasterizer_water_set_visibility_for_frame (0000)
00168B10 0010:
	_rasterizer_water_set_visibility_for_window (0000)
00168B20 0010:
	_rasterizer_water_get_visibility_for_window (0000)
00168B30 0220:
	_IDirect3DDevice8_SetRenderState@12 (0000)
00168D50 0060:
	_IDirect3DDevice8_SetTextureStageState@16 (0000)
00168DB0 0010:
	_IDirect3DDevice8_SetVertexShaderConstant@16 (0000)
00168DC0 0020:
	_IDirect3DDevice8_SetVertexData2f@16 (0000)
00168DE0 0010:
	_IDirect3DDevice8_SetVertexData2s@16 (0000)
00168DF0 0010:
	_IDirect3DDevice8_Begin@8 (0000)
00168E00 0010:
	_IDirect3DDevice8_End@4 (0000)
00168E10 0820:
	_rasterizer_water_build_bumpmap (0000)
00169630 08c0:
	_rasterizer_water_draw (0000)
0029CBA0 0030:
	??_C@_0DA@GMAFCPCK@?$CD?$CD?$CD?5ERROR?5rasterizer_water_build@ (0000)
0029CBD0 0043:
	??_C@_0ED@IHGINMLN@ripples?$FL2?$FN?4contibution_factor?5?$CL?5@ (0000)
0029CC18 0043:
	??_C@_0ED@IIOIOBNN@ripples?$FL0?$FN?4contibution_factor?5?$CL?5@ (0000)
0029CC5C 0024:
	??_C@_0CE@CFGOBBBI@ripples?$FLripple_index?$FN?4map_repeat@ (0000)
0029CC80 0037:
	??_C@_0DH@OMMLHAPF@c?3?2halo?2SOURCE?2rasterizer?2xbox?2r@ (0000)
004662E8 0002:
	_water_needs_update_flag (0000)
	_water_visible_for_window_flag (0001)
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/errors.h"
#include "game/game_globals.h"
#include "interface/hud_draw.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps_inlines.h"
#include "math/real_math.h"
#include "rasterizer/common/rasterizer_common.h"
#include "rasterizer/rasterizer.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"
#include "tag_files/tag_groups.h"

#include <math.h>
/* The January object retains out-of-line copies of the D3D inline wrappers.
 * The stock XDK definition of D3DINLINE (static __forceinline) reproduces all
 * nine of them; the real calls below are what instantiates them. */
#include <xtl.h>
#include "rasterizer_xbox.h"
#include "rasterizer/rasterizer_transparent_geometry.h"
#include "rasterizer_xbox_water.h"
#ifdef HALO_LINUX
#include "render_epoch.h" /* HALO_ENV_ONCE */
#endif

/* ---------- constants */

enum
{
	NUMBER_OF_WATER_RIPPLES = 4,
	WATER_BUMPMAP_RESOLUTION = 128,
	_rasterizer_target_water_bumpmap = 6
};

enum
{
	_shader_type_transparent_water = 7
};

enum
{
	_vertex_shader_transparent_water_opacity = 0x14,
	_vertex_shader_transparent_water_reflection = 0x17,
	_vertex_shader_transparent_water_bumpmap = 0x26
};

enum
{
	_shader_transparent_water_base_map_alpha_modulates_reflection_bit,
	_shader_transparent_water_base_map_color_modulates_background_bit,
	_shader_transparent_water_atmospheric_fog_bit,
	_shader_transparent_water_draw_before_fog_bit,
	/* port: a converted Halo 2 level's water (h2_level.c): no depth
	written - what is under it (powerups, effects, transparent objects,
	drawn after the level's transparent geometry) shows through as
	Halo 2's does. No Halo CE shader sets the bit */
	_shader_transparent_water_no_depth_write_bit,
	/* port: a converted Halo 2 level's sea drawn by Halo 2's water_static
	pass (h2_water_pass_draw); its fresnel map in the base map's slot, its
	reflection map a 2D map */
	_shader_transparent_water_h2_pass_bit,
	/* port: its reflection map a 2D map of the sky by azimuth (u, a whole
	turn) and elevation (v, the horizon to the zenith), looked up along the
	eye's reflection; else the Xbox's screen-space map */
	_shader_transparent_water_h2_sky_equirect_bit,
	/* port: its ripple map a sheet of Halo 2's bump flipbook, 4 frames
	across, ripple_scale the frame count (h2_level.c water_maps): the pass
	reads the frame of the moment - one each 0.5 / frames s - at the
	world's x y times 0.2 plus 0.5 (water_static's bump_map constants),
	its level by the pixel's footprint's short axis (as an anisotropic
	filter keeps a sea's ripples at a grazing view; the long axis alone
	averaged the near water flat), its normal flattened by the footprint's
	anisotropy past that level (an anisotropic filter's taps along the long
	axis average a zero-mean noise by 1 / sqrt(taps); one tap read the far
	sea's ripples as sharp beige flecks of the reflection map's horizon) */
	_shader_transparent_water_h2_bump_sheet_bit,
	/* port (h2/render-accuracy): a pool's Halo 2 water_pool pass (H2EK
	pixel_shaders_dx9 water_pool_0.psh: lerp(refraction, reflection,
	fresnel.a), the shader's own fresnel map) - the sea's pass with no sun
	glitter, which the pool's pass has no term for */
	_shader_transparent_water_h2_pool_bit
};

enum
{
	_rasterizer_geometry_no_queue_bit = 1,
	_rasterizer_geometry_sky_bit = 4
};

/* ---------- macros */

#define SHADER_GET_TRANSPARENT_WATER(shader) \
	((struct shader_transparent_water_definition *)shader_get_and_verify_type( \
		(shader), _shader_type_transparent_water))

/* ---------- structures */

struct rasterizer_water_debug_options
{
	byte reserved00[0x1E];
	boolean water;
};

struct transparent_geometry_group
{
	unsigned long geometry_flags;
	byte reserved04[0x8];
	struct shader *shader;
	short shader_permutation_index;
	byte reserved12[0x6E];
	real_plane3d plane;
};

struct water_ripple
{
	byte reserved00[0x4];
	real contibution_factor;
	byte reserved08[0x20];
	real animation_angle;
	real animation_velocity;
	real_point2d map_offset;
	short map_repeats;
	short map_index;
	byte reserved3C[0x10];
};

/* the shader_transparent_water tag definition, from the shader header onwards */
struct shader_transparent_water_definition
{
	struct shader shader;
	unsigned short flags;
	short type;
	byte reserved2C[0x20];
	struct tag_reference base_map;
	byte reserved5C[0x10];
	real_argb_color view_perpendicular_tint_color;
	real_argb_color view_parallel_tint_color;
	byte reserved8C[0x10];
	struct tag_reference reflection_map;
	byte reservedAC[0x10];
	real ripple_animation_angle;
	real ripple_animation_velocity;
	real ripple_scale;
	struct tag_reference ripple_maps;
	short ripple_mipmap_levels;
	short pad0DA;
	real ripple_mipmap_fade_factor;
	real ripple_mipmap_lod_bias;
	byte reserved0E4[0x40];
	struct tag_block ripples;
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

typedef char verify_water_ripple_size[
	sizeof(struct water_ripple) == 0x4C ? 1 : -1];
typedef char verify_water_ripple_animation_angle_offset[
	offsetof(struct water_ripple, animation_angle) == 0x28 ? 1 : -1];
typedef char verify_water_ripple_map_repeats_offset[
	offsetof(struct water_ripple, map_repeats) == 0x38 ? 1 : -1];
typedef char verify_water_definition_flags_offset[
	offsetof(struct shader_transparent_water_definition, flags) == 0x28 ? 1 : -1];
typedef char verify_water_definition_base_map_offset[
	offsetof(struct shader_transparent_water_definition, base_map) == 0x4C ? 1 : -1];
typedef char verify_water_definition_perpendicular_tint_offset[
	offsetof(struct shader_transparent_water_definition, view_perpendicular_tint_color) == 0x6C ? 1 : -1];
typedef char verify_water_definition_parallel_tint_offset[
	offsetof(struct shader_transparent_water_definition, view_parallel_tint_color) == 0x7C ? 1 : -1];
typedef char verify_water_definition_reflection_map_offset[
	offsetof(struct shader_transparent_water_definition, reflection_map) == 0x9C ? 1 : -1];
typedef char verify_water_definition_animation_angle_offset[
	offsetof(struct shader_transparent_water_definition, ripple_animation_angle) == 0xBC ? 1 : -1];
typedef char verify_water_definition_ripple_maps_offset[
	offsetof(struct shader_transparent_water_definition, ripple_maps) == 0xC8 ? 1 : -1];
typedef char verify_water_definition_lod_bias_offset[
	offsetof(struct shader_transparent_water_definition, ripple_mipmap_lod_bias) == 0xE0 ? 1 : -1];
typedef char verify_water_geometry_group_plane_offset[
	offsetof(struct transparent_geometry_group, plane) == 0x80 ? 1 : -1];
typedef char verify_water_definition_mipmap_levels_offset[
	offsetof(struct shader_transparent_water_definition, ripple_mipmap_levels) == 0xD8 ? 1 : -1];
typedef char verify_water_definition_ripples_offset[
	offsetof(struct shader_transparent_water_definition, ripples) == 0x124 ? 1 : -1];
typedef char verify_pixel_shader_definition_size[
	sizeof(struct pixel_shader_definition) == 0xF0 ? 1 : -1];

/* ---------- globals */

boolean water_needs_update_flag = FALSE;
boolean water_visible_for_window_flag = FALSE;

extern struct rasterizer_water_debug_options rasterizer_debug_options;
extern struct rasterizer_window_begin_parameters global_window_parameters;

/* ---------- public code */

void rasterizer_water_set_visibility_for_frame(
	boolean visibility)
{
	water_needs_update_flag = !visibility;
	water_visible_for_window_flag = visibility;

	return;
}

void rasterizer_water_set_visibility_for_window(
	boolean visibility)
{
	water_visible_for_window_flag = visibility;

	return;
}

boolean rasterizer_water_get_visibility_for_window(
	void)
{
	return water_visible_for_window_flag;
}

void rasterizer_water_build_bumpmap(
	struct shader *shader)
{
	struct shader_transparent_water_definition *water;
	struct water_ripple ripples[NUMBER_OF_WATER_RIPPLES];
	real texture_transforms[NUMBER_OF_WATER_RIPPLES][8];
	short mipmap_level_count;
	short ripple_index;
	short mipmap_index;
	real cosine;
	real sine;
	real scale;
	real mysterious_horizontal_offset;
	boolean success;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
		47,
		shader);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
		48,
		global_d3d_device);
	if (rasterizer_debug_options.water)
	{
		water = SHADER_GET_TRANSPARENT_WATER(shader);
		mipmap_level_count = MIN(water->ripple_mipmap_levels, NUMBER_OF_WATER_RIPPLES);

		for (ripple_index = 0; ripple_index < NUMBER_OF_WATER_RIPPLES; ripple_index++)
		{
			if (ripple_index < water->ripples.count)
			{
				ripples[ripple_index] = *TAG_BLOCK_GET_ELEMENT(
					&water->ripples,
					ripple_index,
					struct water_ripple);
			}
			else
			{
				csmemset(&ripples[ripple_index], 0, sizeof(struct water_ripple));
				ripples[ripple_index].map_repeats = 1;
			}
		}

		if (ripples[0].contibution_factor == 0.0f &&
			ripples[1].contibution_factor == 0.0f)
			ripples[1].contibution_factor = 1.0f;
		if (ripples[2].contibution_factor == 0.0f &&
			ripples[3].contibution_factor == 0.0f)
			ripples[3].contibution_factor = 1.0f;

		for (ripple_index = 0; ripple_index < NUMBER_OF_WATER_RIPPLES; ripple_index++)
		{
			rasterizer_set_texture(
				ripple_index,
				0,
				3,
				ripple_index < water->ripples.count ? water->ripple_maps.index : NONE,
				ripples[ripple_index].map_index);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				ripple_index,
				D3DTSS_ADDRESSU,
				D3DTADDRESS_WRAP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				ripple_index,
				D3DTSS_ADDRESSV,
				D3DTADDRESS_WRAP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				ripple_index,
				D3DTSS_MAGFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				ripple_index,
				D3DTSS_MINFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				ripple_index,
				D3DTSS_MIPFILTER,
				D3DTEXF_LINEAR);
		}

		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_CULLMODE,
			D3DCULL_CCW);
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
			D3DRS_ALPHATESTENABLE,
			FALSE);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ZENABLE,
			FALSE);
		IDirect3DDevice8_SetRenderState(
			global_d3d_device,
			D3DRS_ZBIAS,
			0);
		rasterizer_set_vertex_shader_permutation(
			_vertex_shader_transparent_water_bumpmap,
			8,
			0);

		for (ripple_index = 0; ripple_index < NUMBER_OF_WATER_RIPPLES; ripple_index++)
		{
			cosine = (real)cos(ripples[ripple_index].animation_angle);
			sine = (real)sin(ripples[ripple_index].animation_angle);
			match_assert(
				"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
				124,
				ripples[ripple_index].map_repeats>0);
			texture_transforms[ripple_index][0] = (real)ripples[ripple_index].map_repeats;
			texture_transforms[ripple_index][1] = 0.0f;
			texture_transforms[ripple_index][2] = 0.0f;
			texture_transforms[ripple_index][3] =
				global_frame_parameters.game_time_sec * ripples[ripple_index].animation_velocity * cosine +
				ripples[ripple_index].map_offset.x;
			texture_transforms[ripple_index][4] = 0.0f;
			texture_transforms[ripple_index][5] = (real)ripples[ripple_index].map_repeats;
			texture_transforms[ripple_index][6] = 0.0f;
			texture_transforms[ripple_index][7] =
				global_frame_parameters.game_time_sec * ripples[ripple_index].animation_velocity * sine +
				ripples[ripple_index].map_offset.y;
		}
		IDirect3DDevice8_SetVertexShaderConstant(
			global_d3d_device,
			-81,
			texture_transforms,
			8);

		success = TRUE;
		csmemset(&pixel_shader, 0, sizeof(pixel_shader));
		pixel_shader.texture_modes = 0x8421;
		pixel_shader.combiner_count = 0x11004;
		pixel_shader.rgb_inputs[0] = 0x31481149;
		pixel_shader.rgb_outputs[0] = 0xC00;
		pixel_shader.rgb_inputs[1] = 0x314A114B;
		pixel_shader.rgb_outputs[1] = 0xD00;
		pixel_shader.rgb_inputs[2] = 0x31CC11CD;
		pixel_shader.rgb_outputs[2] = 0x30C00;
		pixel_shader.rgb_inputs[3] = 0xCC20A020;
		pixel_shader.rgb_outputs[3] = 0xC00;
		pixel_shader.final_combiner_inputs_abcd = 0x310C0100;
		pixel_shader.final_combiner_inputs_efg = 0;
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
			159,
			ripples[0].contibution_factor + ripples[1].contibution_factor>0.0f);
		match_assert(
			"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
			160,
			ripples[2].contibution_factor + ripples[3].contibution_factor>0.0f);
		pixel_shader.constant_0[0] = real_alpha_to_pixel32(
			ripples[0].contibution_factor /
			(ripples[0].contibution_factor + ripples[1].contibution_factor));
		pixel_shader.constant_0[1] = real_alpha_to_pixel32(
			ripples[2].contibution_factor /
			(ripples[2].contibution_factor + ripples[3].contibution_factor));
		pixel_shader.constant_0[2] = real_alpha_to_pixel32(
			(ripples[0].contibution_factor + ripples[1].contibution_factor) /
			(ripples[0].contibution_factor + ripples[1].contibution_factor +
			ripples[2].contibution_factor + ripples[3].contibution_factor));
		rasterizer_set_pixel_shader(&pixel_shader);
		rasterizer_set_stencil_mode(0);

		for (mipmap_index = 0; mipmap_index < mipmap_level_count; mipmap_index++)
		{
			if (water->ripple_mipmap_levels > 1)
				pixel_shader.final_combiner_constant_0 = real_alpha_to_pixel32(
					(real)mipmap_index / (real)(water->ripple_mipmap_levels - 1) *
					water->ripple_mipmap_fade_factor) | 0x8080FF;
			else
				pixel_shader.final_combiner_constant_0 = 0x7F7FFF;
			rasterizer_set_pixel_shader(&pixel_shader);
			rasterizer_set_target(
				_rasterizer_target_water_bumpmap,
				mipmap_index,
				0,
				FALSE,
				FALSE);

			scale = 1.0f / (real)(WATER_BUMPMAP_RESOLUTION >> mipmap_index);
			mysterious_horizontal_offset = scale * -2.0f;

			if (IDirect3DDevice8_Begin(
				global_d3d_device,
				D3DPT_TRIANGLEFAN) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_Begin(global_d3d_device, D3DPT_TRIANGLEFAN)");
			}

			if (IDirect3DDevice8_SetVertexData2s(
				global_d3d_device,
				4,
				0,
				0) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2s(global_d3d_device, 4, 0, 0)");
			}
			if (IDirect3DDevice8_SetVertexData2f(
				global_d3d_device,
				0,
				scale - 1.0f + mysterious_horizontal_offset,
				scale + 1.0f) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2f(global_d3d_device, VSDE_VERTEX, scale - 1.0f + mysterious_horizontal_offset, scale + 1.0f)");
			}

			if (IDirect3DDevice8_SetVertexData2s(
				global_d3d_device,
				4,
				1,
				0) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2s(global_d3d_device, 4, 1, 0)");
			}
			if (IDirect3DDevice8_SetVertexData2f(
				global_d3d_device,
				0,
				scale + 1.0f + mysterious_horizontal_offset,
				scale + 1.0f) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2f(global_d3d_device, VSDE_VERTEX, scale + 1.0f + mysterious_horizontal_offset, scale + 1.0f)");
			}

			if (IDirect3DDevice8_SetVertexData2s(
				global_d3d_device,
				4,
				1,
				1) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2s(global_d3d_device, 4, 1, 1)");
			}
			if (IDirect3DDevice8_SetVertexData2f(
				global_d3d_device,
				0,
				scale + 1.0f + mysterious_horizontal_offset,
				scale - 1.0f) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2f(global_d3d_device, VSDE_VERTEX, scale + 1.0f + mysterious_horizontal_offset, scale - 1.0f)");
			}

			if (IDirect3DDevice8_SetVertexData2s(
				global_d3d_device,
				4,
				0,
				1) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2s(global_d3d_device, 4, 0, 1)");
			}
			if (IDirect3DDevice8_SetVertexData2f(
				global_d3d_device,
				0,
				scale - 1.0f + mysterious_horizontal_offset,
				scale - 1.0f) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_SetVertexData2f(global_d3d_device, VSDE_VERTEX, scale - 1.0f + mysterious_horizontal_offset, scale - 1.0f)");
			}

			if (IDirect3DDevice8_End(global_d3d_device) >= 0 && success)
			{
				success = TRUE;
			}
			else
			{
				success = FALSE;
				rasterizer_error(
					0,
					"IDirect3DDevice8_End(global_d3d_device)");
			}
		}

		rasterizer_set_target(
			global_window_parameters.rasterizer_target,
			0,
			0,
			FALSE,
			TRUE);
		rasterizer_set_stencil_mode(2);

		if (!success)
			error(2, "### ERROR rasterizer_water_build_bumpmap failed");
	}

	return;
}

#ifdef HALO_LINUX
#include <stdlib.h>
#include "rasterizer/rasterizer_active_camouflage.h"
/* (port) Halo 2's water_static pass for a converted level's sea (flag bit
5, h2_level.c water_maps): the scene drawn so far copied (the distortion
particles' copy), then the water drawn over it by Halo 2's rule - fresnel
x the reflection map + (1 - fresnel) x the scene, both looked up at the
screen's coordinates moved by the ripple normal, plus the sun's glitter,
fogged; the ripple normal this engine's (tex0, the 4 ripple layers'
target), the reflection map the shader's own 2D map (tex3), the fresnel map
the shader's (tex1, in the base map's slot), the scene tex2. The eye vector
and the ripple frame are the water reflection vertex shader's (xT1..3:
the frame's rows, their w the eye vector), as the cube path reads them.
h2u[1]: the bump offset (a fraction of the screen a unit of normal),
whether the copy is upside down, the bump map's world scale; h2u[2]:
toward the sun, the camera's x; h2u[3]: the glitter's strength, the
camera's y, the ripples' reach, the debug view; h2u[4..6]: the camera's forward (w the field of view's
tangent), right (w the aspect) and up (w the camera's height over the
water) - each pixel's eye vector and its ray's length; h2u[7]: the
atmospheric fog's start and opaque distances and greatest density. The ripple lookup is at the world x y where the pixel's ray
meets the water (Halo 2's bump coordinates), the fresnel map along its
radius (the map is radial; its rim's compression noise read around it
made columns) */
extern void (*halo_custom_fragment_program)(const char *source, const float *uniforms, int vec4_count);
extern void (*halo_custom_fragment_program_cg)(const char *body, const float *uniforms, int vec4_count);
boolean h2_shadows_sun_get(real_vector3d *toward);

/* (the Vita's GXM device draws the pass by its Cg twin,
rasterizer_vita_custom_programs.h's vita_h2_water_body - a 2D reflection
map only: its custom programs' maps are 2D) */
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
#include "rasterizer/vita/rasterizer_vita_custom_programs.h"
#else
#define vita_h2_water_body NULL
#define vita_h2_water_sky_body NULL
#define vita_h2_water_pool_body NULL
#endif

static char const h2_water_fragment_source[] =
	"#version 450 core\n"
	"in vec4 xD0;\n"
	"in vec4 xD1;\n"
	"in vec4 xT0;\n"
	"in vec4 xT1;\n"
	"in vec4 xT2;\n"
	"in vec4 xT3;\n"
	"in float xFog;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"uniform sampler2D tex0;\n"
	"uniform sampler2D tex1;\n"
	"uniform sampler2D tex2;\n"
	"uniform sampler2D tex3;\n"
	"uniform vec4 texture_scale[4];\n"
	"uniform vec4 fog_color;\n"

	"uniform vec4 h2u[10];\n"
	"void main()\n"
	"{\n"
	"	vec2 uv = (gl_FragCoord.xy - h2u[0].xy) / max(h2u[0].zw, vec2(1.0));\n"
	"	vec2 ndc = uv * 2.0 - 1.0;\n"
	"	if (h2u[1].y > 0.5) ndc.y = -ndc.y;\n"
	"	vec3 d = normalize(h2u[4].xyz + h2u[5].xyz * (ndc.x * h2u[4].w * h2u[5].w) + h2u[6].xyz * (ndc.y * h2u[4].w));\n"
	"	vec3 e = -d;\n"
	"	float along = h2u[6].w / max(-d.z, 0.001);\n"
	"	vec2 world = vec2(h2u[2].w, h2u[3].g) + d.xy * along;\n"
	"	vec2 tc = world * h2u[1].z;\n"
	"	vec4 b;\n"
	"	if (h2u[8].x > 0.5) {\n"
	"		vec2 sheet = vec2(h2u[8].y, h2u[8].z);\n"
	"		vec2 cell = vec2(mod(h2u[8].w, h2u[8].y), floor(h2u[8].w / h2u[8].y));\n"
	"		vec2 ftc = tc + 0.5;\n"
	"		vec2 px = ftc * float(textureSize(tex0, 0).x) / h2u[8].y;\n"
	"		vec2 ddx = dFdx(px), ddy = dFdy(px);\n"
	"		float lodshort = 0.5 * log2(max(min(dot(ddx, ddx), dot(ddy, ddy)), 1.0));\n"
	"		float lodlong = 0.5 * log2(max(max(dot(ddx, ddx), dot(ddy, ddy)), 1.0));\n"
	"		float lod = clamp(lodshort + h2u[9].w, 0.0, 3.0);\n"
	"		float edge = 0.5 * h2u[8].y / float(textureSize(tex0, 0).x);\n"
	"		b = textureLod(tex0, (cell + clamp(fract(ftc), edge, 1.0 - edge)) / sheet, lod);\n"
	"		b.rgb = mix(vec3(128.0 / 255.0), b.rgb, exp2(-0.5 * h2u[8].z * max(lodlong - lod, 0.0)));\n"
	"	} else b = textureLod(tex0, tc, min(textureQueryLod(tex0, tc).x, 2.0));\n"
	"	vec3 bn = (b.rgb * 255.0 - 128.0) / 127.0;\n"
	"	bn.xy *= h2u[9].x;\n"
	"	bn.xy /= 1.0 + along * h2u[3].b;\n"
	"	vec3 n = normalize(bn);\n"
	"	vec2 off = n.xy * h2u[1].x;\n"
	"	vec2 suv = uv;\n"
	"	if (h2u[1].y > 0.5) { suv.y = 1.0 - suv.y; off.y = -off.y; }\n"
	"	vec3 scene = texture(tex2, clamp(suv + off, vec2(0.002), vec2(0.998))).rgb;\n"
	"	vec3 refl;\n"
	"	vec3 r;\n"
	"	if (h2u[9].y > 0.5) r = reflect(d, n);\n"
	"	else {\n"
	"		vec2 ndc2 = ndc + 2.0 * n.xy * h2u[1].x * vec2(1.0, h2u[1].y > 0.5 ? -1.0 : 1.0);\n"
	"		r = normalize(h2u[4].xyz + h2u[5].xyz * (ndc2.x * h2u[4].w * h2u[5].w) + h2u[6].xyz * (ndc2.y * h2u[4].w));\n"
	"		r.z = -r.z;\n"
	"	}\n"
	"	if (h2u[1].w > 0.5) {\n"
	"		float el = asin(clamp(r.z, 0.02, 1.0)) / 1.5707963;\n"
	"		float az = atan(r.y, r.x) / 6.2831853 + 0.5;\n"
	"		refl = texture(tex3, vec2(az, el)).rgb;\n"
	"	} else refl = texture(tex3, uv + off).rgb;\n"
	"	vec4 f = texture(tex1, vec2(0.5 + 0.5 * min(length(e.xy), 1.0), 0.5));\n"
	"	vec3 fn = normalize(f.rgb * 2.0 - 1.0);\n"
	"	vec3 l = h2u[2].xyz;\n"
	"	float glitter = pow(max(dot(fn, l), 0.0), 8.0);\n"
	"	vec3 c = f.a * refl + (1.0 - f.a) * scene + glitter * h2u[3].r;\n"
	"	float dist = along;\n"
	"	float fogged = clamp((dist - h2u[7].x) / max(h2u[7].y - h2u[7].x, 0.001), 0.0, 1.0) * h2u[7].z;\n"
	"	if (h2u[3].a > 9.5) { fragment_color = vec4(fract(tc), clamp(along / 50.0, 0.0, 1.0), 1.0); return; }\n"
	"	if (h2u[3].a > 8.5) { fragment_color = vec4(textureLod(tex0, vec2(uv.x, 1.0 - uv.y), 0.0).rgb, 1.0); return; }\n"
	"	if (h2u[3].a > 7.5) { fragment_color = vec4(c, 1.0); return; }\n"
	"	if (h2u[3].a > 6.5) { fragment_color = vec4(vec3(fogged), 1.0); return; }\n"
	"	c = mix(c, fog_color.rgb, fogged);\n"
	"	if (h2u[3].a > 5.5) { fragment_color = vec4(b.rgb, 1.0); return; }\n"
	"	if (h2u[3].a > 4.5) { fragment_color = vec4(1.0, 0.0, 1.0, 1.0); return; }\n"
	"	if (h2u[3].a > 3.5) { fragment_color = vec4(refl, 1.0); return; }\n"
	"	if (h2u[3].a > 2.5) { fragment_color = vec4(f.aaa, 1.0); return; }\n"
	"	if (h2u[3].a > 1.5) { fragment_color = vec4(n * 0.5 + 0.5, 1.0); return; }\n"
	"	if (h2u[3].a > 0.5) { fragment_color = vec4(scene, 1.0); return; }\n"
	"	fragment_color = vec4(c, 1.0);\n"
	"}\n";

/* (the same with the reflection a cube - the sky dome's -, looked up along
the eye's reflection off the rippled water: MCC's live sky reflection) */
static char const h2_water_fragment_source_cube[] =
	"#version 450 core\n"
	"in vec4 xD0;\n"
	"in vec4 xD1;\n"
	"in vec4 xT0;\n"
	"in vec4 xT1;\n"
	"in vec4 xT2;\n"
	"in vec4 xT3;\n"
	"in float xFog;\n"
	"layout(location = 0) out vec4 fragment_color;\n"
	"uniform sampler2D tex0;\n"
	"uniform sampler2D tex1;\n"
	"uniform sampler2D tex2;\n"
	"uniform samplerCube tex3;\n"
	"uniform vec4 texture_scale[4];\n"
	"uniform vec4 fog_color;\n"
	"uniform vec4 h2u[10];\n"
	"void main()\n"
	"{\n"
	"	vec2 uv = (gl_FragCoord.xy - h2u[0].xy) / max(h2u[0].zw, vec2(1.0));\n"
	"	vec2 ndc = uv * 2.0 - 1.0;\n"
	"	if (h2u[1].y > 0.5) ndc.y = -ndc.y;\n"
	"	vec3 d = normalize(h2u[4].xyz + h2u[5].xyz * (ndc.x * h2u[4].w * h2u[5].w) + h2u[6].xyz * (ndc.y * h2u[4].w));\n"
	"	vec3 e = -d;\n"
	"	float along = h2u[6].w / max(-d.z, 0.001);\n"
	"	vec2 world = vec2(h2u[2].w, h2u[3].g) + d.xy * along;\n"
	"	vec2 tc = world * h2u[1].z;\n"
	"	vec4 b;\n"
	"	if (h2u[8].x > 0.5) {\n"
	"		vec2 sheet = vec2(h2u[8].y, h2u[8].z);\n"
	"		vec2 cell = vec2(mod(h2u[8].w, h2u[8].y), floor(h2u[8].w / h2u[8].y));\n"
	"		vec2 ftc = tc + 0.5;\n"
	"		vec2 px = ftc * float(textureSize(tex0, 0).x) / h2u[8].y;\n"
	"		vec2 ddx = dFdx(px), ddy = dFdy(px);\n"
	"		float lodshort = 0.5 * log2(max(min(dot(ddx, ddx), dot(ddy, ddy)), 1.0));\n"
	"		float lodlong = 0.5 * log2(max(max(dot(ddx, ddx), dot(ddy, ddy)), 1.0));\n"
	"		float lod = clamp(lodshort + h2u[9].w, 0.0, 3.0);\n"
	"		float edge = 0.5 * h2u[8].y / float(textureSize(tex0, 0).x);\n"
	"		b = textureLod(tex0, (cell + clamp(fract(ftc), edge, 1.0 - edge)) / sheet, lod);\n"
	"		b.rgb = mix(vec3(128.0 / 255.0), b.rgb, exp2(-0.5 * h2u[8].z * max(lodlong - lod, 0.0)));\n"
	"	} else b = textureLod(tex0, tc, min(textureQueryLod(tex0, tc).x, 2.0));\n"
	"	vec3 bn = (b.rgb * 255.0 - 128.0) / 127.0;\n"
	"	bn.xy *= h2u[9].x;\n"
	"	bn.xy /= 1.0 + along * h2u[3].b;\n"
	"	vec3 n = normalize(bn);\n"
	"	vec2 off = n.xy * h2u[1].x;\n"
	"	vec2 suv = uv;\n"
	"	if (h2u[1].y > 0.5) { suv.y = 1.0 - suv.y; off.y = -off.y; }\n"
	"	vec3 scene = texture(tex2, clamp(suv + off, vec2(0.002), vec2(0.998))).rgb;\n"
	"	vec3 r;\n"
	"	if (h2u[9].y > 0.5) r = reflect(d, n);\n"
	"	else {\n"
	"		vec2 ndc2 = ndc + 2.0 * n.xy * h2u[1].x * vec2(1.0, h2u[1].y > 0.5 ? -1.0 : 1.0);\n"
	"		r = normalize(h2u[4].xyz + h2u[5].xyz * (ndc2.x * h2u[4].w * h2u[5].w) + h2u[6].xyz * (ndc2.y * h2u[4].w));\n"
	"		r.z = -r.z;\n"
	"	}\n"
	"	if (r.z < 0.02) r.z = 0.02;\n"
	"	vec3 refl = texture(tex3, r).rgb;\n"
	"	vec4 f = texture(tex1, vec2(0.5 + 0.5 * min(length(e.xy), 1.0), 0.5));\n"
	"	vec3 fn = normalize(f.rgb * 2.0 - 1.0);\n"
	"	vec3 l = h2u[2].xyz;\n"
	"	float glitter = pow(max(dot(fn, l), 0.0), 8.0);\n"
	"	vec3 c = f.a * refl + (1.0 - f.a) * scene + glitter * h2u[3].r;\n"
	"	float dist = along;\n"
	"	float fogged = clamp((dist - h2u[7].x) / max(h2u[7].y - h2u[7].x, 0.001), 0.0, 1.0) * h2u[7].z;\n"
	"	if (h2u[3].a > 9.5) { fragment_color = vec4(fract(tc), clamp(along / 50.0, 0.0, 1.0), 1.0); return; }\n"
	"	if (h2u[3].a > 8.5) { fragment_color = vec4(textureLod(tex0, vec2(uv.x, 1.0 - uv.y), 0.0).rgb, 1.0); return; }\n"
	"	if (h2u[3].a > 7.5) { fragment_color = vec4(c, 1.0); return; }\n"
	"	if (h2u[3].a > 3.5) { fragment_color = vec4(refl, 1.0); return; }\n"
	"	if (h2u[3].a > 2.5) { fragment_color = vec4(f.aaa, 1.0); return; }\n"
	"	if (h2u[3].a > 0.5) { fragment_color = vec4(scene, 1.0); return; }\n"
	"	c = mix(c, fog_color.rgb, fogged);\n"
	"	fragment_color = vec4(c, 1.0);\n"
	"}\n";

/* (the water's tuning switches, read with HALO_ENV_ONCE: getenv walked the
whole environment for each of 12 names at every water draw - two thirds of
the water's game-thread cost at Zanzibar's gate view) */
static float h2_water_env_value(char const *value, float fallback)
{
	return value ? (float)atof(value) : fallback;
}
#define h2_water_env(name, fallback) h2_water_env_value(HALO_ENV_ONCE(name), (fallback))

/* whether the reflection map is a cube (the sky dome's), not a 2D map */
static boolean h2_water_reflection_cube(struct shader_transparent_water_definition const *water)
{
	struct bitmap_group const *group_definition = water->reflection_map.index != NONE ?
		(struct bitmap_group const *)tag_get('bitm', water->reflection_map.index) : NULL;

	return group_definition && group_definition->type == 2;
}

/* whether this device can draw the pass: the desktop's GLSL (either
reflection), or the Vita's Cg twin (a 2D reflection map - Zanzibar's sky by
azimuth and elevation, Beaver Creek's pool's map; a cube - a pool's own -
keeps the cube path, which binds it as a cube). Before: the Vita drew every
such sea by the cube path, which refused the 2D map and drew the default
cube in its place */
static boolean h2_water_pass_possible(struct shader_transparent_water_definition const *water)
{
	if (halo_custom_fragment_program)
		return TRUE;
	return vita_h2_water_body != NULL && halo_custom_fragment_program_cg != NULL && !h2_water_reflection_cube(water);
}

/* the pass drawn, TRUE; FALSE if it cannot be here (no scene copy: the
cube path draws) */
static boolean h2_water_pass_draw(struct transparent_geometry_group *group,
	struct shader_transparent_water_definition *water, short vertex_type, short permutation_index, boolean write_depth)
{
	float uniforms[10][4];
	struct render_fog const *fog = &global_window_parameters.fog;
	real_vector3d sun = { 0.0f, 0.0f, 1.0f };
	struct render_camera const *camera = &global_window_parameters.camera;
	real_vector3d right;
	long width = camera->viewport_bounds.x1 - camera->viewport_bounds.x0;
	long height = camera->viewport_bounds.y1 - camera->viewport_bounds.y0;
	boolean cube;
	int stage;

	/* (the scene was copied before the ripples were bound: the caller.
	The fresnel map, clamped; the scene; the reflection map, repeating) */
	rasterizer_set_texture(1, 0, 0, water->base_map.index, group->shader_permutation_index);
	rasterizer_distortion_set_texture(2);
	/* (the reflection: the sky dome's cube, or the shader's 2D map) */
	cube = h2_water_reflection_cube(water);
	rasterizer_set_texture(3, cube ? 2 : 0, 0, water->reflection_map.index, group->shader_permutation_index);
	for (stage = 1; stage < 4; stage += 2)
	{
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_ADDRESSU, stage == 1 ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_ADDRESSV,
			stage == 1 || TEST_FLAG(water->flags, _shader_transparent_water_h2_sky_equirect_bit) ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
	}
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
	SetRenderStateSmart(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
	/* (Halo 2's water_static blend - src x (1 - dst alpha) + dst x dst
	alpha - where a water edge wrote the frame's alpha this frame
	(rasterizer_xbox_transparent_geometry.c: the shore's alpha_fade strip,
	the alpha cleared to 0 elsewhere): the sea fades out over the wet sand.
	Without one, no blend, as before) */
	{
		extern boolean rasterizer_h2_water_edge_drawn;

		if (rasterizer_h2_water_edge_drawn)
		{
			SetRenderStateSmart(D3DRS_ALPHABLENDENABLE, TRUE);
			SetRenderStateSmart(D3DRS_SRCBLEND, D3DBLEND_INVDESTALPHA);
			SetRenderStateSmart(D3DRS_DESTBLEND, D3DBLEND_DESTALPHA);
			SetRenderStateSmart(D3DRS_BLENDOP, D3DBLENDOP_ADD);
		}
		else
			SetRenderStateSmart(D3DRS_ALPHABLENDENABLE, FALSE);
	}
	SetRenderStateSmart(D3DRS_ALPHATESTENABLE, FALSE);
	SetRenderStateSmart(D3DRS_ZENABLE, TRUE);
	SetRenderStateSmart(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	SetRenderStateSmart(D3DRS_ZWRITEENABLE, write_depth);
	rasterizer_set_vertex_shader_permutation(_vertex_shader_transparent_water_reflection, vertex_type, permutation_index);
	/* (the device binds a stage's texture by the pixel shader's texture
	modes: all four project2d (0x01 each; 0x11 binds none) - d3d8_gl.c bind_textures) */
	{
		struct pixel_shader_definition pixel_shader;

		csmemset(&pixel_shader, 0, sizeof(pixel_shader));
		pixel_shader.texture_modes = 0x01 | (0x01 << 5) | (0x01 << 10) | (0x01 << 15);
		rasterizer_set_pixel_shader(&pixel_shader);
	}
	h2_shadows_sun_get(&sun);
	/* (the texbem offset: Halo 2's is a pass constant the H2EK does not
	list; 0.02 of the screen a unit of normal reads as MCC's soft wobble
	(owner3 065529's near water), 0.03 as a cell texture over the softened
	sky map - runs/r6f vs r6g) */
	uniforms[0][0] = h2_water_env("HALO_H2_WATER_BUMP", 0.02f);
	/* (the copy upside down to the fragment's place: GL's to
	gl_FragCoord, and on the Vita's hardware the GXM device's to its WPOS too
	- read unflipped, the dev Vita's sea showed the scene above it mirrored
	under the horizon. Vita3K, where the distortion particles' flip 0 was
	checked, shows its copy the other way up) */
	uniforms[0][1] = h2_water_env("HALO_H2_DISTORTION_FLIP", 1.0f);
	/* (the bump map at the world's x y times its scale: Halo 2's 0.2 - one
	repeat each 5 units; the ripple target repeats as the ripple map does) */
	uniforms[0][2] = h2_water_env("HALO_H2_WATER_BUMP_SCALE", 0.2f);
	uniforms[0][3] = TEST_FLAG(water->flags, _shader_transparent_water_h2_sky_equirect_bit) ? 1.0f : 0.0f;
	uniforms[1][0] = sun.i;
	uniforms[1][1] = sun.j;
	uniforms[1][2] = sun.k;
	uniforms[1][3] = camera->position.x;
	uniforms[2][0] = TEST_FLAG(water->flags, _shader_transparent_water_h2_pool_bit) ? 0.0f : h2_water_env("HALO_H2_WATER_GLITTER", 0.6f);
	uniforms[2][1] = camera->position.y;
	/* (the ripples' tilt eased with the ray's length, as a bump map's finer
	mips average out to flat with distance - this engine's ripple target
	has 4 levels, its last pre-faded: read past level 2 it drew a hard band
	across the sea where the level changed) */
	uniforms[2][2] = 1.0f / h2_water_env("HALO_H2_WATER_RIPPLE_REACH", 60.0f);
	uniforms[2][3] = h2_water_env("HALO_H2_WATER_PASS_DEBUG", 0.0f);
	/* (the eye vector of each pixel from the camera: forward, right and up,
	the vertical field of view's tangent, the viewport's aspect - the water
	is flat, no world position is needed) */
	/* (the view's basis: the camera's forward and up, right across them;
	the rays' spread the vertical field of view's tangent and the
	viewport's aspect. The target the fragment sees is upside down (the
	scene copy is flipped the same way, HALO_H2_DISTORTION_FLIP), so the
	program turns ndc.y over: unturned, the rays fanned from a horizon 150
	px under the real one and the near sea read the bump map 50 wu away -
	flat, its ripples only in a band by the horizon) */
	cross_product3d(&camera->forward, &camera->up, &right);
	uniforms[3][0] = camera->forward.i, uniforms[3][1] = camera->forward.j, uniforms[3][2] = camera->forward.k;
	uniforms[3][3] = (float)tan(camera->vertical_field_of_view * 0.5f);
	uniforms[4][0] = right.i, uniforms[4][1] = right.j, uniforms[4][2] = right.k;
	uniforms[4][3] = height > 0 ? (float)width / (float)height : 1.0f;
	uniforms[5][0] = camera->up.i, uniforms[5][1] = camera->up.j, uniforms[5][2] = camera->up.k;
	/* (Halo 2 fogs its water by the atmospheric fog (its pass's FOG term):
	the frame's atmospheric fog - its start and opaque distances, its
	greatest density, the device's fog colour - over the ray's length to the
	water plane (the camera's height over it along the ray). This engine's
	water vertex shader hands the fragment no fog) */
	uniforms[5][3] = magnitude3d(&group->plane.n) > 0.0f ?
		(float)fabs((double)(dot_product3d((real_vector3d const *)&camera->position, &group->plane.n) - group->plane.d)) : 0.0f;
	uniforms[6][0] = fog->atmospheric_minimum_distance;
	uniforms[6][1] = fog->atmospheric_maximum_distance;
	uniforms[6][2] = TEST_FLAG(water->flags, _shader_transparent_water_atmospheric_fog_bit) ? fog->atmospheric_maximum_density : 0.0f;
	/* (the bump sheet's width in texels: the Vita's Cg program's textureSize, below) */
	uniforms[6][3] = 0.0f;
	/* (the bump flipbook's sheet: its frame count, 4 across, the sheet's
	rows (8: h2_level.c), the frame of the moment - Halo 2's bitmap index
	animation runs the frames once each 0.5 s) */
	uniforms[7][0] = uniforms[7][1] = uniforms[7][2] = uniforms[7][3] = 0.0f;
	if (TEST_FLAG(water->flags, _shader_transparent_water_h2_bump_sheet_bit) && water->ripple_scale >= 2.0f && water->ripple_scale <= 32.0f)
	{
		float frames = (float)(long)water->ripple_scale;
		float period = h2_water_env("HALO_H2_WATER_FRAME_PERIOD", 0.5f);
		float phase = global_frame_parameters.game_time_sec / (period > 0.0f ? period : 0.5f);

		phase -= (float)floor(phase);
		uniforms[7][0] = frames;
		uniforms[7][1] = 4.0f;
		uniforms[7][2] = 8.0f;
		uniforms[7][3] = (float)(long)(phase * frames);
		if (uniforms[7][3] >= frames)
			uniforms[7][3] = frames - 1.0f;
		{
			struct bitmap_data *sheet = water->ripple_maps.index != NONE ? bitmap_group_get_bitmap_from_sequence(water->ripple_maps.index, 0, 0) : NULL;

			if (sheet)
				uniforms[6][3] = (float)sheet->width;
		}
		/* (the sheet itself at stage 0, in the ripple target's place) */
		rasterizer_set_texture(0, 0, 0, water->ripple_maps.index, 0);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
		/* (every level reachable: a stage's mip floor and bias left by an
		earlier draw clamp textureLod too) */
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MAXMIPLEVEL, 0);
		IDirect3DDevice8_SetTextureStageState(global_d3d_device, 0, D3DTSS_MIPMAPLODBIAS, 0);
	}
	/* (the bump's tilt times a gain: Halo 2's pass scales its bump by the
	texbem matrix (pass constants the H2EK does not list); 1 reads the
	map as it is) */
	uniforms[8][0] = h2_water_env("HALO_H2_WATER_BUMP_GAIN", 0.5f);   /* (the bump map as it is: MCC's soft wobble; 3 read as high-contrast blotches) */
	/* (the reflection along the ray off the tilted normal, at half the
	bump's tilt, over a sharp sky map: Halo 2 reads a live mirror of the sky
	at a texbem offset, and that is what comes nearest it against the tag
	build. The shader tested the sheet's width for this flag, so this path
	ran all along, over a sky blurred to hide its cells: the map's narrow
	horizon band cut each ripple into blocks. HALO_H2_WATER_REFLECT_PHYSICAL=0
	the flat water's mirror moved on screen: too still at any strength) */
	uniforms[8][1] = h2_water_env("HALO_H2_WATER_REFLECT_PHYSICAL", 1.0f);
	uniforms[8][2] = h2_water_env("HALO_H2_WATER_ANISO_FLATTEN", 1.0f);   /* (the far ripples flattened by the footprint's anisotropy, 1 = 1/sqrt(taps); 0 as before) */
	uniforms[8][3] = h2_water_env("HALO_H2_WATER_LOD_BIAS", 0.0f);
	if (halo_custom_fragment_program)
	{
		halo_custom_fragment_program(cube ? h2_water_fragment_source_cube : h2_water_fragment_source, &uniforms[0][0], 9);
		rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
		halo_custom_fragment_program(NULL, NULL, 0);
		return TRUE;
	}
	/* (the Cg twin: the fog colour its own value, the GL program's
	fog_color - the device's D3DRS_FOGCOLOR) */
	{
		unsigned long fog_color = (unsigned long)D3D__RenderState[D3DRS_FOGCOLOR];

		uniforms[9][0] = (float)((fog_color >> 16) & 0xFF) / 255.0f;
		uniforms[9][1] = (float)((fog_color >> 8) & 0xFF) / 255.0f;
		uniforms[9][2] = (float)(fog_color & 0xFF) / 255.0f;
		uniforms[9][3] = 0.0f;
	}
	/* (HALO_H2_WATER_SPECIALIZED=1: the body's common cases as programs of
	their own - the copy turned over, no debug view, the reflection off the
	tilted normal: the sky's or a pool's map, rasterizer_vita_custom_programs.h
	- ~6.5 ms less GPU with the sea filling the dev Vita's screen. Off by
	default: not bit-identical to the general body - with the same history,
	4 pixels of 522,240 a frame 1 level apart - and the sea refracts the
	previous frame's sea where nothing is drawn under it, so a frame's
	sub-level difference settles up to 6 levels apart near the camera
	(perf9-runs/NOTES.md). Read live) */
	{
		char const *body = vita_h2_water_body;
		char const *specialized = HALO_ENV_ONCE("HALO_H2_WATER_SPECIALIZED");

		if (specialized && atoi(specialized) != 0 &&
			uniforms[0][1] > 0.5f && !(uniforms[2][3] > 0.5f) && uniforms[8][1] > 0.5f)
			body = uniforms[0][3] > 0.5f ? vita_h2_water_sky_body : vita_h2_water_pool_body;
		halo_custom_fragment_program_cg(body, &uniforms[0][0], 10);
	}
	rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
	halo_custom_fragment_program_cg(NULL, NULL, 0);
	return TRUE;
}
#endif

/* (perf probe: the water draw's passes timed on their own, render.c) */
extern void halo_render_subphase_begin(int id, const char *name);
extern void halo_render_subphase_end(int id);

void rasterizer_water_draw(
	struct transparent_geometry_group const *group)
{
	struct shader_transparent_water_definition *water;
	real_rgb_color tint_color;
	short vertex_type;
	short permutation_index;
	boolean write_depth;
#ifdef HALO_LINUX
	boolean h2_pass = FALSE;
#endif
	boolean draw_depth_only;
	real reflection_amount;
	union
	{
		real value;
		unsigned long bits;
	} mipmap_lod_bias;

	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
		238,
		group);
	match_assert(
		"c:\\halo\\SOURCE\\rasterizer\\xbox\\rasterizer_xbox_water.c",
		239,
		global_d3d_device);
	if (rasterizer_debug_options.water)
	{
		halo_render_subphase_begin(52, "tg_w_pre");
		water = SHADER_GET_TRANSPARENT_WATER(group->shader);
		permutation_index = shader_get_vertex_shader_permutation(group->shader);
		vertex_type = rasterizer_transparent_geometry_get_primary_vertex_type(group);
		draw_depth_only = TEST_FLAG(water->flags, _shader_transparent_water_draw_before_fog_bit) &&
			!TEST_FLAG(group->geometry_flags, _rasterizer_geometry_no_queue_bit) &&
			!TEST_FLAG(group->geometry_flags, _rasterizer_geometry_sky_bit);
		if (draw_depth_only)
		{
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_CULLMODE,
				D3DCULL_NONE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_COLORWRITEENABLE,
				0);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ALPHABLENDENABLE,
				FALSE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ALPHATESTENABLE,
				FALSE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZENABLE,
				TRUE);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZFUNC,
				D3DCMP_LESSEQUAL);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_ZWRITEENABLE,
				TRUE);
			rasterizer_set_vertex_shader_permutation(
				_vertex_shader_transparent_water_opacity,
				vertex_type,
				permutation_index);
			csmemset(&pixel_shader, 0, sizeof(pixel_shader));
			pixel_shader.combiner_count = 1;
			rasterizer_set_pixel_shader(&pixel_shader);
			halo_render_subphase_begin(41, "tg_w_depth");
			rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
			halo_render_subphase_end(41);
		}
		else
		{
			write_depth = !TEST_FLAG(group->geometry_flags, _rasterizer_geometry_sky_bit) &&
				!TEST_FLAG(water->flags, _shader_transparent_water_draw_before_fog_bit) &&
				!TEST_FLAG(water->flags, _shader_transparent_water_no_depth_write_bit);
			if (water_needs_update_flag)
			{
				{
					/* (perf probe: the ripple map's render-to-texture on its own) */
					extern void halo_render_subphase_begin(int id, const char *name);
					extern void halo_render_subphase_end(int id);

					halo_render_subphase_begin(49, "tg_water_bump");
					rasterizer_water_build_bumpmap(group->shader);
					halo_render_subphase_end(49);
				}
				water_needs_update_flag = FALSE;
			}

			if (TEST_FLAG(water->flags, _shader_transparent_water_base_map_alpha_modulates_reflection_bit))
			{
				rasterizer_set_texture(
					0,
					0,
					1,
					water->base_map.index,
					group->shader_permutation_index);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_ADDRESSU,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_ADDRESSV,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_MAGFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_MINFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_MIPFILTER,
					D3DTEXF_LINEAR);
				rasterizer_set_texture_direct(
					1,
					global_rasterizer_data->vector_normalization.index,
					0);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					1,
					D3DTSS_ADDRESSU,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					1,
					D3DTSS_ADDRESSV,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					1,
					D3DTSS_ADDRESSW,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					1,
					D3DTSS_MAGFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					1,
					D3DTSS_MINFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					1,
					D3DTSS_MIPFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_CULLMODE,
					D3DCULL_NONE);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_COLORWRITEENABLE,
					D3DCOLORWRITEENABLE_ALPHA);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ALPHABLENDENABLE,
					FALSE);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ALPHATESTENABLE,
					FALSE);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ZENABLE,
					TRUE);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ZFUNC,
					D3DCMP_LESSEQUAL);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_ZWRITEENABLE,
					write_depth);
				rasterizer_set_vertex_shader_permutation(
					_vertex_shader_transparent_water_opacity,
					vertex_type,
					permutation_index);
				csmemset(&pixel_shader, 0, sizeof(pixel_shader));
				pixel_shader.texture_modes = 0x61;
				pixel_shader.combiner_count = 2;
				pixel_shader.constant_0[0] = real_alpha_to_pixel32(
					water->view_perpendicular_tint_color.alpha);
				pixel_shader.constant_1[0] = real_alpha_to_pixel32(
					water->view_parallel_tint_color.alpha);
				pixel_shader.alpha_inputs[0] = 0x29120911;
				pixel_shader.alpha_outputs[0] = 0xC00;
				pixel_shader.alpha_inputs[1] = 0x1C180000;
				pixel_shader.alpha_outputs[1] = 0xC0;
				pixel_shader.final_combiner_inputs_abcd = 0;
				pixel_shader.final_combiner_inputs_efg = 0x1C00;
				rasterizer_set_pixel_shader(&pixel_shader);
				halo_render_subphase_begin(42, "tg_w_opacity");
				rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
				halo_render_subphase_end(42);
			}

			if (TEST_FLAG(water->flags, _shader_transparent_water_base_map_color_modulates_background_bit))
			{
				rasterizer_set_texture(
					0,
					0,
					1,
					water->base_map.index,
					group->shader_permutation_index);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_ADDRESSU,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_ADDRESSV,
					D3DTADDRESS_CLAMP);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_MAGFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_MINFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetTextureStageState(
					global_d3d_device,
					0,
					D3DTSS_MIPFILTER,
					D3DTEXF_LINEAR);
				IDirect3DDevice8_SetRenderState(
					global_d3d_device,
					D3DRS_CULLMODE,
					D3DCULL_NONE);
				SetRenderStateSmart(
					D3DRS_COLORWRITEENABLE,
					D3DCOLORWRITEENABLE_RED |
					D3DCOLORWRITEENABLE_GREEN |
					D3DCOLORWRITEENABLE_BLUE);
				SetRenderStateSmart(D3DRS_ALPHABLENDENABLE, TRUE);
				SetRenderStateSmart(D3DRS_SRCBLEND, D3DBLEND_ZERO);
				SetRenderStateSmart(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
				SetRenderStateSmart(D3DRS_BLENDOP, D3DBLENDOP_ADD);
				SetRenderStateSmart(D3DRS_ALPHATESTENABLE, FALSE);
				SetRenderStateSmart(D3DRS_ZENABLE, TRUE);
				SetRenderStateSmart(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
				SetRenderStateSmart(D3DRS_ZWRITEENABLE, write_depth);
				rasterizer_set_vertex_shader_permutation(
					_vertex_shader_transparent_water_opacity,
					vertex_type,
					permutation_index);
				csmemset(&pixel_shader, 0, sizeof(pixel_shader));
				pixel_shader.texture_modes = 1;
				pixel_shader.combiner_count = 1;
				pixel_shader.final_combiner_inputs_abcd =
					(TEST_FLAG(water->flags, _shader_transparent_water_atmospheric_fog_bit) ? 0x13 : 0) << 24 |
					0x200800;
				rasterizer_set_pixel_shader(&pixel_shader);
				halo_render_subphase_begin(43, "tg_w_base");
				rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
				halo_render_subphase_end(43);
			}

#ifdef HALO_LINUX
			/* (port) Halo 2's pass: the scene copied first - the copy draws
			through stage 0, which the ripples take below */
			h2_pass = TEST_FLAG(water->flags, _shader_transparent_water_h2_pass_bit) &&
				!HALO_ENV_ONCE("HALO_H2_WATER_PASS_OFF") && h2_water_pass_possible(water) &&
				rasterizer_distortion_particles_copy_screen();
#endif
			halo_render_subphase_end(52);
			halo_render_subphase_begin(46, "tg_w_bumptex");
			rasterizer_set_target_as_texture(
				0,
				_rasterizer_target_water_bumpmap,
				MIN(water->ripple_mipmap_levels, NUMBER_OF_WATER_RIPPLES));
			halo_render_subphase_end(46);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_ADDRESSU,
				D3DTADDRESS_WRAP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_ADDRESSV,
				D3DTADDRESS_WRAP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_MAGFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_MINFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_MIPFILTER,
				D3DTEXF_LINEAR);
			halo_render_subphase_begin(53, "tg_w_refltex");
#ifdef HALO_LINUX
			if (!h2_pass)
#endif
			rasterizer_set_texture(
				3,
				2,
				0,
				water->reflection_map.index,
				group->shader_permutation_index);
			halo_render_subphase_end(53);
			halo_render_subphase_begin(54, "tg_w_states");
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				3,
				D3DTSS_ADDRESSU,
				D3DTADDRESS_CLAMP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				3,
				D3DTSS_ADDRESSV,
				D3DTADDRESS_CLAMP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				3,
				D3DTSS_ADDRESSW,
				D3DTADDRESS_CLAMP);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				3,
				D3DTSS_MAGFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				3,
				D3DTSS_MINFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				3,
				D3DTSS_MIPFILTER,
				D3DTEXF_LINEAR);
			IDirect3DDevice8_SetRenderState(
				global_d3d_device,
				D3DRS_CULLMODE,
				D3DCULL_NONE);
			SetRenderStateSmart(
				D3DRS_COLORWRITEENABLE,
				D3DCOLORWRITEENABLE_RED |
				D3DCOLORWRITEENABLE_GREEN |
				D3DCOLORWRITEENABLE_BLUE);
			SetRenderStateSmart(
				D3DRS_ALPHABLENDENABLE,
				!TEST_FLAG(group->geometry_flags, _rasterizer_geometry_sky_bit));
			SetRenderStateSmart(
				D3DRS_SRCBLEND,
				TEST_FLAG(water->flags, _shader_transparent_water_base_map_alpha_modulates_reflection_bit)
					? D3DBLEND_DESTALPHA
					: D3DBLEND_ONE);
			SetRenderStateSmart(D3DRS_DESTBLEND, D3DBLEND_ONE);
			SetRenderStateSmart(D3DRS_BLENDOP, D3DBLENDOP_ADD);
			SetRenderStateSmart(D3DRS_ALPHATESTENABLE, FALSE);
			SetRenderStateSmart(D3DRS_ZENABLE, TRUE);
			SetRenderStateSmart(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
			SetRenderStateSmart(D3DRS_ZWRITEENABLE, write_depth);
			rasterizer_set_vertex_shader_permutation(
				_vertex_shader_transparent_water_reflection,
				vertex_type,
				permutation_index);

			{
				real vertex_constants[3][4] =
				{
					{
						water->ripple_scale,
						water->ripple_scale,
						(real)cos(water->ripple_animation_angle) *
							water->ripple_animation_velocity * global_frame_parameters.game_time_sec,
						(real)sin(water->ripple_animation_angle) *
							water->ripple_animation_velocity * global_frame_parameters.game_time_sec
					},
					{ 0.0f, 0.0f, 0.0f, 0.0f },
					{ 0.0f, 0.0f, 0.0f, 0.0f }
				};

				IDirect3DDevice8_SetVertexShaderConstant(
					global_d3d_device,
					-84,
					vertex_constants,
					3);
			}

#ifdef HALO_LINUX
			/* (port) a converted Halo 2 level's sea: Halo 2's own pass */
			if (h2_pass && h2_water_pass_draw(group, water, vertex_type, permutation_index, write_depth))
				return;
#endif
			csmemset(&pixel_shader, 0, sizeof(pixel_shader));
			pixel_shader.texture_modes = 0x64621;
			pixel_shader.dot_mapping = 0x111;
			if (TEST_FLAG(water->flags, _shader_transparent_water_atmospheric_fog_bit))
			{
				pixel_shader.combiner_count = 4;
				pixel_shader.rgb_inputs[0] = 0x0B0B0120;
				pixel_shader.rgb_outputs[0] = 0xCD;
				pixel_shader.rgb_inputs[1] = 0x0C0C0000;
				pixel_shader.rgb_outputs[1] = 0xC0;
				pixel_shader.rgb_inputs[2] = 0x0C0C0000;
				pixel_shader.rgb_outputs[2] = 0xC0;
				pixel_shader.rgb_inputs[3] = 0x2D0C0D0B;
				pixel_shader.rgb_outputs[3] = 0xC00;
				pixel_shader.final_combiner_inputs_abcd = 0x330C0000;
			}
			else
			{
				pixel_shader.combiner_count = 2;
				pixel_shader.rgb_inputs[0] = 0x0B0B0120;
				pixel_shader.rgb_outputs[0] = 0xCD;
				pixel_shader.rgb_inputs[1] = 0x0C0C0000;
				pixel_shader.rgb_outputs[1] = 0xC0;
				pixel_shader.final_combiner_inputs_abcd = 0x2D0F0B00;
				pixel_shader.final_combiner_inputs_efg = 0x0C0C0000;
			}

			if (magnitude3d(&group->plane.n) > 0.0f)
			{
				struct render_camera const *camera = &global_window_parameters.camera;

				reflection_amount = PIN(
					-dot_product3d(&camera->forward, &group->plane.n),
					0.0f,
					1.0f);
				tint_color.red = (1.0f - reflection_amount) * water->view_parallel_tint_color.red +
					reflection_amount * water->view_perpendicular_tint_color.red;
				tint_color.green = (1.0f - reflection_amount) * water->view_parallel_tint_color.green +
					reflection_amount * water->view_perpendicular_tint_color.green;
				tint_color.blue = (1.0f - reflection_amount) * water->view_parallel_tint_color.blue +
					reflection_amount * water->view_perpendicular_tint_color.blue;
				pixel_shader.constant_0[0] = real_rgb_color_to_pixel32(&tint_color);
			}
			else
			{
				pixel_shader.constant_0[0] = 0xFFFFFF;
			}
			rasterizer_set_pixel_shader(&pixel_shader);

			mipmap_lod_bias.value = -water->ripple_mipmap_lod_bias;
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_MIPMAPLODBIAS,
				mipmap_lod_bias.bits);
			halo_render_subphase_end(54);
			halo_render_subphase_begin(44, "tg_w_reflect");
			rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
			halo_render_subphase_end(44);
			halo_render_subphase_begin(55, "tg_w_post");
			IDirect3DDevice8_SetTextureStageState(
				global_d3d_device,
				0,
				D3DTSS_MIPMAPLODBIAS,
				0);
		}
		halo_render_subphase_end(55);
	}

	return;
}

/* ---------- private code */
