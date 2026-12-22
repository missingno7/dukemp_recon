// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_intro_e.h"
#include "game/gen/game_module_t.h"

void ui_hdl_intro_e::vf_69()
{
	ui_handler_default_e::vf_69();
}

void ui_hdl_intro_e::vf_70()
{
	field_11d8 = 0;
	field_11dc = 0;
	field_11d4 = 0;
	sub_a2c20();
	ui_handler_default_e::vf_70();
}
