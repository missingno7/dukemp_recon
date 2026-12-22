// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_pig_e.h"
#include "game/gen/class_12c940.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_pig = "monst_pig";

void monst_pig_e::init()
{
	class_12c940::init();
}

void monst_pig_e::destroy()
{
	class_12c940::destroy();
}

monst_pig_e::monst_pig_e()
{
	field_b9c = 0;
}

monst_pig_e::~monst_pig_e()
{
}

void monst_pig_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
	} else {
		class_12b838::c_handler();
		if (pending_signal != SIG_term && !(field_b7c & 0x200)) {
			sub_37a70("sounds/e01/monst/pig.ogg", 5, 15);
		}
	}
}
