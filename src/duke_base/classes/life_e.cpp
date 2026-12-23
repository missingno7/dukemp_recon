// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/life_e.h"
#include "game/gen/game_module_t.h"

const char *classname_life = "life";

unsigned long life_e::get_edit_color()
{
	return 0xff663333;
}

life_e::~life_e()
{
}
