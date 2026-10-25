/*
H2_CAMPAIGN.C

port: a Halo 2 campaign level's structure BSPs and its objects' places
in them (h2_campaign.h).
*/

#include "cseries.h"
#include "cseries/errors.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "tag_files/tag_groups.h"
#include "h2_rules.h"
#include "h2_campaign.h"

#include <string.h>
#include <strings.h>

boolean h2_campaign_placement_bsps(
	struct scenario_object_datum const *placement,
	unsigned short *bsps)
{
	byte const *bytes = (byte const *)placement;

	if (!placement || bytes[H2_CAMPAIGN_PLACEMENT_MARK_OFFSET] != H2_CAMPAIGN_PLACEMENT_MARK || !h2_rules_level())
		return FALSE;
	memcpy(bsps, bytes + H2_CAMPAIGN_PLACEMENT_BSPS_OFFSET, sizeof(*bsps));

	return TRUE;
}

short h2_campaign_structure_bsp_index(
	char const *name)
{
	struct scenario *scenario = global_scenario_index != NONE ? global_scenario_get() : NULL;
	short index;

	if (!scenario || !name || !*name)
		return NONE;
	/* (a script's string may come quoted) */
	if (*name == '"')
		name++;
	for (index = 0; index < scenario->structure_bsp_references.count && index < MAXIMUM_STRUCTURE_BSPS_PER_SCENARIO; index++)
	{
		struct scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(
			&scenario->structure_bsp_references, index, struct scenario_structure_bsp_reference);
		char const *tag_name = reference->structure_bsp.index != NONE ? tag_get_name(reference->structure_bsp.index) : NULL;
		char const *last;
		size_t length = strlen(name);

		if (!tag_name)
			continue;
		last = strrchr(tag_name, '\\');
		last = last ? last + 1 : tag_name;
		if (length && name[length - 1] == '"')
			length--;
		if (strlen(last) == length && !strncasecmp(last, name, length))
			return index;
	}

	return NONE;
}

boolean h2_campaign_switch_bsp_by_name(
	char const *name)
{
	short index = h2_campaign_structure_bsp_index(name);

	if (index == NONE)
	{
		error(_error_silent, "switch_bsp_by_name: this level has no structure bsp named '%s'", name ? name : "");
		return FALSE;
	}
	scenario_switch_structure_bsp(index);

	return TRUE;
}
