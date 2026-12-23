// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_femechB_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femechB = "monst_femechB";

monst_femechB_e::monst_femechB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_femechB_e::init()
{
	monst_femech3_e::init();
}

monst_femechB_e::~monst_femechB_e()
{
}

void monst_femechB_e::destroy()
{
	class_127ab0::destroy();
}

void monst_femechB_e::s_handler()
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
