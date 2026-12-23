// ui_hdl_options_controls: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_UI_HDL_OPTIONS_CONTROLS_E_H
#define GAME_UI_HDL_OPTIONS_CONTROLS_E_H
#include "game/gen/ui_handler_default_e.h"

struct impulse_t;
class ui_view_e;

class ui_hdl_options_controls_e : public ui_handler_default_e {	// size 0x6290
public:
	// One action of the player and its keys. The names of the structure and of all members are ours.
	struct action_t {	// size 0x61
		char alias[16];	// 0x0: name of the impulse
		char title[16];	// 0x10: name on the screen
		char key[32];	// 0x20
		char joystick_key[32];	// 0x40
		bool used;	// 0x60
	};
	action_t actions[255];	// 0x1d4
	int count;	// 0x6274
	int first;	// 0x6278: action in the first of the 12 lines
	int selected;	// 0x627c: action that waits for its new key, -1: none
	double blink_time;	// 0x6280
	int enter_count;	// 0x6288: the first return comes from the selection itself
	char unk_628c[4];
	ui_hdl_options_controls_e();
	virtual ~ui_hdl_options_controls_e();
	virtual void handler();
	virtual bool vf_64(int id, int message, void *data, void *extra);
	virtual bool vf_65(ui_view_e *view, int message, void *data, void *extra);
	virtual void vf_70();
	int add_action(impulse_t *impulse);	// 0xa5ed0
	void read_actions();	// 0xa62f0
	void update_lines();	// 0xa6340
	bool joystick_has_force(int joystick);	// 0xa67b0
	void next_joystick();	// 0xa67e0
	void set_key(unsigned short code);	// 0xa6890
};

#endif
