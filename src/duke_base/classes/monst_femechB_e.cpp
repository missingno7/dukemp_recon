// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_femechB_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femechB = "monst_femechB";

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
