// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_msgbox_e.h"
#include "game/gen/game_module_t.h"

ui_hdl_msgbox_e::ui_hdl_msgbox_e()
{
	field_1d4 = false;
}

ui_hdl_msgbox_e::~ui_hdl_msgbox_e()
{
}

bool ui_hdl_msgbox_e::vf_64(int a1, int a2, int a3, int a4)
{
	ui_handler_default_e::vf_64(a1, a2, a3, a4);
	if (a2 == 5) {
		switch (a1) {
		case 2:
			sub_a4b70();
			return false;
		case 3:
			sub_a4b40();
			return false;
		default:
			return false;
		}
	} else {
		return false;
	}
}

bool ui_hdl_msgbox_e::vf_75()
{
	return true;
}
