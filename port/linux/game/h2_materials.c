/*
H2_MATERIALS.C

(port) Halo 2's opaque materials read from its map for the level builder
(h2_level.c), and written into this engine's environment shaders
(h2_materials.h says what the extension carries).

A Halo 2 shader tag (shad) keeps, in its postprocess definition (0x20,
0x7C each), its bitmaps (0x04, 0xC each: the tag's handle first), its pixel
constants (0x0C, 4 each: X8R8G8B8) and its vertex constants (0x14, 0x10
each: a map's scale x y first) in its template's order, which the template
alone knows. The table below gives each template's: which bitmap is the
bump, base, detail and secondary detail map, which vertex constant each
one's scale, which pixel constants the specular colours. They were read off
the H2EK's own shaders and templates (tags\shaders\shader_templates\opaque,
the Zanzibar shaders' parameters against the map's constants):

  tex_bump (no_alpha, shiny, alpha_test...): maps bump, lightmap alpha test,
    base, detail; scales bump, base, detail; colours specular, glancing
  tex_bump_detail_keep: maps bump, base, detail; scales the same
  tex_bump_detail_blend: maps bump, base, detail, secondary; scales detail,
    secondary, base, bump (the beach: sand 128 x 64, weeds 32 x 16, the bump
    64 x 32); colours diffuse, diffuse offset, specular, glancing
  tex_bump_detail_keep_blend: maps and scales bump, base, detail, secondary;
    colours as detail_blend's
  tex_bump_env_combined: maps bump, active camouflage bump, base, detail,
    cube; scales bump, base, detail; colours environment tints (2),
    brightnesses (2), specular, glancing (its cube h2_level.c's own)

The blend templates' detail shows where the base's alpha is 0 and the
secondary where it is 1 (the template's own words); this engine's blended
type shows its primary detail map where the alpha is 1, so the secondary is
written as the primary.
*/

/* ---------- headers */

#include "cseries.h"
#include "h2_materials.h"
#include "h2_cache.h"
#include <string.h>

/* (see h2_level.c: this file's SSE moves want a 16 byte stack) */
#define H2_ALIGN __attribute__((force_align_arg_pointer))

/* ---------- constants */

enum
{
	MAXIMUM_BITMAPS = 16,
	MAXIMUM_CONSTANTS = 16,
};

/* ---------- structures */

struct material_template
{
	char const *name;           /* the template's name after its folder */
	signed char map_bump, map_base, map_detail, map_secondary;
	signed char scale_bump, scale_detail, scale_secondary;
	signed char colour_specular, colour_glancing;
	unsigned char lightmap_type;
	boolean blended;
};

/* ---------- globals */

static struct material_template const material_templates[] =
{
	{ "tex_bump", 0, 2, 3, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_default, FALSE },
	{ "tex_bump_no_alpha", 0, 2, 3, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_default, FALSE },
	{ "tex_bump_shiny", 0, 2, 3, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_shiny, FALSE },
	{ "tex_bump_alpha_test", 0, 2, 3, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_default, FALSE },
	{ "tex_bump_alpha_test_single_pass", 0, 2, 3, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_default, FALSE },
	{ "tex_bump_alpha_test_clamped_single_pass", 0, 2, 3, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_default, FALSE },
	{ "tex_bump_detail_keep", 0, 1, 2, -1, 0, 2, -1, 0, 1, _h2_lightmap_type_default, FALSE },
	{ "tex_bump_detail_blend", 0, 1, 2, 3, 3, 0, 1, 2, 3, _h2_lightmap_type_default, TRUE },
	{ "tex_bump_detail_keep_blend", 0, 1, 2, 3, 0, 2, 3, 2, 3, _h2_lightmap_type_default, TRUE },
	{ "tex_bump_env_combined", 0, 2, 3, -1, 0, 2, -1, 4, 5, _h2_lightmap_type_default, FALSE },
};

/* ---------- private code */

H2_ALIGN static float read_float(void const *p)
{
	float f;

	memcpy(&f, p, sizeof(f));
	return f;
}

H2_ALIGN static void write_float(unsigned char *p, float f)
{
	memcpy(p, &f, sizeof(f));
}

H2_ALIGN static void write_long(unsigned char *p, unsigned long v)
{
	p[0] = (unsigned char)v;
	p[1] = (unsigned char)(v >> 8);
	p[2] = (unsigned char)(v >> 16);
	p[3] = (unsigned char)(v >> 24);
}

H2_ALIGN static struct material_template const *template_find(char const *template_name)
{
	char const *slash = strrchr(template_name, '\\');
	char const *name = slash ? slash + 1 : template_name;
	long i;

	if (!strstr(template_name, "\\opaque\\"))
		return NULL;
	for (i = 0; i < (long)(sizeof(material_templates) / sizeof(material_templates[0])); i++)
	{
		if (!strcmp(material_templates[i].name, name))
			return &material_templates[i];
	}
	return NULL;
}

/* a bitmap of the shader's, NONE for none or one of the templates' own
defaults (default_detail, default_vector: a flat bump map...) */
H2_ALIGN static long material_bitmap(struct h2_cache *cache, long const *bitmaps, long count, int index)
{
	char const *name;

	if (index < 0 || index >= count || bitmaps[index] == NONE)
		return NONE;
	name = h2_cache_tag_name(cache, bitmaps[index]);
	if (!name || strstr(name, "\\default_") || strstr(name, "gray_50_percent") || strstr(name, "\\color_"))
		return NONE;
	return bitmaps[index];
}

/* a vertex constant as a map's scale: x y positive, z w 0 (else 1 1) */
H2_ALIGN static void material_scale(float const (*constants)[4], long count, int index, float scale[2])
{
	scale[0] = scale[1] = 1.0f;
	if (index >= 0 && index < count && constants[index][0] > 0.0f && constants[index][1] > 0.0f &&
		constants[index][3] == 0.0f)
	{
		scale[0] = constants[index][0];
		scale[1] = constants[index][1];
	}
}

/* ---------- public code */

H2_ALIGN boolean h2_material_read(
	struct h2_cache *cache,
	unsigned long shader_address,
	char const *template_name,
	struct h2_material *material)
{
	struct material_template const *t = template_find(template_name ? template_name : "");
	long definition_count, bitmap_count = 0, constant_count = 0, colour_count = 0, k;
	unsigned long definitions, bitmaps, constants, colours;
	long bitmap_tags[MAXIMUM_BITMAPS];
	float scales[MAXIMUM_CONSTANTS][4];
	unsigned long colour_values[MAXIMUM_CONSTANTS];

	memset(material, 0, sizeof(*material));
	material->bump_tag = material->base_tag = material->detail_tag = material->secondary_tag = NONE;
	material->bump_scale[0] = material->bump_scale[1] = 1.0f;
	material->detail_scale[0] = material->detail_scale[1] = 1.0f;
	material->secondary_scale[0] = material->secondary_scale[1] = 1.0f;
	if (!t || !h2_cache_block(cache, shader_address + 0x20, 0x7C, &definition_count, &definitions) ||
		definition_count < 1 || !h2_cache_block(cache, definitions + 4, 0xC, &bitmap_count, &bitmaps))
	{
		return FALSE;
	}
	if (bitmap_count > MAXIMUM_BITMAPS)
		bitmap_count = MAXIMUM_BITMAPS;
	for (k = 0; k < bitmap_count; k++)
		bitmap_tags[k] = h2_cache_tag_from_handle(cache, h2_cache_read32(cache, bitmaps + 0xC * k));
	if (h2_cache_block(cache, definitions + 0x14, 0x10, &constant_count, &constants))
	{
		if (constant_count > MAXIMUM_CONSTANTS)
			constant_count = MAXIMUM_CONSTANTS;
		for (k = 0; k < constant_count; k++)
		{
			unsigned char const *c = h2_cache_at(cache, constants + 0x10 * k, 16);
			int axis;

			for (axis = 0; axis < 4; axis++)
				scales[k][axis] = c ? read_float(c + 4 * axis) : 0.0f;
		}
	}
	else
		constant_count = 0;
	if (h2_cache_block(cache, definitions + 0x0C, 4, &colour_count, &colours))
	{
		if (colour_count > MAXIMUM_CONSTANTS)
			colour_count = MAXIMUM_CONSTANTS;
		for (k = 0; k < colour_count; k++)
			colour_values[k] = h2_cache_read32(cache, colours + 4 * k);
	}
	else
		colour_count = 0;

	material->known = TRUE;
	material->blended = t->blended;
	material->lightmap_type = t->lightmap_type;
	material->bump_tag = material_bitmap(cache, bitmap_tags, bitmap_count, t->map_bump);
	material->base_tag = material_bitmap(cache, bitmap_tags, bitmap_count, t->map_base);
	material->detail_tag = material_bitmap(cache, bitmap_tags, bitmap_count, t->map_detail);
	material->secondary_tag = material_bitmap(cache, bitmap_tags, bitmap_count, t->map_secondary);
	material_scale((float const (*)[4])scales, constant_count, t->scale_bump, material->bump_scale);
	material_scale((float const (*)[4])scales, constant_count, t->scale_detail, material->detail_scale);
	material_scale((float const (*)[4])scales, constant_count, t->scale_secondary, material->secondary_scale);
	if (t->colour_specular >= 0 && t->colour_specular < colour_count)
		material->specular_color = colour_values[t->colour_specular] & 0xFFFFFF;
	if (t->colour_glancing >= 0 && t->colour_glancing < colour_count)
		material->specular_glancing_color = colour_values[t->colour_glancing] & 0xFFFFFF;
	/* (a blend whose two maps are one: a single detail) */
	if (material->blended && (material->secondary_tag == NONE || material->secondary_tag == material->detail_tag))
	{
		material->blended = FALSE;
		material->secondary_tag = NONE;
	}

	return TRUE;
}

H2_ALIGN void h2_material_shader_write(
	unsigned char *shader,
	struct h2_material const *material,
	boolean bumped)
{
	unsigned char *extension = shader + H2_MATERIAL_EXTENSION_OFFSET;
	unsigned short flags = _h2_material_relative_bump_bit;
	float primary_aspect, secondary_aspect;

	/* (a template this file does not read: the extension still, so its
	lightmap is Halo 2's - the incident directions are Halo 2's, which this
	engine's own pass would darken - its bump map's scale as written) */
	if (!material->known)
	{
		if (bumped)
		{
			memcpy(shader + 0x138, shader + 0x124, 4);
			memcpy(shader + 0x13C, shader + 0x124, 4);
		}
		memset(extension, 0, H2_MATERIAL_EXTENSION_SIZE);
		write_long(extension, H2_MATERIAL_MAGIC);
		extension[4] = H2_MATERIAL_VERSION;
		extension[5] = _h2_lightmap_type_default;
		extension[6] = (unsigned char)flags;
		write_float(extension + 8, 1.0f);
		write_float(extension + 12, 1.0f);
		return;
	}
	/* (type: blended, its primary detail map (where the base's alpha is 1)
	Halo 2's secondary: h2_level.c writes them so) */
	shader[0x2A] = material->blended ? 1 : 0;
	shader[0x2B] = 0;
	/* (the bump map's runtime scale: the base's coordinates times it, as
	Halo 2's two) */
	if (bumped)
	{
		write_float(shader + 0x124, material->bump_scale[0]);
		write_float(shader + 0x138, material->bump_scale[0]);
		write_float(shader + 0x13C, material->bump_scale[1]);
	}
	primary_aspect = material->blended ?
		material->secondary_scale[1] / material->secondary_scale[0] : material->detail_scale[1] / material->detail_scale[0];
	secondary_aspect = material->blended ? material->detail_scale[1] / material->detail_scale[0] : 1.0f;
	if (primary_aspect != 1.0f || secondary_aspect != 1.0f)
		flags |= _h2_material_detail_aspect_bit;
	if (material->specular_color & 0xFFFFFF)
		flags |= _h2_material_specular_bit;
	memset(extension, 0, H2_MATERIAL_EXTENSION_SIZE);
	write_long(extension, H2_MATERIAL_MAGIC);
	extension[4] = H2_MATERIAL_VERSION;
	extension[5] = material->lightmap_type;
	extension[6] = (unsigned char)flags;
	extension[7] = (unsigned char)(flags >> 8);
	write_float(extension + 8, primary_aspect);
	write_float(extension + 12, secondary_aspect);
	write_long(extension + 16, material->specular_color);
	write_long(extension + 20, material->specular_glancing_color);
}
