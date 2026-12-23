// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_slider_e.h"
#include "game/gen/game_module_t.h"
#include <string.h>
#include <math.h>
#include "game/gen/ui_window_e.h"
#include <stddef.h>

static const bool def_action_on_drag = false;

evalue_def_t ui_slider_e::evd_background = { ui_view_e::last_evalue_def(), "background", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x1fc, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_s_pml = { &ui_slider_e::evd_background, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x1f9, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_n_pml = { &ui_slider_e::evd_s_pml, "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x1f8, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_p_pml = { &ui_slider_e::evd_n_pml, "p_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x1fb, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_d_pml = { &ui_slider_e::evd_p_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x1fa, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_action_on_drag = { &ui_slider_e::evd_d_pml, "action_on_drag", 0, &def_action_on_drag, ET_BOOL, 0x0, 1, -1, offsetof(ui_slider_e, action_on_drag), -1, -1, 0, ME_BOOL, 0 };

ui_slider_e::ui_slider_e()
{
	type_user |= 0x20;
	action_on_drag = false;
	min_value = 0;
	position = 0.0f;
	field_2c8 = 0;
	field_2d8 = 0;
	field_2dc = false;
	n_pml_flags = 0;
	s_pml_flags = 0;
	d_pml_flags = 0;
	p_pml_flags = 0;
	background_flags = 0;
	max_value = 100;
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

void ui_slider_e::handler()
{
	ui_view_e::handler();
	if (field_2d8 && !window->is_visible()) {
		window->vf_92();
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

void ui_slider_e::vf_83(char flags)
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
