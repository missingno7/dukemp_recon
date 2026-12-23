// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/hdl_console_e.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/ui_inputline_e.h"
#include "game/gen/ui_logview_e.h"
#include "game/game_process.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"

extern const int version_major, version_minor, version_build;	// 0x145b50, names ours

hdl_console_e::hdl_console_e()
{
	scrolling = false;
}

void hdl_console_e::vf_68()
{
	ui_handler_default_e::vf_68();
	window->set_id(999);
}

void hdl_console_e::vf_70()
{
	char text[256];
	ui_handler_default_e::vf_70();
	ui_window_e *minicon = ui_wget("system_01", "minicon", 0);
	if (minicon && minicon->is_visible()) {
		ui_whide(minicon);
	}
	ui_inputline_e *input = (ui_inputline_e *)window->vf_74(1);
	if (input) {
		input->clear();
	}
	ui_logview_e *log = (ui_logview_e *)window->vf_74(2);
	if (log) {
		log->offset = 0;
	}
	ui_text_e *version = (ui_text_e *)window->vf_74(3);
	if (version) {
		sprintf(text, "<RIGHT>@@p_version@@ %d.%d.%d</RIGHT>", version_major, version_minor, version_build);
		version->text = text;
		version->vf_83(1);
	}
}

void hdl_console_e::vf_71()
{
	ui_window_e *minicon = ui_wget("system_01", "minicon", 0);
	if (minicon && !minicon->is_visible()) {
		ui_wshow(minicon, 0);
	}
}

void hdl_console_e::handler()
{
	ui_handler_default_e::handler();
	if (scrolling && clock - scroll_time >= 0.05) {
		ui_logview_e *log = (ui_logview_e *)window->vf_74(2);
		log->offset += scroll_lines;
		scroll_time = clock;
	}
}

bool hdl_console_e::vf_64(int id, int message, void *data, void *extra)
{
	ui_handler_default_e::vf_64(id, message, data, extra);
	if (message == 5 && id == 1) {
		ui_inputline_e *input = (ui_inputline_e *)window->vf_74(1);
		if (game_module->game->field_564 || !stricmp(input->get_text(), "quit")) {
			cmd_execute(input->get_text());
		}
	} else if (id == 999) {
		if (message == 11) {
			unsigned short key = *(unsigned short *)data;
			if (key == 0xc9 || key == 0xd1) {
				scrolling = false;
			}
		} else if (message == 10) {
			unsigned short key = *(unsigned short *)data;
			if (key == 0xc9) {
				scrolling = true;
				scroll_time = clock;
				unsigned char shift = *(unsigned char *)extra;
				if (shift & 0x30) {
					scroll_lines = message_history_count();
				} else if (shift & 3) {
					scroll_lines = 5;
				} else {
					scroll_lines = 2;
				}
			} else if (key == 0xd1) {
				scrolling = true;
				scroll_time = clock;
				unsigned char shift = *(unsigned char *)extra;
				if (shift & 0x30) {
					scroll_lines = -message_history_count();
				} else if (shift & 3) {
					scroll_lines = -5;
				} else {
					scroll_lines = -2;
				}
			}
		}
	}
	return false;
}
