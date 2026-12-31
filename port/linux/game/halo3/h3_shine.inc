/*
H3_SHINE.INC (included by port/linux/game/halo2/h3_level.c after h3_cube.inc: it shares the texture store, the records,
the material table and the level's cube maps)

A Halo 3 level's surfaces lit per pixel by the lightmap's own light: their normal maps against the light's direction,
their specular highlight, area light and environment reflection.

Halo 3's lightmap holds, at each texel, the order-2 spherical harmonics of the light there with the dominant light taken
out of them: its direction and intensity. Its static per-pixel lighting evaluates them at the pixel's bumped normal, and
the material's specular terms - the analytical lobe of the dominant light, the area light from the harmonics, the
reflection of the cluster's cube map - are added on top. This engine's lightmap is one colour a texel, the light at the
geometric normal. What this file keeps beside it, as textures of the store (h3_tex4.inc), at the lightprobe page's
texels:

- S0: the texel's normal (rgb; at half its length where the normal map's green runs along -v: its triangle's binormal
  runs along v), the linear part's luminance along z (alpha);
- S1: the dominant light's direction (rgb), the linear part along x (alpha);
- S2: the dominant light's cosine lobe, 0.281 x its intensity (the square root of it over 16, rgb), the linear part
  along y (alpha) - the linear part (the harmonics' less the dominant light's) at the lightmap's exposure, each as its
  signed square root over 4;
- S3: the row in the cube atlas of the texel's cluster's cube map + 1 (red; 0 none): a cluster's surfaces take the first
  cube map its cluster lists;

and the level's cube maps in one atlas (the six faces side by side, one cube a row, each at the largest side of them).
The light at a normal n is Halo 3's irradiance of the harmonics with the dominant light (h3_level.c ravi_light),
E(n) = A + B . n + C max(n . d, 0): A the ambient part, B the linear part, C the dominant lobe, d its direction. It is
drawn as the lightmap's own light plus the change from n0, E0 + B . (n - n0) + C (max(n . d, 0) - max(n0 . d, 0)), the
linear part's colour that of the light less its dominant lobe: a flat pixel is the lightmap exactly.

Drawn:
- the lightmap pass's relief (h3_tex4.inc's program) lights each pixel by E at its bumped normal, the normal maps on the
  texel's normal in a frame from the screen derivatives of the pixel's place and coordinates, its axes the vertices'
  tangent and binormal (their signs measured against the coordinates at the make; the map's green against the
  binormal, as the engine's own relief reads it);
- after the texture pass, one pass more (rasterizer_xbox_environment.c rasterizer_environment_shine_*): the specular
  terms from the texel's light, added to the frame. The highlight is the object program's (h3_obj8.inc: cook-torrance or
  two-lobe phong lobe of the dominant light). The reflection is the cube's colour along the reflected view - the
  cluster's cube from the atlas (a material whose environment is its own static cube keeps its folded share and takes
  the highlight alone: h3_shine_draw_begin) - times specular coefficient x environment contribution x env tint
  x the reflectance at this view, the area light specular coefficient x area contribution x the face-on tint, each held
  to 1 and times the light on the surface: the strengths the level's folded shares were matched to the original at
  (h3_level.c material_env_share), now spread by the cube and the view. The object program's own strengths (the cube
  and the area light x its area term from the probe) read 5 to 20 times the original on Narrows' walls and rails lit
  from behind, so they are a choice only (HALO_H3_SHINE_STRENGTH=object). The frame holds the light's square root, so
  the pass adds sqrt(D + S) - sqrt(D), D the diffuse light it works out as the earlier passes drew it. A material the
  pass draws no longer folds its area and environment share into its albedo (h3_tex4.inc's texture pass), and the
  engine's own highlight and reflection passes leave it alone;
- a terrain whose environment is its own static cube: that cube by its layers' own strengths (specular coefficient x
  environment contribution, by the blend map and each layer's mask), its specular tint x env tint, times the light on
  the surface, in place of the engine's reflection pass with its fitted gain.

Not here: a surface on a page of per-vertex light (instanced geometry placed in the level) keeps its folded share,
drawn by this pass as the texture pass drew it; objects (h3_obj8.inc).

Settings: display.lighting "xbox" none of it drawn; HALO_H3_SHINE=0 none made or drawn (1 drawn whatever the lighting
row says); HALO_H3_SHINE_MAKE=0 none made; a level made for the Vita (HALO_H3_VITA_MAKE=1, the Vita's build) none made.
HALO_H3_SHINE_DIFFUSE=0 the relief as before; HALO_H3_SHINE_PASS=0 no specular pass (the shares folded, the engine's
highlight and reflection as before); within the pass _SPECULAR=0 no highlight, _AREA=0 no area light, _ENV=0 no
reflection, _TERRAIN=0 a terrain's cube as before, _STATIC_CUBES=1 a material's own static cube drawn too. HALO_H3_SHINE_DEBUG=n: 1 the bent normal, 2 the light over the lightmap's, 3 the
texel's normal, 4 the dominant light, 5 the specular terms alone, 6 the reflection alone, 7 the area light alone, 8 the
cube row. HALO_H3_SHINE_LOG=1.
*/

enum
{
	H3SHINE_TEXTURES = 4,
	H3SHINE_ENTRIES = 512,
	H3SHINE_CUBE_SIDE_MOST = 128,
	H3SHINE_RELIEF_UNIFORMS = 43,
	H3SHINE_UNIFORMS = 55,
};

/* a terrain's static cube and its layers' strengths (by record) */
struct h3shine_terrain
{
	boolean valid;
	long cube;                         /* the store's, NONE none */
	int side;
	boolean alpha;                     /* its texels x alpha x 256 (else as light through its curve) */
	float strength[4];                 /* each layer's specular coefficient x environment contribution, 0 none */
	float tint[3];                     /* the strongest layer's specular tint x env tint */
};

static struct
{
	/* (the make's) */
	short *texel_cluster;              /* the lightprobe page's texels' clusters, -1 none */
	signed char *texel_along;          /* and whether their triangles' binormal runs along v (1), against it (-1), 0 not known */
	long kept;                         /* its side */
	long level_entries[H3SHINE_ENTRIES]; /* the level BSP's cube images' h3cube entries, NONE none */
	long level_entry_count;
	double frame_votes[2];             /* the vertices' tangent along +u, binormal along +v, by area (signed) */
	unsigned long level_bsp;           /* the level BSP's address (its cubes' entries) */
	/* (the draws') */
	unsigned long generation;          /* h3t4.generation its data was made in, 0 none */
	long textures[H3SHINE_TEXTURES];   /* S0..S3, NONE none */
	long cubes;                        /* the cube atlas, NONE none */
	int cube_side, cube_rows;
	float region[4];                   /* the lightmap page's coordinates to the store's: scale x y, offset x y */
	unsigned long page_offset;         /* the lightprobe page's pixels in the level's virtual file */
	float texel_scale;                 /* the lightmap texel's scale (0.5 with the doubling pass) */
	float frame_signs[2];              /* the bump's x along +u (1) or -u; its y's way is each texel's (1 here) */
	unsigned long long bytes;          /* its textures' bytes as made */
	/* (the render thread's) */
	unsigned long page_now;            /* the lightmap page being drawn (its pixels' offset), 0 none */
	float rays[3][3];
	boolean rays_known;
} h3shine;

static struct h3shine_terrain *h3shine_terrains;

/* ---------- the switches */

H3_ALIGN static boolean h3shine_make_wanted(struct build const *build)
{
#if defined(HALO_VITA) || defined(HALO_GXM_NULL)
	(void)build;
	return FALSE;
#else
	char const *master = getenv("HALO_H3_SHINE"), *make = getenv("HALO_H3_SHINE_MAKE"), *vita = getenv("HALO_H3_VITA_MAKE");

	if ((master && *master && !atoi(master)) || (make && *make && !atoi(make)) || (vita && *vita && atoi(vita)))
		return FALSE;
	return !make_part.active && !build->menu_level && !h3_odst && h3t4_wanted() && h3t4.textures && h3t4.records;
#endif
}

/* (the render thread) whether the pass and the relief draw: the lighting row's "xbox" draws neither, HALO_H3_SHINE decides
instead where it is set */
H3_ALIGN static boolean h3shine_draw_wanted(void)
{
	extern volatile unsigned long halo_settings_generation;
	char const *config_string(char const *name);
	static unsigned long seen;
	static int on = -1;

	if (on < 0 || seen != halo_settings_generation)
	{
		char const *setting = getenv("HALO_H3_SHINE"), *lighting;

		seen = halo_settings_generation;
		if (setting && *setting)
			on = atoi(setting) != 0;
		else
			on = !((lighting = config_string("display.lighting")) != NULL && !strcmp(lighting, "xbox"));
	}
	return on && h3shine.generation && h3shine.generation == h3t4.generation;
}

#define h3shine_switch(name) h3t4_switch(name, TRUE)

/* (the render thread) whether the specular pass draws (HALO_H3_SHINE_PASS=0: not drawn, the materials' shares folded and
the engine's own highlight and reflection drawn, as before; the relief per pixel kept) */
H3_ALIGN static boolean h3shine_pass_drawn(void)
{
	return h3shine_draw_wanted() && h3shine_switch("HALO_H3_SHINE_PASS") && halo_custom_fragment_program && halo_custom_fragment_extra &&
		h2_materials_tier() != _h2_materials_cheap;
}

/* ---------- the make */

/* (a full make begins: h3t4_reset) the last level's let go */
H3_ALIGN static void h3shine_reset(void)
{
	long i;

	h3shine.generation = 0;
	free(h3shine.texel_cluster);
	h3shine.texel_cluster = NULL;
	free(h3shine.texel_along);
	h3shine.texel_along = NULL;
	h3shine.kept = 0;
	for (i = 0; i < H3SHINE_TEXTURES; i++)
		h3shine.textures[i] = NONE;
	h3shine.cubes = NONE;
	h3shine.cube_side = h3shine.cube_rows = 0;
	h3shine.level_entry_count = 0;
	h3shine.level_bsp = 0;
	h3shine.frame_votes[0] = h3shine.frame_votes[1] = 0.0;
	h3shine.page_offset = 0;
	h3shine.bytes = 0;
	h3shine.page_now = 0;
	if (h3shine_terrains)
		memset(h3shine_terrains, 0, H3T4_MAXIMUM_RECORDS * sizeof(*h3shine_terrains));
}

/* (lightprobe_place) the texels' clusters kept beside their normals */
H3_ALIGN static void h3shine_place(struct build *build, long kept)
{
	long n = kept * kept, i;

	free(h3shine.texel_cluster);
	h3shine.texel_cluster = NULL;
	free(h3shine.texel_along);
	h3shine.texel_along = NULL;
	h3shine.kept = 0;
	if (!h3shine_make_wanted(build) || kept <= 0)
		return;
	h3shine.texel_cluster = malloc((unsigned long)n * sizeof(short));
	h3shine.texel_along = calloc((unsigned long)n, 1);
	if (!h3shine.texel_cluster || !h3shine.texel_along)
	{
		free(h3shine.texel_cluster);
		free(h3shine.texel_along);
		h3shine.texel_cluster = NULL;
		h3shine.texel_along = NULL;
		return;
	}
	for (i = 0; i < n; i++)
		h3shine.texel_cluster[i] = -1;
	h3shine.kept = kept;
	h3shine.level_bsp = build->sbsp;
}

/* (lightprobe_normals_add) a texel's cluster and its triangle's binormal along v, where its normal is set */
H3_ALIGN static void h3shine_texel_cluster(long index, short cluster, int along)
{
	if (h3shine.texel_cluster && index >= 0 && index < h3shine.kept * h3shine.kept)
	{
		h3shine.texel_cluster[index] = cluster;
		h3shine.texel_along[index] = (signed char)(along > 0 ? 1 : along < 0 ? -1 : 0);
	}
}

H3_ALIGN static int h3shine_along_at(long index)
{
	return h3shine.texel_along && index >= 0 && index < h3shine.kept * h3shine.kept ? h3shine.texel_along[index] : 0;
}

/* a texel's cluster, -1 none */
H3_ALIGN static short h3shine_cluster_at(long index)
{
	return h3shine.texel_cluster && index >= 0 && index < h3shine.kept * h3shine.kept ? h3shine.texel_cluster[index] : -1;
}

/* (geometry_add, a lightmapped triangle on the lightprobe page) which way its vertices' tangent and binormal run along its
coordinates: the bump's axes in the relief's frame (the vertices' 32 bytes: place, normal, binormal, tangent, coordinates).
Its binormal along v 1, against it -1, 0 not known (a mirrored island of the coordinates turns it) */
H3_ALIGN static int h3shine_frame_vote(unsigned char const *a, unsigned char const *b, unsigned char const *c)
{
	float p[3][3], uv[3][2], e1[3], e2[3], du1, dv1, du2, dv2, det, dpdu[3], dpdv[3], t[3], bn[3], area;
	unsigned char const *v[3] = { a, b, c };
	int k, j;

	if (!h3shine.texel_cluster)
		return 0;
	for (k = 0; k < 3; k++)
	{
		for (j = 0; j < 3; j++)
			p[k][j] = readf(v[k] + 4 * j);
		uv[k][0] = readf(v[k] + 24);
		uv[k][1] = readf(v[k] + 28);
	}
	for (j = 0; j < 3; j++)
	{
		e1[j] = p[1][j] - p[0][j];
		e2[j] = p[2][j] - p[0][j];
	}
	du1 = uv[1][0] - uv[0][0], dv1 = uv[1][1] - uv[0][1];
	du2 = uv[2][0] - uv[0][0], dv2 = uv[2][1] - uv[0][1];
	det = du1 * dv2 - du2 * dv1;
	if (fabsf(det) < 1e-8f)
		return 0;
	for (j = 0; j < 3; j++)
	{
		dpdu[j] = (e1[j] * dv2 - e2[j] * dv1) / det;
		dpdv[j] = (e2[j] * du1 - e1[j] * du2) / det;
	}
	unpack_vector(read32(a + 16), bn);
	unpack_vector(read32(a + 20), t);
	area = fabsf(det);
	h3shine.frame_votes[0] += (t[0] * dpdu[0] + t[1] * dpdu[1] + t[2] * dpdu[2] >= 0.0f ? 1.0 : -1.0) * area;
	h3shine.frame_votes[1] += (bn[0] * dpdv[0] + bn[1] * dpdv[1] + bn[2] * dpdv[2] >= 0.0f ? 1.0 : -1.0) * area;
	return bn[0] * dpdv[0] + bn[1] * dpdv[1] + bn[2] * dpdv[2] >= 0.0f ? 1 : -1;
}

/* a store texture of the make's own (no tag): format 11 (B, G, R, A), its curve (3 linear); its index, NONE none - raw
taken either way */
H3_ALIGN static long h3shine_store(unsigned char *raw, long w, long h, int curve)
{
	long i = NONE;

	pthread_mutex_lock(&h3t4.lock);
	if (raw && h3t4.textures && h3t4.texture_count < H3T4_MAXIMUM_TEXTURES - H3T4_SUBSTITUTE_IDS && w > 0 && h > 0 && w < 65536 && h < 65536)
	{
		struct h3t4_texture *t = &h3t4.textures[h3t4.texture_count];

		memset(t, 0, sizeof(*t));
		t->h3_tag = -4;
		t->format = 11;
		t->width = (unsigned short)w;
		t->height = (unsigned short)h;
		t->curve = (unsigned char)curve;
		t->raw = raw;
		t->raw_size = (unsigned long)w * (unsigned long)h * 4;
		t->read_done = TRUE;
		t->source.page = NONE;
		i = h3t4.texture_count++;
		h3shine.bytes += (unsigned long long)w * (unsigned long long)h * 4;
	}
	pthread_mutex_unlock(&h3t4.lock);
	if (i == NONE)
		free(raw);
	return i;
}

H3_ALIGN static unsigned char h3shine_unit(float v)
{
	v = v * 0.5f + 0.5f;
	return (unsigned char)(PIN(v, 0.0f, 1.0f) * 255.0f + 0.5f);
}

/* (lightprobe_bake, the exposure known) each lightprobe texel's terms: S0, S1, S2. exposure: the texels' (the
lightmap's light x it) */
H3_ALIGN static void h3shine_bake(struct build *build, float exposure)
{
	long kept = h3shine.kept, blocks = H3_LIGHTPROBE_SIZE / 4, bx, by;
	unsigned long slice = (unsigned long)blocks * blocks * 16;
	struct placed_page const *p = &build->lightprobe;
	unsigned char *s[3];
	int k;

	if (!h3shine.texel_cluster || !build->lightprobe_normals || !build->lightprobe_slices || !build->intensity_slices || kept != LIGHTPROBE_KEPT ||
		p->atlas == NONE || !p->whole)
	{
		return;
	}
	for (k = 0; k < 3; k++)
		s[k] = calloc((unsigned long)kept * kept, 4);
	if (!s[0] || !s[1] || !s[2])
	{
		for (k = 0; k < 3; k++)
			free(s[k]);
		return;
	}
	for (by = 0; by < blocks; by++)
	{
		for (bx = 0; bx < blocks; bx++)
		{
			unsigned long at = 16UL * (by * blocks + bx);
			float sh[4][16][3], intensity[16][3];
			int c, t;

			for (c = 0; c < 4; c++)
				luvw_decode(build->lightprobe_slices + slice * (2 * c) + at, build->lightprobe_slices + slice * (2 * c + 1) + at,
					build->lightprobe_ranges[c], sh[c]);
			luvw_decode(build->intensity_slices + at, build->intensity_slices + slice + at, build->lightprobe_ranges[4], intensity);
			for (t = 0; t < 16; t++)
			{
				long sx = bx * 4 + (t & 3), sy = by * 4 + (t >> 2), x, y, i;
				float const *normal;
				float texel_sh[4][3], d[3], n[3], length, L[3][3], bl[3], b[3];
				unsigned char *o0, *o1, *o2;

				if ((sx % h3_lightprobe_step) || (sy % h3_lightprobe_step))
					continue;
				x = sx / h3_lightprobe_step;
				y = sy / h3_lightprobe_step;
				i = y * kept + x;
				normal = build->lightprobe_normals + 3 * i;
				length = sqrtf(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
				if (length < 1e-4f)
					continue;
				for (k = 0; k < 3; k++)
					n[k] = normal[k] / length;
				for (c = 0; c < 4; c++)
					for (k = 0; k < 3; k++)
						texel_sh[c][k] = sh[c][t][k];
				sh_sign_apply(texel_sh);
				/* (the dominant direction: the linear terms' luminance, as ravi_light) */
				d[0] = -(texel_sh[3][0] * 0.212656f + texel_sh[3][1] * 0.715158f + texel_sh[3][2] * 0.0721856f);
				d[1] = -(texel_sh[1][0] * 0.212656f + texel_sh[1][1] * 0.715158f + texel_sh[1][2] * 0.0721856f);
				d[2] = texel_sh[2][0] * 0.212656f + texel_sh[2][1] * 0.715158f + texel_sh[2][2] * 0.0721856f;
				length = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
				if (length > 1e-5f)
					d[0] /= length, d[1] /= length, d[2] /= length;
				else
					d[0] = n[0], d[1] = n[1], d[2] = n[2];
				/* (the linear part less the dominant light, -2 c2 L1 / pi, as ravi_light splits it) */
				for (k = 0; k < 3; k++)
				{
					float lx = texel_sh[3][k] + 0.4886025f * d[0] * intensity[t][k];
					float ly = texel_sh[1][k] + 0.4886025f * d[1] * intensity[t][k];
					float lz = -texel_sh[2][k] + 0.4886025f * d[2] * intensity[t][k];

					L[k][0] = -1.023328f * lx / 3.1415926535f;
					L[k][1] = -1.023328f * ly / 3.1415926535f;
					L[k][2] = -1.023328f * lz / 3.1415926535f;
				}
				/* (its luminance at the texels' exposure, stored as its signed root over 4) */
				for (k = 0; k < 3; k++)
				{
					bl[k] = (0.2126f * L[0][k] + 0.7152f * L[1][k] + 0.0722f * L[2][k]) * exposure / 4.0f;
					bl[k] = PIN(bl[k], -1.0f, 1.0f);
					b[k] = bl[k] < 0.0f ? -2.0f * sqrtf(-bl[k]) : 2.0f * sqrtf(bl[k]);
				}
				/* (the map's green runs against the binormal: along +v where the texel's triangle's binormal runs against v - the
				normal stored whole -, along -v where it runs along v - the normal at half its length; not known: the level's
				most) */
				{
					int along = h3shine.texel_along[i] ? h3shine.texel_along[i] : h3shine.frame_votes[1] < 0.0 ? -1 : 1;

					if (along > 0)
						n[0] *= 0.5f, n[1] *= 0.5f, n[2] *= 0.5f;
				}
				o0 = s[0] + 4 * i;
				o1 = s[1] + 4 * i;
				o2 = s[2] + 4 * i;
				/* (B, G, R, A: the store's format 11) */
				o0[2] = h3shine_unit(n[0]), o0[1] = h3shine_unit(n[1]), o0[0] = h3shine_unit(n[2]), o0[3] = h3shine_unit(b[2] * 0.5f);
				o1[2] = h3shine_unit(d[0]), o1[1] = h3shine_unit(d[1]), o1[0] = h3shine_unit(d[2]), o1[3] = h3shine_unit(b[0] * 0.5f);
				for (k = 0; k < 3; k++)
				{
					float lobe = 0.281f * intensity[t][k] * exposure / 16.0f;

					lobe = lobe > 0.0f ? sqrtf(lobe > 1.0f ? 1.0f : lobe) : 0.0f;
					o2[2 - k] = (unsigned char)(lobe * 255.0f + 0.5f);
				}
				o2[3] = h3shine_unit(b[1] * 0.5f);
			}
		}
	}
	for (k = 0; k < 3; k++)
		h3shine.textures[k] = h3shine_store(s[k], kept, kept, 3);
	h3shine.region[0] = (float)LIGHTMAP_ATLAS / (float)kept;
	h3shine.region[1] = (float)LIGHTMAP_ATLAS / (float)kept;
	h3shine.region[2] = -(float)p->x / (float)kept;
	h3shine.region[3] = -(float)p->y / (float)kept;
	h3shine.texel_scale = light_texel_scale;
	/* (the bump's red along the vertices' tangent, its green against their binormal - the image's rows run down -, as
	the lightmap pass's own relief reads them in the vertices' frame: a panel seam lit from above is dark over light, as
	in the original's frames) */
	h3shine.frame_signs[0] = h3shine.frame_votes[0] < 0.0 ? -1.0f : 1.0f;
	h3shine.frame_signs[1] = 1.0f;
	platform_log("h3 shine: %ld x %ld texels of the lightmap's terms kept; the vertices' tangent %s u (%.0f), binormal %s v (%.0f)", kept, kept,
		h3shine.frame_signs[0] > 0.0f ? "along" : "against", h3shine.frame_votes[0], h3shine.frame_signs[1] > 0.0f ? "along" : "against",
		h3shine.frame_votes[1]);
}

/* (h3cube_make, each BSP's cubes read) the level BSP's images' entries kept */
H3_ALIGN static void h3shine_level_cubes(unsigned long bsp, long const *entries, long count)
{
	long k;

	if (!h3shine.texel_cluster || bsp != h3shine.level_bsp || !entries)
		return;
	h3shine.level_entry_count = count < H3SHINE_ENTRIES ? count : H3SHINE_ENTRIES;
	for (k = 0; k < h3shine.level_entry_count; k++)
		h3shine.level_entries[k] = entries[k];
}

/* (after h3cube_make) the cube atlas - each cube a cluster names first, a row - and S3, each texel's row; then the level's
data marked made. A cluster's cube: the first of its cluster's cube map points (the cluster's block at 0x10C, 16 bytes
an entry: a point, then the scenario's cube index and the image's, h3_cube.inc h3cube_positions) */
H3_ALIGN static void h3shine_cubes_make(struct build *build)
{
	struct h3_cache *cache = build->cache;
	long kept = h3shine.kept, n = kept * kept, c, i, rows = 0, side = 0, row_of_entry[H3SHINE_ENTRIES];
	short *cluster_row = NULL;
	unsigned char *s3 = NULL, *atlas = NULL;
	long row_entry[255];

	if (!h3shine.texel_cluster || h3shine.textures[0] == NONE)
		goto done;
	for (i = 0; i < H3SHINE_ENTRIES; i++)
		row_of_entry[i] = NONE;
	cluster_row = calloc((size_t)(build->cluster_count > 0 ? build->cluster_count : 1), sizeof(short));
	if (!cluster_row)
		goto done;
	for (c = 0; c < build->cluster_count; c++)
	{
		long count = 0, image, entry;
		unsigned long points = 0;
		unsigned char const *e;

		cluster_row[c] = -1;
		if (!h3_cache_block(cache, build->clusters + H3_CLUSTER_SIZE * (unsigned long)c + 0x10C, 16, &count, &points) || count < 1 ||
			!(e = h3_cache_at(cache, points, 16)))
		{
			continue;
		}
		image = (short)read16(e + 14);
		if (image < 0 || image >= h3shine.level_entry_count || (entry = h3shine.level_entries[image]) == NONE || entry >= h3cube.count)
			continue;
		if (row_of_entry[image] == NONE && rows < 255)
		{
			row_of_entry[image] = rows;
			row_entry[rows++] = entry;
			if (h3cube.cubes[entry].side > side)
				side = h3cube.cubes[entry].side;
		}
		cluster_row[c] = (short)(row_of_entry[image] == NONE ? -1 : row_of_entry[image]);
	}
	if (side > H3SHINE_CUBE_SIDE_MOST)
		side = H3SHINE_CUBE_SIDE_MOST;
	/* (the atlas: each cube's raw texels - B, G, R, A, as the store keeps them before they are drawn - at the common side) */
	if (rows && side >= 4)
	{
		atlas = calloc((unsigned long)rows * side * 6 * side, 4);
		pthread_mutex_lock(&h3t4.lock);
		for (i = 0; atlas && i < rows; i++)
		{
			struct h3t4_texture const *t = h3cube.cubes[row_entry[i]].texture >= 0 && h3cube.cubes[row_entry[i]].texture < h3t4.texture_count ?
				&h3t4.textures[h3cube.cubes[row_entry[i]].texture] : NULL;
			long from = h3cube.cubes[row_entry[i]].side, x, y, f;

			if (!t || !t->raw || from < 1 || t->raw_size < 6UL * from * from * 4)
				continue;
			for (f = 0; f < 6; f++)
				for (y = 0; y < side; y++)
					for (x = 0; x < side; x++)
						memcpy(atlas + 4 * (((unsigned long)i * side + y) * 6 * side + f * side + x),
							t->raw + 4 * ((unsigned long)(y * from / side) * 6 * from + f * from + x * from / side), 4);
		}
		pthread_mutex_unlock(&h3t4.lock);
		if (atlas)
		{
			h3shine.cubes = h3shine_store(atlas, 6 * side, rows * side, 0);
			h3shine.cube_side = side;
			h3shine.cube_rows = (int)rows;
		}
	}
	/* (S3: point-read, the row + 1 in red) */
	s3 = calloc((unsigned long)n, 4);
	if (!s3)
		goto done;
	for (i = 0; i < n; i++)
	{
		short cluster = h3shine.texel_cluster[i];

		s3[4 * i + 2] = (unsigned char)(cluster >= 0 && cluster < build->cluster_count && cluster_row[cluster] >= 0 && h3shine.cubes != NONE ?
			cluster_row[cluster] + 1 : 0);
		s3[4 * i + 3] = 255;
	}
	h3shine.textures[3] = h3shine_store(s3, kept, kept, 3);
	s3 = NULL;
	platform_log("h3 shine: %ld cube maps the clusters name first, an atlas %d a side; the level's shine data %llu KB", rows, side,
		h3shine.bytes >> 10);
	if (h3shine.textures[0] != NONE && h3shine.textures[1] != NONE && h3shine.textures[2] != NONE)
		h3shine.generation = h3t4.generation;
done:
	free(cluster_row);
	free(s3);
	free(h3shine.texel_cluster);
	h3shine.texel_cluster = NULL;
	free(h3shine.texel_along);
	h3shine.texel_along = NULL;
}

/* (part_tags_write's lightmap bitmap) where the lightprobe page's pixels are */
H3_ALIGN static void h3shine_page(struct build const *build, unsigned long lightmap_file_offset)
{
	if (build->lightprobe.atlas != NONE)
		h3shine.page_offset = lightmap_file_offset + (unsigned long)build->lightprobe.atlas * LIGHTMAP_ATLAS * LIGHTMAP_ATLAS * 2;
}

/* (h3t4_terrain, its record made) a terrain whose environment is its own static cube: the cube kept as a store texture
(MCC's second and third faces traded back, as bitmap_terrain_cube_write), its layers' strengths */
H3_ALIGN static void h3shine_terrain_read(struct build *build, struct h3t4_record const *r, long index, unsigned long postprocess, long template_tag)
{
	struct h3shine_terrain *e;
	float env_tint[4] = { 1.0f, 1.0f, 1.0f, 1.0f }, most = 0.0f;
	int side = 0, curve = 0, format = 0, image_curve = 0, best = -1, i, k;
	unsigned char *atlas;
	long texels, q;

	if (!h3shine_make_wanted(build) || r->env_cube == NONE || index < 0 || index >= H3T4_MAXIMUM_RECORDS)
		return;
	if (!h3shine_terrains)
		h3shine_terrains = calloc(H3T4_MAXIMUM_RECORDS, sizeof(*h3shine_terrains));
	if (!h3shine_terrains)
		return;
	e = &h3shine_terrains[index];
	memset(e, 0, sizeof(*e));
	e->cube = NONE;
	shader_constant(build, postprocess, template_tag, "env_tint_color", env_tint);
	for (i = 0; i < 4; i++)
	{
		float coefficient[4] = { 0.0f }, environment[4] = { 0.0f };
		char name[64];

		if (!(r->layers & (1 << i)) || template_option(build, template_tag, 2 + i) != 1)
			continue;
		snprintf(name, sizeof(name), "specular_coefficient_m_%d", i);
		shader_constant(build, postprocess, template_tag, name, coefficient);
		snprintf(name, sizeof(name), "environment_specular_contribution_m_%d", i);
		shader_constant(build, postprocess, template_tag, name, environment);
		e->strength[i] = coefficient[0] * environment[0] > 0.0f ? coefficient[0] * environment[0] : 0.0f;
		if (e->strength[i] > most)
			most = e->strength[i], best = i;
	}
	if (best < 0)
		return;
	{
		float tint[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
		char name[64];

		snprintf(name, sizeof(name), "specular_tint_m_%d", best);
		shader_constant(build, postprocess, template_tag, name, tint);
		for (k = 0; k < 3; k++)
			e->tint[k] = PIN(tint[k] * env_tint[k], 0.0f, 1.0f);
	}
	atlas = h3cube_atlas_format(build, r->env_cube, 0, &side, &curve, &format, &image_curve);
	if (!atlas || side < 4 || side > 256)
	{
		free(atlas);
		return;
	}
	texels = 6L * side * side;
	for (q = 0; q < texels; q++)
		e->alpha = e->alpha || atlas[4 * q + 3] != 255;
	e->alpha = e->alpha && (format == 15 || format == 16);
	if (!h3_x360)
	{
		long y;

		for (y = 0; y < side; y++)
		{
			unsigned char line[256 * 4];
			unsigned char *one = atlas + 4 * ((unsigned long)y * 6 * side + side), *two = atlas + 4 * ((unsigned long)y * 6 * side + 2 * side);

			memcpy(line, one, 4UL * side);
			memcpy(one, two, 4UL * side);
			memcpy(two, line, 4UL * side);
		}
	}
	e->cube = h3shine_store(atlas, 6 * side, side, e->alpha ? 0 : image_curve);
	e->side = side;
	e->valid = e->cube != NONE;
	if (getenv("HALO_H3_SHINE_LOG"))
		platform_log("h3 shine: terrain %s: its cube %d a side%s, layers' strengths %.3f %.3f %.3f %.3f, colour %.2f %.2f %.2f", r->name, side,
			e->alpha ? " (x alpha)" : "", e->strength[0], e->strength[1], e->strength[2], e->strength[3], e->tint[0], e->tint[1], e->tint[2]);
}

/* ---------- the draws */

/* (HALO3_HOOK_SHINE_PAGE: a lightmap pass's or the shine pass's group of draws begins) its page, and the view's rays */
void h3_shine_page(void const *lightmap_bitmap, void const *camera, void const *frustum)
{
	unsigned long h3_shine_page_offset(void const *bitmap);
	float origin[3];

	h3shine.page_now = h3_shine_page_offset(lightmap_bitmap);
	if (camera && frustum && h3t4_halo3())
	{
		h3_obj8_view(camera, frustum, h3shine.rays, origin);
		h3shine.rays_known = TRUE;
	}
}

/* whether a draw is on the lightprobe page (its light's terms are kept) */
H3_ALIGN static boolean h3shine_on_page(void)
{
	return h3shine.page_now && h3shine.page_now == h3shine.page_offset && h3shine.rays_known;
}

/* the uniforms both programs share (u[38..42]: on, the texel's scale, debug; the page's region; the rays, the frame's
signs, the flip) and S0..S2 bound at units first..first + 2. FALSE: not drawable */
H3_ALIGN static boolean h3shine_common(float (*u)[4], int first, float on)
{
	static float debug = -1.0f, flip;
	int i;

	if (debug < 0.0f)
	{
		debug = env_float("HALO_H3_SHINE_DEBUG", 0.0f);
		flip = env_float("HALO_H3_OBJ8_FLIP", 0.0f);
	}
	for (i = 0; i < 3; i++)
		if (!h3t4_bind(first + i, h3shine.textures[i], 22))
			return FALSE;
	u[38][0] = on;
	u[38][1] = h3shine.texel_scale > 0.0f ? h3shine.texel_scale : 1.0f;
	u[38][2] = debug;
	memcpy(u[39], h3shine.region, sizeof(u[39]));
	for (i = 0; i < 3; i++)
	{
		u[40][i] = h3shine.rays[0][i];
		u[41][i] = h3shine.rays[1][i];
		u[42][i] = h3shine.rays[2][i];
	}
	u[40][3] = h3shine.frame_signs[0];
	u[41][3] = h3shine.frame_signs[1];
	u[42][3] = flip;
	return TRUE;
}

/* (h3_tex4_lightmap_pass, its slots bound and uniforms made) the relief lit by the texel's terms: S0..S2 at units 9..11
(tex13..15). FALSE: the relief as before */
H3_ALIGN static boolean h3shine_relief(float (*u)[4])
{
	if (!h3shine_draw_wanted() || !h3shine_on_page() || !h3shine_switch("HALO_H3_SHINE_DIFFUSE"))
		return FALSE;
	return h3shine_common(u, 9, 1.0f);
}

/* a plain record's material the pass draws: a specular model with a share of its own */
H3_ALIGN static struct h3o8_material const *h3shine_plain_material(struct h3t4_record const *r)
{
	struct h3o8_material const *m;

	if (!r || r->kind != _h3t4_plain || r->one_layer || r->object_tag_plus_one || !h3o8_materials || r - h3t4.records < 0 ||
		r - h3t4.records >= h3t4.record_count)
	{
		return NULL;
	}
	m = &h3o8_materials[r - h3t4.records];
	if (!m->valid || (m->model != 1 && m->model != 2) || !(m->specular > 0.0f) ||
		!(m->analytical > 0.0f || m->area > 0.0f || (m->environment && m->environment_share > 0.0f)))
	{
		return NULL;
	}
	return m;
}

/* a terrain record the pass reflects its cube for */
H3_ALIGN static struct h3shine_terrain const *h3shine_terrain_of(struct h3t4_record const *r)
{
	struct h3shine_terrain const *e;

	if (!r || r->kind != _h3t4_terrain || !h3shine_terrains || r - h3t4.records < 0 || r - h3t4.records >= h3t4.record_count ||
		!h3shine_switch("HALO_H3_SHINE_TERRAIN"))
	{
		return NULL;
	}
	e = &h3shine_terrains[r - h3t4.records];
	return e->valid && e->cube != NONE ? e : NULL;
}

/* (h3_tex4_texture_pass) whether the pass draws this material's area and environment share: its texture pass folds none.
A material whose environment is its own static cube keeps its folded share and gets the highlight alone (h3_shine_draw_begin) */
H3_ALIGN static boolean h3shine_takes_fold(struct h3t4_record const *r)
{
	struct h3o8_material const *m;

	return h3shine_pass_drawn() && (m = h3shine_plain_material(r)) != NULL && m->environment != 1;
}

/* (HALO3_HOOK_SHINE_REFLECTION, the engine's reflection pass) a material whose reflection the pass draws - a terrain's
own cube, a plain material's cluster cube -: not drawn there too */
int h3_shine_owns_reflection(void const *shader_environment)
{
	struct h3t4_record const *r;
	struct h3o8_material const *m;

	if (!h3t4_halo3() || !h3shine_pass_drawn() || !(r = h3t4_level_record_of(shader_environment)))
		return FALSE;
	return h3shine_terrain_of(r) != NULL || ((m = h3shine_plain_material(r)) != NULL &&
		(m->environment != 1 || h3t4_switch("HALO_H3_SHINE_STATIC_CUBES", FALSE)));
}

/* (the engine's specular lightmap pass, rasterizer_environment_halo2_specular_lightmap_draw) a plain material whose
highlight the pass draws: not drawn there too */
int h3_shine_owns_specular(void const *shader_environment)
{
	return h3t4_halo3() && h3shine_pass_drawn() && h3shine_plain_material(h3t4_level_record_of(shader_environment)) != NULL;
}

/* the pass: h2u (u[k] = h2u[k + 1]) 1..38 the texture pass's (h3t4_prepare: kind, layers, debug, detail multiplier; the base
scale, the bump scale; tint; the slots' transforms, curves, flags; the material colour; a terrain's transition and
layers); 39..43 the relief's (h3shine_common); 44 model, environment (0 none, 1 its own cube, 2 the cluster's), the
cube's side, the atlas's rows; 45 specular coefficient, roughness, analytical, area; 46 environment share, albedo blend,
fresnel steepness, normal power; 47 specular tint, glancing power; 48 fresnel colour, the cube's mip; 49 normal tint, the
cube's curve (0 the 360's); 50 glancing tint, the cube's texels x alpha x 256 (1) or as light (0); 51 env tint, area mode
(3 the tables, 1 the light along the reflection); 52 gains: highlight, reflection, area, bump; 53 a terrain's layers'
strengths; 54 the fold as the texture pass had it (rgb, w: by the mask), 55 the lightmap pass's light (1 the texel's
terms, 0 the lightmap's own), the cube's axes (0 the object rule, 1 the fitted terrain axes), whether the page holds the
texel's terms. Units: plain tex4 base, tex5 detail, tex6 detail 2, tex7 bump, tex8 detail bump; terrain tex4 blend map,
tex5..tex8 the layers' bases; both tex9..tex11 S0..S2, tex12 the cube (atlas), tex13 tex14 the area tables, tex15 S3 */
static char const h3shine_source[] =
	H3T4_SOURCE_HEAD
	"uniform sampler2D tex2;\n"
	H3SHINE_SOURCE_COMMON
	H3O8_TABLE_SOURCE(13)
	H3O8_TABLE_SOURCE(14)
	"vec3 g360(vec3 v) { vec3 k = v * 255.0; vec3 s = mix(mix(vec3(1.0), vec3(2.0), step(vec3(64.0), k)), mix(vec3(4.0), vec3(8.0), step(vec3(192.0), k)), step(vec3(96.0), k));\n"
	"	vec3 l = s * k - mix(mix(vec3(0.0), vec3(64.0), step(vec3(64.0), k)), mix(vec3(256.0), vec3(1024.0), step(vec3(192.0), k)), step(vec3(96.0), k));\n"
	"	return (l + l * s / 1024.0) / 1023.0; }\n"
	/* (a cube of the atlas along d - its y negated, or the fitted terrain axes -, the faces side by side in D3D's order,
	at a fixed mip, kept in its row; radiance = rgb (through the 360 curve) x alpha x 256, or rgb as light) */
	"vec3 cube_at(vec3 d, float lod, float row)\n"
	"{\n"
	"	if (h2u[44].z < 0.5 || row < 0.0) return vec3(0.0);\n"
	"	if (h2u[55].y > 0.5) d = vec3(-d.y, d.z, -d.x);\n"
	"	d.y = -d.y;\n"
	"	vec3 a = abs(d); float face, ma; vec2 st;\n"
	"	if (a.x >= a.y && a.x >= a.z) { ma = a.x; face = d.x > 0.0 ? 0.0 : 1.0; st = vec2(d.x > 0.0 ? -d.z : d.z, -d.y); }\n"
	"	else if (a.y >= a.z) { ma = a.y; face = d.y > 0.0 ? 2.0 : 3.0; st = vec2(d.x, d.y > 0.0 ? d.z : -d.z); }\n"
	"	else { ma = a.z; face = d.z > 0.0 ? 4.0 : 5.0; st = vec2(d.z > 0.0 ? d.x : -d.x, -d.y); }\n"
	"	vec2 uv = st / max(ma, 1e-6) * 0.5 + 0.5;\n"
	"	float ls = max(h2u[44].z / exp2(lod), 1.0);\n"
	"	uv = clamp(uv, vec2(0.5 / ls), vec2(1.0 - 0.5 / ls));\n"
	"	vec4 c = textureLod(tex12, vec2((face + uv.x) / 6.0, (row + uv.y) / max(h2u[44].w, 1.0)), lod);\n"
	"	vec3 rgb = h2u[49].w < 0.5 ? g360(c.rgb) : c.rgb;\n"
	"	return h2u[50].w > 0.5 ? rgb * c.a * 256.0 : rgb;\n"
	"}\n"
	"void main()\n"
	"{\n"
	"	vec2 uv = xT0.xy / (h2u[2].zw * h2u[2].xy);\n"
	"	vec3 place = sh_place();\n"
	"	vec3 dp1 = dFdx(place), dp2 = dFdy(place);\n"
	"	vec2 e1 = dFdx(uv), e2 = dFdy(uv);\n"
	"	vec3 v = -normalize(place);\n"
	"	vec3 c = texture(tex2, xT2.xy * texture_scale[2].xy).rgb;\n"
	"	float s = h2u[39].y;\n"
	"	vec3 E0 = c * c / (s * s);\n"
	"	vec2 su = xT2.xy * h2u[40].xy + h2u[40].zw;\n"
	"	bool page = h2u[55].w > 0.5 && su.x >= 0.0 && su.y >= 0.0 && su.x <= 1.0 && su.y <= 1.0;\n"
	"	vec4 s0 = textureLod(tex9, su, 0.0), s1 = textureLod(tex10, su, 0.0), s2 = textureLod(tex11, su, 0.0);\n"
	"	vec3 n0 = s0.xyz * 2.0 - 1.0;\n"
	"	page = page && dot(n0, n0) > 0.04;\n"
	"	float gv = dot(n0, n0) > 0.5625 ? 1.0 : -1.0;\n"
	"	n0 = page ? normalize(n0) : normalize(cross(dp1, dp2)) * (dot(cross(dp1, dp2), v) < 0.0 ? -1.0 : 1.0);\n"
	"	vec3 albedo, n = n0, t = vec3(0.0, 0.0, 1.0);\n"
	"	float mask = 1.0, share_mask = 1.0;\n"
	"	vec4 w = vec4(0.0);\n"
	"	vec4 ba = vec4(1.0);\n"
	"	if (h2u[1].x > 1.5)\n"
	"	{\n"
	"		w = weights(texture(tex4, xf(0, uv)));\n"
	"		vec4 b0 = has(1) > 0.5 ? texture(tex5, xf(1, uv)) : vec4(0.0), b1 = has(5) > 0.5 ? texture(tex6, xf(5, uv)) : vec4(0.0);\n"
	"		vec4 b2 = has(9) > 0.5 ? texture(tex7, xf(9, uv)) : vec4(0.0), b3 = has(13) > 0.5 ? texture(tex8, xf(13, uv)) : vec4(0.0);\n"
	"		albedo = w.x * lin(b0.rgb, 1) + w.y * lin(b1.rgb, 5) + w.z * lin(b2.rgb, 9) + w.w * lin(b3.rgb, 13);\n"
	"		ba = vec4(b0.a, b1.a, b2.a, b3.a);\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		vec4 bt = texture(tex4, xf(0, uv));\n"
	"		vec4 dt = has(1) > 0.5 ? texture(tex5, xf(1, uv)) : vec4(1.0);\n"
	"		vec4 d2 = has(2) > 0.5 ? texture(tex6, xf(2, uv)) : vec4(1.0);\n"
	"		vec3 detail = (has(1) > 0.5 ? lin(dt.rgb, 1) : vec3(has(1) > 0.1 ? 1.0 / h2u[1].w : 1.0)) * (has(2) > 0.5 ? lin(d2.rgb, 2) * h2u[1].w : vec3(1.0));\n"
	"		albedo = lin(bt.rgb, 0) * detail;\n"
	"		mask = h2u[33].z > 0.5 ? clamp(bt.a * dt.a * d2.a * h2u[33].w, 0.0, 1.0) : 1.0;\n"
	/* (the reflection's and the area light's mask: the base's alpha where the level's share of them was folded by it -
	the make's own reading of the material's specular mask, h3_level.c material_env_share -, else the template's) */
	"		share_mask = h2u[54].w > 0.5 ? clamp(bt.a * dt.a * d2.a * h2u[33].w, 0.0, 1.0) : mask;\n"
	"		if (has(3) > 0.5 && h2u[52].w > 0.0)\n"
	"		{\n"
	"			vec2 b = texture(tex7, xf(3, uv)).rg * 2.0 - 1.0;\n"
	"			float bz = sqrt(max(1.0 - dot(b, b), 0.0));\n"
	"			if (has(4) > 0.5) b += texture(tex8, xf(4, uv)).rg * 2.0 - 1.0;\n"
	"			t = normalize(vec3(b * h2u[52].w, bz) + vec3(0.0, 0.0, 1e-5));\n"
	"			n = sh_bent(n0, t, dp1, dp2, e1, e2, gv);\n"
	"		}\n"
	"	}\n"
	"	albedo = clamp(albedo * h2u[1].w * h2u[3].rgb, 0.0, 1.0);\n"
	/* (the diffuse light as the earlier passes drew it: the lightmap pass's - the texel's light at the bent normal, or the
	lightmap's own -, times its colour) */
	"	vec3 E = page && h2u[55].x > 0.5 ? min(sh_irradiance(n, n0, E0, s0, s1, s2), vec3(1.0 / (s * s))) : E0;\n"
	"	E *= h2u[32].rgb * h2u[32].rgb;\n"
	"	vec3 D = albedo * E;\n"
	"	vec3 S = vec3(0.0), shown_env = vec3(0.0), shown_area = vec3(0.0), specular = vec3(0.0);\n"
	"	float row = -1.0;\n"
	"	if (!page)\n"
	/* (a page of per-vertex light: the fold the texture pass drew before) */
	"		S = h2u[54].rgb * (h2u[54].w > 0.5 ? mask : 1.0) * E;\n"
	"	else\n"
	"	{\n"
	/* (the texel's light as the probe terms the object program takes: L0, the linear terms less the dominant light, the
	dominant direction and intensity) */
	"		vec3 d = sh_dir(s1), C = sh_lobe(s2), I = C / 0.281, b = sh_linear(s0, s1, s2);\n"
	"		vec3 R0 = sh_rest(n0, E0, s1, s2), hue = sh_hue(R0, E0);\n"
	"		vec3 A = hue * max(dot(R0, vec3(0.2126, 0.7152, 0.0722)) - dot(b, n0), 0.0);\n"
	"		vec3 L0 = A * (3.1415926535 / 0.886227) + 0.2820948 * I;\n"
	"		vec3 Lx = -(3.1415926535 / 1.023328) * hue * b.x, Ly = -(3.1415926535 / 1.023328) * hue * b.y, Lz = -(3.1415926535 / 1.023328) * hue * b.z;\n"
	"		vec3 rd = reflect(-v, n);\n"
	"		float nv = max(dot(n, v), 0.0);\n"
	"		if (h2u[44].y > 1.5) { ivec2 size = textureSize(tex15, 0); row = floor(texelFetch(tex15, min(ivec2(su * vec2(size)), size - 1), 0).r * 255.0 + 0.5) - 1.0; }\n"
	"		else if (h2u[44].y > 0.5) row = 0.0;\n"
	"		if (h2u[1].x > 1.5)\n"
	"		{\n"
	/* (a terrain: its own cube by its layers' strengths and masks, its colour, x the light on the surface) */
	"			float strength = dot(w * ba, h2u[53]);\n"
	"			shown_env = cube_at(rd, 0.0, row) * h2u[51].rgb * strength * E * h2u[52].y;\n"
	"		}\n"
	"		else\n"
	"		{\n"
	"			int model = int(h2u[44].x + 0.5);\n"
	"			float steep = h2u[46].z >= 0.0 ? h2u[46].z : 5.0;\n"
	"			float edge = pow(1.0 - nv, steep);\n"
	"			vec3 l = d;\n"
	"			vec3 h = normalize(v + l);\n"
	"			float nh = max(dot(n, h), 0.001), vh = max(dot(v, h), 0.001), nl = dot(n, l), nvr = dot(n, v);\n"
	"			vec3 tm = mix(h2u[49].rgb, h2u[50].rgb, edge);\n"
	"			vec3 f0 = model == 2 ? mix(tm, albedo, h2u[46].y) : mix(h2u[48].rgb, albedo, h2u[46].y);\n"
	/* (the highlight cap: 1 + min(n . the light's linear direction, 0.282 x the mean L0)) */
	"			vec3 lw = vec3(0.2126, 0.7152, 0.0722);\n"
	"			vec3 Ll = vec3(dot(Lx, lw), dot(Ly, lw), dot(Lz, lw));\n"
	"			vec3 ld = dot(Ll, Ll) > 1e-12 ? -normalize(Ll) : d;\n"
	"			float cap = max(1.0 + min(dot(n, ld), max(0.282 * (L0.r + L0.g + L0.b) / 3.0, 0.001)), 0.0);\n"
	"			if (model == 1)\n"
	"			{\n"
	"				vec3 fc = clamp(f0, vec3(0.0), vec3(0.999));\n"
	"				vec3 sf = sqrt(fc), eta = (1.0 + sf) / max(1.0 - sf, vec3(0.001));\n"
	"				vec3 gg = sqrt(max(eta * eta - 1.0 + vh * vh, vec3(0.0)));\n"
	"				vec3 fa = (gg - vh) / max(gg + vh, vec3(1e-4)), fb = (vh * (gg + vh) - 1.0) / max(vh * (gg - vh) + 1.0, vec3(1e-4));\n"
	"				vec3 fresnel = 0.5 * fa * fa * (1.0 + fb * fb);\n"
	"				float m = max(h2u[45].y, 0.05), m2 = m * m, c2 = nh * nh;\n"
	"				float dd = exp((c2 - 1.0) / (m2 * c2)) / (m2 * c2 * c2);\n"
	"				float g = min(1.0, 2.0 * nh * min(max(nvr, 0.0), max(nl, 0.0)) / vh);\n"
	"				vec3 lobe = nl > 0.0 && nvr > 0.0 ? fresnel * dd * g / (3.14159 * nvr) : vec3(0.0);\n"
	"				specular = min(lobe, vec3(cap)) * I * h2u[47].rgb * h2u[45].z;\n"
	"			}\n"
	"			else\n"
	"			{\n"
	"				float power = max(mix(h2u[46].w, h2u[47].w, edge), 1.0);\n"
	"				float lobe = nl > 0.0 ? min(pow(nh, power) * max(nl, 0.0), cap) : 0.0;\n"
	"				specular = mix(tm, albedo, h2u[46].y) * h2u[45].z * I * lobe;\n"
	"			}\n"
	"			specular *= h2u[45].x * mask * h2u[52].x;\n"
	/* (the area light: the tables (cook_torrance) or the light along the reflection; then the reflection x it) */
	"			float ww = 0.35 + 0.65 * max(dot(rd, d), 0.0);\n"
	"			vec3 area = f0 * max(A + hue * dot(b, rd) + C * max(dot(rd, d), 0.0), vec3(0.0));\n"
	"			if (h2u[51].w > 2.5 && model != 2)\n"
	"			{\n"
	"				float sv = sqrt(max(1.0 - nv * nv, 0.0));\n"
	"				vec2 tuv = vec2(sv + 1.0 / 64.0, max(h2u[45].y, 0.05));\n"
	"				vec3 Tc = table13_at(tuv), Td = table14_at(tuv);\n"
	"				vec3 tg = v - n * dot(n, v); tg = dot(tg, tg) > 1e-8 ? normalize(tg) : vec3(0.0);\n"
	"				vec3 lnn = -(n.x * Lx + n.y * Ly + n.z * Lz), lt = -(tg.x * Lx + tg.y * Ly + tg.z * Lz);\n"
	"				vec3 Sc = max(Tc.x * L0 + ww * (Tc.y * lnn + Tc.z * lt), vec3(0.0));\n"
	"				vec3 Sd = max(Td.x * L0 + ww * (Td.y * lnn + Td.z * lt), vec3(0.0));\n"
	"				area = f0 * Sc + (1.0 - f0) * 0.01 * Sd;\n"
	"			}\n"
	"			if (model == 2)\n"
	"				area = f0 * 0.443 * max(L0.r - 0.89 * dot(rd, vec3(Lx.r, Ly.r, Lz.r) - 0.4886025 * d * I.r), 0.0);\n"
	"			vec3 st = model == 2 ? vec3(1.0) : h2u[47].rgb;\n"
	/* (the strengths: the level's (h2u[53].x 0) - the reflection the cube's colour along the reflection x specular coefficient
	x environment contribution x env tint x the reflectance at this view (two-lobe: normal to glancing tint, cook-torrance:
	specular tint to fresnel colour, by (1 - n.v) to the steepness), the area light specular coefficient x area contribution x
	the face-on tint, each held to 1 and x the light on the surface: the shares the level's own draws were matched to the
	original at, now spread by the cube and the view; or the object program's (1): x its area light) */
	"			if (h2u[53].x < 0.5)\n"
	"			{\n"
	"				vec3 reflectance = model == 2 ? tm : mix(h2u[47].rgb, h2u[48].rgb, edge);\n"
	"				vec3 kenv = min(h2u[45].x * h2u[46].x * h2u[51].rgb * reflectance, vec3(1.0));\n"
	"				vec3 karea = min(h2u[45].x * h2u[45].w * (model == 2 ? h2u[49].rgb : h2u[47].rgb), vec3(1.0));\n"
	"				if (h2u[44].y > 0.5)\n"
	"					shown_env = cube_at(rd, h2u[48].w, row) * kenv * E * share_mask * h2u[52].y;\n"
	"				shown_area = karea * E * share_mask * h2u[52].z;\n"
	"			}\n"
	"			else\n"
	"			{\n"
	"				if (h2u[44].y > 0.5)\n"
	"					shown_env = cube_at(rd, h2u[48].w, row) * h2u[51].rgb * h2u[46].x * mask * h2u[45].x * max(area * st, vec3(0.001)) * h2u[52].y;\n"
	"				shown_area = mask * h2u[45].x * st * h2u[45].w * max(area, vec3(0.0)) * h2u[52].z;\n"
	"			}\n"
	"		}\n"
	"		S = specular + shown_env + shown_area;\n"
	"	}\n"
	"	float dbg = h2u[39].z;\n"
	"	if (dbg > 9.5 && dbg < 10.5) { float id = h2u[55].z; fragment_color = vec4(mod(id, 8.0), mod(floor(id / 8.0), 8.0), floor(id / 64.0), 16.0) / 16.0; return; }\n"
	/* (1..4 and 9: the relief's views - this pass draws nothing; 11 and past: nothing, the relief as it draws) */
	"	if (dbg > 0.5 && (dbg < 4.5 || dbg > 8.5)) { fragment_color = vec4(0.0, 0.0, 0.0, 1.0); return; }\n"
	"	if (dbg > 0.5)\n"
	"	{\n"
	"		vec3 o = dbg < 1.5 ? n * 0.5 + 0.5 : dbg < 2.5 ? vec3(dot(E, vec3(0.333)) / max(dot(E0, vec3(0.333)), 1e-4) * 0.5) : dbg < 3.5 ? n0 * 0.5 + 0.5 :\n"
	"			dbg < 4.5 ? sh_dir(s1) * 0.5 + 0.5 : dbg < 5.5 ? specular : dbg < 6.5 ? shown_env : dbg < 7.5 ? shown_area : vec3(fract(row * 0.37), fract(row * 0.61), row < 0.0 ? 1.0 : 0.0);\n"
	"		fragment_color = vec4(dbg < 4.5 || dbg > 7.5 ? o : sqrt(max(o, vec3(0.0))), 1.0);\n"
	"		return;\n"
	"	}\n"
	"	S = max(S, vec3(0.0));\n"
	"	fragment_color = vec4(sqrt(D + S) - sqrt(D), 1.0);\n"
	"}\n";

H3_ALIGN static char const *h3shine_pass_source(void)
{
	return h3shine_source;
}

static float h3shine_uniforms[H3SHINE_UNIFORMS][4];
static boolean h3shine_pass_on;

/* (rasterizer_environment_shine_begin) whether the pass is drawn at all */
int h3_shine_pass_wanted(void)
{
	return h3t4_halo3() && h3t4.records && h3shine_pass_drawn();
}

/* (rasterizer_environment_shine_draw, its draw's lightmap stage set) the pass's program and textures for a material: TRUE
drawn. material_color: the lightmap pass's colour (ARGB); bump_scale: the T0 coordinates' scale; self_illumination_map: the
shader's (the lightmap pass's relief is not drawn over one, h3_tex4_lightmap_pass) */
int h3_shine_draw_begin(void const *shader_environment, unsigned long material_color, float const *bump_scale, short self_illumination_map,
	float time)
{
	struct h3t4_record const *r;
	struct h3o8_material const *m = NULL;
	struct h3shine_terrain const *e = NULL;
	struct h2_material_extension const *extension;
	float (*u)[4] = h3shine_uniforms;
	static int const terrain_slots[5] = { 0, 1, 5, 9, 13 };
	static int const plain_slots[5] = { 0, 1, 2, 3, 4 };
	static float gains[4] = { -1.0f, 0.0f, 0.0f, 0.0f }, area_mode;
	boolean page = h3shine_on_page();
	int i;

	h3shine_pass_on = FALSE;
	if (!(r = h3t4_level_record_of(shader_environment)))
		return FALSE;
	if (r->kind == _h3t4_terrain)
	{
		if (!page || !(e = h3shine_terrain_of(r)) || !h3shine_switch("HALO_H3_SHINE_ENV"))
			return FALSE;
	}
	else if (!(m = h3shine_plain_material(r)))
		return FALSE;
	if (!h3t4_prepare(r, r->kind == _h3t4_terrain ? terrain_slots : plain_slots, 5, time))
		return FALSE;
	memcpy(u, h3t4_uniforms, sizeof(h3t4_uniforms));
	memset(u[38], 0, sizeof(float[4]) * (H3SHINE_UNIFORMS - 38));
	if (!h3shine_common(u, 5, 1.0f))
	{
		halo_custom_fragment_extra(-1, 0, 0);
		return FALSE;
	}
	if (gains[0] < 0.0f)
	{
		gains[0] = h3shine_switch("HALO_H3_SHINE_SPECULAR") ? 1.0f : 0.0f;
		gains[1] = h3shine_switch("HALO_H3_SHINE_ENV") ? 1.0f : 0.0f;
		gains[2] = h3shine_switch("HALO_H3_SHINE_AREA") ? 1.0f : 0.0f;
		gains[3] = env_float("HALO_H3_OBJ8_BUMP", 1.0f);
		area_mode = env_float("HALO_H3_OBJ8_AREA_MODE", 3.0f);
	}
	u[1][2] = bump_scale && bump_scale[0] != 0.0f ? bump_scale[0] : 1.0f;
	u[1][3] = bump_scale && bump_scale[1] != 0.0f ? bump_scale[1] : 1.0f;
	u[31][0] = (float)((material_color >> 16) & 255) / 255.0f;
	u[31][1] = (float)((material_color >> 8) & 255) / 255.0f;
	u[31][2] = (float)(material_color & 255) / 255.0f;
	memcpy(u[51], gains, sizeof(gains));
	/* (the lightmap pass's light: the texel's terms where its relief drew them) */
	extension = h2_material_extension_get(shader_environment);
	u[54][0] = page && h3shine_switch("HALO_H3_SHINE_DIFFUSE") && h3t4_switch("HALO_H3_TEX4_RELIEF", TRUE) && extension &&
		(extension->flags & _h2_material_relative_bump_bit) && (self_illumination_map == NONE || (extension->flags & _h2_material_glow_added_bit)) &&
		(r->kind == _h3t4_terrain || r->texture[3] != NONE) ? 1.0f : 0.0f;
	u[54][1] = env_float("HALO_H3_SHINE_TERRAIN_AXES", 0.0f) > 0.5f ? 1.0f : 0.0f;
	u[54][2] = (float)(r - h3t4.records);
	u[54][3] = page ? 1.0f : 0.0f;
	u[50][3] = area_mode;
	if (e)
	{
		u[43][1] = 1.0f;
		u[52][0] = e->strength[0], u[52][1] = e->strength[1], u[52][2] = e->strength[2], u[52][3] = e->strength[3];
		for (i = 0; i < 3; i++)
			u[50][i] = e->tint[i];
		if (h3t4_bind(8, e->cube, 4))
		{
			u[43][2] = (float)e->side;
			u[43][3] = 1.0f;
			u[48][3] = h3t4_curve(e->cube);
			u[49][3] = e->alpha ? 1.0f : 0.0f;
		}
	}
	else
	{
		u[43][0] = (float)m->model;
		u[44][0] = m->specular, u[44][1] = m->roughness, u[44][2] = m->analytical, u[44][3] = m->area;
		u[45][0] = m->environment_share, u[45][1] = m->albedo_blend, u[45][2] = m->steepness, u[45][3] = m->normal_power;
		u[46][3] = m->glancing_power;
		for (i = 0; i < 3; i++)
		{
			u[46][i] = m->specular_tint[i];
			u[47][i] = m->fresnel_colour[i];
			u[48][i] = m->normal_tint[i];
			u[49][i] = m->glancing_tint[i];
			u[50][i] = m->env_tint[i];
			u[53][i] = r->add * r->add_colour[i];
		}
		u[53][3] = r->add_by_alpha ? 1.0f : 0.0f;
		/* (the strengths' rule: the level's, or the object program's - HALO_H3_SHINE_STRENGTH=object) */
		u[52][0] = HALO_ENV_TICK("HALO_H3_SHINE_STRENGTH") && !strcmp(HALO_ENV_TICK("HALO_H3_SHINE_STRENGTH"), "object") ? 1.0f : 0.0f;
		u[47][3] = 4.0f * m->env_roughness_scale * m->roughness;
		/* (the reflection: the atlas with each texel's row. A material's own static cube is not drawn: drawn by the level's
		strengths, Narrows' dark walls (chill_wall02pp: albedo under 0.1, environment contribution 1.5, the icy chill_blue
		cube) read 15 times their diffuse light where the original's are dark, so such a material keeps the share its texture
		pass folds and the engine's own reflection, and takes the highlight alone. HALO_H3_SHINE_STATIC_CUBES=1: drawn here) */
		if (m->environment == 1 && !h3t4_switch("HALO_H3_SHINE_STATIC_CUBES", FALSE))
		{
			u[51][1] = u[51][2] = 0.0f;
			u[53][0] = u[53][1] = u[53][2] = 0.0f;
		}
		else if (m->environment == 1 && m->static_cube != NONE && h3t4_bind(8, m->static_cube, 4))
		{
			u[43][1] = 1.0f;
			u[43][2] = (float)m->static_side;
			u[43][3] = 1.0f;
			u[48][3] = h3t4_curve(m->static_cube);
			u[49][3] = m->static_alpha ? 1.0f : 0.0f;
		}
		else if (m->environment == 2 && h3shine.cubes != NONE && h3shine.textures[3] != NONE && h3t4_bind(8, h3shine.cubes, 4) &&
			h3t4_bind(11, h3shine.textures[3], 13))
		{
			u[43][1] = 2.0f;
			u[43][2] = (float)h3shine.cube_side;
			u[43][3] = (float)h3shine.cube_rows;
			u[48][3] = 0.0f;
			u[49][3] = 1.0f;
		}
		if (u[50][3] > 2.5f && m->model != 2 && !h3cube_tables_bind())
			u[50][3] = 1.0f;
	}
	/* (HALO_H3_SHINE_LOG=1: each material the pass draws, once) */
	if (getenv("HALO_H3_SHINE_LOG") && r - h3t4.records < H3T4_MAXIMUM_RECORDS)
	{
		static unsigned long logged_generation;
		static unsigned char *logged;

		if (!logged)
			logged = calloc(H3T4_MAXIMUM_RECORDS, 1);
		if (logged && logged_generation != h3t4.generation)
			memset(logged, 0, H3T4_MAXIMUM_RECORDS), logged_generation = h3t4.generation;
		if (logged && !logged[r - h3t4.records])
		{
			logged[r - h3t4.records] = 1;
			platform_log("h3 shine: %s (record %ld): kind %d page %d model %.0f environment %.0f (side %.0f rows %.0f) specular %.3f roughness %.3f "
				"analytical %.3f area %.3f environment %.3f, lightmap light %.0f", r->name, (long)(r - h3t4.records), (int)r->kind, (int)page, u[43][0],
				u[43][1], u[43][2], u[43][3], u[44][0], u[44][1], u[44][2], u[44][3], u[45][0], u[54][0]);
		}
	}
	halo_custom_fragment_program(h3shine_source, &u[0][0], H3SHINE_UNIFORMS);
	h3t4.in_record_draw = TRUE;
	h3shine_pass_on = TRUE;
	return TRUE;
}

/* (after the draw) the translated programs again */
void h3_shine_draw_end(void)
{
	if (!h3shine_pass_on)
		return;
	h3shine_pass_on = FALSE;
	h3t4.in_record_draw = FALSE;
	halo_custom_fragment_program(NULL, NULL, 0);
	halo_custom_fragment_extra(-1, 0, 0);
}
