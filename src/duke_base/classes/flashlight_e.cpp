// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/flashlight_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/actor_explo_e.h"

const char *classname_flashlight = "flashlight";

flashlight_e::flashlight_e()
{
	glopp = 0;
	explosion = 0;
}

flashlight_e::~flashlight_e()
{
	if (glopp) {
		glopp->field_c44 = 0;
		glopp = 0;
	}
	if (explosion) {
		explosion->light = 0;
		explosion = 0;
	}
}

void flashlight_e::destroy()
{
	light_e::destroy();
	if (glopp) {
		glopp->field_c44 = 0;
		glopp = 0;
	}
	if (explosion) {
		explosion->light = 0;
		explosion = 0;
	}
}
