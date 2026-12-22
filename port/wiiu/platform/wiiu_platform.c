/*
WIIU_PLATFORM.C

The Wii U's side of sdl_platform.h, in place of sdl_platform.c: the screen,
the system's events (ProcUI: the HOME button menu, leaving the game) and
what a desktop's window has that a console does not (a mouse, a keyboard, a
clipboard, links to open).

The screen is the TV's, 1280x720, drawn by the game's renderer through the
port's OpenGL on GX2 (port/wiiu/src/wiiu_gl.c and wiiu_video.c).
*/

#include "platform.h"
#include "sdl_platform.h"
#include "port_config.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wiiu_port.h"

#ifndef HALO_VERSION
#define HALO_VERSION "dev"
#endif

/* ---------- the platform layer's start */

BOOL platform_sdl_initialize(void)
{
	/* (the signed legacy table's cache, and the network rules told of it,
	as sdl_platform.c's platform_sdl_initialize starts it: once) */
	wiiu_https_table_start();
	return TRUE;
}

/* a path as the player finds it: wut mounts the SD card at
fs:/vol/external01, which the missing maps screen shows as sd:/
(the game's source/interface/missing_maps_screen.c) */
void console_path_shown(const char *path, char *shown, unsigned long size)
{
	static const char card[] = "fs:/vol/external01";
	size_t length = sizeof(card) - 1;

	if (!size)
		return;
	if (!strncmp(path, card, length) && (path[length] == '/' || !path[length]))
		snprintf(shown, size, "sd:/%s", path[length] ? path + length + 1 : "");
	else
		snprintf(shown, size, "%s", path);
}

/* (no disc image to offer: the player's maps are on the SD card) */
BOOL platform_offer_game_data(char *destination, unsigned long size)
{
	(void)destination;
	(void)size;
	return FALSE;
}

int halo_interpolation_enabled(void)
{
	static int enabled;
	static unsigned long read_at = (unsigned long)-1;

	if (read_at != config_changes())
	{
		read_at = config_changes();
		enabled = config_boolean("display.interpolation");
	}
	return enabled;
}

/* ---------- the screen */

BOOL platform_screen_mode(long *width, long *height)
{
	*width = WIIU_SCREEN_WIDTH;
	*height = WIIU_SCREEN_HEIGHT;
	return TRUE;
}

/* (Video Setup's lists: the TV's one mode) */
int platform_display_resolutions(long *widths, long *heights, int maximum)
{
	if (maximum < 1)
		return 0;
	widths[0] = WIIU_SCREEN_WIDTH;
	heights[0] = WIIU_SCREEN_HEIGHT;
	return 1;
}

int platform_window_sizes(long *widths, long *heights, int maximum)
{
	(void)widths;
	(void)heights;
	(void)maximum;
	return 0;
}

/* gl_functions.c's */
int gl_functions_load(void);

/* the screen: GX2 (wiiu_video.c), under the desktop renderer's OpenGL
(wiiu_gl.c), as the Xbox 360's xbox360_platform.c starts its own */
BOOL platform_video_initialize(unsigned long width, unsigned long height)
{
	static BOOL ready;

	if (ready)
		return TRUE;
	if (!wiiu_video_initialize())
		return FALSE;
	if (!gl_functions_load())
	{
		platform_log("video: an OpenGL entry point is missing");
		return FALSE;
	}
	platform_log("video: the game's %lux%lu screen, drawn through OpenGL on GX2", width, height);
	ready = TRUE;
	return TRUE;
}

void platform_display_apply(void)
{
}

void platform_video_drawable_size(int *width, int *height)
{
	*width = WIIU_SCREEN_WIDTH;
	*height = WIIU_SCREEN_HEIGHT;
}

void platform_video_window_size(int *width, int *height)
{
	*width = WIIU_SCREEN_WIDTH;
	*height = WIIU_SCREEN_HEIGHT;
}

void platform_video_swap(void)
{
	static unsigned long read_at = (unsigned long)-1;

	/* (console.frame_overlap, read again when the settings change) */
	if (read_at != config_changes())
	{
		read_at = config_changes();
		wiiu_video_set_overlap(config_boolean("console.frame_overlap"));
	}
	wiiu_video_swap();
}

void platform_mouse_capture(BOOL capture)
{
	(void)capture;
}

/* ---------- no keyboard, mouse or clipboard */

BOOL platform_next_keystroke(struct platform_keystroke *keystroke)
{
	(void)keystroke;
	return FALSE;
}

int platform_clipboard_get(char *text, int size)
{
	if (size > 0)
		text[0] = 0;
	return 0;
}

void platform_clipboard_set(const char *text)
{
	(void)text;
}

int platform_take_clipboard_invite(char *text, int size)
{
	if (size > 0)
		text[0] = 0;
	return 0;
}

/* (the game's error dialog: interface/ui_widget.c) */
void display_error_text_deferred(const wchar_t *text, short local_player_index);
void display_error_text_when_main_menu_loaded(const wchar_t *text);
unsigned char main_menu_is_active(void);

/* the dialog's room for the port's text, in its own font: about this many
letters a line, and this many lines above its footer */
enum
{
	MESSAGE_LINE_LETTERS = 26,
	MESSAGE_LINES = 5
};

/* the lines a paragraph takes in the dialog, broken at its spaces */
static int message_paragraph_lines(const char *text, int length)
{
	int lines = 1, column = 0, index = 0;

	while (index < length)
	{
		int word = 0;

		while (index + word < length && text[index + word] != ' ')
			word++;
		if (column && column + 1 + word > MESSAGE_LINE_LETTERS)
		{
			lines++;
			column = 0;
		}
		column += (column ? 1 : 0) + word;
		index += word;
		while (index < length && text[index] == ' ')
			index++;
	}
	return lines;
}

/* a message for the player (a map the game will not load, a game that could
not be joined), from the game's thread: the console has no message box, so
it is the menus' own error dialog, now at the main menu, or when the main
menu is next up. The title is the log's alone (the dialog has none). The
dialog wraps the text; a paragraph is a line break in it, and of a message
taller than the dialog the first paragraphs that fit are shown (the reason
comes first, what to do about it after), the whole of it in the log */
void platform_show_message(const char *title, const char *message)
{
	static wchar_t text[320];
	int length = 0, lines = 0;

	platform_log("%s: %s", title, message);
	while (*message)
	{
		int size = 0, index, paragraph_lines;

		while (*message == '\n' || *message == '\r')
			message++;
		while (message[size] && message[size] != '\n' && message[size] != '\r')
			size++;
		if (!size)
			break;
		paragraph_lines = message_paragraph_lines(message, size);
		if (length && lines + paragraph_lines > MESSAGE_LINES)
			break;
		if (length + 1 + size >= (int)(sizeof(text) / sizeof(text[0])))
			break;
		if (length)
			text[length++] = L'\r';
		for (index = 0; index < size; index++)
			text[length++] = (wchar_t)(unsigned char)message[index];
		lines += paragraph_lines;
		message += size;
	}
	text[length] = 0;
	if (!length)
		return;
	if (main_menu_is_active())
		display_error_text_deferred(text, -1);
	else
		display_error_text_when_main_menu_loaded(text);
}

void platform_open_url(const char *url)
{
	platform_log("a link to open (no browser here): %s", url);
}

void platform_request_quit(void)
{
	wiiu_proc_request_quit();
}

void platform_scoreboard_scroll(int open, long *notches, long *pages)
{
	(void)open;
	if (notches)
		*notches = 0;
	if (pages)
		*pages = 0;
}

void platform_menus_set_active(BOOL active)
{
	(void)active;
}

void platform_binding_capture_begin(void)
{
}

int platform_binding_capture_poll(int *input)
{
	(void)input;
	return 3;
}

void platform_ui_pointer_set_active(BOOL active)
{
	(void)active;
}

BOOL platform_ui_pointer_read(struct platform_ui_pointer *pointer)
{
	memset(pointer, 0, sizeof(*pointer));
	return FALSE;
}

void platform_test_pointer_event(float x, float y, int button, int wheel)
{
	(void)x;
	(void)y;
	(void)button;
	(void)wheel;
}

void platform_input_read(struct platform_input_state *state, BOOL consume_motion)
{
	(void)consume_motion;
	memset(state, 0, sizeof(*state));
	state->focused = TRUE;
}

/* ---------- events */

/* every frame (wiiu_input.c's XInputGetState): the system's messages; the
game ends here when the system asks it to (the HOME button menu's Close) */
void platform_pump_events(void)
{
	if (!wiiu_proc_update())
	{
		platform_log("the system asked the game to end");
		wiiu_log_flush();
		exit(EXIT_SUCCESS);
	}
	/* (GX2's screens, cleared while the game draws nothing: wiiu_video.c) */
	wiiu_video_idle();
}

/* ---------- the version (updater.c's: a console is updated with its files) */

void updater_start(void)
{
}

const char *updater_version(void)
{
	return HALO_VERSION;
}
