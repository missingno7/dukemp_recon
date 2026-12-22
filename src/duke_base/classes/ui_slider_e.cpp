// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_slider_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_action_on_drag = false;

evalue_def_t ui_slider_e::evd_background = { ui_view_e::last_evalue_def(), "background", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x1fc, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_s_pml = { &ui_slider_e::evd_background, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x1f9, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_n_pml = { &ui_slider_e::evd_s_pml, "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x1f8, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_p_pml = { &ui_slider_e::evd_n_pml, "p_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x1fb, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_d_pml = { &ui_slider_e::evd_p_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x1fa, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_slider_e::evd_action_on_drag = { &ui_slider_e::evd_d_pml, "action_on_drag", 0, &def_action_on_drag, ET_BOOL, 0x0, 1, -1, offsetof(ui_slider_e, action_on_drag), -1, -1, 0, ME_BOOL, 0 };
