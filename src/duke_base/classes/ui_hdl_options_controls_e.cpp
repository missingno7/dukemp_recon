// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_options_controls_e.h"
#include <stdio.h>
#include <string.h>
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_text_e.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/p3_asm.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

// Actions that the window does not show.
static const char *hidden_actions[] = { "turnleft", "turnright", "pitchup", "pitchdown", 0 };

static int last_buttons[16];
static int last_axis[2];

ui_hdl_options_controls_e::ui_hdl_options_controls_e()
{
	count = 0;
	first = 0;
	blink_time = 0;
	enter_count = 0;
	selected = -1;
}

ui_hdl_options_controls_e::~ui_hdl_options_controls_e()
{
}

void ui_hdl_options_controls_e::handler()
{
	int i;

	ui_handler_default_e::handler();
	if (selected > -1) {
		if (server->loc_time - blink_time > 0.5) {
			ui_view_e *view = window->vf_74(22);
			if (view) {
				if (view->is_visible()) {
					view->vf_77(false);
				} else {
					view->vf_77(true);
				}
				blink_time = get_time();
			}
		}
		for (i = 0; i < 16; i++) {
			if (game_module->sub_e9180(i) && game_module->sub_e9180(i) != last_buttons[i]) {
				set_key(i + 0x118);
			}
		}
		if (game_module->sub_e91d0(0) > 0 && game_module->sub_e91d0(0) != last_axis[0]) {
			set_key(0x126);
		}
		if (game_module->sub_e91d0(0) < 0 && game_module->sub_e91d0(0) != last_axis[0]) {
			set_key(0x125);
		}
		if (game_module->sub_e91d0(1) > 0 && game_module->sub_e91d0(0) != last_axis[1]) {
			set_key(0x128);
		}
		if (game_module->sub_e91d0(1) < 0 && game_module->sub_e91d0(0) != last_axis[1]) {
			set_key(0x127);
		}
	}
	for (i = 0; i < 16; i++) {
		last_buttons[i] = game_module->sub_e9180(i);
	}
	last_axis[0] = game_module->sub_e91d0(0);
	last_axis[1] = game_module->sub_e91d0(1);
}

void ui_hdl_options_controls_e::vf_70()
{
	ui_handler_default_e::vf_70();
	read_actions();
	ui_view_e *view = window->vf_74(22);
	if (view) {
		view->vf_77(false);
	}
	last_axis[0] = 0;
	last_axis[1] = 0;
	memset(last_buttons, 0, sizeof(last_buttons));
	update_lines();
}

int ui_hdl_options_controls_e::add_action(impulse_t *impulse)
{
	int i;

	for (i = 0; hidden_actions[i]; i++) {
		if (!stricmp(impulse->alias, hidden_actions[i])) {
			return -1;
		}
	}
	for (i = 0; i < 255; i++) {
		if (!actions[i].used) {
			const char *key;
			actions[i].used = true;
			strcpy(actions[i].alias, impulse->alias);
			sprintf(actions[i].title, "@@a_%s@@", impulse->alias);
			key = game_module->sub_e8480(impulse->alias, false);
			if (key) {
				strcpy(actions[i].key, key);
			}
			key = game_module->sub_e8480(impulse->alias, true);
			if (key) {
				strcpy(actions[i].joystick_key, key);
			}
			count++;
			break;
		}
	}
	return i;
}

bool ui_hdl_options_controls_e::vf_64(int id, int message, void *data, void *extra)
{
	int i;

	if (selected == -1) {
		ui_handler_default_e::vf_64(id, message, data, extra);
		if (message == 5) {
			switch (id) {
			case 20:
				if (first > 0) {
					first--;
					update_lines();
				}
				break;
			case 21:
				if (first < count - 12) {
					first++;
					update_lines();
				}
				break;
			case 200:
			case 201:
			case 202:
			case 203:
			case 204:
			case 205:
			case 206:
			case 207:
			case 208:
			case 209:
			case 210:
			case 211:
				selected = first + id - 200;
				blink_time = 0;
				enter_count = 0;
				for (i = 200; i <= 211; i++) {
					ui_view_e *view = window->vf_74(i);
					if (view) {
						view->set_active(false);
					}
				}
				update_lines();
				break;
			case 55:
				next_joystick();
				break;
			case 65:
				cvar_get("i_feedback")->set(v_atoi(cvar_get("i_feedback")->value) == 0 ? "1" : "0");
				update_lines();
				break;
			case 40:
				for (i = 0; i < 255; i++) {
					impulse_t *impulse = inp_impulse_get(i);
					if (impulse->refs) {
						bind_del_impulsealias(impulse->alias, 0);
					}
				}
				cmd_execute("exec input.cfg");
				read_actions();
				update_lines();
				break;
			}
		}
	}
	return false;
}

bool ui_hdl_options_controls_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	if (selected > -1) {
		unsigned short code;
		if (message == 11) {
			code = *(unsigned short *)data;
			if (code == 0x1c) {
				enter_count++;
				if (enter_count <= 1) {
					return false;
				}
				code = *(unsigned short *)data;
			}
		} else if (message == 50) {
			code = lowest_bit(*(unsigned int *)data & 0xffff) + 0x106;
		} else {
			return false;
		}
		if (code) {
			set_key(code);
		}
		return false;
	}
	return ui_handler_default_e::vf_65(view, message, data, extra);
}

void ui_hdl_options_controls_e::read_actions()
{
	memset(actions, 0, sizeof(actions));
	count = 0;
	for (int i = 0; i < 255; i++) {
		impulse_t *impulse = inp_impulse_get(i);
		if (impulse->refs) {
			add_action(impulse);
		}
	}
}

void ui_hdl_options_controls_e::update_lines()
{
	char str[256];
	char name[256];
	ui_button_e *button;

	for (int i = 0; i < 12; i++) {
		if (actions[first + i].used) {
			ui_text_e *text = (ui_text_e *)window->vf_74(i + 100);
			if (text) {
				sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f><RIGHT>%s :</RIGHT></FONT>", 0.37, 0.37, actions[first + i].title);
				text->text = str;
				text->vf_83(1);
			}
			button = (ui_button_e *)window->vf_74(i + 200);
			if (button) {
				char key[256], joystick_key[256];
				strcpy(key, actions[first + i].key);
				strupr(key);
				strcpy(joystick_key, actions[first + i].joystick_key);
				strupr(joystick_key);
				sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f>%s<RIGHT>%s</RIGHT></FONT>", 0.37, 0.37, key, joystick_key);
				button->s_pml = str;
				button->d_pml = str;
				sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f TYPE=1>%s<RIGHT>%s</RIGHT></FONT>", 0.37, 0.37, key, joystick_key);
				button->s2_pml = str;
				if (selected == i) {
					button->d_pml = str;
				}
				button->vf_83(1);
			}
		}
	}
	button = (ui_button_e *)window->vf_74(55);
	if (button) {
		sprintf(name, "[DISABLED]");
		if (inp_joy_get_count() > 0) {
			int joystick = v_atoi(cvar_get("i_joystick1")->value);
			if (joystick > inp_joy_get_count()) {
				sprintf(str, "%d", inp_joy_get_count());
				cvar_get("i_joystick1")->set(str);
				joystick = inp_joy_get_count();
			}
			if (joystick > 0) {
				char joystick_name[25];
				inp_joy_get_name(joystick + 0x142, joystick_name, sizeof(joystick_name));
				strupr(joystick_name);
				sprintf(name, "%s", joystick_name);
			}
		}
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f>%s</FONT>", 0.37, 0.37, name);
		button->s_pml = str;
		button->d_pml = str;
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f TYPE=1>%s</FONT>", 0.37, 0.37, name);
		button->s2_pml = str;
		button->vf_83(1);
	}
	button = (ui_button_e *)window->vf_74(65);
	if (button) {
		sprintf(name, "NO");
		if (joystick_has_force(v_atoi(cvar_get("i_joystick1")->value) - 1) && v_atoi(cvar_get("i_feedback")->value)) {
			sprintf(name, "YES");
		}
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f>%s</FONT>", 0.37, 0.37, name);
		button->s_pml = str;
		button->d_pml = str;
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=%f YSCALE=%f TYPE=1>%s</FONT>", 0.37, 0.37, name);
		button->s2_pml = str;
		button->vf_83(1);
	}
}

bool ui_hdl_options_controls_e::joystick_has_force(int joystick)
{
	if (joystick >= 0) {
		trigger_t *trigger = inp_trigger(joystick + 0x143);
		if (trigger) {
			return trigger->has_force;
		}
	}
	return false;
}

void ui_hdl_options_controls_e::next_joystick()
{
	char str[64];
	int joystick_count = inp_joy_get_count();
	int joystick = v_atoi(cvar_get("i_joystick1")->value);

	if (joystick == 0 && joystick_count > 0) {
		joystick = 1;
	} else {
		joystick++;
		if (joystick > joystick_count) {
			joystick = 0;
		}
	}
	sprintf(str, "%d", joystick);
	cvar_get("i_joystick1")->set(str);
	if (!joystick_has_force(joystick - 1)) {
		cvar_get("i_feedback")->set("0");
	}
	update_lines();
}

void ui_hdl_options_controls_e::set_key(unsigned short code)
{
	if ((code < 0x100 || code > 0x10f) || (code >= 0x106 && code < 0x118)) {
		if (field_f4) {
			snd_play(field_f4);
		}
		trigger_t *trigger = inp_trigger(code);
		if (code < 0x118) {
			bind_del_impulsealias_rng(actions[selected].alias, 0, 0x117, 0);
		} else {
			bind_del_impulsealias_rng(actions[selected].alias, 0x118, 0x128, 0);
		}
		bind_add_imp(trigger->key, actions[selected].alias, 0, true);
		read_actions();
		ui_view_e *view = window->vf_74(22);
		if (view) {
			view->vf_77(false);
		}
		for (int i = 200; i <= 211; i++) {
			view = window->vf_74(i);
			if (view) {
				view->set_active(true);
			}
		}
		selected = -1;
		update_lines();
	}
}
