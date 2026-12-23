// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/ui_hdl_part_end_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/game_module_t.h"

void ui_hdl_part_end_e::vf_82(float a1)
{
	field_3a0 = a1;
}

bool ui_hdl_part_end_e::vf_65(ui_view_e *view, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_65(view, message, a3, a4);
	if (view == window && (message == 11 || message == 51)) {
		vf_79();
		return false;
	} else {
		return false;
	}
}
