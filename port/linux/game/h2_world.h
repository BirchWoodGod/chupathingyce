/*
H2_WORLD.H

(port) A Halo 2 level's world - its structure BSP's render geometry and
lightmap pages - read from the MCC map as the level loads, rather than from
the level made of it (feat/h2-world-direct; HALO_H2_NATIVE_BSP=1). The
geometry is laid out the way the engine's environment shaders read it and
drawn by their passes (structure_render.c), the lightmap pages turned as the
level builder turns them, so that the picture is the made level's.
*/

#ifndef H2_WORLD_H
#define H2_WORLD_H

struct shader;
struct bitmap_data;
struct vertex_buffer;

/* a run of the world's triangles: one shader, one lightmap page */
struct h2_world_group
{
	/* the engine's shader (h2\shaders\...), found among the loaded tags */
	char path[160];
	long shader_tag;
	short atlas;
	long vertex_count;
	long triangle_count;
	/* the triangles (three vertex indices each, clockwise) */
	unsigned short *triangles;
	/* compressed environment vertices (32 bytes) and their lightmap
	vertices (8): CPU copies until the buffers are made */
	unsigned char *vertices;
	unsigned char *lightmap_vertices;
	/* (the renderer's) the two buffers, as a structure material's */
	struct vertex_buffer *buffers;
	/* (the renderer's) its triangles in the frame's dynamic triangles, made
	once a frame and drawn by every pass, as the view's surfaces' are */
	long triangles_index;
	long triangles_frame;
};

/* HALO_H2_NATIVE_BSP=1 */
boolean h2_world_enabled(void);

/* a Halo 2 level resolved (h2_level.c): its world read from the map */
void h2_world_level_resolved(char const *maps_directory, char const *name);

/* the world of the structure BSP drawn now, or NULL (the level's own) */
boolean h2_world_active(void);
long h2_world_group_count(void);
struct h2_world_group *h2_world_group_get(long index);
short h2_world_atlas_count(void);
struct bitmap_data *h2_world_atlas_bitmap(short atlas);

#endif
