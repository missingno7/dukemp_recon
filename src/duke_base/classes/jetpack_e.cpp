// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#pragma hdrstop
#include "game/gen/jetpack_e.h"

const char *classname_jetpack = "jetpack";

jetpack_e::jetpack_e()
{
	vf_98(vec3_t(32.0f, 32.0f, 32.0f));
	stays = 1;
}

jetpack_e::~jetpack_e()
{
}

const char *jetpack_e::get_model_name()
{
	return "jetpack";
}

int jetpack_e::pick_up(actor_player_e *player)
{
	player->sub_792f0(9, 0, 0, true, true);
	return class_132820::pick_up(player);
}

void jetpack_e::c_handler()
{
	class_132820::c_handler();
	if (pick_up_time > 0.0f && get_time() - pick_up_time > max_power[0]) {
		if (respawn_state == 0) {
			start_respawn();
		} else if (respawn_state == 2) {
			appear();
			pick_up_time = 0.0f;
		}
	}
}

void jetpack_e::init()
{
	class_132820::init();
	if (model_inst) {
		int count = skmod_get_part_count(model_inst);
		for (int i = 0; i < count; i++) {
			const char *part = skmod_get_part_name(model_inst, i);
			if (!stricmp(part, "j_flame")) {
				skmod_set_part_visible(model_inst, i, false);
			} else if (stricmp(part, "cover_b1") && stricmp(part, "cover_b2") && stricmp(part, "cover_b3")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/jetpack.shd", i);
			} else {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/jetpack_cover.shd", i);
			}
		}
	}
}

unsigned long jetpack_e::get_edit_color()
{
	return 0xff663333;
}


