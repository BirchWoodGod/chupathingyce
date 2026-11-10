/*
ARK_EDITOR_HOOK.H

The hooks Ark Editor takes over (ark_editor_hook.c: their weak, idle
definitions). Ark Editor is the PC authoring tool of the mode layouts
(Firefight, Command and Warzone maps on top of the player's own maps): it
lives in the owner's private tools repository (project-ark-tools, editor/),
whose units a build configured with `configure.py --editor DIR` compiles
and links into build/linux/halo, where their strong definitions of these
replace the idle ones. A build without it has the idle ones: nothing
changes. The editor edits the layout through Forge's shared core
(forge.h's forge_editor_* API), which Forge on the Vita uses as well; only
the PC window's own UI is the tools repository's.

Every hook is called by forge.c (and ui_widget.c for the pointer) whether or
not the editor is linked; each idle one returns FALSE or does nothing. The
editor runs only when HALO_EDITOR=1 is in the environment of a desktop
build (ark_editor_enabled).
*/

#ifndef __ARK_EDITOR_HOOK_H
#define __ARK_EDITOR_HOOK_H

struct halo_ui_pointer;

/* whether the editor is asked for: HALO_EDITOR=1, a desktop build */
boolean ark_editor_enabled(
	void);

/* (forge.c forge_pad_get) whether the editor owns the monitor's buttons,
keys and pointer now (the sticks and the mouse's look stay the camera's) */
boolean ark_editor_active(
	void);

/* (forge_update, after the session's update) the editor's own update */
void ark_editor_update(
	void);

/* (forge_draw) the editor's panels over the monitor's HUD */
void ark_editor_draw(
	short local_player_index);

/* (forge_render_world) the editor's drawn things in the world */
void ark_editor_render_world(
	void);

/* ("forge editor <arguments>", the console and the tests) */
boolean ark_editor_command(
	char const *arguments);

/* (ui_widget.c) whether the editor wants the free mouse pointer, and the
pointer each frame while it has it */
boolean ark_editor_pointer_wanted(
	void);
void ark_editor_pointer_update(
	struct halo_ui_pointer const *pointer,
	boolean present);

/* (terminal.c terminal_printf) a line the game's console prints - a
script's answer, an error -, for the editor's own console panel; the colour
may be NULL (the console's grey). TRUE when the editor took it: the game
then does not draw the line over the view itself */
union real_argb_color;
boolean ark_editor_console_output(
	char const *text,
	union real_argb_color const *color);

#endif
