/*
H2_WORLD_LOAD.C

(port) h2_world.h: a Halo 2 level's world read from its MCC map as the level
loads. Included at the end of h2_level.c: the world is laid out by the
level builder's own code (section_read, page_place, geometry_add_whole and
its tone of the lightmap pages), so that what is drawn is what the made
level holds - but read now, from the map, rather than from the made file.

What is read: the structure BSP shown now (a switch reads the next one),
its clusters' and instances' render geometry
(the instances placed in the world as the builder places them, for now) and
its lightmap's pages, into runs of one shader and one atlas
(struct h2_world_group). Not yet: the water definitions' sea, breakable panes, the sky
and fog planes, the decorators (the builder adds them; they are the made
level's as before), the clusters' visibility (every run drawn).
*/

#include "h2_world.h"
#include "rasterizer/rasterizer_geometry.h"
#include "bitmaps/bitmap_group.h"
#include "structures/structure_bsp_definitions.h"
extern void *global_d3d_device;
#include "scenario/scenario.h"

void texture_cache_hardware_format_make(struct bitmap_data *bitmap, void *texture);
unsigned long texture_cache_hardware_format_size(void);
void *platform_contiguous_side_alloc(unsigned long size, unsigned long alignment);

static struct
{
	boolean loaded;
	long group_count;
	struct h2_world_group *groups;
	short atlas_count;
	struct bitmap_data atlas_bitmaps[MAXIMUM_ATLASES];
	void *atlas_texels[MAXIMUM_ATLASES];
	unsigned char *atlas_hardware;
	struct vertex_buffer *buffers;
	/* the structure BSP's collision BSP read from the map (this engine's
	layout, with its own addresses: an element of the BSP's collision_bsp
	block), and that block's address as the level had it */
	unsigned char *collision_memory;
	void *collision_element;
	void *level_collision_address;
	boolean collision_installed;
	boolean collision_compared;
} h2_world;

/* (each lightmap page's block, kept from world to world: h2_world is
cleared at each read) */
static void *world_atlas_pool[MAXIMUM_ATLASES];
static unsigned long world_atlas_pool_bytes[MAXIMUM_ATLASES];

/* the structure BSP's collision_bsp block pointed at the collision read from
the map (install) or back at the level's own; the first time, each of the
eight blocks compared with the level's (HALO_H2_DEBUG logs which differ) */
static void world_collision_install(boolean install)
{
	extern short global_structure_bsp_index;
	struct structure_bsp *bsp;
	struct tag_block *block;

	if (install == h2_world.collision_installed || !h2_world.collision_element)
	{
		h2_world.collision_installed = install && h2_world.collision_element;
		return;
	}
	bsp = global_structure_bsp_get();
	if (!bsp)
		return;
	block = &bsp->collision_bsp;
	if (install)
	{
		if (!h2_world.collision_compared && block->count == 1 && block->address)
		{
			static unsigned long const sizes[8] = { 12, 16, 8, 8, 20, 12, 24, 16 };
			struct tag_block const *mine = (struct tag_block const *)h2_world.collision_element;
			struct tag_block const *level = (struct tag_block const *)block->address;
			int k, same = 0;

			for (k = 0; k < 8; k++)
				same += mine[k].count == level[k].count &&
					(!mine[k].count || !memcmp(mine[k].address, level[k].address, (unsigned long)mine[k].count * sizes[k]));
			platform_log("h2 world: the collision BSP read from the map: %d of its 8 blocks the level's to the byte "
				"(%ld surfaces, %ld nodes; the level's %ld, %ld)", same, mine[5].count, mine[0].count, level[5].count, level[0].count);
			h2_world.collision_compared = TRUE;
			{
				long g, triangles = 0;

				for (g = 0; g < h2_world.group_count; g++)
					triangles += h2_world.groups[g].triangle_count;
				platform_log("h2 world: %ld triangles in %ld runs read; the level's BSP %ld surfaces in %ld lightmaps", triangles,
					h2_world.group_count, bsp->surfaces.count, bsp->lightmaps.count);
			}
		}
		h2_world.level_collision_address = block->address;
		block->address = h2_world.collision_element;
	}
	else if (h2_world.collision_element && block->address == h2_world.collision_element)
		block->address = h2_world.level_collision_address;
	h2_world.collision_installed = install;
}

/* (a level built with HALO_H2_WORLD_FROM_MAP: its structure BSP without
lightmaps or collision - its world the map's alone, read whatever the
settings say) */
static boolean world_required;

boolean h2_world_enabled(void)
{
	char const *setting = getenv("HALO_H2_NATIVE_BSP");

	return world_required || (setting && atoi(setting) != 0);
}

boolean h2_world_required(void)
{
	return world_required;
}

static void world_follow_level(void);

/* (read again when the settings change: the tests' @set turns the world
read from the map off and on in one run, its data kept) */
boolean h2_world_active(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long settings_seen = (unsigned long)-1;
	static boolean drawn;

	if (settings_seen != halo_settings_generation)
	{
		settings_seen = halo_settings_generation;
		drawn = h2_world_enabled();
	}
	if (drawn)
		world_follow_level();
	world_collision_install(drawn && h2_world.loaded);
	return drawn && h2_world.loaded && h2_world.group_count > 0;
}

long h2_world_group_count(void)
{
	return h2_world.group_count;
}

struct h2_world_group *h2_world_group_get(long index)
{
	return index >= 0 && index < h2_world.group_count ? &h2_world.groups[index] : NULL;
}

short h2_world_atlas_count(void)
{
	return h2_world.atlas_count;
}

struct bitmap_data *h2_world_atlas_bitmap(short atlas)
{
	return atlas >= 0 && atlas < h2_world.atlas_count && h2_world.atlas_texels[atlas] ? &h2_world.atlas_bitmaps[atlas] : NULL;
}

/* (the builder's shader_index, as little of it as the world needs: the
engine's shader's path, the base map's scale its vertices take) */
H2_ALIGN static short world_shader_index(struct build *build, long tag)
{
	struct h2_cache_tag t;
	struct shader *s;
	long i;

	if (tag == NONE)
		return NONE;
	for (i = 0; i < build->shader_count; i++)
		if (build->shaders[i].h2_tag == tag)
			return (short)i;
	if (build->shader_count >= MAXIMUM_SHADERS || !h2_cache_tag_get(build->cache, tag, &t))
		return NONE;
	s = &build->shaders[build->shader_count];
	memset(s, 0, sizeof(*s));
	s->h2_tag = tag;
	s->rendered = TRUE;
	snprintf(s->path, sizeof(s->path), "h2\\shaders\\%s", tag_short_name(h2_cache_tag_name(build->cache, tag)));
	{
		long template_tag = h2_cache_reference(build->cache, t.address);
		char const *template_name = template_tag != NONE ? h2_cache_tag_name(build->cache, template_tag) : "";

		if (h2_material_read(build->cache, t.address, template_name, &s->material) &&
			(fabsf(s->material.base_scale[0] - 1.0f) > 0.01f || fabsf(s->material.base_scale[1] - 1.0f) > 0.01f) &&
			!getenv("HALO_H2_NO_BASE_SCALE"))
		{
			s->base_scale[0] = s->material.base_scale[0];
			s->base_scale[1] = s->material.base_scale[1];
		}
	}
	return (short)build->shader_count++;
}

/* the BSP's clusters and instances laid out as level_gather lays them out */
H2_ALIGN static boolean world_gather(struct build *build)
{
	struct h2_cache *cache = build->cache;
	unsigned long elements, clusters, definitions, instances, cluster_info = 0, instance_info = 0;
	long count, i, definition_count, instance_count, cluster_info_count = 0, instance_info_count = 0;
	struct section *definition_sections;
	boolean *definition_read;

	if (!h2_cache_block(cache, build->sbsp + H2_SBSP_MATERIALS, H2_MATERIAL_SIZE, &count, &elements))
		return FALSE;
	build->material_count = count;
	build->material_shader = malloc((count + 1) * sizeof(short));
	if (!build->material_shader)
		return FALSE;
	for (i = 0; i < count; i++)
	{
		long shader = h2_cache_reference(cache, elements + H2_MATERIAL_SIZE * i + 8);

		if (shader == NONE)
			shader = h2_cache_reference(cache, elements + H2_MATERIAL_SIZE * i);
		build->material_shader[i] = world_shader_index(build, shader);
	}
	if (lightmaps_begin(build))
	{
		h2_cache_block(cache, build->lightmap_group + 0x28, 4, &cluster_info_count, &cluster_info);
		h2_cache_block(cache, build->lightmap_group + 0x48, 4, &instance_info_count, &instance_info);
	}
	if (!h2_cache_block(cache, build->sbsp + H2_SBSP_CLUSTERS, H2_CLUSTER_SIZE, &build->cluster_count, &clusters) ||
		build->cluster_count > 512)
	{
		return FALSE;
	}
	for (i = 0; i < build->cluster_count && !build->result->why[0]; i++)
	{
		struct section s;
		struct placed_page *page = page_neutral(build);

		if (i < cluster_info_count)
		{
			unsigned char const *info = h2_cache_at(cache, cluster_info + 4 * i, 4);

			page = page_place(build, read16(info), (signed char)info[2]);
		}
		if (section_read(build, clusters + H2_CLUSTER_SIZE * i, &s))
		{
			geometry_add_whole(build, &s, (short)i, NULL, page);
			section_free(&s);
		}
	}
	if (!h2_cache_block(cache, build->sbsp + H2_SBSP_INSTANCE_DEFINITIONS, H2_INSTANCE_DEFINITION_SIZE,
			&definition_count, &definitions) ||
		!h2_cache_block(cache, build->sbsp + H2_SBSP_INSTANCES, H2_INSTANCE_SIZE, &instance_count, &instances))
	{
		definition_count = instance_count = 0;
	}
	definition_sections = calloc(definition_count + 1, sizeof(*definition_sections));
	definition_read = calloc(definition_count + 1, sizeof(*definition_read));
	for (i = 0; i < instance_count && definition_sections && definition_read && !build->result->why[0]; i++)
	{
		unsigned char const *instance = h2_cache_at(cache, instances + H2_INSTANCE_SIZE * i, H2_INSTANCE_SIZE);
		short definition = read16(instance + 0x34);
		float matrix[13];
		struct section *s;
		struct placed_page *page = page_neutral(build);
		int k;

		if (definition < 0 || definition >= definition_count)
			continue;
		s = &definition_sections[definition];
		if (!definition_read[definition])
		{
			definition_read[definition] = TRUE;
			section_read(build, definitions + H2_INSTANCE_DEFINITION_SIZE * definition, s);
		}
		if (!s->vertex_count)
			continue;
		for (k = 0; k < 12; k++)
			matrix[k] = readf(instance + 4 + 4 * k);
		matrix[12] = readf(instance);
		if (i < instance_info_count)
		{
			unsigned char const *info = h2_cache_at(cache, instance_info + 4 * i, 4);

			page = page_place(build, read16(info), (signed char)info[2]);
		}
		build->instance_incident = page->page >= 0 ?
			h2_lighting_instance_incident(cache, build->lightmap_group, i, s->vertex_count) : NULL;
		geometry_add_whole(build, s, NONE, matrix, page);
		free(build->instance_incident);
		build->instance_incident = NULL;
	}
	for (i = 0; definition_sections && i < definition_count; i++)
		section_free(&definition_sections[i]);
	free(definition_sections);
	free(definition_read);
	/* the decorators - the grass, the rubble and the debris (Outskirts'
	BSP 0: 80,000 of its 168,000 triangles), as level_gather adds them */
	if (!build->result->why[0] && !getenv("HALO_H2_WORLD_NO_DECORATORS"))
	{
		build->adding_decorators = TRUE;
		decorators_add(build);
		build->adding_decorators = FALSE;
	}
	return !build->result->why[0];
}

/* the builder's materials and atlases taken as the world's: the vertices
and triangles copied out, the atlases made textures as bsp_write makes them */
H2_ALIGN static boolean world_take(struct build *build)
{
	unsigned long texel_bytes = h2_lighting_atlas_32bit() ? 4 : 2;
	long i;
	short a;

	h2_world.groups = calloc(build->ce_material_count + 1, sizeof(*h2_world.groups));
	h2_world.buffers = calloc(2 * (build->ce_material_count + 1), sizeof(struct vertex_buffer));
	if (!h2_world.groups || !h2_world.buffers)
		return platform_log("h2 world: out of memory for %ld runs", build->ce_material_count), FALSE;
	for (i = 0; i < build->ce_material_count; i++)
	{
		struct material *m = &build->materials[i];
		struct h2_world_group *g = &h2_world.groups[h2_world.group_count];

		if (m->spilled && !materials_unspill(m, 1))
			return platform_log("h2 world: material %ld not back from the spill file", i), FALSE;
		if (!m->vertex_count || !m->triangle_count || m->shader == NONE)
			continue;
		snprintf(g->path, sizeof(g->path), "%s", build->shaders[m->shader].path);
		g->shader_tag = NONE;
		g->atlas = m->atlas;
		g->vertex_count = m->vertex_count;
		g->triangle_count = m->triangle_count;
		/* (the material's own vertices taken, not copied - the Vita's C heap
		held Outskirts' first BSP's twice no longer - and let go once its
		buffers are made, world_load) */
		g->triangles = malloc(m->triangles.size);
		if (!g->triangles || !m->vertices.data || !m->lightmap_vertices.data)
			return platform_log("h2 world: material %ld: out of memory", i), FALSE;
		g->vertices = m->vertices.data;
		g->lightmap_vertices = m->lightmap_vertices.data;
		memset(&m->vertices, 0, sizeof(m->vertices));
		memset(&m->lightmap_vertices, 0, sizeof(m->lightmap_vertices));
		/* the triangles in cluster order, a range a cluster (the builder's
		cluster of each: an instance's its centre's) */
		{
			short const *clusters = (short const *)m->clusters.data;
			long t, k, n = m->triangle_count;
			long *order = clusters && m->clusters.size >= (unsigned long)n * 2 ? malloc(n * sizeof(long)) : NULL;

			if (order)
			{
				/* (a counting sort by cluster, NONE first: the builder's
				clusters are under 512) */
				static long starts[514];

				memset(starts, 0, sizeof(starts));
				for (t = 0; t < n; t++)
					starts[(clusters[t] < 0 || clusters[t] > 511 ? -1 : clusters[t]) + 2]++;
				for (k = 1; k < 514; k++)
					starts[k] += starts[k - 1];
				for (t = 0; t < n; t++)
					order[starts[(clusters[t] < 0 || clusters[t] > 511 ? -1 : clusters[t]) + 1]++] = t;
				for (t = 0; t < n; t++)
					memcpy(g->triangles + 3 * t, (unsigned short const *)m->triangles.data + 3 * order[t], 6);
				g->ranges = malloc(n * sizeof(*g->ranges));
				for (t = 0; g->ranges && t < n; t++)
				{
					short c = clusters[order[t]];

					if (!g->range_count || g->ranges[g->range_count - 1].cluster != c || g->ranges[g->range_count - 1].count >= 256)
					{
						g->ranges[g->range_count].cluster = c;
						g->ranges[g->range_count].first = t;
						g->ranges[g->range_count].count = 0;
						g->range_count++;
					}
					g->ranges[g->range_count - 1].count++;
				}
				free(order);
				/* each range's bounding sphere (its box's centre, the farthest
				corner) */
				for (t = 0; g->ranges && t < g->range_count; t++)
				{
					struct h2_world_range *range = &g->ranges[t];
					float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
					long u;
					int c3;

					for (u = range->first; u < range->first + range->count; u++)
					{
						for (k = 0; k < 3; k++)
						{
							unsigned short vertex = g->triangles[3 * u + k];
							float const *position = (float const *)(g->vertices + 32 * vertex);

							for (c3 = 0; c3 < 3; c3++)
							{
								if (position[c3] < lo[c3])
									lo[c3] = position[c3];
								if (position[c3] > hi[c3])
									hi[c3] = position[c3];
							}
						}
					}
					range->radius = 0.0f;
					for (c3 = 0; c3 < 3; c3++)
					{
						range->center[c3] = 0.5f * (lo[c3] + hi[c3]);
						range->radius += 0.25f * (hi[c3] - lo[c3]) * (hi[c3] - lo[c3]);
					}
					range->radius = (float)sqrt(range->radius);
				}
			}
			else
				memcpy(g->triangles, m->triangles.data, m->triangles.size);
		}
		{
			long v;
			int k;

			for (k = 0; k < 3; k++)
				g->centroid[k] = 0.0f;
			for (v = 0; v < g->vertex_count; v++)
				for (k = 0; k < 3; k++)
					g->centroid[k] += readf(g->vertices + 32 * v + 4 * k) / (float)g->vertex_count;
		}
		g->buffers = &h2_world.buffers[2 * h2_world.group_count];
		h2_world.group_count++;
	}
	h2_world.atlas_hardware = calloc(build->atlas_count + 1, texture_cache_hardware_format_size());
	for (a = 0; h2_world.atlas_hardware && a < build->atlas_count; a++)
	{
		struct atlas *atlas = &build->atlases[a];
		struct bitmap_data *bitmap = &h2_world.atlas_bitmaps[a];
		unsigned char *texels;
		long x, y;

		if (!atlas->rgb && atlas->spilled)
		{
			atlas->rgb = malloc((unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * 3);
			if (!atlas->rgb || !spill_get(atlas->rgb, (unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * 3, atlas->spill))
				return platform_log("h2 world: atlas %d not back from the spill file", (int)a), FALSE;
			atlas->spilled = FALSE;
		}
		if (!atlas->rgb)
			continue;
		/* (the last world's block for this page again: side blocks are not
		given back, so each one is kept for the next BSP's - Outskirts' fifth
		switch found none left) */
		texels = world_atlas_pool_bytes[a] == (unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * texel_bytes ?
			world_atlas_pool[a] : NULL;
		if (!texels)
			texels = platform_contiguous_side_alloc((unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * texel_bytes, 4096);
		/* (no side blocks - the desktop's fixed window -: the window's own) */
		if (!texels)
			texels = window_alloc((unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * texel_bytes);
		if (texels && texels != world_atlas_pool[a])
		{
			/* (a block of another size: kept, not reused - a tier change) */
			world_atlas_pool[a] = texels;
			world_atlas_pool_bytes[a] = (unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * texel_bytes;
		}
		if (!texels)
			return platform_log("h2 world: atlas %d: no side block of %lu KB", (int)a,
				(unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * texel_bytes / 1024), FALSE;
		/* (bsp_write's: r5g6b5 dithered, or 32-bit, swizzled as the Xbox's
		power-of-two textures are) */
		if (texel_bytes == 2)
			h2_lighting_atlas_dither_565(atlas->rgb, LIGHTMAP_ATLAS);
		for (y = 0; y < LIGHTMAP_ATLAS; y++)
		{
			for (x = 0; x < LIGHTMAP_ATLAS; x++)
			{
				unsigned char const *c = atlas->rgb + 3 * (y * LIGHTMAP_ATLAS + x);

				if (texel_bytes == 4)
					write32(texels + 4 * morton(x, y), 0xFF000000UL | (unsigned long)c[0] << 16 | (unsigned long)c[1] << 8 | c[2]);
				else
					write16(texels + 2 * morton(x, y),
						(long)(((unsigned long)(c[0] >> 3) << 11) | ((unsigned long)(c[1] >> 2) << 5) | (c[2] >> 3)));
			}
		}
		memset(bitmap, 0, sizeof(*bitmap));
		bitmap->signature = 'bitm';
		bitmap->width = LIGHTMAP_ATLAS;
		bitmap->height = LIGHTMAP_ATLAS;
		bitmap->depth = 1;
		bitmap->type = 0;
		bitmap->format = texel_bytes == 4 ? 11 : 6;
		bitmap->flags = 1;  /* (power of two) */
		bitmap->cache_block_index = NONE;
		bitmap->pixels_size = (long)((unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * texel_bytes);
		bitmap->base_address = texels;
		texture_cache_hardware_format_make(bitmap, h2_world.atlas_hardware + a * texture_cache_hardware_format_size());
		bitmap->hardware_format = h2_world.atlas_hardware + a * texture_cache_hardware_format_size();
		h2_world.atlas_texels[a] = texels;
	}
	h2_world.atlas_count = build->atlas_count;
	return TRUE;
}

H2_ALIGN static void world_build_free(struct build *build)
{
	long i;
	short a;

	for (i = 0; i < build->ce_material_count; i++)
	{
		struct material *m = &build->materials[i];

		window_free(m->vertices.data, m->vertices.capacity);
		window_free(m->lightmap_vertices.data, m->lightmap_vertices.capacity);
		window_free(m->triangles.data, m->triangles.capacity);
		window_free(m->clusters.data, m->clusters.capacity);
		window_free(m->bounds.data, m->bounds.capacity);
	}
	free(build->materials);
	for (a = 0; a < build->atlas_count; a++)
		window_free(build->atlases[a].rgb, (unsigned long)LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * 3);
	free(build->placed);
	free(build->material_shader);
}

/* the collision BSP converted by the builder's own collision_convert into
memory of its own: once to measure, once into a block that size whose
address the converted blocks take as theirs (region link), so that the
engine reads it as it reads the level's */
H2_ALIGN static boolean world_collision_read(struct build *build)
{
	unsigned long h2 = h2_cache_read32(build->cache, build->sbsp + H2_SBSP_COLLISION_BSP + 4);
	struct region r;
	unsigned long element, size;

	memset(&r, 0, sizeof(r));
	region_alloc(&r, 16);
	element = region_block(&r, 0, 1, 0x60);
	if (r.b.failed || !collision_convert(build, &r, element, h2, NONE))
	{
		window_free(r.b.data, r.b.capacity);
		return FALSE;
	}
	size = r.b.size;
	window_free(r.b.data, r.b.capacity);
	h2_world.collision_memory = malloc(size + 64);
	if (!h2_world.collision_memory)
		return FALSE;
	memset(&r, 0, sizeof(r));
	r.b.data = h2_world.collision_memory;
	r.b.capacity = size + 64;
	r.link = (unsigned long)h2_world.collision_memory;
	region_alloc(&r, 16);
	element = region_block(&r, 0, 1, 0x60);
	if (r.b.failed || r.b.data != h2_world.collision_memory || !collision_convert(build, &r, element, h2, NONE) ||
		r.b.data != h2_world.collision_memory)
	{
		if (r.b.data != h2_world.collision_memory)
			window_free(r.b.data, r.b.capacity);
		free(h2_world.collision_memory);
		h2_world.collision_memory = NULL;
		return FALSE;
	}
	h2_world.collision_element = h2_world.collision_memory + element;
	return TRUE;
}

/* the collision BSP converted into room (the BSP's room after it in the tag
cache, cache_files.c, the builder's measure of it): made there at once - the
room is never grown or moved, past it the conversion fails - its element
copied into the BSP's */
H2_ALIGN static boolean world_collision_into(struct build *build, unsigned char *room, unsigned long room_size,
	unsigned char *bsp_element)
{
	unsigned long h2 = h2_cache_read32(build->cache, build->sbsp + H2_SBSP_COLLISION_BSP + 4);
	struct region r;
	unsigned long element;

	memset(&r, 0, sizeof(r));
	r.b.data = room;
	r.b.capacity = room_size;
	r.b.fixed = TRUE;
	r.link = (unsigned long)room;
	region_alloc(&r, 16);
	element = region_block(&r, 0, 1, 0x60);
	if (r.b.failed || !collision_convert(build, &r, element, h2, NONE) || r.b.failed || r.b.data != room)
	{
		platform_log("h2 world: the collision BSP %s (the level's room %lu bytes, %lu used)",
			r.b.failed ? "read from the map does not fit" : "cannot be read from the map", room_size, r.b.size);
		return FALSE;
	}
	memcpy(bsp_element, room + element, 0x60);
	return TRUE;
}

H2_ALIGN static void world_load(char const *maps_directory, char const *name, long bsp, unsigned char *room,
	unsigned long room_size, unsigned char *bsp_element)
{
	struct h2_level_build_result result;
	struct build *build;
	char why[H2_CACHE_WHY_SIZE];
	long i;

	/* (the last level's: its groups' copies; the side blocks are kept, as
	the texture streaming's are) */
	for (i = 0; i < h2_world.group_count; i++)
	{
		window_free(h2_world.groups[i].vertices, 0);
		window_free(h2_world.groups[i].lightmap_vertices, 0);
		free(h2_world.groups[i].triangles);
		free(h2_world.groups[i].ranges);
	}
	world_collision_install(FALSE);
	free(h2_world.collision_memory);
	for (i = 0; h2_world.buffers && i < 2 * h2_world.group_count; i++)
		rasterizer_vertex_buffer_delete(&h2_world.buffers[i]);
	for (i = 0; i < h2_world.group_count; i++)
		if (h2_world.groups[i].index_buffer)
			IDirect3DIndexBuffer8_Release((D3DIndexBuffer *)h2_world.groups[i].index_buffer);
	free(h2_world.groups);
	free(h2_world.buffers);
	free(h2_world.atlas_hardware);
	memset(&h2_world, 0, sizeof(h2_world));
	if (!h2_world_enabled() || !maps_directory)
		return;
	build = calloc(1, sizeof(*build));
	if (!build)
		return;
	memset(&result, 0, sizeof(result));
	build->result = &result;
	build->cache = h2_cache_open(maps_directory, name, why, sizeof(why));
	if (!build->cache)
	{
		platform_log("h2 world: %s.map cannot be read: %s", name, why);
		free(build);
		return;
	}
	why[0] = 0;
	if (!h2_cache_structure_load(build->cache, bsp, &build->sbsp, &build->lightmap, why, sizeof(why)))
		;
	/* (the collision first, into the BSP's room: before the geometry's
	gathering holds the memory the map's chunks are read into) */
	else if (room && !world_collision_into(build, room, room_size, bsp_element))
		snprintf(why, sizeof(why), "its collision BSP not read");
	else if (!world_gather(build))
		snprintf(why, sizeof(why), "its geometry not gathered (%ld materials, %ld clusters)", (long)build->material_count,
			build->cluster_count);
	else if (!world_take(build))
		snprintf(why, sizeof(why), "its runs not taken (%ld materials, %d atlases)", build->ce_material_count, (int)build->atlas_count);
	else if (!room && !world_collision_read(build))
		snprintf(why, sizeof(why), "its collision BSP not read");
	else
	{
		/* (the buffers made now, on the loading thread, as a Custom Edition
		map's converted structure's are - custom_edition_geometry.c - and
		read in place) */
		boolean rasterizer_vertex_buffer_new(struct vertex_buffer *vertex_buffer, long vertex_type, long count,
			void const *vertices, long buffer_size);

		for (i = 0; i < h2_world.group_count; i++)
		{
			struct h2_world_group *g = &h2_world.groups[i];

			{
				D3DIndexBuffer *index_buffer = NULL;
				BYTE *locked = NULL;

				if (IDirect3DDevice8_CreateIndexBuffer(global_d3d_device, (UINT)(g->triangle_count * 6), D3DUSAGE_WRITEONLY,
						D3DFMT_INDEX16, D3DPOOL_MANAGED, &index_buffer) >= 0 && index_buffer)
				{
					IDirect3DIndexBuffer8_Lock(index_buffer, 0, (UINT)(g->triangle_count * 6), &locked, 0);
					if (locked)
						memcpy(locked, g->triangles, (unsigned long)g->triangle_count * 6);
					IDirect3DIndexBuffer8_Unlock(index_buffer);
					g->index_buffer = index_buffer;
				}
			}
			if (rasterizer_vertex_buffer_new(&g->buffers[0], _rasterizer_vertex_type_environment_compressed, g->vertex_count,
					g->vertices, g->vertex_count * 32) &&
				rasterizer_vertex_buffer_new(&g->buffers[1], _rasterizer_vertex_type_environment_lightmap_compressed,
					g->vertex_count, g->lightmap_vertices, g->vertex_count * 8))
			{
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
				void halo_d3d_buffer_in_place(const void *buffer, int in_place);

				halo_d3d_buffer_in_place(g->buffers[0].hardware_format, TRUE);
				halo_d3d_buffer_in_place(g->buffers[1].hardware_format, TRUE);
#endif
			}
			/* (the buffers hold their own copies: the run's let go) */
			window_free(g->vertices, 0);
			window_free(g->lightmap_vertices, 0);
			free(g->triangles);
			g->vertices = g->lightmap_vertices = NULL;
			g->triangles = NULL;
		}
		h2_world.loaded = TRUE;
		platform_log("h2 world: %s: its world read from the map - %ld runs, %d lightmap atlases (structure BSP %ld)", name,
			h2_world.group_count, (int)h2_world.atlas_count, bsp);
	}
	if (!h2_world.loaded)
		platform_log("h2 world: %s: its world not read (%s): the level's own drawn", name, result.why[0] ? result.why : why);
	world_build_free(build);
	h2_cache_close(build->cache);
	free(build);
}

/* the maps folder the levels resolve in, and the level whose world was read
last: read as the level is first drawn - a level is resolved more than once
(the menus' lists resolve each), not only before it loads */
static char world_maps_directory[512];
static char world_level[64];
static long world_bsp = -1;

void h2_world_level_resolved(char const *maps_directory, char const *name)
{
	(void)name;
	if (maps_directory)
		snprintf(world_maps_directory, sizeof(world_maps_directory), "%s", maps_directory);
}

/* (h2_world_active, the render thread) the loaded level's world, read when
the level changes */
static void world_follow_level(void)
{
	extern long global_scenario_index;
	extern short global_structure_bsp_index;
	char const *path, *name;

	if (global_scenario_index == NONE || !world_maps_directory[0])
		return;
	path = tag_get_name(global_scenario_index);
	name = path ? strrchr(path, '\\') : NULL;
	name = name ? name + 1 : path;
	if (!name || (!strcmp(name, world_level) && world_bsp == global_structure_bsp_index))
		return;
	snprintf(world_level, sizeof(world_level), "%s", name);
	/* (the structure BSP the level shows now: a campaign level's switch
	reads the next one's world - the level's BSPs are the map's, in order) */
	world_bsp = global_structure_bsp_index;
	world_load(world_maps_directory, name, world_bsp < 0 ? 0 : world_bsp, NULL, 0, NULL);
}

/* (scenario_switch_structure_bsp, the game's thread) the BSP just loaded:
its world read now, with the level's load or the switch's, not at the
first frame drawn (which still reads it if this did not) */
void h2_world_structure_bsp_loaded(void)
{
	/* (a level with no world of its own: read with its BSP already,
	h2_world_structure_bsp_read - its collision the BSP's) */
	if (world_required || !h2_world_enabled())
		return;
	/* (this BSP's collision now the map's - in place before the switch's
	reconnections and the objects' first tick) */
	h2_world.collision_installed = FALSE;
	world_follow_level();
	world_collision_install(TRUE);
}

unsigned long h2_world_structure_bsp_room(struct scenario_structure_bsp_reference const *reference)
{
	boolean cache_file_is_halo2_level(void);
	unsigned long room;

	if (!reference || !cache_file_is_halo2_level())
		return 0;
	memcpy(&room, (unsigned char const *)reference + 0xC, 4);
	return room;
}

boolean h2_world_structure_bsp_read(struct scenario_structure_bsp_reference const *reference, void *structure_bsp,
	void *room, unsigned long room_size)
{
	extern long global_scenario_index;
	struct scenario *scenario;
	struct structure_bsp *bsp = structure_bsp;
	char const *path, *name;
	long index;

	/* (a BSP with its own world: nothing read here) */
	world_required = room_size != 0;
	if (!world_required)
		return TRUE;
	if (global_scenario_index == NONE || !world_maps_directory[0] || !bsp || bsp->collision_bsp.count != 1 ||
		!bsp->collision_bsp.address)
		return FALSE;
	scenario = tag_get('scnr', global_scenario_index);
	if (!scenario || (unsigned char const *)reference < (unsigned char const *)scenario->structure_bsp_references.address)
		return FALSE;
	index = (long)(((unsigned char const *)reference - (unsigned char const *)scenario->structure_bsp_references.address) /
		sizeof(struct scenario_structure_bsp_reference));
	if (index >= scenario->structure_bsp_references.count)
		return FALSE;
	path = tag_get_name(global_scenario_index);
	name = path ? strrchr(path, '\\') : NULL;
	name = name ? name + 1 : path;
	if (!name)
		return FALSE;
	/* (h2_world_active's following of the level: this one read) */
	snprintf(world_level, sizeof(world_level), "%s", name);
	world_bsp = index;
	world_load(world_maps_directory, name, index, room, room_size, bsp->collision_bsp.address);
	return h2_world.loaded;
}
