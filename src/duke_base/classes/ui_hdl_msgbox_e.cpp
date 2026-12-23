// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/ui_hdl_msgbox_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/ui_text_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

ui_hdl_msgbox_e::ui_hdl_msgbox_e()
{
	accepted = false;
}

ui_hdl_msgbox_e::~ui_hdl_msgbox_e()
{
}

void ui_hdl_msgbox_e::vf_70()
{
	char str[512];
	game_base_proc_t *game = game_module->game;

	ui_handler_default_e::vf_70();
	ui_text_e *question = (ui_text_e *)window->vf_74(1);
	if (question) {
		sprintf(str, "<FONT FACE=help.font><CENTER>%s</CENTER></FONT>", game->message_text.get_text());
		question->text = str;
		question->vf_83(1);
	}
	ui_button_e *button = (ui_button_e *)window->vf_74(3);
	if (button) {
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=1.3 YSCALE=1.3>%s</FONT>", game->message_yes.get_text());
		button->s_pml = str;
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=1.3 YSCALE=1.3 TYPE=1>%s</FONT>", game->message_yes.get_text());
		button->s2_pml = str;
		button->vf_83(1);
	}
	button = (ui_button_e *)window->vf_74(2);
	if (button) {
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=1.3 YSCALE=1.3>%s</FONT>", game->message_no.get_text());
		button->s_pml = str;
		sprintf(str, "<FONT FACE=main_buttons.font XSCALE=1.3 YSCALE=1.3 TYPE=1>%s</FONT>", game->message_no.get_text());
		button->s2_pml = str;
		button->vf_83(1);
	}
	ui_view_e *focus = window->vf_74(3);
	if (focus) {
		window->set_focus(focus);
	}
	accepted = false;
}

void ui_hdl_msgbox_e::vf_71()
{
	game_base_proc_t *game = game_module->game;

	ui_handler_default_e::vf_71();
	game_module->game->sub_e0ae0(game_module->game->mode_after);
	if (game_module->game->next_mode == 7) {
		game_module->game->sub_e4a20(false);
	}
	if (!accepted && game->message_no_command.get_length() > 0) {
		cmd_execute(game->message_no_command.get_text());
	} else if (accepted && game->message_yes_command.get_length() > 0) {
		cmd_execute(game->message_yes_command.get_text());
	}
}

bool ui_hdl_msgbox_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (message == 5) {
		switch (id) {
		case 2:
			sub_a4b70();
			return false;
		case 3:
			sub_a4b40();
			return false;
		default:
			return false;
		}
	} else {
		return false;
	}
}

bool ui_hdl_msgbox_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	game_base_proc_t *game = game_module->game;

	ui_handler_default_e::vf_65(view, message, data, extra);
	if (message == 10) {
		unsigned short code = *(unsigned short *)data;
		const char *key = inp_trigger(code)->key;
		if (!stricmp(key, "Y")) {
			sub_a4b40();
		} else if (game->message_key.get_length() > 0 && !stricmp(key, game->message_key.get_text())) {
			sub_a4b40();
		} else if (!stricmp(key, "N")) {
			sub_a4b70();
		}
	}
	return false;
}

void ui_hdl_msgbox_e::sub_a4b40()
{
	if (window->is_visible()) {
		accepted = true;
		cmd_execute("escape");
	}
}

void ui_hdl_msgbox_e::sub_a4b70()
{
	if (window->is_visible()) {
		cmd_execute("escape");
	}
}

bool ui_hdl_msgbox_e::vf_75()
{
	return true;
}
