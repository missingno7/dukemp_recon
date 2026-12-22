// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_text_e.h"
#include "game/gen/game_module_t.h"


evalue_def_t ui_text_e::evd_text = { ui_view_e::last_evalue_def(), "text", 0, "", ET_STRING, 0x0, 4, -1, 0x1e4, 0x1e8, -1, 0, ME_DSTRING, 0 };

void ui_text_e::init()
{
	ui_view_e::init();
}

void ui_text_e::vf_83(char flags)
{
	if (flags & 17) {
		field_1e9 = false;
	}
	ui_view_e::vf_83(flags);
}
