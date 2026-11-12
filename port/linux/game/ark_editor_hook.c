/*
ARK_EDITOR_HOOK.C

The idle definitions of Ark Editor's hooks (ark_editor_hook.h): weak, so
that the editor's own units (the private tools repository's editor/*.c,
built in with `configure.py --editor DIR`) replace them when linked, and
a build without them changes nothing.
*/

#include "cseries.h"

#include <stdlib.h>

#include "ark_editor_hook.h"
#ifdef HALO_LINUX
#include "render_epoch.h" /* HALO_ENV_ONCE */
#endif

#define ARK_WEAK __attribute__((weak))

boolean ark_editor_enabled(
	void)
{
#if defined(HALO_VITA) || defined(HALO_ANDROID)
	return FALSE;
#else
	char const *setting = HALO_ENV_ONCE("HALO_EDITOR");

	return setting && atoi(setting) != 0;
#endif
}

ARK_WEAK boolean ark_editor_active(
	void)
{
	return FALSE;
}

ARK_WEAK void ark_editor_update(
	void)
{
}

ARK_WEAK void ark_editor_draw(
	short local_player_index)
{
	(void)local_player_index;
}

ARK_WEAK void ark_editor_render_world(
	void)
{
}

ARK_WEAK boolean ark_editor_command(
	char const *arguments)
{
	(void)arguments;
	return FALSE;
}

ARK_WEAK boolean ark_editor_pointer_wanted(
	void)
{
	return FALSE;
}

ARK_WEAK void ark_editor_pointer_update(
	struct halo_ui_pointer const *pointer,
	boolean present)
{
	(void)pointer;
	(void)present;
}

ARK_WEAK boolean ark_editor_console_output(
	char const *text,
	union real_argb_color const *color)
{
	(void)text;
	(void)color;
	return FALSE;
}
