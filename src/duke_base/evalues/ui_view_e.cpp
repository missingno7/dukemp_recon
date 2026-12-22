// Property records of ui_view_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class ui_view_e : public entity_t { public: static evalue_def_t evd_coords, evd_area, evd_csystem, evd_tooltip, evd_id, evd_dynamic_csystem, evd_tab; };

static const int def_id = -1;
static const bool def_dynamic_csystem = false;
static const int def_tab = -1;
static rect_t def_coords(0.0f, 128.0f, 0.0f, 32.0f);
static rect_t def_csystem(0.0f, 1024.0f, 0.0f, 768.0f);
static rect_t def_area(-1.0f, -2.0f, -3.0f, -4.0f);

evalue_def_t ui_view_e::evd_coords = { entity_t::last_evalue_def(), "coords", 0, &def_coords, ET_RECT, 0x0, 16, -1, 0xf4, 0x19a, -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_area = { &ui_view_e::evd_coords, "area", 0, &def_area, ET_RECT, 0x0, 16, -1, 0x104, 0x19b, -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_csystem = { &ui_view_e::evd_area, "csystem", 0, &def_csystem, ET_RECT, 0x0, 16, -1, 0xe4, 0x199, -1, 0, ME_RECT, 0 };
evalue_def_t ui_view_e::evd_tooltip = { &ui_view_e::evd_csystem, "tooltip", 0, "", ET_STRING, 0x0, 128, -1, 0x119, -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_view_e::evd_id = { &ui_view_e::evd_tooltip, "id", 0, &def_id, ET_INT, 0x0, sizeof(int), -1, 0x1a4, -1, -1, 0, ME_INT, 0 };
evalue_def_t ui_view_e::evd_dynamic_csystem = { &ui_view_e::evd_id, "dynamic_csystem", 0, &def_dynamic_csystem, ET_BOOL, 0x0, 1, -1, 0x118, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t ui_view_e::evd_tab = { &ui_view_e::evd_dynamic_csystem, "tab", 0, &def_tab, ET_INT, 0x0, sizeof(int), -1, 0x114, 0x19c, -1, 0, ME_INT, 0 };
