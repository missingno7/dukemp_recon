// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include <stdio.h>
#include <string.h>
#include "game/gen/ui_hdl_delete_game_e.h"
#include "game/gen/ui_window_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_hdl_loadgame_e.h"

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

void ui_hdl_delete_game_e::vf_70()
{
	char str[256];

	ui_handler_default_e::vf_70();
	ui_text_e *question = (ui_text_e *)window->vf_74(3);
	if (question) {
		sprintf(str, "<FONT FACE=help.font><CENTER>@@i_delete_q@@<br> <br> %s</CENTER></FONT>", game_module->get_game()->delete_name.get_text());
		question->text = str;
		question->vf_83(1);
	}
	ui_view_e *button = window->vf_74(1);
	if (button) {
		window->set_focus(button);
	}
}

bool ui_hdl_delete_game_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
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

bool ui_hdl_delete_game_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_65(view, message, data, extra);
	if (message == 10) {
		const char *key = inp_trigger(*(unsigned short *)data)->key;
		if (!strcmp(key, "y") || !strcmp(key, "Y")) {
			if (field_f4) {
				snd_play(field_f4);
			}
			sub_9f940();
		} else if (!strcmp(key, "n") || !strcmp(key, "N")) {
			if (field_f4) {
				snd_play(field_f4);
			}
			sub_9f9d0();
			return false;
		}
	}
	return false;
}

void ui_hdl_delete_game_e::sub_9f940()
{
	if (window->is_visible()) {
		if (game_module->get_game()->delete_name.get_length() > 0) {
			char path[256];
			sprintf(path, "save/%s.sav", game_module->get_game()->delete_name.get_text());
			strlwr(path);
			vfs_unlink(path);
			game_module->get_game()->delete_name = "";
		}
		sub_9f9d0();
	}
}

void ui_hdl_delete_game_e::sub_9f9d0()
{
	ui_window_e *screen = ui_wget("screen", 0, 1);
	if (screen && !strcmp(screen->name, "menu_loadgame")) {
		((ui_hdl_loadgame_e *)screen->handler_entity)->sub_a32f0();
	}
	cmd_execute("escape");
}

bool ui_hdl_delete_game_e::vf_75()
{
	return true;
}
