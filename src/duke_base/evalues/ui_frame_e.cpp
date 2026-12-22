// Property records of ui_frame_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_frame_e : public ui_view_e { public: static evalue_def_t evd_color, evd_corner, evd_vline, evd_hline, evd_vtip, evd_htip, evd_inside, evd_hrep, evd_vrep, evd_tile; };

static const float def_vrep = 1.0f;
static const float def_hrep = 1.0f;
static const uint def_color = 4294967295;
static const bool def_tile = true;

evalue_def_t ui_frame_e::evd_color = { ui_view_e::last_evalue_def(), "color", 0, &def_color, ET_U32, 0x0, 4, -1, 0x1e4, 0x209, -1, 0, ME_U32, 0 };
evalue_def_t ui_frame_e::evd_corner = { &ui_frame_e::evd_color, "corner", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_vline = { &ui_frame_e::evd_corner, "vline", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_hline = { &ui_frame_e::evd_vline, "hline", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_vtip = { &ui_frame_e::evd_hline, "vtip", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_htip = { &ui_frame_e::evd_vtip, "htip", 0, "", ET_STRING, 0x0, 4, -1, 0x1f8, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_inside = { &ui_frame_e::evd_htip, "inside", 0, "", ET_STRING, 0x0, 4, -1, 0x1fc, 0x209, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_frame_e::evd_hrep = { &ui_frame_e::evd_inside, "hrep", 0, &def_hrep, ET_REAL, 0x0, 4, -1, 0x200, 0x209, -1, 0, ME_REAL, 0 };
evalue_def_t ui_frame_e::evd_vrep = { &ui_frame_e::evd_hrep, "vrep", 0, &def_vrep, ET_REAL, 0x0, 4, -1, 0x204, 0x209, -1, 0, ME_REAL, 0 };
evalue_def_t ui_frame_e::evd_tile = { &ui_frame_e::evd_vrep, "tile", 0, &def_tile, ET_BOOL, 0x0, 1, -1, 0x208, 0x209, -1, 0, ME_BOOL, 0 };
