// User interface component: properties and the functions that the program itself has. File name: ours.
#include <stddef.h>
#include "prism3d/ui.h"
#include "prism3d/evalue_ops.h"

static const int def_id = -1;
static const bool def_dynamic_csystem = false;
static const int def_tab = -1;
static rect_t def_coords(0.0f, 128.0f, 0.0f, 32.0f);
static rect_t def_csystem(0.0f, 1024.0f, 0.0f, 768.0f);
static rect_t def_area(-1.0f, -2.0f, -3.0f, -4.0f);

evalue_def_t ui_view_e::evd_coords = { &entity_t::evd_run_visible, "coords", 0, &def_coords, ET_RECT, 0x0, 16, -1, 0xf4, 0x19a, -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_area = { &ui_view_e::evd_coords, "area", 0, &def_area, ET_RECT, 0x0, 16, -1, 0x104, 0x19b, -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_csystem = { &ui_view_e::evd_area, "csystem", 0, &def_csystem, ET_RECT, 0x0, 16, -1, 0xe4, 0x199, -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_tooltip = { &ui_view_e::evd_csystem, "tooltip", 0, "", ET_STRING, 0x0, 128, -1, offsetof(ui_view_e, tooltip), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_view_e::evd_id = { &ui_view_e::evd_tooltip, "id", 0, &def_id, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_view_e, id), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_view_e::evd_dynamic_csystem = { &ui_view_e::evd_id, "dynamic_csystem", 0, &def_dynamic_csystem, ET_BOOL, 0x0, 1, -1, offsetof(ui_view_e, dynamic_csystem), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t ui_view_e::evd_tab = { &ui_view_e::evd_dynamic_csystem, "tab", 0, &def_tab, ET_INT, 0x0, sizeof(int), -1, 0x114, 0x19c, -1, 0, ME_INT, 0 };

bool ui_view_e::is_active()
{
	return field_1e1;
}

bool ui_view_e::is_visible() const
{
	return field_1e2;
}

bool ui_view_e::set_active(bool on)
{
	bool old = field_1e1;

	field_1e1 = on;
	if (!on)
		set_input(false);
	return old;
}

bool ui_view_e::set_input(bool on)
{
	bool old = field_1e0;

	field_1e0 = on;
	if (on != old) {
		if (window && (field_1a8 & 1)) {
			if (on)
				window->vf_89((int)this);
			else
				window->vf_89(0);
		}
		if (window && (field_1a8 & 2)) {
			if (field_1e0)
				window->vf_90((int)this);
			else if (!(field_1a8 & 8))
				window->vf_90(0);
		}
		vf_80(this, !field_1e0, 0, 0);
	}
	return old;
}

float ui_view_e::from_x(float x)
{
	return x * 2.0f / (csystem.r - csystem.l);
}

float ui_view_e::from_y(float y)
{
	return y * -2.0f / (csystem.b - csystem.t);
}
