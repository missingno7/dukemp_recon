// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_hovermech1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_hovermech1 = "monst_hovermech1";

void monst_hovermech1_e::init()
{
	class_129970::init();
	click_delay = 5.0f;
	field_b60 = 0.6f;
	ranged_dist = 5.0f;
}

bool monst_hovermech1_e::vf_145()
{
	return false;
}

void monst_hovermech1_e::vf_186()
{
}
