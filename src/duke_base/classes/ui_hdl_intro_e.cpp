// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_hdl_intro_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

void ui_hdl_intro_e::vf_69()
{
	ui_handler_default_e::vf_69();
}

ui_hdl_intro_e::ui_hdl_intro_e()
{
	page = 0;
	fade = 0;
	field_11d4 = 0;
}

ui_hdl_intro_e::~ui_hdl_intro_e()
{
}

void ui_hdl_intro_e::vf_70()
{
	page = 0;
	fade = 0;
	field_11d4 = 0;
	sub_a2c20();
	ui_handler_default_e::vf_70();
}

void ui_hdl_intro_e::vf_71()
{
	ui_handler_default_e::vf_71();
	game_module->game->sub_e0ae0(5);
	field_11d4 = 0;
	fade = 0;
}

void ui_hdl_intro_e::handler()
{
	if (window->is_visible()) {
		sub_a2c20();
	}
	ui_handler_default_e::handler();
}

bool ui_hdl_intro_e::vf_65(ui_view_e *view, int message, void *a3, void *a4)
{
	ui_handler_default_e::vf_65(view, message, a3, a4);
	if (message == 11) {
		if (!window->vf_74(++page)) {
			cmd_execute("ui h :screen");
			return false;
		}
		fade = 1.0f;
		field_11d4 = 1;
	}
	return false;
}
