// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_ratoidB_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_ratoidB = "monst_ratoidB";

monst_ratoidB_e::monst_ratoidB_e()
{
	field_b7c |= 0x3000000;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_ratoidB_e::init()
{
	monst_ratoid3_e::init();
}

monst_ratoidB_e::~monst_ratoidB_e()
{
}

void monst_ratoidB_e::destroy()
{
	monst_ratoid3_e::destroy();
}

void monst_ratoidB_e::c_handler()
{
	class_12b838::c_handler();
}

void monst_ratoidB_e::vf_153()
{
	if (field_c68 != 13 && field_c68 != 14 && field_b94 != 12 && field_b94 != 13) {
		field_b7c |= 2;
	}
}

void monst_ratoidB_e::vf_214()
{
	srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
}

bool monst_ratoidB_e::vf_162()
{
	return true;
}
