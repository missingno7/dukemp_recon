// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/menu_command.h"
#include "game/gen/ui_hdl_quit_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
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

void ui_hdl_quit_e::vf_70()
{
	char name[256] = { 0 };
	char str[256];

	ui_handler_default_e::vf_70();
	ui_text_e *question = (ui_text_e *)window->vf_74(4);
	if (question) {
		sprintf(name, "@@q%03d@@", rand() % 10 + 1);
		sprintf(str, "<FONT FACE=main_buttons.font><CENTER>%s</CENTER></FONT>", name);
		question->text = str;
		question->vf_83(1);
	}
}

bool ui_hdl_quit_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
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

bool ui_hdl_quit_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_65(view, message, data, extra);
	if (message == 10) {
		unsigned short code = *(unsigned short *)data;
		const char *key = inp_trigger(code)->key;
		if (!strcmp(key, "y") || !strcmp(key, "Y")) {
			if (field_f4) {
				snd_play(field_f4);
			}
			cmd_execute("quit");
		} else if (!strcmp(key, "n") || !strcmp(key, "N")) {
			if (field_f4) {
				snd_play(field_f4);
			}
			cmd_execute("escape");
		}
	}
	return false;
}
