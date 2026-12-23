// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_femech1_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femech1 = "monst_femech1";

void monst_femech1_e::init()
{
	class_127ab0::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	run_chance = 40;
	melee_damage_type = 1;
	explosion_part = 0.6f;
}
