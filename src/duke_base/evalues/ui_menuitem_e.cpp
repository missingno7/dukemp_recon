// Property records of ui_menuitem_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_menuitem_e : public ui_view_e { public: static evalue_def_t evd_n_pml, evd_s_pml, evd_d_pml, evd_text, evd_commands; };


evalue_def_t ui_menuitem_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x235, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_s_pml = { &ui_menuitem_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x236, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_d_pml = { &ui_menuitem_e::evd_s_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x237, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_text = { &ui_menuitem_e::evd_d_pml, "text", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x234, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_commands = { &ui_menuitem_e::evd_text, "commands", 0, "", ET_STRING, 0x0, 4, 16, 0x1f4, -1, 0x238, 0, ME_DSTRING, 0 };
