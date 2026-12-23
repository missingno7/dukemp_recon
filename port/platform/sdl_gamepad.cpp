// Gamepads on SDL3. See port.h.
#include <SDL3/SDL.h>
#include "port.h"

static SDL_Gamepad *pads[PORT_PADS];
static int pad_count;
static SDL_JoystickID virtual_id;

// Opens the new ones and closes those that are gone; sdl_window.cpp calls it for the events of SDL.
void pads_changed()
{
	int n = 0, k = 0;
	for (int i = 0; i < pad_count; i++) {
		if (SDL_GamepadConnected(pads[i]))
			pads[k++] = pads[i];
		else
			SDL_CloseGamepad(pads[i]);
	}
	pad_count = k;
	SDL_JoystickID *ids = SDL_GetGamepads(&n);
	for (int i = 0; i < n && pad_count < PORT_PADS; i++)
		if (!SDL_GetGamepadFromID(ids[i]) && (!virtual_id || ids[i] == virtual_id) && (pads[pad_count] = SDL_OpenGamepad(ids[i])))
			pad_count++;
	SDL_free(ids);
}

int port_pads_count() { return pad_count; }

void port_pads_open()
{
	port_pads_close();
	if (SDL_getenv("DUKEMP_TEST_PAD"))
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");  // the window of a test is hidden
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
		return;
	if (SDL_getenv("DUKEMP_TEST_PAD")) {  // tests: a gamepad that port_pad_test moves
		SDL_VirtualJoystickDesc d;
		SDL_INIT_INTERFACE(&d);
		d.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		d.naxes = SDL_GAMEPAD_AXIS_COUNT;
		d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		d.name = "Test gamepad";
		virtual_id = SDL_AttachVirtualJoystick(&d);
	}
	pads_changed();
}

void port_pads_close()
{
	if (virtual_id)
		SDL_DetachVirtualJoystick(virtual_id);
	virtual_id = 0;
	while (pad_count)
		SDL_CloseGamepad(pads[--pad_count]);
	if (SDL_WasInit(SDL_INIT_GAMEPAD))
		SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

const char *port_pad_name(int i)
{
	const char *name = SDL_GetGamepadName(pads[i]);
	return name ? name : "Gamepad";
}

void port_pad_read(int i, port_pad_t *p)
{
	static const SDL_GamepadButton order[] = { SDL_GAMEPAD_BUTTON_SOUTH, SDL_GAMEPAD_BUTTON_EAST, SDL_GAMEPAD_BUTTON_WEST, SDL_GAMEPAD_BUTTON_NORTH,
		SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, SDL_GAMEPAD_BUTTON_BACK, SDL_GAMEPAD_BUTTON_START,
		SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK };
	SDL_zerop(p);
	if (i >= pad_count)
		return;
	SDL_Gamepad *g = pads[i];
	SDL_UpdateGamepads();
	for (int b = 0; b < (int)SDL_arraysize(order); b++)
		p->buttons |= SDL_GetGamepadButton(g, order[b]) << b;
	p->x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
	p->y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
	p->rx = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX) / 32767.0f;
	p->ry = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY) / 32767.0f;
	p->z = (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) - SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER)) / 32767.0f;
	p->right = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
	p->down = SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN) - SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP);
}

bool port_pad_can_rumble(int i) { return SDL_GetBooleanProperty(SDL_GetGamepadProperties(pads[i]), SDL_PROP_GAMEPAD_CAP_RUMBLE_BOOLEAN, false); }

void port_pad_rumble(int i, float strength)
{
	Uint16 s = (Uint16)(SDL_clamp(strength, 0.0f, 1.0f) * 65535.0f);
	SDL_RumbleGamepad(pads[i], s, s, s ? 60000 : 0);
}

void port_pad_test(float x, float y, int buttons)
{
	if (!virtual_id || !pad_count)
		return;
	SDL_Joystick *j = SDL_GetGamepadJoystick(pads[0]);
	SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)(x * 32767));
	SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)(y * 32767));
	for (int b = 0; b < 4; b++)
		SDL_SetJoystickVirtualButton(j, b, (buttons >> b) & 1);
}
