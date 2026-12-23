// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <stdio.h>
#include <string.h>
#include "game/gen/ui_hdl_help_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"

struct help_key_t {	// view with the key of an impulse, names ours
	int id;
	const char *device;	// "K" keyboard, "J" joystick
	const char *impulse;
};

static int last_axis;	// 0x1826b4: of the joystick

static help_key_t help_keys[] = {	// 0x1689f8
	{ 10, "K", "left" },
	{ 11, "J", "left" },
	{ 12, "K", "right" },
	{ 13, "J", "right" },
	{ 14, "K", "jump" },
	{ 15, "J", "jump" },
	{ 16, "K", "attack" },
	{ 17, "J", "attack" },
	{ 18, "K", "down" },
	{ 19, "J", "down" },
	{ 100, "K", "kick" },
	{ 101, "J", "kick" },
	{ 102, "K", "kick" },
	{ 103, "J", "kick" },
	{ 104, "K", "kick" },
	{ 105, "J", "kick" },
	{ 40, "K", "left" },
	{ 41, "J", "left" },
	{ 42, "K", "right" },
	{ 43, "J", "right" },
	{ 44, "K", "attack" },
	{ 45, "J", "attack" },
	{ 46, "K", "up" },
	{ 47, "J", "up" },
	{ 48, "K", "down" },
	{ 49, "J", "down" },
	{ 60, "K", "up" },
	{ 61, "J", "up" },
	{ 62, "K", "attack" },
	{ 63, "J", "attack" },
	{ 64, "K", "jump" },
	{ 65, "J", "jump" },
	{ 66, "K", "left" },
	{ 67, "J", "left" },
	{ 68, "K", "right" },
	{ 69, "J", "right" },
	{ 82, "K", "up" },
	{ 83, "J", "up" },
	{ 84, "K", "down" },
	{ 85, "J", "down" },
	{ 86, "K", "left" },
	{ 87, "J", "left" },
	{ 88, "K", "right" },
	{ 89, "J", "right" },
	{ 0, "None", "None" }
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
	help_key_t *key = help_keys;

	ui_handler_default_e::vf_70();
	for (; key->id; key++) {
		ui_text_e *view = (ui_text_e *)window->vf_74(key->id);
		if (view) {
			strcpy(format, texts[key->id].get_text());
			sprintf(str, format, sub_a0da0(key->device, key->impulse));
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

bool ui_hdl_help_e::vf_64(int id, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_64(id, message, a3, a4);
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

bool ui_hdl_help_e::vf_65(ui_view_e *view, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_65(view, message, a3, a4);
	if (view == window && message == 10) {
		unsigned short key = *(unsigned short *)a3;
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
