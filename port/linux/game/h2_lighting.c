/*
H2_LIGHTING.C

Halo 2's lighting on a converted Halo 2 level (h2_lighting.h).
*/

/* ---------- headers */

#include "cseries.h"
#include "h2_lighting.h"
#include "h2_cache.h"
#include "scenario/scenario.h"
#include "tag_files/tag_files.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* (the C library's allocator, as h2_level.c's: what this file allocates
h2_level.c frees) */
#undef malloc
#undef free
#undef realloc

void platform_log(char const *format, ...);

/* ---------- globals */

unsigned char halo_blend_alpha_single;

static struct
{
	char level[64];
	unsigned long build_key;
	long scenario_index;      /* the scenario last looked at (NONE: none) */
	boolean overbright;
} h2_lighting_globals = { "", 0, NONE, FALSE };

/* ---------- private code */

static float setting_real(char const *name, float fallback)
{
	char const *value = getenv(name);

	return value && *value ? (float)atof(value) : fallback;
}

/* ---------- public code */

short h2_lighting_tier(void)
{
	char const *setting = getenv("HALO_H2_LIGHTING");

	if (setting && !strcmp(setting, "classic"))
		return _h2_lighting_tier_classic;
	if (setting && !strcmp(setting, "h2"))
		return _h2_lighting_tier_h2;
	/* (the GL renderer's alone keeps the overbright pass's specular mask:
	the Vita's GXM, its null build's and Android's GLES take classic until
	theirs do and are seen) */
#if defined(HALO_VITA) || defined(HALO_GXM_NULL) || defined(HALO_ANDROID)
	return _h2_lighting_tier_classic;
#else
	return _h2_lighting_tier_h2;
#endif
}

unsigned long h2_lighting_build_key(void)
{
	/* (the tier, the atlas's texels, a version of this file's baked
	response; the exposure's own settings are a test's, not keyed. The
	classic tier's 0: the files made before this module still current) */
	if (h2_lighting_tier() == _h2_lighting_tier_classic)
		return 0;
	return 0x4C000000UL | (unsigned long)h2_lighting_atlas_32bit() << 16 | (unsigned long)h2_lighting_tier() << 8 | 3;
}

boolean h2_lighting_atlas_32bit(void)
{
	/* (opt-in: +2 MB a Zanzibar, whose multiplayer map cache - 49,283,072
	bytes - the other Halo 2 branches fill too) */
	return h2_lighting_tier() == _h2_lighting_tier_h2 && getenv("HALO_H2_LIGHTMAP_32BIT") && atoi(getenv("HALO_H2_LIGHTMAP_32BIT"));
}

long h2_lighting_lightmap_shift(void)
{
	/* (half each way in both tiers: Halo 2's pages whole are 3 atlases,
	12 MB at 32 bits - past the multiplayer map cache (49,283,072 bytes)
	on Zanzibar; HALO_H2_LIGHTMAP_SHIFT=0 has them whole where they fit) */
	return 1;
}

boolean h2_lighting_incident_directions(void)
{
	return h2_lighting_tier() == _h2_lighting_tier_h2 && !getenv("HALO_H2_NO_INCIDENT");
}

boolean h2_lighting_encode(float const light[3], unsigned char out[3])
{
	static int constant = -2;
	static float knee[2] = { -2.0f, 1.0f };
	float exposure, gamma, saturation, grey, value[3];
	int k;

	if (h2_lighting_tier() != _h2_lighting_tier_h2)
		return FALSE;
	if (constant == -2)
		constant = getenv("HALO_H2_LIGHTMAP_CONSTANT") ? atoi(getenv("HALO_H2_LIGHTMAP_CONSTANT")) : -1;
	if (constant >= 0)
	{
		out[0] = out[1] = out[2] = (unsigned char)(constant > 255 ? 255 : constant);
		return TRUE;
	}
	/* (the texel holds half the light: the texture pass doubles it) */
	exposure = setting_real("HALO_H2_LIGHTMAP_EXPOSURE", 2.0f) * 0.5f;
	if (knee[0] == -2.0f)
	{
		knee[0] = -1.0f;
		if (getenv("HALO_H2_LIGHTMAP_KNEE"))
			sscanf(getenv("HALO_H2_LIGHTMAP_KNEE"), "%f%*[ ,]%f", &knee[0], &knee[1]);
	}
	gamma = setting_real("HALO_H2_LIGHTMAP_GAMMA", 1.0f);
	saturation = setting_real("HALO_H2_LIGHTMAP_SATURATION", 1.0f);
	for (k = 0; k < 3; k++)
		value[k] = powf(light[k] > 0.0f ? light[k] : 0.0f, gamma);
	grey = 0.299f * value[0] + 0.587f * value[1] + 0.114f * value[2];
	for (k = 0; k < 3; k++)
	{
		float v = (grey + (value[k] - grey) * saturation) * exposure;

		/* (a test: HALO_H2_LIGHTMAP_KNEE="k s" - the texel above k
		compressed by s) */
		if (knee[0] >= 0.0f && v > knee[0])
			v = knee[0] + (v - knee[0]) * knee[1];
		if (v < 0.0f)
			v = 0.0f;
		if (v > 1.0f)
			v = 1.0f;
		out[k] = (unsigned char)(v * 255.0f + 0.5f);
	}

	return TRUE;
}

void h2_lighting_level_resolved(char const *name, unsigned long build_key)
{
	snprintf(h2_lighting_globals.level, sizeof(h2_lighting_globals.level), "%s", name ? name : "");
	h2_lighting_globals.build_key = build_key;
	h2_lighting_globals.scenario_index = NONE;
}

boolean h2_lighting_overbright(void)
{
	if (h2_lighting_globals.scenario_index != global_scenario_index)
	{
		char const *scenario = global_scenario_index != NONE ? tag_get_name(global_scenario_index) : NULL;
		char const *leaf = scenario ? strrchr(scenario, '\\') : NULL;

		h2_lighting_globals.scenario_index = global_scenario_index;
		/* (a converted level's scenario is h2\<name>...: h2_level.c) */
		h2_lighting_globals.overbright = scenario && !strncmp(scenario, "h2\\", 3) && leaf &&
			!strcmp(leaf + 1, h2_lighting_globals.level) &&
			(h2_lighting_globals.build_key >> 8 & 0xFF) == _h2_lighting_tier_h2;
		if (scenario && !strncmp(scenario, "h2\\", 3))
			platform_log("h2 lighting: %s: %s", scenario, h2_lighting_globals.overbright ? "Halo 2 tier (overbright lightmap)" : "classic tier");
	}
	return h2_lighting_globals.overbright;
}

void h2_lighting_object_lightmap_color(float color[3])
{
	if (h2_lighting_overbright())
	{
		color[0] *= 2.0f;
		color[1] *= 2.0f;
		color[2] *= 2.0f;
	}
}

/* ---------- instance incident directions (the lightmap's geometry buckets) */

static unsigned long le32(unsigned char const *p) { return p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24; }
static short le16(unsigned char const *p) { return (short)(p[0] | p[1] << 8); }

/* a bucket's incident-direction buffer (and its vertex count): its
resource read whole, as a section's is (h2_level.c section_read: 'blkh',
the section, then the resources' data); NULL if it has none */
static float *bucket_incident(struct h2_cache *cache, unsigned long bucket, long *vertex_count)
{
	unsigned char const *g = h2_cache_at(cache, bucket, 0x24);
	unsigned long reference, size, section_size, resources, data;
	long resource_count, i;
	unsigned char *raw;
	unsigned char const *descriptors = NULL;
	unsigned long descriptors_size = 0;
	unsigned char const *buffers[8] = { 0 };
	unsigned long buffer_sizes[8] = { 0 };
	float *incident = NULL;

	*vertex_count = 0;
	if (!g)
		return NULL;
	reference = le32(g + 0x0C);
	size = le32(g + 0x10);
	section_size = le32(g + 0x14);
	if (h2_cache_is_mcc(cache) && reference != 0xFFFFFFFFUL && !(reference >> 30))
		reference |= (unsigned long)h2_cache_address_source(cache, bucket) << 30;
	if (!size || reference == 0xFFFFFFFFUL || size > 16 * 1024 * 1024 || section_size > size ||
		!h2_cache_block(cache, bucket + 0x1C, 16, &resource_count, &resources))
	{
		return NULL;
	}
	raw = malloc(size);
	if (!raw || !h2_cache_resource_read(cache, reference, raw, size) || memcmp(raw, "hklb", 4) || 8 + section_size > size)
	{
		free(raw);
		return NULL;
	}
	data = 8 + section_size;
	for (i = 0; i < resource_count; i++)
	{
		unsigned char const *r = h2_cache_at(cache, resources + 16 * i, 16);
		unsigned short primary = (unsigned short)le16(r + 2);
		short element = le16(r + 6);
		unsigned long rsize = le32(r + 8), roffset = le32(r + 12);

		if (getenv("HALO_H2_BUCKET_DEBUG"))
			fprintf(stderr, "h2 lighting: bucket %lx resource %ld type %d primary %x element %d size %lu offset %lu\n",
				bucket, i, r[0], primary, element, rsize, roffset);
		if (roffset > size - data || rsize > size - data - roffset)
			continue;
		if (r[0] == 0 && descriptors == NULL && rsize % 32 == 0)
			descriptors = raw + data + roffset, descriptors_size = rsize;
		else if (r[0] == 2 && element >= 0 && element < 8)
			buffers[element] = raw + data + roffset, buffer_sizes[element] = rsize;
	}
	for (i = 0; descriptors && i < (long)(descriptors_size / 32) && i < 8; i++)
	{
		if (getenv("HALO_H2_BUCKET_DEBUG"))
			fprintf(stderr, "h2 lighting: bucket %lx buffer %ld type %02x stride %d size %lu\n", bucket, i,
				descriptors[32 * i], descriptors[32 * i + 1], buffer_sizes[i]);
		if (descriptors[32 * i] == 0x2F && buffers[i] && !incident && (incident = malloc(buffer_sizes[i])) != NULL)
		{
			memcpy(incident, buffers[i], buffer_sizes[i]);
			*vertex_count = (long)(buffer_sizes[i] / 12);
		}
	}
	free(raw);

	return incident;
}

float *h2_lighting_instance_incident(struct h2_cache *cache, unsigned long lightmap_group, long instance, long vertex_count)
{
	long ref_count, bucket_count, offsets_count, bucket_vertices;
	unsigned long refs, buckets, offsets;
	unsigned char const *ref;
	short bucket_index, offset;
	float *all, *out;

	if (!h2_lighting_incident_directions() || getenv("HALO_H2_NO_INSTANCE_INCIDENT") || !lightmap_group || vertex_count <= 0 ||
		!h2_cache_block(cache, lightmap_group + 0x50, 12, &ref_count, &refs) || instance < 0 || instance >= ref_count ||
		!h2_cache_block(cache, lightmap_group + 0x40, 0x38, &bucket_count, &buckets))
	{
		return NULL;
	}
	ref = h2_cache_at(cache, refs + 12 * instance, 12);
	bucket_index = ref ? le16(ref + 2) : -1;
	if (!ref || bucket_index < 0 || bucket_index >= bucket_count ||
		!h2_cache_block(cache, refs + 12 * instance + 4, 2, &offsets_count, &offsets) || offsets_count < 1)
	{
		return NULL;
	}
	offset = le16(h2_cache_at(cache, offsets, 2));
	all = bucket_incident(cache, buckets + 0x38 * bucket_index, &bucket_vertices);
	if (getenv("HALO_H2_BUCKET_DEBUG"))
		fprintf(stderr, "h2 lighting: instance %ld bucket %d offset %d: %ld of the bucket's %ld vertices\n",
			instance, bucket_index, offset, vertex_count, bucket_vertices);
	if (!all || offset < 0 || offset + vertex_count > bucket_vertices || (out = malloc(vertex_count * 12)) == NULL)
	{
		free(all);
		return NULL;
	}
	memcpy(out, all + 3 * offset, vertex_count * 12);
	free(all);

	return out;
}

void h2_lighting_atlas_dither_565(unsigned char *rgb, long size)
{
	/* (Floyd-Steinberg, a row at a time, each channel to its 565 levels:
	what the >> 3 / >> 2 of the 16-bit writer then keeps exactly) */
	float *error;
	long x, y;
	int k;

	if (h2_lighting_tier() != _h2_lighting_tier_h2 || h2_lighting_atlas_32bit() || getenv("HALO_H2_NO_DITHER") ||
		(error = calloc((unsigned long)(size + 2) * 2 * 3, sizeof(float))) == NULL)
	{
		return;
	}
	for (y = 0; y < size; y++)
	{
		float *row = error + (y & 1) * (size + 2) * 3, *next = error + ((y + 1) & 1) * (size + 2) * 3;

		memset(next, 0, (unsigned long)(size + 2) * 3 * sizeof(float));
		for (x = 0; x < size; x++)
		{
			unsigned char *c = rgb + 3 * (y * size + x);

			for (k = 0; k < 3; k++)
			{
				int bits = k == 1 ? 6 : 5;
				float levels = (float)((1 << bits) - 1);
				float want = (float)c[k] / 255.0f * levels + row[3 * (x + 1) + k];
				long level = (long)floorf(want + 0.5f);
				float e;

				if (level < 0)
					level = 0;
				if (level > (long)levels)
					level = (long)levels;
				e = want - (float)level;
				/* (the 8-bit value whose top bits are the level) */
				c[k] = (unsigned char)(level << (8 - bits) | level >> (2 * bits - 8));
				row[3 * (x + 2) + k] += e * 7.0f / 16.0f;
				next[3 * x + k] += e * 3.0f / 16.0f;
				next[3 * (x + 1) + k] += e * 5.0f / 16.0f;
				next[3 * (x + 2) + k] += e * 1.0f / 16.0f;
			}
		}
	}
	free(error);
}

/* ---------- objects' light (object_lights.c build_distant_lights) */

static float h2_lighting_sky[3];
static boolean h2_lighting_sky_set;

void h2_lighting_object_sky(float const rgb[3])
{
	h2_lighting_sky_set = rgb && rgb[0] + rgb[1] + rgb[2] > 0.0f && !getenv("HALO_H2_FIXED_SKY_LIGHT");
	if (h2_lighting_sky_set)
		memcpy(h2_lighting_sky, rgb, sizeof(h2_lighting_sky));
}

static int h2_prt_old_signs(void)
{
	static int old = -1;

	if (old < 0)
		old = getenv("HALO_H2_PRT_SH_SIGNS_OLD") != NULL;
	return old;
}

void h2_lighting_prt_environment(struct h2_cache *cache, unsigned long lightmap_group, float lighting[16])
{
	long count = 0, i;
	unsigned long samples = 0;
	float l[3][4] = { { 0 } };   /* (each colour's first four coefficients: L00, L1-1 (y), L10 (z), L11 (x)) */
	float direction[3], length, luma_dc, luma_dir[3];
	int c, k;

	if (getenv("HALO_H2_NO_PRT_LIGHT"))
		return;
	if (h2_cache_block(cache, lightmap_group + 0x38, 0xDC, &count, &samples) && count > 0)
	{
		for (i = 0; i < count; i++)
		{
			unsigned char const *e = h2_cache_at(cache, samples + 0xDC * (unsigned long)i, 0xDC);

			for (c = 0; c < 3 && e; c++)
			{
				for (k = 0; k < 4; k++)
				{
					float v;

					memcpy(&v, e + 12 + 36 * c + 4 * k, 4);
					l[c][k] += v / (float)count;
				}
			}
		}
	}
	else
	{
		/* (Halo 2's: a unit white light straight down projected - its
		irradiance about 0.28 L00 - and its first band along -z) */
		for (c = 0; c < 3; c++)
		{
			l[c][0] = 0.886f;
			l[c][2] = 1.023f;
		}
	}
	/* (irradiance: E0 = 0.886 L00 everywhere, and the first band's
	1.023 |L1| along its direction (x L11, y L1-1, z L10); this engine's
	ambient E0 less half of it, its light 0 the first band's along it) */
	luma_dc = 0.0f;
	for (k = 0; k < 3; k++)
		luma_dir[k] = 0.0f;
	for (c = 0; c < 3; c++)
	{
		float w = c == 0 ? 0.299f : c == 1 ? 0.587f : 0.114f;

		luma_dc += w * l[c][0];
		/* (D3DX's signs, as the PRT transfers' (round 17): L1-1 = -y,
		L10 = z, L11 = -x - the light was turned half round about z;
		HALO_H2_PRT_SH_SIGNS_OLD: as before) */
		luma_dir[0] += w * (h2_prt_old_signs() ? l[c][3] : -l[c][3]);
		luma_dir[1] += w * (h2_prt_old_signs() ? l[c][1] : -l[c][1]);
		luma_dir[2] += w * l[c][2];
	}
	length = (float)sqrt(luma_dir[0] * luma_dir[0] + luma_dir[1] * luma_dir[1] + luma_dir[2] * luma_dir[2]);
	for (k = 0; k < 3; k++)
		direction[k] = length > 1e-4f ? luma_dir[k] / length : (k == 2 ? 1.0f : 0.0f);
	for (c = 0; c < 3; c++)
	{
		float dir = 1.023f * (float)sqrt(l[c][1] * l[c][1] + l[c][2] * l[c][2] + l[c][3] * l[c][3]);
		float e0 = 0.886f * l[c][0] - 0.5f * dir;

		lighting[c] = e0 > 0.0f ? e0 : 0.0f;
		lighting[4 + c] = dir;
		lighting[10 + c] = 0.0f;
	}
	/* (the light's travel: away from its direction) */
	for (k = 0; k < 3; k++)
	{
		lighting[7 + k] = -direction[k];
		lighting[13 + k] = direction[k];
	}
	if (getenv("HALO_H2_DEBUG"))
		fprintf(stderr, "h2 lighting: PRT environment from %ld samples: ambient %.2f %.2f %.2f, light %.2f %.2f %.2f towards %.2f %.2f %.2f\n",
			count, lighting[0], lighting[1], lighting[2], lighting[4], lighting[5], lighting[6], lighting[7], lighting[8], lighting[9]);
}

static short h2_lighting_type;

void h2_lighting_object_type(short type)
{
	h2_lighting_type = type;
}

boolean h2_lighting_object_reject(float const light[3])
{
	static float dark = -1.0f;

	if (dark < 0.0f)
		dark = getenv("HALO_H2_OBJECT_DARK") ? (float)atof(getenv("HALO_H2_OBJECT_DARK")) : 0.06f;
	return h2_lighting_object_halo2() && h2_lighting_type >= 6 &&
		light[0] * 0.299f + light[1] * 0.587f + light[2] * 0.114f < dark;
}

boolean h2_lighting_object_halo2(void)
{
	static int halo2 = -1;

	if (halo2 < 0)
		halo2 = !getenv("HALO_H2_OBJECT_LIGHT_OLD");
	return halo2 && h2_lighting_overbright();
}

/* Halo 2's object light (its lighting record, built from the lightmap under
the object - a ray down - the light's colour C, its incident direction's
length L (its directionality) and the ground's albedo A, 0.25..0.75):
primary C (0.4 + 0.05 L) along the incident direction; secondary - from
the other side - C towards 2 C A by L squared, times (0.4 - 0.05 L);
ambient C (0.4 - 0.1 L) times ((k - 0.7) luma(C) + 0.7), k 1.18 for
bipeds, vehicles and weapons, 0.75 for the rest - its scenery darker in
shade; each clamped to 1. No sky term: Halo 2 lights an object from the
sky only when its ray finds no ground. C is the light here times
HALO_H2_OBJECT_LIGHT_GAIN (the light's scale against Halo 2's: chosen
against the Xbox's and MCC's frames) */
static void h2_lighting_halo2_terms(float const light[3], float a, float const diffuse[3], float ambient[3], float direct[3],
	float bounce[3])
{
	static float gain = -1.0f;
	float c[3], luma, k = h2_lighting_type >= 0 && h2_lighting_type <= 2 ? 1.18f : 0.75f;
	int i;

	if (gain < 0.0f)
		gain = getenv("HALO_H2_OBJECT_LIGHT_GAIN") ? (float)atof(getenv("HALO_H2_OBJECT_LIGHT_GAIN")) : 2.0f;
	/* (globals\\global_lighting_default's "Min lightmap sample", 0.06,
	every object type's) */
	for (i = 0; i < 3; i++)
		c[i] = light[i] * gain < 0.06f ? 0.06f : light[i] * gain;
	luma = c[0] * 0.299f + c[1] * 0.587f + c[2] * 0.114f;
	for (i = 0; i < 3; i++)
	{
		float albedo = diffuse[i] < 0.25f ? 0.25f : diffuse[i] > 0.75f ? 0.75f : diffuse[i];
		float tinted = 2.0f * c[i] * albedo, second;

		tinted = tinted > 1.0f ? 1.0f : tinted;
		second = (c[i] + (tinted - c[i]) * a * a) * (0.4f - 0.05f * a);
		direct[i] = c[i] * (0.4f + 0.05f * a);
		bounce[i] = second;
		ambient[i] = c[i] * (0.4f - 0.1f * a) * ((k - 0.7f) * luma + 0.7f);
		direct[i] = direct[i] > 1.0f ? 1.0f : direct[i];
		bounce[i] = bounce[i] > 1.0f ? 1.0f : bounce[i];
		ambient[i] = ambient[i] > 1.0f ? 1.0f : ambient[i];
	}
}

boolean h2_lighting_object_terms(
	float const light[3],
	float accuracy,
	float const diffuse[3],
	float ambient[3],
	float direct[3],
	float bounce[3],
	float shadow[3])
{
	static float terms[8] = { -1.0f };
	float brightness, half[3], a = accuracy < 0.0f ? 0.0f : accuracy > 1.0f ? 1.0f : accuracy;
	int k;

	if (!h2_lighting_overbright())
		return FALSE;
	if (terms[0] < 0.0f)
	{
		/* (HALO_H2_OBJECT_LIGHT="ambient direct bounce sky_r sky_g sky_b":
		the light under the object - Halo 2's 2 L - a part of it everywhere
		(ambient) and its directed part from its incident direction (the
		sun's, in sun), the ground's colour bounced up, and the level's sky
		light, the same in sun and shade - Halo 2's lighting environments,
		Zanzibar's two: incoming intensity 0.29-0.30, a little blue. Tuned
		to the owner's MCC frames: a Warthog in shade keeps about 0.55 of its
		sunlit brightness (owner/20261023063742 vs owner2/20261023065220),
		where the ground keeps 0.15) */
		char const *setting = getenv("HALO_H2_OBJECT_LIGHT");

		terms[0] = 0.2f, terms[1] = 0.5f, terms[2] = 0.3f;
		terms[3] = 0.23f, terms[4] = 0.24f, terms[5] = 0.26f;
		if (setting)
			sscanf(setting, "%f%*[ ,]%f%*[ ,]%f%*[ ,]%f%*[ ,]%f%*[ ,]%f", &terms[0], &terms[1], &terms[2], &terms[3], &terms[4], &terms[5]);
	}
	/* (a test: HALO_H2_OBJECT_LIGHT_FORCE="r g b accuracy" every object's
	light as if it stood there - a shade's on the beach's Warthog) */
	{
		static float force[4] = { -2.0f };
		static float forced[3];

		if (force[0] == -2.0f)
		{
			force[0] = -1.0f;
			if (getenv("HALO_H2_OBJECT_LIGHT_FORCE"))
				sscanf(getenv("HALO_H2_OBJECT_LIGHT_FORCE"), "%f%*[ ,]%f%*[ ,]%f%*[ ,]%f", &force[0], &force[1], &force[2], &force[3]);
		}
		if (force[0] >= 0.0f)
		{
			memcpy(forced, force, sizeof(forced));
			light = forced;
			a = force[3];
		}
	}
	brightness = (light[0] + light[1] + light[2]) / 3.0f;
	for (k = 0; k < 3; k++)
	{
		/* (the sky light: the level's sky's own outdoor ambient where it has
		one - 03a's warm brown -, scaled to the fixed one's level (Zanzibar's
		lighting environments, which its sky has no ambient for: its 0.24
		against 03a's 0.47) - HALO_H2_SKY_AMBIENT_SCALE, 0.5) */
		static float sky_scale = -1.0f;

		if (sky_scale < 0.0f)
			sky_scale = getenv("HALO_H2_SKY_AMBIENT_SCALE") ? (float)atof(getenv("HALO_H2_SKY_AMBIENT_SCALE")) : 0.5f;
		ambient[k] = light[k] * terms[0] + (h2_lighting_sky_set ? h2_lighting_sky[k] * sky_scale : terms[3 + k]);
		direct[k] = light[k] * terms[1] * a;
		bounce[k] = diffuse[k] * brightness * terms[2];
		/* (the shadow under it as the classic light's: from the texel's own
		half, not the doubled light - else black) */
		half[k] = light[k] * 0.5f;
		shadow[k] = 1.0f - half[k] * 1.3f + (1.0f - a) * 0.5f;
		if (shadow[k] < 0.03f)
			shadow[k] = 0.03f;
		if (shadow[k] > 1.0f)
			shadow[k] = 1.0f;
	}
	if (h2_lighting_object_halo2())
		h2_lighting_halo2_terms(light, a, diffuse, ambient, direct, bounce);
	if (getenv("HALO_H2_OBJECT_LIGHT_LOG2"))
	{
		static int count;

		if ((count++ & 15) == 0)
			platform_log("h2 lighting: type %d C %.2f %.2f %.2f L %.2f A %.2f %.2f %.2f: ambient %.2f %.2f %.2f primary %.2f %.2f %.2f secondary %.2f %.2f %.2f",
				h2_lighting_type, light[0], light[1], light[2], a, diffuse[0], diffuse[1], diffuse[2], ambient[0], ambient[1], ambient[2],
				direct[0], direct[1], direct[2], bounce[0], bounce[1], bounce[2]);
	}
	if (getenv("HALO_H2_OBJECT_LIGHT_LOG"))
	{
		static int count;

		if ((count++ & 15) == 0)
			platform_log("h2 lighting: object light %.2f %.2f %.2f accuracy %.2f: ambient %.2f %.2f %.2f direct %.2f bounce %.2f (sky %d %.2f %.2f %.2f)",
				light[0], light[1], light[2], a, ambient[0], ambient[1], ambient[2], direct[1], bounce[1], (int)h2_lighting_sky_set,
				h2_lighting_sky[0], h2_lighting_sky[1], h2_lighting_sky[2]);
	}
	return TRUE;
}
