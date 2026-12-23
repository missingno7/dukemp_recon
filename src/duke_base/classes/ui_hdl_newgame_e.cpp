// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/ui_hdl_newgame_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_inputline_e.h"
#include "game/game_process.h"
#include "game/game_state.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <ctype.h>

ui_hdl_newgame_e::ui_hdl_newgame_e()
{
}

ui_hdl_newgame_e::~ui_hdl_newgame_e()
{
}

void ui_hdl_newgame_e::vf_70()
{
	ui_handler_default_e::vf_70();
	ui_inputline_e *line = (ui_inputline_e *)window->vf_74(3);
	if (line) {
		if (game_module->state->name[0]) {
			line->set_input(game_module->state->name);
		} else {
			line->set_input(game_module->game->sub_e1810());
		}
		line->set_cursor(strlen(line->get_text()), false);
	}
	ui_view_e *button = window->vf_74(1);
	if (button) {
		window->set_focus(button);
	}
	accepted = false;
	game_module->game->sub_e4a20(true);
}

void ui_hdl_newgame_e::vf_71()
{
	ui_handler_default_e::vf_71();
	game_module->game->sub_e0ae0(game_module->game->mode_after);
	if (game_module->game->next_mode == 7) {
		game_module->game->sub_e4a20(false);
	}
	if (accepted && game_module->game->restart_game) {
		cmd_execute("restart");
	}
	game_module->game->restart_game = false;
}

bool ui_hdl_newgame_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (message == 5) {
		switch (id) {
		case 1:
			start_game();
			break;
		case 2:
			sub_a4f70();
			break;
		case 3:
			if (window->selected_view->id == 1) {
				start_game();
			} else if (window->selected_view->id == 2) {
				sub_a4f70();
			}
			break;
		}
	}
	return false;
}

bool ui_hdl_newgame_e::vf_65(ui_view_e *view, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_65(view, message, data, extra);
	if (message == 11 || message == 10) {
		ui_inputline_e *line = (ui_inputline_e *)window->vf_74(3);
		if (line) {
			char str[256];
			strcpy(str, line->get_text());
			for (int i = strlen(str) - 1; i >= 0; i--) {
				if (!isalnum(str[i]) && str[i] != ' ') {
					strcpy(&str[i], &str[i + 1]);
					line->set_input(str);
					line->set_cursor(strlen(str), false);
				}
			}
		}
	}
	return false;
}

void ui_hdl_newgame_e::start_game()
{
	game_state_t *state = game_module->state;

	if (window->is_visible()) {
		char str[256];
		ui_inputline_e *line = (ui_inputline_e *)window->vf_74(3);
		if (line) {
			if (!line->get_text()[0]) {
				return;
			}
			strcpy(str, line->get_text());
		} else {
			strcpy(str, game_module->game->sub_e1810());
		}
		if (stricmp(state->name, str)) {
			state->unk_2a778 = false;
		}
		strcpy(state->name, str);
		game_module->game->sub_e1930(0);
		game_module->game->sub_e1930(1);
		accepted = true;
		cmd_execute("escape");
	}
}

void ui_hdl_newgame_e::sub_a4f70()
{
	cmd_execute("escape");
}
