/*
SCENE_PACK_RECIPES_TEST.C

The recipes the game makes (scene_pack_recipes.h): looks' never run out, never
take the room of the others, a name kept twice is one entry.
*/

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "scene_pack_recipes.h"

static struct scene_pack_recipes recipes;

static char *text_of(int value)
{
	char *text = malloc(16);

	snprintf(text, 16, "%d", value);
	return text;
}

static int put(char const *name, int value)
{
	char *text = text_of(value), *replaced = NULL;
	int kept = scene_pack_recipes_put(&recipes, name, text, strlen(text), &replaced);

	if (!kept)
		free(text);
	free(replaced);
	return kept;
}

static void look_name(char *name, int index)
{
	snprintf(name, SCENE_PACK_RECIPES_NAME_SIZE, "h3_%08x", (unsigned)index);
}

/* a joiner's looks without end: always kept, Forge and the models never starved */
static void test_looks_never_starve(void)
{
	char name[SCENE_PACK_RECIPES_NAME_SIZE];
	int index;

	for (index = 0; index < 100000; index++)
	{
		look_name(name, index);
		assert(put(name, index));
	}
	assert(put("forge_blocks_bloodgulch", 1));
	assert(put("ce_model", 2));
	assert(scene_pack_recipes_find(&recipes, "forge_blocks_bloodgulch", NULL));
	/* (the last named are there, the first gone) */
	look_name(name, 99999);
	assert(scene_pack_recipes_find(&recipes, name, NULL));
	look_name(name, 100000 - MAXIMUM_LOOK_RECIPES);
	assert(scene_pack_recipes_find(&recipes, name, NULL));
	look_name(name, 100000 - MAXIMUM_LOOK_RECIPES - 1);
	assert(!scene_pack_recipes_find(&recipes, name, NULL));
}

/* the first pool stays a limit: it is what a machine's own files make */
static void test_made_pool_full(void)
{
	char name[SCENE_PACK_RECIPES_NAME_SIZE];
	int index, kept = 0;

	for (index = 0; index < MAXIMUM_MADE_RECIPES + 10; index++)
	{
		snprintf(name, sizeof(name), "made_%d", index);
		kept += put(name, index);
	}
	/* (two were kept by the test before) */
	assert(kept == MAXIMUM_MADE_RECIPES - 2);
	/* (and its names can be registered again when it is full) */
	assert(put("made_0", 7));
}

/* a name registered again is the same entry, its text the new one; the least
recently named goes, not the first in */
static void test_named_again(void)
{
	char name[SCENE_PACK_RECIPES_NAME_SIZE], keep[SCENE_PACK_RECIPES_NAME_SIZE];
	unsigned long size = 0;
	int index;

	look_name(keep, 500000);
	assert(put(keep, 1));
	for (index = 1; index < 1000; index++)
	{
		look_name(name, 500000 + index);
		assert(put(name, index));
		assert(put(keep, 2));
	}
	assert(!strcmp(scene_pack_recipes_find(&recipes, keep, &size), "2"));
	assert(size == 1);
}

int main(void)
{
	test_looks_never_starve();
	test_made_pool_full();
	test_named_again();
	printf("scene pack recipes: passed\n");
	return 0;
}
