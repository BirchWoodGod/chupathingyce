/*
H3_DELTA_MARK.H

(Halo 3 mode) the Delta mark of a verified Delta player as Halo 3's screens
draw it - the lobby's roster, the scoreboard, the carnage report: Halo 1's
mark (halo_delta_mark.h: an outline triangle standing on its base), made
once as a small texture, white with its coverage in alpha, which each
screen draws after a verified name in its own light blue.
*/

#ifndef H3_DELTA_MARK_H
#define H3_DELTA_MARK_H

#include <string.h>
#include "halo_delta_mark.h"

enum
{
	/* the texture's side (a power of two); the mark is H3_DELTA_MARK_HEIGHT high at its bottom, as wide as it is */
	H3_DELTA_MARK_SIDE = 32,
	H3_DELTA_MARK_HEIGHT = 28,
};

/* Halo 1's lobby's colour of the mark (0xRRGGBB) */
#define H3_DELTA_MARK_RGB 0x7CC0FFUL

/* the mark's pixels: H3_DELTA_MARK_SIDE square, BGRA, white, the mark's coverage in alpha (its box's top left is the
texture's, its width halo_delta_mark_width(H3_DELTA_MARK_HEIGHT) = H3_DELTA_MARK_SIDE) */
static inline void h3_delta_mark_bgra(unsigned char *bgra)
{
	unsigned char coverage[H3_DELTA_MARK_SIDE * H3_DELTA_MARK_SIDE];
	int i;

	memset(coverage, 0, sizeof(coverage));
	halo_delta_mark_draw(coverage + H3_DELTA_MARK_SIDE * (H3_DELTA_MARK_SIDE - H3_DELTA_MARK_HEIGHT),
		halo_delta_mark_width(H3_DELTA_MARK_HEIGHT), H3_DELTA_MARK_HEIGHT, H3_DELTA_MARK_SIDE);
	for (i = 0; i < H3_DELTA_MARK_SIDE * H3_DELTA_MARK_SIDE; i++)
	{
		bgra[4 * i] = bgra[4 * i + 1] = bgra[4 * i + 2] = 255;
		bgra[4 * i + 3] = coverage[i];
	}
}

/* the mark drawn for a text whose capitals are cap high: its box's width and height in the same units (the texture's
whole square, the mark at its bottom) */
static inline float h3_delta_mark_box(float cap)
{
	return cap * (float)H3_DELTA_MARK_SIDE / (float)H3_DELTA_MARK_HEIGHT;
}

#endif
