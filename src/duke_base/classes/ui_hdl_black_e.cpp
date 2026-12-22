// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_black_e.h"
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

void ui_hdl_black_e::handler()
{
	ui_handler_default_e::handler();
	field_1d8 = field_1dc;
	field_1dc = field_1d4;
}
