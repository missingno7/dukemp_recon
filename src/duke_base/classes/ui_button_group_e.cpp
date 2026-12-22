// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_button_group_e.h"
#include "game/gen/game_module_t.h"


evalue_def_t ui_button_group_e::evd_text = { ui_group_e::last_evalue_def(), "text", 0, "", ET_STRING, 0x0, 4, -1, 0x1e8, 0x1ec, -1, 0, ME_DSTRING, 0 };

void ui_button_group_e::vf_83(bool a1)
{
	ui_group_e::vf_83(a1);
	if ((char)a1 & 17) {
		field_1ed = false;
	}
}

entity_base_t *ui_button_group_e::sub_114270()
{
	return child_list;
}

void ui_button_group_e::init()
{
	ui_view_e::init();
}
