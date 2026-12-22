// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_rat_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_rat = "monst_rat";

void monst_rat_e::destroy()
{
	class_12c940::destroy();
}

monst_rat_e::monst_rat_e()
{
	monst_type = 1;
}

monst_rat_e::~monst_rat_e()
{
}

void monst_rat_e::init()
{
	class_12c940::init();
	field_b60 = 0.5f;
}
