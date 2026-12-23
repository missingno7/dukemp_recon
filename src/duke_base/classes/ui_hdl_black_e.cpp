// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_black_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_black_e::ui_hdl_black_e()
{
	field_1d4 = 0;
	field_1d8 = 0;
	field_1dc = 0;
}

ui_hdl_black_e::~ui_hdl_black_e()
{
}

void ui_hdl_black_e::vf_70()
{
	ui_handler_default_e::vf_70();
	ui_view_e *view = window->vf_74(2);
	if (view) {
		view->vf_77(0);
	}
	view = window->vf_74(3);
	if (view) {
		view->vf_77(0);
	}
}

void ui_hdl_black_e::handler()
{
	ui_handler_default_e::handler();
	field_1d8 = field_1dc;
	field_1dc = field_1d4;
}

void ui_hdl_black_e::sub_9eae0(float amount, bool show2, bool show3)
{
	char text[256];
	bool visible2 = false;
	bool visible3 = false;
	amount = V_MIN(1.0f, V_MAX(0.0f, amount));
	if (window) {
		ui_text_e *black = (ui_text_e *)window->vf_74(1);
		ui_view_e *view2 = window->vf_74(2);
		ui_view_e *view3 = window->vf_74(3);
		if (view2) {
			visible2 = view2->is_visible();
		}
		if (view3) {
			visible3 = view3->is_visible();
		}
		if (black && view2 && view3) {
			if (amount != field_1d4 || visible2 != show2 || visible3 != show3) {
				if (amount > 0.0f) {
					unsigned int alpha = (unsigned int)(amount * 255.0f);
					if (alpha >= 255) {
						alpha = 255;
					}
					sprintf(text, "<IMG SRC=ui/shd_global/black_background.shd COLOR=%08X XSCALE=REPEAT YSCALE=REPEAT>", alpha << 24);
					black->vf_77(1);
					black->text = text;
					black->vf_83(1);
					if (amount >= 1.0f && show2) {
						view2->vf_77(1);
					} else {
						view2->vf_77(0);
					}
					if (amount >= 1.0f && show3) {
						view3->vf_77(1);
					} else {
						view3->vf_77(0);
					}
				} else {
					view2->vf_77(0);
					view3->vf_77(0);
					black->vf_77(0);
				}
				field_1d4 = amount;
			}
		}
	}
}

float ui_hdl_black_e::sub_9ed30()
{
	return field_1dc;
}
