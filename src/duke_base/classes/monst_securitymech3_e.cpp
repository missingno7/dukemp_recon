// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_securitymech3_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_smech_r_e.h"

const char *classname_monst_securitymech3 = "monst_securitymech3";

void monst_securitymech3_e::init()
{
	class_12b4d8::init();
	gun_rate = attack_rate;
	rocket_rate = attack_rate + 3.0f;
	field_f14 = 3;
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_smech_r.sc", "smech_r"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_smech_r_no_light.sc", "smech_r"));
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_smech_r_no_light.sc", "smech_r"));
}

void monst_securitymech3_e::vf_186()
{
	if (player && get_world_pos().dist_squared(player->get_world_pos()) < 300.0f * 300.0f) {
		class_12b4d8::vf_186();
		attack_rate = gun_rate;
		return;
	}
	for (int i = 0; i < 3; i++) {
		actor_proj_smech_r_e *rocket;
		if (i == 0)
			rocket = (actor_proj_smech_r_e *)srv_spawn_script(server, "scripts/proj/proj_smech_r.sc", "smech_r");
		else
			rocket = (actor_proj_smech_r_e *)srv_spawn_script(server, "scripts/proj/proj_smech_r_no_light.sc", "smech_r");
		if (rocket) {
			vec3_t direction;
			ypr_2_cartes(&direction, mass.c_rotation);
			rocket->spiral_angle = i * 120.0f;
			rocket->damage = 5.0f;
			mass.axial.matrix.mult_point(&rocket->mass.r_position, rocket->mass.r_position);
			rocket->path_position = get_world_pos();
			rocket->apply_acceleration(direction * 800.0f);
			rocket->sub_39000(this, 5.0f, true, false);
			rocket->sub_39980(this);
			attack_rate = rocket_rate;
		}
	}
}
