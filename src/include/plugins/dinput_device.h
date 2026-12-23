// Classes shared by input_dll.cpp and input.cpp. The original has separate objects for the two. File name: ours.
#ifndef DINPUT_DEVICE_H
#define DINPUT_DEVICE_H
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <dinput.h>
#include <string.h>
#include <math.h>
#include "plugins/plugin.h"
#include "plugins/inp_device.h"
#include "p3/p3_system.h"
#include "p3/if_message.h"
#include "p3/if_hw.h"
#include "p3/if_inp.h"
#include "p3/if_impulse.h"

struct hw_context_t {  // size 8 or more
	HWND main;                // 0x0  the window that exists always
	HWND window;             // 0x4
};

#define MAX_JOYS 10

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

class input_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	input_proc_t(void *handle);
	virtual void dll_finish();
};

extern HINSTANCE dinput_hinst;
extern vprocess_t *input_dlguard;
extern dinput_device_t *dinput_device;

#endif
