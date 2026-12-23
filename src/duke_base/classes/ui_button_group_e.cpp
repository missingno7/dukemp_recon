// Names: see the header.
#include <stddef.h>
#include "game/menu_command.h"
#include "game/gen/ui_button_group_e.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

evalue_def_t ui_button_group_e::evd_text = { ui_group_e::last_evalue_def(), "text", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_button_group_e, text), offsetof(ui_button_group_e, text_flags), -1, 0, ME_DSTRING, 0 };

ui_button_group_e::ui_button_group_e()
{
	text_flags = 0;
	type_user |= 0x80000000;
	select_mode = 1;
	was_active = false;
	for (int i = 0; i < 1; i++) {
		cached[i] = false;
	}
}

evalue_def_t *ui_button_group_e::get_evalue_root()
{
	return &evd_text;
}

const char *ui_button_group_e::get_classname()
{
	return "ui_button_group";
}

ui_button_group_e::~ui_button_group_e()
{
}

void ui_button_group_e::handler()
{
	ui_group_e::handler();
	if (mouse_inside && !was_active) {
		for (ui_view_e *view = (ui_view_e *)child_list; view; view = (ui_view_e *)view->next_in_context) {
			view->vf_77(1);
		}
		if (window && child_list) {
			ui_view_e *last = get_last_child();
			if (get_prev_child(last) && get_prev_child(get_prev_child(last))) {
				window->set_focus(get_prev_child(last));
			} else {
				window->set_focus(last);
			}
		}
	} else if (!mouse_inside && was_active) {
		for (ui_view_e *view = (ui_view_e *)child_list; view; view = (ui_view_e *)view->next_in_context) {
			view->vf_77(0);
			view->vf_76();
		}
	}
	was_active = mouse_inside;
	if (text_flags & 4) {
		text_flags &= ~4;
		vf_83(16);
	}
}

void ui_button_group_e::vf_70()
{
	if (is_visible()) {
		if (!cached[0]) {
			pml_set_ref((float)fabs(csystem.r - csystem.l), (float)fabs(csystem.t - csystem.b));
			pml_set_bounds(&screen_coords);
			pml_render(text.get_text());
			pml_buffer_get(pml);
			cached[0] = true;
		}
		if (mouse_inside) {
			ui_group_e::vf_70();
		} else {
			pml_buffer_flush(pml, 0, 0);
		}
	}
}

void ui_button_group_e::vf_83(int flags)
{
	ui_group_e::vf_83(flags);
	if (flags & 17) {
		cached[0] = false;
	}
}

bool ui_button_group_e::vf_80(ui_view_e *view, int message, void *data, void *extra)
{
	if (window && view != this) {
		if (message == 10) {
			if (!*(unsigned char *)extra) {
				unsigned short key = *(unsigned short *)data;
				if (key == 0xcb) {
					window->set_focus(get_next_child(view));
					return true;
				} else if (key == 0xcd) {
					window->set_focus(get_prev_child(view));
					return true;
				}
			}
		} else if (message == 32) {
			int buttons = *(int *)data;
			if (buttons & 1) {
				window->set_focus(get_next_child(view));
				return true;
			} else if (buttons & 2) {
				window->set_focus(get_prev_child(view));
				return true;
			}
		}
	}
	return ui_group_e::vf_80(view, message, data, extra);
}

void ui_button_group_e::init()
{
	ui_view_e::init();
}
