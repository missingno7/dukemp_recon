// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_part_end_e.h"
#include "game/gen/game_module_t.h"

void ui_hdl_part_end_e::vf_82(int a1)
{
	field_3a0 = a1;
}

bool ui_hdl_part_end_e::vf_65(int a1, int a2, int a3, int a4)
{
	ui_handler_default_e::vf_65(a1, a2, a3, a4);
	if (a1 == field_e4 && (a2 == 11 || a2 == 51)) {
		vf_79();
		return false;
	} else {
		return false;
	}
}
