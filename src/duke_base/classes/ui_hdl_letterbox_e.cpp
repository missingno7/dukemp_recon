// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_letterbox_e.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_letterbox_e::ui_hdl_letterbox_e()
{
	state = 0;
	start_time = 0;
}

ui_hdl_letterbox_e::~ui_hdl_letterbox_e()
{
}

void ui_hdl_letterbox_e::handler()
{
	ui_handler_default_e::handler();
	if (state == 2 || state == 3) {
		bool done = false;
		float height;
		float time = (float)(server->loc_time - start_time);
		if (time >= 1.0f) {
			height = 60.0f;
			done = true;
		} else {
			height = time * 60.0f;
		}
		ui_view_e *view;
		if (state == 2) {
			view = window->vf_74(1);
			if (view) {
				view->coords.b = height;
				view->vf_83(1);
			}
			view = window->vf_74(2);
			if (view) {
				view->coords.t = 480.0f - height;
				view->vf_83(1);
			}
			if (done) {
				state = 1;
			}
		} else {
			view = window->vf_74(1);
			if (view) {
				view->coords.b = 60.0f - height;
				view->vf_83(1);
			}
			view = window->vf_74(2);
			if (view) {
				view->coords.t = height + 420.0f;
				view->vf_83(1);
			}
			if (done) {
				ui_whide(window);
				state = 0;
			}
		}
	}
}

void ui_hdl_letterbox_e::sub_a2fa0()
{
	state = 2;
	start_time = get_time();
}

void ui_hdl_letterbox_e::sub_a2fc0()
{
	state = 3;
	start_time = get_time();
}
