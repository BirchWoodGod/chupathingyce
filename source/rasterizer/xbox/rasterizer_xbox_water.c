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
	_shader_transparent_water_h2_pool_bit,
	/* port (h3/pc-acc2): a made Halo 3 level's water drawn by Halo 3's own
	water shading (h3_water_pass_draw, the desktop's); its values the level's
	(h3_level.h h3_level_water), which of them in the flags' bits 12 to 14 */
	_shader_transparent_water_h3_pass_bit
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

/* (port) Halo 3's water (a made Halo 3 level's, the desktop's): Halo 3's
own water shading (the H3EK's water_shading.fx, read for its rules) run on
the map's own values (h3_level.c water_gather) -
 - the waves: the wave slope array's slices (tex0, a sheet of them 4 across:
   two slices blended by time_warp, the array wrapping) read three times -
   the main waves at the mesh's texture coordinates through the displacement
   array's transform, the auxiliary ones through the slope array's (scrolled
   by its animated translation), the detail at the main ones' scaled -, each
   restored to the slope range and weighed by the square roots of the wave
   heights times the global shape (the shape map's red, or the water's depth);
 - the colour: the water colour texture (tex1) or the pure colour, seen
   through the water as far as its murkiness lets (the scene's copy, tex2,
   read at the screen's place moved by the slopes; the scene's depth, tex4,
   gives the bed's place: how much water the ray crosses);
 - the reflection: the environment cube (tex8: tex3's with mips) along the eye's reflection
   off the waves, its alpha above sunspot_cut the sun's spot, times the
   reflection coefficient; mixed in by Halo 3's fresnel term;
 - the bank: the water fading to the bed over bankalpha_infuence_depth of
   depth; the foam (tex5, read twice at its two transforms) where the shape
   map's blue paints it or a ripple leaves it;
 - ripples (tex7: the ripple buffer's slopes and foam, h3_ripples.c) when
   there is one.
Not here: the vertex displacement (Halo 3 tessellates its water on the
Xbox 360 only; MCC's water is flat too), so no foam by wave height; the
lightmap's light on the water at each pixel (its mean over the water's
vertices instead, h2u[24]).
h2u[1] the camera's place and the time; [2..4] its forward (w the field of
view's tangent), right (w the aspect) and up (w whether the copy is upside
down); the rest the shader's values (below). The scene's colours are this
engine's drawn ones (gamma 2, as Halo 3's LDR target): squared to mix,
rooted to draw; the cube's are read as they are (Valhalla's lake against
halo3_tag_test: 130 159 204 there, 161 175 191 so, 79 99 111 squared -
HALO_H3_WATER_CUBE_GAMMA=2). HALO_H3_WATER_PASS=0: the water as before */
#include "h3_level.h"

extern void (*halo_custom_fragment_extra)(int slot, int stage, int wrap);
/* the ripple buffer bound at stage 0, its centre and radius out; FALSE when
there is none */
static boolean h3_ripples_buffer(float center_and_radius[4])
{
	center_and_radius[0] = center_and_radius[1] = center_and_radius[2] = center_and_radius[3] = 0.0f;
	return FALSE;
}

static char const h3_water_fragment_source[] =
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
	"uniform sampler2D tex4;\n"
	"uniform sampler2D tex5;\n"
	"uniform sampler2D tex6;\n"
	"uniform sampler2D tex7;\n"
	"uniform samplerCube tex8;\n"
	"uniform vec4 texture_scale[4];\n"
	"uniform vec4 fog_color;\n"
	"uniform vec4 h2u[25];\n"
	"vec2 cell(vec2 tc, float i, float lod)\n"
	"{\n"
	"	vec2 c = vec2(mod(i, 4.0), floor(i / 4.0));\n"
	"	float texels = max(float(textureSize(tex0, 0).x) * 0.25 / exp2(ceil(lod)), 1.0);\n"
	"	float edge = 0.5 / texels;\n"
	"	vec2 f = clamp(fract(tc), edge, 1.0 - edge);\n"
	"	return textureLod(tex0, (c + f) * 0.25, lod).rg * (255.0 / 254.0);\n"
	"}\n"
	"vec2 slopes(vec2 tc, float z)\n"
	"{\n"
	"	float n = h2u[7].z;\n"
	"	float s = fract(z) * n;\n"
	"	float i0 = min(floor(s), n - 1.0);\n"
	"	float i1 = i0 + 1.0 >= n ? 0.0 : i0 + 1.0;\n"
	"	vec2 px = tc * float(textureSize(tex0, 0).x) * 0.25;\n"
	"	vec2 dx = dFdx(px), dy = dFdy(px);\n"
	"	float lod = clamp(0.5 * log2(max(max(dot(dx, dx), dot(dy, dy)), 1.0)), 0.0, 7.0);\n"
	"	vec2 v = mix(cell(tc, i0, lod), cell(tc, i1, lod), s - i0);\n"
	"	return v * h2u[8].xy - 0.5 * h2u[8].xy;\n"
	"}\n"
	"float view_depth(float d)\n"
	"{\n"
	"	return h2u[10].z * h2u[10].w / (h2u[10].w - d * (h2u[10].w - h2u[10].z));\n"
	"}\n"
	"vec3 view_ray(vec2 uv)\n"
	"{\n"
	"	vec2 ndc = uv * 2.0 - 1.0;\n"
	"	if (h2u[4].w > 0.5) ndc.y = -ndc.y;\n"
	"	return h2u[2].xyz + h2u[3].xyz * (ndc.x * h2u[2].w * h2u[3].w) + h2u[4].xyz * (ndc.y * h2u[2].w);\n"
	"}\n"
	"vec3 scene_at(vec2 uv)\n"
	"{\n"
	"	vec2 suv = uv;\n"
	"	if (h2u[4].w > 0.5) suv.y = 1.0 - suv.y;\n"
	"	vec3 c = texture(tex2, clamp(suv, vec2(0.002), vec2(0.998))).rgb;\n"
	"	return c * c;\n"
	"}\n"
	"float depth_at(vec2 uv)\n"
	"{\n"
	"	return texelFetch(tex4, ivec2(clamp(uv, vec2(0.0), vec2(0.9999)) * h2u[0].zw + h2u[0].xy), 0).r;\n"
	"}\n"
	"void main()\n"
	"{\n"
	"	vec2 uv = (gl_FragCoord.xy - h2u[0].xy) / max(h2u[0].zw, vec2(1.0));\n"
	"	vec3 ray = view_ray(uv);\n"
	"	vec3 camera = h2u[1].xyz;\n"
	"	vec3 P = camera + ray * view_depth(gl_FragCoord.z);\n"
	"	vec3 inc = camera - P;\n"
	"	float dist = max(length(inc), 0.0001);\n"
	"	inc /= dist;\n"
	"	float mip = max(dist / h2u[9].w, 1.0);\n"
	"	vec3 T = vec3(xT1.x, xT2.x, xT3.x), B = vec3(xT1.y, xT2.y, xT3.y), N = vec3(xT1.z, xT2.z, xT3.z);\n"
	"	if (dot(N, N) < 0.01 || dot(T, T) < 0.01 || dot(B, B) < 0.01) { T = vec3(1.0, 0.0, 0.0); B = vec3(0.0, 1.0, 0.0); N = vec3(0.0, 0.0, 1.0); }\n"
	"	T = normalize(T); B = normalize(B); N = normalize(N);\n"
	"	if (N.z < 0.0) N = -N;\n"
	"	vec2 tc = xT0.xy;\n"
	"	vec2 base = vec2(dot(h2u[18].xyz, vec3(P.xy, 1.0)), dot(h2u[19].xyz, vec3(P.xy, 1.0)));\n"
	"	if (h2u[18].w < 0.5) base = vec2(0.5);\n"
	"	vec4 shape = texture(tex6, base);\n"
	"	if (h2u[21].w < 0.5) shape = vec4(1.0, 1.0, 0.0, 0.0);\n"
	"	float scene_d = depth_at(uv);\n"
	"	vec3 bed_point = camera + ray * view_depth(scene_d);\n"
	"	float through = length(bed_point - P);\n"
	"	float water_depth = max(P.z - bed_point.z, 0.0);\n"
	"	float hsg = 1.0;\n"
	"	if (h2u[21].y > 0.5 && h2u[21].y < 1.5) hsg = shape.x;\n"
	"	else if (h2u[21].y > 1.5) hsg = clamp(water_depth / max(h2u[15].z, 0.0001), 0.0, 1.0);\n"
	"	vec2 ripple_slope = vec2(0.0);\n"
	"	float ripple_foam = 0.0;\n"
	"	if (h2u[23].z > 0.0) {\n"
	"		vec2 rt = (P.xy - camera.xy) / h2u[23].z;\n"
	"		float len = length(rt);\n"
	"		rt *= inversesqrt(max(len, 0.000001));\n"
	"		rt = clamp((rt + h2u[23].xy) * 0.5 + 0.5, 0.0, 1.0);\n"
	"		vec4 ripple = textureLod(tex7, rt, 0.0);\n"
	"		ripple_slope = (ripple.gb - 0.5) * 6.0;\n"
	"		ripple_foam = ripple.a;\n"
	"	}\n"
	"	float rlen = clamp(ripple_slope.x + ripple_slope.y + 1.0, 0.3, 2.1);\n"
	"	float weak = 1.0 / rlen;\n"
	"	float hs = sqrt(hsg * h2u[10].x) * weak, ha = sqrt(hsg * h2u[10].y) * weak, hd = h2u[8].z * weak;\n"
	"	vec2 s0 = slopes(tc * h2u[5].xy + h2u[5].zw, h2u[7].x);\n"
	"	vec2 s1 = slopes(tc * h2u[6].xy + h2u[6].zw, h2u[7].y);\n"
	"	vec2 s2 = slopes(tc * h2u[5].xy * h2u[9].xy + h2u[5].zw, h2u[7].x * h2u[9].z);\n"
	"	s1 = s1 * ha + s2 * hd;\n"
	"	vec2 slope_shading = (s0 * hs + s1) * h2u[24].w / mip + ripple_slope;\n"
	"	vec2 slope_refraction = (s0 * max(hs, h2u[8].w) + s1) * h2u[24].w + ripple_slope;\n"
	"	vec3 nt = normalize(vec3(slope_shading, 1.0));\n"
	"	vec3 normal = normalize(T * nt.x + B * nt.y + N * nt.z);\n"
	"	vec3 light = h2u[24].rgb;\n"
	"	vec4 colour_map = texture(tex1, base);\n"
	"	vec3 water_color = h2u[20].y > 0.5 ? colour_map.rgb * colour_map.rgb * h2u[11].w : h2u[11].rgb;\n"
	"	water_color *= light;\n"
	"	vec3 refraction = water_color, bed = water_color;\n"
	"	float bed_share = 0.0;\n"
	"	if (h2u[20].w > 0.5) {\n"
	"		vec2 bump = slope_refraction * inc.yx * h2u[14].x * clamp(3.0 * through, 0.0, 1.0);\n"
	"		bump *= clamp(2.0 / dist, 0.0, 1.0) * rlen;\n"
	"		vec2 ruv = uv + vec2(bump.x, h2u[4].w > 0.5 ? bump.y : -bump.y);\n"
	"		ruv = clamp(ruv, vec2(0.001), vec2(0.999));\n"
	"		if (depth_at(ruv) < gl_FragCoord.z) ruv = uv;\n"
	"		bed = scene_at(ruv);\n"
	"		vec3 point = camera + view_ray(ruv) * view_depth(depth_at(ruv));\n"
	"		float by_depth = abs(point.z - P.z), by_distance = length(point - P);\n"
	"		float d = mix(by_distance, by_depth, h2u[14].z);\n"
	"		float fogged = 1.0 - clamp(exp(-h2u[12].w * d), 0.0, 1.0);\n"
	"		float clear = clamp(1.0 - fogged * rlen, 0.0, 1.0) * clamp(1.0 - dist / h2u[14].y, 0.0, 1.0);\n"
	"		refraction = mix(water_color * rlen, bed, clear);\n"
	"		bed_share = clear;\n"
	"	}\n"
	"	float foam_factor = 0.0;\n"
	"	vec4 foam_color = vec4(0.0);\n"
	"	if (h2u[21].z > 1.5) foam_factor = shape.b;\n"
	"	foam_factor = max(ripple_foam, foam_factor);\n"
	"	if (foam_factor > 0.002) {\n"
	"		vec4 f0 = texture(tex5, tc * h2u[16].xy + h2u[16].zw), f1 = texture(tex5, tc * h2u[17].xy + h2u[17].zw);\n"
	"		foam_color = vec4(f0.rgb * f0.rgb * f1.rgb * f1.rgb, f0.a * f1.a);\n"
	"		foam_factor *= foam_color.a;\n"
	"	}\n"
	"	vec3 diffuse = h2u[12].rgb * clamp(normal.z, 0.0, 1.0) * light;\n"
	"	vec3 reflection = vec3(0.0);\n"
	"	if (h2u[20].z > 0.5) {\n"
	"		vec3 rd = reflect(-inc, normal);\n"
	"		rd.z = abs(rd.z);\n"
	"		vec4 env = textureLod(tex8, rd, h2u[23].w < 0.0 ? -h2u[23].w : min(textureQueryLod(tex8, rd).y, h2u[23].w));\n"
	"		if (h2u[22].w > 1.5) env.rgb *= env.rgb;\n"
	"		float spot = clamp(env.a - h2u[13].z, 0.0, 1.0), rest = min(env.a, h2u[13].z);\n"
	"		vec3 sun_rate = clamp(light - h2u[13].w, 0.0, 1.0);\n"
	"		reflection = env.rgb * (spot * dot(sun_rate, sun_rate) + rest) * h2u[13].y;\n"
	"	}\n"
	"	foam_color.rgb *= light;\n"
	"	float fresnel = h2u[13].x + (1.0 - h2u[13].x) * pow(1.0 - clamp(dot(inc, normal), 0.0, 1.0), 2.5);\n"
	"	vec3 c = mix(refraction, reflection, fresnel);\n"
	"	bed_share *= 1.0 - fresnel;\n"
	"	c += diffuse;\n"
	"	if (h2u[21].x > 0.5) {\n"
	"		float alpha = h2u[21].x > 1.5 ? clamp(colour_map.a, 0.0, 1.0) : clamp(water_depth / max(h2u[14].w, 0.0001), 0.0, 1.0);\n"
	"		c = mix(bed, c, alpha);\n"
	"		bed_share = (1.0 - alpha) + bed_share * alpha;\n"
	"	}\n"
	"	c = mix(c, foam_color.rgb, foam_factor);\n"
	"	bed_share *= 1.0 - foam_factor;\n"
	"	float fogged = clamp((dist - h2u[22].x) / max(h2u[22].y - h2u[22].x, 0.001), 0.0, 1.0) * h2u[22].z;\n"
	"	c -= bed * bed_share;\n"
	"	c *= h2u[15].w;\n"
	"	c = c * (1.0 - fogged) + fog_color.rgb * fog_color.rgb * fogged * (1.0 - bed_share);\n"
	"	c += bed * bed_share;\n"
	"	float debug = h2u[19].w;\n"
	"	if (debug > 9.5) { fragment_color = vec4(shape.rgb, 1.0); return; }\n"
	"	if (debug > 8.5) { fragment_color = vec4(fract(tc), 0.0, 1.0); return; }\n"
	"	if (debug > 7.5) { fragment_color = vec4(vec3(fresnel), 1.0); return; }\n"
	"	if (debug > 6.5) { fragment_color = vec4(slope_shading + 0.5, 0.5, 1.0); return; }\n"
	"	if (debug > 5.5) { fragment_color = vec4(fract(base), shape.b, 1.0); return; }\n"
	"	if (debug > 4.5) { fragment_color = vec4(sqrt(bed), 1.0); return; }\n"
	"	if (debug > 3.5) { fragment_color = vec4(sqrt(clamp(reflection, 0.0, 1.0)), 1.0); return; }\n"
	"	if (debug > 2.5) { fragment_color = vec4(vec3(clamp(water_depth, 0.0, 1.0)), 1.0); return; }\n"
	"	if (debug > 1.5) { fragment_color = vec4(fract(P * 0.25), 1.0); return; }\n"
	"	if (debug > 0.5) { fragment_color = vec4(normal * 0.5 + 0.5, 1.0); return; }\n"
	"	fragment_color = vec4(sqrt(clamp(c, 0.0, h2u[7].w)), 1.0);\n"
	"}\n";

/* this water's Halo 3 values, NULL if it is not drawn so */
static const struct h3_level_water *h3_water_pass_water(struct shader_transparent_water_definition const *water)
{
	extern const struct h3_level_water *h3_level_water_by_index(long index);

	if (!TEST_FLAG(water->flags, _shader_transparent_water_h3_pass_bit) || !halo_custom_fragment_program ||
		!halo_custom_fragment_extra)
	{
		return NULL;
	}
	if (h2_water_env("HALO_H3_WATER_PASS", 1.0f) == 0.0f)
		return NULL;
	return h3_level_water_by_index((water->flags >> 12) & 7);
}

static void h3_water_stage(int stage, boolean wrap, boolean mips)
{
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_ADDRESSU, wrap ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_ADDRESSV, wrap ? D3DTADDRESS_WRAP : D3DTADDRESS_CLAMP);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MIPFILTER, mips ? D3DTEXF_LINEAR : D3DTEXF_POINT);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MAXMIPLEVEL, 0);
	IDirect3DDevice8_SetTextureStageState(global_d3d_device, stage, D3DTSS_MIPMAPLODBIAS, 0);
}

static void h3_water_pass_draw(struct transparent_geometry_group *group, struct shader_transparent_water_definition *water,
	const struct h3_level_water *w, short vertex_type, short permutation_index, boolean write_depth)
{
	float u[24][4];
	struct render_fog const *fog = &global_window_parameters.fog;
	struct render_camera const *camera = &global_window_parameters.camera;
	real_vector3d right;
	long width = camera->viewport_bounds.x1 - camera->viewport_bounds.x0;
	long height = camera->viewport_bounds.y1 - camera->viewport_bounds.y0;
	float time = global_frame_parameters.game_time_sec;
	float ripple[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	boolean rippled;

	csmemset(u, 0, sizeof(u));
	/* the maps past the device's four stages, each bound at stage 0 in turn:
	the scene's depth, the foam, the shape map, the ripple buffer */
	halo_custom_fragment_extra(-1, 0, 0);
	halo_custom_fragment_extra(0, -1, 0);
	if (w->foam_tag != NONE)
	{
		rasterizer_set_texture(0, 0, 0, w->foam_tag, 0);
		halo_custom_fragment_extra(1, 0, 0);
	}
	if (w->shape_tag != NONE)
	{
		rasterizer_set_texture(0, 0, 0, w->shape_tag, 0);
		halo_custom_fragment_extra(2, 0, 1);
	}
	rippled = h3_ripples_buffer(ripple);
	if (rippled)
		halo_custom_fragment_extra(3, 0, 1);
	/* the wave slope sheet, the colour texture, the scene, the cube */
	rasterizer_set_texture(0, 0, 0, water->ripple_maps.index, 0);
	h3_water_stage(0, TRUE, TRUE);
	rasterizer_set_texture(1, 0, 0, water->base_map.index, group->shader_permutation_index);
	h3_water_stage(1, FALSE, TRUE);
	rasterizer_distortion_set_texture(2);
	rasterizer_set_texture(3, 2, 0, water->reflection_map.index, group->shader_permutation_index);
	h3_water_stage(3, FALSE, FALSE);
	/* (the cube with mips, made by the device from its one level: Halo 3
	reads its environment map's smaller levels where the waves spread the
	reflection over more of it) */
	halo_custom_fragment_extra(4, 3, 3);
	IDirect3DDevice8_SetRenderState(global_d3d_device, D3DRS_CULLMODE, D3DCULL_NONE);
	SetRenderStateSmart(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE);
	SetRenderStateSmart(D3DRS_ALPHABLENDENABLE, FALSE);
	SetRenderStateSmart(D3DRS_ALPHATESTENABLE, FALSE);
	SetRenderStateSmart(D3DRS_ZENABLE, TRUE);
	SetRenderStateSmart(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	SetRenderStateSmart(D3DRS_ZWRITEENABLE, write_depth);
	rasterizer_set_vertex_shader_permutation(_vertex_shader_transparent_water_reflection, vertex_type, permutation_index);
	/* (the mesh's own texture coordinates to the fragment: the ripple
	scale 1, no scroll) */
	{
		real vertex_constants[3][4] = { { 1.0f, 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f, 0.0f } };

		IDirect3DDevice8_SetVertexShaderConstant(global_d3d_device, -84, vertex_constants, 3);
	}
	{
		struct pixel_shader_definition pixel_shader;

		csmemset(&pixel_shader, 0, sizeof(pixel_shader));
		pixel_shader.texture_modes = 0x01 | (0x01 << 5) | (0x01 << 10) | (0x01 << 15);
		rasterizer_set_pixel_shader(&pixel_shader);
	}
	cross_product3d(&camera->forward, &camera->up, &right);
	u[0][0] = camera->position.x, u[0][1] = camera->position.y, u[0][2] = camera->position.z, u[0][3] = time;
	u[1][0] = camera->forward.i, u[1][1] = camera->forward.j, u[1][2] = camera->forward.k;
	u[1][3] = (float)tan(camera->vertical_field_of_view * 0.5f);
	u[2][0] = right.i, u[2][1] = right.j, u[2][2] = right.k;
	u[2][3] = height > 0 ? (float)width / (float)height : 1.0f;
	u[3][0] = camera->up.i, u[3][1] = camera->up.j, u[3][2] = camera->up.k;
	u[3][3] = h2_water_env("HALO_H2_DISTORTION_FLIP", 1.0f);
	/* the waves: the two transforms (the slope array's scrolled), the time
	warps (a turn of the array each period), the slices */
	u[4][0] = w->wave_xform[0], u[4][1] = w->wave_xform[1], u[4][2] = w->wave_xform[2], u[4][3] = w->wave_xform[3];
	u[5][0] = w->slope_xform[0], u[5][1] = w->slope_xform[1];
	u[5][2] = w->slope_xform[2] + (float)fmod(w->slope_scroll[0] * time, 1.0);
	u[5][3] = w->slope_xform[3] + (float)fmod(w->slope_scroll[1] * time, 1.0);
	u[6][0] = w->time_warp_period != 0.0f ? (float)fmod(time / w->time_warp_period, 1.0) : 0.0f;
	u[6][1] = w->time_warp_aux_period != 0.0f ? (float)fmod(time / w->time_warp_aux_period, 1.0) : 0.0f;
	if (u[6][0] < 0.0f) u[6][0] += 1.0f;
	if (u[6][1] < 0.0f) u[6][1] += 1.0f;
	u[6][2] = w->slices;
	/* (h3/light-1: the most light the water writes - white, or, into the
	frame pass's float target (h3_frame.c), what the level's surfaces reach,
	4: the sky's reflection made at the bake's exposure was cut at white and
	drawn a flat grey once the pass showed it at the frame's) */
	{
		extern int h3_frame_enabled(void);

		u[6][3] = h3_frame_enabled() ? 4.0f : 1.0f;
	}
	u[7][0] = w->slope_range[0], u[7][1] = w->slope_range[1], u[7][2] = w->detail_slope_steepness, u[7][3] = w->minimal_wave_disturbance;
	u[8][0] = w->detail_slope_scale[0], u[8][1] = w->detail_slope_scale[1], u[8][2] = w->detail_slope_scale[2];
	u[8][3] = w->wave_visual_damping_distance > 0.0f ? w->wave_visual_damping_distance : 8.0f;
	u[9][0] = w->wave_height, u[9][1] = w->wave_height_aux, u[9][2] = camera->z_near, u[9][3] = camera->z_far;
	u[10][0] = w->water_color_pure[0], u[10][1] = w->water_color_pure[1], u[10][2] = w->water_color_pure[2], u[10][3] = w->watercolor_coefficient;
	u[11][0] = w->water_diffuse[0], u[11][1] = w->water_diffuse[1], u[11][2] = w->water_diffuse[2], u[11][3] = w->water_murkiness;
	u[12][0] = w->fresnel_coefficient, u[12][1] = w->reflection_coefficient * h2_water_env("HALO_H3_WATER_REFLECTION", 1.0f);
	u[12][2] = w->sunspot_cut, u[12][3] = w->shadow_intensity_mark;
	u[13][0] = w->refraction_texcoord_shift, u[13][1] = w->refraction_extinct_distance > 0.0f ? w->refraction_extinct_distance : 1000.0f;
	u[13][2] = w->refraction_depth_dominant_ratio, u[13][3] = w->bankalpha_infuence_depth;
	u[14][0] = w->foam_height, u[14][1] = w->foam_pow, u[14][2] = w->globalshape_infuence_depth, u[14][3] = w->exposure;
	u[15][0] = w->foam_xform[0], u[15][1] = w->foam_xform[1];
	u[15][2] = w->foam_xform[2] + (float)fmod(w->foam_scroll[0] * time, 1.0);
	u[15][3] = w->foam_xform[3] + (float)fmod(w->foam_scroll[1] * time, 1.0);
	u[16][0] = w->foam_detail_xform[0], u[16][1] = w->foam_detail_xform[1];
	u[16][2] = w->foam_detail_xform[2] + (float)fmod(w->foam_detail_scroll[0] * time, 1.0);
	u[16][3] = w->foam_detail_xform[3] + (float)fmod(w->foam_detail_scroll[1] * time, 1.0);
	u[17][0] = w->base_map[0], u[17][1] = w->base_map[1], u[17][2] = w->base_map[2], u[17][3] = w->base_map_fitted ? 1.0f : 0.0f;
	u[18][0] = w->base_map[3], u[18][1] = w->base_map[4], u[18][2] = w->base_map[5];
	u[18][3] = h2_water_env("HALO_H3_WATER_PASS_DEBUG", 0.0f);
	u[19][0] = (float)w->waveshape, u[19][1] = (float)w->watercolor, u[19][2] = (float)w->reflection, u[19][3] = (float)w->refraction;
	/* (bank alpha: 1 by depth, 2 painted; the global shape: 1 painted, 2 by
	depth; the foam: 2 painted or both - by the waves' height alone, none
	here; whether there is a shape map) */
	u[20][0] = w->bankalpha == 1 ? 1.0f : w->bankalpha == 2 && water->base_map.index != NONE ? 2.0f : 0.0f;
	if (w->watercolor == 1 && water->base_map.index == NONE)
		u[19][1] = 0.0f;
	u[20][1] = w->global_shape == 1 && w->shape_tag != NONE ? 1.0f : w->global_shape == 2 ? 2.0f : 0.0f;
	u[20][2] = (w->foam == 2 || w->foam == 3) && w->shape_tag != NONE && w->foam_tag != NONE ? 2.0f : 0.0f;
	u[20][3] = w->shape_tag != NONE ? 1.0f : 0.0f;
	u[21][0] = fog->atmospheric_minimum_distance;
	u[21][1] = fog->atmospheric_maximum_distance;
	u[21][2] = TEST_FLAG(water->flags, _shader_transparent_water_atmospheric_fog_bit) ? fog->atmospheric_maximum_density : 0.0f;
	u[21][3] = h2_water_env("HALO_H3_WATER_CUBE_GAMMA", 1.0f);
	u[22][0] = ripple[0], u[22][1] = ripple[1], u[22][2] = rippled ? ripple[2] : 0.0f;
	/* (the reflection's most blur: the environment map's own smallest level -
	the cube here has every level down to one texel, made by the device, and
	a wave's steep normal took the reflection from levels Halo 3's map does
	not have, where the sun's spot is spread over a whole face: white
	flickering patches. HALO_H3_WATER_CUBE_MIPS=x: another most; 16: as before) */
	u[22][3] = h2_water_env("HALO_H3_WATER_CUBE_MIPS", w->cube_mips);
	u[23][0] = w->light[0], u[23][1] = w->light[1], u[23][2] = w->light[2];
	u[23][3] = h2_water_env("HALO_H3_WATER_SLOPE_SCALE", 1.0f);
	if (h2_water_env("HALO_H3_WATER_LIGHT", 0.0f) > 0.0f)
		u[23][0] = u[23][1] = u[23][2] = h2_water_env("HALO_H3_WATER_LIGHT", 0.0f);
	halo_custom_fragment_program(h3_water_fragment_source, &u[0][0], 24);
	rasterizer_transparent_geometry_group_draw__internal(group, FALSE);
	halo_custom_fragment_program(NULL, NULL, 0);
	halo_custom_fragment_extra(-1, 0, 0);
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
	const struct h3_level_water *h3_water = NULL;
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
			/* (a made Halo 3 level's water: Halo 3's own shading, over the
			scene's copy too) */
			h3_water = h3_water_pass_water(water);
			if (h3_water && !rasterizer_distortion_particles_copy_screen())
				h3_water = NULL;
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
			if (h3_water)
			{
				h3_water_pass_draw((struct transparent_geometry_group *)group, water, h3_water, vertex_type, permutation_index, write_depth);
				return;
			}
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
