// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_loadgame_e.h"
#include "game/gen/game_module_t.h"

ui_hdl_loadgame_e::ui_hdl_loadgame_e()
{
	field_1d4 = 0;
	field_1d8 = 0;
	field_1dc = 0;
}

ui_hdl_loadgame_e::~ui_hdl_loadgame_e()
{
}

void ui_hdl_loadgame_e::handler()
{
	ui_handler_default_e::handler();
	sub_a3ed0(0);
}

void ui_hdl_loadgame_e::vf_70()
{
	ui_handler_default_e::vf_70();
	sub_a32f0();
}

void ui_hdl_loadgame_e::vf_69()
{
	ui_handler_default_e::vf_69();
	sub_a3640();
}
