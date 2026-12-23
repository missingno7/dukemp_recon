// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_mainmenu_e.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_mainmenu_e::vf_71()
{
	ui_handler_default_e::vf_71();
}

void ui_hdl_mainmenu_e::vf_69()
{
	ui_handler_default_e::vf_69();
}

void ui_hdl_mainmenu_e::handler()
{
	ui_handler_default_e::handler();
}

void ui_hdl_mainmenu_e::vf_70()
{
	ui_handler_default_e::vf_70();
}

ui_hdl_mainmenu_e::ui_hdl_mainmenu_e()
{
}

ui_hdl_mainmenu_e::~ui_hdl_mainmenu_e()
{
}

void ui_hdl_mainmenu_e::vf_68()
{
	ui_handler_default_e::vf_68();
}

bool ui_hdl_mainmenu_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (message == 5) {
		switch (id) {
		case 11:
			cmd_execute("new 0");
			break;
		case 12:
			cmd_execute("new 1");
			break;
		case 13:
			cmd_execute("new 2");
			break;
		case 5:
			cmd_execute("ui s quit:screen:ui_hdl_quit ui/scripts/scr_quit.sc");
			break;
		case 9:
			game_module->field_84 = false;
			break;
		case 10:
			game_module->field_84 = true;
			break;
		}
	}
	return false;
}
