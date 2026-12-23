// Fingers. In menus and dialogs, where the bindings of the game are off (inp_game_keys), a finger is the pointer with its left button.
// In the game it works the controls on the screen. A control drives an impulse by its name of input.cfg, so it does not matter which keys the
// player has bound; for the engine it is a key that no keyboard has. Only the menu is a real key, Escape. input.cfg has no key for "use".
#include <string.h>
#include <math.h>
#include "prism3d/inp.h"
#include "prism3d/rend.h"
#include "port.h"

void port_handle(const port_event_t &e);  // window.cpp

enum { LEFT, RIGHT, UP, DOWN, JUMP, ATTACK, KICK, PIPEBOMB, LOOK, PREV, NEXT, KEYS };
enum { FIRST_KEY = 0xe0, ESCAPE = 1 };    // the table of keys has no names from 0xde on
static const char *const impulse_names[KEYS] = { "left", "right", "up", "down", "jump", "attack", "kick", "pipebomb", "look", "prev", "next" };
static bool pressed[KEYS];
bool port_touch_draw;                     // tests: the controls are drawn also when they do not work

// The pictures of the controls, as lines
static const float cross_lines[][4] = {
	{ -0.55f, 0.18f, -0.75f, 0, }, { -0.75f, 0, -0.55f, -0.18f }, { 0.55f, 0.18f, 0.75f, 0 }, { 0.75f, 0, 0.55f, -0.18f },
	{ -0.18f, 0.55f, 0, 0.75f }, { 0, 0.75f, 0.18f, 0.55f }, { -0.18f, -0.55f, 0, -0.75f }, { 0, -0.75f, 0.18f, -0.55f },
};
static const float jump_lines[][4] = { { 0, -0.3f, 0, 0.55f }, { 0, 0.55f, -0.35f, 0.2f }, { 0, 0.55f, 0.35f, 0.2f }, { -0.4f, -0.5f, 0.4f, -0.5f } };
static const float attack_lines[][4] = { { -0.6f, 0, -0.2f, 0 }, { 0.2f, 0, 0.6f, 0 }, { 0, 0.2f, 0, 0.6f }, { 0, -0.6f, 0, -0.2f } };
static const float kick_lines[][4] = {  // a boot
	{ -0.35f, 0.5f, -0.35f, -0.45f }, { -0.35f, -0.45f, 0.5f, -0.45f }, { 0.5f, -0.45f, 0.4f, -0.15f }, { 0.4f, -0.15f, 0.05f, -0.05f }, { 0.05f, -0.05f, 0.05f, 0.5f },
	{ 0.05f, 0.5f, -0.35f, 0.5f },
};
static const float bomb_lines[][4] = {
	{ -0.55f, -0.35f, 0.3f, -0.35f }, { 0.3f, -0.35f, 0.3f, 0.1f }, { 0.3f, 0.1f, -0.55f, 0.1f }, { -0.55f, 0.1f, -0.55f, -0.35f }, { 0.3f, -0.12f, 0.5f, 0.1f }, { 0.5f, 0.1f, 0.45f, 0.45f },
};
static const float look_lines[][4] = {  // an eye
	{ -0.6f, 0, 0, 0.35f }, { 0, 0.35f, 0.6f, 0 }, { 0.6f, 0, 0, -0.35f }, { 0, -0.35f, -0.6f, 0 }, { 0, 0.05f, 0, -0.05f },
};
static const float prev_lines[][4] = { { 0.15f, 0.4f, -0.3f, 0 }, { -0.3f, 0, 0.15f, -0.4f } };
static const float next_lines[][4] = { { -0.15f, 0.4f, 0.3f, 0 }, { 0.3f, 0, -0.15f, -0.4f } };
static const float menu_lines[][4] = { { -0.4f, 0.3f, 0.4f, 0.3f }, { -0.4f, 0, 0.4f, 0 }, { -0.4f, -0.3f, 0.4f, -0.3f } };

// Places in heights of the window, from the left (negative: right) and from the bottom (negative: top) edge. On a wide screen they stand beside the
// picture, which is 4:3. The first is the cross for moving; it follows the finger.
enum { CROSS = -1, MENU = -2 };
#define LINES(a) a, sizeof(a) / sizeof(a[0])
static const struct { int key; float x, y, r; const float (*lines)[4]; int count; } layout[PORT_CONTROLS] = {
	{ CROSS, 0.22f, 0.26f, 0.19f, LINES(cross_lines) },
	{ JUMP, -0.11f, 0.14f, 0.09f, LINES(jump_lines) },
	{ ATTACK, -0.31f, 0.18f, 0.09f, LINES(attack_lines) },
	{ KICK, -0.11f, 0.35f, 0.08f, LINES(kick_lines) },
	{ PIPEBOMB, -0.30f, 0.39f, 0.07f, LINES(bomb_lines) },
	{ PREV, -0.27f, 0.57f, 0.06f, LINES(prev_lines) },
	{ NEXT, -0.10f, 0.57f, 0.06f, LINES(next_lines) },
	{ LOOK, 0.10f, 0.57f, 0.06f, LINES(look_lines) },
	{ MENU, 0.10f, -0.10f, 0.06f, LINES(menu_lines) },
};

enum { NOTHING, POINTER, CONTROL };       // what a finger does from its first touch to its last
static struct { int what, control; } fingers[PORT_FINGERS];

static void key(int code, bool down)
{
	inp_event_t e;

	memset(&e, 0, sizeof(e));
	e.type = down ? IE_KEY_DOWN : IE_KEY_UP;
	e.key.code = code;
	inp_event(&e);
}

static void press(int k, bool down)
{
	if (pressed[k] == down)
		return;
	pressed[k] = down;
	if (down) {
		// Each time, because the menu for the controls takes the triggers away from an impulse that gets a new key.
		trigger_t *t = inp_trigger(FIRST_KEY + k);
		impulse_t *imp = inp_impulse_getaliased(impulse_names[k]);
		t->scale = 1.0f;
		if (imp && t->impulse[0] != imp) {
			t->impulse[0] = imp;
			imp->refs++;
		}
	}
	key(FIRST_KEY + k, down);
}

// Eight directions, but those to the side are wider: up and down do other things than walking.
static void move(const port_control_t &c, int x, int y)
{
	float dx = (x - c.x) / c.r, dy = (c.y - y) / c.r;
	bool far = dx * dx + dy * dy > 0.2f * 0.2f;

	press(LEFT, far && dx < -0.4f * fabsf(dy));
	press(RIGHT, far && dx > 0.4f * fabsf(dy));
	press(UP, far && dy > 0.65f * fabsf(dx));
	press(DOWN, far && dy < -0.65f * fabsf(dx));
}

static void control(int c, bool down)
{
	port_controls[c].down = down;
	if (layout[c].key == MENU)
		key(ESCAPE, down);
	else if (layout[c].key != CROSS)
		press(layout[c].key, down);
	else if (!down)
		for (int k = LEFT; k <= DOWN; k++)
			press(k, false);
}

static void pointer(const port_event_t &p, port_event_type_t type)
{
	port_event_t e;
	int x, y, w, h, width, height;

	memset(&e, 0, sizeof(e));
	port_view(&x, &y, &w, &h);
	rend_get_params(&width, &height, 0);
	e.type = PE_POINTER;
	e.x = (p.x - x) * width / (w ? w : 1);
	e.y = (p.y - y) * height / (h ? h : 1);
	e.x = e.x < 0 ? 0 : e.x >= width ? width - 1 : e.x;
	e.y = e.y < 0 ? 0 : e.y >= height ? height - 1 : e.y;
	port_handle(e);
	if (type != PE_POINTER) {
		e.type = type;
		port_handle(e);
	}
}

void port_touch(const port_event_t &p)
{
	int c;

	if (p.type == PE_FINGER_DOWN) {
		fingers[p.code].what = NOTHING;
		if (!inp_game_keys) {
			for (int i = 0; i < PORT_FINGERS; i++)
				if (fingers[i].what == POINTER)
					return;
			fingers[p.code].what = POINTER;
			pointer(p, PE_BUTTON_DOWN);
		} else if (port_controls_shown) {
			for (c = 0; c < PORT_CONTROLS; c++) {
				float dx = p.x - port_controls[c].x, dy = p.y - port_controls[c].y, r = port_controls[c].r * 1.15f;  // a thumb is not exact
				if (!port_controls[c].down && dx * dx + dy * dy < r * r)
					break;
			}
			if (c == PORT_CONTROLS)
				return;
			fingers[p.code].what = CONTROL;
			fingers[p.code].control = c;
			control(c, true);
		}
	}
	c = fingers[p.code].control;
	if (fingers[p.code].what == POINTER && p.type == PE_FINGER_MOVE)
		pointer(p, PE_POINTER);
	if (fingers[p.code].what == CONTROL && layout[c].key == CROSS && p.type != PE_FINGER_UP)
		move(port_controls[c], p.x, p.y);
	if (p.type == PE_FINGER_UP) {
		if (fingers[p.code].what == POINTER)
			pointer(p, PE_BUTTON_UP);
		if (fingers[p.code].what == CONTROL)
			control(c, false);
		fingers[p.code].what = NOTHING;
	}
}

// The app went to the background: the fingers are gone, and the engine has released all keys itself (inp_set_active).
void port_touch_reset()
{
	memset(fingers, 0, sizeof(fingers));
	memset(pressed, 0, sizeof(pressed));
	for (int c = 0; c < PORT_CONTROLS; c++)
		port_controls[c].down = false;
}

void port_touch_frame()
{
	int x, y, w, h;

	port_controls_shown = port_wants_controls() && (inp_game_keys || port_touch_draw);
	if (!port_controls_shown)
		return;
	port_finger_area(&x, &y, &w, &h);
	for (int c = 0; c < PORT_CONTROLS; c++) {
		port_control_t &d = port_controls[c];
		d.x = layout[c].x * h + (layout[c].x < 0 ? x + w : x);
		d.y = layout[c].y < 0 ? y - layout[c].y * h : y + h - layout[c].y * h;
		d.r = layout[c].r * h;
		d.lines = layout[c].lines;
		d.line_count = layout[c].count;
	}
}
