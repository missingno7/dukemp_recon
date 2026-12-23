// The input device of the port: module "input" (sys/input), gamepads as a device of the engine's own class inp_device_t. It takes the place of
// src/input. Keyboard and pointer do not come from here but as events of the window (port/engine/window.cpp), the way the engine has without
// DirectInput. The numbers a gamepad gives are those of an Xbox gamepad under DirectInput: b1 to b4 are A B X Y, then the shoulder buttons,
// Back, Start and the two sticks; the triggers share the axis z.
#include "plugins/basedefs.h"
#include <windows.h>
#include <string.h>
#include <math.h>
#include "plugins/plugin.h"
#include "plugins/inp_device.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_hw.h"
#include "p3/if_sys.h"
#include "p3/if_inp.h"
#include "p3/if_impulse.h"
#include "p3/if_cvar.h"
#include "port.h"

enum { IE_JOY_BUTTON_DOWN = 8, IE_JOY_BUTTON_UP, IE_JOY_MOVE };

struct inp_event_t {  // as in prism3d/inp.h, only the part for gamepads
	int type;
	int unk_4;
	float x, y, z;
	float rx, ry, rz;
	float slider[2];
	int pov;  // hundredths of a degree; 10: released
	int button;
	int device;
};

class gamepad_device_t : public inp_device_t {
public:
	int count;
	bool active;
	port_pad_t last[PORT_PADS];
	float force[PORT_PADS];

	gamepad_device_t();
	virtual ~gamepad_device_t() {}
	virtual bool detect() { return true; }
	virtual bool init();
	virtual void shutdown();
	virtual void suspend() { set_active(false); shutdown(); }
	virtual void revive() { init(); }
	virtual void set_active(bool on) { active = on; }
	virtual void process_input();
	virtual void change_force(int joy, int x, int y);
	virtual bool stop_force(int joy);
	virtual bool start_force(int joy);
	virtual bool joy_get_name(int joy, char *name, int size);
	virtual int joy_get_count() { return count; }
	virtual bool joy_force_cap(int joy) { return port_pad_can_rumble(joy); }
};

class input_proc_t : public dlguard_proc_t {
public:
	input_proc_t(void *handle) : dlguard_proc_t(handle) {}
	virtual void dll_finish();
};

static input_proc_t *guard;
static gamepad_device_t *device;

void input_proc_t::dll_finish()
{
	if (device) {
		hw_device_remove(device);
		delete device;
		device = 0;
	}
}

gamepad_device_t::gamepad_device_t()
{
	count = 0;
	active = false;
	ref_name = "dinput";
}

bool gamepad_device_t::init()
{
	memset(last, 0, sizeof(last));
	port_pads_open();
	count = port_pads_count();
	for (int i = 0; i < count; i++)
		message("<inp> found JoyStick/GamePad device - %s", port_pad_name(i));
	active = true;
	guard->lock();
	state = HS_running;
	return true;
}

void gamepad_device_t::shutdown()
{
	port_pads_close();
	count = 0;
	guard->unlock();
	state = HS_shutdown;
}

// The dead zone of src/input: 8 %; the engine divides by 65535.
static float axis(float v)
{
	float a = (fabsf(v) - 0.08f) / 0.92f;
	return a <= 0.0f ? 0.0f : floorf((v < 0.0f ? -a : a) * 65535.0f);
}

void gamepad_device_t::process_input()
{
	static const int directions[3][3] = { { 31500, 0, 4500 }, { 27000, 10, 9000 }, { 22500, 18000, 13500 } };  // down + 1, right + 1

	if (!active)
		return;
	int now = port_pads_count(), end = now > count ? now : count;  // one that is gone reads as released
	count = now;
	for (int i = 0; i < end; i++) {
		port_pad_t p;
		inp_event_t e;
		port_pad_read(i, &p);
		if (!memcmp(&p, &last[i], sizeof(p)))
			continue;
		memset(&e, 0, sizeof(e));
		e.device = i;
		for (int b = 0; b < 32; b++)
			if ((p.buttons ^ last[i].buttons) >> b & 1) {
				e.type = p.buttons >> b & 1 ? IE_JOY_BUTTON_DOWN : IE_JOY_BUTTON_UP;
				e.button = b;
				inp_event(&e);
			}
		last[i].buttons = p.buttons;
		if (memcmp(&p, &last[i], sizeof(p))) {
			e.type = IE_JOY_MOVE;
			e.button = 0;
			e.x = axis(p.x);
			e.y = axis(p.y);
			e.z = axis(p.z);
			e.rx = axis(p.rx);
			e.ry = axis(p.ry);
			e.pov = directions[p.down + 1][p.right + 1];
			inp_event(&e);
			last[i] = p;
		}
	}
}

// DirectInput: a constant force of up to 10000 in a direction; a gamepad only shakes.
void gamepad_device_t::change_force(int joy, int x, int y)
{
	force[joy] = sqrtf((float)x * x + (float)y * y) / 10000.0f;
	port_pad_rumble(joy, force[joy]);
}

bool gamepad_device_t::start_force(int joy)
{
	port_pad_rumble(joy, force[joy]);
	return port_pad_can_rumble(joy);
}

bool gamepad_device_t::stop_force(int joy)
{
	port_pad_rumble(joy, 0.0f);
	return port_pad_can_rumble(joy);
}

bool gamepad_device_t::joy_get_name(int joy, char *name, int size)
{
	if (joy >= count)
		return false;
	v_strncpy(name, port_pad_name(joy), size);
	return true;
}

extern "C" vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	cmd_if_init(host->dll_handle);
	if (cvar_get("HOST"))
		return 0;
	inp_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	guard = new input_proc_t(handle);
	process_add(guard, -1, 0, 0);
	device = new gamepad_device_t;
	hw_device_insert(device);
	return guard;
}

// The tables of the engine's functions, as in src/input/input_dll.cpp
#include "vexgen/inp_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/cmd_if.cpp"
