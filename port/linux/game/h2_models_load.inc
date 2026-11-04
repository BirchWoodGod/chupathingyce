/*
H2_MODELS_LOAD.INC (included at the end of h2_level.c)

(port, feat/h2-models-at-load) A Halo 2 level's models and animations -
render models, collision models, animation graphs - made again from its MCC
map as the level loads, by the level builder's own code, so that one day
nothing of them need be in the made level and a fix to them needs no new
level. Step 1, HALO_H2_MODELS_AT_LOAD=1: the bipeds' (h2_biped.c: the
players' and the campaign's characters') made again at load into memory of
their own and compared, field by field, with the tags the level was made
with (h2_models_map_loaded's log line: "same" or the first difference). The
tags are put in the level's place by the shared create-at-load machinery
(feat/h2-globals-direct) once it is there; until then the level's own are
played.

The host: offsets below the tag cache's size are the loaded tag cache's (the
level's tags, read as they are: the kit's stock collision model a biped's is
copied from), offsets from it the models' own memory (scratch), whose
addresses begin at the tag cache's base plus its size - no tag points there,
so a pointer of the models' own is told from one into the loaded tags.
*/

#include "tag_files/tag_groups.h"

struct models_load_context
{
	struct build *build;            /* (a build of the map's cache alone: the converters' own) */
	struct region scratch;          /* the models made again */
	unsigned char *base;            /* the loaded tag cache's */
	unsigned long scratch_at;       /* the host's offsets from here are the scratch's */
	unsigned long *roots;           /* a made-again root (host offset) a loaded tag index, 0 none */
	long tag_count;
};

H2_ALIGN static unsigned char *models_load_at(void *context, unsigned long offset)
{
	struct models_load_context *c = context;

	return offset >= c->scratch_at ? region_at(&c->scratch, offset - c->scratch_at) : c->base + offset;
}

H2_ALIGN static unsigned long models_load_alloc(void *context, unsigned long size)
{
	struct models_load_context *c = context;

	return c->scratch_at + region_alloc(&c->scratch, size);
}

H2_ALIGN static unsigned long models_load_block(void *context, unsigned long field, long count, unsigned long size)
{
	struct models_load_context *c = context;

	if (field < c->scratch_at)
	{
		c->scratch.b.failed = TRUE;
		return 0;
	}
	return c->scratch_at + region_block(&c->scratch, field - c->scratch_at, count, size);
}

H2_ALIGN static void models_load_data(void *context, unsigned long field, void const *bytes, unsigned long size)
{
	struct models_load_context *c = context;

	if (field < c->scratch_at)
	{
		c->scratch.b.failed = TRUE;
		return;
	}
	region_data(&c->scratch, field - c->scratch_at, bytes, size);
}

H2_ALIGN static void models_load_reference(void *context, unsigned long field, unsigned long group, unsigned long id)
{
	struct models_load_context *c = context;

	if (field < c->scratch_at)
	{
		c->scratch.b.failed = TRUE;
		return;
	}
	region_reference(&c->scratch, field - c->scratch_at, group, id);
}

H2_ALIGN static boolean models_load_failed(void *context)
{
	return ((struct models_load_context *)context)->scratch.b.failed;
}

H2_ALIGN static unsigned long models_load_tag_id(void *context, long index)
{
	(void)context;
	return tag_id(index);
}

/* (a loaded tag's root: its offset in the tag cache) */
H2_ALIGN static unsigned long models_load_root_of(void *context, long index)
{
	struct models_load_context *c = context;
	void *root;

	if (index < 0 || index >= c->tag_count)
		return 0;
	if (c->roots[index])
		return c->roots[index];
	root = tag_get(tag_get_group_tag(index), index);
	return root && (unsigned char *)root >= c->base ? (unsigned long)((unsigned char *)root - c->base) : 0;
}

H2_ALIGN static void models_load_set_root(void *context, long index, unsigned long offset)
{
	struct models_load_context *c = context;

	if (index >= 0 && index < c->tag_count)
		c->roots[index] = offset;
}

H2_ALIGN static long models_load_find(char const *name, unsigned long group)
{
	struct tag_iterator iterator;
	long index;

	tag_iterator_new(&iterator, (long)group);
	while ((index = tag_iterator_next(&iterator)) != NONE)
	{
		if (tag_get_name(index) && !strcmp(tag_get_name(index), name))
			return index & 0xFFFF;
	}
	return NONE;
}

/* (a level's tag by its index in the table: tag_get takes it so, with no
salt - the kit's tags' salts are not the builder's tag_id's) */
#define MODELS_LOAD_DATUM(index) ((long)(index))

H2_ALIGN static long models_load_kit_find(void *context, unsigned long group, char const *name)
{
	(void)context;
	return models_load_find(name, group);
}

/* (gathering) the bitmaps a model's shaders draw: none made here, only
whether one would be (the shaders' tags are the level's) - a bitmap tag's
first image is drawn as bitmap_for takes it, a made one always is */
H2_ALIGN static long models_load_bitmap_for(void *context, long h2_tag)
{
	struct bitmap described;

	return bitmap_describe(((struct models_load_context *)context)->build, h2_tag, &described) ? 0 : NONE;
}

H2_ALIGN static long models_load_bitmap_made(void *context, char const *path, unsigned short width, unsigned short height,
	unsigned short format, unsigned short mipmaps, unsigned char *pixels, unsigned long size)
{
	(void)context; (void)path; (void)width; (void)height; (void)format; (void)mipmaps; (void)size;
	free(pixels);
	return 0;
}

/* (a Jackal's shield: the level's own plasma shader of its Halo 2 one -
shader_index's on the models' build, a plasma pass as the builder takes
it -, found among the level's tags by its path) */
H2_ALIGN static short models_load_level_shader(void *context, long h2_shader)
{
	struct models_load_context *c = context;
	short shader = shader_index(c->build, h2_shader);
	long index;

	if (shader == NONE || !c->build->shaders[shader].plasma_pass)
		return NONE;
	index = models_load_find(c->build->shaders[shader].path, 'shdr');
	if (getenv("HALO_H2_MODELS_AT_LOAD_LOG"))
		platform_log("h2 models at load: level shader %s: tag %ld", c->build->shaders[shader].path, index);
	return index != NONE && index < 0x7FFF ? (short)index : NONE;
}

H2_ALIGN static unsigned long models_load_level_shader_id(void *context, short level_shader)
{
	(void)context;
	return tag_id(level_shader);
}

H2_ALIGN static boolean models_load_collision_convert(void *context, unsigned long field, unsigned long h2, short material)
{
	struct models_load_context *c = context;

	if (field < c->scratch_at)
		return FALSE;
	return collision_convert(c->build, &c->scratch, field - c->scratch_at, h2, material);
}

H2_ALIGN static void models_load_host_make(struct h2_biped_host *host, struct models_load_context *c)
{
	memset(host, 0, sizeof(*host));
	host->context = c;
	host->cache = c->build->cache;
	host->bitmap_for = models_load_bitmap_for;
	host->bitmap_made = models_load_bitmap_made;
	host->alloc = models_load_alloc;
	host->at = models_load_at;
	host->block = models_load_block;
	host->data = models_load_data;
	host->reference = models_load_reference;
	host->failed = models_load_failed;
	host->tag_id = models_load_tag_id;
	host->root_of = models_load_root_of;
	host->set_root = models_load_set_root;
	host->kit_find = models_load_kit_find;
	host->level_shader = models_load_level_shader;
	host->level_shader_id = models_load_level_shader_id;
	host->collision_convert = models_load_collision_convert;
	host->link = (unsigned long)c->base;
	host->models_only = TRUE;
}

/* ---------- the proof: a made-again tag against the level's */

struct models_compare
{
	struct models_load_context *c;
	unsigned long bytes, differ;
	long tags, tags_differ;
	unsigned long effect_bytes;
	char first[240], effect_first[200];
	char const *tag;
};

/* a pointer of the made-again models (size bytes there), NULL if it is
not one */
H2_ALIGN static unsigned char *models_compare_made(struct models_load_context *c, unsigned long p, unsigned long size)
{
	unsigned long link = c->scratch.link;

	if (!p)
		return NULL;
	if (p >= link)
		return p - link <= c->scratch.b.size && size <= c->scratch.b.size - (p - link) ? region_at(&c->scratch, p - link) : NULL;
	return (unsigned char *)p;
}

H2_ALIGN static void models_compare_note(struct models_compare *m, char const *what, unsigned long offset)
{
	if (!m->first[0])
		snprintf(m->first, sizeof(m->first), "%s: %s at +0x%lX", m->tag, what, offset);
}

/* the pointers' words of a struct of layout at at (blocks', datas' and
references' names' addresses), marked in mask (size bytes) */
H2_ALIGN static void models_compare_mark(unsigned short layout, unsigned char *mask, unsigned long size, unsigned long at, int depth)
{
	long count, i;

	if (layout == HALO_TAG_LAYOUT_NONE || layout == HALO_TAG_LAYOUT_UNKNOWN || depth > 16)
		return;
	count = halo_tag_layout_field_count(layout);
	for (i = 0; i < count; i++)
	{
		struct halo_tag_layout_field field;
		unsigned long f, word = 0;

		if (!halo_tag_layout_field(layout, i, &field))
			continue;
		f = at + field.offset;
		switch (field.kind)
		{
		case HALO_TAG_LAYOUT_FIELD_BLOCK: word = f + 4; break;
		case HALO_TAG_LAYOUT_FIELD_DATA: word = f + 12; break;
		case HALO_TAG_LAYOUT_FIELD_REFERENCE:
			/* (a reference's bytes their distance from its start, one more:
			its group, its name's length and its tag id told apart from the
			rest, its name's address a pointer) */
			if (f + 16 <= size)
			{
				int k;

				for (k = 0; k < 16; k++)
					mask[f + k] = (unsigned char)(k + 1);
			}
			word = f + 4;
			break;
		case HALO_TAG_LAYOUT_FIELD_POINTER: word = f; break;
		case HALO_TAG_LAYOUT_FIELD_STRUCT:
			models_compare_mark(field.child, mask, size, f, depth + 1);
			continue;
		default:
			continue;
		}
		if (word + 4 <= size)
			memset(mask + word, 255, 4);
	}
}

H2_ALIGN static void models_compare_children(struct models_compare *m, unsigned short layout, unsigned char const *loaded,
	unsigned char const *made, unsigned long offset, int depth);

/* a struct of layout (size bytes) of the level's (loaded) against the made
again one (made): its bytes but its pointers, then what its blocks and
datas point to */
H2_ALIGN static void models_compare_struct(struct models_compare *m, unsigned short layout, unsigned char const *loaded,
	unsigned char const *made, unsigned long size, unsigned long offset, int depth)
{
	unsigned char *mask = calloc(1, size ? size : 1);
	unsigned long b;

	if (!mask)
		return;
	models_compare_mark(layout, mask, size, 0, 0);
	m->bytes += size;
	for (b = 0; b < size; b++)
	{
		/* (an effect's reference: what h2_effects.c writes into a collision
		model after it is made - the shield's and regions' effects -, the
		effects' part, not the model's: counted apart) */
		if (mask[b] && mask[b] != 255 && loaded[b] != made[b])
		{
			unsigned long start = b - (unsigned long)(mask[b] - 1);

			if (read32(loaded + start) == 'effe' || read32(made + start) == 'effe')
			{
				m->effect_bytes++;
				if (!m->effect_first[0])
					snprintf(m->effect_first, sizeof(m->effect_first), "%s +0x%lX: %08lx, made again %08lx", m->tag, offset + start,
						read32(loaded + start + 12), read32(made + start + 12));
				continue;
			}
		}
		if ((!mask[b] || mask[b] != 255) && loaded[b] != made[b])
		{
			m->differ++;
			if (!m->first[0])
				snprintf(m->first, sizeof(m->first), "%s: a byte at +0x%lX (the word there %08lx, made again %08lx)", m->tag,
					offset + b, read32(loaded + (b & ~3UL)), read32(made + (b & ~3UL)));
			if (getenv("HALO_H2_MODELS_AT_LOAD_LOG") && m->differ < 64)
				platform_log("h2 models at load: %s: +0x%lX: %08lx, made again %08lx", m->tag, offset + b, read32(loaded + (b & ~3UL)),
					read32(made + (b & ~3UL)));
		}
	}
	free(mask);
	models_compare_children(m, layout, loaded, made, offset, depth);
}

/* what a struct's blocks and datas (its struct fields' too) point to */
H2_ALIGN static void models_compare_children(struct models_compare *m, unsigned short layout, unsigned char const *loaded,
	unsigned char const *made, unsigned long offset, int depth)
{
	long count, i;

	if (layout == HALO_TAG_LAYOUT_NONE || layout == HALO_TAG_LAYOUT_UNKNOWN || depth > 16)
		return;
	count = halo_tag_layout_field_count(layout);
	for (i = 0; i < count; i++)
	{
		struct halo_tag_layout_field field;
		unsigned long f;

		if (!halo_tag_layout_field(layout, i, &field))
			continue;
		f = field.offset;
		if (field.kind == HALO_TAG_LAYOUT_FIELD_STRUCT)
			models_compare_children(m, field.child, loaded + f, made + f, offset + f, depth + 1);
		else if (field.kind == HALO_TAG_LAYOUT_FIELD_BLOCK)
		{
			long n = (long)read32(loaded + f), e;
			unsigned long bytes = n > 0 ? (unsigned long)n * field.child_size : 0;
			unsigned char const *a, *c;

			if ((long)read32(made + f) != n)
			{
				m->differ += 4;
				models_compare_note(m, "a block's count", offset + f);
				continue;
			}
			if (n <= 0 || !field.child_size)
				continue;
			a = (unsigned char const *)read32(loaded + f + 4);
			c = models_compare_made(m->c, read32(made + f + 4), bytes);
			if (!a || !c)
			{
				m->differ += bytes;
				models_compare_note(m, a ? "a block not made" : "a block not loaded", offset + f);
				continue;
			}
			for (e = 0; e < n; e++)
				models_compare_struct(m, field.child, a + field.child_size * e, c + field.child_size * e, field.child_size,
					0, depth + 1);
		}
		else if (field.kind == HALO_TAG_LAYOUT_FIELD_DATA)
		{
			unsigned long n = read32(loaded + f);
			unsigned char const *a, *c;

			if (read32(made + f) != n)
			{
				m->differ += 4;
				models_compare_note(m, "a data's size", offset + f);
				continue;
			}
			if (!n)
				continue;
			a = (unsigned char const *)read32(loaded + f + 12);
			c = models_compare_made(m->c, read32(made + f + 12), n);
			m->bytes += n;
			if (!a || !c)
			{
				m->differ += n;
				models_compare_note(m, "a data not there", offset + f);
			}
			else if (memcmp(a, c, n))
			{
				unsigned long k;

				for (k = 0; k < n; k++)
					m->differ += a[k] != c[k];
				models_compare_note(m, "a data's bytes", offset + f);
			}
		}
	}
}

/* a model's parts' vertices and strips (pointers of no layout: the
Xbox's buffers): CE_MODEL_GEOMETRY_SIZE 0x30 (parts at 0x24),
CE_MODEL_PART_SIZE 0x68 (strip count 0x48, strip 0x4C, vertex count 0x58,
vertices 0x60), 32 bytes a compressed vertex */
H2_ALIGN static void models_compare_model_buffers(struct models_compare *m, unsigned char const *loaded, unsigned char const *made)
{
	long g, geometry_count = (long)read32(loaded + 0xD0);
	unsigned char const *a = (unsigned char const *)read32(loaded + 0xD0 + 4);
	unsigned char const *c = models_compare_made(m->c, read32(made + 0xD0 + 4), (unsigned long)geometry_count * 0x30);

	if (geometry_count <= 0 || !a || !c || (long)read32(made + 0xD0) != geometry_count)
		return;
	for (g = 0; g < geometry_count; g++)
	{
		long p, part_count = (long)read32(a + 0x30 * g + 0x24);
		unsigned char const *pa = (unsigned char const *)read32(a + 0x30 * g + 0x24 + 4);
		unsigned char const *pc = models_compare_made(m->c, read32(c + 0x30 * g + 0x24 + 4), (unsigned long)part_count * 0x68);

		if (part_count <= 0 || !pa || !pc || (long)read32(c + 0x30 * g + 0x24) != part_count)
			continue;
		for (p = 0; p < part_count; p++)
		{
			unsigned char const *x = pa + 0x68 * p, *y = pc + 0x68 * p;
			unsigned long vertex_bytes = read32(x + 0x58) * 32UL, strip_bytes = (read32(x + 0x48) + 2UL) * 2UL;
			unsigned char const *va = (unsigned char const *)read32(x + 0x60), *vc;
			unsigned char const *sa = (unsigned char const *)read32(x + 0x4C), *sc;

			if (read32(x + 0x58) != read32(y + 0x58) || read32(x + 0x48) != read32(y + 0x48))
				continue;
			vc = models_compare_made(m->c, read32(y + 0x60), vertex_bytes);
			sc = models_compare_made(m->c, read32(y + 0x4C), strip_bytes);
			m->bytes += vertex_bytes + strip_bytes;
			if (!va || !vc || memcmp(va, vc, vertex_bytes))
			{
				m->differ += vertex_bytes;
				models_compare_note(m, "a part's vertices", 0x68 * (unsigned long)p);
			}
			if (!sa || !sc || memcmp(sa, sc, strip_bytes))
			{
				m->differ += strip_bytes;
				models_compare_note(m, "a part's strip", 0x68 * (unsigned long)p);
			}
		}
	}
}

/* (h2_level.c) a level's tags loaded (cache_files.c): with
HALO_H2_MODELS_AT_LOAD=1 its bipeds' models, graphs and collision models
made again from its MCC map and compared with the level's */
void h2_models_map_loaded(char const *map_name)
{
	char const *setting = getenv("HALO_H2_MODELS_AT_LOAD");
	char const *directory = map_name ? h2_maps_directory_of(map_name) : NULL;
	struct models_load_context c;
	struct h2_biped_host host;
	struct h2_bipeds *bipeds = NULL;
	struct h2_cache *cache;
	struct models_compare m;
	char why[160], name[300];
	unsigned long group;
	unsigned long long started;
	long first = NONE, count, i, parts;

	if (!setting || strcmp(setting, "1") || !directory || !h2_level_is_halo2_map(directory, map_name))
		return;
	started = vita_host_time_us();
	if (!(cache = h2_cache_open(directory, map_name, why, sizeof(why))))
	{
		platform_log("h2 models at load: %s.map cannot be read: %s", map_name, why);
		return;
	}
	memset(&c, 0, sizeof(c));
	c.base = (unsigned char *)physical_memory_get_tag_cache_base_address();
	c.scratch_at = (unsigned long)TAG_CACHE_SIZE;
	c.scratch.link = (unsigned long)c.base + c.scratch_at;
	c.tag_count = halo_loaded_tag_count;
	c.build = calloc(1, sizeof(*c.build));
	c.roots = calloc((size_t)(c.tag_count + 1), sizeof(*c.roots));
	if (!c.build || !c.roots)
		goto done;
	c.build->cache = cache;
	models_load_host_make(&host, &c);
	bipeds = h2_bipeds_gather(&host);
	count = h2_bipeds_tag_count(bipeds);
	/* (its first tag's place in the level's table, by its name: every one
	of them where the level has it, or none compared) */
	if (count > 0 && h2_bipeds_tag_describe(bipeds, 0, &group, name, sizeof(name)))
		first = models_load_find(name, group);
	for (i = 0; first != NONE && i < count; i++)
	{
		if (!h2_bipeds_tag_describe(bipeds, i, &group, name, sizeof(name)) || first + i >= c.tag_count ||
			!tag_get_name(MODELS_LOAD_DATUM(first + i)) || strcmp(tag_get_name(MODELS_LOAD_DATUM(first + i)), name) ||
			(unsigned long)tag_get_group_tag(MODELS_LOAD_DATUM(first + i)) != group)
		{
			platform_log("h2 models at load: %s: the bipeds' tag %ld (%.4s %s) is not the level's: not compared", map_name, i,
				(char const *)&group, name);
			first = NONE;
		}
	}
	if (first == NONE)
	{
		platform_log("h2 models at load: %s: no bipeds' tags to compare (%ld made again)", map_name, count);
		goto done;
	}
	/* (the parts' buffer tables, the models' own) */
	parts = h2_bipeds_buffer_count(bipeds);
	host.vertex_table = models_load_alloc(&c, 12UL * (unsigned long)(parts + 1));
	host.index_table = models_load_alloc(&c, 12UL * (unsigned long)(parts + 1));
	if (!h2_bipeds_write(bipeds, &host, first))
	{
		platform_log("h2 models at load: %s: the bipeds' models could not be made again (%lu KB)", map_name, c.scratch.b.size / 1024);
		goto done;
	}
	memset(&m, 0, sizeof(m));
	m.c = &c;
	for (i = 0; i < count; i++)
	{
		unsigned long before_bytes = m.bytes, before_differ = m.differ;
		unsigned long size;
		unsigned char const *loaded, *made;

		/* (h2_bipeds_write numbered them the level's) */
		if (!h2_bipeds_tag_describe(bipeds, first + i, &group, name, sizeof(name)))
			continue;
		size = group == 'mode' ? 0xE8 : group == 'coll' ? 0x298 : group == 'antr' ? 0x80 : 0;
		if (!size)
			continue;
		m.tags++;
		m.tag = tag_get_name(MODELS_LOAD_DATUM(first + i));
		loaded = (unsigned char const *)tag_get(group, MODELS_LOAD_DATUM(first + i));
		made = c.roots[first + i] ? models_load_at(&c, c.roots[first + i]) : NULL;
		if (!loaded || !made)
		{
			m.tags_differ++;
			models_compare_note(&m, made ? "the level's tag has no data" : "not made again", 0);
			continue;
		}
		models_compare_struct(&m, halo_tag_layout_root(group), loaded, made, size, 0, 0);
		if (group == 'mode')
			models_compare_model_buffers(&m, loaded, made);
		if (m.differ != before_differ)
			m.tags_differ++;
		if (getenv("HALO_H2_MODELS_AT_LOAD_LOG"))
			platform_log("h2 models at load: %c%c%c%c %s: %lu bytes, %lu differ%s%s", (int)(group >> 24), (int)(group >> 16 & 255),
				(int)(group >> 8 & 255), (int)(group & 255), m.tag, m.bytes - before_bytes, m.differ - before_differ,
				m.first[0] ? "; first: " : "", m.first);
	}
	platform_log("h2 models at load: %s: the bipeds' %ld models, graphs and collision models made again from the MCC map in %.0f ms "
		"(%lu KB): %s - %lu bytes compared, %lu differ, %ld of %ld tags%s%s; %lu bytes of effects' references the effects "
		"pass wrote after (h2_effects.c)%s%s", map_name, m.tags,
		(double)(vita_host_time_us() - started) / 1000.0, c.scratch.b.size / 1024, m.differ ? "DIFFERENT" : "the same as the level's",
		m.bytes, m.differ, m.tags_differ, m.tags, m.first[0] ? "; first: " : "", m.first, m.effect_bytes,
		m.effect_first[0] ? ", first: " : "", m.effect_first);
done:
	if (bipeds)
		h2_bipeds_free(bipeds);
	bytes_free(&c.scratch.b);
	free(c.roots);
	free(c.build);
	h2_cache_close(cache);
}
