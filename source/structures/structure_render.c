/*
STRUCTURE_RENDER.C

symbols in this file:
00184D30 0050:
	_structure_render_set_fog_offset (0000)
00184D80 0020:
	_compare_surface_indices (0000)
00184DA0 0100:
	_structure_render_dynamic_triangles_from_bitvector (0000)
00184EA0 0080:
	_structure_render_dynamic_triangles_from_indices (0000)
00184F20 00c0:
	_structure_render_build_dynamic_triangles (0000)
00184FE0 0260:
	_structure_render_pass (0000)
00185240 0120:
	_structure_render_preprocess (0000)
00185360 00b0:
	_structure_render_lightmaps (0000)
00185410 0080:
	_structure_render_diffuse_texture (0000)
00185490 0070:
	_structure_render_specular_lightmaps (0000)
00185500 0050:
	_structure_render_reflection_lightmap_masks (0000)
00185550 0040:
	_structure_render_reflection_mirrors (0000)
00185590 0080:
	_structure_render_reflections (0000)
00185610 0080:
	_structure_render_transparent_geometry (0000)
00185690 0080:
	_structure_render_fog (0000)
00185710 0070:
	_structure_render_fog_screen (0000)
00185780 0130:
	_structure_render_specular_light (0000)
001858B0 0130:
	_structure_render_diffuse_light (0000)
001859E0 0100:
	_structure_render_shadow (0000)
002A17E8 001e:
	??_C@_0BO@IFCJOOII@render_structure_shadows_draw?$AA@ (0000)
002A1808 0019:
	??_C@_0BJ@LHNNMHCN@render_structure_shadows?$AA@ (0000)
002A1824 0025:
	??_C@_0CF@BNBKIEIJ@render_structure_diffuse_lights_@ (0000)
002A184C 0020:
	??_C@_0CA@HHIKFCNA@render_structure_diffuse_lights?$AA@ (0000)
002A186C 0026:
	??_C@_0CG@DKGBAEP@render_structure_specular_lights@ (0000)
002A1894 0021:
	??_C@_0CB@HDMNCMAJ@render_structure_specular_lights@ (0000)
002A18B8 0015:
	??_C@_0BF@FGONPFDO@render_structure_fog?$AA@ (0000)
002A18D0 0026:
	??_C@_0CG@INKKMOOJ@render_structure_transparent_geo@ (0000)
002A18F8 001d:
	??_C@_0BN@HGHIIJ@render_structure_reflections?$AA@ (0000)
002A1918 0022:
	??_C@_0CC@GOLKDEIH@render_structure_diffuse_texture@ (0000)
002A193C 001b:
	??_C@_0BL@MIJLHPO@render_structure_lightmaps?$AA@ (0000)
002A1958 0027:
	??_C@_0CH@CNKEDOPG@render_structure_build_triangle_@ (0000)
002A1980 002b:
	??_C@_0CL@FLJBJLNG@?$CBstructure_render_globals?4fog_of@ (0000)
002A19AC 002d:
	??_C@_0CN@IJHJEMLI@c?3?2halo?2SOURCE?2structures?2struct@ (0000)
002A19DC 003c:
	??_C@_0DM@OPJNGOOB@surface_index_index?$DO?$DN0?5?$CG?$CG?5surfac@ (0000)
002A1A18 0030:
	??_C@_0DA@GELBPONP@unable?5to?5allocate?5dynamic?5struc@ (0000)
002A1A48 0044:
	??_C@_0EE@DHHGDPGL@there?5are?5more?5surfaces?5than?5mat@ (0000)
0030F340 47aa:
	_debug_leaf_index (0000)
	_debug_leaf_portal_index (0004)
004C0CD0 0018:
	_structure_render_globals (0000)
*/

/* ---------- headers */

#include "cseries.h"
#include "structure_render.h"

#include "bitmaps/bitmap_group_runtime.h"
#include "cseries/errors.h"
#include "cseries/profile.h"
#include "cseries/sort.h"
#include "physics/breakable_surfaces.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_environment.h"
#ifdef HALO_LINUX
#include "rasterizer/rasterizer_lights.h"
#endif
#include "render/render.h"
#include "scenario/scenario.h"
#include "shaders/shader_definitions.h"
#include "shaders/shaders.h"
#include "structures/leaf_map.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_visibility.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_LOCALLY_RENDERED_SURFACES = 4096,
};

enum
{
	_structure_material_coplanar_bit = 0,
	_structure_material_fog_plane_bit,
};

/* ---------- macros */

/* ---------- structures */

struct structure_render_globals
{
	boolean environment_geometry_valid;
	long environment_triangles_index;
	boolean fog_offset_valid;
	real_vector3d fog_offset_vector;
};

typedef char verify_structure_render_environment_geometry_valid_offset[
	offsetof(
		struct structure_render_globals,
		environment_geometry_valid) == 0x0 ? 1 : -1];
typedef char verify_structure_render_environment_triangles_index_offset[
	offsetof(
		struct structure_render_globals,
		environment_triangles_index) == 0x4 ? 1 : -1];
typedef char verify_structure_render_fog_offset_valid_offset[
	offsetof(
		struct structure_render_globals,
		fog_offset_valid) == 0x8 ? 1 : -1];
typedef char verify_structure_render_fog_offset_vector_offset[
	offsetof(
		struct structure_render_globals,
		fog_offset_vector) == 0xC ? 1 : -1];
typedef char verify_structure_render_globals_size[
	sizeof(struct structure_render_globals) == 0x18 ? 1 : -1];

/* ---------- prototypes */

static boolean compare_surface_indices(
	long surface_index1,
	long surface_index2);
static void structure_render_dynamic_triangles_from_bitvector(
	render_surface_count surface_count,
	long *surface_indices,
	unsigned long *surface_flags,
	short *triangles);
static void structure_render_dynamic_triangles_from_indices(
	render_surface_count surface_count,
	long *surface_indices,
	short *triangles);
static long structure_render_build_dynamic_triangles(
	long *surface_indices,
	render_surface_count surface_count,
	unsigned long *surface_flags);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
/* (port, the Vita's native renderer: rasterizer_vita_environment.c's
merged passes) the surfaces something draws on between the lightmap pass
and the diffuse texture pass - the dynamic lights' and the objects'
shadows' own lists, or every surface (a light over the whole list, the
decals: structure_render_merge_touch_all) - which keep the two passes; the
others the merged pass draws once */
void rasterizer_vita_merge_begin(void);
void rasterizer_vita_merge_resolve(void (*partition)(long first_triangle_index, long triangle_count,
	unsigned short *touched, long *touched_count, unsigned short *untouched, long *untouched_count));
void rasterizer_vita_merge_end(void);
void structure_render_merge_touch_all(void);
static unsigned long structure_merge_touched[MAXIMUM_SURFACES_PER_STRUCTURE / LONG_BITS];
static boolean structure_merge_touched_all;
/* (any surface marked this frame) */
static boolean structure_merge_touched_any;
static unsigned long structure_merge_marks;

static void structure_merge_touch(long const *surface_indices, long surface_count)
{
	long index;

	structure_merge_marks++;
	for (index = 0; index < surface_count; index++)
	{
		long surface_index = surface_indices[index];

		if (surface_index >= 0 && surface_index < MAXIMUM_SURFACES_PER_STRUCTURE)
		{
			structure_merge_touched[surface_index / LONG_BITS] |= 1UL << (surface_index % LONG_BITS);
			structure_merge_touched_any = TRUE;
		}
	}
}

/* a decal drawn between the passes (rasterizer_xbox_decals.c): the
surfaces its sphere reaches, as a light's (structure_visibility_build_surfaces),
kept per decal - a level's decals stay where they are - in a cache keyed by
the decal and its creation time */
#define STRUCTURE_MERGE_DECAL_SLOTS 512
#define STRUCTURE_MERGE_DECAL_SURFACES 24
static struct
{
	long decal_index, creation_time;
	struct structure_bsp *structure_bsp;
	real_point3d center;
	real radius;
	short count;
	long surfaces[STRUCTURE_MERGE_DECAL_SURFACES];
} structure_merge_decals[STRUCTURE_MERGE_DECAL_SLOTS];

void structure_render_merge_touch_decal(long decal_index, long creation_time, real_point3d const *center, real radius)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	unsigned long slot = ((unsigned long)decal_index * 2654435761UL) % STRUCTURE_MERGE_DECAL_SLOTS;
	long surface_indices[256];
	short count;

	if (structure_merge_decals[slot].structure_bsp == structure_bsp && structure_merge_decals[slot].decal_index == decal_index &&
		structure_merge_decals[slot].creation_time == creation_time && structure_merge_decals[slot].radius == radius &&
		!csmemcmp(&structure_merge_decals[slot].center, center, sizeof(*center)))
	{
		structure_merge_touch(structure_merge_decals[slot].surfaces, structure_merge_decals[slot].count);
		return;
	}
	count = structure_visibility_build_surfaces(surface_indices, 256, center, radius, NULL, 0, NULL, 0, NULL);
	if (count >= 256)
	{
		structure_render_merge_touch_all();
		return;
	}
	structure_merge_touch(surface_indices, count);
	if (count <= STRUCTURE_MERGE_DECAL_SURFACES)
	{
		structure_merge_decals[slot].structure_bsp = structure_bsp;
		structure_merge_decals[slot].decal_index = decal_index;
		structure_merge_decals[slot].creation_time = creation_time;
		structure_merge_decals[slot].center = *center;
		structure_merge_decals[slot].radius = radius;
		structure_merge_decals[slot].count = count;
		csmemcpy(structure_merge_decals[slot].surfaces, surface_indices, count * sizeof(surface_indices[0]));
	}
}

/* (perf/h2-render-cost) a Halo 2 level's world (h2_world.h) has no
surfaces of the structure's: what a dynamic light's or a shadow's pass draws
on it is marked as the spans of the world runs' own index buffers it drew
(structure_render_world_pass), and a lightmap run is touched when one of
them overlaps it - its two passes kept whole, never split by surfaces (the
surface partition below reads the structure's surface list, which the world's
runs are not in) */
boolean h2_world_active(void);
#define STRUCTURE_MERGE_WORLD_SPANS 4096
static struct { long buffer, first, end; } structure_merge_world_spans[STRUCTURE_MERGE_WORLD_SPANS];
static long structure_merge_world_span_count;
static boolean structure_merge_world_marking;
static long structure_merge_run_buffer = NONE;

static void structure_merge_world_touch(long buffer, long first, long count)
{
	if (!structure_merge_world_marking)
		return;
	structure_merge_marks++;
	if (structure_merge_world_span_count >= STRUCTURE_MERGE_WORLD_SPANS)
	{
		structure_merge_touched_all = TRUE;
		return;
	}
	structure_merge_world_spans[structure_merge_world_span_count].buffer = buffer;
	structure_merge_world_spans[structure_merge_world_span_count].first = first;
	structure_merge_world_spans[structure_merge_world_span_count].end = first + count;
	structure_merge_world_span_count++;
}

/* (rasterizer_vita_merge_resolve, before a run's partition) the run's
dynamic triangle buffer */
void structure_render_merge_run_buffer(long dynamic_triangle_buffer_index)
{
	structure_merge_run_buffer = dynamic_triangle_buffer_index;
}

void structure_render_merge_touch_all(void)
{
	structure_merge_marks++;
	structure_merge_touched_all = TRUE;
}

unsigned long structure_render_merge_marks(void)
{
	return structure_merge_marks;
}

/* a run of the scene's environment triangles (the preprocess's list, a
triangle a surface, in its order) split by whether something drew on its
surface: three indices a triangle, the surface's own */
static void structure_merge_partition(long first_triangle_index, long triangle_count, unsigned short *touched,
	long *touched_count, unsigned short *untouched, long *untouched_count)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	long index;

	*touched_count = *untouched_count = 0;
	if (triangle_count <= 0)
		return;
	/* (a Halo 2 world's run: touched whole or not at all, by the spans the
	lights and shadows drew; a mark of the structure's surfaces - a decal's -
	keeps every run's two passes) */
	if (h2_world_active())
	{
		boolean marked = structure_merge_touched_all || structure_merge_touched_any;
		long span;

		for (span = 0; span < structure_merge_world_span_count && !marked; span++)
		{
			marked = structure_merge_world_spans[span].buffer == structure_merge_run_buffer &&
				structure_merge_world_spans[span].first < first_triangle_index + triangle_count &&
				structure_merge_world_spans[span].end > first_triangle_index;
		}
		if (marked)
			*touched_count = triangle_count;
		else
			*untouched_count = triangle_count;
		return;
	}
	if (!structure_merge_touched_all)
	{
		/* (no surface of the run's range marked - the run's surfaces are in
		ascending order: untouched whole, its own indices kept, nothing
		written) */
		long low = render.environment_surface_indices[first_triangle_index];
		long high = render.environment_surface_indices[first_triangle_index + triangle_count - 1];
		long word;
		boolean marked = FALSE;

		if (structure_merge_touched_any && low >= 0 && high < MAXIMUM_SURFACES_PER_STRUCTURE)
		{
			for (word = low / LONG_BITS; word <= high / LONG_BITS && !marked; word++)
				marked = structure_merge_touched[word] != 0;
		}
		if (!marked)
		{
			*untouched_count = triangle_count;
			return;
		}
	}
	for (index = 0; index < triangle_count; index++)
	{
		long surface_index = render.environment_surface_indices[first_triangle_index + index];
		struct structure_surface const *surface = TAG_BLOCK_GET_ELEMENT(&structure_bsp->surfaces, surface_index,
			struct structure_surface);
		boolean marked = structure_merge_touched_all ||
			(structure_merge_touched[surface_index / LONG_BITS] & (1UL << (surface_index % LONG_BITS))) != 0;
		unsigned short *out = marked ? touched + 3 * (*touched_count)++ : untouched + 3 * (*untouched_count)++;

		out[0] = surface->vertex_indices[0];
		out[1] = surface->vertex_indices[1];
		out[2] = surface->vertex_indices[2];
	}
}
#endif

static void structure_render_pass(
	long *surface_indices,
	render_surface_count surface_count,
	long dynamic_triangles_index,
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags));

/* ---------- globals */

static struct structure_render_globals structure_render_globals;

long debug_leaf_index = NONE;
long debug_leaf_portal_index = NONE;

static struct profile_section render_structure_build_triangle_arrays_section =
	{ "render_structure_build_triangle_arrays", NONE, TRUE };
static struct profile_section render_structure_lightmaps_section =
	{ "render_structure_lightmaps", NONE, TRUE };
static struct profile_section render_structure_diffuse_textures_section =
	{ "render_structure_diffuse_textures", NONE, TRUE };
static struct profile_section render_structure_reflections_section =
	{ "render_structure_reflections", NONE, TRUE };
static struct profile_section render_structure_transparent_geometry_section =
	{ "render_structure_transparent_geometry", NONE, TRUE };
static struct profile_section render_structure_fog_section =
	{ "render_structure_fog", NONE, TRUE };
static struct profile_section render_structure_specular_lights_section =
	{ "render_structure_specular_lights", NONE, TRUE };
static struct profile_section render_structure_specular_lights_draw_section =
	{ "render_structure_specular_lights_draw", NONE, TRUE };
static struct profile_section render_structure_diffuse_lights_section =
	{ "render_structure_diffuse_lights", NONE, TRUE };
static struct profile_section render_structure_diffuse_lights_draw_section =
	{ "render_structure_diffuse_lights_draw", NONE, TRUE };
static struct profile_section render_structure_shadows_section =
	{ "render_structure_shadows", NONE, TRUE };
static struct profile_section render_structure_shadows_draw_section =
	{ "render_structure_shadows_draw", NONE, TRUE };

static short report_dynamic_structure_triangle_failure = TRUE;

/* ---------- public code */

#ifdef HALO_LINUX
/* (port: render.c, a menu backdrop's frame kept without its 3D) the
window's fog offset let go as structure_render_preprocess does at its end */
void structure_render_fog_offset_reset(
	void)
{
	structure_render_globals.fog_offset_valid = FALSE;
	structure_render_globals.fog_offset_vector = *global_zero_vector3d;
}
#endif

void structure_render_set_fog_offset(
	real_vector3d *vector_offset)
{
	match_assert(
		"c:\\halo\\SOURCE\\structures\\structure_render.c",
		103,
		!structure_render_globals.fog_offset_valid);

	structure_render_globals.fog_offset_valid = TRUE;
	structure_render_globals.fog_offset_vector.i = vector_offset->i;
	structure_render_globals.fog_offset_vector.j = vector_offset->j;
	structure_render_globals.fog_offset_vector.k = vector_offset->k;

	return;
}

/* ---------- private code */

static boolean compare_surface_indices(
	long surface_index1,
	long surface_index2)
{
	if (surface_index1 < surface_index2)
	{
		return FALSE;
	}

	if (surface_index2 < surface_index1)
	{
		return TRUE;
	}

	return FALSE;
}

static void structure_render_dynamic_triangles_from_bitvector(
	render_surface_count surface_count,
	long *surface_indices,
	unsigned long *surface_flags,
	short *triangles)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	render_surface_count surface_index_index = 0;
	long surface_index = 0;

#ifdef HALO_LINUX
	/* (port) the set bits taken lowest first, by counting the zeros below
	them, rather than every bit of every word that has one: the same surfaces
	in the same order (the visible structure is thousands of surfaces a
	frame, in a bit vector of all of them) */
	if (structure_bsp->surfaces.count > 0)
	{
		long word_count = (structure_bsp->surfaces.count + LONG_BITS - 1) / LONG_BITS;
		long word_index;

		for (word_index = 0; word_index < word_count; word_index++)
		{
			unsigned long bits = surface_flags[word_index];

			if (word_index == word_count - 1 && (structure_bsp->surfaces.count % LONG_BITS))
				bits &= (1UL << (structure_bsp->surfaces.count % LONG_BITS)) - 1;
			while (bits)
			{
				struct structure_surface *surface;

				surface_index = word_index * LONG_BITS + __builtin_ctzl(bits);
				bits &= bits - 1;
				surface = TAG_BLOCK_GET_ELEMENT(
					&structure_bsp->surfaces,
					surface_index,
					struct structure_surface);
				match_assert(
					"c:\\halo\\SOURCE\\structures\\structure_render.c",
					421,
					surface_index_index>=0 && surface_index_index<surface_count);
				*surface_indices++ = surface_index;
				triangles[surface_index_index * NUMBER_OF_VERTICES_PER_TRIANGLE + 0] =
					surface->vertex_indices[0];
				triangles[surface_index_index * NUMBER_OF_VERTICES_PER_TRIANGLE + 1] =
					surface->vertex_indices[1];
				triangles[surface_index_index * NUMBER_OF_VERTICES_PER_TRIANGLE + 2] =
					surface->vertex_indices[2];
				surface_index_index++;
			}
		}
	}
	return;
#endif
	if (structure_bsp->surfaces.count > 0)
	{
		do
		{
			if (*surface_flags)
			{
				short bit_index;

				for (bit_index = 0;
					bit_index < LONG_BITS;
					bit_index++, surface_index++)
				{
					if (surface_index >= structure_bsp->surfaces.count)
					{
						break;
					}

					if (TEST_FLAG(*surface_flags, bit_index))
					{
						struct structure_surface *surface = TAG_BLOCK_GET_ELEMENT(
							&structure_bsp->surfaces,
							surface_index,
							struct structure_surface);

						match_assert(
							"c:\\halo\\SOURCE\\structures\\structure_render.c",
							421,
							surface_index_index>=0 && surface_index_index<surface_count);

						*surface_indices++ = surface_index;
						triangles[surface_index_index * NUMBER_OF_VERTICES_PER_TRIANGLE + 0] =
							surface->vertex_indices[0];
						triangles[surface_index_index * NUMBER_OF_VERTICES_PER_TRIANGLE + 1] =
							surface->vertex_indices[1];
						triangles[surface_index_index * NUMBER_OF_VERTICES_PER_TRIANGLE + 2] =
							surface->vertex_indices[2];
						surface_index_index++;
					}
				}
			}
			else
			{
				surface_index += LONG_BITS;
			}

			surface_flags++;
		}
		while (surface_index < structure_bsp->surfaces.count);
	}

	return;
}

#ifdef HALO_LINUX
/* (a list of 64 and more is sorted by its digits, 11 bits at a time, as
many passes as its largest index needs: the lights' lists run to the
thousands of surfaces; an ascending list is left as it is) */
static void structure_render_radix_sort_surface_indices(
	long *elements,
	long count,
	unsigned long largest)
{
	static long scratch[MAXIMUM_LOCALLY_RENDERED_SURFACES];
	long *from = elements, *to = scratch;
	unsigned long shift;

	for (shift = 0; shift < 32 && (largest >> shift); shift += 11)
	{
		unsigned long counts[2048];
		unsigned long total = 0, digit;
		long index, *swap;

		memset(counts, 0, sizeof(counts));
		for (index = 0; index < count; index++)
			counts[((unsigned long)from[index] >> shift) & 2047]++;
		for (digit = 0; digit < 2048; digit++)
		{
			unsigned long here = counts[digit];

			counts[digit] = total;
			total += here;
		}
		for (index = 0; index < count; index++)
			to[counts[((unsigned long)from[index] >> shift) & 2047]++] = from[index];
		swap = from;
		from = to;
		to = swap;
	}
	if (from != elements)
		memcpy(elements, from, count * sizeof(elements[0]));
}

static void structure_render_sort_surface_indices(
	long *elements,
	long count)
{
	long *lo_stack[64], *hi_stack[64];
	long depth = 0;
	long *lo = elements, *hi = elements + count - 1;

	if (count < 2)
		return;
	if (count >= 64 && count <= MAXIMUM_LOCALLY_RENDERED_SURFACES)
	{
		unsigned long largest = 0;
		long index;
		int ascending = 1, negative = 0;

		for (index = 0; index < count; index++)
		{
			if (elements[index] < 0)
				negative = 1;
			if ((unsigned long)elements[index] > largest)
				largest = (unsigned long)elements[index];
			if (index && elements[index] < elements[index - 1])
				ascending = 0;
		}
		if (ascending)
			return;
		if (!negative)
		{
			structure_render_radix_sort_surface_indices(elements, count, largest);
			return;
		}
	}
	for (;;)
	{
		if (hi - lo < 16)
		{
			long *scan;

			for (scan = lo + 1; scan <= hi; scan++)
			{
				long value = *scan;
				long *place = scan;

				while (place > lo && place[-1] > value)
				{
					*place = place[-1];
					place--;
				}
				*place = value;
			}
		}
		else
		{
			long *middle = lo + ((hi - lo) >> 1);
			long pivot, temporary;
			long *i = lo, *j = hi;

			/* (the median of three for the pivot) */
			if (*middle < *lo) { temporary = *middle; *middle = *lo; *lo = temporary; }
			if (*hi < *lo) { temporary = *hi; *hi = *lo; *lo = temporary; }
			if (*hi < *middle) { temporary = *hi; *hi = *middle; *middle = temporary; }
			pivot = *middle;
			while (i <= j)
			{
				while (*i < pivot)
					i++;
				while (*j > pivot)
					j--;
				if (i <= j)
				{
					temporary = *i;
					*i = *j;
					*j = temporary;
					i++;
					j--;
				}
			}
			/* (the larger part waits on the stack, the smaller goes on) */
			if (j - lo > hi - i)
			{
				if (lo < j)
				{
					lo_stack[depth] = lo;
					hi_stack[depth++] = j;
				}
				lo = i;
			}
			else
			{
				if (i < hi)
				{
					lo_stack[depth] = i;
					hi_stack[depth++] = hi;
				}
				hi = j;
			}
			if (lo < hi)
				continue;
		}
		if (--depth < 0)
			break;
		lo = lo_stack[depth];
		hi = hi_stack[depth];
	}
}
#endif

static void structure_render_dynamic_triangles_from_indices(
	render_surface_count surface_count,
	long *surface_indices,
	short *triangles)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	render_surface_count surface_index_index;

#ifdef HALO_LINUX
	/* (port) the surface indices into ascending order - one order whatever
	sorts them - without a call through a pointer per comparison (the
	shadows' and lights' surface lists: up to hundreds of surfaces each,
	tens of lists a frame) */
	structure_render_sort_surface_indices(surface_indices, surface_count);
#else
	qsort_4byte(surface_indices, surface_count, compare_surface_indices);
#endif

	for (surface_index_index = 0;
		surface_index_index < surface_count;
		surface_index_index++)
	{
		struct structure_surface *surface = TAG_BLOCK_GET_ELEMENT(
			&structure_bsp->surfaces,
			*surface_indices,
			struct structure_surface);

		triangles[0] = surface->vertex_indices[0];
		triangles[1] = surface->vertex_indices[1];
		triangles[2] = surface->vertex_indices[2];

		surface_indices++;
		triangles += NUMBER_OF_VERTICES_PER_TRIANGLE;
	}

	return;
}

static long structure_render_build_dynamic_triangles(
	long *surface_indices,
	render_surface_count surface_count,
	unsigned long *surface_flags)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	long dynamic_triangles_index = NONE;

	if (surface_count > 0)
	{
		dynamic_triangles_index = rasterizer_dynamic_triangles_new(surface_count);

		if (dynamic_triangles_index != NONE)
		{
			short *triangles = rasterizer_dynamic_triangles_lock(dynamic_triangles_index);

			match_assert(
				"c:\\halo\\SOURCE\\structures\\structure_render.c",
				486,
				triangles);

			if (surface_flags)
			{
				structure_render_dynamic_triangles_from_bitvector(
					surface_count,
					surface_indices,
					surface_flags,
					triangles);
			}
			else
			{
				structure_render_dynamic_triangles_from_indices(
					surface_count,
					surface_indices,
					triangles);
			}

			rasterizer_dynamic_triangles_unlock(dynamic_triangles_index);
		}
		else if (report_dynamic_structure_triangle_failure)
		{
			error(_error_silent, "unable to allocate dynamic structure triangles.");
			report_dynamic_structure_triangle_failure = FALSE;
		}
	}

	return dynamic_triangles_index;
}

#ifdef HALO_LINUX
/* (port, perf/vita-fable) The frame's structure passes - lightmaps, the
diffuse textures, specular lightmaps, reflection masks and mirrors,
reflections, transparent geometry, fog, the fog screen's two - each walked
the whole visible surface list (thousands of longs a frame, in order,
grouped into runs by material) to find the same material runs again. The
first pass of a scene over the preprocess's list records its runs here -
which lightmaps it begins, each material's run of triangles - and the
passes after replay them: the same begin/draw/end calls in the same order
with the same arguments (what a run draws - the breakable surface's state,
the shader's type - is decided at the pass as before). A pass over another
list (the dynamic lights' and shadows' own) walks as before. The preprocess
empties the cache; a BSP with more lightmaps or materials than the arrays
hold is walked as before. HALO_STRUCTURE_PASS_CACHE=0 turns it off (A/B). */
#include <stdlib.h>
struct structure_pass_run
{
	short lightmap_index;
	short material_index;
	long first_triangle_index;
	short chunk_count;
	short pad;
	struct shader *shader;
};
struct structure_pass_lightmap
{
	short lightmap_index;
	short first_run;
	short run_count;
	short pad;
	struct bitmap_data *bitmap;
};
static struct
{
	int enabled;
	long *surface_indices;
	render_surface_count surface_count;
	long dynamic_triangles_index;
	struct structure_bsp *structure_bsp;
	boolean valid;
	short lightmap_count, lightmap_capacity;
	long run_count, run_capacity;
	struct structure_pass_lightmap *lightmaps;
	struct structure_pass_run *runs;
} structure_pass_cache = { -1 };

static boolean structure_pass_cache_enabled(void)
{
	if (structure_pass_cache.enabled < 0)
	{
		const char *setting = getenv("HALO_STRUCTURE_PASS_CACHE");

		structure_pass_cache.enabled = !setting || atoi(setting) != 0;
	}
	return structure_pass_cache.enabled > 0;
}

/* (the preprocess: this scene's list, the runs to be recorded by its first
pass) */
static void structure_pass_cache_reset(
	long *surface_indices,
	render_surface_count surface_count,
	long dynamic_triangles_index)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();

	structure_pass_cache.valid = FALSE;
	structure_pass_cache.surface_indices = surface_indices;
	structure_pass_cache.surface_count = surface_count;
	structure_pass_cache.dynamic_triangles_index = dynamic_triangles_index;
	structure_pass_cache.structure_bsp = structure_bsp;
	structure_pass_cache.lightmap_count = 0;
	structure_pass_cache.run_count = 0;
	if (structure_bsp && structure_pass_cache_enabled())
	{
		long material_total = 0;
		short lightmap_index;

		for (lightmap_index = 0; lightmap_index < structure_bsp->lightmaps.count; lightmap_index++)
			material_total += TAG_BLOCK_GET_ELEMENT(&structure_bsp->lightmaps, lightmap_index, struct structure_lightmap)->materials.count;
		if (structure_bsp->lightmaps.count > structure_pass_cache.lightmap_capacity)
		{
			if (structure_pass_cache.lightmaps)
				free(structure_pass_cache.lightmaps);
			structure_pass_cache.lightmap_capacity = structure_bsp->lightmaps.count;
			structure_pass_cache.lightmaps = malloc(sizeof(*structure_pass_cache.lightmaps) * (size_t)structure_pass_cache.lightmap_capacity);
			if (!structure_pass_cache.lightmaps)
				structure_pass_cache.lightmap_capacity = 0;
		}
		if (material_total > structure_pass_cache.run_capacity)
		{
			if (structure_pass_cache.runs)
				free(structure_pass_cache.runs);
			structure_pass_cache.run_capacity = material_total;
			structure_pass_cache.runs = malloc(sizeof(*structure_pass_cache.runs) * (size_t)structure_pass_cache.run_capacity);
			if (!structure_pass_cache.runs)
				structure_pass_cache.run_capacity = 0;
		}
	}
}

/* this pass is over the preprocess's list, and the cache can hold the BSP */
static boolean structure_pass_cache_applies(
	long *surface_indices,
	render_surface_count surface_count,
	long dynamic_triangles_index)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();

	return structure_pass_cache_enabled() && structure_bsp && structure_bsp == structure_pass_cache.structure_bsp &&
		surface_indices == structure_pass_cache.surface_indices && surface_count == structure_pass_cache.surface_count &&
		dynamic_triangles_index == structure_pass_cache.dynamic_triangles_index &&
		structure_pass_cache.lightmaps && structure_pass_cache.runs &&
		structure_bsp->lightmaps.count <= structure_pass_cache.lightmap_capacity;
}

/* the recorded runs played back: the calls of the walk below, in its order */
static void structure_render_pass_replay(
	long dynamic_triangles_index,
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags))
{
	struct structure_bsp *structure_bsp = structure_pass_cache.structure_bsp;
	short k;

	for (k = 0; k < structure_pass_cache.lightmap_count; k++)
	{
		struct structure_pass_lightmap *entry = &structure_pass_cache.lightmaps[k];
		struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(&structure_bsp->lightmaps, entry->lightmap_index,
			struct structure_lightmap);
		long run_index;

		if (begin_lightmap)
			begin_lightmap(entry->bitmap);
		for (run_index = entry->first_run; run_index < entry->first_run + entry->run_count; run_index++)
		{
			struct structure_pass_run *run = &structure_pass_cache.runs[run_index];
			struct structure_material *material = TAG_BLOCK_GET_ELEMENT(&lightmap->materials, run->material_index,
				struct structure_material);
			struct shader *shader = run->shader;

			if (breakable_surface_extant(material->breakable_surface_index))
			{
				if (!shader_type_is_transparent(shader->base.type))
				{
					if (draw_triangles)
					{
						draw_triangles(
							shader,
							material->permutation_index,
							dynamic_triangles_index,
							run->first_triangle_index,
							run->chunk_count,
							&material->vertices);
					}
				}
				else if (draw_transparent_triangles)
				{
					draw_transparent_triangles(
						shader,
						material->permutation_index,
						entry->bitmap,
						dynamic_triangles_index,
						run->first_triangle_index,
						run->chunk_count,
						&material->vertices,
						&material->centroid,
						TEST_FLAG(material->flags, _structure_material_coplanar_bit)
							? &material->plane
							: NULL,
						TEST_FLAG(material->flags, _structure_material_fog_plane_bit)
							? &structure_render_globals.fog_offset_vector
							: global_zero_vector3d,
						&material->lighting,
						0);
				}
			}
		}
		if (end_lightmap)
			end_lightmap();
	}
}
#endif

#ifdef HALO_LINUX
#include "h2_world.h"
boolean rasterizer_vertex_buffer_new(struct vertex_buffer *vertex_buffer, long vertex_type, long count, void const *vertices,
	long buffer_size);
long rasterizer_dynamic_triangles_static(void *d3d_index_buffer, long triangle_count);

short render_frustum_sphere_visible(struct render_frustum const *frustum, real_point3d const *point, real radius);

/* (a light's or a shadow's pass) only the ranges its sphere reaches */
static struct
{
	boolean on;
	real_point3d center;
	real radius;
} structure_render_world_filter;

static void structure_render_world_filter_set(real_point3d const *center, real radius)
{
	structure_render_world_filter.on = center != NULL;
	if (center)
	{
		structure_render_world_filter.center = *center;
		structure_render_world_filter.radius = radius;
	}
}

/* a range of a run's triangles in the view: its cluster visible (a run's
instances, of no cluster, always) and its bounding sphere in the frustum */
static boolean structure_render_world_range_visible(struct h2_world_range const *range, boolean all_clusters)
{
	real_point3d center;

	if (!all_clusters && range->cluster >= 0 && range->cluster < MAXIMUM_CLUSTERS_PER_STRUCTURE &&
		!BIT_VECTOR_TEST_FLAG(render.visible_cluster_flags, range->cluster))
	{
		return FALSE;
	}
	center.x = range->center[0];
	center.y = range->center[1];
	center.z = range->center[2];
	if (structure_render_world_filter.on)
	{
		real dx = center.x - structure_render_world_filter.center.x;
		real dy = center.y - structure_render_world_filter.center.y;
		real dz = center.z - structure_render_world_filter.center.z;
		real reach = range->radius + structure_render_world_filter.radius;

		if (dx * dx + dy * dy + dz * dz > reach * reach)
			return FALSE;
	}
	return render_frustum_sphere_visible(&render.frustum, &center, range->radius) != 0;
}

/* (perf/cairo-30fps) what every pass of a frame's window walked again:
1. the runs in the passes' order - atlas by atlas (-1 first), each atlas's
   runs in index order - kept as one list (the walk scanned every run for
   every atlas), made again when the world changes (its run count, atlas
   count, first run or the bsp generation);
2. each range's visibility without a light's filter (its cluster's flag and
   its sphere in the frustum), kept while the scene, the frustum, the
   visible clusters and the all-clusters switch are the ones it was found
   with: a pass of the same window reads it, a light's pass adds its own
   reach test to it (the same three tests, the same answers, in another
   order - they have no effects). HALO_H2_WORLD_PASS_CACHE=0: as before. */
static struct
{
	long *order;
	long order_count, order_allocated;
	long group_count;
	short atlas_count;
	unsigned long bsp_generation;
	struct h2_world_group *first_group;
	/* each run's first slot in visible[], by run index */
	long *range_offset;
	long range_offset_allocated;
	unsigned char *visible;
	long visible_allocated;
	boolean visible_valid;
	long scene_index;
	boolean all_clusters;
	struct render_frustum frustum;
	unsigned long visible_cluster_flags[MAXIMUM_CLUSTERS_PER_STRUCTURE / LONG_BITS];
	/* (perf/vita-draw-cost-2: world_pass_live_build, made with the kept
	visibility) the runs in the passes' order with a shader that the kept
	visibility leaves anything of - a range in view, or no ranges - with
	their draws' runs of ranges and their ranges in view; and every run with
	a shader, in the same order, for an atlas's begin */
	struct world_live_group
	{
		struct h2_world_group *group;
		struct shader *shader;
		long index;
		long runs_first, runs_count;
		long ranges_first, ranges_count;
		long triangles;
		short atlas, breakable_surface_index;
		boolean transparent;
	} *live;
	struct world_live_candidate
	{
		short atlas, breakable_surface_index;
		boolean transparent;
	} *candidates;
	struct world_live_run
	{
		long first, count;
	} *runs;
	long *ranges_in_view;
	long live_count, candidate_count, run_count, range_count;
	long live_allocated, range_allocated;
	boolean live_valid;
} world_pass_cache;

/* (perf/vita-draw-cost-2) HALO_H2_WORLD_LIVE: a pass walks only the runs
the kept visibility leaves anything of (~14 passes a frame walked all of
Cairo's 142 runs and 996 ranges; the view sees a few dozen): the others had
no range in view, drew nothing and changed nothing that a pass reads - the
same draws in the same order. An atlas none of whose kept runs begins it
is walked whole, as before, for its begin and end (a pass that begins an
atlas and draws nothing in it). 0: every run walked, as before (re-read at
@set); 2 (check): every run walked, and each run that draws counted against
the kept list (h2 world live check lines). */
static int world_pass_live_force = -1;

static int world_pass_live_mode(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int mode = 1;

	if (world_pass_live_force >= 0)
		return world_pass_live_force;

	if (seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_H2_WORLD_LIVE");

		seen = halo_settings_generation;
		mode = setting ? atoi(setting) : 1;
	}
	return mode;
}

/* (check mode) a pass's calls - begins, draws with all their arguments,
ends - folded into a hash and counted, by world_pass_record_* standing for
the pass's own functions */
static struct
{
	unsigned long long hash;
	unsigned long calls;
} world_pass_record;

static void world_pass_record_words(unsigned long tag, void const *words, unsigned long size)
{
	unsigned char const *bytes = (unsigned char const *)words;
	unsigned long n;

	world_pass_record.hash = (world_pass_record.hash ^ tag) * 1099511628211ULL;
	for (n = 0; n < size; n++)
		world_pass_record.hash = (world_pass_record.hash ^ bytes[n]) * 1099511628211ULL;
	world_pass_record.calls++;
}

static void world_pass_record_begin(struct bitmap_data const *lightmap_bitmap)
{
	world_pass_record_words(1, &lightmap_bitmap, sizeof(lightmap_bitmap));
}

static void world_pass_record_draw(struct shader const *shader, short shader_permutation_index, long dynamic_triangle_buffer_index,
	long first_triangle_index, long triangle_count, struct vertex_buffer const *vertex_buffer)
{
	void const *words[6];

	words[0] = shader;
	words[1] = (void const *)(long)shader_permutation_index;
	words[2] = (void const *)dynamic_triangle_buffer_index;
	words[3] = (void const *)first_triangle_index;
	words[4] = (void const *)triangle_count;
	words[5] = vertex_buffer;
	world_pass_record_words(2, words, sizeof(words));
}

static void world_pass_record_end(void)
{
	world_pass_record_words(3, NULL, 0);
}

static void world_pass_record_transparent(struct shader const *shader, short shader_permutation_index,
	struct bitmap_data const *lightmap, long dynamic_triangle_buffer_index, long first_triangle_index, long triangle_count,
	struct vertex_buffer const *vertex_buffers, real_point3d const *centroid, real_plane3d const *plane,
	real_vector3d const *offset, void const *lighting, unsigned long geometry_flags)
{
	void const *words[10];

	words[0] = shader;
	words[1] = (void const *)(long)shader_permutation_index;
	words[2] = lightmap;
	words[3] = (void const *)dynamic_triangle_buffer_index;
	words[4] = (void const *)first_triangle_index;
	words[5] = (void const *)triangle_count;
	words[6] = vertex_buffers;
	words[7] = offset;
	words[8] = lighting;
	words[9] = (void const *)geometry_flags;
	world_pass_record_words(4, words, sizeof(words));
	world_pass_record_words(5, centroid, sizeof(*centroid));
	if (plane)
		world_pass_record_words(6, plane, sizeof(*plane));
}

static boolean world_pass_cache_on(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int on = -1;

	if (on < 0 || seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_H2_WORLD_PASS_CACHE");

		seen = halo_settings_generation;
		on = !setting || atoi(setting) != 0;
	}
	return on > 0;
}

/* HALO_H2_WORLD_PASS_CACHE_CHECK=1: each range's kept answer against the
walk's own test, counted (logged every 1M and at the first difference) */
static boolean world_pass_cache_check(void)
{
	static int on = -1;

	if (on < 0)
		on = getenv("HALO_H2_WORLD_PASS_CACHE_CHECK") && atoi(getenv("HALO_H2_WORLD_PASS_CACHE_CHECK"));
	return on > 0;
}

static void world_pass_cache_check_note(boolean same)
{
	static unsigned long checks, differ;

	checks++;
	if (!same && differ++ < 8)
		platform_log("h2 world pass cache: a range's visibility differs (%lu of %lu)", differ, checks);
	if (checks % 1000000 == 0)
		platform_log("h2 world pass cache check: %lu ranges, %lu differ", checks, differ);
}

/* the runs in the passes' order (FALSE: no memory - the walk as before) */
static boolean world_pass_cache_order(long count, short atlases)
{
	extern unsigned long halo_structure_bsp_generation;
	struct h2_world_group *first = count > 0 ? h2_world_group_get(0) : NULL;
	long i, ranges = 0, n = 0;
	short atlas;

	if (world_pass_cache.order && world_pass_cache.group_count == count && world_pass_cache.atlas_count == atlases &&
		world_pass_cache.first_group == first && world_pass_cache.bsp_generation == halo_structure_bsp_generation)
	{
		return TRUE;
	}
	world_pass_cache.order_count = 0;
	world_pass_cache.visible_valid = FALSE;
	world_pass_cache.live_valid = FALSE;
	if (count > world_pass_cache.order_allocated)
	{
		long *order = (long *)realloc(world_pass_cache.order, (size_t)count * sizeof(long));
		long *offsets = (long *)realloc(world_pass_cache.range_offset, (size_t)count * sizeof(long));

		if (order)
			world_pass_cache.order = order;
		if (offsets)
			world_pass_cache.range_offset = offsets;
		if (!order || !offsets)
		{
			world_pass_cache.group_count = -1;
			return FALSE;
		}
		world_pass_cache.order_allocated = count;
	}
	for (atlas = -1; atlas < atlases; atlas++)
	{
		for (i = 0; i < count; i++)
		{
			if (h2_world_group_get(i)->atlas == atlas)
				world_pass_cache.order[n++] = i;
		}
	}
	for (i = 0; i < count; i++)
	{
		world_pass_cache.range_offset[i] = ranges;
		ranges += h2_world_group_get(i)->range_count;
	}
	if (ranges > world_pass_cache.visible_allocated)
	{
		unsigned char *visible = (unsigned char *)realloc(world_pass_cache.visible, (size_t)ranges);

		if (!visible)
		{
			world_pass_cache.group_count = -1;
			return FALSE;
		}
		world_pass_cache.visible = visible;
		world_pass_cache.visible_allocated = ranges;
	}
	world_pass_cache.order_count = n;
	world_pass_cache.group_count = count;
	world_pass_cache.atlas_count = atlases;
	world_pass_cache.first_group = first;
	world_pass_cache.bsp_generation = halo_structure_bsp_generation;
	return TRUE;
}

/* whether the kept unfiltered visibility holds for this pass; if not, it is
to be found again (the caller fills it) */
static boolean world_pass_cache_visible_holds(boolean all_clusters)
{
	if (world_pass_cache.visible_valid && world_pass_cache.scene_index == render.scene_index &&
		world_pass_cache.all_clusters == all_clusters &&
		!memcmp(&world_pass_cache.frustum, &render.frustum, sizeof(render.frustum)) &&
		!memcmp(world_pass_cache.visible_cluster_flags, render.visible_cluster_flags, sizeof(render.visible_cluster_flags)))
	{
		return TRUE;
	}
	world_pass_cache.visible_valid = FALSE;
	world_pass_cache.live_valid = FALSE;
	world_pass_cache.scene_index = render.scene_index;
	world_pass_cache.all_clusters = all_clusters;
	memcpy(&world_pass_cache.frustum, &render.frustum, sizeof(render.frustum));
	memcpy(world_pass_cache.visible_cluster_flags, render.visible_cluster_flags, sizeof(render.visible_cluster_flags));
	return FALSE;
}

/* (perf/zan-render) HALO_H2_RANGE_BOX=1 (the default): a range whose sphere
the frustum's sides cut is also tried by its box - wholly beyond one side,
every vertex of it is, so its triangles draw nothing (the sphere, around the
box's corners, is up to 1.7 times its half size: Zanzibar's gate view drew 8
of its 56 lightmap draws, and the diffuse and fog passes' same, with no
triangle in view). A hundredth of a unit kept (the box's float rounding). 0:
the sphere alone, as before (re-read at @set).
(fix/zan-render-exact) The box leaves out ranges, never a whole run: a run
the spheres draw from is drawn, so its shader's maps are asked of the
texture cache in the same order every frame as by the spheres. The texture
cache is the game's too - a decal is made only on a bitmap the cache holds
(decals.c, decal_new_from_collision), and what the cache holds follows what
was asked of it - so a run left out by the box alone changed the game: a
Zanzibar tick hash's decals and particles parted at tick 1697. A run whose
every range the spheres draw from the box puts out of view draws its first
such range (wholly outside the frustum: no pixel of it drawn) - in every
pass but the fog's, whose draws ask the cache for nothing of the run's own
(its maps are the fog's, set as the pass begins: world_pass_whole_runs) */
enum
{
	/* (world_pass_cache.visible) a range not in view; in view; in view by
	its sphere, its box wholly outside (drawn only for its run - above) */
	_world_range_out = 0,
	_world_range_in,
	_world_range_box_out
};

static boolean structure_render_world_range_box_on(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static boolean on = TRUE;

	if (seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_H2_RANGE_BOX");

		seen = halo_settings_generation;
		on = !setting || !*setting || atoi(setting) != 0;
	}
	return on;
}

static boolean structure_render_world_range_box_outside(struct h2_world_range const *range)
{
	short plane_index;

	for (plane_index = 0; plane_index < 6; plane_index++)
	{
		real_plane3d const *plane = &render.frustum.world_planes[plane_index];
		real distance = plane->n.i * range->center[0] + plane->n.j * range->center[1] + plane->n.k * range->center[2] - plane->d;
		real extent = (plane->n.i < 0.0f ? -plane->n.i : plane->n.i) * range->half[0] +
			(plane->n.j < 0.0f ? -plane->n.j : plane->n.j) * range->half[1] +
			(plane->n.k < 0.0f ? -plane->n.k : plane->n.k) * range->half[2];

		if (distance - extent > 0.01f)
			return TRUE;
	}
	return FALSE;
}

/* a range's visibility without the filter (the cluster flag and the
frustum): _world_range_out, _in or _box_out */
static unsigned char structure_render_world_range_visible_unfiltered(struct h2_world_range const *range, boolean all_clusters)
{
	real_point3d center;
	short sphere;

	if (!all_clusters && range->cluster >= 0 && range->cluster < MAXIMUM_CLUSTERS_PER_STRUCTURE &&
		!BIT_VECTOR_TEST_FLAG(render.visible_cluster_flags, range->cluster))
	{
		return _world_range_out;
	}
	center.x = range->center[0];
	center.y = range->center[1];
	center.z = range->center[2];
	sphere = render_frustum_sphere_visible(&render.frustum, &center, range->radius);
	if (!sphere)
		return _world_range_out;
	if (sphere == 1 && structure_render_world_range_box_on() && structure_render_world_range_box_outside(range))
		return _world_range_box_out;
	return _world_range_in;
}

/* the filter's own test (structure_render_world_range_visible's) */
static boolean structure_render_world_range_in_filter(struct h2_world_range const *range)
{
	real dx, dy, dz, reach;

	if (!structure_render_world_filter.on)
		return TRUE;
	dx = range->center[0] - structure_render_world_filter.center.x;
	dy = range->center[1] - structure_render_world_filter.center.y;
	dz = range->center[2] - structure_render_world_filter.center.z;
	reach = range->radius + structure_render_world_filter.radius;
	return !(dx * dx + dy * dy + dz * dz > reach * reach);
}

static real structure_render_far_specular(void);

/* (structure_render_world_pass) the pass is the specular lightmap pass:
set from its own draw function, so the check's recorders walk it as it */
static boolean world_pass_specular;

/* (structure_render_world_pass) the pass is the fog pass */
static boolean world_pass_fog;

/* (structure_render_world_range_box_on's note) the pass draws every run the
spheres keep a range of: its draws ask the texture cache for the run's own
maps - every pass but the fog's */
static boolean world_pass_whole_runs(void)
{
	return !world_pass_fog;
}

/* (perf/zanzibar-performance-30) the fog pass leaves out the world's ranges
it would draw nothing over: wholly nearer along the view than the
atmospheric fog's start, and wholly above the fog plane with the camera
above it too (or no planar fog). There the pass's vertex program puts its
atmospheric coordinate at or below 0 and its planar depth coordinate at or
below 0 (fog_constants, rasterizer_xbox.c: (depth - start) / range, the
depth under the plane / the plane's depth), both density textures read at
their clamped first texel - no fog: alpha 0, failing the alpha test
(GREATER 0), the framebuffer left as it was. On the far side of a quarter
unit from either edge. Zanzibar's gate view: its fog pass covers as much
of the screen as the lightmap pass, 16.8k triangles. HALO_H2_FOG_NEAR=0:
every range in view drawn, as before (re-read at @set) */
extern struct rasterizer_window_begin_parameters global_window_parameters;
static struct
{
	boolean on;
	real_vector3d forward;
	real depth_limit;
	boolean planar;
	real_plane3d plane;
	unsigned long ranges, left_out, frames;
} world_fog_near;

static void world_fog_near_set(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static int mode = 1;
	struct render_fog const *fog = &global_window_parameters.fog;
	real camera_side;

	if (seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_H2_FOG_NEAR");

		seen = halo_settings_generation;
		mode = setting && *setting ? atoi(setting) : 1;
	}
	world_fog_near.on = FALSE;
	if (!mode || !world_pass_fog || render.camera.mirrored)
		return;
	world_fog_near.forward = global_window_parameters.camera.forward;
	world_fog_near.depth_limit = fog->atmospheric_minimum_distance - 0.25f +
		(global_window_parameters.camera.position.x * world_fog_near.forward.i +
		global_window_parameters.camera.position.y * world_fog_near.forward.j +
		global_window_parameters.camera.position.z * world_fog_near.forward.k);
	world_fog_near.planar = fog->planar_maximum_density > 0.0f;
	world_fog_near.plane = fog->plane;
	if (world_fog_near.planar)
	{
		camera_side = fog->plane.n.i * global_window_parameters.camera.position.x +
			fog->plane.n.j * global_window_parameters.camera.position.y +
			fog->plane.n.k * global_window_parameters.camera.position.z - fog->plane.d;
		/* (the camera under the plane: the planar fog drawn everywhere) */
		if (!(camera_side > 0.25f))
			return;
	}
	world_fog_near.on = TRUE;
}

/* a range the fog pass draws nothing over (world_fog_near_set); box: its
box's reach may be taken (FALSE: the sphere's alone, the run's test -
structure_render_world_range_box_on's note) */
static boolean world_fog_near_range(struct h2_world_range const *range, boolean box_allowed)
{
	/* (perf/zan-render: the range's box's reach along the view and from the
	plane, when it is less than the sphere's - HALO_H2_RANGE_BOX) */
	boolean box = box_allowed && structure_render_world_range_box_on();
	real reach = range->radius, plane_reach = range->radius;
	real depth;

	if (box)
	{
		real_vector3d const *f = &world_fog_near.forward;
		real_vector3d const *n = &world_fog_near.plane.n;
		real along = (f->i < 0.0f ? -f->i : f->i) * range->half[0] + (f->j < 0.0f ? -f->j : f->j) * range->half[1] +
			(f->k < 0.0f ? -f->k : f->k) * range->half[2] + 0.01f;
		real across = (n->i < 0.0f ? -n->i : n->i) * range->half[0] + (n->j < 0.0f ? -n->j : n->j) * range->half[1] +
			(n->k < 0.0f ? -n->k : n->k) * range->half[2] + 0.01f;

		if (along < reach)
			reach = along;
		if (across < plane_reach)
			plane_reach = across;
	}
	depth = range->center[0] * world_fog_near.forward.i + range->center[1] * world_fog_near.forward.j +
		range->center[2] * world_fog_near.forward.k + reach;
	if (!(depth <= world_fog_near.depth_limit))
		return FALSE;
	if (world_fog_near.planar &&
		!(range->center[0] * world_fog_near.plane.n.i + range->center[1] * world_fog_near.plane.n.j +
			range->center[2] * world_fog_near.plane.n.k - world_fog_near.plane.d - plane_reach > 0.25f))
	{
		return FALSE;
	}
	return TRUE;
}

/* (perf/vita-draw-cost-2) a range in view the pass draws from: the walk's
per-pass tests - a light's reach (the filter) and the far specular trim
(structure_render_far_specular, the specular lightmap pass only); box: the
fog test may take the range's box (FALSE: its sphere alone, a run's test) */
static boolean world_pass_live_range_kept(struct h2_world_range const *range, real far_specular, boolean box)
{
	if (!structure_render_world_range_in_filter(range))
		return FALSE;
	if (world_fog_near.on)
	{
		if (box)
			world_fog_near.ranges++;
		if (world_fog_near_range(range, box))
		{
			if (box)
				world_fog_near.left_out++;
			return FALSE;
		}
	}
	if (far_specular > 0.0f)
	{
		real dx = range->center[0] - render.camera.position.x;
		real dy = range->center[1] - render.camera.position.y;
		real dz = range->center[2] - render.camera.position.z;
		real reach = far_specular + range->radius;

		if (dx * dx + dy * dy + dz * dz > reach * reach)
			return FALSE;
	}
	return TRUE;
}

/* (perf/vita-draw-cost-2) the kept runs (world_pass_cache.live) made from
the kept order and visibility: FALSE when there is no memory for them (the
whole walk then) */
static boolean world_pass_live_build(void)
{
	long k, groups = world_pass_cache.order_count, ranges = 0;

	for (k = 0; k < groups; k++)
		ranges += h2_world_group_get(world_pass_cache.order[k])->range_count;
	if (groups > world_pass_cache.live_allocated)
	{
		struct world_live_group *live = (struct world_live_group *)realloc(world_pass_cache.live, (size_t)groups * sizeof(*live));
		struct world_live_candidate *candidates = (struct world_live_candidate *)realloc(world_pass_cache.candidates,
			(size_t)groups * sizeof(*candidates));

		if (live)
			world_pass_cache.live = live;
		if (candidates)
			world_pass_cache.candidates = candidates;
		if (!live || !candidates)
			return FALSE;
		world_pass_cache.live_allocated = groups;
	}
	if (ranges > world_pass_cache.range_allocated)
	{
		struct world_live_run *runs = (struct world_live_run *)realloc(world_pass_cache.runs, (size_t)ranges * sizeof(*runs));
		long *in_view = (long *)realloc(world_pass_cache.ranges_in_view, (size_t)ranges * sizeof(*in_view));

		if (runs)
			world_pass_cache.runs = runs;
		if (in_view)
			world_pass_cache.ranges_in_view = in_view;
		if (!runs || !in_view)
			return FALSE;
		world_pass_cache.range_allocated = ranges;
	}
	world_pass_cache.live_count = world_pass_cache.candidate_count = 0;
	world_pass_cache.run_count = world_pass_cache.range_count = 0;
	for (k = 0; k < groups; k++)
	{
		long index = world_pass_cache.order[k], offset = world_pass_cache.range_offset[index], r;
		struct h2_world_group *group = h2_world_group_get(index);
		struct world_live_candidate *candidate;
		struct world_live_group *live;
		struct shader *shader;

		if (group->shader_tag == NONE || group->shader_tag == -2)
			continue;
		shader = shader_definition_get(group->shader_tag);
		candidate = &world_pass_cache.candidates[world_pass_cache.candidate_count++];
		candidate->atlas = group->atlas;
		candidate->breakable_surface_index = group->breakable_surface_index;
		candidate->transparent = shader_type_is_transparent(shader->base.type);
		for (r = 0; r < group->range_count && !world_pass_cache.visible[offset + r]; r++)
			;
		if (group->range_count && r == group->range_count)
			continue;
		live = &world_pass_cache.live[world_pass_cache.live_count++];
		live->group = group;
		live->shader = shader;
		live->index = index;
		live->atlas = group->atlas;
		live->breakable_surface_index = group->breakable_surface_index;
		live->transparent = candidate->transparent;
		live->triangles = 0;
		live->ranges_first = world_pass_cache.range_count;
		live->runs_first = world_pass_cache.run_count;
		/* (the ranges in view - by the box or by the sphere alone -, and
		the runs of the ones the box leaves in view as the walk draws them:
		a draw each run of them in a row; none, the pass draws the first
		range in view or nothing - structure_render_world_pass_live) */
		for (r = 0; r < group->range_count; r++)
		{
			if (world_pass_cache.visible[offset + r])
				world_pass_cache.ranges_in_view[world_pass_cache.range_count++] = r;
		}
		r = 0;
		while (r < group->range_count)
		{
			struct world_live_run *run;

			while (r < group->range_count && world_pass_cache.visible[offset + r] != _world_range_in)
				r++;
			if (r >= group->range_count)
				break;
			run = &world_pass_cache.runs[world_pass_cache.run_count++];
			run->first = group->ranges[r].first;
			run->count = 0;
			while (r < group->range_count && world_pass_cache.visible[offset + r] == _world_range_in)
			{
				live->triangles += group->ranges[r].count;
				run->count += group->ranges[r++].count;
			}
		}
		live->ranges_count = world_pass_cache.range_count - live->ranges_first;
		live->runs_count = world_pass_cache.run_count - live->runs_first;
	}
	world_pass_cache.live_valid = TRUE;
	return TRUE;
}

/* (perf/vita-draw-cost-2, HALO_H2_WORLD_LIVE) the pass by the kept runs: the
whole walk's calls - each atlas begun at its first run with a shader that
this pass draws from (in view or not; begin_lightmap only when that run is
not transparent) and ended, the kept runs' draws between, in the same
order, with the same arguments. A light's pass (the filter) tests its reach
on the ranges in view and draws the runs of those it reaches, as the walk */
static void structure_render_world_pass_live(
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags),
	struct render_lighting const *world_lighting)
{
	short atlas, atlases = world_pass_cache.atlas_count;
	long candidate = 0, walk = 0;
	/* (a range test of the pass's own: a light's reach, or the far
	specular trim) */
	real far_specular = world_pass_specular ? structure_render_far_specular() : 0.0f;
	boolean filter;

	world_fog_near_set();
	filter = structure_render_world_filter.on || far_specular > 0.0f || world_fog_near.on;
	if (world_pass_fog && ++world_fog_near.frames >= 300)
	{
		static int report = -1;

		if (report < 0)
			report = getenv("HALO_RENDER_PROFILE") && atoi(getenv("HALO_RENDER_PROFILE"));
		if (report)
			platform_log("h2 fog near: %.1f ranges a fog pass looked at, %.1f left out (nearer than the fog, above its plane)",
				world_fog_near.ranges / 300.0, world_fog_near.left_out / 300.0);
		world_fog_near.ranges = world_fog_near.left_out = world_fog_near.frames = 0;
	}

	for (atlas = -1; atlas < atlases; atlas++)
	{
		boolean begun = FALSE;

		while (candidate < world_pass_cache.candidate_count && world_pass_cache.candidates[candidate].atlas < atlas)
			candidate++;
		for (; candidate < world_pass_cache.candidate_count && world_pass_cache.candidates[candidate].atlas == atlas; candidate++)
		{
			struct world_live_candidate const *c = &world_pass_cache.candidates[candidate];

			if (c->breakable_surface_index != NONE && !breakable_surface_extant(c->breakable_surface_index))
				continue;
			if (c->transparent ? !draw_transparent_triangles : !draw_triangles)
				continue;
			if (begin_lightmap && !c->transparent)
				begin_lightmap(h2_world_atlas_bitmap(atlas));
			begun = TRUE;
			break;
		}
		while (walk < world_pass_cache.live_count && world_pass_cache.live[walk].atlas < atlas)
			walk++;
		for (; walk < world_pass_cache.live_count && world_pass_cache.live[walk].atlas == atlas; walk++)
		{
			struct world_live_group const *live = &world_pass_cache.live[walk];
			struct h2_world_group *group = live->group;
			long triangles_index, triangles = live->triangles;
			/* (a light's pass, the fog's or the far specular trim's: the
			range drawn alone when the box leaves none of the run's in view
			that the spheres keep - structure_render_world_range_box_on's
			note; NONE, the kept ones' runs) */
			long spare = NONE;
			unsigned char const *visible = world_pass_cache.visible + world_pass_cache.range_offset[live->index];

			if (live->breakable_surface_index != NONE && !breakable_surface_extant(live->breakable_surface_index))
				continue;
			if (live->transparent ? !draw_transparent_triangles : !draw_triangles)
				continue;
			if (group->triangles_frame != render.scene_index + 1)
			{
				group->triangles_frame = render.scene_index + 1;
				group->triangles_index = rasterizer_dynamic_triangles_static(group->index_buffer, group->triangle_count);
			}
			if (filter && group->range_count)
			{
				long k;

				triangles = 0;
				for (k = 0; k < live->ranges_count; k++)
				{
					long r = world_pass_cache.ranges_in_view[live->ranges_first + k];

					if (visible[r] == _world_range_in && world_pass_live_range_kept(&group->ranges[r], far_specular, TRUE))
						triangles += group->ranges[r].count;
				}
				for (k = 0; !triangles && world_pass_whole_runs() && k < live->ranges_count; k++)
				{
					long r = world_pass_cache.ranges_in_view[live->ranges_first + k];

					if (world_pass_live_range_kept(&group->ranges[r], far_specular, FALSE))
					{
						spare = r;
						triangles = group->ranges[r].count;
					}
				}
			}
			/* (no range the box leaves in view: the first in view) */
			if (!(filter && group->range_count) && group->range_count && !triangles && live->ranges_count &&
				world_pass_whole_runs())
			{
				spare = world_pass_cache.ranges_in_view[live->ranges_first];
				triangles = group->ranges[spare].count;
			}
			triangles_index = group->triangles_index;
			if (triangles_index == NONE || (group->range_count && !triangles))
				continue;
			if (live->transparent)
			{
				real_point3d centroid;
				real_plane3d plane;
				boolean water = live->shader->base.type == 7 /* _shader_type_transparent_water */;

				centroid.x = group->centroid[0];
				centroid.y = group->centroid[1];
				centroid.z = group->centroid[2];
				plane.n.i = 0.0f;
				plane.n.j = 0.0f;
				plane.n.k = 1.0f;
				plane.d = centroid.z;
				draw_transparent_triangles(live->shader, 0, h2_world_atlas_bitmap(atlas), triangles_index, 0, group->triangle_count,
					group->buffers, &centroid, water ? &plane : NULL, global_zero_vector3d, world_lighting, 0);
			}
			else if (!group->range_count)
				draw_triangles(live->shader, 0, triangles_index, 0, group->triangle_count, group->buffers);
			else if (!filter)
			{
				long k;

				if (spare != NONE)
					draw_triangles(live->shader, 0, triangles_index, group->ranges[spare].first, group->ranges[spare].count, group->buffers);
				for (k = 0; k < live->runs_count; k++)
				{
					struct world_live_run const *run = &world_pass_cache.runs[live->runs_first + k];

					draw_triangles(live->shader, 0, triangles_index, run->first, run->count, group->buffers);
				}
			}
			else
			{
				/* (the ranges in view the light reaches, a draw each run of
				them in a row - consecutive ranges) */
				long k = spare != NONE ? live->ranges_count : 0;

				if (spare != NONE)
					draw_triangles(live->shader, 0, triangles_index, group->ranges[spare].first, group->ranges[spare].count, group->buffers);
				while (k < live->ranges_count)
				{
					long r, first, count;

					for (; k < live->ranges_count; k++)
					{
						r = world_pass_cache.ranges_in_view[live->ranges_first + k];
						if (visible[r] == _world_range_in && world_pass_live_range_kept(&group->ranges[r], far_specular, TRUE))
							break;
					}
					if (k >= live->ranges_count)
						break;
					first = group->ranges[r].first;
					count = group->ranges[r].count;
					for (k++; k < live->ranges_count; k++)
					{
						long next = world_pass_cache.ranges_in_view[live->ranges_first + k];

						if (next != r + 1 || visible[next] != _world_range_in ||
							!world_pass_live_range_kept(&group->ranges[next], far_specular, TRUE))
							break;
						count += group->ranges[next].count;
						r = next;
					}
					draw_triangles(live->shader, 0, triangles_index, first, count, group->buffers);
				}
			}
		}
		if (begun && end_lightmap)
			end_lightmap();
	}
}

/* (port) h2_world.h: the world's runs drawn by the pass's own functions, a
lightmap atlas at a time, each run's triangles as the view's surfaces' are
(the dynamic triangles). Not yet: the clusters' visibility (every run), the
transparent shaders (glass, water), the dynamic lights' and shadows' passes
(their own surface lists) */
/* (perf/h2-render-cost, a preset's trim - not Halo 2's own:
HALO_H2_FAR_SPECULAR=<world units>, 0 or unset off) the world's ranges whose
sphere lies wholly past that distance from the camera are left out of the
specular lightmap pass: no highlight on the far structure */
static real structure_render_far_specular(void)
{
	extern volatile unsigned long halo_settings_generation;
	static unsigned long seen = ~0UL;
	static real distance = -1.0f;

	if (distance < 0.0f || seen != halo_settings_generation)
	{
		const char *setting = getenv("HALO_H2_FAR_SPECULAR");

		seen = halo_settings_generation;
		distance = setting && *setting ? (real)atof(setting) : 0.0f;
		if (distance < 0.0f)
			distance = 0.0f;
	}
	return distance;
}

static void structure_render_world_pass_walk(
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags));

/* (perf/vita-draw-cost-2) HALO_H2_WORLD_LIVE=2: the pass's calls made by the
whole walk and by the kept runs - to recorders, not drawn - compared; then
the pass as before (the whole walk) */
static void structure_render_world_pass(
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags))
{
	world_pass_specular = draw_triangles == rasterizer_environment_specular_lightmap_draw;
	world_pass_fog = draw_triangles == rasterizer_environment_fog_draw;
	if (world_pass_live_mode() == 2)
	{
		static unsigned long checks, differ, filtered;
		unsigned long long hash[2];
		unsigned long calls[2];
		int way;

		for (way = 0; way < 2; way++)
		{
			world_pass_record.hash = 14695981039346656037ULL;
			world_pass_record.calls = 0;
			world_pass_live_force = way;
			structure_render_world_pass_walk(begin_lightmap ? world_pass_record_begin : NULL,
				draw_triangles ? world_pass_record_draw : NULL, end_lightmap ? world_pass_record_end : NULL,
				draw_transparent_triangles ? world_pass_record_transparent : NULL);
			hash[way] = world_pass_record.hash;
			calls[way] = world_pass_record.calls;
		}
		world_pass_live_force = 0;
		checks++;
		filtered += structure_render_world_filter.on;
		if ((hash[0] != hash[1] || calls[0] != calls[1]) && differ++ < 8)
			platform_log("h2 world live check: a pass's calls differ (%lu and %lu calls; %lu of %lu)", calls[0], calls[1],
				differ, checks);
		if (checks % 10000 == 0)
			platform_log("h2 world live check: %lu passes compared (%lu a light's), %lu different", checks, filtered, differ);
		structure_render_world_pass_walk(begin_lightmap, draw_triangles, end_lightmap, draw_transparent_triangles);
		world_pass_live_force = -1;
		return;
	}
	structure_render_world_pass_walk(begin_lightmap, draw_triangles, end_lightmap, draw_transparent_triangles);
}

static void structure_render_world_pass_walk(
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags))
{
	/* (the transparent shaders' lighting: the level's materials all have
	the builder's one - bsp_write) */
	static struct render_lighting world_lighting;
	static boolean world_lighting_known;
	long count = h2_world_group_count(), i;
	short atlas, atlases = h2_world_atlas_count();
	/* (perf/vita-draw-cost-2) the runs' shaders all found (none NONE): kept
	while the world is the one they were found in - the walk below changes
	only NONE */
	static struct h2_world_group *resolved_first;
	static long resolved_count = -1;
	static unsigned long resolved_generation;
	extern unsigned long halo_structure_bsp_generation;
	struct h2_world_group *first_group = count > 0 ? h2_world_group_get(0) : NULL;
	boolean resolved = world_pass_live_mode() == 1 && resolved_count == count && resolved_first == first_group &&
		resolved_generation == halo_structure_bsp_generation;

	for (i = 0; i < count && !resolved; i++)
	{
		struct h2_world_group *group = h2_world_group_get(i);

		if (group->shader_tag == -2)
			continue;
		if (group->shader_tag == NONE)
		{
			/* (the shader found at the first draw, the level's tags loaded;
			the buffers made as the world was read: h2_world_load.inc) */
			{
				static unsigned long const groups[] = { 'senv', 'schi', 'scex', 'swat', 'sgla', 'smet', 'spla', 'sotr' };
				int k;

				for (k = 0; k < (int)NUMBEROF(groups) && group->shader_tag == NONE; k++)
					group->shader_tag = tag_loaded(groups[k], group->path);
			}
			if (group->shader_tag == NONE || !group->buffers[0].hardware_format || !group->buffers[1].hardware_format)
			{
				platform_log("h2 world: run %ld (%s): %s", i, group->path,
					group->shader_tag == NONE ? "no such shader loaded: not drawn" : "its buffers not made: not drawn");
				group->shader_tag = -2;
			}

		}
	}
	if (!resolved)
	{
		resolved_count = count;
		resolved_first = first_group;
		resolved_generation = halo_structure_bsp_generation;
	}
	if (!world_lighting_known)
	{
		struct structure_bsp *bsp = global_structure_bsp_get();

		if (bsp->lightmaps.count > 0)
		{
			struct structure_lightmap *lightmap = TAG_BLOCK_GET_ELEMENT(&bsp->lightmaps, 0, struct structure_lightmap);

			if (lightmap->materials.count > 0)
				world_lighting = TAG_BLOCK_GET_ELEMENT(&lightmap->materials, 0, struct structure_material)->lighting;
		}
		else
		{
			/* (a level with no world of its own: the builder's lighting,
			bsp_write's every material's) */
			memset(&world_lighting, 0, sizeof(world_lighting));
			world_lighting.ambient_color.red = world_lighting.ambient_color.green = world_lighting.ambient_color.blue = 0.2f;
			world_lighting.distant_light_count = 2;
			world_lighting.distant_lights[0].color.red = world_lighting.distant_lights[0].color.green =
				world_lighting.distant_lights[0].color.blue = 1.0f;
			world_lighting.distant_lights[0].direction.i = world_lighting.distant_lights[0].direction.j =
				world_lighting.distant_lights[0].direction.k = -0.577f;
			world_lighting.distant_lights[1].color.red = world_lighting.distant_lights[1].color.green = 0.4f;
			world_lighting.distant_lights[1].color.blue = 0.5f;
			world_lighting.distant_lights[1].direction.i = 1.0f;
			world_lighting.reflection_tint_color.alpha = 0.5f;
			world_lighting.reflection_tint_color.red = world_lighting.reflection_tint_color.green =
				world_lighting.reflection_tint_color.blue = 1.0f;
			world_lighting.shadow_vector.k = -1.0f;
		}
		world_lighting_known = TRUE;
	}
	{
		/* (the kept order and visibility: world_pass_cache) */
		static int all_clusters_cached = -1;
		boolean cached = world_pass_cache_on() && world_pass_cache_order(count, atlases);
		boolean visible_holds;
		long walk = 0;

		if (all_clusters_cached < 0)
			all_clusters_cached = getenv("HALO_H2_WORLD_ALL_CLUSTERS") && atoi(getenv("HALO_H2_WORLD_ALL_CLUSTERS"));
		visible_holds = cached && world_pass_cache_visible_holds(all_clusters_cached != 0);
		/* (filled by this pass: valid for the next ones once it is done) */
		if (cached && !visible_holds)
		{
			for (i = 0; i < count; i++)
			{
				struct h2_world_group *group = h2_world_group_get(i);
				long r, offset = world_pass_cache.range_offset[i];

				for (r = 0; r < group->range_count; r++)
					world_pass_cache.visible[offset + r] =
						(unsigned char)structure_render_world_range_visible_unfiltered(&group->ranges[r], all_clusters_cached != 0);
			}
			world_pass_cache.visible_valid = TRUE;
		}
		if (cached && world_pass_live_mode() == 1 && !world_pass_cache_check() &&
			(world_pass_cache.live_valid || world_pass_live_build()))
		{
			structure_render_world_pass_live(begin_lightmap, draw_triangles, end_lightmap, draw_transparent_triangles,
				&world_lighting);
			return;
		}
	for (atlas = -1; atlas < atlases; atlas++)
	{
		boolean begun = FALSE;

		for (i = cached ? 0 : 0; cached ? walk < world_pass_cache.order_count : i < count; cached ? walk++ : i++)
		{
			struct h2_world_group *group;
			long triangles_index;
			short *triangles;
			struct shader *shader;
			boolean transparent;

			if (cached)
			{
				i = world_pass_cache.order[walk];
				group = h2_world_group_get(i);
				if (group->atlas != atlas)
					break;
			}
			else
				group = h2_world_group_get(i);
			if (group->atlas != atlas || group->shader_tag == NONE || group->shader_tag == -2)
				continue;
			/* (a breakable pane's run, the pane broken: not drawn, as the
			level's own materials are not) */
			if (group->breakable_surface_index != NONE && !breakable_surface_extant(group->breakable_surface_index))
				continue;
			shader = shader_definition_get(group->shader_tag);
			transparent = shader_type_is_transparent(shader->base.type);
			if (transparent ? !draw_transparent_triangles : !draw_triangles)
				continue;
			if (!begun)
			{
				if (begin_lightmap && !transparent)
					begin_lightmap(h2_world_atlas_bitmap(atlas));
				begun = TRUE;
			}
			/* (once a frame: a run's triangles drawn by each pass from the
			same buffer - a buffer a pass, the frame's 65536 ran out by the
			fog pass, and the world drew no fog) */
			/* (once a frame: its index buffer standing as a dynamic triangle
			buffer, drawn by every pass - a copy into the frame's 65536
			shared triangles a pass, Outskirts' 168,000 ran them out) */
			/* (once a window, render_window's scene: each window begins its
			dynamic geometry again - a frame's second window, Halo 2's
			texture camera's before the player's, drew the first's stale
			buffer index: rasterizer_xbox_draw_primitives.c's halt) */
			if (group->triangles_frame != render.scene_index + 1)
			{
				group->triangles_frame = render.scene_index + 1;
				group->triangles_index = rasterizer_dynamic_triangles_static(group->index_buffer, group->triangle_count);
			}
			/* (each pass: a light's reaches fewer) */
			{
				long r;
				real far_specular = structure_render_far_specular();
				static int all_clusters = -1;
				long spare = NONE;

				if (all_clusters < 0)
					all_clusters = getenv("HALO_H2_WORLD_ALL_CLUSTERS") && atoi(getenv("HALO_H2_WORLD_ALL_CLUSTERS"));
				group->visible_triangles = 0;
				for (r = 0; r < group->range_count; r++)
				{
					/* (kept: in view by its sphere, what the run is drawn by;
					in view by its box too, what is drawn of it -
					structure_render_world_range_box_on's note) */
					unsigned char in_view = cached ? world_pass_cache.visible[world_pass_cache.range_offset[i] + r] :
						(unsigned char)_world_range_in;
					boolean kept = cached ?
						in_view != _world_range_out && structure_render_world_range_in_filter(&group->ranges[r]) :
						structure_render_world_range_visible(&group->ranges[r], all_clusters);

					if (cached && world_pass_cache_check())
						world_pass_cache_check_note(kept == structure_render_world_range_visible(&group->ranges[r], all_clusters));
					/* (a preset's trim: Halo 2's specular lightmap pass left
					out of the ranges past HALO_H2_FAR_SPECULAR world units -
					structure_render_far_specular) */
					if (kept && far_specular > 0.0f &&
						world_pass_specular)
					{
						real dx = group->ranges[r].center[0] - render.camera.position.x;
						real dy = group->ranges[r].center[1] - render.camera.position.y;
						real dz = group->ranges[r].center[2] - render.camera.position.z;
						real reach = far_specular + group->ranges[r].radius;

						if (dx * dx + dy * dy + dz * dz > reach * reach)
							kept = FALSE;
					}
					if (kept && spare == NONE)
						spare = r;
					group->ranges[r].pad_visible = kept && in_view == _world_range_in;
					if (group->ranges[r].pad_visible)
						group->visible_triangles += group->ranges[r].count;
				}
				/* (the run's first kept range when the box leaves none) */
				if (!group->visible_triangles && spare != NONE && world_pass_whole_runs())
				{
					group->ranges[spare].pad_visible = TRUE;
					group->visible_triangles = group->ranges[spare].count;
				}
			}
			triangles_index = group->triangles_index;
			if (triangles_index == NONE || (group->range_count && !group->visible_triangles))
				continue;
			(void)triangles;
			if (transparent)
			{
				real_point3d centroid;
				real_plane3d plane;
				boolean water = shader->base.type == 7 /* _shader_type_transparent_water */;

				centroid.x = group->centroid[0];
				centroid.y = group->centroid[1];
				centroid.z = group->centroid[2];
				/* (water: coplanar, flat and up at its centre - bsp_write's) */
				plane.n.i = 0.0f;
				plane.n.j = 0.0f;
				plane.n.k = 1.0f;
				plane.d = centroid.z;
				draw_transparent_triangles(shader, 0, h2_world_atlas_bitmap(atlas), triangles_index, 0, group->triangle_count,
					group->buffers, &centroid, water ? &plane : NULL, global_zero_vector3d, &world_lighting, 0);
			}
			else if (!group->range_count)
			{
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
				structure_merge_world_touch(triangles_index, 0, group->triangle_count);
#endif
				draw_triangles(shader, 0, triangles_index, 0, group->triangle_count, group->buffers);
			}
			else
			{
				/* the visible ranges, a draw each run of them in a row */
				long r = 0;

				while (r < group->range_count)
				{
					long first, count = 0;

					while (r < group->range_count && !group->ranges[r].pad_visible)
						r++;
					if (r >= group->range_count)
						break;
					first = group->ranges[r].first;
					while (r < group->range_count && group->ranges[r].pad_visible)
						count += group->ranges[r++].count;
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
					structure_merge_world_touch(triangles_index, first, count);
#endif
					draw_triangles(shader, 0, triangles_index, first, count, group->buffers);
				}
			}
		}
		if (begun && end_lightmap)
			end_lightmap();
	}
	}
}
#endif

static void structure_render_pass(
	long *surface_indices,
	render_surface_count surface_count,
	long dynamic_triangles_index,
	void (*begin_lightmap)(struct bitmap_data const *lightmap_bitmap),
	void (*draw_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffer),
	void (*end_lightmap)(void),
	void (*draw_transparent_triangles)(
		struct shader const *shader,
		short shader_permutation_index,
		struct bitmap_data const *lightmap,
		long dynamic_triangle_buffer_index,
		long first_triangle_index,
		long triangle_count,
		struct vertex_buffer const *vertex_buffers,
		real_point3d const *centroid,
		real_plane3d const *plane,
		real_vector3d const *offset,
		void const *lighting,
		unsigned long geometry_flags))
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();
	long *surface_index_cursor = surface_indices;
	long *surface_index_end = surface_indices + surface_count;
	long first_triangle_index = 0;
	short lightmap_index;
#ifdef HALO_LINUX
	boolean recording = FALSE;

	/* (port) a Halo 2 level's world read from its map (h2_world.h): the
	view's pass draws that world's runs instead of the BSP's surfaces */
	if (h2_world_active() && surface_indices == render.environment_surface_indices)
	{
		/* (HALO_H2_WORLD_PASSES, tests: a mask of the passes the world draws -
		1 lightmaps, 2 diffuse, 4 specular, 8 reflection masks, 16 mirrors,
		32 reflections, 64 fog, 128 the fog screen's; all by default) */
		static long passes = -2;
		long bit = draw_triangles == rasterizer_environment_lightmap_draw ? 1 :
			draw_triangles == rasterizer_environment_diffuse_texture_draw ? 2 :
			draw_triangles == rasterizer_environment_specular_lightmap_draw ? 4 :
			draw_triangles == rasterizer_environment_reflection_lightmap_mask_draw ? 8 :
			draw_triangles == rasterizer_environment_reflection_mirror_draw ? 16 :
			draw_triangles == rasterizer_environment_reflection_draw ? 32 :
			draw_triangles == rasterizer_environment_fog_draw ? 64 :
			draw_triangles == rasterizer_environment_fog_screen_draw ? 128 : 256;

		{
			extern volatile unsigned long halo_settings_generation;
			static unsigned long settings_seen = (unsigned long)-1;

			if (passes == -2 || settings_seen != halo_settings_generation)
			{
				settings_seen = halo_settings_generation;
				passes = getenv("HALO_H2_WORLD_PASSES") ? atol(getenv("HALO_H2_WORLD_PASSES")) : -1;
			}
		}
		if (passes & bit)
			structure_render_world_pass(begin_lightmap, draw_triangles, end_lightmap, draw_transparent_triangles);
		return;
	}

	if (structure_pass_cache_applies(surface_indices, surface_count, dynamic_triangles_index))
	{
		if (structure_pass_cache.valid)
		{
			structure_render_pass_replay(dynamic_triangles_index, begin_lightmap, draw_triangles, end_lightmap,
				draw_transparent_triangles);
			return;
		}
		recording = TRUE;
		structure_pass_cache.lightmap_count = 0;
		structure_pass_cache.run_count = 0;
	}
#endif

	for (lightmap_index = 0;
		lightmap_index < structure_bsp->lightmaps.count;
		lightmap_index++)
	{
		struct structure_lightmap *lightmap;
		struct structure_material *last_material;
		struct bitmap_data *lightmap_bitmap;
		short material_index;

		if (surface_index_cursor >= surface_index_end)
		{
			break;
		}

		lightmap = TAG_BLOCK_GET_ELEMENT(
			&structure_bsp->lightmaps,
			lightmap_index,
			struct structure_lightmap);
		last_material = TAG_BLOCK_GET_ELEMENT(
			&lightmap->materials,
			lightmap->materials.count - 1,
			struct structure_material);

		if (*surface_index_cursor >= last_material->first_surface_index + last_material->surface_count)
		{
			continue;
		}

		if (structure_bsp->lightmap_group.index == NONE)
		{
			lightmap_bitmap = NULL;
		}
		else
		{
			lightmap_bitmap = bitmap_group_try_and_get_bitmap(
				structure_bsp->lightmap_group.index,
				lightmap->bitmap_index);
		}

		if (begin_lightmap)
		{
			begin_lightmap(lightmap_bitmap);
		}
#ifdef HALO_LINUX
		if (recording)
		{
			if (structure_pass_cache.lightmap_count < structure_pass_cache.lightmap_capacity)
			{
				struct structure_pass_lightmap *entry = &structure_pass_cache.lightmaps[structure_pass_cache.lightmap_count++];

				entry->lightmap_index = lightmap_index;
				entry->first_run = (short)structure_pass_cache.run_count;
				entry->run_count = 0;
				entry->pad = 0;
				entry->bitmap = lightmap_bitmap;
			}
			else
				recording = FALSE;
		}
#endif

		for (material_index = 0;
			material_index < lightmap->materials.count;
			material_index++)
		{
			struct structure_material *material;
			struct shader *shader;
			long *chunk_start;
			short chunk_count;

			if (surface_index_cursor >= surface_index_end)
			{
				break;
			}

			material = TAG_BLOCK_GET_ELEMENT(
				&lightmap->materials,
				material_index,
				struct structure_material);

			if (*surface_index_cursor >= material->first_surface_index + material->surface_count)
			{
				continue;
			}

			chunk_start = surface_index_cursor;
			shader = shader_definition_get(material->shader.index);

			do
			{
				surface_index_cursor++;
			}
			while (surface_index_cursor < surface_index_end
				&& *surface_index_cursor < material->first_surface_index + material->surface_count);

			chunk_count = (short)(surface_index_cursor - chunk_start);
#ifdef HALO_LINUX
			if (recording)
			{
				if (structure_pass_cache.run_count < structure_pass_cache.run_capacity && structure_pass_cache.run_count < 32767)
				{
					struct structure_pass_run *run = &structure_pass_cache.runs[structure_pass_cache.run_count++];

					run->lightmap_index = lightmap_index;
					run->material_index = material_index;
					run->first_triangle_index = first_triangle_index;
					run->chunk_count = chunk_count;
					run->pad = 0;
					run->shader = shader;
					structure_pass_cache.lightmaps[structure_pass_cache.lightmap_count - 1].run_count++;
				}
				else
					recording = FALSE;
			}
#endif

			if (breakable_surface_extant(material->breakable_surface_index))
			{
				if (!shader_type_is_transparent(shader->base.type))
				{
					if (draw_triangles)
					{
						draw_triangles(
							shader,
							material->permutation_index,
							dynamic_triangles_index,
							first_triangle_index,
							chunk_count,
							&material->vertices);
					}
				}
				else if (draw_transparent_triangles)
				{
					draw_transparent_triangles(
						shader,
						material->permutation_index,
						lightmap_bitmap,
						dynamic_triangles_index,
						first_triangle_index,
						chunk_count,
						&material->vertices,
						&material->centroid,
						TEST_FLAG(material->flags, _structure_material_coplanar_bit)
							? &material->plane
							: NULL,
						TEST_FLAG(material->flags, _structure_material_fog_plane_bit)
							? &structure_render_globals.fog_offset_vector
							: global_zero_vector3d,
						&material->lighting,
						0);
				}
			}

			first_triangle_index += chunk_count;
		}

		if (end_lightmap)
		{
			end_lightmap();
		}
	}

	match_vassert(
		"c:\\halo\\SOURCE\\structures\\structure_render.c",
		599,
		surface_index_cursor >= surface_index_end,
		"there are more surfaces than materials that reference them, stupid.");
#ifdef HALO_LINUX
	/* (a walk recorded whole: the passes after replay it) */
	if (recording && surface_index_cursor >= surface_index_end)
		structure_pass_cache.valid = TRUE;
#endif

	return;
}

/* ---------- public code */

void structure_render_preprocess(
	void)
{
	struct structure_bsp *structure_bsp = global_structure_bsp_get();

	profile_enter(render_structure_build_triangle_arrays_section);

	/* (the world read from the map drawn instead: the level's surfaces'
	triangles not made - they took the frame's dynamic triangles the
	world's own runs need; its BSP still marks the visible clusters) */
	if (h2_world_active())
		structure_render_globals.environment_triangles_index = NONE;
	else
	structure_render_globals.environment_triangles_index =
		structure_render_build_dynamic_triangles(
			render.environment_surface_indices,
			render.environment_surface_count,
			render.environment_surface_flags);

	profile_exit(render_structure_build_triangle_arrays_section);

	structure_render_globals.environment_geometry_valid =
		structure_render_globals.environment_triangles_index != NONE || h2_world_active();
#ifdef HALO_LINUX
	structure_pass_cache_reset(
		render.environment_surface_indices,
		render.environment_surface_count,
		structure_render_globals.environment_triangles_index);
#endif

	if (debug_leaf_index >= 0 && debug_leaf_index < structure_bsp->leaf_map.leaves.count)
	{
		render_debug_leaf_portals(&structure_bsp->leaf_map, debug_leaf_index);
	}

	if (debug_leaf_portal_index >= 0 && debug_leaf_portal_index < structure_bsp->leaf_map.portals.count)
	{
		render_debug_leaf_portal(&structure_bsp->leaf_map, debug_leaf_portal_index);
	}

	if (debug_leaf_portals)
	{
		long portal_designator_index;

		for (portal_designator_index = 0;
			portal_designator_index < structure_bsp->leaf_map.portals.count;
			portal_designator_index++)
		{
			struct leaf_portal *portal = TAG_BLOCK_GET_ELEMENT(
				&structure_bsp->leaf_map.portals,
				portal_designator_index,
				struct leaf_portal);

			render_debug_leaf_portal(&structure_bsp->leaf_map, portal_designator_index);
		}
	}

	structure_render_globals.fog_offset_valid = FALSE;
	structure_render_globals.fog_offset_vector = *global_zero_vector3d;

	return;
}

void structure_render_lightmaps(
	void)
{
	profile_enter(render_structure_lightmaps_section);

	if (structure_render_globals.environment_geometry_valid)
	{
		short saved_lightmap_mode = rasterizer_globals.lightmap_mode;

		if (global_structure_bsp_get()->lightmap_group.index == NONE
			&& !rasterizer_globals.lightmap_mode)
		{
			rasterizer_globals.lightmap_mode = _rasterizer_lightmap_mode_no_lightmap;
		}

		rasterizer_environment_lightmaps_begin();
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		if (structure_merge_touched_any)
			csmemset(structure_merge_touched, 0, sizeof(structure_merge_touched));
		structure_merge_touched_all = FALSE;
		structure_merge_touched_any = FALSE;
		structure_merge_world_span_count = 0;
		rasterizer_vita_merge_begin();
#endif

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			rasterizer_environment_lightmap_begin,
			rasterizer_environment_lightmap_draw,
			rasterizer_environment_lightmap_end,
			NULL);

		rasterizer_environment_lightmaps_end();

		rasterizer_globals.lightmap_mode = saved_lightmap_mode;
	}

	profile_exit(render_structure_lightmaps_section);

	return;
}

void structure_render_diffuse_texture(
	void)
{
	profile_enter(render_structure_diffuse_textures_section);

	if (structure_render_globals.environment_geometry_valid)
	{
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		rasterizer_vita_merge_resolve(structure_merge_partition);
#endif
		rasterizer_environment_diffuse_textures_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			rasterizer_environment_diffuse_texture_draw,
			NULL,
			NULL);

		rasterizer_environment_diffuse_textures_end();
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		rasterizer_vita_merge_end();
#endif
	}

	profile_exit(render_structure_diffuse_textures_section);

	return;
}

void structure_render_specular_lightmaps(
	void)
{
	if (structure_render_globals.environment_geometry_valid)
	{
		short saved_lightmap_mode = rasterizer_globals.lightmap_mode;

		if (global_structure_bsp_get()->lightmap_group.index == NONE
			&& !rasterizer_globals.lightmap_mode)
		{
			rasterizer_globals.lightmap_mode = _rasterizer_lightmap_mode_no_lightmap;
		}

		rasterizer_environment_specular_lightmaps_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			rasterizer_environment_specular_lightmap_begin,
			rasterizer_environment_specular_lightmap_draw,
			rasterizer_environment_specular_lightmap_end,
			NULL);

		rasterizer_environment_specular_lightmaps_end();

		rasterizer_globals.lightmap_mode = saved_lightmap_mode;
	}

	return;
}

void structure_render_reflection_lightmap_masks(
	void)
{
	if (structure_render_globals.environment_geometry_valid)
	{
		rasterizer_environment_reflection_lightmap_masks_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			rasterizer_environment_reflection_lightmap_mask_begin,
			rasterizer_environment_reflection_lightmap_mask_draw,
			rasterizer_environment_reflection_lightmap_mask_end,
			NULL);

		rasterizer_environment_reflection_lightmap_masks_end();
	}

	return;
}

void structure_render_reflection_mirrors(
	void)
{
	if (structure_render_globals.environment_geometry_valid)
	{
		rasterizer_environment_reflection_mirrors_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			rasterizer_environment_reflection_mirror_draw,
			NULL,
			NULL);

		rasterizer_environment_reflection_mirrors_end();
	}

	return;
}

void structure_render_reflections(
	void)
{
	profile_enter(render_structure_reflections_section);

	if (structure_render_globals.environment_geometry_valid)
	{
		rasterizer_environment_reflections_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			rasterizer_environment_reflection_draw,
			NULL,
			NULL);

		rasterizer_environment_reflections_end();
	}

	profile_exit(render_structure_reflections_section);

	return;
}

void structure_render_transparent_geometry(
	void)
{
	profile_enter(render_structure_transparent_geometry_section);

	if (structure_render_globals.environment_geometry_valid)
	{
		rasterizer_environment_transparent_geometry_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			NULL,
			NULL,
			rasterizer_environment_transparent_geometry_submit);

		rasterizer_environment_transparent_geometry_end();
	}

	profile_exit(render_structure_transparent_geometry_section);

	return;
}

void structure_render_fog(
	void)
{
	profile_enter(render_structure_fog_section);

	if (structure_render_globals.environment_geometry_valid)
	{
		rasterizer_environment_fog_begin();

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			rasterizer_environment_fog_draw,
			NULL,
			NULL);

		rasterizer_environment_fog_end();
	}

	profile_exit(render_structure_fog_section);

	return;
}

void structure_render_fog_screen(
	void)
{
	if (structure_render_globals.environment_geometry_valid)
	{
		rasterizer_environment_fog_screen_begin(FALSE);

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			rasterizer_environment_fog_screen_draw,
			NULL,
			NULL);

		rasterizer_environment_fog_screen_end();

		rasterizer_environment_fog_screen_begin(TRUE);

		structure_render_pass(
			render.environment_surface_indices,
			render.environment_surface_count,
			structure_render_globals.environment_triangles_index,
			NULL,
			rasterizer_environment_fog_screen_draw,
			NULL,
			NULL);

		rasterizer_environment_fog_screen_end();
	}

	return;
}

#ifdef HALO_LINUX
/* (port) a light the renderer may draw: with the tick on its own thread a
light's index can name a slot of this frame's list that holds no light
(its datum was created or deleted mid-frame, as leaving a multiplayer
game deletes the player's objects), whose NULL definition the environment
passes dereferenced - as rasterizer_xbox.c's model lighting does, such a
light is skipped */
static boolean structure_render_light_valid(
	long rasterizer_light_index)
{
	struct rasterizer_light_submit_parameters const *light;

	if (rasterizer_light_index < 0 || rasterizer_light_index >= rasterizer_lights.light_count)
		return FALSE;
	light = &rasterizer_lights.lights[rasterizer_light_index];
	return light->definition && light->radius > 0.0f;
}
#endif

void structure_render_specular_light(
	long rasterizer_light_index,
	real_point3d const *bounding_sphere_center,
	real bounding_sphere_radius,
	short cluster_count,
	short *cluster_indices)
{
	long surface_indices[MAXIMUM_LOCALLY_RENDERED_SURFACES];
	long *environment_surface_indices = surface_indices;
	long environment_surface_count;
	long environment_triangles_index;

#ifdef HALO_LINUX
	if (!structure_render_light_valid(rasterizer_light_index))
		return;
#endif
	profile_enter(render_structure_specular_lights_section);
#ifdef HALO_LINUX
	/* (the world read from the map: the light's or shadow's sphere's
	ranges of it, not the level's surfaces) */
	if (h2_world_active())
	{
		structure_render_world_filter_set(bounding_sphere_center, bounding_sphere_radius);
		rasterizer_environment_specular_light_begin(rasterizer_light_index);
		structure_render_world_pass(NULL, rasterizer_environment_specular_light_draw, NULL, NULL);
		rasterizer_environment_specular_light_end();
		structure_render_world_filter_set(NULL, 0.0f);
		profile_exit(render_structure_specular_lights_section);
		return;
	}
#endif

	if (cluster_indices)
	{
		environment_surface_count = structure_visibility_build_surfaces(
			surface_indices,
			MAXIMUM_LOCALLY_RENDERED_SURFACES,
			bounding_sphere_center,
			bounding_sphere_radius,
			NULL,
			0,
			NULL,
			cluster_count,
			cluster_indices);
		environment_triangles_index = structure_render_build_dynamic_triangles(
			surface_indices,
			environment_surface_count,
			NULL);
	}
	else
	{
		environment_triangles_index = structure_render_globals.environment_triangles_index;
		environment_surface_count = render.environment_surface_count;
		environment_surface_indices = render.environment_surface_indices;
	}

	if (environment_triangles_index != NONE)
	{
		profile_enter(render_structure_specular_lights_draw_section);

		rasterizer_environment_specular_light_begin(rasterizer_light_index);

		structure_render_pass(
			environment_surface_indices,
			environment_surface_count,
			environment_triangles_index,
			NULL,
			rasterizer_environment_specular_light_draw,
			NULL,
			NULL);

		rasterizer_environment_specular_light_end();

		if (cluster_indices)
		{
			rasterizer_dynamic_triangles_delete(environment_triangles_index);
		}

		profile_exit(render_structure_specular_lights_draw_section);
	}

	profile_exit(render_structure_specular_lights_section);

	return;
}

void structure_render_diffuse_light(
	long rasterizer_light_index,
	real_point3d const *bounding_sphere_center,
	real bounding_sphere_radius,
	short cluster_count,
	short *cluster_indices)
{
	long surface_indices[MAXIMUM_LOCALLY_RENDERED_SURFACES];
	long *environment_surface_indices = surface_indices;
	long environment_surface_count;
	long environment_triangles_index;

#ifdef HALO_LINUX
	if (!structure_render_light_valid(rasterizer_light_index))
		return;
#endif
	profile_enter(render_structure_diffuse_lights_section);
#ifdef HALO_LINUX
	/* (the world read from the map: the light's or shadow's sphere's
	ranges of it, not the level's surfaces) */
	if (h2_world_active())
	{
		structure_render_world_filter_set(bounding_sphere_center, bounding_sphere_radius);
		rasterizer_environment_diffuse_light_begin(rasterizer_light_index);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		structure_merge_world_marking = TRUE;
#endif
		structure_render_world_pass(NULL, rasterizer_environment_diffuse_light_draw, NULL, NULL);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		structure_merge_world_marking = FALSE;
#endif
		rasterizer_environment_diffuse_light_end();
		structure_render_world_filter_set(NULL, 0.0f);
		profile_exit(render_structure_diffuse_lights_section);
		return;
	}
#endif

	if (cluster_indices)
	{
		environment_surface_count = structure_visibility_build_surfaces(
			surface_indices,
			MAXIMUM_LOCALLY_RENDERED_SURFACES,
			bounding_sphere_center,
			bounding_sphere_radius,
			NULL,
			0,
			NULL,
			cluster_count,
			cluster_indices);
		environment_triangles_index = structure_render_build_dynamic_triangles(
			surface_indices,
			environment_surface_count,
			NULL);
	}
	else
	{
		environment_triangles_index = structure_render_globals.environment_triangles_index;
		environment_surface_count = render.environment_surface_count;
		environment_surface_indices = render.environment_surface_indices;
	}

	if (environment_triangles_index != NONE)
	{
		profile_enter(render_structure_diffuse_lights_draw_section);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		if (cluster_indices)
			structure_merge_touch(environment_surface_indices, environment_surface_count);
		else
			structure_render_merge_touch_all();
#endif

		rasterizer_environment_diffuse_light_begin(rasterizer_light_index);

		structure_render_pass(
			environment_surface_indices,
			environment_surface_count,
			environment_triangles_index,
			NULL,
			rasterizer_environment_diffuse_light_draw,
			NULL,
			NULL);

		if (cluster_indices)
		{
			rasterizer_dynamic_triangles_delete(environment_triangles_index);
		}

		rasterizer_environment_diffuse_light_end();

		profile_exit(render_structure_diffuse_lights_draw_section);
	}

	profile_exit(render_structure_diffuse_lights_section);

	return;
}

void structure_render_shadow(
	real_point3d const *bounding_sphere_center,
	real bounding_sphere_radius,
	real_rectangle3d const *bounding_box,
	short bounding_surface_count,
	real_plane3d const *bounding_surfaces)
{
	long surface_indices[MAXIMUM_LOCALLY_RENDERED_SURFACES];
	long surface_count;
	long dynamic_triangles_index;

	profile_enter(render_structure_shadows_section);
#ifdef HALO_LINUX
	/* (the world read from the map: the light's or shadow's sphere's
	ranges of it, not the level's surfaces) */
	if (h2_world_active())
	{
		structure_render_world_filter_set(bounding_sphere_center, bounding_sphere_radius);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		structure_merge_world_marking = TRUE;
#endif
		structure_render_world_pass(NULL, rasterizer_environment_shadow_draw, NULL, NULL);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		structure_merge_world_marking = FALSE;
#endif
		
		structure_render_world_filter_set(NULL, 0.0f);
		profile_exit(render_structure_shadows_section);
		return;
	}
#endif

	surface_count = structure_visibility_build_surfaces(
		surface_indices,
		MAXIMUM_LOCALLY_RENDERED_SURFACES,
		bounding_sphere_center,
		bounding_sphere_radius,
		bounding_box,
		bounding_surface_count,
		bounding_surfaces,
		0,
		NULL);

	dynamic_triangles_index = structure_render_build_dynamic_triangles(
		surface_indices,
		surface_count,
		NULL);

	if (dynamic_triangles_index != NONE)
	{
		profile_enter(render_structure_shadows_draw_section);
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
		structure_merge_touch(surface_indices, surface_count);
#endif

		structure_render_pass(
			surface_indices,
			surface_count,
			dynamic_triangles_index,
			NULL,
			rasterizer_environment_shadow_draw,
			NULL,
			NULL);

		rasterizer_dynamic_triangles_delete(dynamic_triangles_index);

		profile_exit(render_structure_shadows_draw_section);
	}

	profile_exit(render_structure_shadows_section);

	return;
}
