// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_button_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>


evalue_def_t ui_button_e::evd_n_pml = { ui_view_e::last_evalue_def(), "n_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x248, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s_pml = { &ui_button_e::evd_n_pml, "s_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x249, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_s2_pml = { &ui_button_e::evd_s_pml, "s2_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1ec, 0x24a, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_d_pml = { &ui_button_e::evd_s2_pml, "d_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f0, 0x24b, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_p_pml = { &ui_button_e::evd_d_pml, "p_pml", 0, "", ET_STRING, 0x0, 4, -1, 0x1f4, 0x24c, -1, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_commands = { &ui_button_e::evd_p_pml, "commands", 0, "", ET_STRING, 0x0, 4, 16, 0x1f8, -1, 0x250, 0, ME_DSTRING, 0 };
evalue_def_t ui_button_e::evd_type = { &ui_button_e::evd_commands, "type", 0, "", ET_STRING, 0x0, 16, -1, offsetof(ui_button_e, type), -1, -1, 0, ME_STRING, 0 };

void ui_button_e::init()
{
	ui_view_e::init();
	if (!_stricmp(type, "check")) {
		field_258 = 1;
	} else {
		if (!_stricmp(type, "radio")) {
			field_258 = 2;
		}
	}
}

bool ui_button_e::vf_84()
{
	return field_254;
}

bool ui_button_e::vf_80(ui_view_e *view, int message, void *a3, void *a4)
{
	if (message == 1 && !field_258) {
		vf_85(0);
	}
	return ui_view_e::vf_80(view, message, a3, a4);
}
