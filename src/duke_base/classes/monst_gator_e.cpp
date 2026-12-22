// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/monst_gator_e.h"
#include "game/gen/class_12c940.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gator = "monst_gator";

monst_gator_e::monst_gator_e()
{
	field_b9c = 2;
}

monst_gator_e::~monst_gator_e()
{
}

void monst_gator_e::init()
{
	class_12c940::init();
}

void monst_gator_e::destroy()
{
	class_12c940::destroy();
}

void monst_gator_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
	} else {
		class_12b838::c_handler();
		if (pending_signal != SIG_term && !(field_b7c & 0x200)) {
			sub_37a70("sounds/e02/monst/gator.ogg", 5, 15);
		}
	}
}
