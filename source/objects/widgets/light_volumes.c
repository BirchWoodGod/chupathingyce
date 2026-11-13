/*
LIGHT_VOLUMES.C

symbols in this file:
001243A0 0040:
	_light_volumes_initialize (0000)
001243E0 0010:
	_light_volumes_dispose (0000)
001243F0 0020:
	_light_volumes_initialize_for_new_map (0000)
00124410 0020:
	_light_volumes_dispose_from_old_map (0000)
00124430 0040:
	_light_volume_new (0000)
00124470 0020:
	_light_volume_delete (0000)
00124490 0210:
	_light_volume_interpolate_frames (0000)
001246A0 0030:
	_pow1 (0000)
001246D0 0390:
	_light_volume_render (0000)
00124A60 0110:
	_light_volume_submit (0000)
002891A0 0027:
	??_C@_0CH@EHOFEIKK@light_volume_globals?4light_volum@ (0000)
002891C8 002f:
	??_C@_0CP@PLPCECFN@c?3?2halo?2SOURCE?2objects?2widgets?2l@ (0000)
002891F8 000e:
	??_C@_0O@BAADBFJE@light?5volumes?$AA@ (0000)
00456D90 00b4:
	_light_volume_globals (0000)
*/

/* ---------- headers */

#include "objects/widgets/light_volumes.h"
#ifdef HALO_LINUX
#include "../../../port/linux/game/h2_level_fast.h" /* (perf/ce-floor-2) the Halo 2 level tests inline */
#endif

#include "bitmaps/bitmaps.h"
#include "bitmaps/bitmap_color_conversion.h"
#include "cseries/cseries.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "rasterizer/rasterizer_widgets.h"
#include "rasterizer/rasterizer.h"
#include "render/render.h"
#ifdef HALO_LINUX
#include "render/render_cameras_internal.h"
#endif
#include "saved games/game_state.h"
#include "shaders/shaders.h"

/* ---------- constants */

/* ---------- macros */

#define light_volume_get(light_volume_index) \
	((struct light_volume_datum *)datum_get(light_volume_globals.light_volume_data, (light_volume_index)))

/* ---------- prototypes */

static struct light_volume_frame *light_volume_interpolate_frames(
	struct light_volume_definition *definition,
	long object_index);
static real pow1(
	real value,
	real exponent);

/* ---------- globals */

static struct light_volume_globals light_volume_globals = {0};

/* ---------- public code */

void light_volumes_initialize(
	void)
{
#ifdef HALO_LINUX
	/* the native builds' pool (halo_port_capacity.h) */
	light_volume_globals.light_volume_data = game_state_data_new("light volumes", HALO_PORT_MAXIMUM_LIGHT_VOLUMES, 8);
#else
	light_volume_globals.light_volume_data = game_state_data_new("light volumes", 256, 8);
#endif
	if (!light_volume_globals.light_volume_data)
	{
		display_assert(
			"light_volume_globals.light_volume_data",
			"c:\\halo\\SOURCE\\objects\\widgets\\light_volumes.c",
			44,
			TRUE);
		system_exit(-1);
	}

	return;
}

void light_volumes_dispose(
	void)
{
	return;
}

void light_volumes_initialize_for_new_map(
	void)
{
	if (light_volume_globals.light_volume_data)
		data_make_valid(light_volume_globals.light_volume_data);

	return;
}

void light_volumes_dispose_from_old_map(
	void)
{
	if (light_volume_globals.light_volume_data)
		data_make_invalid(light_volume_globals.light_volume_data);

	return;
}

long light_volume_new(
	long definition_index)
{
	long light_volume_index = datum_new(light_volume_globals.light_volume_data);

	if (light_volume_index != NONE)
		light_volume_get(light_volume_index)->definition_index = definition_index;

	return light_volume_index;
}

void light_volume_delete(
	long light_volume_index)
{
	if (light_volume_index != NONE)
		datum_delete(light_volume_globals.light_volume_data, light_volume_index);

	return;
}

/* ---------- private code */

static struct light_volume_frame *light_volume_interpolate_frames(
	struct light_volume_definition *definition,
	long object_index)
{
	real function_value;
	struct light_volume_frame *result;

	match_assert(
		"c:\\halo\\SOURCE\\objects\\widgets\\light_volumes.c",
		110,
		definition);

	result = TAG_BLOCK_GET_ELEMENT(
		&definition->frames,
		0,
		struct light_volume_frame);

	if (definition->frames.count > 1)
	{
		struct light_volume_frame *frame0;
		struct light_volume_frame *frame1;
		real inverse_function_value;

		frame0 = TAG_BLOCK_GET_ELEMENT(
			&definition->frames,
			0,
			struct light_volume_frame);
		frame1 = TAG_BLOCK_GET_ELEMENT(
			&definition->frames,
			0,
			struct light_volume_frame);

		if (object_get_function_value(
			object_index,
			definition->frame_animation_source - 1,
			&function_value))
		{
			result = &light_volume_globals.frame_storage;
			inverse_function_value = 1.0f - function_value;

			light_volume_globals.frame_storage.offset_from_marker =
				frame0->offset_from_marker * inverse_function_value + frame1->offset_from_marker * function_value;
			light_volume_globals.frame_storage.offset_exponent =
				frame0->offset_exponent * inverse_function_value + frame1->offset_exponent * function_value;
			light_volume_globals.frame_storage.length =
				frame0->length * inverse_function_value + frame1->length * function_value;
			light_volume_globals.frame_storage.radius_hither =
				frame0->radius_hither * inverse_function_value + frame1->radius_hither * function_value;
			light_volume_globals.frame_storage.radius_yon =
				frame0->radius_yon * inverse_function_value + frame1->radius_yon * function_value;
			light_volume_globals.frame_storage.radius_exponent =
				frame0->radius_exponent * inverse_function_value + frame1->radius_exponent * function_value;
			light_volume_globals.frame_storage.color_hither.alpha =
				frame0->color_hither.alpha * inverse_function_value + frame1->color_hither.alpha * function_value;
			light_volume_globals.frame_storage.color_hither.red =
				frame0->color_hither.red * inverse_function_value + frame1->color_hither.red * function_value;
			light_volume_globals.frame_storage.color_hither.green =
				frame0->color_hither.green * inverse_function_value + frame1->color_hither.green * function_value;
			light_volume_globals.frame_storage.color_hither.blue =
				frame0->color_hither.blue * inverse_function_value + frame1->color_hither.blue * function_value;
			light_volume_globals.frame_storage.color_yon.alpha =
				frame0->color_yon.alpha * inverse_function_value + frame1->color_yon.alpha * function_value;
			light_volume_globals.frame_storage.color_yon.red =
				frame0->color_yon.red * inverse_function_value + frame1->color_yon.red * function_value;
			light_volume_globals.frame_storage.color_yon.green =
				frame0->color_yon.green * inverse_function_value + frame1->color_yon.green * function_value;
			light_volume_globals.frame_storage.color_yon.blue =
				frame0->color_yon.blue * inverse_function_value + frame1->color_yon.blue * function_value;
			light_volume_globals.frame_storage.color_exponent =
				frame0->color_exponent * inverse_function_value + frame1->color_exponent * function_value;
			light_volume_globals.frame_storage.brightness_exponent =
				frame0->brightness_exponent * inverse_function_value + frame1->brightness_exponent * function_value;
		}
	}
	else
	{
		result = TAG_BLOCK_GET_ELEMENT(
			&definition->frames,
			0,
			struct light_volume_frame);
	}

	return result;
}

static real pow1(
	real value,
	real exponent)
{
	return exponent != 1.f ? pow(value, exponent) : value;
}

void light_volume_render(
	long object_index,
	long light_volume_index)
{
	if (object_index != NONE && light_volume_index != NONE)
	{
		struct light_volume_datum *light_volume = light_volume_get(light_volume_index);
		struct light_volume_definition *definition = light_volume_definition_get(light_volume->definition_index);

		if (definition->count > 0 && definition->frames.count > 0)
		{
			struct light_volume_frame *frame = light_volume_interpolate_frames(definition, object_index);
			struct object_marker marker;
			real_vector3d eye_to_marker_vector;
			real brightness;
			real parallel_factor;

			object_get_marker_by_name(object_index, definition->attachment_marker, &marker, 1);
#ifdef HALO_LINUX
			/* (port) on a shrunk object - a Halo 2 cinematic's ships are
			models shrunk by their animations, about the camera - the volume
			is as small as its marker */
			extern boolean h2_scripts_level(void);

			if (h2_scripts_level_fast() && marker.matrix.scale > 0.f && marker.matrix.scale < 0.999f)
			{
				light_volume_globals.frame_storage = *frame;
				light_volume_globals.frame_storage.offset_from_marker *= marker.matrix.scale;
				light_volume_globals.frame_storage.length *= marker.matrix.scale;
				light_volume_globals.frame_storage.radius_hither *= marker.matrix.scale;
				light_volume_globals.frame_storage.radius_yon *= marker.matrix.scale;
				frame = &light_volume_globals.frame_storage;
			}
#endif
			brightness = 1.f;
			vector_from_points3d(&render.camera.position, &marker.matrix.position, &eye_to_marker_vector);
			parallel_factor = ABS(dot_product3d(&render.camera.forward, &marker.matrix.forward));
			{
				real external_scale = 1.f;

				if (definition->far_fade_distance > 0.f)
				{
					brightness *= PIN(
						(dot_product3d(&render.camera.forward, &eye_to_marker_vector) - definition->far_fade_distance) /
						(definition->near_fade_distance - definition->far_fade_distance),
						0.f,
						1.f);
				}
				brightness *= PIN(
					(1.f - parallel_factor) * definition->perpendicular_brightness_scale +
					parallel_factor * definition->parallel_brightness_scale,
					0.f,
					1.f);
				if (object_get_function_value(object_index, definition->brightness_scale_source - 1, &external_scale))
					brightness *= external_scale;
			}

			if (
				brightness > 0.f &&
				(frame->color_hither.alpha > 0.f || frame->color_yon.alpha > 0.f) &&
				(frame->radius_hither > 0.f || frame->radius_yon > 0.f))
			{
				short count;
				short sprite_index;
#ifdef HALO_LINUX
				/* (port) a Halo 2 light volume (h2_effects.c sets its x-buffer
				fields): Halo 2 draws it through its x-buffer - slices along
				the volume "x-buffer spacing" pixels apart on the screen, at
				least "min iterations" and at most "max iterations" of them -
				so its brightness is bounded however it is seen. This engine
				draws the same slices as sprites and divides each slice's
				alpha by how many slices cover a point on the axis (its sprite
				diameter over the slice spacing, at most the slice count), so
				a volume seen end-on (a Ghost's bolt from the driver's seat, a
				needle flying away) adds up to its authored alpha, not to
				twenty sprites stacked white (owner playtest Oct 30 item 1).
				Radii are world units (MCC frames: a plasma bolt in flight a
				few pixels, not a disc); a slice under a pixel is drawn a
				pixel wide, its alpha scaled down by the radius it lost */
				real overlap_scale = 1.0f;
				real pixels_per_unit = 0.0f;

				count = definition->count;
				if (definition->port_xbuffer_spacing > 0)
				{
					real_point3d hither, yon;
					real_point2d screen_hither, screen_yon;
					real length_pixels = 0.0f, slice_spacing, diameter, mid_radius;
					long slices;

					point_from_line3d(&marker.matrix.position, &marker.matrix.forward, frame->offset_from_marker, &hither);
					point_from_line3d(&marker.matrix.position, &marker.matrix.forward, frame->offset_from_marker + frame->length, &yon);
					if (render_camera_world_to_screen(&render.camera, &render.frustum, &hither, &screen_hither) &&
						render_camera_world_to_screen(&render.camera, &render.frustum, &yon, &screen_yon))
					{
						real dx = screen_yon.x - screen_hither.x, dy = screen_yon.y - screen_hither.y;

						length_pixels = (real)sqrt(dx * dx + dy * dy);
					}
					/* (the slices' overlap at the volume's middle; slices never
					further apart than a sprite is wide, so the volume stays
					one streak - the Ghost bolt's four 10-pixel sprites 40
					pixels apart were a dotted line, runs/dbg2 gh-f3) */
					mid_radius = 0.5f * (frame->radius_hither + frame->radius_yon);
					point_from_line3d(&marker.matrix.position, &marker.matrix.forward, frame->offset_from_marker + 0.5f * frame->length, &hither);
					diameter = render_frustum_sphere_diameter_in_pixels(&render.frustum, &hither, mid_radius);
					if (diameter < 1.0f)
						diameter = 1.0f;
					slice_spacing = (real)definition->port_xbuffer_spacing;
					/* (a third of a sprite: soft sprites a diameter apart were
					a string of beads, side on, against the tag test's solid
					bolts; their sum stays, overlap_scale) */
					if (slice_spacing > diameter / 3.0f)
						slice_spacing = diameter / 3.0f;
					slices = (long)(length_pixels / slice_spacing + 0.5f);
					if (slices < definition->port_xbuffer_min_iterations)
						slices = definition->port_xbuffer_min_iterations;
					if (slices > definition->port_xbuffer_max_iterations)
						slices = definition->port_xbuffer_max_iterations;
					if (slices < 2)
						slices = 2;
					if (slices > 64)
						slices = 64;
					count = (short)slices;
					slice_spacing = length_pixels / (real)(slices - 1);
					if (slice_spacing < 0.01f)
						slice_spacing = 0.01f;
					overlap_scale = diameter / slice_spacing;
					if (overlap_scale > (real)slices)
						overlap_scale = (real)slices;
					if (overlap_scale < 1.0f)
						overlap_scale = 1.0f;
					overlap_scale = 1.0f / overlap_scale;
					pixels_per_unit = render.frustum.projection_world_to_screen.j;
				}
#endif

				rasterizer_widget_begin(
					_widget_type_internal_sprite,
					FLAG(_rasterizer_widget_z_enable_bit));
				rasterizer_widget_set_texture(
					0,
					definition->map.index,
					definition->sequence_index);
#ifndef HALO_LINUX
				count = definition->count;
#endif
				for (sprite_index = 0; sprite_index < count; sprite_index++)
				{
					real offset_fraction = pow1((real)sprite_index / (real)(count - 1), frame->offset_exponent);
					real_point3d position;
					real radius_fraction = pow1(offset_fraction, frame->radius_exponent);
					real radius = (1.f - radius_fraction) * frame->radius_hither + frame->radius_yon * radius_fraction;
					real color_fraction = pow1(offset_fraction, frame->color_exponent);
					real brightness_fraction = pow1(offset_fraction, frame->brightness_exponent);
					real_argb_color color;

					point_from_line3d(
						&marker.matrix.position,
						&marker.matrix.forward,
						offset_fraction * frame->length + frame->offset_from_marker,
						&position);
					rgb_colors_interpolate(
						&color.rgb,
						definition->flags &
							(FLAG(_light_volume_color_interpolate_in_hsv_bit) |
							 FLAG(_light_volume_color_interpolate_along_farthest_hue_path_bit)),
						&frame->color_hither.rgb,
						&frame->color_yon.rgb,
						color_fraction);
					color.alpha =
						(1.f - brightness_fraction) * frame->color_hither.alpha +
						frame->color_yon.alpha * brightness_fraction;
					color.alpha *= brightness;
#ifdef HALO_LINUX
					/* (port) a Halo 2 light volume's sprites (h2_effects.c sets
					the flags' top bit): their radius a fraction of the view's
					width where they are (the Phantom's antigrav glow and the
					like are not made so any more; kept for older caches) */
					if (definition->flags & 0x8000)
					{
						real_vector3d eye_to_sprite;
						real depth;

						vector_from_points3d(&render.camera.position, &position, &eye_to_sprite);
						depth = dot_product3d(&render.camera.forward, &eye_to_sprite);
						radius *= (depth > 0.1f ? depth : 0.1f) * 1.4f;
					}
					else if (definition->port_xbuffer_spacing > 0)
					{
						/* (a Halo 2 volume: the slices' overlap bounded - above -
						and a slice thinner than a pixel drawn a pixel wide,
						dimmer by the radius it lost) */
						real_vector3d eye_to_sprite;
						real depth, pixel_radius;

						color.alpha *= overlap_scale;
						vector_from_points3d(&render.camera.position, &position, &eye_to_sprite);
						depth = dot_product3d(&render.camera.forward, &eye_to_sprite);
						if (depth < 0.1f)
							depth = 0.1f;
						pixel_radius = pixels_per_unit > 0.0f ? 0.5f * depth / pixels_per_unit : 0.0f;
						if (radius < pixel_radius && pixel_radius > 0.0f)
						{
							color.alpha *= radius / pixel_radius;
							radius = pixel_radius;
						}
					}
#endif
					rasterizer_widget_draw_sprite3d(
						&position,
						radius,
						NULL,
						0.0f,
						real_argb_color_to_pixel32(&color));
				}
				rasterizer_widget_end();
			}
		}
	}

	return;
}

void light_volume_submit(
	long object_index,
	long light_volume_index,
	struct render_lighting const *lighting,
	struct render_animation const *animation)
{
	struct light_volume_datum *light_volume;
	struct light_volume_definition *definition;

	(void)lighting;
	if (object_index != NONE && light_volume_index != NONE)
	{
		light_volume = light_volume_get(light_volume_index);
		definition = light_volume_definition_get(light_volume->definition_index);
		if (definition->count > 0 && definition->frames.count > 0)
		{
			short source = definition->brightness_scale_source;
			/* port: a source past a to d is none (a map's; it read past the
			object's four values) */
			if (!(source >= _object_function_reference_a && source <= _object_function_reference_d))
			{
				source = 0;
			}
			if (!source || !animation || animation->values[source - 1] > 0.f)
			{
				struct object_marker marker;
				real_point3d delta;
				real distance;

				object_get_marker_by_name(object_index, definition->attachment_marker, &marker, 1);
				delta.x = marker.matrix.position.x - render.camera.position.x;
				delta.y = marker.matrix.position.y - render.camera.position.y;
				delta.z = marker.matrix.position.z - render.camera.position.z;
				distance =
					render.camera.forward.i * delta.x +
					(render.camera.forward.j * delta.y +
					render.camera.forward.k * delta.z);

				if (definition->far_fade_distance == 0.f || distance < definition->far_fade_distance)
					rasterizer_widget_submit(
						object_index,
						light_volume_index,
						&marker.matrix.position,
						light_volume_render);
			}
		}
	}

	return;
}
