// Input front end: events of the devices become triggers, and triggers run bindings and drive impulses. Addresses 0x6ac0-0x8454.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <windows.h>
#undef RGB
#include "prism3d/cmd.h"
#include "prism3d/hw.h"
#include "prism3d/inp.h"
#include "prism3d/inp_proc.h"
#include "prism3d/process.h"
#include "prism3d/rend.h"
#include "prism3d/sys.h"
#include "prism3d/spawn.h"  // not needed here; inp_open depends on the number of declarations in front of it, the original header is not known
#include "prism3d/vfs.h"
#include "prism3d/window.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>

void process_events(inp_event_t *events, int count, inp_event_t *later, int *num_later);  // 0x7290

enum { MAX_EVENTS = 256, MAX_DELAYED = 16 };

static bool set_filter(cvar_t *v, const char *s);
static bool set_sensitivity(cvar_t *v, const char *s);
static bool set_invert(cvar_t *v, const char *s);

bool inp_game_keys = true;
bool inp_active = true;
bool inp_translate = true;

static float sensitivity = 1.0f;

static cvar_t m_filter = { "m_filter", "0", 0, set_filter, true };
static cvar_t m_sensitivity = { "m_sensitivity", "1.0", 1, set_sensitivity, true };
static cvar_t m_invert = { "m_invert", "0", 0, set_invert, true };
static cvar_t i_grabpointer = { "i_grabpointer", "1", 0, 0, true };
static cvar_t i_joystick1 = { "i_joystick1", "1", 0, 0, true };
static cvar_t i_joystick2 = { "i_joystick2", "0", 0, 0, true };
static cvar_t i_feedback = { "i_feedback", "1", 0, 0, true };

#define NONE { "" }

trigger_t triggers[TRIGGERS] = {
	// keys
	NONE, { "esc", "Escape", 1 }, { "1", "1", 1 }, { "2", "2", 1 }, { "3", "3", 1 }, { "4", "4", 1 }, { "5", "5", 1 },
	{ "6", "6", 1 }, { "7", "7", 1 }, { "8", "8", 1 }, { "9", "9", 1 }, { "0", "0", 1 }, { "-", "-", 1 }, { "=", "=", 1 },
	{ "bkspc", "Backspace", 1 }, { "tab", "Tab", 1 }, { "q", "Q", 1 }, { "w", "W", 1 }, { "e", "E", 1 }, { "r", "R", 1 },
	{ "t", "T", 1 }, { "y", "Y", 1 }, { "u", "U", 1 }, { "i", "I", 1 }, { "o", "O", 1 }, { "p", "P", 1 }, { "[", "[", 1 },
	{ "]", "]", 1 }, { "enter", "Enter", 1 }, { "lctrl", "Left Ctrl", 1 }, { "a", "A", 1 }, { "s", "S", 1 }, { "d", "D", 1 },
	{ "f", "F", 1 }, { "g", "G", 1 }, { "h", "H", 1 }, { "j", "J", 1 }, { "k", "K", 1 }, { "l", "L", 1 }, { ";", ";", 1 },
	{ "'", "'", 1 }, { "`", "`", 1 }, { "lshift", "Left Shift", 1 }, { "bslash", "Backslash", 1 }, { "z", "Z", 1 },
	{ "x", "X", 1 }, { "c", "C", 1 }, { "v", "V", 1 }, { "b", "B", 1 }, { "n", "N", 1 }, { "m", "M", 1 }, { ",", ",", 1 },
	{ ".", ".", 1 }, { "slash", "Slash", 1 }, { "rshift", "Right Shift", 1 }, { "num*", "Numpad *", 1 },
	{ "lalt", "Left Alt", 1 }, { "space", "Space", 1 }, { "caps", "Caps Lock", 1 }, { "f1", "F1", 1 }, { "f2", "F2", 1 },
	{ "f3", "F3", 1 }, { "f4", "F4", 1 }, { "f5", "F5", 1 }, { "f6", "F6", 1 }, { "f7", "F7", 1 }, { "f8", "F8", 1 },
	{ "f9", "F9", 1 }, { "f10", "F10", 1 }, { "pause", "Pause", 1 }, { "scrollock", "Scroll Lock", 0 },
	{ "num7", "Numpad 7", 1 }, { "num8", "Numpad 8", 1 }, { "num9", "Numpad 9", 1 }, { "num-", "Numpad -", 1 },
	{ "num4", "Numpad 4", 1 }, { "num5", "Numpad 5", 1 }, { "num6", "Numpad 6", 1 }, { "num+", "Numpad +", 1 },
	{ "num1", "Numpad 1", 1 }, { "num2", "Numpad 2", 1 }, { "num3", "Numpad 3", 1 }, { "num0", "Numpad 0", 1 },
	{ "num.", "Numpad .", 1 }, { "prtscr", "Print Screen", 0 }, NONE, NONE, { "f11", "F11", 1 }, { "f12", "F12", 1 }, NONE,
	NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	NONE, NONE, NONE, NONE, NONE, NONE, { "numenter", "Numpad Enter", 1 }, { "rctrl", "Right Ctrl", 1 }, NONE, NONE, NONE, NONE,
	NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	{ "num/", "Numpad /", 1 }, NONE, NONE, { "ralt", "Right Alt", 1 }, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	NONE, NONE, NONE, { "numlock", "NumLock", 0 }, NONE, { "home", "Home", 1 }, { "uarrow", "Up Arrow", 1 },
	{ "pgup", "Page Up", 1 }, { "", "", 1 }, { "larrow", "Left Arrow", 1 }, { "", "", 1 }, { "rarrow", "Right Arrow", 1 },
	{ "", "", 1 }, { "end", "End", 1 }, { "darrow", "Down Arrow", 1 }, { "pgdn", "Page Down", 1 }, { "ins", "Insert", 1 },
	{ "del", "Delete", 1 }, NONE, NONE, NONE, NONE, NONE, NONE, { "win1", "Windows 1", 1 }, { "win2", "Windows 2", 1 },
	{ "win3", "Windows 3", 1 }, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE,
	// mouse
	{ "mousex", "Mouse X", 1 }, { "mousey", "Mouse Y", 1 }, { "mouseleft", "Mouse Left", 0.3f },
	{ "mouseright", "Mouse Right", 0.3f }, { "mouseup", "Mouse Up", 0.3f }, { "mousedown", "Mouse Down", 0.3f },
	{ "mouse1", "Mouse 1", 1 }, { "mouse2", "Mouse 2", 1 }, { "mouse3", "Mouse 3", 1 }, { "mouse4", "Mouse 4", 1 },
	{ "mouse5", "Mouse 5", 1 }, { "mouse6", "Mouse 6", 1 }, { "mouse7", "Mouse 7", 1 }, { "mouse8", "Mouse 8", 1 },
	{ "mousewheelup", "Mouse Wheel Up", 1 }, { "mousewheeldown", "Mouse Wheel Down", 1 }, NONE, NONE, NONE, NONE, NONE, NONE,
	NONE, NONE,
	// first joystick
	{ "js_b1", "Joy 1", 1 }, { "js_b2", "Joy 2", 1 }, { "js_b3", "Joy 3", 1 }, { "js_b4", "Joy 4", 1 }, { "js_b5", "Joy 5", 1 },
	{ "js_b6", "Joy 6", 1 }, { "js_b7", "Joy 7", 1 }, { "js_b8", "Joy 8", 1 }, { "js_b9", "Joy 9", 1 },
	{ "js_b10", "Joy 10", 1 }, { "", "", 1 }, { "", "", 1 }, { "", "", 1 }, { "js_left", "Joy Left", 0.3f },
	{ "js_right", "Joy Right", 0.3f }, { "js_up", "Joy Up", 0.3f }, { "js_down", "Joy Down", 0.3f }, { "", "", 1 },
	{ "", "", 1 }, { "", "", 1 },
	// second joystick
	{ "js2_b1", "Joy2 1", 1 }, { "js2_b2", "Joy2 2", 1 }, { "js2_b3", "Joy2 3", 1 }, { "js2_b4", "Joy2 4", 1 },
	{ "js2_b5", "Joy2 5", 1 }, { "js2_b6", "Joy2 6", 1 }, { "js2_b7", "Joy2 7", 1 }, { "js2_b8", "Joy2 8", 1 },
	{ "js2_b9", "Joy2 9", 1 }, { "js2_b10", "Joy2 10", 1 }, { "", "", 1 }, { "", "", 1 }, { "", "", 1 },
	{ "js2_left", "Joy2 Left", 0.3f }, { "js2_right", "Joy2 Right", 0.3f }, { "js2_up", "Joy2 Up", 0.3f },
	{ "js2_down", "Joy2 Down", 0.3f }, { "", "", 1 }, { "", "", 1 }, { "", "", 1 }, { "", "", 1 }, { "", "", 1 }, { "", "", 1 },
	// joysticks
	{ "js1", "Joystick1", 1 }, { "js2", "Joystick2", 1 }, { "js3", "Joystick3", 1 }, { "js4", "Joystick4", 1 },
	{ "js5", "Joystick5", 1 }, { "js6", "Joystick6", 1 }, { "js7", "Joystick7", 1 }, { "js8", "Joystick8", 1 },
	{ "js9", "Joystick9", 1 }, { "js10", "Joystick10", 1 },
};

static int force_tail[JOYSTICKS];
static float mx, my;
static float old_x, old_y;
static inp_message_t message_list[MAX_EVENTS];
static int force_head[JOYSTICKS];
static bool force_enabled[JOYSTICKS];
static int joy_cnt;
static inp_event_t delayed_events[2][MAX_DELAYED];
static inp_event_t event_list[MAX_EVENTS];
static int inp_joy2, inp_joy1;
static bool force_active[JOYSTICKS];
static unsigned int message_count = 0;
static int queue_count = 0;
static int num_delayed[2] = { 0 };
static int page = 0;
bool inp_legacy = false;
static int invert = 0;
static int filter = 0;
int inp_unk_8ac6c = 0;  // 4 bytes that nothing refers to
static int frame = 0;
static int mouse_state = 0;
static POINT saved_pos = { 0 };

static bool set_sensitivity(cvar_t *v, const char *s)
{
	sensitivity = v_atof(s);
	return true;
}

static bool set_invert(cvar_t *v, const char *s)
{
	invert = v_atoi(s);
	return true;
}

static bool set_filter(cvar_t *v, const char *s)
{
	filter = v_atoi(s);
	return true;
}

void inp_init()
{
	int i, a, b;
	trigger_t *t;

	cvar_register_variable(&m_filter, false);
	cvar_register_variable(&m_sensitivity, false);
	cvar_register_variable(&m_invert, false);
	cvar_register_variable(&i_grabpointer, false);
	cvar_register_variable(&i_joystick1, false);
	cvar_register_variable(&i_joystick2, false);
	cvar_register_variable(&i_feedback, false);
	old_y = 0;
	old_x = 0;
	for (i = 0, t = triggers; i < TRIGGERS; i++, t++) {
		t->handled = false;
		t->frame = -1;
	}
	message_count = 0;
	queue_count = 0;
	process_add(new inp_proc_t, -1, 0, 0);
	for (i = 0, t = &triggers[TR_JOYSTICK]; i < JOYSTICKS; i++, t++)
		memset(t->button, 0, sizeof(t->button));
	inp_joy1 = -1;
	inp_joy2 = -1;
	a = v_atoi(i_joystick1.value);
	b = v_atoi(i_joystick2.value);
	if (a > 0)
		a += TR_JOYSTICK - 1;
	else
		a = 0;
	if (b > 0)
		b += TR_JOYSTICK - 1;
	else
		b = 0;
	inp_joy_switch(a, b);
	memset(force_active, 0, sizeof(force_active));
	memset(force_enabled, 0, sizeof(force_enabled));
	memset(force_tail, 0, sizeof(force_tail));
	memset(force_head, 0, sizeof(force_head));
	for (unsigned int j = 0; j < JOYSTICKS; j++) {
		memset(triggers[TR_JOYSTICK + j].axis, 0, sizeof(triggers[j].axis));
		triggers[TR_JOYSTICK + j].pov = -1;
	}
}

static void grab_mouse();
static void release_mouse();

void inp_open()
{
	int system, minor, major;
	int i, count, found;
	int width, height, depth;

	sys_version(&system, &minor, &major);
	found = 0;
	if (system != 5 || major >= 5)
		if (*i_grabpointer.get_string() == '1')
			sys_library("sys/input", true);
	count = hw_device_count();
	for (i = 0; i < count; i++) {
		inp_device_t *d = (inp_device_t *)hw_device_get(i);

		if (d->type == HT_input) {
			d->state = HS_running;
			d->init();
			found++;
			joy_cnt = d->joy_get_count();
			for (int j = 0; j < joy_cnt; j++) {
				if (d->joy_force_cap(j))
					triggers[TR_JOYSTICK + j].has_force = true;
				else
					triggers[TR_JOYSTICK + j].has_force = false;
				d->joy_get_name(j, triggers[TR_JOYSTICK + j].title, sizeof(triggers[j].title));
			}
		}
	}
	if (!found) {
		message("<inp> can't init dinput, falling back to legacy support");
		inp_legacy = true;
	}
	rend_get_params(&width, &height, &depth);
	mx = (float)width * 0.5f;
	my = (float)height * 0.5f;
	if (inp_legacy) {
		grab_mouse();
		release_mouse();
	} else
		inp_cursor_set(mx, my);
}

void inp_shutdown()
{
	int count = hw_device_count();

	for (int i = 0; i < count; i++) {
		hw_device_t *d = hw_device_get(i);

		if (d->type == HT_input) {
			d->state = HS_running;
			d->shutdown();
		}
	}
}

// Windows takes the pointer over; the triggers keep its position on the screen of the game.
static void grab_mouse()
{
	POINT pos;
	float x, y;

	SetCapture(gwindow);
	GetCursorPos(&pos);
	ShowCursor(FALSE);
	old_cursor_pos = saved_pos = pos;
	inp_cursor_info(&x, &y);
	inp_cursor_reset();
	inp_cursor_put(x, y);
}

static void release_mouse()
{
	SetCursorPos(saved_pos.x, saved_pos.y);
	ReleaseCapture();
	ShowCursor(TRUE);
}

P3_EXPORT int inp_get_mouse_state()
{
	return mouse_state;
}

P3_EXPORT void inp_set_mouse_state(int state)
{
	if (mouse_state != state) {
		mouse_state = state;
		if (state == 1)
			grab_mouse();
		else
			release_mouse();
	}
}

P3_EXPORT void inp_set_mouse_sensitivity(float s, bool store)
{
	if (store) {
		char text[16];

		v_snprintf(text, sizeof(text), "%f", s);
		text[sizeof(text) - 1] = '\0';
		m_sensitivity.set(text);
	} else
		sensitivity = s;
}

P3_EXPORT float inp_get_mouse_sensitivity()
{
	return sensitivity;
}

P3_EXPORT void inp_cursor_reset()
{
	int x = ((int)win_rect.l + (int)win_rect.r) / 2;
	int y = ((int)win_rect.t + (int)win_rect.b) / 2;

	SetCursor(0);
	SetCursorPos(x, y);
	old_cursor_pos.x = x;
	old_cursor_pos.y = y;
	inp_cursor_set((float)x, (float)y);
}

// Moves the pointer back only when it has gone far.
P3_EXPORT void inp_cursor_reset_lazy()
{
	int x = ((int)win_rect.l + (int)win_rect.r) / 2;
	int y = ((int)win_rect.t + (int)win_rect.b) / 2;

	if (abs(x - old_cursor_pos.x) >= 75 || abs(y - old_cursor_pos.y) >= 50) {
		SetCursorPos(x, y);
		old_cursor_pos.x = x;
		old_cursor_pos.y = y;
	}
}

P3_EXPORT trigger_t *inp_trigger(int code)
{
	return &triggers[code];
}

P3_EXPORT trigger_t *inp_trigger_name(const char *name)
{
	for (unsigned int i = 0; i < TRIGGERS; i++) {
		trigger_t *t = &triggers[i];

		if (!_stricmp(t->name, name))
			return t;
	}
	return 0;
}

P3_EXPORT unsigned int inp_trigger_ptr2code(trigger_t *t)
{
	unsigned int code = t - triggers;

	if (code >= TRIGGERS)
		return -1;
	return code;
}

// The next trigger after `after' that drives the impulse from this slot.
P3_EXPORT trigger_t *inp_trigger_impulsealias(const char *alias, int slot, trigger_t *after)
{
	trigger_t *found = 0;
	impulse_t *imp = inp_impulse_getaliased(alias);

	unsigned int i;

	if (imp) {
		if (!after)
			i = 0;
		else
			i = after + 1 - triggers;
		for (; i < TRIGGERS; i++) {
			trigger_t *t = &triggers[i];

			if (t->impulse[slot] == imp) {
				found = t;
				break;
			}
		}
	}
	return found;
}

P3_EXPORT trigger_t *inp_trigger_command(const char *command, trigger_t *after)
{
	trigger_t *found = 0;
	unsigned int i;

	if (!after)
		i = 0;
	else
		i = after + 1 - triggers;
	for (; i < TRIGGERS; i++) {
		trigger_t *t = &triggers[i];

		if (t->bind && !_stricmp(command, t->bind->command)) {
			found = t;
			break;
		}
	}
	return found;
}

#define TRIGGER_MOVE(t, v) do { (t).down = false; (t).handled = true; (t).amount = (v); } while (0)


inline void press_trigger(trigger_t *t)
{
	t->frame = frame;
	t->down = true;
}

inline void clear_trigger(trigger_t *t)
{
	t->down = false;
	t->amount = 0;
	t->handled = false;
}

inline void delay_event(inp_event_t *later, int *num_later, const inp_event_t *e)
{
	if (*num_later < MAX_DELAYED) {
		inp_event_t *l = &later[(*num_later)++];

		*l = *e;
	}
}

// A key that was pressed and released in the same frame stays down until the next one: its release goes to `later'.
void process_events(inp_event_t *events, int count, inp_event_t *later, int *num_later)
{
	trigger_t *t;
	inp_message_t *m;
	int width, height, depth, first;

	for (int i = 0; i < count; i++, events++) {
		switch (events->type) {
		case IE_KEY_DOWN:
			if (!inp_active)
				break;
			t = &triggers[events->key.code];
			if (!t->bind || (!inp_game_keys && !t->bind->always)) {
				if (message_count < MAX_EVENTS) {
					m = &message_list[message_count++];
					m->type = IM_KEY;
					m->key.code = events->key.code;
					m->key.text = events->key.text[0];
					m->key.flags = events->key.flags;
					m->down = true;
				}
			}
			t->frame = frame;
			t->down = true;
			break;
		case IE_KEY_UP:
			t = &triggers[events->key.code];
			if (frame == t->frame) {
				delay_event(later, num_later, events);
				break;
			}
			if (!t->bind || (!inp_game_keys && !t->bind->always)) {
				if (message_count < MAX_EVENTS) {
					m = &message_list[message_count++];
					m->type = IM_KEY;
					m->key.code = events->key.code;
					m->key.text = events->key.text[0];
					m->key.flags = events->key.flags;
					m->down = false;
				}
			}
			t->down = false;
			t->handled = false;
			t->amount = 0;
			break;
		case IE_WHEEL_UP:
			if (frame == triggers[TR_WHEEL_UP].frame) {
				delay_event(later, num_later, events);
				break;
			}
			triggers[TR_WHEEL_UP].frame = frame;
			triggers[TR_WHEEL_UP].down = !triggers[TR_WHEEL_UP].down;
			break;
		case IE_WHEEL_DOWN:
			if (frame == triggers[TR_WHEEL_DOWN].frame) {
				delay_event(later, num_later, events);
				break;
			}
			triggers[TR_WHEEL_DOWN].frame = frame;
			triggers[TR_WHEEL_DOWN].down = !triggers[TR_WHEEL_DOWN].down;
			break;
		case IE_BUTTON_DOWN:
			t = &triggers[TR_MOUSE_BUTTON + events->button.button];
			t->frame = frame;
			t->down = true;
			if (message_count < MAX_EVENTS) {
				m = &message_list[message_count++];
				m->type = IM_MOUSE;
				m->buttons = 1 << events->button.button;
				m->down = true;
			}
			break;
		case IE_BUTTON_UP:
			t = &triggers[TR_MOUSE_BUTTON + events->button.button];
			if (frame == t->frame) {
				delay_event(later, num_later, events);
				break;
			}
			t->down = false;
			t->amount = 0;
			t->handled = false;
			if (message_count < MAX_EVENTS) {
				m = &message_list[message_count++];
				m->type = IM_MOUSE;
				m->buttons = 1 << events->button.button;
				m->down = false;
			}
			break;
		case IE_MOUSE_POS:
			inp_cursor_set(events->mouse.x, events->mouse.y);
			mx = events->mouse.x;
			my = events->mouse.y;
			break;
		case IE_MOUSE_MOVE:
			mx += events->mouse.x;
			my += events->mouse.y;
			rend_get_params(&width, &height, &depth);
			if (mx > (float)width)
				mx = (float)width;
			if (my > (float)height)
				my = (float)height;
			if (mx < 0)
				mx = 0;
			if (my < 0)
				my = 0;
			inp_cursor_set(mx, my);
			if (filter) {
				float dx = events->mouse.x;
				float dy = events->mouse.y;

				events->mouse.x = (old_x + dx) / 2.0f;
				events->mouse.y = (old_y + dy) / 2.0f;
				old_x = dx;
				old_y = dy;
			}
			if (events->mouse.x > 0)
				TRIGGER_MOVE(triggers[TR_MOUSE_RIGHT], sensitivity * events->mouse.x);
			if (events->mouse.x < 0)
				TRIGGER_MOVE(triggers[TR_MOUSE_LEFT], -(sensitivity * events->mouse.x));
			if (invert) {
				if (events->mouse.y > 0)
					TRIGGER_MOVE(triggers[TR_MOUSE_DOWN], sensitivity * events->mouse.y);
				if (events->mouse.y < 0)
					TRIGGER_MOVE(triggers[TR_MOUSE_UP], -(sensitivity * events->mouse.y));
			} else {
				if (events->mouse.y > 0)
					TRIGGER_MOVE(triggers[TR_MOUSE_UP], sensitivity * events->mouse.y);
				if (events->mouse.y < 0)
					TRIGGER_MOVE(triggers[TR_MOUSE_DOWN], -(sensitivity * events->mouse.y));
			}
			break;
		case IE_JOY_BUTTON_DOWN:
			triggers[TR_JOYSTICK + events->joy.device].button[events->joy.button] = 1;
			if (events->joy.device != inp_joy1 && events->joy.device != inp_joy2)
				break;
			first = 0;
			if (events->joy.device == inp_joy2)
				first = TR_JOY2;
			t = &triggers[TR_JOY_BUTTON + first + events->joy.button];
			t->frame = frame;
			t->down = true;
			if (message_count < MAX_EVENTS) {
				m = &message_list[message_count++];
				m->type = IM_JOY;
				m->joy.buttons = 1 << events->joy.button;
				m->joy.left = false;
				m->joy.right = false;
				m->joy.up = false;
				m->joy.down = false;
				m->down = true;
			}
			break;
		case IE_JOY_BUTTON_UP:
			triggers[TR_JOYSTICK + events->joy.device].button[events->joy.button] = 0;
			if (events->joy.device != inp_joy1 && events->joy.device != inp_joy2)
				break;
			first = 0;
			if (events->joy.device == inp_joy2)
				first = TR_JOY2;
			t = &triggers[TR_JOY_BUTTON + first + events->joy.button];
			if (frame == t->frame) {
				delay_event(later, num_later, events);
				break;
			}
			t->down = false;
			t->amount = 0;
			t->handled = false;
			if (message_count < MAX_EVENTS) {
				m = &message_list[message_count++];
				m->type = IM_JOY;
				m->joy.buttons = 1 << events->joy.button;
				m->joy.left = false;
				m->joy.right = false;
				m->joy.up = false;
				m->joy.down = false;
				m->down = false;
			}
			break;
		case IE_JOY_MOVE:
			triggers[TR_JOYSTICK + events->joy.device].axis[0] = events->joy.x / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[1] = events->joy.y / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[2] = events->joy.z / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[3] = events->joy.rx / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[4] = events->joy.ry / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[5] = events->joy.rz / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[6] = events->joy.slider[0] / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].axis[7] = events->joy.slider[1] / 65535.0f;
			triggers[TR_JOYSTICK + events->joy.device].pov = events->joy.pov;
			if (events->joy.device != inp_joy1 && events->joy.device != inp_joy2)
				break;
			first = 0;
			if (events->joy.device == inp_joy2)
				first = TR_JOY2;
			clear_trigger(&triggers[first + TR_JOY_RIGHT]);
			clear_trigger(&triggers[first + TR_JOY_LEFT]);
			clear_trigger(&triggers[first + TR_JOY_UP]);
			clear_trigger(&triggers[first + TR_JOY_DOWN]);
			if (events->joy.x > 32768.0f)
				press_trigger(&triggers[first + TR_JOY_RIGHT]);
			else if (events->joy.x < -32768.0f)
				press_trigger(&triggers[first + TR_JOY_LEFT]);
			if (events->joy.y < -32768.0f)
				press_trigger(&triggers[first + TR_JOY_UP]);
			else if (events->joy.y > 32768.0f)
				press_trigger(&triggers[first + TR_JOY_DOWN]);
			if (events->joy.pov != 10) {
				switch (events->joy.pov) {
				case 0:
					press_trigger(&triggers[first + TR_JOY_UP]);
					break;
				case 4500:
					press_trigger(&triggers[first + TR_JOY_RIGHT]);
					press_trigger(&triggers[first + TR_JOY_UP]);
					break;
				case 9000:
					press_trigger(&triggers[first + TR_JOY_RIGHT]);
					break;
				case 13500:
					press_trigger(&triggers[first + TR_JOY_RIGHT]);
					press_trigger(&triggers[first + TR_JOY_DOWN]);
					break;
				case 18000:
					press_trigger(&triggers[first + TR_JOY_DOWN]);
					break;
				case 22500:
					press_trigger(&triggers[first + TR_JOY_LEFT]);
					press_trigger(&triggers[first + TR_JOY_DOWN]);
					break;
				case 27000:
					press_trigger(&triggers[first + TR_JOY_LEFT]);
					break;
				case 31500:
					press_trigger(&triggers[first + TR_JOY_LEFT]);
					press_trigger(&triggers[first + TR_JOY_UP]);
					break;
				}
			}
			if (message_count < MAX_EVENTS) {
				m = &message_list[message_count++];
				m->type = IM_JOY;
				m->joy.buttons = 0;
				m->joy.left = triggers[first + TR_JOY_LEFT].down;
				m->joy.right = triggers[first + TR_JOY_RIGHT].down;
				m->joy.up = triggers[first + TR_JOY_UP].down;
				m->joy.down = triggers[first + TR_JOY_DOWN].down;
				m->down = false;
			}
			break;
		}
	}
}

P3_EXPORT void inp_process()
{
	inp_event_t *events, *later;
	int *num_events, *num_later;
	int i, a, b, count;
	trigger_t *t;

	frame++;
	message_count = 0;
	if (i_joystick1.changed || i_joystick2.changed) {
		i_joystick1.changed = false;
		i_joystick2.changed = false;
		a = v_atoi(i_joystick1.value);
		b = v_atoi(i_joystick2.value);
		if (a > 0)
			a += TR_JOYSTICK - 1;
		else
			a = 0;
		if (b > 0)
			b += TR_JOYSTICK - 1;
		else
			b = 0;
		inp_joy_switch(a, b);
	}
	count = hw_device_count();
	for (i = 0; i < count; i++) {
		inp_device_t *d = (inp_device_t *)hw_device_get(i);

		if (d->type == HT_input)
			d->process_input();
	}
	if (page == 0) {
		events = delayed_events[0];
		later = delayed_events[1];
		num_events = &num_delayed[0];
		num_later = &num_delayed[1];
	} else {
		events = delayed_events[1];
		later = delayed_events[0];
		num_events = &num_delayed[1];
		num_later = &num_delayed[0];
	}
	*num_later = 0;
	process_events(events, *num_events, later, num_later);
	*num_events = 0;
	process_events(event_list, queue_count, later, num_later);
	queue_count = 0;
	page = ~page;
	for (i = 0, t = triggers; i < TRIGGERS; i++, t++) {
		if (t->down) {
			if (!t->handled) {
				if (t->bind && (inp_game_keys || t->bind->always))
					bind_execute(t->bind);
				t->handled = true;
			}
			t->amount = t->scale;
			if (inp_game_keys)
				for (unsigned int j = 0; j < 4; j++)
					if (t->impulse[j])
						t->impulse[j]->add(j, t->amount);
		} else if (t->handled) {
			if (inp_game_keys)
				for (unsigned int j = 0; j < 4; j++)
					if (t->impulse[j])
						t->impulse[j]->add(j, t->scale * t->amount);
			t->handled = false;
		}
	}
}

P3_EXPORT void inp_set_active(bool active)
{
	int i, count;
	trigger_t *t;

	inp_active = active;
	count = hw_device_count();
	for (i = 0; i < count; i++) {
		inp_device_t *d = (inp_device_t *)hw_device_get(i);

		if (d->type == HT_input)
			d->set_active(active);
	}
	if (active) {
		if (mouse_state == 1)
			grab_mouse();
	} else if (mouse_state == 1)
		release_mouse();
	num_delayed[0] = 0;
	num_delayed[1] = 0;
	queue_count = 0;
	for (i = 0, t = triggers; i < TRIGGERS; i++, t++) {
		t->down = false;
		t->handled = false;
	}
}

void inp_set_game_keys(bool on)
{
	inp_game_keys = on;
}

inp_message_t *inp_get_messages(int *count)
{
	*count = message_count;
	return message_list;
}

P3_EXPORT void inp_cursor_info(float *x, float *y)
{
	*x = triggers[TR_MOUSE_X].amount;
	*y = triggers[TR_MOUSE_Y].amount;
}

void inp_cursor_put(float x, float y)
{
	triggers[TR_MOUSE_X].amount = x;
	triggers[TR_MOUSE_Y].amount = y;
}

// From pixels to -1..1.
P3_EXPORT void inp_cursor_set(float x, float y)
{
	int width, height;

	rend_get_params(&width, &height, 0);
	triggers[TR_MOUSE_X].amount = x * 2.0f / (float)width - 1.0f;
	triggers[TR_MOUSE_Y].amount = 1.0f - y * 2.0f / (float)height;
}

static inline inp_event_t *new_event()
{
	return &event_list[queue_count++];
}

P3_EXPORT void inp_event(inp_event_t *e)
{
	if (queue_count < MAX_EVENTS)
		*new_event() = *e;
	else
		v_assert(0);
}

// An array: the text stands directly behind the other data of the file (0x6c268). Name ours.
static char config_header[] = "\r\n\r\n# prism3d bind config data\r\n\r\n";

void inp_store_bindings(const char *path)
{
	char line[256];
	int i, j;
	trigger_t *t;
	void *f = vfs_open(path, _O_WRONLY | _O_APPEND, 0666);

	if (!f)
		return;
	verbose("storing bound commands");
	vfs_write(f, config_header, strlen(config_header));
	for (i = 0, t = triggers; i < TRIGGERS; i++, t++) {
		if (t->bind && t->bind->archive) {
			v_snprintf(line, sizeof(line), "bind_cmd %s \"%s\"%s\r\n", t->name, t->bind->command, t->bind->always ? " 1" : "");
			line[sizeof(line) - 1] = '\0';
			vfs_write(f, line, strlen(line));
		}
	}
	for (i = 0, t = triggers; i < TRIGGERS; i++, t++) {
		for (j = 0; j < 4; j++)
			if (t->impulse[j] && t->impulse_flag[j]) {
				v_snprintf(line, sizeof(line), "bind_imp %s \"%s\" %c\r\n", t->name, t->impulse[j]->alias, j == 0 ? ' ' : j + '0');
				line[sizeof(line) - 1] = '\0';
				vfs_write(f, line, strlen(line));
			}
	}
	vfs_close(f);
}

// time 0: for an hour.
P3_EXPORT void inp_add_constant_force(int code, int x, int y, float time)
{
	int joy = code - TR_JOYSTICK;

	if (joy < joy_cnt && code >= TR_JOYSTICK && triggers[code].has_force && v_atoi(i_feedback.value)) {
		int n = force_head[joy];

		triggers[code].force[n].x = x;
		triggers[code].force[n].y = y;
		if (time == 0)
			triggers[code].force[n].time = 3600.0f;
		else
			triggers[code].force[n].time = time;
		force_head[joy]++;
		if (force_head[joy] > JOY_FORCES - 1)
			force_head[joy] = 0;
		force_enabled[code - TR_JOYSTICK] = true;
	}
}

static void update_forces(inp_device_t *d, float delta);

P3_EXPORT void inp_process_force_feedback(float delta)
{
	int count = hw_device_count();

	for (int i = 0; i < count; i++) {
		inp_device_t *d = (inp_device_t *)hw_device_get(i);

		if (d->type == HT_input)
			update_forces(d, delta);
	}
}

P3_EXPORT bool inp_joy_switch(int code, int code2)
{
	inp_joy1 = -1;
	inp_joy2 = -1;
	if (code)
		inp_joy1 = code - TR_JOYSTICK;
	if (code2)
		inp_joy2 = code2 - TR_JOYSTICK;
	trigger_t *t = triggers;

	for (int i = 0; i < 2; i++, t += TR_JOY2) {
		clear_trigger(&t[TR_JOY_RIGHT]);
		clear_trigger(&t[TR_JOY_LEFT]);
		clear_trigger(&t[TR_JOY_UP]);
		clear_trigger(&t[TR_JOY_DOWN]);
	}
	return true;
}

P3_EXPORT bool inp_joy_get_name(int code, char *name, int size)
{
	if (code >= TR_JOYSTICK && code - TR_JOYSTICK < joy_cnt) {
		int count = hw_device_count();

		for (int i = 0; i < count; i++) {
			inp_device_t *d = (inp_device_t *)hw_device_get(i);

			if (d->type == HT_input)
				return d->joy_get_name(code - TR_JOYSTICK, name, size);
		}
	}
	return false;
}

P3_EXPORT bool inp_force_feedback_playing(int code)
{
	int joy = code - TR_JOYSTICK;

	if (joy < joy_cnt && code >= TR_JOYSTICK)
		return force_enabled[code - TR_JOYSTICK];
	return false;
}

P3_EXPORT bool inp_force_feedback_stop(int code)
{
	int joy = code - TR_JOYSTICK;

	if (joy < joy_cnt && code >= TR_JOYSTICK) {
		int count = hw_device_count();

		for (int i = 0; i < count; i++) {
			inp_device_t *d = (inp_device_t *)hw_device_get(i);

			if (d->type == HT_input && !d->stop_force(joy))
				return false;
		}
		force_tail[joy] = force_head[joy];
		force_enabled[code - TR_JOYSTICK] = false;
		force_active[code - TR_JOYSTICK] = false;
		return true;
	}
	return false;
}

P3_EXPORT int inp_joy_get_count()
{
	return joy_cnt;
}

static void update_forces(inp_device_t *d, float delta)
{
	for (int i = 0; i < joy_cnt; i++) {
		if (!force_enabled[i])
			continue;
		if (!force_active[i]) {
			d->change_force(i, triggers[TR_JOYSTICK + i].force[force_tail[i]].x, triggers[TR_JOYSTICK + i].force[force_tail[i]].y);
			d->start_force(i);
			force_active[i] = true;
		} else {
			triggers[TR_JOYSTICK + i].force[force_tail[i]].time -= delta;
			if (triggers[TR_JOYSTICK + i].force[force_tail[i]].time < 0) {
				force_tail[i]++;
				if (force_tail[i] >= JOY_FORCES)
					force_tail[i] = 0;
				if (force_tail[i] == force_head[i]) {
					force_enabled[i] = false;
					d->stop_force(i);
					force_active[i] = false;
				} else
					d->change_force(i, triggers[TR_JOYSTICK + i].force[force_tail[i]].x, triggers[TR_JOYSTICK + i].force[force_tail[i]].y);
			}
		}
	}
}
