/*
H3_WEAPONS.C

Halo 3's weapons made into this engine's, as h2_weapons.c makes Halo 2's
(h2_level.c compiles this file after it, as a part of itself: it fills
h2_weapons.c's struct h2w_weapon and uses its models, graphs and tag
writing; built alone it is empty). Switch: HALO_H3_WEAPONS=1 (off by
default; PC for now, the Halo 3 maps read whole as h3_animation.c's).

What a Halo 3 weapon is made of, each from the player's own MCC Halo 3
maps (the map HALO_H3_WEAPONS_MAP names, else the first of H3_SPARTAN_MAPS
that holds the weapon; the pages of shared.map beside it):
- its world model and its first-person model: Halo 3 render models (mode)
  read on their own bones by h3_spartan.c's reader (h3_model_read) - the
  first-person model the Spartan's arms (mp_masterchief\fp\fp) and the
  weapon's own first-person model as one, as Halo 2's is made - their
  materials this engine's model shaders with the bitmaps h3_spartan.c
  makes (base, multipurpose, detail, bump);
- its first-person animations: the Spartan's graph for the weapon (the
  weap's first person block's jmad) opened as an h2_animation.h source
  (h3_animation_source_open: the animations' data gathered from the pages in
  one pass), each "first_person:<state>" animation decoded with h2_weapons.c's
  codec reader - Halo 3's codecs are Halo 2's - into this engine's frames
  (h2w_animation_make), in the slots first_person_weapons.c plays;
- the weapon itself: the kit stand-in the Halo 2 weapon of the same
  collection is made on, with Halo 3's values where they map: magazine,
  rate of fire, burst (shots a fire, recovery), error, zoom, aim assist,
  melee; its projectile the stand-in's with Halo 3's speed, range and damage
  (h3_weapons_damage_write: the impact damage's bounds and flags from the
  jpt!, the stand-in's material response kept).

Layouts (read against the owner's zanzibar.map and guardian.map:
~/halo-test-out/h3-anim/AUDIT.md "M-B2 probe", probe_barrels.txt,
probe_proj_jpt_mb2.txt - the field names Halo 2's where every weapon's values
agree with Halo 2's meaning, else "?" and left alone):
- weap: 0x34 hlmt (its render model at the hlmt's 0); 0x240 melee pyramid
  (width, height, depth); 0x24C melee damage jpt!, 0x25C melee response;
  0x31E zoom levels, 0x320/0x324 magnification; 0x328 autoaim angle, 0x32C
  range, 0x334 magnetism angle, 0x338 range; 0x3DC weapon class sid, 0x3E0
  weapon name sid (the animation label); 0x3FC first person block (0x20: mode,
  jmad at 0x10; [0] the Spartan's); 0x424 magazines (0x80: 6 initial, 8
  maximum, 0xA loaded, 0xC reserve, 0x10 reload time, 0x14 reloaded); 0x430
  triggers (0x30: 6 behavior, 8 primary barrel); 0x43C barrels (0x130: 0
  flags, 4/8 rounds a second, 0xC/0x10 its rise and fall, 0x1C/0x1E shots a
  fire, 0x20 recovery, 0x24 soft recovery, 0x28 magazine, 0x2A rounds a shot,
  0x2E rounds between tracers, 0x38/0x3C error rise and fall, dual wielded
  0x54/0x58 error times, 0x64 minimum, 0x68/0x6C angles, 0x70 damage scale;
  0x74 distribution function, 0x76 projectiles a shot, 0x78 distribution
  angle, 0x7C minimum error, 0x80/0x84 error angle at 0 and 1, 0x98 proj,
  0xE0 illumination recovery, 0xE4 heat a round, 0xE8 age a round, 0xF4/0xF8
  recoil angles, 0xFC/0x100 times, 0x104 curve, 0x128 firing effects) - Halo
  2's barrel from its error on, 0xC further;
- proj: 0xF8 flags, 0xFC timer starts, 0x100 collision radius, 0x104 arming
  time, 0x108 danger radius, 0x10C/0x110 timer, 0x114 minimum velocity, 0x118
  maximum range (the rocket's 175, Halo 2's), 0x1F0 impact damage, 0x224 air
  gravity scale, 0x228/0x22C air damage range (the rocket's 0..150, Halo 2's),
  0x230 water gravity, 0x234/0x238 water damage range, 0x23C/0x240 initial and
  final velocity, 0x244/0x248 guided angular velocity, 0x24C/0x250
  acceleration range - Halo 2's projectile 0xC0 further;
- jpt!: Halo 2's to 0x48 (0x14 flags - bit 1 headshots -, 0x1C minimum, 0x20
  and 0x24 bounds, 0x40 instantaneous acceleration), 0x50 category sid.
*/

#ifdef H2_LEVEL_INTERNAL

#include "h3_cache.h"
#include "h3_spartan.h"
#include "h3_animation.h"

/* ---------- constants */

enum
{
	H3W_WEAP_MODEL = 0x34,
	H3W_WEAP_MELEE_PYRAMID = 0x240,
	H3W_WEAP_MELEE_DAMAGE = 0x24C,
	H3W_WEAP_MELEE_RESPONSE = 0x25C,
	H3W_WEAP_ZOOM_LEVELS = 0x31E,
	H3W_WEAP_ZOOM = 0x320,
	H3W_WEAP_AUTOAIM = 0x328,
	H3W_WEAP_LABEL = 0x3E0,
	H3W_WEAP_FIRST_PERSON = 0x3FC,
	H3W_FIRST_PERSON_SIZE = 0x20,
	H3W_WEAP_MAGAZINES = 0x424,
	H3W_MAGAZINE_SIZE = 0x80,
	H3W_WEAP_TRIGGERS = 0x430,
	H3W_TRIGGER_SIZE = 0x30,
	H3W_WEAP_BARRELS = 0x43C,
	H3W_BARREL_SIZE = 0x130,
	H3W_BARREL_PROJECTILE = 0x98,
	H3W_FIRING_EFFECTS = 0x128,
	H3W_FIRING_EFFECT_SIZE = 0x44,

	H3W_PROJ_FLAGS = 0xF8,
	H3W_PROJ_TIMER_STARTS = 0xFC,
	H3W_PROJ_COLLISION_RADIUS = 0x100,
	H3W_PROJ_ARMING_TIME = 0x104,
	H3W_PROJ_DANGER_RADIUS = 0x108,
	H3W_PROJ_TIMER = 0x10C,
	H3W_PROJ_MINIMUM_VELOCITY = 0x114,
	H3W_PROJ_MAXIMUM_RANGE = 0x118,
	H3W_PROJ_IMPACT_DAMAGE = 0x1F0,
	H3W_PROJ_AIR_GRAVITY = 0x224,
	H3W_PROJ_AIR_DAMAGE_RANGE = 0x228,
	H3W_PROJ_WATER_GRAVITY = 0x230,
	H3W_PROJ_WATER_DAMAGE_RANGE = 0x234,
	H3W_PROJ_VELOCITY = 0x23C,
	H3W_PROJ_GUIDED = 0x244,
	H3W_PROJ_ACCELERATION_RANGE = 0x24C,

	H3W_JPT_FLAGS = 0x14,
	H3W_JPT_DAMAGE = 0x1C,
	H3W_JPT_ACCELERATION = 0x40,
	H3W_JPT_CATEGORY = 0x50,

	/* Halo 3's render model (h3_spartan.c's MODE_* and its nodes: 0x60 each,
	name, parent at 4, default translation 0xC, rotation 0x18, scale 0x28, the
	inverse of its default 0x2C - forward, left, up, position; marker groups
	0x3C, 0x10 each, markers 0x24 each: node at 2, translation 4, rotation 0x10) */
	H3W_MODE_NODES = 0x30,
	H3W_MODE_NODE_SIZE = 0x60,
	H3W_MODE_MARKER_GROUPS = 0x3C,
	H3W_MODE_MARKER_GROUP_SIZE = 0x10,
	H3W_MODE_MARKER_SIZE = 0x24,

	H3W_MAXIMUM_BITMAPS = 256,
};

#define H3W_ARMS_MODES { "objects\\characters\\masterchief\\mp_masterchief\\fp\\fp", "objects\\characters\\masterchief\\fp\\fp" }

/* ---------- structures */

/* the Halo 3 weapons made: the collection (h2w_kinds') each stands in
for - what the level hands out and what the multiplayer start gives -
and Halo 3's weapon. (A Halo 2 level places no assault rifle: it takes the
SMG's places, a stand-in placement for the test; a Halo 3 level's own
placements are h3_level.c's) */
static struct
{
	char const *collection;
	char const *h3;
} const h3w_kinds[] =
{
	{ "smg", "objects\\weapons\\rifle\\assault_rifle\\assault_rifle" },
	{ "battle_rifle", "objects\\weapons\\rifle\\battle_rifle\\battle_rifle" },
	{ "magnum", "objects\\weapons\\pistol\\magnum\\magnum" },
};
#define H3W_KIND_COUNT ((long)(sizeof(h3w_kinds) / sizeof(h3w_kinds[0])))

/* what a Halo 3 weapon keeps beside h2w_weapon's fields */
struct h3w_weapon
{
	long h3_kind;
	char label[32];             /* its animation label (the weap's weapon name sid) */
	char h3_name[64];
	/* its bullet's damage (the jpt!): minimum, lower and upper bound,
	instantaneous acceleration, flags, category */
	float damage[4];
	unsigned long damage_flags;
	char category[32];
	float maximum_range;
};

/* a bitmap made for the build from a Halo 3 one, by name (the same map on the
first-person and the world model made once) */
static struct
{
	long count;
	struct { char name[H3_SPARTAN_NAME_SIZE]; long bitmap; } made[H3W_MAXIMUM_BITMAPS];
} h3w_bitmaps;

/* ---------- private code: helpers */

H2_ALIGN static boolean h3_weapons_on(void)
{
	char const *setting = getenv("HALO_H3_WEAPONS");

	return setting && atoi(setting) > 0;
}

/* this engine's marker and node names are spaced, Halo 3's underscored */
H2_ALIGN static void h3w_name(struct h3_cache *cache, unsigned long sid, char *out, long size)
{
	char const *text = h3_cache_string(cache, sid);
	char *p;

	snprintf(out, (size_t)size, "%s", text && text[0] ? text : "node");
	for (p = out; *p; p++)
	{
		if (*p == '_')
			*p = ' ';
	}
}

/* the Halo 3 map read: HALO_H3_WEAPONS_MAP's, else HALO_H3_ANIMATION_MAP's,
else the first of H3_SPARTAN_MAPS that holds the first weapon */
H2_ALIGN static struct h3_cache *h3w_cache_open(char *why, long why_size)
{
	static char const *const maps[] = H3_SPARTAN_MAPS;
	char directory[256];
	char const *named = getenv("HALO_H3_WEAPONS_MAP");
	unsigned long i;

	if (!named)
		named = getenv("HALO_H3_ANIMATION_MAP");
	if (!h3_spartan_maps_directory(directory, sizeof(directory)))
	{
		snprintf(why, (size_t)why_size, "no Halo 3 maps in the content folder");
		return NULL;
	}
	for (i = 0; i < (named ? 1 : sizeof(maps) / sizeof(maps[0])); i++)
	{
		struct h3_cache *cache = h3_cache_open(directory, named ? named : maps[i], why, why_size);

		if (cache && h3_cache_find_tag(cache, 'weap', h3w_kinds[0].h3) != NONE)
			return cache;
		if (cache)
			h3_cache_close(cache);
	}
	snprintf(why, (size_t)why_size, "no Halo 3 map found holds the weapons");
	return NULL;
}

/* ---------- private code: models */

/* a material of a Halo 3 model (h3_spartan.c's) as one of the build's
shaders: this engine's model shader with its maps (made the build's bitmaps,
one a name), its detail and bump scales, its highlight; NONE if there is no
room */
H2_ALIGN static long h3w_bitmap(struct build *build, struct h3_spartan const *sp, short index)
{
	struct h3_spartan_bitmap const *b;
	unsigned char *pixels;
	char path[256];
	long i, made;

	if (index < 0 || index >= sp->bitmap_count)
		return NONE;
	b = &sp->bitmaps[index];
	for (i = 0; i < h3w_bitmaps.count; i++)
	{
		if (!strcmp(h3w_bitmaps.made[i].name, b->name))
			return h3w_bitmaps.made[i].bitmap;
	}
	if (!b->pixels || !b->size || !(pixels = malloc(b->size)))
		return NONE;
	memcpy(pixels, b->pixels, b->size);
	snprintf(path, sizeof(path), "h3\\bitmaps\\%s", b->name);
	made = bitmap_made(build, path, b->width, b->height, b->format, b->mipmaps, 0, pixels, b->size);
	if (made != NONE && h3w_bitmaps.count < H3W_MAXIMUM_BITMAPS)
	{
		snprintf(h3w_bitmaps.made[h3w_bitmaps.count].name, H3_SPARTAN_NAME_SIZE, "%s", b->name);
		h3w_bitmaps.made[h3w_bitmaps.count++].bitmap = made;
	}
	return made;
}

H2_ALIGN static short h3w_shader(struct build *build, struct h3_spartan const *sp, short material)
{
	struct h3_spartan_material const *m = &sp->materials[material];
	struct shader *sh;
	long base, k;
	char path[256];

	snprintf(path, sizeof(path), "h3\\shaders\\%s", m->name);
	/* (one a name: the first-person and the world model share most) */
	for (k = 0; k < build->shader_count; k++)
	{
		if (build->shaders[k].h2_tag == NONE && !strcmp(build->shaders[k].path, path))
			return (short)k;
	}
	if (build->shader_count >= BUILD_SHADER_ROOM(build))
		return NONE;
	base = h3w_bitmap(build, sp, m->base_bitmap);
	if (base == NONE)
		return NONE;
	sh = &build->shaders[build->shader_count];
	memset(sh, 0, sizeof(*sh));
	sh->h2_tag = NONE;
	sh->group = 'senv';
	sh->rendered = TRUE;
	sh->bitmap = base;
	sh->alpha_bitmap = sh->ripple_bitmap = sh->reflection_bitmap = NONE;
	sh->detail_bitmap[0] = sh->detail_bitmap[1] = NONE;
	sh->bump_bitmap = sh->cube_bitmap = sh->illum_bitmap = sh->multipurpose_bitmap = NONE;
	sh->illum_three_tag = sh->specular_multipurpose = sh->scope_overlay_bitmap = sh->texture_camera_white = sh->sky_bitmap2 = NONE;
	sh->plasma_illum_bitmap = NONE;
	for (k = 0; k < 4; k++)
		sh->plasma_bitmap[k] = NONE, sh->waves[k].bitmap = NONE;
	sh->glass_specular_bitmap = NONE;
	sh->detail_alpha = -1.0f;
	sh->multipurpose_bitmap = h3w_bitmap(build, sp, m->multipurpose_bitmap);
	sh->detail_bitmap[0] = h3w_bitmap(build, sp, m->detail_bitmap);
	sh->bump_bitmap = h3w_bitmap(build, sp, m->bump_bitmap);
	sh->detail_scale[0] = m->detail_scale[0];
	sh->detail_scale[1] = m->detail_scale[1];
	sh->bump_scale = m->bump_scale[0];
	memcpy(sh->illum_color, m->illum_color, sizeof(sh->illum_color));
	/* (Halo 2's material record: what the soso writer and the per-pixel pass
	read - its detail and bump scales, its highlight's colours and curve) */
	sh->material.known = TRUE;
	sh->material.bump_tag = sh->material.base_tag = sh->material.detail_tag = sh->material.secondary_tag = NONE;
	sh->material.cube_tag = sh->material.change_colour_tag = NONE;
	sh->material.bump_scale[0] = m->bump_scale[0];
	sh->material.bump_scale[1] = m->bump_scale[1];
	sh->material.detail_scale[0] = m->detail_scale[0];
	sh->material.detail_scale[1] = m->detail_scale[1];
	sh->material.base_scale[0] = sh->material.base_scale[1] = 1.0f;
	sh->material.specular_color = m->specular_color;
	sh->material.specular_glancing_color = m->specular_glancing_color;
	sh->material.shader_specular_type = (signed char)m->specular_type;
	sh->material.shader_lightmap_type = -1;
	snprintf(sh->path, sizeof(sh->path), "%s", path);
	return (short)build->shader_count++;
}

/* a Halo 3 render model added to m (as h2w_model_add adds a Halo 2 one): its
nodes by name - one there already is shared -, its markers, its parts of
the look's permutations (h3_model_read: the first-person arms' and the
weapon's own), their materials the build's shaders; FALSE if nothing of it
was drawn. skip: a material name part not drawn (NULL none) */
H2_ALIGN static boolean h3w_model_add(struct build *build, struct h2w_model *m, struct h3_cache *cache, long mode_tag, char const *skip)
{
	struct h3_cache_tag t;
	struct h3_spartan *sp;
	char why[H3_SPARTAN_WHY_SIZE];
	long node_count = 0, group_count = 0, i, p, vertices = 0, indices = 0, parts_before = m->made.part_count;
	unsigned long nodes = 0, groups = 0;
	short node_map[H3_SPARTAN_MAXIMUM_NODES];
	short *shaders;
	struct h2w_section s;

	if (mode_tag == NONE || !h3_cache_tag_get(cache, mode_tag, &t) || t.group_tag != 'mode' ||
		!h3_cache_block(cache, t.address + H3W_MODE_NODES, H3W_MODE_NODE_SIZE, &node_count, &nodes) || node_count < 1 ||
		node_count > H3_SPARTAN_MAXIMUM_NODES)
	{
		return FALSE;
	}
	why[0] = 0;
	sp = h3_model_read(cache, mode_tag, NULL, NULL, why, sizeof(why));
	if (!sp)
	{
		platform_log("h3 weapons: %s: not read: %s", h3_cache_tag_name(cache, mode_tag), why);
		return FALSE;
	}
	/* nodes */
	for (i = 0; i < node_count; i++)
	{
		unsigned char const *c = h3_cache_at(cache, nodes + H3W_MODE_NODE_SIZE * (unsigned long)i, H3W_MODE_NODE_SIZE);
		char name[32];
		short n, parent;

		node_map[i] = NONE;
		if (!c)
			continue;
		h3w_name(cache, read32(c), name, sizeof(name));
		parent = read16(c + 4);
		n = h2w_model_node(m, name);
		if (n == NONE && m->node_count < H2W_MAXIMUM_NODES)
		{
			struct h2w_node *o = &m->nodes[m->node_count];

			memset(o, 0, sizeof(*o));
			snprintf(o->name, sizeof(o->name), "%s", name);
			o->parent = parent >= 0 && parent < i ? node_map[parent] : NONE;
			memcpy(o->translation, c + 0xC, 12);
			memcpy(o->rotation, c + 0x18, 16);
			memcpy(&o->scale, c + 0x28, 4);
			memcpy(o->inverse, c + 0x2C, 48);
			n = (short)m->node_count++;
		}
		node_map[i] = n;
	}
	/* markers */
	if (h3_cache_block(cache, t.address + H3W_MODE_MARKER_GROUPS, H3W_MODE_MARKER_GROUP_SIZE, &group_count, &groups))
	{
		for (i = 0; i < group_count; i++)
		{
			long marker_count = 0, k;
			unsigned long markers = 0;
			char name[32];

			h3w_name(cache, h3_cache_read32(cache, groups + H3W_MODE_MARKER_GROUP_SIZE * (unsigned long)i), name, sizeof(name));
			if (!h3_cache_block(cache, groups + H3W_MODE_MARKER_GROUP_SIZE * (unsigned long)i + 4, H3W_MODE_MARKER_SIZE, &marker_count, &markers))
				continue;
			for (k = 0; k < marker_count && m->marker_count < H2W_MAXIMUM_MARKERS; k++)
			{
				unsigned char const *c = h3_cache_at(cache, markers + H3W_MODE_MARKER_SIZE * (unsigned long)k, H3W_MODE_MARKER_SIZE);
				struct h2w_marker *o = &m->markers[m->marker_count];
				int node = c ? c[2] : -1;

				if (!c || node < 0 || node >= node_count || node_map[node] == NONE)
					continue;
				snprintf(o->name, sizeof(o->name), "%s", name);
				o->node = node_map[node];
				memcpy(o->translation, c + 4, 12);
				memcpy(o->rotation, c + 0x10, 16);
				m->marker_count++;
				/* (this engine's names for the hand a biped's left hand takes,
				as h2w_model_add gives them) */
				if (!strcmp(name, "left hand") && m->marker_count + 1 < H2W_MAXIMUM_MARKERS)
				{
					m->markers[m->marker_count] = *o;
					snprintf(m->markers[m->marker_count++].name, 32, "left hand cyborg");
					m->markers[m->marker_count] = *o;
					snprintf(m->markers[m->marker_count++].name, 32, "left hand marine");
				}
			}
		}
	}
	/* its parts as one section: every part's vertices and triangles, a
	section part a model part, its material the build's shader */
	memset(&s, 0, sizeof(s));
	shaders = malloc(((unsigned long)sp->material_count + 1) * sizeof(short));
	for (p = 0; p < sp->part_count; p++)
	{
		vertices += sp->parts[p].vertex_count;
		indices += sp->parts[p].triangle_count * 3;
	}
	s.positions = malloc(((unsigned long)vertices + 1) * 3 * sizeof(float));
	s.coordinates = malloc(((unsigned long)vertices + 1) * 2 * sizeof(float));
	s.packed = malloc(((unsigned long)vertices + 1) * 3 * sizeof(unsigned long));
	s.nodes = malloc(((unsigned long)vertices + 1) * 4);
	s.weights = malloc(((unsigned long)vertices + 1) * 4);
	s.indices = malloc(((unsigned long)indices + 1) * sizeof(unsigned short));
	s.parts = calloc((unsigned long)sp->part_count + 1, sizeof(*s.parts));
	if (!shaders || !s.positions || !s.coordinates || !s.packed || !s.nodes || !s.weights || !s.indices || !s.parts || vertices > 0xFFFF)
	{
		free(shaders);
		h2w_section_free(&s);
		h3_spartan_free(sp);
		return FALSE;
	}
	for (i = 0; i < sp->material_count; i++)
		shaders[i] = skip && skip[0] && strstr(skip, sp->materials[i].name) ? NONE : h3w_shader(build, sp, (short)i);
	for (p = 0; p < sp->part_count; p++)
	{
		struct h3_spartan_part const *part = &sp->parts[p];
		long v, k;

		s.parts[s.part_count].material = part->material;
		s.parts[s.part_count].first = s.index_count;
		s.parts[s.part_count].count = part->triangle_count * 3;
		s.part_count++;
		for (v = 0; v < part->vertex_count; v++)
		{
			struct h3_spartan_vertex const *in = &part->vertices[v];
			long o = s.vertex_count + v;
			int w0 = (int)(in->weight * 255.0f + 0.5f);

			if (w0 < 0)
				w0 = 0;
			if (w0 > 255)
				w0 = 255;
			if (in->nodes[0] == in->nodes[1])
				w0 = 255;
			else if (w0 < 1)
				w0 = 1;
			memcpy(s.positions + 3 * o, in->position, sizeof(in->position));
			memcpy(s.coordinates + 2 * o, in->uv, sizeof(in->uv));
			s.packed[3 * o] = pack_vector(in->normal);
			s.packed[3 * o + 1] = pack_vector(in->binormal);
			s.packed[3 * o + 2] = pack_vector(in->tangent);
			s.nodes[4 * o] = in->nodes[0];
			s.nodes[4 * o + 1] = in->nodes[1];
			s.nodes[4 * o + 2] = s.nodes[4 * o + 3] = 0;
			s.weights[4 * o] = (unsigned char)w0;
			s.weights[4 * o + 1] = (unsigned char)(255 - w0);
			s.weights[4 * o + 2] = s.weights[4 * o + 3] = 0;
		}
		for (k = 0; k < part->triangle_count * 3; k++)
			s.indices[s.index_count + k] = (unsigned short)(part->triangles[k] + s.vertex_count);
		s.index_count += part->triangle_count * 3;
		s.vertex_count += part->vertex_count;
	}
	h2w_model_add_section(m, &s, shaders, sp->material_count, node_map, node_count);
	if (getenv("HALO_H2_DEBUG"))
		platform_log("h3 weapons: %s: %ld nodes, %ld markers, %ld parts, %ld triangles, %d materials, %d bitmaps -> %ld parts made",
			h3_cache_tag_name(cache, mode_tag), node_count, m->marker_count, (long)sp->part_count, sp->triangles, (int)sp->material_count,
			(int)sp->bitmap_count, m->made.part_count - parts_before);
	free(shaders);
	h2w_section_free(&s);
	h3_spartan_free(sp);
	return m->made.part_count > parts_before;
}

/* ---------- private code: the first-person graph */

/* an animation's data (the source's) decoded into samples (h2w_codec_read:
Halo 3's codec blocks are Halo 2's) */
H2_ALIGN static boolean h3w_animation_decode(struct h2_graph_source const *source, unsigned long entry, long node_count, short frames,
	struct h2w_samples *s)
{
	struct h2_animation_data d;
	unsigned long size;
	unsigned char const *flags;

	memset(s, 0, sizeof(*s));
	if (!source->animation_data(source->context, entry, &d) || !d.bytes)
		return FALSE;
	size = d.static_size + d.animated_size + d.static_flags + d.animated_flags + d.movement;
	s->frames = frames;
	if (frames < 1 || frames > 2048 || node_count > H2W_MAXIMUM_GRAPH_NODES || (d.static_flags % 3) || (d.animated_flags % 3) ||
		d.static_size > size || d.static_size + d.animated_size + d.static_flags + d.animated_flags > size)
	{
		return FALSE;
	}
	flags = d.bytes + d.static_size + d.animated_size;
	if (d.static_size && d.static_flags && !h2w_codec_read(d.bytes, size, 0, flags, (long)d.static_flags / 3, FALSE, s))
	{
		h2w_samples_free(s);
		return FALSE;
	}
	if (d.animated_flags && !h2w_codec_read(d.bytes, size, d.static_size, flags + d.static_flags, (long)d.animated_flags / 3, TRUE, s))
	{
		h2w_samples_free(s);
		return FALSE;
	}
	return TRUE;
}

/* the weapon's first-person graph (its jmad, through the source) made this
engine's, as h2w_graph_make makes a Halo 2 one: the graph's nodes those the
model has and their parents (the camera's control left out), each
"first_person:[dual:]<state>[:var<n>]" animation in its slot
(h2w_first_person_states), the variants chained, pitch_and_turn's blend
screen kept. No sounds yet (Halo 3's are not read: M-C5) */
H2_ALIGN static struct h2w_graph *h3w_graph_make(struct h2_graph_source const *source, long jmad, struct h2w_model const *model)
{
	struct h2_graph_layout const *layout = source->layout;
	struct h2w_graph *graph;
	unsigned long group_tag, address, nodes, animations, screens = 0;
	long node_count, animation_count, screen_count = 0, i, k;

	if (!source->tag_get(source->context, jmad, &group_tag, &address) || group_tag != 'jmad' ||
		!source->block(source->context, address + layout->nodes, layout->node_size, &node_count, &nodes) ||
		!source->block(source->context, address + layout->animations, layout->animation_size, &animation_count, &animations) ||
		node_count < 1 || node_count > H2W_MAXIMUM_GRAPH_NODES || !(graph = calloc(1, sizeof(*graph))))
	{
		return NULL;
	}
	source->block(source->context, address + layout->blend_screens, layout->blend_screen_size, &screen_count, &screens);
	/* the graph's nodes: the jmad's the model has, and their parents */
	{
		struct h2w_graph_node all[H2W_MAXIMUM_GRAPH_NODES];
		boolean keep[H2W_MAXIMUM_GRAPH_NODES];
		short map[H2W_MAXIMUM_GRAPH_NODES];

		for (i = 0; i < node_count; i++)
		{
			unsigned char const *c = source->at(source->context, nodes + layout->node_size * (unsigned long)i, layout->node_size);
			char text[64];

			memset(&all[i], 0, sizeof(all[i]));
			all[i].parent = NONE;
			keep[i] = FALSE;
			if (!c)
				continue;
			source->string(source->context, read32(c), text, sizeof(text));
			{
				char *p;

				for (p = text; *p; p++)
				{
					if (*p == '_')
						*p = ' ';
				}
			}
			snprintf(all[i].name, sizeof(all[i].name), "%s", text);
			all[i].parent = read16(c + 8);
			keep[i] = h2w_model_node(model, all[i].name) != NONE;
		}
		for (i = node_count - 1; i >= 0; i--)
		{
			if (keep[i] && all[i].parent >= 0 && all[i].parent < node_count)
				keep[all[i].parent] = TRUE;
		}
		for (i = 0; i < node_count; i++)
		{
			map[i] = NONE;
			if (!keep[i])
				continue;
			map[i] = (short)graph->node_count;
			graph->nodes[graph->node_count] = all[i];
			graph->nodes[graph->node_count].source = (short)i;
			graph->nodes[graph->node_count].parent = all[i].parent >= 0 && all[i].parent < node_count ? map[all[i].parent] : NONE;
			graph->node_count++;
		}
		for (i = 0; i < graph->node_count; i++)
		{
			graph->nodes[i].child = graph->nodes[i].sibling = NONE;
			for (k = 0; k < graph->node_count && graph->nodes[i].child == NONE; k++)
			{
				if (graph->nodes[k].parent == i)
					graph->nodes[i].child = (short)k;
			}
			for (k = i + 1; k < graph->node_count; k++)
			{
				if (graph->nodes[k].parent == graph->nodes[i].parent)
				{
					graph->nodes[i].sibling = (short)k;
					break;
				}
			}
			/* (the model's node of the same index must be this one: this
			engine's node matrices are one array for both) */
			if (i >= model->node_count || strcmp(model->nodes[i].name, graph->nodes[i].name))
				platform_log("h3 weapons: graph node %ld %s is model node %s: the first-person model's order differs", i, graph->nodes[i].name,
					i < model->node_count ? model->nodes[i].name : "-");
		}
		graph->source_count = node_count;
	}
	for (k = 0; k < H2W_FIRST_PERSON_SLOTS; k++)
		graph->slots[0][k] = graph->slots[1][k] = NONE;
	for (i = 0; i < animation_count && graph->animation_count < H2W_MAXIMUM_ANIMATIONS; i++)
	{
		unsigned long entry = animations + layout->animation_size * (unsigned long)i;
		unsigned char const *e = source->at(source->context, entry, layout->animation_size);
		char name[64], state[64];
		char const *colon;
		short slot = NONE, type, frames;
		struct h2w_samples s;
		struct h2w_animation *a;
		short set = 0;

		if (!e)
			continue;
		source->string(source->context, read32(e), name, sizeof(name));
		type = e[layout->a_type];
		frames = read16(e + layout->a_frames);
		if (getenv("HALO_H2_DEBUG") && atoi(getenv("HALO_H2_DEBUG")) >= 3)
			fprintf(stderr, "h3 weapons: all %s %ld '%s' type %d frames %d\n", source->tag_name(source->context, jmad), i, name, (int)type, (int)frames);
		if (strncmp(name, "first_person:", 13) || type < 0 || type > 2)
			continue;
		if (!strncmp(name + 13, "dual:", 5))
			set = 1;
		snprintf(state, sizeof(state), "%s", name + 13 + 5 * set);
		if ((colon = strchr(state, ':')) != NULL)
			state[colon - state] = 0;
		for (k = 0; k < (long)(sizeof(h2w_first_person_states) / sizeof(h2w_first_person_states[0])); k++)
		{
			if (!strcmp(state, h2w_first_person_states[k].state))
			{
				slot = h2w_first_person_states[k].slot;
				break;
			}
		}
		if (slot == NONE)
			continue;
		/* (this engine's kind: an overlay's slots are overlays; a replacement
		- Halo 3's ammunition - is not made yet) */
		if (type == 2)
			continue;
		if ((slot == 3 || slot == 4 || slot == 15 || slot == 17 || slot == H2W_PITCH_AND_TURN_SLOT) != (type == 1))
			continue;
		if (slot == H2W_PITCH_AND_TURN_SLOT)
		{
			int screen = (signed char)e[layout->a_screen];
			unsigned char const *b;

			if (screen < 0 || screen >= screen_count ||
				!(b = source->at(source->context, screens + layout->blend_screen_size * (unsigned long)screen, layout->blend_screen_size)) ||
				read16(b + 12) != 1 || read16(b + 14) != 1 || read16(b + 24) != 1 || read16(b + 26) != 1 || frames != 9)
			{
				continue;
			}
			graph->pitch_and_turn_screen[set][0] = readf(b + 4);
			graph->pitch_and_turn_screen[set][1] = readf(b + 8);
			graph->pitch_and_turn_screen[set][2] = readf(b + 16);
			graph->pitch_and_turn_screen[set][3] = readf(b + 20);
			/* (b is good no longer after the next read) */
			e = source->at(source->context, entry, layout->animation_size);
			if (!e)
				continue;
		}
		if (!h3w_animation_decode(source, entry, node_count, frames, &s))
		{
			if (getenv("HALO_H2_DEBUG"))
				fprintf(stderr, "h3 weapons: animation %s not decoded\n", name);
			continue;
		}
		/* (the samples of the graph's nodes, in its order) */
		{
			struct h2w_samples kept;
			long n;

			memset(&kept, 0, sizeof(kept));
			kept.frames = s.frames;
			for (n = 0; n < graph->node_count; n++)
			{
				short from = graph->nodes[n].source;

				kept.rotation[n] = s.rotation[from], s.rotation[from] = NULL;
				kept.translation[n] = s.translation[from], s.translation[from] = NULL;
				kept.scale[n] = s.scale[from], s.scale[from] = NULL;
				kept.rotation_animated[n] = s.rotation_animated[from];
				kept.translation_animated[n] = s.translation_animated[from];
				kept.scale_animated[n] = s.scale_animated[from];
			}
			h2w_samples_free(&s);
			s = kept;
		}
		a = &graph->animations[graph->animation_count];
		if (!h2w_animation_make(graph, model, &s, type == 1 ? _animation_overlay : _animation_base, name, a))
		{
			h2w_samples_free(&s);
			continue;
		}
		h2w_samples_free(&s);
		a->slot = slot;
		a->set = set;
		a->sound = a->graph_sound = NONE;
		a->second_key_frame = NONE;
		/* its key frames (frame events: type 0 the primary, 1 the secondary -
		a melee's strike, a reload's magazine) */
		{
			long event_count = 0, ev;
			unsigned long events = 0;

			e = source->at(source->context, entry, layout->animation_size);
			if (e && source->block(source->context, entry + layout->a_events, 4, &event_count, &events))
			{
				for (ev = event_count - 1; ev >= 0; ev--)
				{
					unsigned char const *q = source->at(source->context, events + 4 * (unsigned long)ev, 4);

					if (!q)
						continue;
					if (read16(q) == 0)
						a->key_frame = read16(q + 2);
					else if (read16(q) == 1)
						a->second_key_frame = read16(q + 2);
				}
			}
		}
		/* (a variant: the slot's list) */
		if (graph->slots[set][slot] == NONE)
			graph->slots[set][slot] = (short)graph->animation_count;
		else
		{
			short last = graph->slots[set][slot];

			while (graph->animations[last].next != NONE)
				last = graph->animations[last].next;
			graph->animations[last].next = (short)graph->animation_count;
		}
		graph->animation_count++;
	}
	/* the variants' normalized weights and parents, the slot aliases */
	for (i = 0; i < 2; i++)
	{
		for (k = 0; k < H2W_FIRST_PERSON_SLOTS; k++)
		{
			short a = graph->slots[i][k];
			long count = 0, done = 0;

			for (; a != NONE; a = graph->animations[a].next)
				count++;
			for (a = graph->slots[i][k]; a != NONE; a = graph->animations[a].next)
			{
				done++;
				graph->animations[a].normalized_weight = (float)done / (float)count;
				graph->animations[a].parent = graph->slots[i][k];
			}
		}
		for (k = 0; k < (long)(sizeof(h2w_slot_aliases) / sizeof(h2w_slot_aliases[0])); k++)
		{
			if (graph->slots[i][h2w_slot_aliases[k][0]] == NONE)
				graph->slots[i][h2w_slot_aliases[k][0]] = graph->slots[i][h2w_slot_aliases[k][1]];
		}
	}
	graph->dual = graph->slots[1][0] != NONE;
	if (graph->dual)
	{
		for (k = 0; k < H2W_FIRST_PERSON_SLOTS; k++)
		{
			if (graph->slots[1][k] == NONE)
			{
				graph->slots[1][k] = graph->slots[0][k];
				if (k == H2W_PITCH_AND_TURN_SLOT)
					memcpy(graph->pitch_and_turn_screen[1], graph->pitch_and_turn_screen[0], sizeof(graph->pitch_and_turn_screen[1]));
			}
		}
	}
	if (graph->slots[0][0] == NONE)
	{
		h2w_graph_free(graph);
		return NULL;
	}
	if (getenv("HALO_H2_DEBUG"))
	{
		fprintf(stderr, "h3 weapons: graph %s: %ld nodes, %ld animations:", source->tag_name(source->context, jmad), graph->node_count,
			graph->animation_count);
		for (i = 0; i < graph->animation_count; i++)
			fprintf(stderr, " %s(%d,%d frames)", graph->animations[i].name, graph->animations[i].slot, graph->animations[i].frame_count);
		fprintf(stderr, "\n");
	}
	return graph;
}

/* ---------- private code: the weapon */

/* a Halo 3 projectile's fields (its proj at tag) */
H2_ALIGN static void h3w_projectile_read(struct h3_cache *cache, long tag, struct h2w_projectile *p)
{
	struct h3_cache_tag t;
	unsigned long a;

	memset(p, 0, sizeof(*p));
	p->tag = NONE;
	p->detonation_damage = p->attached_detonation_damage = p->super_detonation_damage = p->attached_super_detonation_damage =
		p->impact_damage = NONE;
	if (tag == NONE || !h3_cache_tag_get(cache, tag, &t) || t.group_tag != 'proj')
		return;
	a = t.address;
	/* (its tag Halo 3's index: h2w_projectile_write writes a projectile with
	one - its speeds, ranges, flags - and reads no Halo 2 map by it; its
	damage tags stay NONE - h3_weapons_damage_write writes the impact's) */
	p->tag = tag;
	p->flags = h3_cache_read32(cache, a + H3W_PROJ_FLAGS);
	p->timer_starts = h3_cache_read16(cache, a + H3W_PROJ_TIMER_STARTS);
	p->collision_radius = h3_cache_readf(cache, a + H3W_PROJ_COLLISION_RADIUS);
	p->arming_time = h3_cache_readf(cache, a + H3W_PROJ_ARMING_TIME);
	p->danger_radius = h3_cache_readf(cache, a + H3W_PROJ_DANGER_RADIUS);
	p->timer[0] = h3_cache_readf(cache, a + H3W_PROJ_TIMER);
	p->timer[1] = h3_cache_readf(cache, a + H3W_PROJ_TIMER + 4);
	p->minimum_velocity = h3_cache_readf(cache, a + H3W_PROJ_MINIMUM_VELOCITY);
	p->maximum_range = h3_cache_readf(cache, a + H3W_PROJ_MAXIMUM_RANGE);
	p->air_gravity_scale = h3_cache_readf(cache, a + H3W_PROJ_AIR_GRAVITY);
	p->air_damage_range[0] = h3_cache_readf(cache, a + H3W_PROJ_AIR_DAMAGE_RANGE);
	p->air_damage_range[1] = h3_cache_readf(cache, a + H3W_PROJ_AIR_DAMAGE_RANGE + 4);
	p->water_gravity_scale = h3_cache_readf(cache, a + H3W_PROJ_WATER_GRAVITY);
	p->water_damage_range[0] = h3_cache_readf(cache, a + H3W_PROJ_WATER_DAMAGE_RANGE);
	p->water_damage_range[1] = h3_cache_readf(cache, a + H3W_PROJ_WATER_DAMAGE_RANGE + 4);
	p->velocity[0] = h3_cache_readf(cache, a + H3W_PROJ_VELOCITY);
	p->velocity[1] = h3_cache_readf(cache, a + H3W_PROJ_VELOCITY + 4);
	p->guided_angular_velocity[0] = h3_cache_readf(cache, a + H3W_PROJ_GUIDED);
	p->guided_angular_velocity[1] = h3_cache_readf(cache, a + H3W_PROJ_GUIDED + 4);
	p->acceleration_range[0] = h3_cache_readf(cache, a + H3W_PROJ_ACCELERATION_RANGE);
	p->acceleration_range[1] = h3_cache_readf(cache, a + H3W_PROJ_ACCELERATION_RANGE + 4);
	platform_log("h3 weapons: %s: flags %lx, timer %d %.2f..%.2f, range %.0f, velocity %.1f..%.1f over %.2f..%.2f, damage range %.1f..%.1f, "
		"gravity %.2f, collision radius %.3f", tag_short_name(h3_cache_tag_name(cache, tag)), p->flags, (int)p->timer_starts, p->timer[0],
		p->timer[1], p->maximum_range, p->velocity[0], p->velocity[1], p->acceleration_range[0], p->acceleration_range[1],
		p->air_damage_range[0], p->air_damage_range[1], p->air_gravity_scale, p->collision_radius);
}

/* a Halo 3 damage effect's bounds (minimum, lower, upper), acceleration and
flags; FALSE if there is none */
H2_ALIGN static boolean h3w_damage_read(struct h3_cache *cache, long tag, float *out, unsigned long *flags, char *category, long category_size)
{
	struct h3_cache_tag t;

	out[0] = out[1] = out[2] = out[3] = 0.0f;
	*flags = 0;
	if (category && category_size > 0)
		category[0] = 0;
	if (tag == NONE || !h3_cache_tag_get(cache, tag, &t) || t.group_tag != 'jpt!')
		return FALSE;
	out[0] = h3_cache_readf(cache, t.address + H3W_JPT_DAMAGE);
	out[1] = h3_cache_readf(cache, t.address + H3W_JPT_DAMAGE + 4);
	out[2] = h3_cache_readf(cache, t.address + H3W_JPT_DAMAGE + 8);
	out[3] = h3_cache_readf(cache, t.address + H3W_JPT_ACCELERATION);
	*flags = h3_cache_read32(cache, t.address + H3W_JPT_FLAGS);
	if (category && category_size > 0)
		snprintf(category, (size_t)category_size, "%s", h3_cache_string(cache, h3_cache_read32(cache, t.address + H3W_JPT_CATEGORY)));
	return TRUE;
}

/* the weapon's values Halo 3's (the weap at address): magazine, trigger,
barrel, projectile and damage, melee, zoom, aim assist */
H2_ALIGN static void h3w_weapon_values_read(struct h3_cache *cache, unsigned long address, struct h2w_weapon *w)
{
	struct h3w_weapon *h3 = w->h3;
	long count, i;
	unsigned long block;
	short primary = 0;

	if (h3_cache_block(cache, address + H3W_WEAP_MAGAZINES, H3W_MAGAZINE_SIZE, &count, &block) && count > 0)
	{
		w->rounds_initial = h3_cache_read16(cache, block + 6);
		w->rounds_maximum = h3_cache_read16(cache, block + 8);
		w->rounds_loaded = h3_cache_read16(cache, block + 0xA);
		w->rounds_held = h3_cache_read16(cache, block + 0xC);
		w->reload_time = h3_cache_readf(cache, block + 0x10);
		w->rounds_reloaded = h3_cache_read16(cache, block + 0x14);
	}
	if (h3_cache_block(cache, address + H3W_WEAP_TRIGGERS, H3W_TRIGGER_SIZE, &count, &block) && count > 0)
	{
		w->trigger_behavior = h3_cache_read16(cache, block + 6);
		primary = h3_cache_read16(cache, block + 8);
	}
	w->barrel = 0;
	w->barrel_index = w->second_barrel_index = NONE;
	if (h3_cache_block(cache, address + H3W_WEAP_BARRELS, H3W_BARREL_SIZE, &count, &block) && count > 0)
	{
		unsigned long b;
		long projectile;

		if (primary < 0 || primary >= count)
			primary = 0;
		w->barrel_index = primary;
		b = block + H3W_BARREL_SIZE * (unsigned long)primary;
		/* (its flags' bits are not Halo 2's, unread: none passed to the trigger) */
		w->barrel_flags = 0;
		w->rounds_per_second = h3_cache_readf(cache, b + 4);
		w->rounds_per_second_maximum = h3_cache_readf(cache, b + 8);
		w->rate_times[0] = h3_cache_readf(cache, b + 0xC);
		w->rate_times[1] = h3_cache_readf(cache, b + 0x10);
		w->burst_shots = h3_cache_read16(cache, b + 0x1C);
		w->burst_recovery = h3_cache_readf(cache, b + 0x20);
		w->rounds_between_tracers = h3_cache_read16(cache, b + 0x2E);
		w->error_times[0] = h3_cache_readf(cache, b + 0x38);
		w->error_times[1] = h3_cache_readf(cache, b + 0x3C);
		w->dual_error_times[0] = h3_cache_readf(cache, b + 0x54);
		w->dual_error_times[1] = h3_cache_readf(cache, b + 0x58);
		w->dual_error_minimum = h3_cache_readf(cache, b + 0x64);
		w->dual_error_angle[0] = h3_cache_readf(cache, b + 0x68);
		w->dual_error_angle[1] = h3_cache_readf(cache, b + 0x6C);
		w->dual_damage_scale = h3_cache_readf(cache, b + 0x70);
		w->projectiles_per_shot = h3_cache_read16(cache, b + 0x76);
		w->distribution_angle = h3_cache_readf(cache, b + 0x78);
		w->error_minimum = h3_cache_readf(cache, b + 0x7C);
		w->error_angle[0] = h3_cache_readf(cache, b + 0x80);
		w->error_angle[1] = h3_cache_readf(cache, b + 0x84);
		w->heat_per_round = h3_cache_readf(cache, b + 0xE4);
		w->age_per_round = h3_cache_readf(cache, b + 0xE8);
		w->recoil_angle[0] = h3_cache_readf(cache, b + 0xF4);
		w->recoil_angle[1] = h3_cache_readf(cache, b + 0xF8);
		w->recoil_times[0] = h3_cache_readf(cache, b + 0xFC);
		w->recoil_times[1] = h3_cache_readf(cache, b + 0x100);
		w->recoil_function = h3_cache_read16(cache, b + 0x104);
		projectile = h3_cache_reference(cache, b + H3W_BARREL_PROJECTILE);
		h3w_projectile_read(cache, projectile, &w->projectiles[0]);
		if (w->projectiles[0].tag != NONE)
		{
			struct h3_cache_tag pt;

			w->projectile_range = w->projectiles[0].maximum_range;
			w->projectile_gravity = w->projectiles[0].air_gravity_scale;
			w->projectile_velocity[0] = w->projectiles[0].velocity[0];
			w->projectile_velocity[1] = w->projectiles[0].velocity[1];
			h3->maximum_range = w->projectiles[0].maximum_range;
			if (h3_cache_tag_get(cache, projectile, &pt) &&
				h3w_damage_read(cache, h3_cache_reference(cache, pt.address + H3W_PROJ_IMPACT_DAMAGE), h3->damage, &h3->damage_flags,
					h3->category, sizeof(h3->category)))
			{
				w->damage[0] = h3->damage[0];
				w->damage[1] = h3->damage[1];
				w->damage[2] = h3->damage[2];
				w->damage_acceleration = h3->damage[3];
				w->damage_flags = h3->damage_flags;
			}
		}
		h3w_projectile_read(cache, NONE, &w->projectiles[1]);
	}
	/* its melee: the pyramid and its strike's damage */
	for (i = 0; i < 3; i++)
		w->melee_pyramid[i] = h3_cache_readf(cache, address + H3W_WEAP_MELEE_PYRAMID + 4 * (unsigned long)i);
	{
		char category[32];

		w->hit_tags[0] = w->hit_tags[1] = NONE;
		w->response_tags[0] = w->response_tags[1] = NONE;
		w->lunge_hit[0] = w->lunge_hit[1] = w->lunge_hit[2] = w->lunge_hit[3] = 0.0f;
		h3w_damage_read(cache, h3_cache_reference(cache, address + H3W_WEAP_MELEE_DAMAGE), w->melee_hit, &w->hit_flags[0], category,
			sizeof(category));
	}
	w->zoom_levels = h3_cache_read16(cache, address + H3W_WEAP_ZOOM_LEVELS);
	w->zoom[0] = h3_cache_readf(cache, address + H3W_WEAP_ZOOM);
	w->zoom[1] = h3_cache_readf(cache, address + H3W_WEAP_ZOOM + 4);
	w->autoaim[0] = h3_cache_readf(cache, address + H3W_WEAP_AUTOAIM);
	w->autoaim[1] = h3_cache_readf(cache, address + H3W_WEAP_AUTOAIM + 4);
	w->magnetism[0] = h3_cache_readf(cache, address + H3W_WEAP_AUTOAIM + 0xC);
	w->magnetism[1] = h3_cache_readf(cache, address + H3W_WEAP_AUTOAIM + 0x10);
	/* (no deviation angle in Halo 3's aim assist: the stand-in's kept) */
	w->deviation = -1.0f;
	w->movement_penalized = 0;
	w->ready_time = 0.0f;
	w->ground_scale = 0.0f;
	snprintf(h3->label, sizeof(h3->label), "%s", h3_cache_string(cache, h3_cache_read32(cache, address + H3W_WEAP_LABEL)));
}

/* Halo 3's weapon of a kind made on the stand-in the Halo 2 weapon of its
collection is made on; NULL if it cannot be */
H2_ALIGN static struct h2w_weapon *h3w_weapon_make(struct build *build, struct h3_cache *cache, long h3_kind, long kind)
{
	static char const *const arms_names[] = H3W_ARMS_MODES;
	struct h3_cache_tag t, hlmt;
	struct h2w_weapon *w;
	long tag = h3_cache_find_tag(cache, 'weap', h3w_kinds[h3_kind].h3), count, i;
	unsigned long block;

	if (tag == NONE || !h3_cache_tag_get(cache, tag, &t) || !(w = calloc(1, sizeof(*w))))
		return NULL;
	w->h3 = calloc(1, sizeof(*w->h3));
	if (!w->h3)
	{
		free(w);
		return NULL;
	}
	w->kind = kind;
	w->h3->h3_kind = h3_kind;
	w->h2_tag = NONE;
	w->base_weapon = NONE;
	w->ammo_tag = w->ammo_slot = NONE;
	w->light_tag = w->light_slot = NONE;
	w->damage_tag = w->hit_tags[0] = w->hit_tags[1] = NONE;
	w->barrel_index = w->second_barrel_index = NONE;
	h2w_model_begin(&w->ammo_model);
	h3w_projectile_read(cache, NONE, &w->projectiles[0]);
	h3w_projectile_read(cache, NONE, &w->projectiles[1]);
	snprintf(w->h3->h3_name, sizeof(w->h3->h3_name), "%s", tag_short_name(h3w_kinds[h3_kind].h3));
	/* (its own name: the Halo 2 weapon of the collection is read again at
	load by its name - h2_weapon_fields_map_loaded - which must not find
	this one) */
	snprintf(w->name, sizeof(w->name), "h3_%s", w->h3->h3_name);
	h2w_model_begin(&w->world);
	h2w_model_begin(&w->first_person);
	h2w_model_begin(&w->first_person_elite);
	/* the world model: its hlmt's render model */
	if (h3_cache_tag_get(cache, h3_cache_reference(cache, t.address + H3W_WEAP_MODEL), &hlmt) && hlmt.group_tag == 'hlmt')
	{
		if (h3w_model_add(build, &w->world, cache, h3_cache_reference(cache, hlmt.address), NULL))
			h2w_model_finish(build, &w->world);
	}
	/* the first-person model and graph: the Spartan's arms and the weapon's
	own first-person model as one, the Spartan's graph for it */
	if (h3_cache_block(cache, t.address + H3W_WEAP_FIRST_PERSON, H3W_FIRST_PERSON_SIZE, &count, &block) && count > 0)
	{
		long fp_model = h3_cache_reference(cache, block);
		long jmad = h3_cache_reference(cache, block + 0x10);
		long arms = NONE;

		for (i = 0; i < (long)(sizeof(arms_names) / sizeof(arms_names[0])) && arms == NONE; i++)
			arms = h3_cache_find_tag(cache, 'mode', arms_names[i]);
		if (arms != NONE && fp_model != NONE && jmad != NONE &&
			h3w_model_add(build, &w->first_person, cache, arms, NULL) && h3w_model_add(build, &w->first_person, cache, fp_model, NULL))
		{
			struct h2_graph_source source;
			struct h3_animation_source *opened;
			char why[160];

			why[0] = 0;
			opened = h3_animation_source_open(cache, jmad, &source, why, sizeof(why));
			if (opened)
			{
				w->graph = h3w_graph_make(&source, jmad, &w->first_person);
				h3_animation_source_close(opened);
			}
			else
				platform_log("h3 weapons: %s: its first-person graph not opened: %s", w->name, why);
			if (w->graph)
				h2w_model_finish(build, &w->first_person);
		}
		else
			platform_log("h3 weapons: %s: no first-person arms, model or graph (%ld %ld %ld)", w->name, arms, fp_model, jmad);
	}
	h3w_weapon_values_read(cache, t.address, w);
	/* its firing effects: the stand-in's, its sound kept (Halo 3's sounds
	are not read yet) */
	w->firing_effect_count = 1;
	w->firing_sounds[0] = H2W_SOUND_KEEP;
	w->firing_sounds[1] = NONE;
	platform_log("h3 weapons: %s: world model %ld (%ld nodes, %ld markers), first person %ld (%ld nodes, %ld markers), graph %s; "
		"label %s; magazine %d/%d/%d (reserve %d, reloaded %d), %.1f rounds a second, shots a fire %d, recovery %.2f s, behavior %d, "
		"error %.3f..%.3f deg (minimum %.3f, rise %.2f fall %.2f), zoom %d x%.1f..%.1f, autoaim %.1f deg %.1f, magnetism %.1f deg %.1f, "
		"projectile %.0f..%.0f wu/s range %.0f, damage %.1f..%.1f (%s, flags %lx), melee %.0f (pyramid %.3f %.3f %.3f)",
		w->name, w->world.model, w->world.node_count, w->world.marker_count, w->first_person.model, w->first_person.node_count,
		w->first_person.marker_count, w->graph ? "made" : "none", w->h3->label, w->rounds_loaded, w->rounds_initial, w->rounds_maximum,
		w->rounds_held, w->rounds_reloaded, w->rounds_per_second, (int)w->burst_shots, w->burst_recovery, (int)w->trigger_behavior,
		w->error_angle[0] * 57.29578f, w->error_angle[1] * 57.29578f, w->error_minimum * 57.29578f, w->error_times[0], w->error_times[1],
		(int)w->zoom_levels, w->zoom[0], w->zoom[1], w->autoaim[0] * 57.29578f, w->autoaim[1], w->magnetism[0] * 57.29578f, w->magnetism[1],
		w->projectile_velocity[0], w->projectile_velocity[1], w->projectile_range, w->damage[1], w->damage[2], w->h3->category,
		w->damage_flags, w->melee_hit[2], w->melee_pyramid[0], w->melee_pyramid[1], w->melee_pyramid[2]);
	return w;
}

/* ---------- private code: h2_weapons.c's hooks */

/* whether a Halo 2 kind is not made because Halo 3's weapon takes its
collection (HALO_H3_WEAPONS) */
H2_ALIGN static boolean h3_weapons_replaces(long kind)
{
	long i;

	if (!h3_weapons_on())
		return FALSE;
	for (i = 0; i < H3W_KIND_COUNT; i++)
	{
		if (!strcmp(h3w_kinds[i].collection, h2w_kinds[kind].collection))
			return TRUE;
	}
	return FALSE;
}

/* a weapon's animation label: Halo 3's weapon name where it is Halo 3's */
H2_ALIGN static char const *h3_weapons_label(struct h2w_weapon const *w)
{
	return w->h3 && w->h3->label[0] ? w->h3->label : h2w_kinds[w->kind].label;
}

/* the Halo 3 weapons gathered into h2w.weapons (after the Halo 2 kinds:
h2_weapons_gather) */
H2_ALIGN static void h3_weapons_gather(struct build *build)
{
	struct h3_cache *cache;
	char why[H3_CACHE_WHY_SIZE];
	long i;

	h3w_bitmaps.count = 0;
	if (!h3_weapons_on() || !h2_cache_is_mcc(build->cache) || h2_level_is_main_menu(build->cache))
		return;
	why[0] = 0;
	cache = h3w_cache_open(why, sizeof(why));
	if (!cache)
	{
		platform_log("h3 weapons: not made: %s", why);
		return;
	}
	for (i = 0; i < H3W_KIND_COUNT && h2w.count < H2W_MAXIMUM_WEAPONS; i++)
	{
		struct h2w_weapon *w;
		long kind;

		for (kind = 0; kind < (long)(sizeof(h2w_kinds) / sizeof(h2w_kinds[0])) && strcmp(h2w_kinds[kind].collection, h3w_kinds[i].collection); kind++)
			;
		if (kind >= (long)(sizeof(h2w_kinds) / sizeof(h2w_kinds[0])))
			continue;
		/* (only the weapons the level can hand out, as h2_weapons_gather) */
		if (!h2w_level_uses(build->cache, h2w_kinds[kind].h2) && strcmp(h2w_kinds[kind].collection, "battle_rifle") &&
			strcmp(h2w_kinds[kind].collection, "smg") && !getenv("HALO_H2_ALL_WEAPONS"))
		{
			platform_log("h3 weapons: %s: the level hands out no %s: not made", h3w_kinds[i].h3, h2w_kinds[kind].collection);
			continue;
		}
		if (build->gather_trim_bytes)
			h2_cache_trim_past(build->cache, build->gather_trim_bytes);
		{
			char unit[96];

			snprintf(unit, sizeof(unit), "the Halo 3 weapon %s", tag_short_name(h3w_kinds[i].h3));
			h2_build_heap_unit(unit);
		}
		w = h3w_weapon_make(build, cache, i, kind);
		if (w && w->world.model != NONE && w->first_person.model != NONE && w->graph)
			h2w.weapons[h2w.count++] = w;
		else if (w)
		{
			platform_log("h3 weapons: %s not made (its models or animations could not be read): the stand-in stays", h3w_kinds[i].h3);
			h2w_graph_free(w->graph);
			free(w->h3);
			free(w);
		}
		else
			platform_log("h3 weapons: %s not found in %s", h3w_kinds[i].h3, h3_cache_name(cache));
	}
	h3_cache_close(cache);
}

/* a Halo 3 weapon's projectile's impact damage: the stand-in's damage effect
copied (its material response kept) with Halo 3's bounds, acceleration and
flags, in the weapon's damage slot, the projectile referring to it
(h2w_projectile_write left the reference empty: no Halo 2 damage tag) */
H2_ALIGN static void h3_weapons_damage_write(struct build *build, struct region *r, unsigned long instances, unsigned long projectile_root,
	unsigned long base_projectile_root, long slot, struct h2w_weapon const *w)
{
	long stand_in = base_projectile_root ?
		(short)read16(region_at(r, base_projectile_root + offsetof(struct projectile_definition, projectile.impact_damage) + 12)) : NONE;
	unsigned long from = stand_in >= 0 ? h2w_root(r, instances, stand_in) : 0, root;
	unsigned long flags;

	(void)build;
	if (!w->h3 || r->b.failed)
		return;
	root = from ? h2w_tag_copy(r, from, sizeof(struct damage_effect_definition), 'jpt!') : region_alloc(r, sizeof(struct damage_effect_definition));
	if (r->b.failed)
		return;
	write32(region_at(r, instances + XBOX_TAG_INSTANCE_SIZE * slot + 20), r->link + root);
	if (!from)
	{
		long m;

		for (m = 0; m < MAXIMUM_NUMBER_OF_MATERIAL_TYPES; m++)
			writef(region_at(r, root + offsetof(struct damage_effect_definition, damage.material_modifiers) + 4 * m), 1.0f);
	}
	writef(region_at(r, root + offsetof(struct damage_effect_definition, damage.damage_minimum)), w->h3->damage[0]);
	writef(region_at(r, root + offsetof(struct damage_effect_definition, damage.damage_lower_bound)), w->h3->damage[1]);
	writef(region_at(r, root + offsetof(struct damage_effect_definition, damage.damage_upper_bound)), w->h3->damage[2]);
	writef(region_at(r, root + offsetof(struct damage_effect_definition, damage.instantaneous_acceleration)), w->h3->damage[3]);
	/* (its flags: Halo 3's first ten Halo 2's and this engine's, its headshots
	- bit 1 - the multiplayer ones too, as h2w_melee_values_write) */
	flags = (w->h3->damage_flags & 0x3FF) | ((w->h3->damage_flags & 2) ? 1UL << 11 : 0);
	write32(region_at(r, root + offsetof(struct damage_effect_definition, damage.flags)), flags);
	region_reference(r, projectile_root + offsetof(struct projectile_definition, projectile.impact_damage), 'jpt!', tag_id(slot));
	if (getenv("HALO_H2_WEAPON_LOG") || getenv("HALO_H2_DEBUG"))
		platform_log("h3 weapons: %s: impact damage %.1f / %.1f..%.1f, acceleration %.3f, flags %lx (%s) on the stand-in's damage effect; "
			"the projectile written: velocity %.1f..%.1f wu/s, range %.1f, damage range %.1f..%.1f",
			w->name, w->h3->damage[0], w->h3->damage[1], w->h3->damage[2], w->h3->damage[3], flags, w->h3->category,
			readf(region_at(r, projectile_root + offsetof(struct projectile_definition, projectile.initial_velocity))) * 30.0f,
			readf(region_at(r, projectile_root + offsetof(struct projectile_definition, projectile.final_velocity))) * 30.0f,
			readf(region_at(r, projectile_root + offsetof(struct projectile_definition, projectile.maximum_range))),
			readf(region_at(r, projectile_root + offsetof(struct projectile_definition, projectile.air_damage_range_lower_bound))),
			readf(region_at(r, projectile_root + offsetof(struct projectile_definition, projectile.air_damage_range_upper_bound))));
}

#else

/* (built alone: nothing - h2_level.c compiles it) */
typedef int h3_weapons_compiled_in_h2_level;

#endif
