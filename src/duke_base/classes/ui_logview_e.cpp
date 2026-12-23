// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_logview_e.h"
#include "game/gen/game_module_t.h"
#include "game/ui_draw.h"
#include "p3/if_message.h"
#include <stddef.h>

static const int def_offset = 0;

evalue_def_t ui_logview_e::evd_offset = { ui_view_e::last_evalue_def(), "offset", 0, &def_offset, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_logview_e, offset), -1, -1, 0, ME_INT, 0 };

ui_logview_e::ui_logview_e()
{
	type_user |= 0x40;
	offset = 0;
	select_mode = 0;
	refresh_time = 0.0f;
}

evalue_def_t *ui_logview_e::get_evalue_root()
{
	return &evd_offset;
}

const char *ui_logview_e::get_classname()
{
	return "ui_logview";
}

void ui_logview_e::vf_70()
{
	ui_view_e::vf_70();
	if (!is_visible()) {
		return;
	}
	float step = (float)server->loc_tdelta;
	refresh_time -= step;
	if (refresh_time <= 0.0f) {
		refresh_time = 0.05f;
		int count = message_history_count();
		if (count) {
			if (offset >= count) {
				offset = count - 1;
			} else if (offset < 0) {
				offset = 0;
			}
		} else {
			offset = 0;
		}
		int line = offset;
		bool more = line != 0;
		ui_set_pml_ref(this);
		pml_set_bounds(&screen_coords);
		buffer.reset();
		rect_t area = screen_coords;
		area.t = area.b;
		while (line < count) {
			pml_render(more ? "\\r**** more ****" : message_history(line));
			pml_buffer_get(&line_buffer);
			pml_reset();
			rect_t bounds;
			line_buffer.get_bounds(&bounds);
			area.t += (float)fabs(bounds.b - bounds.t);
			if (area.t > screen_coords.t) {
				break;
			}
			line_buffer.offset(0.0f, area.t - screen_coords.t);
			buffer.append_from(&line_buffer);
			if (more) {
				more = false;
			} else {
				line++;
			}
		}
	}
	pml_buffer_flush(&buffer, 0, 0);
}
