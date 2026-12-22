#ifndef PRISM3D_INP_H
#define PRISM3D_INP_H
// Input: triggers (keys, mouse, joysticks), impulses that the game reads, and events of the devices.
// Exported function names: export table; all other names are ours. Layouts: input.cpp and the initialized trigger table.
#include "prism3d/prism3d.h"

struct bind_t;

// A value that triggers push, with four sources ("slots"): the slot is the last argument of bind_imp.
struct impulse_t {  // size 0x54
	impulse_t();
	void add(int slot, float amount);
	void reset();

	float scale[4];
	float limit[4];        // 0x10
	float value[4];        // 0x20
	float unk_30[4];
	char alias[16];        // 0x40
	int refs;              // 0x50
};

enum {
	IMPULSES = 255,
	JOY_AXES = 8,
	JOY_BUTTONS = 16,
	JOYSTICKS = 10,
	JOY_FORCES = 32
};

// Trigger codes. Keys have their DirectInput scan codes.
enum {
	TR_MOUSE_X = 256, TR_MOUSE_Y,
	TR_MOUSE_LEFT, TR_MOUSE_RIGHT, TR_MOUSE_UP, TR_MOUSE_DOWN,
	TR_MOUSE_BUTTON,
	TR_WHEEL_UP = 270, TR_WHEEL_DOWN,
	TR_JOY_BUTTON = 280,
	TR_JOY_LEFT = 293, TR_JOY_RIGHT, TR_JOY_UP, TR_JOY_DOWN,
	TR_JOY2 = 20,          // from a trigger of the first joystick to that of the second
	TR_JOYSTICK = 323,
	TRIGGERS = 333
};

struct force_t {
	int x, y;
	float time;
};

struct trigger_t {  // size 0x240
	char name[16];
	char title[32];        // 0x10
	float scale;           // 0x30
	float amount;          // 0x34
	bool down;             // 0x38
	bool handled;          // 0x39
	int frame;             // 0x3c
	bind_t *bind;          // 0x40
	impulse_t *impulse[4]; // 0x44
	bool impulse_flag[4];  // 0x54
	float axis[JOY_AXES];  // 0x58: from here on for joysticks
	int pov;               // 0x78
	int button[JOY_BUTTONS];  // 0x7c
	force_t force[JOY_FORCES];  // 0xbc
	bool has_force;        // 0x23c
};

// Events of the devices. src/input/input.cpp has the same structure.
enum {
	IE_KEY_UP, IE_KEY_DOWN,
	IE_BUTTON_UP, IE_BUTTON_DOWN,
	IE_MOUSE_POS, IE_MOUSE_MOVE,
	IE_WHEEL_UP, IE_WHEEL_DOWN,
	IE_JOY_BUTTON_DOWN, IE_JOY_BUTTON_UP,
	IE_JOY_MOVE
};

struct inp_event_t {  // size 0x34
	int type;                // 0x0
	union {
		struct {
			int flags;           // 0x4
			unsigned int code;   // 0x8
			int unk_c;           // 0xc
			char text[3];        // 0x10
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
			int pov;             // 0x28: 10 - released
			int button;          // 0x2c
			int device;          // 0x30
		} joy;
	};
};

// What the user interface gets of them.
enum { IM_KEY, IM_MOUSE, IM_JOY };

struct inp_message_t {  // size 0x10
	int type;
	bool down;             // 0x4
	union {
		struct {
			short code;        // 0x8
			char text;         // 0xa
			char flags;        // 0xb
		} key;
		int buttons;
		struct {
			int buttons;       // 0x8
			bool left, right;  // 0xc
			bool up, down;
		} joy;
	};
};

extern bool inp_game_keys;    // impulses and the bindings that are not `always' work
extern bool inp_active;       // the window has the focus
extern bool inp_translate;    // key events carry the characters
extern bool inp_legacy;       // no DirectInput: window messages are used

void inp_init();
void inp_open();
void inp_shutdown();
void inp_set_game_keys(bool on);
inp_message_t *inp_get_messages(int *count);
void inp_cursor_put(float x, float y);
void inp_store_bindings(const char *path);

P3_EXPORT void inp_process();
P3_EXPORT void inp_event(inp_event_t *e);
P3_EXPORT void inp_set_active(bool active);
P3_EXPORT int inp_get_mouse_state();
P3_EXPORT void inp_set_mouse_state(int state);
P3_EXPORT void inp_set_mouse_sensitivity(float s, bool store);
P3_EXPORT float inp_get_mouse_sensitivity();
P3_EXPORT void inp_cursor_reset();
P3_EXPORT void inp_cursor_reset_lazy();
P3_EXPORT void inp_cursor_info(float *x, float *y);
P3_EXPORT void inp_cursor_set(float x, float y);
P3_EXPORT void bind_execute(bind_t *b);
P3_EXPORT trigger_t *inp_trigger(int code);
P3_EXPORT trigger_t *inp_trigger_name(const char *name);
P3_EXPORT unsigned int inp_trigger_ptr2code(trigger_t *t);
P3_EXPORT trigger_t *inp_trigger_impulsealias(const char *alias, int slot, trigger_t *after);
P3_EXPORT trigger_t *inp_trigger_command(const char *command, trigger_t *after);

P3_EXPORT void inp_reset_impulses();
P3_EXPORT void inp_init_impulses();
P3_EXPORT float inp_impulse_value(int i, int slot);
P3_EXPORT impulse_t *inp_impulse_get(int i);
P3_EXPORT impulse_t *inp_impulse_getaliased(const char *alias);
P3_EXPORT void inp_impulse_set(int i, int slot, float amount);

P3_EXPORT void inp_add_constant_force(int code, int x, int y, float time);
P3_EXPORT void inp_process_force_feedback(float delta);
P3_EXPORT bool inp_force_feedback_playing(int code);
P3_EXPORT bool inp_force_feedback_stop(int code);
P3_EXPORT bool inp_joy_switch(int code, int code2);
P3_EXPORT bool inp_joy_get_name(int code, char *name, int size);
P3_EXPORT int inp_joy_get_count();

#endif
