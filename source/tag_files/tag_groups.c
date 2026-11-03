/*
TAG_GROUPS.C
*/

/* ---------- headers */

#include "cseries.h"
#include "errors.h"
#include "tag_files.h"
#include "byte_swapping.h"
#include <stdlib.h>
#include "tag_groups.h"

#ifdef HALO_LINUX
/* ---------- constants */

enum
{
	/* port: the most bytes of the empty data (tag_empty_data): more than
	any tag's root or any block's element */
	TAG_EMPTY_DATA_SIZE = 0x10000,
};

/* ---------- globals */

/* port: (tag_empty_data) */
static unsigned long tag_empty_data_bytes[TAG_EMPTY_DATA_SIZE / sizeof(unsigned long)];

/* ---------- private code */

/* port: an index past what it indexes, logged once */
void tag_index_error(
	char const *what,
	long index,
	long count)
{
	static boolean logged = FALSE;

	if (!logged)
	{
		logged = TRUE;
		error(_error_silent, "#%ld is not a %s index in [#0,#%ld): an empty one is used", index, what, count);
	}

	return;
}

/* port (from OpenCE, "Validate map tags before loading"): what an index
into a tag block, a tag's data or the tags that is not one gives
(tag_block_get_element_with_size, tag_data_get_pointer, tag_get, and the
release builds' inline forms in tag_groups.h): TAG_EMPTY_DATA_SIZE bytes of
zeros, zeroed again each time, in place of whatever lies past the block,
the data or the tags. Map data is untrusted: an index a crafted map gave
reads an element or tag with nothing in it (no elements in its blocks, no
tags referenced) instead of memory past it, and a write lands nowhere that
matters. */
void *tag_empty_data_sized(
	long size)
{
	if (size < 0 || size > TAG_EMPTY_DATA_SIZE)
	{
		return NULL;
	}
	/* (perf/vita-fable) The 64 KB were zeroed on every call: the empty
	data stands in for tag_get's missing tag, and a particle whose
	definition index is NONE (Halo 2 effects make some every tick, deleted
	at their first update) cost particles_update a 64 KB memset each - 11%
	of the harness's game thread in a Zanzibar fight (debug.txt: "#-1 is
	not a tag index"). HALO_EMPTY_TAG_REZERO=0: zeroed once, at the first
	call; the bytes stay zero unless a caller writes through an empty
	element, which only a crafted map's bad index could make the game do -
	the memory is still this buffer, never past a block. Default 1 (as
	before) until the owner decides. */
	{
		static int rezero = -1;
		static boolean zeroed;

		if (rezero < 0)
		{
			const char *setting = getenv("HALO_EMPTY_TAG_REZERO");

			rezero = !setting || atoi(setting) != 0;
		}
		if (rezero || !zeroed)
		{
			csmemset(tag_empty_data_bytes, 0, sizeof(tag_empty_data_bytes));
			zeroed = TRUE;
		}
	}

	return tag_empty_data_bytes;
}
#endif

/* ---------- public code */

long verify_tag_reference(
	const struct tag_reference *reference)
{
	long index;

	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3055, reference);
	index = tag_loaded(reference->group_tag, reference->name);
	
	match_vassert(
		"c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3061, reference->index==index,
		csprintf(temporary,
			"tag reference \"%s\" and actual index do not match: is %08lX but should be %08lX",
			reference->name,
			reference->index,
			index));

	return index;
}

void* tag_data_get_pointer(
	const struct tag_data *data,
	long offset, 
	long size) 
{
	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3073, size>=0);
	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3074, offset>=0 && offset+size<=data->size);
#ifdef HALO_LINUX
	/* port: bytes past the data are the empty data's (tag_empty_data) */
	if (size < 0 || offset < 0 || offset > data->size || size > data->size - offset || (size && !data->address))
	{
		tag_index_error("data", offset, data->size);
		return tag_empty_data_sized(size);
	}
#endif

	return (void *)((byte *)data->address + offset);
}

void *tag_block_get_element_with_size(
	const struct tag_block *block,
	long index, 
	long element_size) 
{
	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3084, block);
	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3085, block->count>=0);
	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3086, !block->definition || block->definition->element_size==element_size);

	match_vassert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3089, index>=0 && index<block->count,
		csprintf(temporary,
			"#%d is not a valid %s index in [#0,#%d)",
			index,
			block->definition ? block->definition->name : "<unknown>", block->count));
	match_assert("c:\\halo\\SOURCE\\tag_files\\tag_groups.c", 3090, block->address);
#ifdef HALO_LINUX
	/* port: an element past the block (an index a map's data gave, which
	nothing checked) is the empty data (tag_empty_data) */
	if (index < 0 || index >= block->count || !block->address)
	{
		tag_index_error("block element", index, block->count);
		return tag_empty_data_sized(element_size);
	}
#endif

	return (void *)((byte *)block->address + (index * element_size));
}
