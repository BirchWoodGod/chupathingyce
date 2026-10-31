/*
SCENE_PACK_ROOM_TEST.C

scene_pack_room_fill: what a structure bsp's load clears of the tag cache, the
packs' bytes and a build's scratch kept (scene_pack_room.h).
*/

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "scene_pack_room.h"

enum { ROOM = 1000 };

static unsigned char room[ROOM];

static void range_is(int first, int end, unsigned char value)
{
	int at;

	for (at = first; at < end; at++)
		assert(room[at] == value);
}

/* the packs after the tags, the bsps' place, the packs after the bsps, a build's
scratch after them: only the free room is cleared, the bsps' place with it */
static void test_after_bsps(void)
{
	struct scene_pack_room_range kept[3];

	memset(room, 0x11, sizeof(room));
	kept[0].first = room + 100, kept[0].end = room + 150;
	kept[1].first = room + 600, kept[1].end = room + 700;
	kept[2].first = room + 700, kept[2].end = room + ROOM;
	assert(scene_pack_room_fill(room + 100, room + ROOM, kept, 3, 0xCD) == 450);
	range_is(0, 150, 0x11);
	range_is(150, 600, 0xCD);
	range_is(600, ROOM, 0x11);
}

/* nothing kept: everything cleared */
static void test_nothing_kept(void)
{
	struct scene_pack_room_range kept[3];

	memset(kept, 0, sizeof(kept));
	memset(room, 0x11, sizeof(room));
	assert(scene_pack_room_fill(room + 200, room + ROOM, kept, 3, 0xCD) == 800);
	range_is(0, 200, 0x11);
	range_is(200, ROOM, 0xCD);
}

/* out of order, overlapping, reaching past either end */
static void test_ranges_any_way(void)
{
	struct scene_pack_room_range kept[4];

	memset(room, 0x11, sizeof(room));
	kept[0].first = room + 500, kept[0].end = room + 900;
	kept[1].first = room + 50, kept[1].end = room + 150;
	kept[2].first = room + 400, kept[2].end = room + 600;
	kept[3].first = room + 950, kept[3].end = room + ROOM;
	assert(scene_pack_room_fill(room + 100, room + 980, kept, 4, 0xCD) == 300);
	range_is(100, 150, 0x11);
	range_is(150, 400, 0xCD);
	range_is(400, 900, 0x11);
	range_is(900, 950, 0xCD);
	range_is(950, ROOM, 0x11);
}

/* a range of no bytes keeps nothing, nor stops the fill */
static void test_empty_range(void)
{
	struct scene_pack_room_range kept[1];

	memset(room, 0x11, sizeof(room));
	kept[0].first = kept[0].end = room + 300;
	assert(scene_pack_room_fill(room, room + ROOM, kept, 1, 0xCD) == ROOM);
	range_is(0, ROOM, 0xCD);
}

int main(void)
{
	test_after_bsps();
	test_nothing_kept();
	test_ranges_any_way();
	test_empty_range();
	printf("scene pack room: passed\n");
	return 0;
}
