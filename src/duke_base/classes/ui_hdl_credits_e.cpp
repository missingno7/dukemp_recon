// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include <math.h>
#include <stdio.h>
#include "game/gen/ui_hdl_credits_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/credits_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_credits_e::ui_hdl_credits_e()
{
	credits = 0;
	lines[0] = "";
}

ui_hdl_credits_e::~ui_hdl_credits_e()
{
}

void ui_hdl_credits_e::vf_68()
{
	ui_handler_default_e::vf_68();
	window->set_id(999);
	field_1d4 = window->vf_74(10)->coords;
	time = 0;
}

void ui_hdl_credits_e::vf_70()
{
	ui_handler_default_e::vf_70();
	credits = 0;
	if (game_module->game->field_5b4 <= 0.0f) {
		time = 0;
	}
	last_line = -1;
	ui_text_e *view = (ui_text_e *)window->vf_74(100);
	while (view) {
		last_line++;
		if (!lines[last_line].get_length()) {
			lines[last_line] = view->text;
		}
		view->text = "";
		view->vf_83(1);
		view = (ui_text_e *)window->vf_74(101 + last_line);
	}
	sub_9f680();
}

void ui_hdl_credits_e::vf_71()
{
	ui_handler_default_e::vf_71();
}

void ui_hdl_credits_e::vf_69()
{
	ui_handler_default_e::vf_69();
}

bool ui_hdl_credits_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (window && window->is_visible() && id == 999 && message == 50) {
		((ui_button_e *)window->vf_74(1))->vf_86();
		return true;
	}
	return false;
}

void ui_hdl_credits_e::handler()
{
	char str[1024];

	if (window && window->is_visible()) {
		if (last_line > -1 && time <= (last_line + 1) * 6.0f) {
			time += (float)server->loc_tdelta;
			window->vf_74(10)->vf_77(false);
			if (window->vf_74(20)) {
				window->vf_74(20)->vf_77(true);
			}
			int line = (int)(time / 6.0f);
			float phase = (float)fmod(time, 6.0);
			for (int i = 0; i <= last_line; i++) {
				ui_text_e *view = (ui_text_e *)window->vf_74(100 + i);
				if (view) {
					if (i == line) {
						int alpha;
						if (phase > 4.8f) {
							phase = (phase - 4.8f) / 1.2f;
							alpha = (int)((1.0f - phase) * 255.0f);
						} else if (phase < 0.6f) {
							phase /= 0.6f;
							alpha = (int)(phase * 255.0f);
						} else {
							alpha = 255;
						}
						sprintf(str, lines[i].get_text(), alpha << 24 | 0xffffff);
						view->text = str;
						view->vf_83(1);
						view->vf_77(true);
					} else {
						view->vf_77(false);
					}
				}
			}
			ui_handler_default_e::handler();
			return;
		}
		if (credits) {
			time += (float)credits->server->loc_tdelta * credits->roll_rate;
		} else {
			time += (float)server->loc_tdelta;
		}
		window->vf_74(10)->vf_77(true);
		if (window->vf_74(20)) {
			window->vf_74(20)->vf_77(false);
		}
		if ((credits && sub_9f6f0() < -3900.0f) || (!credits && sub_9f6f0() < -4950.0f)) {
			if (credits) {
				credits->sub_ac590();
				credits = 0;
			} else {
				time = 0;
			}
			game_module->game->field_5b4 = 0;
		}
		sub_9f680();
	}
	ui_handler_default_e::handler();
}

void ui_hdl_credits_e::sub_9f680()
{
	ui_view_e *view = window->vf_74(10);
	if (view) {
		rect_t *rect = &view->coords;
		*rect = field_1d4;
		float offset = sub_9f6f0();
		rect->t += offset;
		rect->b += offset;
		view->vf_83(1);
	}
}

float ui_hdl_credits_e::sub_9f6f0()
{
	float t = time;
	if (last_line > -1) {
		t -= (last_line + 1) * 6.0f;
	}
	return 10.0f - t * 60.0f;
}
