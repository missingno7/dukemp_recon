// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_menuitem_e.h"
#include "game/gen/game_module_t.h"


evalue_def_t ui_menuitem_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x235, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_s_pml = { &ui_menuitem_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x236, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_d_pml = { &ui_menuitem_e::evd_s_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x237, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_text = { &ui_menuitem_e::evd_d_pml, "text", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x234, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_menuitem_e::evd_commands = { &ui_menuitem_e::evd_text, "commands", 0, "", ET_STRING, 0x0, 4, 16, 0x1f4, -1, 0x238, 0, ME_DSTRING, 0 };
