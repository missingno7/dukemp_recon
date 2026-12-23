// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/nuke_e.h"
#include "game/gen/game_module_t.h"

const char *classname_nuke = "nuke";

nuke_e::nuke_e()
{
	fade_stretch = 1;
	fade_glow = 1;
	fade_alpha = 1;
	gravity_disabled = true;
}

unsigned long nuke_e::get_edit_color()
{
	return 0xff00ffff;
}

nuke_e::~nuke_e()
{
}

void nuke_e::destroy()
{
	class_132820::destroy();
}

void nuke_e::c_handler()
{
	class_132820::c_handler();
}
