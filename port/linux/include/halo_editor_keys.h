/*
HALO_EDITOR_KEYS.H

The keyboard and mouse buttons Ark Editor reads (port/linux/src/xinput_sdl.c
halo_linux_editor_keys; the editor: the private tools repository's editor
module, over port/linux/game/ark_editor_hook.h): held at the last poll, a
bit each, apart from the controller's layout and Forge's own keys. None on
the Vita or Android (0).
*/

#ifndef HALO_EDITOR_KEYS_H
#define HALO_EDITOR_KEYS_H

enum
{
	HALO_EDITOR_KEY_W = 0,
	HALO_EDITOR_KEY_A,
	HALO_EDITOR_KEY_S,
	HALO_EDITOR_KEY_D,
	HALO_EDITOR_KEY_Q,
	HALO_EDITOR_KEY_E,
	HALO_EDITOR_KEY_SPACE,
	HALO_EDITOR_KEY_C,
	HALO_EDITOR_KEY_SHIFT,
	HALO_EDITOR_KEY_CTRL,
	HALO_EDITOR_KEY_ALT,
	HALO_EDITOR_KEY_DELETE,
	HALO_EDITOR_KEY_R,
	HALO_EDITOR_KEY_G,
	HALO_EDITOR_KEY_T,
	HALO_EDITOR_KEY_F1,
	HALO_EDITOR_KEY_F2,
	HALO_EDITOR_KEY_F5,
	HALO_EDITOR_KEY_ESCAPE,
	HALO_EDITOR_KEY_RETURN,
	HALO_EDITOR_KEY_TAB,
	HALO_EDITOR_KEY_Z,
	HALO_EDITOR_KEY_Y,
	HALO_EDITOR_KEY_HOME,
	HALO_EDITOR_KEY_PAGE_UP,
	HALO_EDITOR_KEY_PAGE_DOWN,
	HALO_EDITOR_KEY_LEFT,
	HALO_EDITOR_KEY_RIGHT,
	HALO_EDITOR_KEY_UP,
	HALO_EDITOR_KEY_DOWN,
	HALO_EDITOR_KEY_LBRACKET,
	HALO_EDITOR_KEY_RBRACKET,
	HALO_EDITOR_KEY_F,
	HALO_EDITOR_KEY_H,
	HALO_EDITOR_KEY_P,
	HALO_EDITOR_KEY_L,
	HALO_EDITOR_KEY_X,
	HALO_EDITOR_KEY_V,
	/* the mouse's right and middle buttons held */
	HALO_EDITOR_MOUSE_RIGHT,
	HALO_EDITOR_MOUSE_MIDDLE,
	/* the digits 1 to 9: bit HALO_EDITOR_KEY_1 + digit - 1 */
	HALO_EDITOR_KEY_1,
	HALO_EDITOR_KEY_9 = HALO_EDITOR_KEY_1 + 8,
	/* (step 3: typed numbers) 0, minus, period, backspace */
	HALO_EDITOR_KEY_0,
	HALO_EDITOR_KEY_MINUS,
	HALO_EDITOR_KEY_PERIOD,
	HALO_EDITOR_KEY_BACKSPACE,
	NUMBER_OF_HALO_EDITOR_KEYS
};

#define HALO_EDITOR_KEY_BIT(key) (1ULL << (key))

/* the keys held at the last poll (none while the console has the keyboard) */
unsigned long long halo_linux_editor_keys(void);

/* (step 4: the menus' shortcuts and typed names) a second set: the letters
a to z (bit 0: a), then these */
enum
{
	HALO_EDITOR_KEY2_A = 0,
	HALO_EDITOR_KEY2_Z = 25,
	HALO_EDITOR_KEY2_F3,
	HALO_EDITOR_KEY2_F4,
	HALO_EDITOR_KEY2_F6,
	HALO_EDITOR_KEY2_F7,
	HALO_EDITOR_KEY2_F8,
	HALO_EDITOR_KEY2_F9,
	HALO_EDITOR_KEY2_F10,
	HALO_EDITOR_KEY2_F11,
	HALO_EDITOR_KEY2_F12,
	HALO_EDITOR_KEY2_INSERT,
	HALO_EDITOR_KEY2_END,
	HALO_EDITOR_KEY2_EQUALS,
	HALO_EDITOR_KEY2_COMMA,
	HALO_EDITOR_KEY2_SLASH,
	HALO_EDITOR_KEY2_GRAVE,
	HALO_EDITOR_KEY2_SPACE,
	NUMBER_OF_HALO_EDITOR_KEYS2
};
unsigned long long halo_linux_editor_keys2(void);

/* (step 5) the mouse's right and middle buttons above are the buttons as
they are, whether the editor's free pointer or the game's aim has the mouse.
The wheel's notches since the last call (away from the user positive), and
whether the pointer comes back where it left when a look ends */
float halo_linux_editor_wheel(void);
void halo_linux_editor_pointer_keep(int keep);

/* the editor's look sensitivity (1 = the game's default turn per pixel of
the mouse, raw motion, no acceleration), 0 to give the mouse back to the
game's own setting (the editor off) */
void halo_linux_editor_look_sensitivity(float sensitivity);

/* (step 5: the editor's console, its command line) the keys as TYPED since
the last call, oldest first, a byte each: a character (32 to 126, with Shift
and Caps Lock as the keyboard gives them, the key's repeats too), '\r'
Return, '\b' Backspace, '\t' Tab, 27 Escape, or one of the codes below;
Ctrl with a letter is HALO_EDITOR_TEXT_CTRL + the letter's place (0: a).
How many were written (the buffer is not ended with a zero). Whoever reads
must read every frame: the queue keeps the last 64. */
enum
{
	HALO_EDITOR_TEXT_LEFT = 0x80,
	HALO_EDITOR_TEXT_RIGHT,
	HALO_EDITOR_TEXT_UP,
	HALO_EDITOR_TEXT_DOWN,
	HALO_EDITOR_TEXT_HOME,
	HALO_EDITOR_TEXT_END,
	HALO_EDITOR_TEXT_PAGE_UP,
	HALO_EDITOR_TEXT_PAGE_DOWN,
	HALO_EDITOR_TEXT_DELETE,
	HALO_EDITOR_TEXT_CTRL = 0xA0
};
long halo_linux_editor_text_take(char *buffer, long size);
/* the system's clipboard: set, and read (the bytes written, ended with a zero) */
void halo_linux_editor_clipboard_set(char const *text);
long halo_linux_editor_clipboard_get(char *buffer, long size);

/* (step 5) the window's close button: a function asked first, on the event
loop's thread (it should only note the request) - nonzero keeps the window
open (the editor then asks about its unsaved edits), zero or no function
closes it as before */
void halo_linux_editor_close_handler(int (*handler)(void));

/* (step 5: the start window's map pictures; d3d8_gl.c, desktop) the next
frame the game presents handed to a function, once, on the render thread:
its pixels as BGRA, rows from the top, the back buffer's size */
void d3d8_gl_frame_capture(void (*taker)(const unsigned char *bgra, unsigned long width, unsigned long height));

#endif
