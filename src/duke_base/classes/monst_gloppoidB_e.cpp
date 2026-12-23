// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/menu_command.h"
#include "game/gen/monst_gloppoidB_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gloppoidB = "monst_gloppoidB";

monst_gloppoidB_e::monst_gloppoidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_gloppoidB_e::init()
{
	monst_gloppoid3_e::init();
}

monst_gloppoidB_e::~monst_gloppoidB_e()
{
}

void monst_gloppoidB_e::destroy()
{
	class_128f48::destroy();
}

void monst_gloppoidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
	} else {
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}
