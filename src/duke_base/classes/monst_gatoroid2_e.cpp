// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_gatoroid2_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gatoroid2 = "monst_gatoroid2";

void monst_gatoroid2_e::init()
{
	class_1284e8::init();
	muzzle_right.set(8.9f, 12.12f, 35.71f);
	muzzle_right *= scale;
	muzzle_left.set(-11.61f, 12.12f, 16.07f);
	muzzle_left *= scale;
	melee_dist = -1.0f;
	moves.two_guns = false;
	attach_model("standard_R", "weapon_right", "models/e02/monst/dragon_right.grn", "models/e02/monst/gatoroid_dragon.shd");
	attach_model("standard_L", "weapon_left", "models/e02/monst/dragon_left.grn", "models/e02/monst/gatoroid_dragon.shd");
	set_alpha(1.0f);
}
