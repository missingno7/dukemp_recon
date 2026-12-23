// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/gen/ui_hdl_security_cam_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_security_cam_e::vf_69()
{
	ui_handler_default_e::vf_69();
}

void ui_hdl_security_cam_e::vf_68()
{
	ui_handler_default_e::vf_68();
}

ui_hdl_security_cam_e::ui_hdl_security_cam_e()
{
	memset(buttons, 0, sizeof(buttons));
}

ui_hdl_security_cam_e::~ui_hdl_security_cam_e()
{
}

void ui_hdl_security_cam_e::vf_70()
{
	ui_handler_default_e::vf_70();
	memset(buttons, 0, sizeof(buttons));
}

void ui_hdl_security_cam_e::handler()
{
	if (window && window->is_visible()) {
		if (!game_module->game || game_module->game->maps_asleep) {
			return;
		}
		for (int i = 0; i < 16; i++) {
			if (buttons[i] && !game_module->sub_e9180(i)) {
				cmd_execute("ui h :securitycam");
				break;
			}
			buttons[i] = game_module->sub_e9180(i);
		}
	}
	ui_handler_default_e::handler();
}

bool ui_hdl_security_cam_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_65(view, message, data, extra);
	if (window && window->is_visible() && view == window && (message == 11 || message == 51)) {
		cmd_execute("ui h :securitycam");
	}
	return false;
}
