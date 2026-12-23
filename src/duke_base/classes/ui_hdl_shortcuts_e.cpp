// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/ui_hdl_shortcuts_e.h"
#include "game/game_process.h"
#include "p3/p3_defs.h"
#include "p3/p3_system.h"
#include "p3/p3_render.h"
#include "p3/if_rend.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_window_e.h"

ui_hdl_shortcuts_e::ui_hdl_shortcuts_e()
{
}

ui_hdl_shortcuts_e::~ui_hdl_shortcuts_e()
{
}

bool ui_hdl_shortcuts_e::vf_64(int id, int message, void *data, void *extra)
{
	game_base_proc_t *game = game_module->game;

	ui_handler_e::vf_64(id, message, data, extra);
	if (game && game->skipable_script) {
		if (id == 999 && message == 10 && *(unsigned short *)data == 0x39) {
			cmd_execute("skip");
		}
	}
	if (id == 999 && message == 10 && *(unsigned short *)data == 0x1c && (*(int *)extra & 0xc)) {
		if (v_atoi(cvar_get("r_fullscreen")->get_value())) {
			if (rend_renderer_get_current(rend_device_get_current())->can_render_windowed) {
				cvar_get("r_fullscreen")->set("0");
				rend_restart();
			}
		} else {
			cvar_get("r_fullscreen")->set("1");
			rend_restart();
		}
		return true;
	}
	return false;
}

// The linker folded this copy with hdl_console_e::vf_68 (0x9ed80).
void ui_hdl_shortcuts_e::vf_68()
{
	ui_handler_default_e::vf_68();
	window->set_id(999);
}
