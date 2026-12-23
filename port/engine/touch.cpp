// Fingers. In menus and dialogs, where the bindings of the game are off (inp_game_keys), a finger is the pointer with its left button.
// In the game it works the controls on the screen, of which only those are there that do something now (port_situation, docs/TOUCH.md). A control
// drives an impulse by its name of input.cfg, so it does not matter which keys the player has bound; for the engine it is a key that no keyboard
// has. Real keys are only Escape for the menu and Space to skip a film, which no impulse does; a weapon is chosen with the command of its key.
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "prism3d/cmd.h"
#include "prism3d/inp.h"
#include "prism3d/rend.h"
#include "port.h"

void port_handle(const port_event_t &e);  // window.cpp
void port_touch_reset();

enum { LEFT, RIGHT, UP, DOWN, JUMP, ATTACK, KICK, PIPEBOMB, LOOK, PREV, NEXT, KEYS };
enum { FIRST_KEY = 0xe0, ESCAPE = 1, SPACE = 0x39 };  // the table of keys has no names from 0xde on
static const char *const impulse_names[KEYS] = { "left", "right", "up", "down", "jump", "attack", "kick", "pipebomb", "look", "prev", "next" };
static bool pressed[KEYS];
bool port_touch_draw;                     // tests: the controls are drawn also when they do not work

// The pictures of the controls, as lines
#define LINES(a) a, sizeof(a) / sizeof(a[0])
struct picture_t { const float (*lines)[4]; int count; };
static const float pad_lines[][4] = {
	{ -0.55f, 0.18f, -0.75f, 0, }, { -0.75f, 0, -0.55f, -0.18f }, { 0.55f, 0.18f, 0.75f, 0 }, { 0.75f, 0, 0.55f, -0.18f },
	{ -0.18f, 0.55f, 0, 0.75f }, { 0, 0.75f, 0.18f, 0.55f }, { -0.18f, -0.55f, 0, -0.75f }, { 0, -0.75f, 0.18f, -0.55f },
};
static const float jump_lines[][4] = { { 0, -0.3f, 0, 0.55f }, { 0, 0.55f, -0.35f, 0.2f }, { 0, 0.55f, 0.35f, 0.2f }, { -0.4f, -0.5f, 0.4f, -0.5f } };
static const float drop_lines[][4] = {  // the jetpack, and an arrow away from it
	{ -0.45f, 0.55f, -0.45f, 0 }, { -0.45f, 0, -0.15f, 0 }, { -0.15f, 0, -0.15f, 0.55f }, { -0.15f, 0.55f, -0.45f, 0.55f },
	{ 0.45f, 0.55f, 0.45f, 0 }, { 0.45f, 0, 0.15f, 0 }, { 0.15f, 0, 0.15f, 0.55f }, { 0.15f, 0.55f, 0.45f, 0.55f }, { -0.15f, 0.3f, 0.15f, 0.3f },
	{ 0, -0.15f, 0, -0.65f }, { -0.2f, -0.45f, 0, -0.65f }, { 0.2f, -0.45f, 0, -0.65f },
};
static const float attack_lines[][4] = { { -0.6f, 0, -0.2f, 0 }, { 0.2f, 0, 0.6f, 0 }, { 0, 0.2f, 0, 0.6f }, { 0, -0.6f, 0, -0.2f } };
static const float kick_lines[][4] = {  // a boot
	{ -0.35f, 0.5f, -0.35f, -0.45f }, { -0.35f, -0.45f, 0.5f, -0.45f }, { 0.5f, -0.45f, 0.4f, -0.15f }, { 0.4f, -0.15f, 0.05f, -0.05f }, { 0.05f, -0.05f, 0.05f, 0.5f },
	{ 0.05f, 0.5f, -0.35f, 0.5f },
};
static const float hand_lines[][4] = {
	{ -0.15f, -0.1f, -0.15f, 0.6f }, { -0.15f, 0.6f, 0.05f, 0.6f }, { 0.05f, 0.6f, 0.05f, 0.1f }, { 0.05f, 0.1f, 0.45f, 0 }, { 0.45f, 0, 0.35f, -0.55f },
	{ 0.35f, -0.55f, -0.2f, -0.55f }, { -0.2f, -0.55f, -0.5f, -0.05f }, { -0.5f, -0.05f, -0.35f, 0.05f }, { -0.35f, 0.05f, -0.15f, -0.15f },
};
static const float way_lines[][4] = {  // a door, and an arrow into it
	{ -0.1f, 0.55f, 0.45f, 0.55f }, { 0.45f, 0.55f, 0.45f, -0.55f }, { 0.45f, -0.55f, -0.1f, -0.55f }, { -0.6f, 0, 0.2f, 0 }, { 0.2f, 0, 0, 0.2f }, { 0.2f, 0, 0, -0.2f },
};
static const float ladder_up_lines[][4] = {
	{ -0.5f, 0.6f, -0.5f, -0.6f }, { -0.05f, 0.6f, -0.05f, -0.6f }, { -0.5f, 0.35f, -0.05f, 0.35f }, { -0.5f, 0, -0.05f, 0 }, { -0.5f, -0.35f, -0.05f, -0.35f },
	{ 0.4f, -0.4f, 0.4f, 0.4f }, { 0.4f, 0.4f, 0.2f, 0.2f }, { 0.4f, 0.4f, 0.6f, 0.2f },
};
static const float ladder_down_lines[][4] = {
	{ -0.5f, 0.6f, -0.5f, -0.6f }, { -0.05f, 0.6f, -0.05f, -0.6f }, { -0.5f, 0.35f, -0.05f, 0.35f }, { -0.5f, 0, -0.05f, 0 }, { -0.5f, -0.35f, -0.05f, -0.35f },
	{ 0.4f, -0.4f, 0.4f, 0.4f }, { 0.4f, -0.4f, 0.2f, -0.2f }, { 0.4f, -0.4f, 0.6f, -0.2f },
};
static const float bomb_lines[][4] = {
	{ -0.55f, -0.35f, 0.3f, -0.35f }, { 0.3f, -0.35f, 0.3f, 0.1f }, { 0.3f, 0.1f, -0.55f, 0.1f }, { -0.55f, 0.1f, -0.55f, -0.35f }, { 0.3f, -0.12f, 0.5f, 0.1f }, { 0.5f, 0.1f, 0.45f, 0.45f },
};
static const float look_lines[][4] = {  // an eye
	{ -0.6f, 0, 0, 0.35f }, { 0, 0.35f, 0.6f, 0 }, { 0.6f, 0, 0, -0.35f }, { 0, -0.35f, -0.6f, 0 }, { 0, 0.05f, 0, -0.05f },
};
static const float skip_lines[][4] = { { -0.45f, 0.4f, -0.05f, 0 }, { -0.05f, 0, -0.45f, -0.4f }, { 0, 0.4f, 0.4f, 0 }, { 0.4f, 0, 0, -0.4f }, { 0.5f, 0.4f, 0.5f, -0.4f } };
static const float go_lines[][4] = { { -0.15f, 0.4f, 0.3f, 0 }, { 0.3f, 0, -0.15f, -0.4f } };
static const float menu_lines[][4] = { { -0.4f, 0.3f, 0.4f, 0.3f }, { -0.4f, 0, 0.4f, 0 }, { -0.4f, -0.3f, 0.4f, -0.3f } };
static const float pistol_lines[][4] = {
	{ -0.55f, 0.3f, 0.6f, 0.3f }, { 0.6f, 0.3f, 0.6f, 0.08f }, { 0.6f, 0.08f, -0.15f, 0.08f }, { -0.55f, 0.3f, -0.5f, 0 }, { -0.5f, 0, -0.6f, -0.45f }, { -0.6f, -0.45f, -0.28f, -0.45f },
	{ -0.28f, -0.45f, -0.15f, 0.08f }, { -0.2f, -0.12f, 0.05f, -0.12f }, { 0.05f, -0.12f, 0.08f, 0.08f },
};
static const float shotgun_lines[][4] = {
	{ -0.25f, 0.18f, 0.7f, 0.18f }, { -0.25f, 0.02f, 0.7f, 0.02f }, { 0.7f, 0.18f, 0.7f, 0.02f }, { 0.15f, -0.1f, 0.5f, -0.1f }, { -0.25f, 0.18f, -0.7f, 0 }, { -0.7f, 0, -0.7f, -0.25f },
	{ -0.7f, -0.25f, -0.25f, 0.02f },
};
static const float rifle_lines[][4] = {
	{ -0.3f, 0.22f, 0.3f, 0.22f }, { 0.3f, 0.22f, 0.3f, 0 }, { 0.3f, 0, -0.3f, 0 }, { 0.3f, 0.12f, 0.75f, 0.12f }, { -0.3f, 0.18f, -0.7f, 0.12f }, { -0.7f, 0.12f, -0.7f, -0.15f },
	{ -0.7f, -0.15f, -0.3f, 0 }, { 0, 0, 0.1f, -0.42f }, { 0.1f, -0.42f, 0.28f, -0.38f }, { 0.28f, -0.38f, 0.18f, 0 }, { -0.2f, 0, -0.3f, -0.32f },
};
static const float glopp_lines[][4] = {
	{ -0.55f, 0.12f, 0.2f, 0.12f }, { -0.55f, -0.12f, 0.2f, -0.12f }, { -0.55f, 0.12f, -0.55f, -0.12f }, { 0.2f, 0.12f, 0.6f, 0.28f }, { 0.2f, -0.12f, 0.6f, -0.28f }, { 0.6f, 0.28f, 0.6f, -0.28f },
	{ -0.4f, 0.12f, -0.3f, 0.42f }, { -0.3f, 0.42f, -0.05f, 0.42f }, { -0.05f, 0.42f, 0.05f, 0.12f }, { -0.35f, -0.12f, -0.42f, -0.48f },
};
static const float rocket_lines[][4] = {
	{ -0.7f, 0.25f, 0.35f, 0.25f }, { -0.7f, 0, 0.35f, 0 }, { -0.7f, 0.25f, -0.7f, 0 }, { 0.35f, 0.32f, 0.35f, -0.07f }, { 0.35f, 0.32f, 0.72f, 0.12f }, { 0.72f, 0.12f, 0.35f, -0.07f },
	{ -0.2f, 0, -0.26f, -0.38f }, { 0.12f, 0, 0.12f, -0.25f },
};
static const float pulse_lines[][4] = {
	{ -0.6f, 0.25f, 0.65f, 0.25f }, { -0.6f, -0.15f, 0.65f, -0.15f }, { -0.6f, 0.25f, -0.6f, -0.15f }, { 0.05f, 0.25f, 0.05f, -0.15f }, { 0.2f, 0.05f, 0.35f, 0.13f }, { 0.35f, 0.13f, 0.45f, -0.03f },
	{ 0.45f, -0.03f, 0.65f, 0.05f }, { -0.35f, -0.15f, -0.42f, -0.5f },
};
static const float x_lines[][4] = { { -0.4f, 0.4f, 0.4f, -0.4f }, { -0.4f, -0.4f, 0.4f, 0.4f }, { -0.6f, 0, -0.35f, 0 }, { 0.6f, 0, 0.35f, 0 }, { 0, 0.6f, 0, 0.35f }, { 0, -0.6f, 0, -0.35f } };
static const float places_lines[][4] = {  // three sliders
	{ -0.5f, 0.35f, 0.5f, 0.35f }, { -0.2f, 0.5f, -0.2f, 0.2f }, { -0.5f, 0, 0.5f, 0 }, { 0.25f, 0.15f, 0.25f, -0.15f }, { -0.5f, -0.35f, 0.5f, -0.35f }, { -0.05f, -0.2f, -0.05f, -0.5f },
};
static const float small_lines[][4] = { { -0.2f, 0.2f, 0.2f, 0.2f }, { 0.2f, 0.2f, 0.2f, -0.2f }, { 0.2f, -0.2f, -0.2f, -0.2f }, { -0.2f, -0.2f, -0.2f, 0.2f } };
static const float big_lines[][4] = { { -0.5f, 0.5f, 0.5f, 0.5f }, { 0.5f, 0.5f, 0.5f, -0.5f }, { 0.5f, -0.5f, -0.5f, -0.5f }, { -0.5f, -0.5f, -0.5f, 0.5f } };
static const float glass_lines[][4] = { { 0, 0.6f, 0.4f, -0.1f }, { 0.4f, -0.1f, 0.25f, -0.5f }, { 0.25f, -0.5f, -0.25f, -0.5f }, { -0.25f, -0.5f, -0.4f, -0.1f }, { -0.4f, -0.1f, 0, 0.6f } };  // a drop
static const float mirror_lines[][4] = {
	{ -0.6f, 0.2f, 0.6f, 0.2f }, { 0.6f, 0.2f, 0.4f, 0.4f }, { 0.6f, 0.2f, 0.4f, 0 }, { -0.6f, -0.25f, 0.6f, -0.25f }, { -0.6f, -0.25f, -0.4f, -0.05f }, { -0.6f, -0.25f, -0.4f, -0.45f },
};
#define DOT(x, y) { x - 0.03f, y, x + 0.03f, y }
static const float all_lines[][4] = { DOT(-0.4f, 0.4f), DOT(0, 0.4f), DOT(0.4f, 0.4f), DOT(-0.4f, 0), DOT(0, 0), DOT(0.4f, 0), DOT(-0.4f, -0.4f), DOT(0, -0.4f), DOT(0.4f, -0.4f) };
static const float reset_lines[][4] = {
	{ -0.45f, 0.25f, -0.1f, 0.5f }, { -0.1f, 0.5f, 0.35f, 0.35f }, { 0.35f, 0.35f, 0.5f, -0.05f }, { 0.5f, -0.05f, 0.25f, -0.45f }, { 0.25f, -0.45f, -0.25f, -0.45f }, { -0.25f, -0.45f, -0.45f, -0.2f },
	{ -0.45f, 0.25f, -0.5f, 0.6f }, { -0.45f, 0.25f, -0.12f, 0.15f },
};
static const float done_lines[][4] = { { -0.5f, 0, -0.15f, -0.4f }, { -0.15f, -0.4f, 0.5f, 0.4f } };

static const picture_t weapon_pictures[8] = {
	{ LINES(pistol_lines) }, { LINES(bomb_lines) }, { LINES(shotgun_lines) }, { LINES(rifle_lines) }, { LINES(glopp_lines) }, { LINES(rocket_lines) }, { LINES(pulse_lines) }, { LINES(x_lines) },
};
static const picture_t drop = { LINES(drop_lines) }, go = { LINES(go_lines) }, places = { LINES(places_lines) };
static const picture_t use_pictures[4] = { { LINES(hand_lines) }, { LINES(way_lines) }, { LINES(ladder_up_lines) }, { LINES(ladder_down_lines) } };

// The controls. Their places are in heights of the window (widths, if it is higher than wide), from the left (negative: right) and from the
// bottom (negative: top) edge. On a wide screen most of them stand beside the menus and displays, which are 4:3.
enum { PAD, JUMP_C, FIRE_C, KICK_C, USE_C, BOMB_C, WEAPON_C, LOOK_C, GO_C, MENU_C, CONTROLS };
static const struct { const char *name; int offer, key; float r; picture_t picture; } controls[CONTROLS] = {
	{ "pad", PO_PAD, -1, 0.17f, { LINES(pad_lines) } }, { "jump", PO_JUMP, JUMP, 0.095f, { LINES(jump_lines) } }, { "fire", PO_FIRE, ATTACK, 0.095f, { LINES(attack_lines) } },
	{ "kick", PO_KICK, KICK, 0.08f, { LINES(kick_lines) } }, { "use", PO_USE, -1, 0.08f, { LINES(hand_lines) } }, { "bomb", PO_BOMB, PIPEBOMB, 0.065f, { LINES(bomb_lines) } },
	{ "weapon", PO_WEAPON, -1, 0.065f, { LINES(pistol_lines) } }, { "look", PO_LOOK, LOOK, 0.055f, { LINES(look_lines) } }, { "go", PO_GO, -1, 0.07f, { LINES(skip_lines) } },
	{ "menu", PO_MENU, -1, 0.055f, { LINES(menu_lines) } },
};

// Settings, kept with those of the engine in config.cfg
static cvar_t touch_size = { "touch_size", "100", 0, 0, true };       // percent
static cvar_t touch_alpha = { "touch_alpha", "80", 0, 0, true };      // percent
static cvar_t touch_mirror = { "touch_mirror", "0", 0, 0, true };     // for the left hand
static cvar_t touch_all = { "touch_all", "0", 0, 0, true };           // all controls, always
static cvar_t touch_at[CONTROLS] = {
	{ "touch_at_pad", "0.23 0.27", 2, 0, true }, { "touch_at_jump", "-0.12 0.20", 2, 0, true }, { "touch_at_fire", "-0.33 0.205", 2, 0, true },
	{ "touch_at_kick", "-0.12 0.395", 2, 0, true }, { "touch_at_use", "-0.32 0.41", 2, 0, true }, { "touch_at_bomb", "-0.10 0.57", 2, 0, true },
	{ "touch_at_weapon", "-0.27 0.59", 2, 0, true }, { "touch_at_look", "-0.10 0.715", 2, 0, true }, { "touch_at_go", "-0.12 -0.12", 2, 0, true },
	{ "touch_at_menu", "0.09 -0.09", 2, 0, true },
};

enum { STAY_MS = 600, FADE_MS = 300, LIST_MS = 300 };
static bool offered[CONTROLS], held[CONTROLS];
static unsigned int last_time[CONTROLS];  // when the control was of use the last time, 0: long ago
static int offer_now;
static port_use_t use_now;
static int area_x, area_y, area_w, area_h, unit;

// What port_controls has: a dark ground, the controls, the knob of the pad, the list of the weapons or the buttons of the page for the places, and
// the button that opens this page
enum { GROUND, FIRST_CONTROL, KNOB = FIRST_CONTROL + CONTROLS, SLOTS, OPEN = SLOTS + 8, DRAWN };
typedef char all_drawn[DRAWN == PORT_CONTROLS ? 1 : -1];

enum { NOTHING, POINTER, CONTROL, DRAG, POINTS };  // what a finger does from its first touch to its last

// A mouse points before it clicks, a finger does both at once. Some lines of the main menu open when something points at them, and what is in them would get
// the click of the same touch: NEW GAME would start a game. So a finger points first, and clicks three frames of the game later unless a line has opened under it.
static struct { bool on, lifted; int finger; unsigned int frame, time; const void *group; port_event_t place; } click;
static struct { int what, control, dx, dy; } fingers[PORT_FINGERS];

static port_control_t &at(int c) { return port_controls[FIRST_CONTROL + c]; }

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

// The directions come from the pad and from the button "use", which stands for up (or down, to a ladder below). The game wants a new press of up
// there: when the thumb holds it already, it is let go for one frame of the game.
static bool pad_way[4];
static int use_key;
static int again = -1;
static unsigned int again_frame;

static void ways()
{
	for (int k = LEFT; k <= DOWN; k++) {
		bool down = pad_way[k];
		if (held[USE_C] && k >= UP)
			down = k == use_key;
		press(k, down && k != again);
	}
}

// Eight directions, but those to the side are wider: up and down do other things than walking. The pad follows a thumb that leaves it.
static void move(int x, int y)
{
	port_control_t &c = at(PAD);
	float dx = (x - c.x) / c.r, dy = (c.y - y) / c.r, d = sqrtf(dx * dx + dy * dy);
	bool far = d > 0.2f;

	pad_way[LEFT] = far && dx < -0.4f * fabsf(dy);
	pad_way[RIGHT] = far && dx > 0.4f * fabsf(dy);
	pad_way[UP] = far && dy > 0.65f * fabsf(dx);
	pad_way[DOWN] = far && dy < -0.65f * fabsf(dx);
	ways();
	if (d > 1.0f) {
		c.x += dx * c.r * (1.0f - 1.0f / d);
		c.y -= dy * c.r * (1.0f - 1.0f / d);
	}
	port_control_t &knob = port_controls[KNOB];
	knob.x = (float)x;
	knob.y = (float)y;
	knob.r = 0.4f * c.r;
}

// The button for weapons: a tap takes the next one, a short way to the side the one before or the next, and a way up chooses from a list. Every weapon has
// its own place in the list, two rows of four. The game itself does "weap" for the impulses prev and next.
static int weapon_x, weapon_y, target;   // target: -1 none, 0-7 the weapon, or the impulse
enum { TO_PREV = 8, TO_NEXT };
static unsigned int weapon_time;
static bool list_open;

static void place_list()
{
	const port_control_t &c = at(WEAPON_C);
	float s = c.r * 2.0f, left = c.x - 2.0f * s, dy = c.y - 2.6f * s < area_y ? s : -s;

	left = left < area_x + 0.5f * s ? area_x + 0.5f * s : left > area_x + area_w - 3.5f * s ? area_x + area_w - 3.5f * s : left;
	for (int i = 0; i < 8; i++) {
		port_control_t &d = port_controls[SLOTS + i];
		d.x = left + i % 4 * s;
		d.y = c.y + (1.1f + i / 4) * dy;
		d.r = 0.45f * s;
	}
}

static void choose(int x, int y)
{
	const port_control_t &c = at(WEAPON_C);
	float dx = x - weapon_x, dy = y - weapon_y, best = 1.5f * c.r;

	if (dx * dx + dy * dy > 0.25f * c.r * c.r)
		list_open = true;
	if (!list_open)
		return;
	target = -1;
	place_list();
	for (int i = 0; i < 8; i++) {
		float ax = x - port_controls[SLOTS + i].x, ay = y - port_controls[SLOTS + i].y, d = sqrtf(ax * ax + ay * ay);
		if (port_situation.weapons >> i & 1 && d < best) {
			best = d;
			target = i;
		}
	}
	if (target < 0 && fabsf(dx) > 0.8f * c.r && fabsf(dx) > fabsf(dy))
		target = dx < 0.0f ? TO_PREV : TO_NEXT;
}

static void take_weapon()
{
	char command[16];

	if (target >= TO_PREV) {
		press(target == TO_PREV ? PREV : NEXT, true);  // the engine keeps the second of the two events for its next frame
		press(target == TO_PREV ? PREV : NEXT, false);
	} else if (target >= 0) {
		snprintf(command, sizeof(command), "weap %d", target);
		cmd_execute(command);
	}
}

static void control(int c, bool down)
{
	static bool space;

	held[c] = at(c).down = down;
	if (controls[c].key >= 0)
		press(controls[c].key, down);
	switch (c) {
	case PAD:
		if (!down) {
			memset(pad_way, 0, sizeof(pad_way));
			ways();
		}
		break;
	case USE_C:
		if (down) {
			use_key = use_now == PU_LADDER_DOWN ? DOWN : UP;
			if (pressed[use_key]) {
				again = use_key;
				again_frame = port_situation.frame;
			}
		}
		ways();
		break;
	case WEAPON_C:
		if (down) {
			target = TO_NEXT;
			list_open = false;
			weapon_time = port_ms();
		} else
			take_weapon();
		break;
	case GO_C:
		if (down)
			space = port_situation.skip;
		if (space)
			key(SPACE, down);
		else
			press(LOOK, down);  // any key ends the view; this one does nothing else
		break;
	case MENU_C:
		key(ESCAPE, down);
		break;
	}
}

static bool is_near(const port_control_t &c, int x, int y, float far, float *distance)
{
	float dx = x - c.x, dy = y - c.y, d = sqrtf(dx * dx + dy * dy) / c.r;

	if (c.alpha <= 0.0f || d > far || d >= *distance)
		return false;
	*distance = d;
	return true;
}

// The page for the places: every control can be drawn to another place, and eight buttons change the rest.
enum { SMALLER, BIGGER, FAINTER, STRONGER, MIRROR, ALL, RESET, DONE };
static bool editing;
static const picture_t tool_pictures[8] = {
	{ LINES(small_lines) }, { LINES(big_lines) }, { LINES(glass_lines) }, { LINES(glass_lines) }, { LINES(mirror_lines) }, { LINES(all_lines) }, { LINES(reset_lines) }, { LINES(done_lines) },
};

static int percent(cvar_t *v, int low, int high)
{
	int n = v_atoi(v->get_string());
	return n < low ? low : n > high ? high : n;
}

static bool is_on(cvar_t *v) { return v->get_string()[0] == '1'; }

static void step(cvar_t *v, int by, int low, int high)
{
	char text[16];

	snprintf(text, sizeof(text), "%d", percent(v, low, high) + by);
	v->set(text);
	snprintf(text, sizeof(text), "%d", percent(v, low, high));
	v->set(text);
}

static void tool(int t)
{
	switch (t) {
	case SMALLER: step(&touch_size, -10, 60, 140); break;
	case BIGGER: step(&touch_size, 10, 60, 140); break;
	case FAINTER: step(&touch_alpha, -10, 20, 100); break;
	case STRONGER: step(&touch_alpha, 10, 20, 100); break;
	case MIRROR: touch_mirror.set(is_on(&touch_mirror) ? "0" : "1"); break;
	case ALL: touch_all.set(is_on(&touch_all) ? "0" : "1"); break;
	case RESET:
		touch_size.set(touch_size.def_text);
		touch_alpha.set(touch_alpha.def_text);
		touch_mirror.set(touch_mirror.def_text);
		touch_all.set(touch_all.def_text);
		for (int c = 0; c < CONTROLS; c++)
			touch_at[c].set(touch_at[c].def_text);
		break;
	case DONE:
		editing = false;
		port_touch_reset();
		break;
	}
}

static void drag(int c, int x, int y)
{
	float scale = unit * percent(&touch_size, 60, 140) * 0.01f, dx = (float)(x - area_x), dy = (float)(area_y + area_h - y);
	char text[32];

	if (dx > 0.5f * area_w)
		dx -= area_w;
	if (dy > 0.5f * area_h)
		dy -= area_h;
	if (is_on(&touch_mirror))
		dx = -dx;
	snprintf(text, sizeof(text), "%.3f %.3f", dx / scale, dy / scale);
	touch_at[c].set(text);
}

static void pointer(const port_event_t &p, port_event_type_t type)
{
	port_event_t e;

	memset(&e, 0, sizeof(e));
	e.type = PE_POINTER;
	e.x = p.x;
	e.y = p.y;
	port_handle(e);
	if (type != PE_POINTER) {
		e.type = type;
		port_handle(e);
	}
}

static void finger_down(const port_event_t &p)
{
	float distance = 99.0f;
	int i, c = -1;

	fingers[p.code].what = NOTHING;
	if (editing) {
		for (i = 0; i < 8; i++)
			if (is_near(port_controls[SLOTS + i], p.x, p.y, 1.2f, &distance))
				c = i;
		if (c >= 0) {
			tool(c);
			return;
		}
		for (i = 0; i < CONTROLS; i++)
			if (!held[i] && is_near(at(i), p.x, p.y, 1.2f, &distance))
				c = i;
		if (c < 0)
			return;
		fingers[p.code].what = DRAG;
		fingers[p.code].dx = (int)at(c).x - p.x;
		fingers[p.code].dy = (int)at(c).y - p.y;
		held[c] = true;
	} else if (!inp_game_keys) {
		if (is_near(port_controls[OPEN], p.x, p.y, 1.2f, &distance)) {
			editing = true;
			return;
		}
		for (i = 0; i < PORT_FINGERS; i++)
			if (fingers[i].what == POINTER || fingers[i].what == POINTS)
				return;
		if (click.on)
			return;  // of a finger that is gone already
		fingers[p.code].what = POINTS;
		click.on = true;
		click.lifted = false;
		click.finger = p.code;
		click.frame = port_situation.frame;
		click.time = port_ms();
		click.group = port_situation.group;
		click.place = p;
		pointer(p, PE_POINTER);
		return;
	} else if (port_controls_shown) {
		// A thumb is not exact: the nearest control within a third more than its picture. The pad is wherever the thumb comes down in its half.
		for (i = PAD + 1; i < CONTROLS; i++)
			if (!held[i] && is_near(at(i), p.x, p.y, 1.35f, &distance))
				c = i;
		bool left = 2 * (p.x - area_x) < area_w;
		if (c < 0 && !held[PAD] && at(PAD).alpha > 0.0f && left != is_on(&touch_mirror)) {
			c = PAD;
			at(PAD).x = (float)p.x;
			at(PAD).y = (float)p.y;
			move(p.x, p.y);
		}
		if (c < 0 && !port_situation.skip && port_situation.offer == PO_GO)
			c = GO_C;  // "press any key"
		if (c < 0)
			return;
		fingers[p.code].what = CONTROL;
		weapon_x = c == WEAPON_C ? p.x : weapon_x;
		weapon_y = c == WEAPON_C ? p.y : weapon_y;
		control(c, true);
	}
	fingers[p.code].control = c;
}

static void click_frame()
{
	if (!click.on || (port_situation.frame - click.frame < 3 && port_ms() - click.time < 500))  // the time: should the game stand still
		return;
	click.on = false;
	bool opened = port_situation.group && port_situation.group != click.group;
	if (!click.lifted)
		fingers[click.finger].what = opened ? NOTHING : POINTER;
	if (opened)
		return;
	pointer(click.place, PE_BUTTON_DOWN);
	if (click.lifted)
		pointer(click.place, PE_BUTTON_UP);
}

static void finger_move(const port_event_t &p)
{
	int c = fingers[p.code].control;

	switch (fingers[p.code].what) {
	case POINTER:
		pointer(p, PE_POINTER);
		break;
	case POINTS:
		break;  // the click is for the place that was touched
	case DRAG:
		drag(c, p.x + fingers[p.code].dx, p.y + fingers[p.code].dy);
		break;
	case CONTROL:
		if (c == PAD)
			move(p.x, p.y);
		else if (c == WEAPON_C)
			choose(p.x, p.y);
		else if (c == JUMP_C || c == KICK_C) {  // the thumb slides from one to the other
			int other = JUMP_C + KICK_C - c;
			float d = 99.0f;
			is_near(at(c), p.x, p.y, 99.0f, &d);
			if (!held[other] && is_near(at(other), p.x, p.y, 1.1f, &d)) {
				control(c, false);
				control(other, true);
				fingers[p.code].control = other;
			}
		}
		break;
	}
}

void port_touch(const port_event_t &p)
{
	if (p.type == PE_FINGER_DOWN)
		finger_down(p);
	else if (p.type == PE_FINGER_MOVE)
		finger_move(p);
	else {
		if (fingers[p.code].what == POINTER)
			pointer(p, PE_BUTTON_UP);
		if (fingers[p.code].what == POINTS)
			click.lifted = true;
		if (fingers[p.code].what == CONTROL)
			control(fingers[p.code].control, false);
		if (fingers[p.code].what == DRAG)
			held[fingers[p.code].control] = false;
		fingers[p.code].what = NOTHING;
	}
}

// The app went to the background: the fingers are gone, and the engine has released all keys itself (inp_set_active).
void port_touch_reset()
{
	memset(fingers, 0, sizeof(fingers));
	click.on = false;
	memset(pressed, 0, sizeof(pressed));
	memset(held, 0, sizeof(held));
	memset(pad_way, 0, sizeof(pad_way));
	again = -1;
}

static void place(int c, float scale)
{
	port_control_t &d = at(c);
	float x = 0.0f, y = 0.0f;

	sscanf(touch_at[c].get_string(), "%f %f", &x, &y);
	d.r = controls[c].r * unit * scale;
	if (is_on(&touch_mirror))
		x = -x;
	x = x * unit * scale + (x < 0.0f ? area_x + area_w : area_x);
	y = (y < 0.0f ? area_y : area_y + area_h) - y * unit * scale;
	d.x = v_clamp(x, area_x + d.r, area_x + area_w - d.r);
	d.y = v_clamp(y, area_y + d.r, area_y + area_h - d.r);
}

static void picture(port_control_t &c, const picture_t &p)
{
	c.lines = p.lines;
	c.line_count = p.count;
}

static void button(int i, float x, float y, float r, const picture_t &p, bool down, float alpha)
{
	port_control_t &c = port_controls[i];

	c.x = x;
	c.y = y;
	c.r = r;
	c.down = down;
	c.alpha = alpha;
	picture(c, p);
}

void port_touch_frame()
{
	static bool registered;
	int c;

	if (!registered) {
		registered = true;
		cvar_register_variable(&touch_size, false);
		cvar_register_variable(&touch_alpha, false);
		cvar_register_variable(&touch_mirror, false);
		cvar_register_variable(&touch_all, false);
		for (c = 0; c < CONTROLS; c++)
			cvar_register_variable(&touch_at[c], false);
	}
	if (again >= 0 && (again_frame != port_situation.frame || !held[USE_C])) {
		again = -1;
		ways();
	}
	click_frame();
	bool wanted = port_wants_controls(), game = inp_game_keys || port_touch_draw, menu = !inp_game_keys && port_situation.menu;
	if (editing && !(wanted && menu)) {
		editing = false;
		port_touch_reset();
	}
	port_controls_shown = wanted && (game || menu);
	for (c = 0; c < PORT_CONTROLS; c++)
		port_controls[c].alpha = port_controls[c].shade = 0.0f;
	if (!port_controls_shown) {
		memset(last_time, 0, sizeof(last_time));
		return;
	}
	port_finger_area(&area_x, &area_y, &area_w, &area_h);
	unit = area_h < area_w ? area_h : area_w;
	unsigned int now = port_ms();
	float scale = percent(&touch_size, 60, 140) * 0.01f, alpha = percent(&touch_alpha, 20, 100) * 0.01f;
	const port_situation_t &s = port_situation;

	offer_now = s.offer | (is_on(&touch_all) && s.offer & PO_PAD ? PO_JUMP | PO_FIRE | PO_KICK | PO_USE | PO_BOMB | PO_WEAPON | PO_LOOK | PO_MENU : 0);
	if (s.offer & PO_USE && !held[USE_C])
		use_now = s.use;
	else if (!(s.offer & PO_USE) && offer_now & PO_USE)
		use_now = PU_HAND;
	for (c = 0; c < CONTROLS; c++) {
		port_control_t &d = at(c);
		if (c != PAD || !held[PAD])
			place(c, scale);
		d.r = controls[c].r * unit * scale;
		d.down = held[c];
		picture(d, controls[c].picture);
		offered[c] = (offer_now & controls[c].offer) != 0;
		if (editing) {
			d.alpha = alpha;
		} else if (game) {
			// It is there at once and goes late, so that it does not flicker at the edge of an area; one that a finger holds stays.
			if (offered[c] || held[c])
				last_time[c] = now ? now : 1;
			unsigned int gone = now - last_time[c];
			d.alpha = !last_time[c] || gone >= STAY_MS + FADE_MS ? 0.0f : gone <= STAY_MS ? alpha : alpha * (STAY_MS + FADE_MS - gone) / FADE_MS;
		} else
			last_time[c] = 0;
	}
	picture(at(USE_C), use_pictures[editing ? PU_HAND : use_now]);
	picture(at(WEAPON_C), weapon_pictures[s.weapon & 7]);
	if (s.jetpack && !editing)
		picture(at(JUMP_C), drop);
	if (!s.skip && !editing)
		picture(at(GO_C), go);
	if (editing) {
		port_control_t &ground = port_controls[GROUND];
		ground.x = area_x + 0.5f * area_w;
		ground.y = area_y + 0.5f * area_h;
		ground.r = (float)(area_w + area_h);
		ground.line_count = 0;
		ground.alpha = 1.0f;
		ground.shade = 0.8f;
		for (int t = 0; t < 8; t++)
			button(SLOTS + t, ground.x + (t % 4 - 1.5f) * 0.17f * unit, area_y + (0.15f + t / 4 * 0.17f) * unit, 0.07f * unit, tool_pictures[t],
				(t == MIRROR && is_on(&touch_mirror)) || (t == ALL && is_on(&touch_all)), t == FAINTER ? 0.35f : 1.0f);
	} else if (!game) {
		button(OPEN, area_x + area_w - 0.08f * unit, area_y + 0.08f * unit, 0.055f * unit, places, false, alpha);
	} else if (held[PAD]) {
		port_control_t &knob = port_controls[KNOB];
		knob.line_count = 0;
		knob.down = true;
		knob.alpha = alpha;
	}
	if (held[WEAPON_C] && !editing) {
		if (now - weapon_time > LIST_MS && !list_open) {
			list_open = true;
			target = -1;
		}
		place_list();
		if (list_open)
			at(LOOK_C).alpha = 0.0f;  // the list lies over it
		for (int i = 0; i < 8 && list_open; i++)
			if (s.weapons >> i & 1) {
				port_controls[SLOTS + i].alpha = 1.0f;
				port_controls[SLOTS + i].down = i == target;
				picture(port_controls[SLOTS + i], weapon_pictures[i]);
			}
	}
}

// Tests: the state of the player and his weapon, the controls that are there (a dash before one that is only fading), those that are held, and the impulses that they drive
void port_touch_state(char *text, int size)
{
	int c, n = snprintf(text, size, "%d/%d%s:", port_situation.state, port_situation.weapon, editing ? " places" : port_controls[OPEN].alpha > 0.0f ? " menu" : "");

	for (c = 0; c < CONTROLS && port_controls_shown; c++)
		if (at(c).alpha > 0.0f)
			n += snprintf(text + n, size - n, offered[c] || editing ? " %s" : " -%s", controls[c].name);
	for (c = 0; c < 8 && list_open && held[WEAPON_C]; c++)
		if (port_controls[SLOTS + c].alpha > 0.0f)
			n += snprintf(text + n, size - n, " %d", c);
	n += snprintf(text + n, size - n, " |");
	for (c = 0; c < CONTROLS; c++)
		if (held[c])
			n += snprintf(text + n, size - n, " %s", controls[c].name);
	n += snprintf(text + n, size - n, " |");
	for (c = 0; c < KEYS; c++)
		if (pressed[c])
			n += snprintf(text + n, size - n, " %s", impulse_names[c]);
}
