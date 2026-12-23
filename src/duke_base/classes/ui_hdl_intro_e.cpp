// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include <stdio.h>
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

// Keeps the texts of all pages; sub_a2c20 uses them as formats for the color of the fade.
void ui_hdl_intro_e::vf_68()
{
	ui_handler_default_e::vf_68();
	for (int i = 0; i < 32; i++) {
		int count = 0;
		ui_view_e *view = window->vf_74(i);

		if (view) {
			for (entity_base_t *child = view->child_list; child; child = child->next_in_context) {
				ui_text_e *text = (ui_text_e *)child;

				if (text)
					lines[i][count++] = text->text;
			}
		}
	}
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

bool ui_hdl_intro_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_65(view, message, data, extra);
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

void ui_hdl_intro_e::sub_a2c20()
{
	char str[256];

	if (field_11d4 == 0) {
		if (fade == 0.0f) {
			page++;
			if (!window->vf_74(page)) {
				cmd_execute("ui h :screen");
			}
			field_11d4 = 1;
		}
		fade = V_MAX(0.0f, fade - (float)server->loc_tdelta);
	} else {
		if (fade > 3.5f) {
			field_11d4 = 0;
		}
		fade += (float)server->loc_tdelta;
	}
	for (int i = 0; i < 32; i++) {
		ui_view_e *group = window->vf_74(i);
		if (group) {
			int j = 0;
			ui_text_e *view = (ui_text_e *)group->child_list;
			while (view) {
				float level = i == page ? V_MIN(1.0f, V_MAX(0.0f, fade)) : 0.0f;
				sprintf(str, lines[i][j++].get_text(), (int)(level * 255.0f) << 24 | 0xffffff);
				if (view->text.get_text() != str) {
					view->vf_83(1);
				}
				view->text = str;
				view = (ui_text_e *)view->next_in_context;
			}
		}
	}
}
