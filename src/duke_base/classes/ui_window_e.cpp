// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ui_window_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>


evalue_def_t ui_window_e::evd_wclass = { ui_group_e::last_evalue_def(), "wclass", 0, "", ET_STRING, 0x0, 32, -1, offsetof(ui_window_e, wclass), -1, -1, 0, ME_STRING, 0 };

void ui_window_e::vf_90(int a1)
{
	field_214 = a1;
}

void ui_window_e::vf_91(int a1)
{
	field_218 = a1;
}

void ui_window_e::vf_92()
{
	field_218 = 0;
}

void ui_window_e::post_init()
{
	entity_t::post_init();
	sub_115c10(this);
}

void ui_window_e::init()
{
	ui_view_e::init();
	sub_1161e0(0);
}

void ui_window_e::vf_88(float a1, float a2)
{
	ui_view_e::vf_73((a1 - field_220), (a2 - field_224), 0);
	field_220 = a1;
	field_224 = a2;
}

void ui_window_e::vf_73(float a1, float a2, bool a3)
{
	ui_view_e::vf_73(a1, a2, 0);
	field_220 = (a1 + field_220);
	field_224 = (a2 + field_224);
}
