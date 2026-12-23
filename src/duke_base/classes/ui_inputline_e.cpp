// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_inputline_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/ui_window_e.h"
#include "game/ui_draw.h"
#include "p3/p3_system.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>

// string copy and append written out as loops; names ours
inline void str_copy(char *d, const char *s) { while ((*d++ = *s++) != 0) { } }

inline void str_append(char *d, const char *s) { str_copy(d + strlen(d), s); }

static const int def_limit = 255;
static const bool def_keep_input = true;

evalue_def_t ui_inputline_e::evd_style = { ui_view_e::last_evalue_def(), "style", 0, "%s", ET_STRING, 0x0, 4, -1, offsetof(ui_inputline_e, style), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_prompt = { &ui_inputline_e::evd_style, "prompt", 0, "", ET_STRING, 0x0, 4, -1, offsetof(ui_inputline_e, prompt), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_cursor = { &ui_inputline_e::evd_prompt, "cursor", 0, "_", ET_STRING, 0x0, 4, -1, offsetof(ui_inputline_e, cursor), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_inputline_e::evd_limit = { &ui_inputline_e::evd_cursor, "limit", 0, &def_limit, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_inputline_e, limit), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_inputline_e::evd_keep_input = { &ui_inputline_e::evd_limit, "keep_input", 0, &def_keep_input, ET_BOOL, 0x0, 1, -1, offsetof(ui_inputline_e, keep_input), -1, -1, 0, ME_BOOL, 0 };

ui_inputline_e::ui_inputline_e()
{
	input[0] = 0;
	cursor_pos = 0;
	blink_time = 0.0;
	blink_rate = 0.35f;
	blink = false;
	repeat_time = 0.0;
	key_repeat = false;
	style.set("%s");
	cursor.set("_");
	type_user |= 0x2000;
	select_mode |= 0xe;
	limit = 255;
	insert_mode = true;
	keep_input = true;
}

evalue_def_t *ui_inputline_e::get_evalue_root()
{
	return &evd_keep_input;
}

const char *ui_inputline_e::get_classname()
{
	return "ui_inputline";
}

void ui_inputline_e::init()
{
	ui_view_e::init();
	limit &= 255;
	if (!keep_input) {
		select_mode &= -9;
	}
}

void ui_inputline_e::vf_78(ui_event_t *event)
{
	ui_view_e::vf_78(event);
	if (window && window->field_20c) {
		return;
	}
	if (window->key_view == this) {
		if (window->selected_view) {
			window->selected_view->vf_79(event);
		} else {
			vf_79(event);
		}
	}
	if (!event->type) {
		return;
	}
	switch (event->type) {
	case UIE_KEY:
		if (!event->key.down) {
			key_repeat = false;
			return;
		}
		if (!key_repeat && event->key.code != 0x1c && event->key.code != 0x9c) {
			repeat_event = *event;
			key_repeat = true;
			repeat_time = 0.75;
		}
		switch (event->key.code) {
		case 0x1c:	// enter
		case 0x9c:
			vf_80(this, 5, 0, 0);
			event->type = UIE_NONE;
			return;
		case 0xcb:	// left
			if (cursor_pos) {
				cursor_pos--;
			}
			event->type = UIE_NONE;
			return;
		case 0xcd:	// right
			if (input[cursor_pos]) {
				cursor_pos++;
			}
			event->type = UIE_NONE;
			return;
		case 0xe:	// backspace
			if (cursor_pos) {
				cursor_pos--;
				remove(cursor_pos, 1);
				vf_80(this, 0xc, 0, 0);
			}
			event->type = UIE_NONE;
			return;
		case 0x53:	// delete
		case 0xd3:
			if (input[cursor_pos]) {
				remove(cursor_pos, 1);
				vf_80(this, 0xc, 0, 0);
			}
			event->type = UIE_NONE;
			return;
		case 0xc7:	// home
			cursor_pos = 0;
			event->type = UIE_NONE;
			return;
		case 0xcf:	// end
			cursor_pos = strlen(input);
			if (cursor_pos == (unsigned int)limit) {
				cursor_pos--;
			}
			event->type = UIE_NONE;
			return;
		case 0xd2:	// insert
			insert_mode ^= 1;
			event->type = UIE_NONE;
			return;
		default:
			if (event->key.ch) {
				event->type = UIE_NONE;
				if (cursor_pos < (unsigned int)limit) {
					if (insert_mode && strlen(input) < (unsigned int)limit) {
						char s[2];
						s[0] = event->key.ch;
						s[1] = 0;
						insert(cursor_pos, s);
						set_cursor(get_cursor() + 1, false);
						vf_80(this, 0xc, 0, 0);
					} else {
						int at_end = input[cursor_pos] == 0;
						input[cursor_pos] = event->key.ch;
						cursor_pos++;
						if (at_end) {
							input[cursor_pos] = 0;
						}
						if (cursor_pos == (unsigned int)limit) {
							cursor_pos--;
						}
						vf_80(this, 0xc, 0, 0);
					}
				}
			}
			break;
		}
		break;
	}
}

void ui_inputline_e::vf_70()
{
	ui_view_e::vf_70();
	if (!is_visible()) {
		return;
	}
	ui_set_pml_ref(this);
	pml_set_bounds(&screen_coords);
	char tmp[1024];
	char line[1024];
	v_snprintf(tmp, sizeof(tmp), "%s<VERBATIM>%s</VERBATIM>", prompt.get_text(), input);
	tmp[sizeof(tmp) - 1] = 0;
	v_snprintf(line, sizeof(line), style.get_text(), tmp);
	line[sizeof(line) - 1] = 0;
	pml_render(line);
	pml_buffer_get(&buffer);
	rect_t r;
	buffer.get_bounds(&r);
	pml_buffer_flush(&buffer, 0, 0);
	if (window->key_view != this) {
		return;
	}
	if (!prompt.get_text()[0] && !input[0] && blink) {
		v_snprintf(line, sizeof(line), style.get_text(), " ");
		line[sizeof(line) - 1] = 0;
		pml_get_bounds(line, &r);
	}
	if (blink && cursor.get_text()[0]) {
		char c = input[cursor_pos];
		input[cursor_pos] = 0;
		v_snprintf(tmp, sizeof(tmp), "%s<VERBATIM>%s</VERBATIM>", prompt.get_text(), input);
		tmp[sizeof(tmp) - 1] = 0;
		v_snprintf(line, sizeof(line), style.get_text(), tmp);
		line[sizeof(line) - 1] = 0;
		rect_t before;
		pml_get_bounds(line, &before);
		input[cursor_pos] = c;
		v_snprintf(tmp, sizeof(tmp), "<ALIGN HSTYLE=LEFT>%s</ALIGN>", cursor.get_text());
		tmp[sizeof(tmp) - 1] = 0;
		v_snprintf(line, sizeof(line), style.get_text(), tmp);
		line[sizeof(line) - 1] = 0;
		r.t = screen_coords.t;
		r.b = screen_coords.b;
		r.r = screen_coords.r;
		pml_set_bounds(&r);
		pml_render(line);
		pml_buffer_get(&buffer);
		buffer.offset((float)fabs(before.l - before.r), 0.0f);
		pml_buffer_flush(&buffer, 0, 0);
	}
}

void ui_inputline_e::handler()
{
	ui_view_e::handler();
	if (insert_mode) {
		blink_time += get_tdelta();
		while (blink_time >= blink_rate) {
			blink_time -= blink_rate;
			blink ^= 1;
		}
	} else {
		blink = true;
	}
	if (key_repeat) {
		double step = server->loc_tdelta;
		repeat_time -= step;
		if (repeat_time < 0.0) {
			ui_event_t *e = (ui_event_t *)_alloca(sizeof(ui_event_t));
			*e = repeat_event;
			if (e->key.ch) {
				repeat_time = 0.15f;
			} else {
				repeat_time = 0.3f;
			}
			vf_78(e);
		}
	}
}

void ui_inputline_e::clear()
{
	input[0] = 0;
	cursor_pos = 0;
}

void ui_inputline_e::set_cursor(unsigned int pos, bool from_end)
{
	unsigned int len = strlen(input);
	if (from_end) {
		if (pos > len) {
			len = 0;
		} else {
			len -= pos;
		}
		cursor_pos = len;
	} else {
		cursor_pos = __min(pos, len);
	}
}

unsigned int ui_inputline_e::get_cursor()
{
	return cursor_pos;
}

const char *ui_inputline_e::get_text()
{
	return input;
}

void ui_inputline_e::set_input(const char *s)
{
	v_strncpy0(input, s, __min((unsigned int)limit, sizeof(input)));
	unsigned int len = strlen(input);
	cursor_pos = __min(cursor_pos, len);
}

void ui_inputline_e::remove(unsigned int pos, unsigned int count)
{
	if (pos < strlen(input)) {
		char tmp[256];
		unsigned int rest = strlen(input) - pos;
		if (count >= rest) count = rest;
		input[pos] = 0;
		str_copy(tmp, input);
		str_append(tmp, input + pos + count);
		str_copy(input, tmp);
		if (cursor_pos > strlen(input)) {
			cursor_pos = strlen(input);
		}
	}
}

void ui_inputline_e::insert(unsigned int pos, const char *s)
{
	if (pos <= strlen(input)) {
		char tmp[256];
		v_strncpy0(tmp, input, pos + 1);
		v_strncpy0(tmp + pos, s, sizeof(tmp) - pos);
		int n = strlen(tmp);
		if (n < 256) {
			v_strncpy0(tmp + n, input + pos, sizeof(tmp) - n);
		}
		set_input(tmp);
	}
}
