// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_quit_e.h"
#include "game/gen/game_module_t.h"

void ui_hdl_quit_e::handler()
{
	ui_handler_default_e::handler();
}

bool ui_hdl_quit_e::vf_75()
{
	return true;
}

ui_hdl_quit_e::ui_hdl_quit_e()
{
}

ui_hdl_quit_e::~ui_hdl_quit_e()
{
}

bool ui_hdl_quit_e::vf_64(int id, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_64(id, message, a3, a4);
	if (message == 5) {
		switch (id) {
		case 2:
			cmd_execute("escape");
			return false;
		case 3:
			cmd_execute("quit");
			return false;
		default:
			return false;
		}
	} else {
		return false;
	}
}
