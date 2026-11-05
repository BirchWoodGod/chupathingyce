/*
RASTERIZER_ACTIVE_CAMOUFLAGE.H
*/

#ifndef __RASTERIZER_ACTIVE_CAMOUFLAGE_H
#define __RASTERIZER_ACTIVE_CAMOUFLAGE_H
#pragma once

struct transparent_geometry_group;

/* ---------- prototypes/RASTERIZER_XBOX_ACTIVE_CAMOUFLAGE.C */

void rasterizer_active_camouflage_cache_primary_render_target(
	void);
void rasterizer_active_camouflage_draw(
	struct transparent_geometry_group *group);

#ifdef HALO_LINUX
/* (port) Halo 2's scope screens: whether a bitmap is the lens's camera
stand-in (and the copy is on), the screen copied for it, and its stage
bound to the copy with the lens's texture transform (u and v rows) */
boolean rasterizer_scope_camera_map(
	long bitmap_index);
void rasterizer_scope_camera_cache(
	void);
/* (the first-person weapon held back this window - the lens drawn in the
last -, and drawn: rasterizer_models_first_person_*) */
boolean rasterizer_scope_camera_hold_first_person(
	void);
void rasterizer_scope_camera_first_person_draw(
	void);
extern boolean rasterizer_first_person_depth_nearest;
/* (Halo 2's distortion particles, the desktop's: h2_effects.c) the screen
as drawn so far copied into the secondary target (the active camouflage's
copy) and stage bound to it, clamped and filtered; FALSE if there is no
fragment program to draw them with (the Vita, OpenGL ES) */
boolean rasterizer_distortion_copy_screen(
	void);
boolean rasterizer_distortion_available(
	void);
/* (the distortion particles alone: also where the Vita's GXM device draws
them by their Cg twin - rasterizer_vita_custom_programs.h - which has no
program for the other passes that copy the screen) */
boolean rasterizer_distortion_particles_copy_screen(
	void);
void rasterizer_distortion_set_texture(
	short stage);
void rasterizer_scope_camera_set_texture(
	short stage,
	real *u_transform,
	real *v_transform);
/* (port) Halo 2's texture camera (rasterizer_xbox.c): its window drawn into
its own target - begin lends it the secondary target's place, end gives it
back -, idle the camera off this frame; whether a bitmap is the screens'
stand-in with the camera drawn this frame, and the stage bound to it with
Halo 2's base map transform (scale u v, offset u v) as texture rows */
boolean rasterizer_texture_camera_begin(
	short *width,
	short *height);
void rasterizer_texture_camera_end(
	void);
void rasterizer_texture_camera_idle(
	void);
boolean rasterizer_texture_camera_map(
	long bitmap_index);
void rasterizer_texture_camera_set_texture(
	short stage,
	real *u_transform,
	real *v_transform,
	real const transform[4]);
#endif

#endif /* __RASTERIZER_ACTIVE_CAMOUFLAGE_H */
