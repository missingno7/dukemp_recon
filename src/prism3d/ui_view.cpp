// User interface component: properties and the functions that the program itself has. File name: ours.
// Names of the static variables in .bss: ours, chosen so that they give the original order (docs/linking.md); not evidence for the original names.
#include <stddef.h>
#include "prism3d/ui.h"
#include "prism3d/evalue_ops.h"

static const int def_id = -1;
static const bool def_dynamic_csystem = false;
static const int def_tab = -1;
static rect_t def_coords(0.0f, 128.0f, 0.0f, 32.0f);
static rect_t default_csystem(0.0f, 1024.0f, 0.0f, 768.0f);
static rect_t default_area(-1.0f, -2.0f, -3.0f, -4.0f);

evalue_def_t ui_view_e::evd_coords = { &entity_t::evd_run_visible, "coords", 0, &def_coords, ET_RECT, 0x0, 16, -1, offsetof(ui_view_e, coords), offsetof(ui_view_e, coords_flags), -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_area = { &ui_view_e::evd_coords, "area", 0, &default_area, ET_RECT, 0x0, 16, -1, offsetof(ui_view_e, area), offsetof(ui_view_e, area_flags), -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_csystem = { &ui_view_e::evd_area, "csystem", 0, &default_csystem, ET_RECT, 0x0, 16, -1, offsetof(ui_view_e, csystem), offsetof(ui_view_e, csystem_flags), -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_tooltip = { &ui_view_e::evd_csystem, "tooltip", 0, "", ET_STRING, 0x0, 128, -1, offsetof(ui_view_e, tooltip), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_view_e::evd_id = { &ui_view_e::evd_tooltip, "id", 0, &def_id, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_view_e, id), -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_view_e::evd_dynamic_csystem = { &ui_view_e::evd_id, "dynamic_csystem", 0, &def_dynamic_csystem, ET_BOOL, 0x0, 1, -1, offsetof(ui_view_e, dynamic_csystem), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t ui_view_e::evd_tab = { &ui_view_e::evd_dynamic_csystem, "tab", 0, &def_tab, ET_INT, 0x0, sizeof(int), -1, offsetof(ui_view_e, tab), offsetof(ui_view_e, tab_flags), -1, 0, ME_INT, 0 };

bool ui_view_e::is_active()
{
	return enabled;
}

bool ui_view_e::is_visible() const
{
	return visible;
}

bool ui_view_e::set_active(bool on)
{
	bool old = enabled;

	enabled = on;
	if (!on)
		set_input(false);
	return old;
}

bool ui_view_e::set_input(bool on)
{
	bool old = selected;

	selected = on;
	if (on != old) {
		if (window && (select_mode & 1)) {
			if (on)
				window->set_selected_view(this);
			else
				window->set_selected_view(0);
		}
		if (window && (select_mode & 2)) {
			if (selected)
				window->set_key_view(this);
			else if (!(select_mode & 8))
				window->set_key_view(0);
		}
		vf_80(this, !selected, 0, 0);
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
