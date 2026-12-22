// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/nuke_e.h"
#include "game/gen/game_module_t.h"

const char *classname_nuke = "nuke";

nuke_e::nuke_e()
{
	field_cb4 |= 7;
	gravity_disabled = true;
}

int nuke_e::vf_146()
{
	return -16711681;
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
