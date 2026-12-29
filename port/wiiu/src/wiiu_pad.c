/*
WIIU_PAD.C

The Wii U's controllers as the Xbox's gamepads (wiiu_port.h's
wiiu_pad_state, which platform/wiiu_input.c hands the game as XInput's):
the GamePad (VPAD) in the first port, then the Wii Remotes' channels (KPAD)
with a Pro Controller or a Classic Controller, in the ports after it, as
they connect.

The face buttons go by their labels, not their places: the Wii U's A is
the Xbox's A, B is B, X is X and Y is Y. So A accepts and B backs out in
the menus, as the Wii U's own menus do and as the menus' prompts say, and
the Xbox's jump on A is the Wii U's A (the right button) too. That is what
SDL2's Wii U port does by default (SDL_gamecontrollerdb.h's Wii U GamePad
and Pro Controller rows: a:b0 is VPAD_BUTTON_A, with
SDL_GAMECONTROLLER_USE_BUTTON_LABELS, SDL2's default), and Butter and
Jelly, on that SDL, accepts with SDL_CONTROLLER_BUTTON_A and backs out
with B. The profile's button layouts (Settings: the game's own
button_preset) move the game's actions between the buttons as on the
Xbox. ZL and ZR are the triggers, L and R the white and black buttons (L
white, R black, the Xbox's left and right of the face buttons), + Start,
- Back, the sticks' clicks the thumb buttons. The triggers and the face
buttons are digital on these controllers: fully pressed or not.
*/

#include <stdio.h>
#include <string.h>

#include <coreinit/time.h>
#include <padscore/kpad.h>
#include <padscore/wpad.h>
#include <vpad/input.h>

#include "wiiu_port.h"

/* XINPUT_GAMEPAD's digital bits and analog indices (port/include/xdk) */
#define DPAD_UP 0x0001
#define DPAD_DOWN 0x0002
#define DPAD_LEFT 0x0004
#define DPAD_RIGHT 0x0008
#define START 0x0010
#define BACK 0x0020
#define LEFT_THUMB 0x0040
#define RIGHT_THUMB 0x0080
enum { ANALOG_A, ANALOG_B, ANALOG_X, ANALOG_Y, ANALOG_BLACK, ANALOG_WHITE, ANALOG_LEFT_TRIGGER, ANALOG_RIGHT_TRIGGER };

/* the buttons of each kind of controller, in the order: up, down, left,
right, +, -, left stick, right stick, then A, B, X, Y (by their labels, as
the Wii U's own menus use them: A accepts, B backs out), black (R), white
(L), left trigger (ZL), right (ZR) */
struct layout
{
	unsigned int dpad[4], start, back, thumbs[2];
	unsigned int analog[8];
};

static const struct layout gamepad_layout =
{
	{ VPAD_BUTTON_UP, VPAD_BUTTON_DOWN, VPAD_BUTTON_LEFT, VPAD_BUTTON_RIGHT },
	VPAD_BUTTON_PLUS, VPAD_BUTTON_MINUS, { VPAD_BUTTON_STICK_L, VPAD_BUTTON_STICK_R },
	{ VPAD_BUTTON_A, VPAD_BUTTON_B, VPAD_BUTTON_X, VPAD_BUTTON_Y, VPAD_BUTTON_R, VPAD_BUTTON_L,
	  VPAD_BUTTON_ZL, VPAD_BUTTON_ZR },
};

static const struct layout pro_layout =
{
	{ WPAD_PRO_BUTTON_UP, WPAD_PRO_BUTTON_DOWN, WPAD_PRO_BUTTON_LEFT, WPAD_PRO_BUTTON_RIGHT },
	WPAD_PRO_BUTTON_PLUS, WPAD_PRO_BUTTON_MINUS, { WPAD_PRO_BUTTON_STICK_L, WPAD_PRO_BUTTON_STICK_R },
	{ WPAD_PRO_BUTTON_A, WPAD_PRO_BUTTON_B, WPAD_PRO_BUTTON_X, WPAD_PRO_BUTTON_Y, WPAD_PRO_TRIGGER_R,
	  WPAD_PRO_TRIGGER_L, WPAD_PRO_TRIGGER_ZL, WPAD_PRO_TRIGGER_ZR },
};

static const struct layout classic_layout =
{
	{ WPAD_CLASSIC_BUTTON_UP, WPAD_CLASSIC_BUTTON_DOWN, WPAD_CLASSIC_BUTTON_LEFT, WPAD_CLASSIC_BUTTON_RIGHT },
	WPAD_CLASSIC_BUTTON_PLUS, WPAD_CLASSIC_BUTTON_MINUS, { 0, 0 },
	{ WPAD_CLASSIC_BUTTON_A, WPAD_CLASSIC_BUTTON_B, WPAD_CLASSIC_BUTTON_X, WPAD_CLASSIC_BUTTON_Y,
	  WPAD_CLASSIC_BUTTON_R, WPAD_CLASSIC_BUTTON_L, WPAD_CLASSIC_BUTTON_ZL, WPAD_CLASSIC_BUTTON_ZR },
};

static int pads_ready;
static struct wiiu_pad_state states[WIIU_PAD_PORTS];
/* the port each of the four Wii Remote channels has, or -1 */
static int channel_ports[4] = { -1, -1, -1, -1 };

static void pads_initialize(void)
{
	if (pads_ready)
		return;
	VPADInit();
	KPADInit();
	/* the Pro Controller (the Wii U's own, URCC) */
	WPADEnableURCC(TRUE);
	pads_ready = 1;
	wiiu_log("input: the GamePad and the Wii Remote channels (Pro and Classic Controllers)");
}

static short stick(float value)
{
	if (value > 1.0f)
		value = 1.0f;
	if (value < -1.0f)
		value = -1.0f;
	return (short)(value * 32767.0f);
}

static void fill(struct wiiu_pad_state *state, const struct layout *layout, unsigned int held,
	float lx, float ly, float rx, float ry)
{
	int index;

	state->connected = 1;
	state->digital = 0;
	for (index = 0; index < 4; index++)
	{
		if (held & layout->dpad[index])
			state->digital |= (unsigned short)(DPAD_UP << index);
	}
	if (held & layout->start)
		state->digital |= START;
	if (held & layout->back)
		state->digital |= BACK;
	if (layout->thumbs[0] && (held & layout->thumbs[0]))
		state->digital |= LEFT_THUMB;
	if (layout->thumbs[1] && (held & layout->thumbs[1]))
		state->digital |= RIGHT_THUMB;
	for (index = 0; index < 8; index++)
		state->analog[index] = (held & layout->analog[index]) ? 255 : 0;
	state->thumb_lx = stick(lx);
	state->thumb_ly = stick(ly);
	state->thumb_rx = stick(rx);
	state->thumb_ry = stick(ry);
}

/* the next free port for a Wii Remote channel, or -1 */
static int free_port(void)
{
	int port, channel, taken;

	for (port = 1; port < WIIU_PAD_PORTS; port++)
	{
		taken = 0;
		for (channel = 0; channel < 4; channel++)
			taken |= channel_ports[channel] == port;
		if (!taken)
			return port;
	}
	return -1;
}

/* ---------- buttons from a file, for unattended runs in Cemu

Only when pad-test.txt is in the game's folder at the start (as gl.txt's
switches): then pad-command.txt, when it appears, is read and removed, and
its buttons pressed on the GamePad one after another (each held 150 ms,
then 150 ms up): A B X Y, U D L R (the d-pad), + and -, T and G (the
triggers); small letters push a stick for a step (w a s d the left one,
i j k l the right, . for nothing), and a command that starts with 2 goes
to a scripted second controller. A test machine
drives the game with it while its desktop is in use. Never on a console's
card (docs/hardware-test.md). */

#define TEST_FOLDER "fs:/vol/external01/wiiu/apps/halo/"
#define TEST_STEP_MS 300
#define TEST_CHECK_MS 500

static int test_input = 0;
static OSTime test_checked, test_step_time;
static char test_buttons[256];
static int test_count, test_index;
/* (a command that starts with 2 presses its buttons on a scripted second
controller, port 2, which stays connected from then on: split screen in
unattended runs) */
static int test_port, test_second;

static unsigned int test_button(char letter)
{
	switch (letter)
	{
	case 'A': return VPAD_BUTTON_A;
	case 'B': return VPAD_BUTTON_B;
	case 'X': return VPAD_BUTTON_X;
	case 'Y': return VPAD_BUTTON_Y;
	case 'U': return VPAD_BUTTON_UP;
	case 'D': return VPAD_BUTTON_DOWN;
	case 'L': return VPAD_BUTTON_LEFT;
	case 'R': return VPAD_BUTTON_RIGHT;
	case '+': return VPAD_BUTTON_PLUS;
	case '-': return VPAD_BUTTON_MINUS;
	case 'T': return VPAD_BUTTON_ZR;
	case 'G': return VPAD_BUTTON_ZL;
	default: return 0;
	}
}

/* (small letters push a stick for the step, with no button: w a s d the
left one, i j k l the right; . is a step with nothing held) */
static int test_stick(char letter, float *sticks)
{
	sticks[0] = sticks[1] = sticks[2] = sticks[3] = 0.0f;
	switch (letter)
	{
	case 'w': sticks[1] = 1.0f; return 1;
	case 's': sticks[1] = -1.0f; return 1;
	case 'a': sticks[0] = -1.0f; return 1;
	case 'd': sticks[0] = 1.0f; return 1;
	case 'i': sticks[3] = 1.0f; return 1;
	case 'k': sticks[3] = -1.0f; return 1;
	case 'j': sticks[2] = -1.0f; return 1;
	case 'l': sticks[2] = 1.0f; return 1;
	case '.': return 1;
	default: return 0;
	}
}

static float test_sticks[4];

/* the buttons the file holds down now (0 when the file switch is off) */
static unsigned int test_hold(void)
{
	OSTime now = OSGetSystemTime();

	if (!test_input)
	{
		FILE *file = fopen(TEST_FOLDER "pad-test.txt", "rb");

		test_input = file ? 1 : -1;
		if (file)
		{
			fclose(file);
			wiiu_log("input: pad-test.txt: GamePad buttons from pad-command.txt as well (unattended runs in Cemu)");
		}
	}
	if (test_input < 0)
		return 0;
	if (test_index >= test_count && OSTicksToMilliseconds(now - test_checked) >= TEST_CHECK_MS)
	{
		FILE *file = fopen(TEST_FOLDER "pad-command.txt", "rb");

		test_checked = now;
		if (file)
		{
			char text[256];
			size_t size = fread(text, 1, sizeof(text) - 1, file), index;

			fclose(file);
			remove(TEST_FOLDER "pad-command.txt");
			test_count = 0;
			test_port = size && text[0] == '2';
			if (test_port && !test_second)
			{
				test_second = 1;
				wiiu_log("input: pad-command.txt: a scripted second controller on port 2");
			}
			for (index = 0; index < size; index++)
			{
				float ignored[4];

				if (test_button(text[index]) || test_stick(text[index], ignored))
					test_buttons[test_count++] = text[index];
			}
			test_buttons[test_count] = 0;
			test_index = 0;
			test_step_time = now;
			wiiu_log("input: pad-command.txt: %s", test_count ? test_buttons : "(no buttons)");
		}
	}
	test_sticks[0] = test_sticks[1] = test_sticks[2] = test_sticks[3] = 0.0f;
	if (test_index >= test_count)
		return 0;
	if (OSTicksToMilliseconds(now - test_step_time) >= TEST_STEP_MS)
	{
		test_index++;
		test_step_time = now;
		if (test_index >= test_count)
			return 0;
	}
	/* (a stick is held for the whole step, so a run of the same letter is
	one long push) */
	if (test_stick(test_buttons[test_index], test_sticks))
		return 0;
	return OSTicksToMilliseconds(now - test_step_time) < TEST_STEP_MS / 2 ? test_button(test_buttons[test_index]) : 0;
}

static uint8_t channel_extensions[4] = { 0xff, 0xff, 0xff, 0xff };

/* the game's (players.c): 0 before its players are made */
short players_port_local_player_count(void);

/* (once a frame) what each input channel reports and how many local
players the game has, a line each time any of it changes: the GamePad
(VPAD 0) and the four Wii Remote channels (KPAD), with the extension each
reads as */
static void pads_log_channels(VPADReadError gamepad_error, const KPADError errors[4], const uint8_t extensions[4])
{
	static char last[160];
	char line[160];
	int channel, used;

	used = snprintf(line, sizeof(line), "VPAD 0 %s;", gamepad_error == VPAD_READ_SUCCESS ||
		gamepad_error == VPAD_READ_NO_SAMPLES ? "connected" : gamepad_error == VPAD_READ_INVALID_CONTROLLER ?
		"none" : "error");
	for (channel = 0; channel < 4 && used < (int)sizeof(line); channel++)
		used += snprintf(line + used, sizeof(line) - used, " KPAD %d %s ext %u (port %d);", channel,
			errors[channel] == KPAD_ERROR_INVALID_CONTROLLER ? "none" : errors[channel] == KPAD_ERROR_OK ? "ok" :
			"other", (unsigned int)extensions[channel], channel_ports[channel] + 1);
	if (used < (int)sizeof(line))
		snprintf(line + used, sizeof(line) - used, " local players %d", (int)players_port_local_player_count());
	if (strcmp(line, last))
	{
		strcpy(last, line);
		wiiu_log("input: %s", line);
	}
}

void wiiu_pad_update(void)
{
	KPADError kpad_errors[4] = { 0 };
	uint8_t kpad_extensions[4] = { 0 };
	VPADStatus gamepad;
	VPADReadError gamepad_error = VPAD_READ_SUCCESS;
	unsigned int extra, extra_second;
	int channel;

	pads_initialize();
	extra = test_hold();
	extra_second = test_port ? extra : 0;
	if (test_port)
		extra = 0;
	memset(&gamepad, 0, sizeof(gamepad));
	if (VPADRead(VPAD_CHAN_0, &gamepad, 1, &gamepad_error) > 0 && gamepad_error == VPAD_READ_SUCCESS)
	{
		fill(&states[0], &gamepad_layout, gamepad.hold | extra,
			gamepad.leftStick.x + (test_port ? 0.0f : test_sticks[0]),
			gamepad.leftStick.y + (test_port ? 0.0f : test_sticks[1]),
			gamepad.rightStick.x + (test_port ? 0.0f : test_sticks[2]),
			gamepad.rightStick.y + (test_port ? 0.0f : test_sticks[3]));
	}
	else if (test_input > 0)
	{
		/* (Cemu with no GamePad: the file's buttons alone) */
		fill(&states[0], &gamepad_layout, extra, test_port ? 0.0f : test_sticks[0], test_port ? 0.0f : test_sticks[1],
			test_port ? 0.0f : test_sticks[2], test_port ? 0.0f : test_sticks[3]);
	}
	else if (gamepad_error != VPAD_READ_NO_SAMPLES)
	{
		/* (no samples: the last state stands) */
		states[0].connected = gamepad_error != VPAD_READ_INVALID_CONTROLLER;
	}
	for (channel = 0; channel < 4; channel++)
	{
		KPADStatus status;
		KPADError error = KPAD_ERROR_OK;
		int port = channel_ports[channel];
		int count;

		memset(&status, 0, sizeof(status));
		count = KPADReadEx((KPADChan)channel, &status, 1, &error);
		/* (the last extension seen stands while no new samples come) */
		kpad_errors[channel] = error == KPAD_ERROR_NO_SAMPLES ? KPAD_ERROR_OK : error;
		if (count > 0)
			channel_extensions[channel] = status.extensionType;
		else if (error == KPAD_ERROR_INVALID_CONTROLLER)
			channel_extensions[channel] = 0xff;
		kpad_extensions[channel] = channel_extensions[channel];
		if (error == KPAD_ERROR_INVALID_CONTROLLER)
		{
			if (port >= 0)
			{
				wiiu_log("input: Wii Remote channel %d left port %d", channel + 1, port + 1);
				memset(&states[port], 0, sizeof(states[port]));
				channel_ports[channel] = -1;
			}
			continue;
		}
		if (count <= 0)
			continue;
		if (status.extensionType != WPAD_EXT_PRO_CONTROLLER && status.extensionType != WPAD_EXT_CLASSIC &&
			status.extensionType != WPAD_EXT_MPLUS_CLASSIC)
		{
			continue;
		}
		if (port < 0)
		{
			port = free_port();
			if (port < 0)
				continue;
			channel_ports[channel] = port;
			wiiu_log("input: a %s on Wii Remote channel %d is port %d",
				status.extensionType == WPAD_EXT_PRO_CONTROLLER ? "Pro Controller" : "Classic Controller", channel + 1,
				port + 1);
		}
		if (status.extensionType == WPAD_EXT_PRO_CONTROLLER)
		{
			fill(&states[port], &pro_layout, status.pro.hold, status.pro.leftStick.x, status.pro.leftStick.y,
				status.pro.rightStick.x, status.pro.rightStick.y);
		}
		else
		{
			fill(&states[port], &classic_layout, status.classic.hold, status.classic.leftStick.x,
				status.classic.leftStick.y, status.classic.rightStick.x, status.classic.rightStick.y);
		}
	}
	if (test_second)
	{
		for (channel = 0; channel < 4; channel++)
		{
			if (channel_ports[channel] == 1)
				break;
		}
		if (channel == 4)
			fill(&states[1], &gamepad_layout, extra_second, test_port ? test_sticks[0] : 0.0f,
				test_port ? test_sticks[1] : 0.0f, test_port ? test_sticks[2] : 0.0f, test_port ? test_sticks[3] : 0.0f);
	}
	pads_log_channels(gamepad_error, kpad_errors, kpad_extensions);
}

int wiiu_pad_read(int port, struct wiiu_pad_state *state)
{
	if (port < 0 || port >= WIIU_PAD_PORTS)
		return 0;
	*state = states[port];
	return state->connected;
}

/* (the GamePad's motor alone: a pattern of on and off, here a steady one
while the game asks for any rumble) */
void wiiu_pad_rumble(int port, int on)
{
	static uint8_t pattern[15] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
		0xff };
	static int rumbling;

	if (port != 0 || on == rumbling)
		return;
	rumbling = on;
	if (on)
		VPADControlMotor(VPAD_CHAN_0, pattern, 120);
	else
		VPADStopMotor(VPAD_CHAN_0);
}
