/*
H2_WEAPON_COUNTER.C

port: a Halo 2 weapon's on-gun counter (the battle rifle's two digits).
Halo 2 draws each digit with an illum_detail shader whose bitmap image is
picked by the weapon's rounds (its animated parameter: input
primary_ammunition_tens or _ones). The converter (h2_weapons.c,
h2w_digit_shader) makes twenty shaders, h2\shaders\digits tens 0..9 and
digits ones 0..9, the model's parts drawn with the 0s; models.c asks here
for the one to draw instead: the tens' or ones' digit of the rounds in the
weapon's magazine. Each digit's tag is found by its name: a tag's index is
its salt (high half) and its place (low half), and the salt differs from tag
to tag, so the 0's index plus the digit is no tag (cache_files.c's "i don't
think ... is a tag index" halt, Oct 23). HALO_H2_NO_WEAPON_COUNTERS: none
(the converter's).
*/

#include "cseries.h"
#include "items/weapons.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"

#include <stdio.h>
#include <string.h>

static struct
{
	long scenario;
	long digits[2][10];  /* the tens' and ones' shader tags 0..9; NONE */
} h2wc = { NONE };

/* (models.c) the shader tag to draw a part of shader tag shader with, the
object (the weapon, first or third person) its own */
long h2_weapon_counter_shader(long object_index, long shader)
{
	struct object_datum *object;
	long rounds, place, digit, which;

	if (h2wc.scenario != global_scenario_index)
	{
		char name[64];

		h2wc.scenario = global_scenario_index;
		for (which = 0; which < 2; which++)
			for (digit = 0; digit < 10; digit++)
			{
				snprintf(name, sizeof(name), "h2\\shaders\\digits %s %ld", which ? "ones" : "tens", digit);
				h2wc.digits[which][digit] = tag_loaded('schi', name);
			}
	}
	if (shader == NONE)
		return shader;
	if (shader == h2wc.digits[0][0])
		which = 0;
	else if (shader == h2wc.digits[1][0])
		which = 1;
	else
		return shader;
	if (object_index == NONE || !(object = object_try_and_get(object_index)) || object->object.type != _object_type_weapon)
		return shader;
	rounds = ((struct weapon_datum *)object)->weapon.magazines[0].rounds_loaded;
	rounds = rounds < 0 ? 0 : rounds > 99 ? 99 : rounds;
	place = which == 0 ? rounds / 10 : rounds % 10;
	return h2wc.digits[which][place] != NONE ? h2wc.digits[which][place] : shader;
}
