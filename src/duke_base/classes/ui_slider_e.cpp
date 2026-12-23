// Names: see the header.
#include "game/gen/ui_slider_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_asm.h"
#include "game/ui_event.h"
#include "game/api.h"
#include "p3/p3_system.h"
#include "p3/p3_containers.h"
#include <string.h>
#include <math.h>
#include "game/gen/ui_window_e.h"
#include <stddef.h>
#include "game/ui_draw.h"

static const bool def_action_on_drag = false;

evalue_def_t ui_slider_e::evd_background = { ui_view_e::last_evalue_def(), "background", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_slider_e, background), offsetof(ui_slider_e, background_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_s_pml = { &ui_slider_e::evd_background, "s_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_slider_e, s_pml), offsetof(ui_slider_e, s_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_n_pml = { &ui_slider_e::evd_s_pml, "n_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_slider_e, n_pml), offsetof(ui_slider_e, n_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_p_pml = { &ui_slider_e::evd_n_pml, "p_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_slider_e, p_pml), offsetof(ui_slider_e, p_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_d_pml = { &ui_slider_e::evd_p_pml, "d_pml", 0, "", ET_STRING, 0x0, sizeof(dstring_t), -1, offsetof(ui_slider_e, d_pml), offsetof(ui_slider_e, d_pml_flags), -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_action_on_drag = { &ui_slider_e::evd_d_pml, "action_on_drag", 0, &def_action_on_drag, ET_BOOL, 0x0, 1, -1, offsetof(ui_slider_e, action_on_drag), -1, -1, 0, ME_BOOL, 0 };

ui_slider_e::ui_slider_e()
{
	type_user |= 0x20;
	action_on_drag = false;
	min_value = 0;
	position = 0.0f;
	vertical = 0;
	field_2d8 = 0;
	field_2dc = false;
	n_pml_flags = 0;
	s_pml_flags = 0;
	d_pml_flags = 0;
	p_pml_flags = 0;
	background_flags = 0;
	max_value = 100;
}

evalue_def_t *ui_slider_e::get_evalue_root()
{
	return &evd_action_on_drag;
}

const char *ui_slider_e::get_classname()
{
	return "ui_slider";
}

void ui_slider_e::vf_70()
{
	ui_view_e::vf_70();
	rect_t at;
	if (!(window && window->field_20c) && !field_2dc) {
		ui_set_pml_ref(this);
		pml_set_bounds(&screen_coords);
		pml_get_bounds(s_pml.get_text(), &handle);
		rect_t bounds = handle;
		pml_get_bounds(n_pml.get_text(), &handle);
		bounds.unite(&handle);
		pml_get_bounds(p_pml.get_text(), &handle);
		bounds.unite(&handle);
		track = screen_coords;
		handle = bounds;
		to_csystem(&track);
		to_csystem(&handle);
		if (track.height() > track.width()) {
			vertical = 1;
			track_length = (int)fabs(track.height() - handle.height());
		} else {
			track_length = (int)fabs(track.width() - handle.width());
		}
		field_2dc = true;
		if (!area_set) {
			ui_set_pml_ref(this);
			pml_set_bounds(&screen_coords);
			rect_t other;
			pml_get_bounds(background.get_text(), &bounds);
			if (vertical) {
				get_moved_coords(&at, 0.0f, track_length * position);
			} else {
				get_moved_coords(&at, track_length * position, 0.0f);
			}
			pml_set_bounds(&at);
			pml_get_bounds(p_pml.get_text(), &other);
			bounds.unite(&other);
			pml_get_bounds(n_pml.get_text(), &other);
			bounds.unite(&other);
			pml_get_bounds(s_pml.get_text(), &other);
			bounds.unite(&other);
			screen_area = bounds;
			area.l = csystem_width(screen_area.l - screen_coords.l) + coords.l;
			area.r = csystem_width(screen_area.width()) + area.l;
			area.b = csystem_height(screen_area.b - screen_coords.b) + coords.b;
			area.t = csystem_height(screen_area.height()) + area.b;
		}
	}
	if (!is_visible()) {
		return;
	}
	if (dynamic_csystem || !(cached[0] && cached[1] && cached[2] && cached[3] && cached[4])) {
		ui_set_pml_ref(this);
		if (dynamic_csystem || !cached[4]) {
			pml_set_bounds(&screen_coords);
			pml_render(background.get_text());
			pml_buffer_get(&buffers[4]);
			cached[4] = true;
		}
		if (dynamic_csystem || !cached[0]) {
			pml_set_bounds(&screen_coords);
			pml_render(n_pml.get_text());
			pml_buffer_get(&buffers[0]);
			cached[0] = true;
		}
		if (dynamic_csystem || !cached[1]) {
			pml_set_bounds(&screen_coords);
			pml_render(s_pml.get_text());
			pml_buffer_get(&buffers[1]);
			cached[1] = true;
		}
		if (dynamic_csystem || !cached[2]) {
			pml_set_bounds(&screen_coords);
			pml_render(p_pml.get_text());
			pml_buffer_get(&buffers[2]);
			cached[2] = true;
		}
		if (dynamic_csystem || !cached[3]) {
			pml_set_bounds(&screen_coords);
			pml_render(d_pml.get_text());
			pml_buffer_get(&buffers[3]);
			cached[3] = true;
		}
	}
	pml_buffer_flush(&buffers[4], 0.0f, 0.0f);
	if (vertical) {
		get_moved_coords(&at, 0.0f, track_length * position);
	} else {
		get_moved_coords(&at, track_length * position, 0.0f);
	}
	if (!is_enabled()) {
		pml_buffer_flush(&buffers[3], at.l - screen_coords.l, at.t - screen_coords.t);
	} else if (field_2d8) {
		pml_buffer_flush(&buffers[2], at.l - screen_coords.l, at.t - screen_coords.t);
	} else if (is_selected()) {
		pml_buffer_flush(&buffers[1], at.l - screen_coords.l, at.t - screen_coords.t);
	} else {
		pml_buffer_flush(&buffers[0], at.l - screen_coords.l, at.t - screen_coords.t);
	}
}

int ui_slider_e::vf_87()
{
	return (int)floor((max_value - min_value) * position + min_value + 0.5f);
}

int ui_slider_e::vf_84(int value)
{
	int old = vf_87();
	position = (float)(value - min_value) / (float)(max_value - min_value);
	return old;
}

int ui_slider_e::vf_85(int value)
{
	int old = min_value;
	min_value = value;
	return old;
}

int ui_slider_e::vf_86(int value)
{
	int old = max_value;
	max_value = value;
	return old;
}

void ui_slider_e::vf_78(ui_event_t *e)
{
	ui_view_e::vf_78(e);
	if (!window || !window->field_20c) {
		if (e->type == 1 && field_2d8) {
			float x = e->pointer.x;
			float y = e->pointer.y;
			if (!(x >= screen_area.l && x <= screen_area.r && y >= screen_area.b && y <= screen_area.t)) {
				bool moved = mouse_x != e->pointer.x || mouse_y != e->pointer.y;
				mouse_x = e->pointer.x;
				mouse_y = e->pointer.y;
				mouse_buttons = e->pointer.button;
				if (moved) {
					vf_80(this, 0x37, &mouse_x, &mouse_y);
				}
				if (mouse_buttons) {
					if (e->pointer.down) {
						vf_80(this, 0x32, &mouse_buttons, 0);
					} else {
						vf_80(this, 0x33, &mouse_buttons, 0);
					}
				}
				return;
			}
		}
		if (!is_selected()) {
			return;
		}
		int value;
		if ((vertical && (ui_get_ctrlcallback()(e) & 0x10)) || (ui_get_ctrlcallback()(e) & 4)) {
			if (min_value < max_value) {
				value = vf_87() - 1;
				if (min_value > value) {
					value = min_value;
				}
			} else {
				value = vf_87() + 1;
				if (min_value < value)
					value = min_value;
			}
			vf_84(value);
			int now = vf_87();
			vf_80(this, 5, &now, 0);
		} else {
			if ((vertical && (ui_get_ctrlcallback()(e) & 0x20)) || (ui_get_ctrlcallback()(e) & 8)) {
				if (min_value < max_value) {
					value = vf_87() + 1;
					if (max_value < value) {
						value = max_value;
					}
				} else {
					value = vf_87() - 1;
					if (max_value > value) {
						value = max_value;
					}
				}
			} else {
				return;
			}
			vf_84(value);
			int now = vf_87();
			vf_80(this, 5, &now, 0);
		}
	}
}

void ui_slider_e::handler()
{
	ui_view_e::handler();
	if (field_2d8 && !window->is_visible()) {
		window->clear_mouse_view();
		int value = vf_87();
		vf_80(this, 5, &value, 0);
		field_2d8 = 0;
	}
	if ((n_pml_flags & 4) || (s_pml_flags & 4) || (p_pml_flags & 4) || (d_pml_flags & 4) || (background_flags & 4)) {
		n_pml_flags &= ~4;
		s_pml_flags &= ~4;
		p_pml_flags &= ~4;
		d_pml_flags &= ~4;
		background_flags &= ~4;
		vf_83(0x10);
	}
}

bool ui_slider_e::vf_80(ui_view_e *view, int message, void *data, void *extra)
{
	bool result = ui_view_e::vf_80(view, message, data, extra);
	if (view == this) {
		if (message == 0x32) {
			if (mouse_buttons & 1) {
				field_2d8 = 1;
				drag(mouse_x, mouse_y);
				window->set_mouse_view(this);
				vf_80(this, 6, 0, 0);
			}
		} else if (message == 0x33) {
			if (mouse_buttons & 1) {
				if (field_2d8) {
					window->clear_mouse_view();
					vf_80(this, 7, 0, 0);
					int value = vf_87();
					vf_80(this, 5, &value, 0);
				}
				field_2d8 = 0;
			}
		} else if (message == 0x37) {
			if (field_2d8) {
				drag(mouse_x, mouse_y);
			}
		}
	}
	return result;
}

static inline float interpolate(int base, int range, float t)
{
	return range * t + base;
}

// The value that belongs to a distance along the track. Name ours.
inline int ui_slider_e::value_at(int pos)
{
	if (pos < 0) {
		pos = 0;
	}
	if (pos > track_length) {
		pos = track_length;
	}
	return round_int(interpolate(min_value, max_value - min_value, (float)pos / track_length));
}

// The handle follows the mouse, given in normalized screen coordinates.
void ui_slider_e::drag(float x, float y)
{
	rect_t point;
	point.l = 0.0f;
	point.r = x;
	point.t = y;
	point.b = 0.0f;
	to_csystem(&point);
	if (vertical) {
		vf_84(value_at((int)(point.t - track.t)));
	} else {
		vf_84(value_at((int)(point.r - track.l)));
	}
	if (action_on_drag) {
		int now = vf_87();
		vf_80(this, 5, &now, 0);
	}
}

bool ui_slider_e::vf_72(const char *command)
{
	bool handled = ui_view_e::vf_72(command);
	if (handled) {
		return handled;
	}
	arg_t args;
	args.separate(command, ' ', -1, true, false);
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "set_value")) {
		vf_84(v_atoi(args.argv[2]));
		return true;
	}
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "set_min")) {
		vf_85(v_atoi(args.argv[2]));
		return true;
	}
	if (args.argc == 3 && (!stricmp(args.argv[0], name) || get_id() == v_atoi(args.argv[0])) && !stricmp(args.argv[1], "set_max")) {
		vf_86(v_atoi(args.argv[2]));
		return true;
	}
	return false;
}

void ui_slider_e::vf_83(int flags)
{
	if (flags & 0x1d) {
		field_2dc = false;
	}
	if (flags & 0x11) {
		for (int i = 0; i < 5; i++) {
			cached[i] = false;
		}
	}
	ui_view_e::vf_83(flags);
}
