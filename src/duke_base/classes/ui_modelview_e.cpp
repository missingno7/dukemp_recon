// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_modelview_e.h"
#include "p3/if_pmd.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>


evalue_def_t ui_modelview_e::evd_model = { ui_view_e::last_evalue_def(), "model", 0, "", ET_PMD, 0x0, 64, -1, offsetof(ui_modelview_e, model), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_modelview_e::evd_skins = { &ui_modelview_e::evd_model, "skins", 0, "", ET_SHADER, 0x0, 64, 10, 0x224, -1, 0x4a4, 0, ME_STRING, 0 };

ui_modelview_e::~ui_modelview_e()
{
	sub_11d350();
}

void ui_modelview_e::sub_11d350()
{
	if (field_4a8) {
		pmd_free(field_4a8);
		field_4a8 = 0;
	}
}

void ui_modelview_e::vf_84(const char *a1)
{
	if (field_4a8) {
		pmd_play_idx(field_4a8, pmd_find_anim_name(field_4a8, a1), 1);
	}
}

void ui_modelview_e::handler()
{
	ui_view_e::handler();
	if (field_4a8) {
		pmd_update_time(field_4a8, server->loc_tdelta);
	}
}
