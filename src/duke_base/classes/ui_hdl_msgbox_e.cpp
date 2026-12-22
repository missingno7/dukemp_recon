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

bool ui_hdl_msgbox_e::vf_64(int id, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_64(id, message, a3, a4);
	if (message == 5) {
		switch (id) {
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
