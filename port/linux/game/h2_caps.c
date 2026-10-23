/*
H2_CAPS.C

The Halo 2 / Halo 3 converters' limits by platform tier (h2_caps.h).
*/

/* ---------- headers */

#include "h2_caps.h"

#include <stdlib.h>
#include <string.h>

void platform_log(char const *format, ...);

/* ---------- code */

int h2_caps_tier(void)
{
#if H2_CAPS_PC_BUILD
	static int tier = -1;

	if (tier < 0)
	{
		char const *text = getenv("HALO_H2_CAPS");

		tier = text && !strcmp(text, "vita") ? _h2_caps_tier_vita : _h2_caps_tier_pc;
		platform_log("h2 caps: the %s tier%s", tier == _h2_caps_tier_pc ? "PC" : "Vita",
			text && tier == _h2_caps_tier_vita ? " (HALO_H2_CAPS=vita)" : "");
	}
	return tier;
#else
	return _h2_caps_tier_vita;
#endif
}

long h2_caps_graph_animations(void)
{
	return h2_caps_tier() == _h2_caps_tier_pc ? H2_CAPS_MAXIMUM_GRAPH_ANIMATIONS : 256;
}

long h2_caps_animation_variants(void)
{
	return h2_caps_tier() == _h2_caps_tier_pc ? H2_CAPS_MAXIMUM_ANIMATION_VARIANTS : 2;
}

long h2_caps_graph_seats(void)
{
	return h2_caps_tier() == _h2_caps_tier_pc ? H2_CAPS_MAXIMUM_GRAPH_SEATS : 32;
}

long h2_caps_seat_classes(void)
{
	return h2_caps_tier() == _h2_caps_tier_pc ? H2_CAPS_MAXIMUM_SEAT_CLASSES : 12;
}

long h2_caps_class_types(void)
{
	return h2_caps_tier() == _h2_caps_tier_pc ? H2_CAPS_MAXIMUM_CLASS_TYPES : 16;
}

unsigned long h2_caps_level_word(void)
{
	return h2_caps_tier() == _h2_caps_tier_pc ? 0x50430001UL : 0;   /* ('PC', the PC tier's first set of caps) */
}
