// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/ui_event.h"
#include "game/gen/ui_historyline_e.h"
#include "game/gen/game_module_t.h"
#include <string.h>
#include "p3/p3_system.h"
#include "game/api.h"
#include "game/gen/ui_window_e.h"

ui_historyline_e::ui_historyline_e()
{
	prompt.set("> ");
	type_user |= 0x1000;
	line_count = 0;
	next_line = 0;
}

const char *ui_historyline_e::get_classname()
{
	return "ui_historyline";
}

void ui_historyline_e::vf_78(ui_event_t *event)
{
	ui_inputline_e::vf_78(event);
	if (window && window->field_20c) {
		return;
	}
	if (ui_get_ctrlcallback()(event) & 0x10) {
		const char *s = previous_line();
		if (s) {
			v_strncpy0(input, s, sizeof(input));
			cursor_pos = strlen(input);
		}
		event->type = UIE_NONE;
	}
	if (ui_get_ctrlcallback()(event) & 0x20) {
		const char *s = following_line();
		if (s) {
			v_strncpy0(input, s, sizeof(input));
			cursor_pos = strlen(input);
		}
		event->type = UIE_NONE;
	}
}

bool ui_historyline_e::vf_80(ui_view_e *view, int message, void *data, void *extra)
{
	bool result = ui_view_e::vf_80(view, message, data, extra);
	if (message == 5 && view == this) {
		add_line(input);
		input[0] = 0;
		cursor_pos = 0;
	}
	return result;
}

void ui_historyline_e::add_line(const char *s)
{
	line_count = (line_count + 1) % 25;
	v_strncpy0(lines[next_line], s, sizeof(lines[0]));
	next_line = (next_line + 1) % 25;
	browse_line = next_line;
}

const char *ui_historyline_e::previous_line()
{
	if (!line_count) {
		return 0;
	}
	browse_line = (browse_line + line_count - 1) % line_count;
	return lines[browse_line];
}

const char *ui_historyline_e::following_line()
{
	if (!line_count) {
		return 0;
	}
	browse_line = (browse_line + 1) % line_count;
	return lines[browse_line];
}
