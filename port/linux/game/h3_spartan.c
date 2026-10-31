/*
H3_SPARTAN.C

Halo 3's multiplayer Spartan read from the player's own MCC files
(h3_spartan.h, which says what it does; the cache file itself: h3_cache.c).

The mode tag (fields from the file itself, named after Assembly's Halo3MCC
plugins, GPL-3.0, read as a reference, no code): regions at 0xC (0x10 each:
name, permutations at 4, 0x18 each: name, mesh index, mesh count), nodes at
0x30 (0x60 each: name, parent at 4, the default inverse matrix at 0x28),
materials at 0x48 (0x24 each: the render method's datum at 0xC), meshes at
0x68 (0x4C each: parts at 0 - 0x10 each: material, index start at 4, count
at 6 - vertex buffer at 0x18, index buffer at 0x28, rigid node at 0x2D),
compression at 0x74 (0x2C each: position then texture bounds at 4), its
geometry's resource at 0xE0.

A mesh's vertices (a rigid one's declaration 2, stride 36; a skinned one's
3, 44): position three unsigned shorts over the bounds and a pad, texture
coordinates two more, normal, tangent and binormal three signed shorts and a
pad each, then the skinned's four nodes and four weights in bytes. They are
the model's, at its default pose. Indices: triangle strips, 0xFFFF none.

Render methods (rmsh): their postprocess at 0x28 (0x8C each), its textures
at 0x10 by the template's (rmt2) names at 0x6C. Bitmaps: images at 0x60, the
top level in the resource's optional page, the smaller ones in its required
page. Change colour maps: red the primary colour, green the secondary.

Every count and offset is checked: the file is anyone's.
*/

/* ---------- headers */

#include "h3_spartan.h"
#include "h3_cache.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#undef malloc
#undef free
#undef realloc
#undef calloc

#define H3_ALIGN __attribute__((force_align_arg_pointer))

void platform_log(char const *format, ...);
int platform_mcc_root(char *out, unsigned long out_size);

/* ---------- constants */

#define SPARTAN_MODE_TAG "objects\\characters\\masterchief\\mp_masterchief\\mp_masterchief"

enum
{
	MODE_REGIONS = 0x0C,
	MODE_REGION_SIZE = 0x10,
	MODE_PERMUTATION_SIZE = 0x18,
	MODE_NODES = 0x30,
	MODE_NODE_SIZE = 0x60,
	MODE_MATERIALS = 0x48,
	MODE_MATERIAL_SIZE = 0x24,
	MODE_MESHES = 0x68,
	MODE_MESH_SIZE = 0x4C,
	MODE_PART_SIZE = 0x10,
	MODE_COMPRESSION = 0x74,
	MODE_COMPRESSION_SIZE = 0x2C,
	MODE_RESOURCE = 0xE0,

	MAXIMUM_H3_NODES = 64,
	MAXIMUM_MESHES = 16,
	MAXIMUM_REQUESTS = 2 * MAXIMUM_MESHES + 2 * H3_SPARTAN_MAXIMUM_BITMAPS,

	/* a multipurpose map's side, and the largest base map kept */
	MULTIPURPOSE_SIDE = 512,
	MAXIMUM_BASE_SIDE = 1024,
};

/* ---------- structures */

struct buffer_wanted
{
	long vertex_count;
	short declaration;
	short stride;
	unsigned long vertex_offset, vertex_size;
	unsigned long index_offset, index_size;
	unsigned char *vertices;
	unsigned char *indices;
};

/* a node's way to the skeleton: its rotation and offset, the skeleton's node */
struct node_map
{
	float rotation[9];
	float offset[3];
	short target;
};

/* a bitmap wanted as RGBA or as it is */
struct image_wanted
{
	long tag;
	unsigned short width, height, format, levels;
	short level;                 /* the first level kept */
	unsigned char *top;          /* the kept first level, if in the optional page */
	unsigned long top_size;
	unsigned char *chain;        /* the rest (or everything) from the required page */
	unsigned long chain_size;
};

/* ---------- private code */

H3_ALIGN static unsigned long read32(void const *p)
{
	unsigned char const *b = p;

	return (unsigned long)b[0] | ((unsigned long)b[1] << 8) | ((unsigned long)b[2] << 16) | ((unsigned long)b[3] << 24);
}

H3_ALIGN static short read16(void const *p)
{
	unsigned char const *b = p;

	return (short)(b[0] | (b[1] << 8));
}

H3_ALIGN static float readf(void const *p)
{
	union { unsigned long u; float f; } v;

	v.u = read32(p);
	return v.f;
}

H3_ALIGN static void why_set(char *why, long why_size, char const *text, char const *detail)
{
	if (why && why_size > 0)
		snprintf(why, (size_t)why_size, text, detail ? detail : "");
}

/* a node's name as both skeletons can be matched by: no "bip01 ", spaces as
underscores, lower case */
H3_ALIGN static void node_key(char const *name, char *key, unsigned long size)
{
	unsigned long i = 0;

	if (!strncmp(name, "bip01 ", 6))
		name += 6;
	for (; name[i] && i + 1 < size; i++)
		key[i] = name[i] == ' ' ? '_' : (name[i] >= 'A' && name[i] <= 'Z' ? (char)(name[i] + 32) : name[i]);
	key[i] = 0;
}

/* the 3x3 inverse rotation R and position p (columns forward, left, up:
local = R v + p) */
H3_ALIGN static void matrix_columns(float const *inverse, float r[9], float p[3])
{
	int c, k;

	for (c = 0; c < 3; c++)
	{
		for (k = 0; k < 3; k++)
			r[3 * k + c] = inverse[1 + 3 * c + k];
		p[c] = inverse[10 + c];
	}
}

/* the way from a node of Halo 3's default pose to one of the skeleton's:
v' = Rc^T (Rh v + ph - pc) */
H3_ALIGN static void node_map_make(float const *h3_inverse, float const *target_inverse, short target, struct node_map *map)
{
	float rh[9], rc[9], ph[3], pc[3];
	int i, j, k;

	matrix_columns(h3_inverse, rh, ph);
	matrix_columns(target_inverse, rc, pc);
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			float sum = 0.0f;

			for (k = 0; k < 3; k++)
				sum += rc[3 * k + i] * rh[3 * k + j];
			map->rotation[3 * i + j] = sum;
		}
		map->offset[i] = rc[0 + i] * (ph[0] - pc[0]) + rc[3 + i] * (ph[1] - pc[1]) + rc[6 + i] * (ph[2] - pc[2]);
	}
	map->target = target;
}

H3_ALIGN static void rotate(float const *r, float const *v, float *out)
{
	float x = r[0] * v[0] + r[1] * v[1] + r[2] * v[2];
	float y = r[3] * v[0] + r[4] * v[1] + r[5] * v[2];
	float z = r[6] * v[0] + r[7] * v[1] + r[8] * v[2];

	out[0] = x, out[1] = y, out[2] = z;
}

H3_ALIGN static void normalize(float *v)
{
	float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);

	if (length > 1e-5f)
		v[0] /= length, v[1] /= length, v[2] /= length;
}

H3_ALIGN static unsigned long mip_bytes(unsigned short format, unsigned long w, unsigned long h)
{
	w = w ? w : 1;
	h = h ? h : 1;
	if (format == 14)
		return ((w + 3) / 4) * ((h + 3) / 4) * 8;
	if (format == 15 || format == 16)
		return ((w + 3) / 4) * ((h + 3) / 4) * 16;
	return 0;
}

/* a DXT colour block */
H3_ALIGN static void dxt_block(unsigned char const *b, boolean one_bit, unsigned char out[16][4])
{
	unsigned long c0 = (unsigned long)b[0] | ((unsigned long)b[1] << 8), c1 = (unsigned long)b[2] | ((unsigned long)b[3] << 8);
	unsigned long bits = read32(b + 4);
	long p[4][3];
	int i, c;

	p[0][0] = ((c0 >> 11) & 31) * 255 / 31, p[0][1] = ((c0 >> 5) & 63) * 255 / 63, p[0][2] = (c0 & 31) * 255 / 31;
	p[1][0] = ((c1 >> 11) & 31) * 255 / 31, p[1][1] = ((c1 >> 5) & 63) * 255 / 63, p[1][2] = (c1 & 31) * 255 / 31;
	for (c = 0; c < 3; c++)
	{
		if (c0 > c1 || !one_bit)
		{
			p[2][c] = (2 * p[0][c] + p[1][c]) / 3;
			p[3][c] = (p[0][c] + 2 * p[1][c]) / 3;
		}
		else
		{
			p[2][c] = (p[0][c] + p[1][c]) / 2;
			p[3][c] = 0;
		}
	}
	for (i = 0; i < 16; i++)
	{
		long const *q = p[(bits >> (2 * i)) & 3];

		out[i][0] = (unsigned char)q[0];
		out[i][1] = (unsigned char)q[1];
		out[i][2] = (unsigned char)q[2];
		out[i][3] = 255;
	}
}

/* a DXT5 alpha block */
H3_ALIGN static void dxt_alpha(unsigned char const *b, unsigned char out[16][4])
{
	unsigned long long bits = 0;
	long a[8];
	int i;

	for (i = 0; i < 6; i++)
		bits |= (unsigned long long)b[2 + i] << (8 * i);
	a[0] = b[0], a[1] = b[1];
	if (a[0] > a[1])
	{
		for (i = 2; i < 8; i++)
			a[i] = ((8 - i) * a[0] + (i - 1) * a[1]) / 7;
	}
	else
	{
		for (i = 2; i < 6; i++)
			a[i] = ((6 - i) * a[0] + (i - 1) * a[1]) / 5;
		a[6] = 0, a[7] = 255;
	}
	for (i = 0; i < 16; i++)
		out[i][3] = (unsigned char)a[(bits >> (3 * i)) & 7];
}

/* a DXT level as RGBA (malloc's; NULL if the format is another) */
H3_ALIGN static unsigned char *dxt_rgba(unsigned char const *data, unsigned long size, unsigned long w, unsigned long h,
	unsigned short format)
{
	unsigned long bw = (w + 3) / 4, bh = (h + 3) / 4, block = format == 14 ? 8 : 16, x, y;
	unsigned char *out;

	if (mip_bytes(format, w, h) == 0 || mip_bytes(format, w, h) > size || !(out = malloc(w * h * 4)))
		return NULL;
	for (y = 0; y < bh; y++)
	{
		for (x = 0; x < bw; x++)
		{
			unsigned char const *b = data + block * (y * bw + x);
			unsigned char texels[16][4];
			unsigned long i;

			dxt_block(block == 8 ? b : b + 8, block == 8, texels);
			if (format == 16)
				dxt_alpha(b, texels);
			for (i = 0; i < 16; i++)
			{
				unsigned long px = x * 4 + (i & 3), py = y * 4 + (i >> 2);

				if (px < w && py < h)
					memcpy(out + 4 * (py * w + px), texels[i], 4);
			}
		}
	}
	return out;
}

H3_ALIGN static unsigned long morton(unsigned long x, unsigned long y)
{
	unsigned long out = 0, bit;

	for (bit = 0; bit < 12; bit++)
		out |= ((x >> bit) & 1) << (2 * bit) | ((y >> bit) & 1) << (2 * bit + 1);
	return out;
}

/* a render method's texture of name: its bitmap tag, NONE */
H3_ALIGN static long method_texture(struct h3_cache *cache, long method_tag, char const *name)
{
	struct h3_cache_tag method, template_info;
	long count, name_count, texture_count, i;
	unsigned long postprocess, names, textures;
	long template_tag;

	if (!h3_cache_tag_get(cache, method_tag, &method) ||
		!h3_cache_block(cache, method.address + 0x28, 0x8C, &count, &postprocess) || count < 1)
	{
		return NONE;
	}
	template_tag = h3_cache_reference(cache, postprocess);
	if (!h3_cache_tag_get(cache, template_tag, &template_info) ||
		!h3_cache_block(cache, template_info.address + 0x6C, 4, &name_count, &names) ||
		!h3_cache_block(cache, postprocess + 0x10, 0x1C, &texture_count, &textures))
	{
		return NONE;
	}
	for (i = 0; i < name_count && i < texture_count; i++)
	{
		if (!strcmp(h3_cache_string(cache, h3_cache_read32(cache, names + 4 * i)), name))
		{
			unsigned char const *texture = h3_cache_at(cache, textures + 0x1C * i, 0x1C);

			return texture ? h3_cache_tag_from_datum(cache, read32(texture + 0xC)) : NONE;
		}
	}
	return NONE;
}

/* the permutation of a region a look names, else "base" */
H3_ALIGN static void look_permutation(char const *look, char const *region, char *out, unsigned long size)
{
	char const *at = look;
	unsigned long length = (unsigned long)strlen(region);

	snprintf(out, size, "base");
	while (at && *at)
	{
		char const *comma = strchr(at, ',');
		unsigned long item = comma ? (unsigned long)(comma - at) : (unsigned long)strlen(at);

		if (item > length + 1 && at[length] == '=' && !strncmp(at, region, length) && item - length - 1 < size)
		{
			memcpy(out, at + length + 1, item - length - 1);
			out[item - length - 1] = 0;
		}
		at = comma ? comma + 1 : NULL;
	}
}

H3_ALIGN static struct h3_cache *spartan_cache(char *why, long why_size, char *directory, unsigned long directory_size)
{
	static char const *const maps[] = H3_SPARTAN_MAPS;
	unsigned long i;

	if (!h3_spartan_maps_directory(directory, directory_size))
	{
		why_set(why, why_size, "no Halo 3 maps in the content folder%s", NULL);
		return NULL;
	}
	for (i = 0; i < sizeof(maps) / sizeof(maps[0]); i++)
	{
		struct h3_cache *cache = h3_cache_open(directory, maps[i], why, why_size);

		if (cache && h3_cache_find_tag(cache, 'mode', SPARTAN_MODE_TAG) != NONE)
			return cache;
		if (cache)
			h3_cache_close(cache);
	}
	why_set(why, why_size, "no multiplayer map of Halo 3 holds the Spartan%s", NULL);
	return NULL;
}

/* the geometry resource's mesh buffers wanted (the mesh's first vertex buffer
and its index buffer) */
H3_ALIGN static boolean buffer_find(struct h3_resource const *r, short vertex_buffer, short index_buffer, struct buffer_wanted *b)
{
	unsigned long kind, at, definition, data;

	memset(b, 0, sizeof(*b));
	if (vertex_buffer < 0 || (unsigned long)vertex_buffer >= h3_resource_read32(r, r->root + 0x18) ||
		index_buffer < 0 || (unsigned long)index_buffer >= h3_resource_read32(r, r->root + 0x24))
	{
		return FALSE;
	}
	if (!h3_resource_pointer(r, r->root + 0x1C, &kind, &at) || kind != 2 ||
		!h3_resource_pointer(r, at + 12 * (unsigned long)vertex_buffer, &kind, &definition) || kind != 2 ||
		!h3_resource_pointer(r, definition + 0x14, &kind, &data) || kind != 4)
	{
		return FALSE;
	}
	b->vertex_count = (long)h3_resource_read32(r, definition);
	b->declaration = (short)(h3_resource_read32(r, definition + 4) & 0xFFFF);
	b->stride = (short)(h3_resource_read32(r, definition + 4) >> 16);
	b->vertex_size = h3_resource_read32(r, definition + 8);
	b->vertex_offset = data;
	if (!h3_resource_pointer(r, r->root + 0x28, &kind, &at) || kind != 2 ||
		!h3_resource_pointer(r, at + 12 * (unsigned long)index_buffer, &kind, &definition) || kind != 2 ||
		!h3_resource_pointer(r, definition + 0x10, &kind, &data) || kind != 4)
	{
		return FALSE;
	}
	b->index_size = h3_resource_read32(r, definition + 4);
	b->index_offset = data;
	return b->vertex_count > 0 && b->vertex_count <= 0xFFFF && (b->stride == 36 || b->stride == 44) &&
		(unsigned long)b->vertex_count * (unsigned long)b->stride <= b->vertex_size &&
		b->vertex_offset <= r->size[0] && b->vertex_size <= r->size[0] - b->vertex_offset &&
		b->index_offset <= r->size[0] && b->index_size <= r->size[0] - b->index_offset;
}

/* a bitmap's requests: what it takes */
H3_ALIGN static boolean image_plan(struct h3_cache *cache, long tag, unsigned long limit, struct image_wanted *image,
	struct h3_page_request *requests, long *request_count, long *resource_kept, struct h3_resource *resources, long maximum)
{
	struct h3_cache_tag t;
	long count, resources_count, level = 0;
	unsigned long images, resource_list, opt_size, req_size, skip = 0, chain = 0, w, h;
	unsigned char data[0x30];
	struct h3_resource *r;
	long m;

	(void)maximum;
	memset(image, 0, sizeof(*image));
	image->tag = tag;
	if (!h3_cache_tag_get(cache, tag, &t) || t.group_tag != 'bitm' ||
		!h3_cache_block(cache, t.address + 0x60, 0x30, &count, &images) || count < 1 ||
		!h3_cache_read(cache, images, 0x30, data) ||
		!h3_cache_block(cache, t.address + 0x8C, 8, &resources_count, &resource_list) || resources_count < 1)
	{
		return FALSE;
	}
	image->width = (unsigned short)read16(data + 4);
	image->height = (unsigned short)read16(data + 6);
	image->format = (unsigned short)read16(data + 0xC);
	image->levels = (unsigned short)(1 + data[0x14]);
	if (!mip_bytes(image->format, 4, 4) || image->width < 1 || image->height < 1 || image->width > 4096 || image->height > 4096)
		return FALSE;
	r = &resources[*resource_kept];
	if (!h3_cache_resource_get(cache, (long)(h3_cache_read32(cache, resource_list) & 0xFFFF), r))
		return FALSE;
	(*resource_kept)++;
	req_size = h3_resource_read32(r, 0);
	opt_size = h3_resource_read32(r, 0x14);
	while (level + 1 < image->levels && ((unsigned long)image->width >> level > limit || (unsigned long)image->height >> level > limit))
		level++;
	image->level = (short)level;
	w = image->width;
	h = image->height;
	/* (the top level in the optional page, when it has one) */
	if (level == 0 && r->page[1] != NONE && opt_size >= mip_bytes(image->format, w, h) && mip_bytes(image->format, w, h) <= r->size[1])
	{
		image->top_size = mip_bytes(image->format, w, h);
		image->top = malloc(image->top_size);
		if (!image->top)
			return FALSE;
		requests[*request_count].page = r->page[1];
		requests[*request_count].offset = r->offset[1];
		requests[*request_count].size = image->top_size;
		requests[*request_count].out = image->top;
		(*request_count)++;
	}
	else if (r->page[1] != NONE && opt_size > 0)
	{
		skip = 0;   /* (the required page starts at level 1) */
		level = level > 1 ? level : 1;
		for (m = 1; m < level; m++)
			skip += mip_bytes(image->format, w >> m, h >> m);
	}
	else
	{
		for (m = 0; m < level; m++)
			skip += mip_bytes(image->format, w >> m, h >> m);
	}
	/* (the chain, down to 4 a side) */
	for (m = image->top ? 1 : level; m < image->levels && (w >> m) >= 4 && (h >> m) >= 4; m++)
		chain += mip_bytes(image->format, w >> m, h >> m);
	if (!image->top && chain == 0)
		chain = mip_bytes(image->format, w >> level, h >> level);
	if (r->page[0] == NONE || skip + chain > req_size || skip + chain > r->size[0])
		chain = 0;
	if (chain)
	{
		image->chain_size = chain;
		image->chain = malloc(chain);
		if (!image->chain)
			return FALSE;
		requests[*request_count].page = r->page[0];
		requests[*request_count].offset = r->offset[0] + skip;
		requests[*request_count].size = chain;
		requests[*request_count].out = image->chain;
		(*request_count)++;
	}
	return image->top || image->chain;
}

H3_ALIGN static void image_free(struct image_wanted *image)
{
	free(image->top);
	free(image->chain);
	image->top = image->chain = NULL;
}

/* an image's first kept level as RGBA */
H3_ALIGN static unsigned char *image_rgba(struct image_wanted const *image, unsigned long *w, unsigned long *h)
{
	*w = (unsigned long)image->width >> image->level;
	*h = (unsigned long)image->height >> image->level;
	return image->top ? dxt_rgba(image->top, image->top_size, *w, *h, image->format) :
		image->chain ? dxt_rgba(image->chain, image->chain_size, *w, *h, image->format) : NULL;
}

/* its multipurpose map: red specular (the base map's alpha), green self
illumination (none), blue the primary colour's mask, alpha the secondary's:
A4R4G4B4, swizzled */
H3_ALIGN static boolean multipurpose_make(struct h3_spartan *spartan, char const *name, struct image_wanted const *base,
	struct image_wanted const *cc, short *made)
{
	unsigned long bw, bh, cw, ch, x, y, side = MULTIPURPOSE_SIDE;
	unsigned char *b = image_rgba(base, &bw, &bh), *c = image_rgba(cc, &cw, &ch), *out = malloc(side * side * 2);
	struct h3_spartan_bitmap *bitmap;

	if (!b || !c || !out || spartan->bitmap_count >= H3_SPARTAN_MAXIMUM_BITMAPS)
	{
		free(b);
		free(c);
		free(out);
		return FALSE;
	}
	for (y = 0; y < side; y++)
	{
		for (x = 0; x < side; x++)
		{
			unsigned char const *t = c + 4 * ((y * ch / side) * cw + x * cw / side);
			unsigned long specular = b[4 * ((y * bh / side) * bw + x * bw / side) + 3] >> 4;
			/* (blue the colour change, the secondary colour's mask with the
			primary's: a profile has the one colour here - the shoulders and
			stripes in it too, not left white) */
			unsigned long red = t[0] >> 4, green = t[1] >> 4;
			unsigned long pixel = (green << 12) | (specular << 8) | (red > green ? red : green);
			unsigned long at = 2 * morton(x, y);

			out[at] = (unsigned char)pixel;
			out[at + 1] = (unsigned char)(pixel >> 8);
		}
	}
	free(b);
	free(c);
	bitmap = &spartan->bitmaps[spartan->bitmap_count];
	snprintf(bitmap->name, sizeof(bitmap->name), "%s multipurpose", name);
	bitmap->width = bitmap->height = (unsigned short)side;
	bitmap->format = H3_SPARTAN_FORMAT_A4R4G4B4;
	bitmap->mipmaps = 0;
	bitmap->pixels = out;
	bitmap->size = side * side * 2;
	*made = spartan->bitmap_count++;
	return TRUE;
}

/* the kept levels one after another, a bitmap of the Spartan: its index */
H3_ALIGN static short base_bitmap_make(struct h3_spartan *spartan, struct image_wanted const *image, char const *name)
{
	struct h3_spartan_bitmap *bitmap;
	unsigned long size = image->top_size + image->chain_size;
	long m;

	if (spartan->bitmap_count >= H3_SPARTAN_MAXIMUM_BITMAPS || !size)
		return NONE;
	bitmap = &spartan->bitmaps[spartan->bitmap_count];
	bitmap->pixels = malloc(size);
	if (!bitmap->pixels)
		return NONE;
	if (image->top)
		memcpy(bitmap->pixels, image->top, image->top_size);
	if (image->chain)
		memcpy(bitmap->pixels + image->top_size, image->chain, image->chain_size);
	snprintf(bitmap->name, sizeof(bitmap->name), "%s", name);
	bitmap->width = (unsigned short)(image->width >> image->level);
	bitmap->height = (unsigned short)(image->height >> image->level);
	bitmap->format = image->format;
	bitmap->size = size;
	bitmap->mipmaps = 0;
	{
		unsigned long used = mip_bytes(image->format, bitmap->width, bitmap->height);

		for (m = 1; used < size; m++)
		{
			used += mip_bytes(image->format, (unsigned long)bitmap->width >> m, (unsigned long)bitmap->height >> m);
			bitmap->mipmaps = (unsigned short)m;
		}
	}
	return spartan->bitmap_count++;
}

/* a material of the Spartan's by its render method; NONE: not drawn (a decal,
the first person arms' suit) */
H3_ALIGN static short material_for(struct h3_cache *cache, struct h3_spartan *spartan, long method, long *methods,
	long *base_tags, long *cc_tags)
{
	struct h3_cache_tag t;
	char const *path;
	char const *name;
	short i;

	for (i = 0; i < spartan->material_count; i++)
	{
		if (methods[i] == method)
			return i;
	}
	if (!h3_cache_tag_get(cache, method, &t) || t.group_tag != 'rmsh' || spartan->material_count >= H3_SPARTAN_MAXIMUM_MATERIALS)
		return NONE;
	path = h3_cache_tag_name(cache, method);
	name = strrchr(path, '\\');
	name = name ? name + 1 : path;
	if (strstr(name, "_fp"))
		return NONE;
	i = spartan->material_count++;
	methods[i] = method;
	snprintf(spartan->materials[i].name, sizeof(spartan->materials[i].name), "%s", name);
	spartan->materials[i].base_bitmap = spartan->materials[i].multipurpose_bitmap = NONE;
	base_tags[i] = method_texture(cache, method, "base_map");
	cc_tags[i] = method_texture(cache, method, "change_color_map");
	spartan->materials[i].change_colour = cc_tags[i] != NONE;
	if (base_tags[i] == NONE)
	{
		spartan->material_count--;
		return NONE;
	}
	return i;
}

/* a mesh's triangles added to the Spartan's parts by material */
H3_ALIGN static boolean mesh_add(struct h3_spartan *spartan, struct buffer_wanted const *b, float const *bounds, short rigid,
	struct node_map const *maps, short map_count, struct h3_cache *cache, unsigned long parts, long part_count,
	short const *material_of)
{
	struct h3_spartan_vertex *converted = malloc((unsigned long)b->vertex_count * sizeof(*converted));
	long *remap = malloc((unsigned long)b->vertex_count * sizeof(long));
	unsigned short const *strip = (unsigned short const *)b->indices;
	long strip_count = (long)(b->index_size / 2), v, p;

	if (!converted || !remap)
	{
		free(converted);
		free(remap);
		return FALSE;
	}
	for (v = 0; v < b->vertex_count; v++)
	{
		unsigned char const *in = b->vertices + (unsigned long)b->stride * (unsigned long)v;
		struct h3_spartan_vertex *o = &converted[v];
		float position[3], normal[3], tangent[3], binormal[3], moved[3] = { 0, 0, 0 }, n[3] = { 0, 0, 0 }, t[3] = { 0, 0, 0 }, bn[3] = { 0, 0, 0 };
		float weights[4] = { 1, 0, 0, 0 };
		int nodes[4] = { rigid, 0, 0, 0 }, count = 1, k, c;
		float best = 0.0f, second = 0.0f;
		short target_best = 0, target_second = 0;
		float target_weight[H3_SPARTAN_MAXIMUM_NODES];
		short touched[4];
		int touched_count = 0;

		for (k = 0; k < 3; k++)
		{
			position[k] = bounds[2 * k] + (float)(unsigned short)read16(in + 2 * k) / 65535.0f * (bounds[2 * k + 1] - bounds[2 * k]);
			normal[k] = (float)read16(in + 12 + 2 * k) / 32767.0f;
			tangent[k] = (float)read16(in + 20 + 2 * k) / 32767.0f;
			binormal[k] = (float)read16(in + 28 + 2 * k) / 32767.0f;
		}
		for (k = 0; k < 2; k++)
			o->uv[k] = bounds[6 + 2 * k] + (float)(unsigned short)read16(in + 8 + 2 * k) / 65535.0f * (bounds[6 + 2 * k + 1] - bounds[6 + 2 * k]);
		if (b->stride >= 44)
		{
			count = 0;
			for (k = 0; k < 4; k++)
			{
				if (in[40 + k])
				{
					nodes[count] = in[36 + k];
					weights[count] = (float)in[40 + k] / 255.0f;
					count++;
				}
			}
			if (!count)
				count = 1, nodes[0] = in[36], weights[0] = 1.0f;
		}
		memset(target_weight, 0, sizeof(target_weight));
		for (k = 0; k < count; k++)
		{
			struct node_map const *m;
			float r[3];

			if (nodes[k] < 0 || nodes[k] >= map_count)
				nodes[k] = 0;
			m = &maps[nodes[k]];
			rotate(m->rotation, position, r);
			for (c = 0; c < 3; c++)
				moved[c] += weights[k] * (r[c] + m->offset[c]);
			rotate(m->rotation, normal, r);
			for (c = 0; c < 3; c++)
				n[c] += weights[k] * r[c];
			rotate(m->rotation, tangent, r);
			for (c = 0; c < 3; c++)
				t[c] += weights[k] * r[c];
			rotate(m->rotation, binormal, r);
			for (c = 0; c < 3; c++)
				bn[c] += weights[k] * r[c];
			if (target_weight[m->target] == 0.0f && touched_count < 4)
				touched[touched_count++] = m->target;
			target_weight[m->target] += weights[k];
		}
		{
			float total = 0.0f;

			for (k = 0; k < touched_count; k++)
			{
				float w = target_weight[touched[k]];

				total += w;
				if (w > best)
					second = best, target_second = target_best, best = w, target_best = touched[k];
				else if (w > second)
					second = w, target_second = touched[k];
			}
			(void)total;
		}
		normalize(n);
		normalize(t);
		normalize(bn);
		memcpy(o->position, moved, sizeof(moved));
		memcpy(o->normal, n, sizeof(n));
		memcpy(o->tangent, t, sizeof(t));
		memcpy(o->binormal, bn, sizeof(bn));
		o->nodes[0] = (unsigned char)target_best;
		o->nodes[1] = (unsigned char)(second > 0.0f ? target_second : target_best);
		o->weight = best + second > 0.0f ? best / (best + second) : 1.0f;
		{
			float d = sqrtf(moved[0] * moved[0] + moved[1] * moved[1] + moved[2] * moved[2]);

			if (d > spartan->radius)
				spartan->radius = d;
		}
	}
	for (p = 0; p < part_count; p++)
	{
		unsigned char const *e = h3_cache_at(cache, parts + MODE_PART_SIZE * (unsigned long)p, MODE_PART_SIZE);
		long first, count, k, added = 0, used = 0;
		short material;
		struct h3_spartan_part *part;
		short q;
		unsigned short *triangles;
		struct h3_spartan_vertex *vertices;

		if (!e)
			continue;
		material = material_of[p];
		first = (unsigned short)read16(e + 4);
		count = (unsigned short)read16(e + 6);
		if (material == NONE || first > strip_count || count > strip_count - first || count < 3)
			continue;
		for (q = 0, part = NULL; q < spartan->part_count; q++)
		{
			if (spartan->parts[q].material == material)
				part = &spartan->parts[q];
		}
		if (!part)
		{
			if (spartan->part_count >= H3_SPARTAN_MAXIMUM_MATERIALS)
				continue;
			part = &spartan->parts[spartan->part_count++];
			memset(part, 0, sizeof(*part));
			part->material = material;
		}
		triangles = realloc(part->triangles, ((unsigned long)part->triangle_count + (unsigned long)count) * 3 * sizeof(unsigned short));
		vertices = realloc(part->vertices, ((unsigned long)part->vertex_count + (unsigned long)b->vertex_count) * sizeof(*vertices));
		if (!triangles || !vertices)
		{
			free(converted);
			free(remap);
			if (triangles)
				part->triangles = triangles;
			if (vertices)
				part->vertices = vertices;
			return FALSE;
		}
		part->triangles = triangles;
		part->vertices = vertices;
		for (v = 0; v < b->vertex_count; v++)
			remap[v] = NONE;
		for (k = 0; k + 2 < count; k++)
		{
			unsigned short a = strip[first + k], c = strip[first + k + 1], d = strip[first + k + 2];
			unsigned short corners[3];
			int q2;

			if (a == c || c == d || a == d || a >= b->vertex_count || c >= b->vertex_count || d >= b->vertex_count)
				continue;
			corners[0] = a;
			corners[1] = k & 1 ? d : c;
			corners[2] = k & 1 ? c : d;
			for (q2 = 0; q2 < 3; q2++)
			{
				if (remap[corners[q2]] == NONE)
				{
					if (part->vertex_count + used >= 0xFFFF)
					{
						free(converted);
						free(remap);
						return FALSE;
					}
					remap[corners[q2]] = part->vertex_count + used;
					part->vertices[part->vertex_count + used] = converted[corners[q2]];
					used++;
				}
				part->triangles[3 * (part->triangle_count + added) + q2] = (unsigned short)remap[corners[q2]];
			}
			added++;
		}
		part->vertex_count += used;
		part->triangle_count += added;
		spartan->triangles += added;
		spartan->vertices += used;
	}
	free(converted);
	free(remap);
	return TRUE;
}

/* ---------- public code */

H3_ALIGN boolean h3_spartan_maps_directory(char *out, unsigned long out_size)
{
	/* (the content folder as the game names it: the port's fopen knows it) */
	if (!platform_mcc_root(NULL, 0))
		return FALSE;
	return snprintf(out, out_size, "d:\\mcc\\halo3\\maps\\") < (int)out_size;
}

H3_ALIGN boolean h3_spartan_offered(void)
{
#ifdef HALO_VITA
	return FALSE;
#else
	static int offered = -1;

	if (offered < 0)
	{
		char const *setting = getenv("HALO_H3_MODELS");
		char directory[1100], path[1200];
		FILE *file;

		offered = 0;
		if (!(setting && !strcmp(setting, "0")) && h3_spartan_maps_directory(directory, sizeof(directory)))
		{
			snprintf(path, sizeof(path), "%sshared.map", directory);
			file = fopen(path, "rb");
			if (file)
			{
				unsigned long i;
				static char const *const maps[] = H3_SPARTAN_MAPS;

				fclose(file);
				for (i = 0; i < sizeof(maps) / sizeof(maps[0]) && !offered; i++)
				{
					snprintf(path, sizeof(path), "%s%s.map", directory, maps[i]);
					file = fopen(path, "rb");
					if (file)
					{
						fclose(file);
						offered = 1;
					}
				}
			}
		}
		platform_log("h3 spartan: %s", offered ? "offered (the content folder has Halo 3's maps)" : "not offered");
	}
	return offered ? TRUE : FALSE;
#endif
}

H3_ALIGN struct h3_spartan *h3_spartan_read(struct h3_spartan_skeleton const *skeleton, char const *look, char *why, long why_size)
{
	char directory[1100];
	struct h3_cache *cache = spartan_cache(why, why_size, directory, sizeof(directory));
	struct h3_spartan *spartan = NULL;
	struct h3_resource geometry;
	struct h3_resource *image_resources = NULL;
	long image_resource_count = 0;
	struct h3_cache_tag mode;
	struct node_map maps[MAXIMUM_H3_NODES];
	struct buffer_wanted buffers[MAXIMUM_MESHES];
	unsigned long mesh_addresses[MAXIMUM_MESHES], meshes = 0, nodes = 0, regions = 0, materials = 0, compression = 0;
	long mesh_count = 0, node_count = 0, region_count = 0, material_count = 0, compression_count = 0;
	struct h3_page_request *requests = NULL;
	long request_count = 0;
	struct image_wanted *images = NULL;
	long methods[H3_SPARTAN_MAXIMUM_MATERIALS], base_tags[H3_SPARTAN_MAXIMUM_MATERIALS], cc_tags[H3_SPARTAN_MAXIMUM_MATERIALS];
	short base_image[H3_SPARTAN_MAXIMUM_MATERIALS], cc_image[H3_SPARTAN_MAXIMUM_MATERIALS];
	short *part_materials[MAXIMUM_MESHES];
	long image_count = 0;
	float bounds[10];
	long tag, i, j, wanted = 0;
	boolean ok = FALSE;
	char log_look[256] = "";
	int log_length = 0;

	memset(&geometry, 0, sizeof(geometry));
	memset(buffers, 0, sizeof(buffers));
	memset(part_materials, 0, sizeof(part_materials));
	if (!cache)
		return NULL;
	tag = h3_cache_find_tag(cache, 'mode', SPARTAN_MODE_TAG);
	if (tag == NONE || !h3_cache_tag_get(cache, tag, &mode) ||
		!h3_cache_block(cache, mode.address + MODE_NODES, MODE_NODE_SIZE, &node_count, &nodes) || node_count < 1 || node_count > MAXIMUM_H3_NODES ||
		!h3_cache_block(cache, mode.address + MODE_REGIONS, MODE_REGION_SIZE, &region_count, &regions) || region_count < 1 ||
		!h3_cache_block(cache, mode.address + MODE_MATERIALS, MODE_MATERIAL_SIZE, &material_count, &materials) ||
		!h3_cache_block(cache, mode.address + MODE_MESHES, MODE_MESH_SIZE, &mesh_count, &meshes) ||
		!h3_cache_block(cache, mode.address + MODE_COMPRESSION, MODE_COMPRESSION_SIZE, &compression_count, &compression) || compression_count < 1 ||
		!h3_cache_read(cache, compression + 4, sizeof(bounds), bounds))
	{
		why_set(why, why_size, "Halo 3's Spartan's model is not as expected%s", NULL);
		goto done;
	}
	spartan = malloc(sizeof(*spartan));
	requests = malloc(MAXIMUM_REQUESTS * sizeof(*requests));
	images = malloc(H3_SPARTAN_MAXIMUM_BITMAPS * sizeof(*images));
	image_resources = malloc(H3_SPARTAN_MAXIMUM_BITMAPS * sizeof(*image_resources));
	if (!spartan || !requests || !images || !image_resources)
	{
		why_set(why, why_size, "out of memory%s", NULL);
		goto done;
	}
	memset(spartan, 0, sizeof(*spartan));
	memset(requests, 0, MAXIMUM_REQUESTS * sizeof(*requests));
	memset(images, 0, H3_SPARTAN_MAXIMUM_BITMAPS * sizeof(*images));
	/* the nodes rebound: by name, else the nearest ancestor the skeleton has */
	for (i = 0; i < node_count; i++)
	{
		unsigned char node[MODE_NODE_SIZE];
		char key[40], other[40];
		char const *name;
		float inverse[13];
		short target = NONE;
		short s, parent;
		long up = i;
		short walked = 0;

		do
		{
			if (!h3_cache_read(cache, nodes + MODE_NODE_SIZE * (unsigned long)up, MODE_NODE_SIZE, node))
				goto done;
			name = h3_cache_string(cache, read32(node));
			parent = read16(node + 4);
			node_key(name, key, sizeof(key));
			for (s = 0; s < skeleton->node_count; s++)
			{
				node_key(skeleton->names[s], other, sizeof(other));
				if (!strcmp(key, other))
					target = s;
			}
			up = parent;
			walked++;
		} while (target == NONE && up >= 0 && up < node_count && walked < 32);
		if (target == NONE)
			target = 0;
		/* (the node's own inverse: its rotation about its own bind) */
		if (!h3_cache_read(cache, nodes + MODE_NODE_SIZE * (unsigned long)i + 0x28, sizeof(inverse), inverse))
			goto done;
		/* (a finger on the hand: moved as the hand moves) */
		{
			float hand[13];
			long source = i;
			short steps;

			for (steps = 0; steps < 32; steps++)
			{
				unsigned char walk[MODE_NODE_SIZE];

				if (!h3_cache_read(cache, nodes + MODE_NODE_SIZE * (unsigned long)source, MODE_NODE_SIZE, walk))
					goto done;
				node_key(h3_cache_string(cache, read32(walk)), key, sizeof(key));
				node_key(skeleton->names[target], other, sizeof(other));
				if (!strcmp(key, other))
				{
					memcpy(hand, walk + 0x28, sizeof(hand));
					{
						int f;

						for (f = 0; f < 13; f++)
							inverse[f] = readf(&hand[f]);
					}
					break;
				}
				source = read16(walk + 4);
				if (source < 0 || source >= node_count)
					break;
			}
		}
		if (getenv("HALO_H3_DEBUG"))
		{
			unsigned char own[MODE_NODE_SIZE];

			if (h3_cache_read(cache, nodes + MODE_NODE_SIZE * (unsigned long)i, MODE_NODE_SIZE, own))
				platform_log("h3 spartan: node %s: %s", h3_cache_string(cache, read32(own)), skeleton->names[target]);
		}
		node_map_make(inverse, skeleton->inverse[target], target, &maps[i]);
	}
	/* the meshes of the look */
	for (i = 0; i < region_count; i++)
	{
		unsigned long region = regions + MODE_REGION_SIZE * (unsigned long)i, permutations;
		long permutation_count, chosen = NONE;
		char name[48], wanted_name[48];

		snprintf(name, sizeof(name), "%s", h3_cache_string(cache, h3_cache_read32(cache, region)));
		look_permutation(look, name, wanted_name, sizeof(wanted_name));
		if (!h3_cache_block(cache, region + 4, MODE_PERMUTATION_SIZE, &permutation_count, &permutations))
			continue;
		for (j = 0; j < permutation_count; j++)
		{
			if (!strcmp(h3_cache_string(cache, h3_cache_read32(cache, permutations + MODE_PERMUTATION_SIZE * (unsigned long)j)), wanted_name))
				chosen = j;
		}
		if (chosen == NONE)
		{
			platform_log("h3 spartan: region %s has no permutation %s", name, wanted_name);
			continue;
		}
		{
			unsigned char const *p = h3_cache_at(cache, permutations + MODE_PERMUTATION_SIZE * (unsigned long)chosen, MODE_PERMUTATION_SIZE);
			short first = p ? read16(p + 4) : NONE, count = p ? read16(p + 6) : 0;

			log_length += snprintf(log_look + log_length, sizeof(log_look) - (size_t)log_length, "%s=%s ", name, wanted_name);
			if (log_length >= (int)sizeof(log_look) - 1)
				log_length = (int)sizeof(log_look) - 1;
			for (j = 0; first >= 0 && j < count && wanted < MAXIMUM_MESHES; j++)
			{
				if (first + j < mesh_count)
					mesh_addresses[wanted++] = meshes + MODE_MESH_SIZE * (unsigned long)(first + j);
			}
		}
	}
	platform_log("h3 spartan: %s: %s(%ld meshes)", h3_cache_name(cache), log_look, wanted);
	if (!wanted)
	{
		why_set(why, why_size, "the look has no meshes%s", NULL);
		goto done;
	}
	if (!h3_cache_resource_get(cache, (long)(h3_cache_read32(cache, mode.address + MODE_RESOURCE) & 0xFFFF), &geometry))
	{
		why_set(why, why_size, "the Spartan's geometry resource cannot be read%s", NULL);
		goto done;
	}
	for (i = 0; i < wanted; i++)
	{
		unsigned char mesh[MODE_MESH_SIZE];
		long part_count;
		unsigned long parts;

		if (!h3_cache_read(cache, mesh_addresses[i], MODE_MESH_SIZE, mesh) ||
			!h3_cache_block(cache, mesh_addresses[i], MODE_PART_SIZE, &part_count, &parts) ||
			!buffer_find(&geometry, read16(mesh + 0x18), read16(mesh + 0x28), &buffers[i]))
		{
			why_set(why, why_size, "a mesh of the Spartan cannot be read%s", NULL);
			goto done;
		}
		buffers[i].vertices = malloc(buffers[i].vertex_size);
		buffers[i].indices = malloc(buffers[i].index_size);
		part_materials[i] = malloc(sizeof(short) * (unsigned long)(part_count + 1));
		if (!buffers[i].vertices || !buffers[i].indices || !part_materials[i])
			goto done;
		requests[request_count].page = geometry.page[0];
		requests[request_count].offset = geometry.offset[0] + buffers[i].vertex_offset;
		requests[request_count].size = buffers[i].vertex_size;
		requests[request_count].out = buffers[i].vertices;
		request_count++;
		requests[request_count].page = geometry.page[0];
		requests[request_count].offset = geometry.offset[0] + buffers[i].index_offset;
		requests[request_count].size = buffers[i].index_size;
		requests[request_count].out = buffers[i].indices;
		request_count++;
		/* its parts' materials, and each new material's bitmaps wanted */
		for (j = 0; j < part_count; j++)
		{
			unsigned char const *p = h3_cache_at(cache, parts + MODE_PART_SIZE * (unsigned long)j, MODE_PART_SIZE);
			short material = p ? read16(p) : NONE;
			long method = NONE;
			short before = spartan->material_count;

			if (material >= 0 && material < material_count)
				method = h3_cache_reference(cache, materials + MODE_MATERIAL_SIZE * (unsigned long)material);
			part_materials[i][j] = method != NONE ? material_for(cache, spartan, method, methods, base_tags, cc_tags) : NONE;
			if (spartan->material_count > before)
			{
				short m = before;
				long k;

				base_image[m] = cc_image[m] = NONE;
				for (k = 0; k < image_count; k++)
				{
					if (images[k].tag == base_tags[m])
						base_image[m] = (short)k;
					if (cc_tags[m] != NONE && images[k].tag == cc_tags[m])
						cc_image[m] = (short)k;
				}
				if (base_image[m] == NONE)
				{
					if (image_plan(cache, base_tags[m], MAXIMUM_BASE_SIDE, &images[image_count], requests, &request_count,
						&image_resource_count, image_resources, H3_SPARTAN_MAXIMUM_BITMAPS))
					{
						base_image[m] = (short)image_count++;
					}
				}
				if (cc_tags[m] != NONE && cc_image[m] == NONE)
				{
					if (image_plan(cache, cc_tags[m], MAXIMUM_BASE_SIDE, &images[image_count], requests, &request_count,
						&image_resource_count, image_resources, H3_SPARTAN_MAXIMUM_BITMAPS))
					{
						cc_image[m] = (short)image_count++;
					}
				}
			}
		}
	}
	if (!h3_cache_pages_read(cache, requests, request_count, why, why_size))
		goto done;
	for (i = 0; i < request_count; i++)
		spartan->source_bytes += requests[i].size;
	for (i = 0; i < wanted; i++)
	{
		long part_count;
		unsigned long parts;
		unsigned char mesh[MODE_MESH_SIZE];

		if (!h3_cache_read(cache, mesh_addresses[i], MODE_MESH_SIZE, mesh) ||
			!h3_cache_block(cache, mesh_addresses[i], MODE_PART_SIZE, &part_count, &parts) ||
			!mesh_add(spartan, &buffers[i], bounds, (short)(signed char)mesh[0x2D], maps, (short)node_count, cache, parts, part_count, part_materials[i]))
		{
			why_set(why, why_size, "a mesh of the Spartan cannot be made%s", NULL);
			goto done;
		}
	}
	/* the bitmaps */
	{
		short made_base[H3_SPARTAN_MAXIMUM_BITMAPS];

		for (i = 0; i < image_count; i++)
			made_base[i] = NONE;
		for (i = 0; i < spartan->material_count; i++)
		{
			struct h3_spartan_material *m = &spartan->materials[i];

			if (base_image[i] == NONE)
				continue;
			if (made_base[base_image[i]] == NONE)
			{
				char const *path = h3_cache_tag_name(cache, images[base_image[i]].tag);
				char const *name = strrchr(path, '\\');

				made_base[base_image[i]] = base_bitmap_make(spartan, &images[base_image[i]], name ? name + 1 : path);
			}
			m->base_bitmap = made_base[base_image[i]];
			if (cc_image[i] != NONE)
				multipurpose_make(spartan, m->name, &images[base_image[i]], &images[cc_image[i]], &m->multipurpose_bitmap);
			m->change_colour = m->multipurpose_bitmap != NONE;
			platform_log("h3 spartan: material %s: base %d multipurpose %d", m->name, m->base_bitmap, m->multipurpose_bitmap);
		}
	}
	ok = TRUE;
	platform_log("h3 spartan: %ld triangles, %ld vertices, %d materials, %d bitmaps, %lu KB read", spartan->triangles,
		spartan->vertices, spartan->material_count, spartan->bitmap_count, spartan->source_bytes / 1024);

done:
	if (!ok && why && why_size > 0 && !why[0])
		why_set(why, why_size, "Halo 3's Spartan cannot be read%s", NULL);
	for (i = 0; i < MAXIMUM_MESHES; i++)
	{
		free(buffers[i].vertices);
		free(buffers[i].indices);
		free(part_materials[i]);
	}
	for (i = 0; i < image_count; i++)
		image_free(&images[i]);
	for (i = 0; i < image_resource_count; i++)
		h3_resource_free(&image_resources[i]);
	free(image_resources);
	free(images);
	free(requests);
	h3_resource_free(&geometry);
	h3_cache_close(cache);
	if (!ok && spartan)
	{
		h3_spartan_free(spartan);
		spartan = NULL;
	}
	return spartan;
}

H3_ALIGN void h3_spartan_free(struct h3_spartan *spartan)
{
	short i;

	if (!spartan)
		return;
	for (i = 0; i < spartan->part_count; i++)
	{
		free(spartan->parts[i].vertices);
		free(spartan->parts[i].triangles);
	}
	for (i = 0; i < spartan->bitmap_count; i++)
		free(spartan->bitmaps[i].pixels);
	free(spartan);
}

H3_ALIGN void h3_spartan_log_permutations(void)
{
	char directory[1100], why[H3_SPARTAN_WHY_SIZE];
	struct h3_cache *cache = spartan_cache(why, sizeof(why), directory, sizeof(directory));
	struct h3_cache_tag mode;
	long region_count, i, j, count;
	unsigned long regions, permutations;

	if (!cache)
	{
		platform_log("h3 spartan: %s", why);
		return;
	}
	if (h3_cache_tag_get(cache, h3_cache_find_tag(cache, 'mode', SPARTAN_MODE_TAG), &mode) &&
		h3_cache_block(cache, mode.address + MODE_REGIONS, MODE_REGION_SIZE, &region_count, &regions))
	{
		for (i = 0; i < region_count; i++)
		{
			unsigned long region = regions + MODE_REGION_SIZE * (unsigned long)i;

			if (!h3_cache_block(cache, region + 4, MODE_PERMUTATION_SIZE, &count, &permutations))
				continue;
			for (j = 0; j < count; j++)
			{
				platform_log("h3 spartan: %s: %s", h3_cache_string(cache, h3_cache_read32(cache, region)),
					h3_cache_string(cache, h3_cache_read32(cache, permutations + MODE_PERMUTATION_SIZE * (unsigned long)j)));
			}
		}
	}
	h3_cache_close(cache);
}
