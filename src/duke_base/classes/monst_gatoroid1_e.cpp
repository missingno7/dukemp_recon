// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_gatoroid1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gatoroid1 = "monst_gatoroid1";

void monst_gatoroid1_e::init()
{
	class_1284e8::init();
	melee_dist = -1.0f;
	moves.two_guns = false;
	attach_model("standard_R", "weapon_right", "models/e02/monst/dragon_right.grn", "models/e02/monst/gatoroid_dragon.shd");
	attach_model("standard_L", "weapon_left", "models/e02/monst/dragon_left.grn", "models/e02/monst/gatoroid_dragon.shd");
	set_alpha(1.0f);
}
