// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include <stdio.h>
#include <string.h>
#include "game/gen/ui_hdl_help_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"

static int last_axis;	// 0x1826b4: of the joystick

// Views with the key of an impulse: identifier, device ("K" keyboard, "J" joystick), impulse. The end is a single 0. Name ours.
static int help_keys[] = {	// 0x1689f8
	10, (int)"K", (int)"left",
	11, (int)"J", (int)"left",
	12, (int)"K", (int)"right",
	13, (int)"J", (int)"right",
	14, (int)"K", (int)"jump",
	15, (int)"J", (int)"jump",
	16, (int)"K", (int)"attack",
	17, (int)"J", (int)"attack",
	18, (int)"K", (int)"down",
	19, (int)"J", (int)"down",
	100, (int)"K", (int)"kick",
	101, (int)"J", (int)"kick",
	102, (int)"K", (int)"kick",
	103, (int)"J", (int)"kick",
	104, (int)"K", (int)"kick",
	105, (int)"J", (int)"kick",
	40, (int)"K", (int)"left",
	41, (int)"J", (int)"left",
	42, (int)"K", (int)"right",
	43, (int)"J", (int)"right",
	44, (int)"K", (int)"attack",
	45, (int)"J", (int)"attack",
	46, (int)"K", (int)"up",
	47, (int)"J", (int)"up",
	48, (int)"K", (int)"down",
	49, (int)"J", (int)"down",
	60, (int)"K", (int)"up",
	61, (int)"J", (int)"up",
	62, (int)"K", (int)"attack",
	63, (int)"J", (int)"attack",
	64, (int)"K", (int)"jump",
	65, (int)"J", (int)"jump",
	66, (int)"K", (int)"left",
	67, (int)"J", (int)"left",
	68, (int)"K", (int)"right",
	69, (int)"J", (int)"right",
	82, (int)"K", (int)"up",
	83, (int)"J", (int)"up",
	84, (int)"K", (int)"down",
	85, (int)"J", (int)"down",
	86, (int)"K", (int)"left",
	87, (int)"J", (int)"left",
	88, (int)"K", (int)"right",
	89, (int)"J", (int)"right",
	0
};

ui_hdl_help_e::ui_hdl_help_e()
{
	page = 0;
}

ui_hdl_help_e::~ui_hdl_help_e()
{
}

void ui_hdl_help_e::handler()
{
	ui_handler_default_e::handler();
	if (window->is_visible()) {
		int axis = game_module->sub_e91d0(0);
		if (last_axis != axis) {
			if (axis < 0) {
				sub_a0eb0(-1, true);
			} else if (axis > 0) {
				sub_a0eb0(1, true);
			}
			last_axis = axis;
		}
	}
}

void ui_hdl_help_e::vf_70()
{
	char format[512];
	char str[512];
	char title[1024];
	int *key = help_keys;

	ui_handler_default_e::vf_70();
	for (; key[0]; key += 3) {
		ui_text_e *view = (ui_text_e *)window->vf_74(key[0]);
		if (view) {
			strcpy(format, texts[key[0]].get_text());
			sprintf(str, format, sub_a0da0((const char *)key[1], (const char *)key[2]));
			view->text = str;
			view->vf_83(1);
		}
	}
	ui_text_e *view = (ui_text_e *)window->vf_74(5);
	if (view) {
		def_pool_t *pool = game_module->sub_e6d10(DEF_EPISODES);
		strcpy(title, "<COLOR VALUE=FF5EB6E0><FONT FACE=help.font>@@h_no_map@@</FONT>");
		if (game_module->get_game()->world) {
			int part, section;
			int episode = game_module->sub_e9240(game_module->get_game()->world, &part, &section);
			if (pool) {
				def_obj_t *def = pool->find("episode", episode);
				if (def) {
					sprintf(title, "<COLOR VALUE=FF5EB6E0><FONT FACE=help.font>%s : @@i_part@@ %d : A%d</FONT>", def->get_value("title", -1), part + 1, section + 1);
				}
			}
		}
		view->text = title;
		view->vf_83(1);
	}
	sub_a0c60(page);
}

void ui_hdl_help_e::sub_a0c60(int a1)
{
	char str[256];
	ui_text_e *title = (ui_text_e *)window->vf_74(4);
	if (title) {
		sprintf(str, texts[4].get_text(), page + 1, 8);
		title->text = str;
		title->vf_83(1);
	}
	for (int i = 0; i < 8; i++) {
		ui_view_e *view = window->vf_74(500 + i);
		if (view) {
			view->vf_77(i == page);
			view->vf_83(1);
		}
	}
}

void ui_hdl_help_e::vf_68()
{
	ui_handler_default_e::vf_68();
	if (!texts[1].get_length()) {
		for (int i = 10; i < 200; i++) {
			ui_text_e *view = (ui_text_e *)window->vf_74(i);
			if (view) {
				texts[i] = view->text;
			}
		}
		ui_text_e *title = (ui_text_e *)window->vf_74(4);
		if (title) {
			texts[4] = title->text;
		}
	}
}

const char *ui_hdl_help_e::sub_a0da0(const char *device, const char *impulse)
{
	if (device && *device == 'J') {
		return game_module->sub_e8480(impulse, true);
	}
	return game_module->sub_e8480(impulse, false);
}

bool ui_hdl_help_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (message == 5) {
		if (id == 2) {
			sub_a0eb0(-1, 0);
			return false;
		} else {
			if (id == 3) {
				sub_a0eb0(1, 0);
				return false;
			} else {
				return false;
			}
		}
	} else {
		return false;
	}
}

bool ui_hdl_help_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_65(view, message, data, extra);
	if (view == window && message == 10) {
		unsigned short key = *(unsigned short *)data;
		if (key == 0xcb) {
			sub_a0eb0(-1, true);
		} else if (key == 0xcd) {
			sub_a0eb0(1, true);
		}
	}
	return false;
}

void ui_hdl_help_e::sub_a0eb0(int step, bool sound)
{
	if (field_f4 && sound) {
		snd_play(field_f4);
	}
	if (step > 0) {
		page++;
		if (page > 7) {
			page = 0;
		}
	} else if (step < 0) {
		page--;
		if (page < 0) {
			page = 7;
		}
	}
	sub_a0c60(page);
}
