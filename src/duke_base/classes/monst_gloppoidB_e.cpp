// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_gloppoidB_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gloppoidB = "monst_gloppoidB";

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
