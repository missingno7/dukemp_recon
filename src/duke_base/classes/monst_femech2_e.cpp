// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_femech2_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_femech2 = "monst_femech2";

void monst_femech2_e::init()
{
	class_127ab0::init();
	ranged_dist = 1.0f;
	melee_dist = 150.0f;
	run_chance = 50;
	melee_damage_type = 7;
	explosion_part = 0.3f;
	entity_t *v1 = srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (v1) {
		v1->init();
		srv_kill(server, v1);
	}
}
