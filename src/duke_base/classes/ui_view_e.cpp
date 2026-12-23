// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_view_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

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

ui_view_e::~ui_view_e()
{
}

void ui_view_e::vf_71()
{
	field_1e3 = false;
	sub_1151a0();
}

void ui_view_e::vf_69(rect_t *a1)
{
	vf_67(a1);
	vf_64(a1);
}

bool ui_view_e::is_enabled() const
{
	return field_1e1;
}

bool ui_view_e::is_visible() const
{
	return field_1e2;
}

bool ui_view_e::sub_114eb0()
{
	return field_1e0;
}

int ui_view_e::sub_115170()
{
	return id;
}

float ui_view_e::sub_115860(float a1)
{
	return (((csystem.r - csystem.l) * a1) * 0.5f);
}

float ui_view_e::sub_115880(float a1)
{
	return (((csystem.b - csystem.t) * a1) * -0.5f);
}

void ui_view_e::vf_76()
{
	field_1d1 = false;
	field_1d2 = false;
	field_1d0 = false;
	field_1d4 = 0;
	field_1d8 = 0;
	field_1dc = 0;
}
