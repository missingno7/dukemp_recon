// Property records of ui_button_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_button_e : public ui_view_e { public: static evalue_def_t evd_n_pml, evd_s_pml, evd_s2_pml, evd_d_pml, evd_p_pml, evd_commands, evd_type; };


evalue_def_t ui_button_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x248, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s_pml = { &ui_button_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x249, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s2_pml = { &ui_button_e::evd_s_pml, "s2_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x24a, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_d_pml = { &ui_button_e::evd_s2_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x24b, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_p_pml = { &ui_button_e::evd_d_pml, "p_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x24c, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_commands = { &ui_button_e::evd_p_pml, "commands", 0, "", ET_STRING, 0x0, 4, 16, 0x1f8, -1, 0x250, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_type = { &ui_button_e::evd_commands, "type", 0, "", ET_STRING, 0x0, 16, -1, 0x238, -1, -1, 0, ME_STRING, 0 };
