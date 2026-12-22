// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_femech1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femech1 = "monst_femech1";

void monst_femech1_e::init()
{
	class_127ab0::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	field_f00 = 40;
	field_f08 = 1;
	field_ef4 = 0.6f;
}
