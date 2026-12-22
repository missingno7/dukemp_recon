// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_options_graphics_e.h"
#include "game/gen/game_module_t.h"

void ui_hdl_options_graphics_e::handler()
{
	ui_handler_default_e::handler();
}

ui_hdl_options_graphics_e::ui_hdl_options_graphics_e()
{
	field_1d4 = 0;
	field_1d8 = 0;
	field_200 = 0;
	field_204 = 0;
	field_1f0 = 0;
	field_1f4 = 0;
}

void ui_hdl_options_graphics_e::vf_70()
{
	ui_handler_default_e::vf_70();
	sub_a8130();
}
