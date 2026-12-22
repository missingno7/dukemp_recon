// Property records of ui_slider_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_slider_e : public ui_view_e { public: static evalue_def_t evd_background, evd_s_pml, evd_n_pml, evd_p_pml, evd_d_pml, evd_action_on_drag; };

static const bool def_action_on_drag = false;

evalue_def_t ui_slider_e::evd_background = { ui_view_e::last_evalue_def(), "background", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x1fc, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_s_pml = { &ui_slider_e::evd_background, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x1f9, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_n_pml = { &ui_slider_e::evd_s_pml, "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x1f8, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_p_pml = { &ui_slider_e::evd_n_pml, "p_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x1fb, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_d_pml = { &ui_slider_e::evd_p_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x1fa, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_action_on_drag = { &ui_slider_e::evd_d_pml, "action_on_drag", 0, &def_action_on_drag, ET_BOOL, 0x0, 1, -1, 0x1fd, -1, -1, 0, ME_BOOL, 0 };
