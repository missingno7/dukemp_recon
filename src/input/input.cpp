// input.dll: DirectInput 8 device for mouse, keyboard and joysticks.
// Virtual names come from the inp_device_t vtable of the engine; private names and the event layout are ours.
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <string.h>
#include <math.h>
#include "plugins/plugin.h"
#include "plugins/inp_device.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"

enum {  // inp_event_t::type
	IE_KEY_UP, IE_KEY_DOWN,
	IE_BUTTON_UP, IE_BUTTON_DOWN,
	IE_MOUSE_MOVE = 5,
	IE_JOY_BUTTON_DOWN = 8, IE_JOY_BUTTON_UP,
	IE_JOY_MOVE
};

enum {  // inp_event_t::key.flags
	IK_LSHIFT = 1, IK_RSHIFT = 2, IK_LALT = 4, IK_RALT = 8, IK_LCTRL = 0x10, IK_RCTRL = 0x20
};

struct inp_event_t {  // size 0x34
	int type;                // 0x0
	union {
		struct {
			int flags;           // 0x4
			unsigned int code;   // 0x8
			int unk_c;           // 0xc
			char text[2];        // 0x10
		} key;
		struct {
			int unk_4;           // 0x4
			int button;          // 0x8
			int device;          // 0xc
		} button;
		struct {
			int unk_4;           // 0x4
			float x, y;          // 0x8
		} mouse;
		struct {
			int unk_4;           // 0x4
			float x, y, z;       // 0x8
			float rx, ry, rz;    // 0x14
			float slider[2];     // 0x20
			int pov;             // 0x28
			int button;          // 0x2c
			int device;          // 0x30
		} joy;
	};
};

struct hw_context_t {  // size 8 or more
	HINSTANCE instance;      // 0x0
	HWND window;             // 0x4
};

extern "C" {
extern void (*inp_event)(inp_event_t *event);
extern hw_context_t *(*hw_get_context)();
extern void (*hw_device_insert)(hw_device_t *device);
extern void (*hw_device_remove)(hw_device_t *device);
extern void (*sys_version)(int *major, int *platform, int *minor);
extern void *(*cvar_get)(const char *name);
}

#define MAX_JOYS 10

struct joy_t {  // size 0x2dc
	LPDIRECTINPUTDEVICE8 device;    // 0x0
	char name[128];                 // 0x4
	DIDEVCAPS caps;                 // 0x84
	DWORD ff_axes;                  // 0xb0
	LPDIRECTINPUTEFFECT effect;     // 0xb4
	DIJOYSTATE2 state;              // 0xb8
	DIJOYSTATE2 center;             // 0x1c8
	bool ff_ready;                  // 0x2d8
};

static HINSTANCE dll_instance;
static vprocess_t *input_guard;
static int joy_count;
static joy_t joys[MAX_JOYS];
static bool lshift, rshift, lctrl, rctrl, lalt, ralt;
static LPDIRECTINPUT8 dinput;
static LPDIRECTINPUTDEVICE8 mouse;
static LPDIRECTINPUTDEVICE8 keyboard;

static const char key_lower[128] = {
	0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 14, 15,
	'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', 28, 0, 'a', 's',
	'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v',
	'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};
static const char key_upper[128] = {
	0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 14, 15,
	'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', 28, 0, 'A', 'S',
	'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C', 'V',
	'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' '
};

class dinput_device_t : public inp_device_t {  // size 0x1f8
public:
	float mouse_x;           // 0x14
	float mouse_y;           // 0x18
	int unk_1c;              // 0x1c
	int unk_20[8];           // 0x20
	int unk_40[8];           // 0x40
	int joy_x[MAX_JOYS];     // 0x60
	int joy_y[MAX_JOYS];     // 0x88
	int joy_z[MAX_JOYS];     // 0xb0
	int joy_rx[MAX_JOYS];    // 0xd8
	int joy_ry[MAX_JOYS];    // 0x100
	int joy_rz[MAX_JOYS];    // 0x128
	int joy_slider0[MAX_JOYS];   // 0x150
	int joy_slider1[MAX_JOYS];   // 0x178
	int joy_pov[MAX_JOYS];   // 0x1a0
	int unk_1c8[11];         // 0x1c8
	bool active;             // 0x1f4
	bool keyboard_acquired;  // 0x1f5
	bool mouse_acquired;     // 0x1f6

	dinput_device_t();
	virtual ~dinput_device_t();
	virtual bool detect();
	virtual bool init();
	virtual void shutdown();
	virtual void suspend();
	virtual void revive();
	virtual void set_active(bool on);
	virtual void process_input();
	virtual void change_force(int joy, int x, int y);
	virtual bool stop_force(int joy);
	virtual bool start_force(int joy);
	virtual bool joy_get_name(int joy, char *name, int size);
	virtual int joy_get_count();
	virtual bool joy_force_cap(int joy);

	bool mouse_init(hw_context_t *context);
	void mouse_close();
	bool mouse_set_buffer();
	bool mouse_acquire();
	bool mouse_unacquire();
	bool mouse_process();
	bool keyboard_init(hw_context_t *context);
	void keyboard_close();
	bool keyboard_set_buffer();
	bool keyboard_acquire();
	bool keyboard_unacquire();
	bool keyboard_process();
	bool joy_init(hw_context_t *context);
	void joy_close();
	bool joy_acquire(int joy);
	bool joy_unacquire(int joy);
	bool joy_set_buffer(int joy);
	bool joy_process();
	bool joy_create_effect(int joy);
};

static dinput_device_t *input_device;

class input_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	input_proc_t(void *handle);
	virtual void dll_finish();
};

input_proc_t::input_proc_t(void *handle) : dlguard_proc_t(handle)
{
}

void input_proc_t::dll_finish()
{
	hw_device_remove(input_device);
	delete input_device;
}

dinput_device_t::dinput_device_t()
{
	int i;
	joy_count = 0;
	dinput = 0;
	mouse = 0;
	keyboard = 0;
	for (i = 0; i < 8; i++) {
		unk_20[i] = 0;
		unk_40[i] = 0;
	}
	active = false;
	keyboard_acquired = false;
	mouse_acquired = false;
	for (i = 0; i < MAX_JOYS; i++) {
		memset(&joys[i].state, 0, sizeof(joys[i].state));
		memset(&joys[i].center, 0, sizeof(joys[i].center));
	}
	ref_name = "dinput";
	for (i = 0; i < MAX_JOYS; i++) {
		joy_x[i] = joy_y[i] = joy_z[i] = 0;
		joy_rx[i] = joy_ry[i] = joy_rz[i] = 0;
		joy_slider0[i] = joy_slider1[i] = 0;
		joy_pov[i] = 10;
	}
}

dinput_device_t::~dinput_device_t()
{
}

void dinput_device_t::process_input()
{
	if (active) {
		if (keyboard)
			keyboard_process();
		if (mouse)
			mouse_process();
		joy_process();
	}
}

bool dinput_device_t::mouse_init(hw_context_t *context)
{
	if (FAILED(dinput->CreateDevice(GUID_SysMouse, &mouse, 0)))
		error("<inp> cannot create mouse input device");
	if (FAILED(mouse->SetDataFormat(&c_dfDIMouse)))
		error("<inp> cannot set mouse data format");
	if (FAILED(mouse->SetCooperativeLevel(context->window, DISCL_EXCLUSIVE | DISCL_FOREGROUND))) {
		warning("<inp> cannot set mouse cooperative level");
		return false;
	}
	if (!mouse_set_buffer())
		return false;
	mouse_acquire();
	return true;
}

void dinput_device_t::mouse_close()
{
	mouse_unacquire();
	if (mouse) {
		mouse->Unacquire();
		mouse->Release();
		mouse = 0;
	}
}

bool dinput_device_t::mouse_set_buffer()
{
	DIPROPDWORD prop;
	prop.diph.dwSize = sizeof(DIPROPDWORD);
	prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	prop.diph.dwObj = 0;
	prop.diph.dwHow = DIPH_DEVICE;
	prop.dwData = 128;
	if (FAILED(mouse->SetProperty(DIPROP_BUFFERSIZE, &prop.diph))) {
		error("<inp> can set mouse buffered input");
		return false;
	}
	return true;
}

bool dinput_device_t::mouse_acquire()
{
	if (FAILED(mouse->Acquire()))
		return false;
	mouse_acquired = true;
	return true;
}

bool dinput_device_t::mouse_unacquire()
{
	if (FAILED(mouse->Unacquire()))
		return false;
	mouse_acquired = false;
	return true;
}

bool dinput_device_t::mouse_process()
{
	bool moved_x = false;
	bool moved_y = false;
	DWORD count = 128;
	DIDEVICEOBJECTDATA data[128];
	memset(data, 0, sizeof(data));
	mouse_x = 0.0f;
	mouse_y = 0.0f;
	HRESULT hr = mouse->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), data, &count, 0);
	if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
		mouse_acquire();
		count = 128;
		hr = mouse->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), data, &count, 0);
	}
	if (FAILED(hr))
		return false;
	for (DWORD i = 0; i < count; i++) {
		inp_event_t event;
		switch (data[i].dwOfs) {
		case DIMOFS_X:
			mouse_x += (float)(int)data[i].dwData;
			moved_x = true;
			break;
		case DIMOFS_Y:
			mouse_y += (float)(int)data[i].dwData;
			moved_y = true;
			break;
		case DIMOFS_BUTTON0:
			event.type = ((data[i].dwData & 0x80) >> 7) | IE_BUTTON_UP;
			event.button.button = 0;
			event.button.device = 0;
			inp_event(&event);
			break;
		case DIMOFS_BUTTON1:
			event.type = ((data[i].dwData & 0x80) >> 7) | IE_BUTTON_UP;
			event.button.button = 2;
			event.button.device = 0;
			inp_event(&event);
			break;
		case DIMOFS_BUTTON2:
			event.type = ((data[i].dwData & 0x80) >> 7) | IE_BUTTON_UP;
			event.button.button = 1;
			event.button.device = 0;
			inp_event(&event);
			break;
		}
		if (moved_x || moved_y) {
			event.type = IE_MOUSE_MOVE;
			event.mouse.x = mouse_x;
			event.mouse.y = mouse_y;
			inp_event(&event);
		}
	}
	return true;
}

bool dinput_device_t::keyboard_init(hw_context_t *context)
{
	if (FAILED(dinput->CreateDevice(GUID_SysKeyboard, &keyboard, 0))) {
		error("<inp> cannot create keyboard input device");
		return false;
	}
	if (FAILED(keyboard->SetDataFormat(&c_dfDIKeyboard))) {
		error("<inp> cannot set keyboard data format");
		return false;
	}
	if (FAILED(keyboard->SetCooperativeLevel(context->window, DISCL_NONEXCLUSIVE | DISCL_FOREGROUND | DISCL_NOWINKEY))) {
		warning("<inp> cannot set keyboard cooperative level");
		return false;
	}
	if (!keyboard_set_buffer())
		return false;
	keyboard_acquire();
	return true;
}

void dinput_device_t::keyboard_close()
{
	keyboard_unacquire();
	if (keyboard) {
		keyboard->Unacquire();
		keyboard->Release();
		keyboard = 0;
	}
}

bool dinput_device_t::keyboard_set_buffer()
{
	DIPROPDWORD prop;
	prop.diph.dwSize = sizeof(DIPROPDWORD);
	prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	prop.diph.dwObj = 0;
	prop.diph.dwHow = DIPH_DEVICE;
	prop.dwData = 20;
	if (FAILED(keyboard->SetProperty(DIPROP_BUFFERSIZE, &prop.diph))) {
		error("<inp> can set keyboard buffered input");
		return false;
	}
	return true;
}

bool dinput_device_t::keyboard_acquire()
{
	if (FAILED(keyboard->Acquire()))
		return false;
	keyboard_acquired = true;
	return true;
}

bool dinput_device_t::keyboard_unacquire()
{
	if (FAILED(keyboard->Unacquire()))
		return false;
	keyboard_acquired = false;
	return true;
}

bool dinput_device_t::keyboard_process()
{
	DWORD count = 20;
	DIDEVICEOBJECTDATA data[20];
	HRESULT hr = keyboard->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), data, &count, 0);
	if (FAILED(hr)) {
		if (hr != DIERR_INPUTLOST && hr != DIERR_NOTACQUIRED)
			return false;
		if (!keyboard_acquire())
			return false;
		count = 20;
		hr = keyboard->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), data, &count, 0);
		if (FAILED(hr))
			return false;
	}
	for (DWORD i = 0; i < count; i++) {
		inp_event_t event;
		bool down = (data[i].dwData >> 7) & 1;
		event.type = (data[i].dwData >> 7) & 1;
		event.key.flags = 0;
		event.key.code = data[i].dwOfs;
		event.key.unk_c = data[i].dwOfs & 0x80;
		if (data[i].dwOfs == DIK_LSHIFT)
			lshift = down;
		else if (data[i].dwOfs == DIK_RSHIFT)
			rshift = down;
		else if (data[i].dwOfs == DIK_LCONTROL)
			lctrl = down;
		else if (data[i].dwOfs == DIK_RCONTROL)
			rctrl = down;
		else if (data[i].dwOfs == DIK_LMENU)
			lalt = down;
		else if (data[i].dwOfs == DIK_RMENU)
			ralt = down;
		switch (data[i].dwOfs) {
		case DIK_ESCAPE: event.key.code = DIK_ESCAPE; break;
		case DIK_1: event.key.code = DIK_1; break;
		case DIK_2: event.key.code = DIK_2; break;
		case DIK_3: event.key.code = DIK_3; break;
		case DIK_4: event.key.code = DIK_4; break;
		case DIK_5: event.key.code = DIK_5; break;
		case DIK_6: event.key.code = DIK_6; break;
		case DIK_7: event.key.code = DIK_7; break;
		case DIK_8: event.key.code = DIK_8; break;
		case DIK_9: event.key.code = DIK_9; break;
		case DIK_0: event.key.code = DIK_0; break;
		case DIK_MINUS: event.key.code = DIK_MINUS; break;
		case DIK_EQUALS: event.key.code = DIK_EQUALS; break;
		case DIK_BACK: event.key.code = DIK_BACK; break;
		case DIK_TAB: event.key.code = DIK_TAB; break;
		case DIK_Q: event.key.code = DIK_Q; break;
		case DIK_W: event.key.code = DIK_W; break;
		case DIK_E: event.key.code = DIK_E; break;
		case DIK_R: event.key.code = DIK_R; break;
		case DIK_T: event.key.code = DIK_T; break;
		case DIK_Y: event.key.code = DIK_Y; break;
		case DIK_U: event.key.code = DIK_U; break;
		case DIK_I: event.key.code = DIK_I; break;
		case DIK_O: event.key.code = DIK_O; break;
		case DIK_P: event.key.code = DIK_P; break;
		case DIK_LBRACKET: event.key.code = DIK_LBRACKET; break;
		case DIK_RBRACKET: event.key.code = DIK_RBRACKET; break;
		case DIK_RETURN: event.key.code = DIK_RETURN; break;
		case DIK_LCONTROL: event.key.code = DIK_LCONTROL; break;
		case DIK_A: event.key.code = DIK_A; break;
		case DIK_S: event.key.code = DIK_S; break;
		case DIK_D: event.key.code = DIK_D; break;
		case DIK_F: event.key.code = DIK_F; break;
		case DIK_G: event.key.code = DIK_G; break;
		case DIK_H: event.key.code = DIK_H; break;
		case DIK_J: event.key.code = DIK_J; break;
		case DIK_K: event.key.code = DIK_K; break;
		case DIK_L: event.key.code = DIK_L; break;
		case DIK_SEMICOLON: event.key.code = DIK_SEMICOLON; break;
		case DIK_APOSTROPHE: event.key.code = DIK_APOSTROPHE; break;
		case DIK_GRAVE: event.key.code = DIK_GRAVE; break;
		case DIK_LSHIFT: event.key.code = DIK_LSHIFT; break;
		case DIK_BACKSLASH: event.key.code = DIK_BACKSLASH; break;
		case DIK_Z: event.key.code = DIK_Z; break;
		case DIK_X: event.key.code = DIK_X; break;
		case DIK_C: event.key.code = DIK_C; break;
		case DIK_V: event.key.code = DIK_V; break;
		case DIK_B: event.key.code = DIK_B; break;
		case DIK_N: event.key.code = DIK_N; break;
		case DIK_M: event.key.code = DIK_M; break;
		case DIK_COMMA: event.key.code = DIK_COMMA; break;
		case DIK_PERIOD: event.key.code = DIK_PERIOD; break;
		case DIK_SLASH: event.key.code = DIK_SLASH; break;
		case DIK_RSHIFT: event.key.code = DIK_RSHIFT; break;
		case DIK_MULTIPLY: event.key.code = DIK_MULTIPLY; break;
		case DIK_LMENU: event.key.code = DIK_LMENU; break;
		case DIK_SPACE: event.key.code = DIK_SPACE; break;
		case DIK_CAPITAL: event.key.code = DIK_CAPITAL; break;
		case DIK_F1: event.key.code = DIK_F1; break;
		case DIK_F2: event.key.code = DIK_F2; break;
		case DIK_F3: event.key.code = DIK_F3; break;
		case DIK_F4: event.key.code = DIK_F4; break;
		case DIK_F5: event.key.code = DIK_F5; break;
		case DIK_F6: event.key.code = DIK_F6; break;
		case DIK_F7: event.key.code = DIK_F7; break;
		case DIK_F8: event.key.code = DIK_F8; break;
		case DIK_F9: event.key.code = DIK_F9; break;
		case DIK_F10: event.key.code = DIK_F10; break;
		case DIK_NUMLOCK: event.key.code = 0xc5; break;  // Pause and Num Lock are exchanged
		case DIK_SCROLL: event.key.code = DIK_SCROLL; break;
		case DIK_NUMPAD7: event.key.code = DIK_NUMPAD7; break;
		case DIK_NUMPAD8: event.key.code = DIK_NUMPAD8; break;
		case DIK_NUMPAD9: event.key.code = DIK_NUMPAD9; break;
		case DIK_SUBTRACT: event.key.code = DIK_SUBTRACT; break;
		case DIK_NUMPAD4: event.key.code = DIK_NUMPAD4; break;
		case DIK_NUMPAD5: event.key.code = DIK_NUMPAD5; break;
		case DIK_NUMPAD6: event.key.code = DIK_NUMPAD6; break;
		case DIK_ADD: event.key.code = DIK_ADD; break;
		case DIK_NUMPAD1: event.key.code = DIK_NUMPAD1; break;
		case DIK_NUMPAD2: event.key.code = DIK_NUMPAD2; break;
		case DIK_NUMPAD3: event.key.code = DIK_NUMPAD3; break;
		case DIK_NUMPAD0: event.key.code = DIK_NUMPAD0; break;
		case DIK_DECIMAL: event.key.code = DIK_DECIMAL; break;
		case DIK_F11: event.key.code = DIK_F11; break;
		case DIK_F12: event.key.code = DIK_F12; break;
		case DIK_NUMPADENTER: event.key.code = DIK_NUMPADENTER; break;
		case DIK_RCONTROL: event.key.code = DIK_RCONTROL; break;
		case DIK_DIVIDE: event.key.code = DIK_DIVIDE; break;
		case DIK_SYSRQ: event.key.code = 0x54; break;
		case DIK_RMENU: event.key.code = DIK_RMENU; break;
		case DIK_HOME: event.key.code = DIK_HOME; break;
		case DIK_UP: event.key.code = DIK_UP; break;
		case DIK_PRIOR: event.key.code = DIK_PRIOR; break;
		case DIK_LEFT: event.key.code = DIK_LEFT; break;
		case DIK_RIGHT: event.key.code = DIK_RIGHT; break;
		case DIK_END: event.key.code = DIK_END; break;
		case DIK_DOWN: event.key.code = DIK_DOWN; break;
		case DIK_NEXT: event.key.code = DIK_NEXT; break;
		case DIK_INSERT: event.key.code = DIK_INSERT; break;
		case DIK_DELETE: event.key.code = DIK_DELETE; break;
		case DIK_PAUSE: event.key.code = 0x45; break;
		}
		if (lshift)
			event.key.flags |= IK_LSHIFT;
		if (rshift)
			event.key.flags |= IK_RSHIFT;
		if (lctrl)
			event.key.flags |= IK_LCTRL;
		if (rctrl)
			event.key.flags |= IK_RCTRL;
		if (lalt)
			event.key.flags |= IK_LALT;
		if (ralt)
			event.key.flags |= IK_RALT;
		if (event.key.code < 128) {
			if (!lshift && !rshift) {
				event.key.text[0] = key_lower[event.key.code];
				event.key.text[1] = 0;
			} else {
				event.key.text[0] = key_upper[event.key.code];
				event.key.text[1] = 0;
			}
		} else {
			event.key.text[0] = 0;
		}
		inp_event(&event);
	}
	return true;
}

bool dinput_device_t::joy_get_name(int joy, char *name, int size)
{
	if (joy >= joy_count)
		return false;
	v_strncpy(name, joys[joy].name, size);
	return true;
}

static BOOL CALLBACK joy_enum_axis(LPCDIDEVICEOBJECTINSTANCE object, void *user);
static BOOL CALLBACK joy_enum(LPCDIDEVICEINSTANCE instance, void *user);

bool dinput_device_t::joy_init(hw_context_t *context)
{
	joy_count = 0;
	dinput->EnumDevices(DI8DEVCLASS_GAMECTRL, joy_enum, 0, DIEDFL_ATTACHEDONLY);
	for (int i = 0; i < joy_count; i++) {
		if (joys[i].device) {
			if (FAILED(joys[i].device->SetDataFormat(&c_dfDIJoystick2)))
				error("<inp> unable to set data format");
			if (FAILED(joys[i].device->SetCooperativeLevel(context->window, DISCL_EXCLUSIVE | DISCL_FOREGROUND)))
				error("<inp> unable to set joy coop level");
			if (!joy_set_buffer(i))
				error("<inp> unable to set joy buffered mode");
			DIPROPDWORD prop;
			prop.diph.dwSize = sizeof(DIPROPDWORD);
			prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
			prop.diph.dwObj = 0;
			prop.diph.dwHow = DIPH_DEVICE;
			prop.dwData = DIPROPAUTOCENTER_OFF;
			joys[i].device->SetProperty(DIPROP_AUTOCENTER, &prop.diph);
			prop.dwData = 800;
			if (FAILED(joys[i].device->SetProperty(DIPROP_DEADZONE, &prop.diph)))
				error("<inp> error setting deadzone");
			joy_acquire(i);
			if (FAILED(joys[i].device->Poll()))
				error("<inp> failed to poll device");
			joys[i].device->GetDeviceState(sizeof(DIJOYSTATE2), &joys[i].center);
			joys[i].ff_axes = 0;
			joys[i].device->EnumObjects(joy_enum_axis, &joys[i], DIDFT_AXIS);
			joys[i].ff_ready = false;
			if (joys[i].caps.dwFFDriverVersion)
				joy_create_effect(i);
		}
	}
	return true;
}

static BOOL CALLBACK joy_enum(LPCDIDEVICEINSTANCE instance, void *user)
{
	if (FAILED(dinput->CreateDevice(instance->guidInstance, &joys[joy_count].device, 0)))
		return DIENUM_CONTINUE;
	v_strncpy(joys[joy_count].name, instance->tszProductName, sizeof(joys[joy_count].name));
	message("<inp> found JoyStick/GamePad device - %s", joys[joy_count].name);
	joys[joy_count].caps.dwSize = sizeof(DIDEVCAPS);
	joys[joy_count].device->GetCapabilities(&joys[joy_count].caps);
	if (joys[joy_count].caps.dwButtons > 32)
		joys[joy_count].caps.dwButtons = 32;
	if (joy_count < MAX_JOYS - 1)
		joy_count++;
	return DIENUM_CONTINUE;
}

void dinput_device_t::joy_close()
{
	for (int i = 0; i < joy_count; i++) {
		if (joys[i].device)
			joys[i].device->Unacquire();
		if (joys[i].effect) {
			joys[i].effect->Release();
			joys[i].effect = 0;
		}
		if (joys[i].device) {
			joys[i].device->Unacquire();
			joys[i].device->Release();
			joys[i].device = 0;
		}
	}
}

bool dinput_device_t::joy_acquire(int joy)
{
	if (!joys[joy].device)
		return false;
	return FAILED(joys[joy].device->Acquire()) ? false : true;
}

bool dinput_device_t::joy_unacquire(int joy)
{
	if (!joys[joy].device)
		return false;
	return FAILED(joys[joy].device->Unacquire()) ? false : true;
}

bool dinput_device_t::joy_set_buffer(int joy)
{
	DIPROPDWORD prop;
	prop.diph.dwSize = sizeof(DIPROPDWORD);
	prop.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	prop.diph.dwObj = 0;
	prop.diph.dwHow = DIPH_DEVICE;
	prop.dwData = 1024;
	if (FAILED(joys[joy].device->SetProperty(DIPROP_BUFFERSIZE, &prop.diph))) {
		error("<inp> can't set joystick buffered input");
		return false;
	}
	return true;
}

bool dinput_device_t::joy_process()
{
	DIDEVICEOBJECTDATA data[1024];
	memset(data, 0, sizeof(data));
	for (int i = 0; i < joy_count; i++) {
		if (joys[i].device) {
			if (FAILED(joys[i].device->Poll()))
				joy_acquire(i);
			DWORD count = 1024;
			if (FAILED(joys[i].device->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), data, &count, 0)))
				break;
			for (DWORD j = 0; j < count; j++) {
				inp_event_t event;
				int button;
				switch (data[j].dwOfs) {
				case DIJOFS_BUTTON0:
					button = 0;
button_event:
					event.type = ((~data[j].dwData & 0x80) >> 7) | IE_JOY_BUTTON_DOWN;
					event.joy.button = button;
					event.joy.device = i;
					inp_event(&event);
					break;
				case DIJOFS_BUTTON1:
					button = 1;
					goto button_event;
				case DIJOFS_BUTTON2:
					button = 2;
					goto button_event;
				case DIJOFS_BUTTON3:
					button = 3;
					goto button_event;
				case DIJOFS_BUTTON4:
					button = 4;
					goto button_event;
				case DIJOFS_BUTTON5:
					button = 5;
					goto button_event;
				case DIJOFS_BUTTON6:
					button = 6;
					goto button_event;
				case DIJOFS_BUTTON7:
					button = 7;
					goto button_event;
				case DIJOFS_BUTTON8:
					button = 8;
					goto button_event;
				case DIJOFS_BUTTON9:
					button = 9;
					goto button_event;
				case DIJOFS_BUTTON10:
					button = 10;
					goto button_event;
				case DIJOFS_BUTTON11:
					button = 11;
					goto button_event;
				case DIJOFS_BUTTON12:
					button = 12;
					goto button_event;
				case DIJOFS_BUTTON13:
					button = 13;
					goto button_event;
				case DIJOFS_BUTTON14:
					button = 14;
					goto button_event;
				case DIJOFS_BUTTON15:
					button = 15;
					goto button_event;
				case DIJOFS_BUTTON16:
					button = 16;
					goto button_event;
				case DIJOFS_BUTTON17:
					button = 17;
					goto button_event;
				case DIJOFS_BUTTON18:
					button = 18;
					goto button_event;
				case DIJOFS_BUTTON19:
					button = 19;
					goto button_event;
				case DIJOFS_BUTTON20:
					button = 20;
					goto button_event;
				case DIJOFS_BUTTON21:
					button = 21;
					goto button_event;
				case DIJOFS_BUTTON22:
					button = 22;
					goto button_event;
				case DIJOFS_BUTTON23:
					button = 23;
					goto button_event;
				case DIJOFS_BUTTON24:
					button = 24;
					goto button_event;
				case DIJOFS_BUTTON25:
					button = 25;
					goto button_event;
				case DIJOFS_BUTTON26:
					button = 26;
					goto button_event;
				case DIJOFS_BUTTON27:
					button = 27;
					goto button_event;
				case DIJOFS_BUTTON28:
					button = 28;
					goto button_event;
				case DIJOFS_BUTTON29:
					button = 29;
					goto button_event;
				case DIJOFS_BUTTON30:
					button = 30;
					goto button_event;
				case DIJOFS_BUTTON31:
					button = 31;
					goto button_event;
				case DIJOFS_X:
					joy_x[i] = data[j].dwData;
move_event:
					event.type = IE_JOY_MOVE;
					event.joy.x = (float)joy_x[i];
					event.joy.y = (float)joy_y[i];
					event.joy.z = (float)joy_z[i];
					event.joy.rx = (float)joy_rx[i];
					event.joy.ry = (float)joy_ry[i];
					event.joy.rz = (float)joy_rz[i];
					event.joy.slider[0] = (float)joy_slider0[i];
					event.joy.slider[1] = (float)joy_slider1[i];
					if (joys[i].caps.dwPOVs >= 1)
						event.joy.pov = joy_pov[i];
					else
						event.joy.pov = 10;
					event.joy.device = i;
					inp_event(&event);
					break;
				case DIJOFS_Y:
					joy_y[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_Z:
					joy_z[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_RX:
					joy_rx[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_RY:
					joy_ry[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_RZ:
					joy_rz[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_SLIDER(0):
					joy_slider0[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_SLIDER(1):
					joy_slider1[i] = data[j].dwData;
					goto move_event;
				case DIJOFS_POV(0):
					joy_pov[i] = data[j].dwData;
					goto move_event;
				}
			}
		}
	}
	return true;
}

bool dinput_device_t::init()
{
	hw_context_t context = *hw_get_context();
	HRESULT hr = DirectInput8Create(dll_instance, DIRECTINPUT_VERSION, IID_IDirectInput8, (void **)&dinput, 0);
	if (FAILED(hr)) {
		error("<inp> cannot create direct input device (hr : 0x%x)", hr);
		return false;
	}
	mouse_init(&context);
	keyboard_init(&context);
	joy_init(&context);
	active = true;
	input_guard->lock();
	state = HS_running;
	return true;
}

void dinput_device_t::shutdown()
{
	if (mouse)
		mouse_close();
	if (keyboard)
		keyboard_close();
	joy_close();
	if (dinput) {
		dinput->Release();
		dinput = 0;
	}
	input_guard->unlock();
	state = HS_shutdown;
}

void dinput_device_t::set_active(bool on)
{
	active = on;
	if (!on) {
		if (mouse)
			mouse_unacquire();
		for (int i = 0; i < joy_count; i++)
			joy_unacquire(i);
		if (keyboard) {
			keyboard_unacquire();
			lshift = false;
			rshift = false;
			lalt = false;
			ralt = false;
			lctrl = false;
			rctrl = false;
		}
	} else {
		if (mouse)
			mouse_acquire();
		for (int i = 0; i < joy_count; i++)
			joy_acquire(i);
		if (keyboard) {
			lshift = false;
			rshift = false;
			lalt = false;
			ralt = false;
			lctrl = false;
			rctrl = false;
			keyboard_acquire();
		}
	}
}

// Needs Windows 2000 or DirectX of Windows 9x; not Windows NT 4.
bool dinput_device_t::detect()
{
	int major, platform, minor;
	sys_version(&major, &platform, &minor);
	return !(major == 5 && minor < 5);
}

void dinput_device_t::suspend()
{
	set_active(false);
	shutdown();
}

void dinput_device_t::revive()
{
	init();
	set_active(true);
}

bool dinput_device_t::joy_create_effect(int joy)
{
	DWORD axes[2] = { DIJOFS_X, DIJOFS_Y };
	LONG direction[2] = { 0, 0 };
	DICONSTANTFORCE force = { 0 };
	DIEFFECT effect;
	memset(&effect, 0, sizeof(effect));
	effect.dwSize = sizeof(effect);
	effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
	effect.dwDuration = INFINITE;
	effect.dwSamplePeriod = 0;
	effect.dwGain = DI_FFNOMINALMAX;
	effect.dwTriggerButton = DIEB_NOTRIGGER;
	effect.dwTriggerRepeatInterval = 0;
	effect.cAxes = joys[joy].ff_axes;
	effect.rgdwAxes = axes;
	effect.rglDirection = direction;
	effect.lpEnvelope = 0;
	effect.cbTypeSpecificParams = sizeof(force);
	effect.lpvTypeSpecificParams = &force;
	effect.dwStartDelay = 0;
	joys[joy].effect = 0;
	if (FAILED(joys[joy].device->CreateEffect(GUID_ConstantForce, &effect, &joys[joy].effect, 0))) {
		error("<inp> Cannot create ff effect");
		return false;
	}
	joys[joy].ff_ready = true;
	return true;
}

void dinput_device_t::change_force(int joy, int x, int y)
{
	LONG direction[2] = { 0, 0 };
	if (joys[joy].ff_ready) {
		direction[0] = x;
		direction[1] = y;
		double dx = x;
		double dy = y;
		DICONSTANTFORCE force;
		force.lMagnitude = (int)sqrt(dx * dx + dy * dy) * (x > 0 ? 1 : -1);
		DIEFFECT effect;
		memset(&effect, 0, sizeof(effect));
		effect.dwSize = sizeof(effect);
		effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS;
		effect.cAxes = joys[joy].ff_axes;
		effect.rglDirection = direction;
		effect.lpEnvelope = 0;
		effect.cbTypeSpecificParams = sizeof(force);
		effect.lpvTypeSpecificParams = &force;
		effect.dwStartDelay = 0;
		if (FAILED(joys[joy].effect->SetParameters(&effect, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS | DIEP_START))) {
			error("<inp> Cannot change ff effect");
			joys[joy].ff_ready = false;
		}
	}
}

bool dinput_device_t::start_force(int joy)
{
	if (joys[joy].ff_ready) {
		joys[joy].effect->Start(1, 0);
		return true;
	}
	return false;
}

bool dinput_device_t::stop_force(int joy)
{
	if (joys[joy].ff_ready) {
		joys[joy].effect->Stop();
		return true;
	}
	return false;
}

int dinput_device_t::joy_get_count()
{
	return joy_count;
}

bool dinput_device_t::joy_force_cap(int joy)
{
	return joys[joy].caps.dwFFDriverVersion ? true : false;
}

static BOOL CALLBACK joy_enum_axis(LPCDIDEVICEOBJECTINSTANCE object, void *user)
{
	joy_t *joy = (joy_t *)user;
	DIPROPRANGE range;
	range.diph.dwSize = sizeof(DIPROPRANGE);
	range.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	range.diph.dwHow = DIPH_BYID;
	range.diph.dwObj = object->dwType;
	range.lMin = -65535;
	range.lMax = 65535;
	if (FAILED(joy->device->SetProperty(DIPROP_RANGE, &range.diph)))
		return DIENUM_STOP;
	if (object->dwFlags & DIDOI_FFACTUATOR)
		joy->ff_axes++;
	return DIENUM_CONTINUE;
}

extern "C" __declspec(dllexport) vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	cmd_if_init(host->dll_handle);
	if (!cvar_get("HOST")) {
		inp_if_init(host->dll_handle);
		messages_if_init(host->dll_handle);
		hw_if_init(host->dll_handle);
		sys_if_init(host->dll_handle);
		vprocess_if_init(host->dll_handle);
		mem_if_init(host->dll_handle);
		input_guard = new input_proc_t(handle);
		process_add(input_guard, -1, 0, 0);
		input_device = new dinput_device_t;
		hw_device_insert(input_device);
		return input_guard;
	}
	return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	dll_instance = inst;
	return TRUE;
}
