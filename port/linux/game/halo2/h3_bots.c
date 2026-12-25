/*
H3_BOTS.C

port: the multiplayer bots' rules on a Halo 3 level (h3_bots.h).

mpbots.c plays every title's bots. What a Halo 3 level needs of them that
the other titles' levels do not is here, asked from mpbots.c's HALO_HALO2
blocks; off a Halo 3 level every answer is "as before".

The flag, the ball and the bomb: in this engine's game types the trigger
lets them go (Halo CE's rule for a weapon that is the game's flag, which the
Halo 3 game types played on it keep). A bot fires at any enemy it sees, so a
carrier dropped the flag or the ball within a second of seeing one, and took
it again a moment later: in ten minutes of CTF on Guardian (eight bots) 19
carries, 15 of them let go by a carrier still alive, and no capture. A
carrier on a Halo 3 level does not pull the trigger; it still strikes close
up, and goes where it went.

HALO_H3_BOTS=0: none of these rules (the bots as before), to compare.
*/

#include "cseries.h"
#include "h3_bots.h"

#include <stdlib.h>

boolean halo3_mode_active(void);

boolean h3_bots_active(void)
{
	static int off = -1;

	if (off < 0)
	{
		char const *value = getenv("HALO_H3_BOTS");

		off = value && !atoi(value);
	}
	return !off && halo3_mode_active();
}

boolean h3_bots_carrier_holds_fire(void)
{
	return h3_bots_active();
}
