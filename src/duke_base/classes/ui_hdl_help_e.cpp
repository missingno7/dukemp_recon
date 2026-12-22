// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_help_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_help_e::ui_hdl_help_e()
{
	page = 0;
}

ui_hdl_help_e::~ui_hdl_help_e()
{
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
