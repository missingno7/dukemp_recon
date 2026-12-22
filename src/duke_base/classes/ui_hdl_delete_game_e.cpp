// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_delete_game_e.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_delete_game_e::vf_71()
{
	ui_handler_default_e::vf_71();
}

ui_hdl_delete_game_e::ui_hdl_delete_game_e()
{
}

ui_hdl_delete_game_e::~ui_hdl_delete_game_e()
{
}

bool ui_hdl_delete_game_e::vf_64(int id, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_64(id, message, a3, a4);
	if (message == 5) {
		switch (id) {
		case 1:
			sub_9f9d0();
			break;
		case 2:
			sub_9f940();
			break;
		}
	}
	return false;
}

bool ui_hdl_delete_game_e::vf_75()
{
	return true;
}
