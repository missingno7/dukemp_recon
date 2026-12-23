// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_femech3_e.h"
#include "game/gen/class_12bbc0.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"

extern const char *classname_actor_proj_fm_bolt2;

const char *classname_monst_femech3 = "monst_femech3";

void monst_femech3_e::set_alpha(float a1)
{
	if (death_type == 3) {
		class_12b838::set_alpha(a1);
	} else {
		set_brightness(a1);
	}
}

void monst_femech3_e::init()
{
	flags.gun_light = true;
	class_127ab0::init();
	gun_light->light->mass.color.set(50.0f, 50.0f, 255.0f);
	ranged_dist = 600.0f;
	melee_dist = 150.0f;
	run_chance = 65;
	idle_delay = 0.3f;
	melee_damage_type = 7;
	entity_t *v1 = srv_spawn_entity(server, classname_actor_proj_fm_bolt2, 0);
	if (v1) {
		v1->init();
		srv_kill(server, v1);
	}
}

void monst_femech3_e::vf_199(int a1)
{
	if (a1 == 27 || a1 == 33) {
		for (int i = 0; i < 3; i++)
			bolts[i].active = true;
		sub_33d50(0.6f, 6, 0);
		sub_33d50(0.3f, 5, 0);
	}
	class_127ab0::vf_199(a1);
}
