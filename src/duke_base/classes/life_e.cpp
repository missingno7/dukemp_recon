// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#pragma hdrstop
#include "game/gen/life_e.h"

const char *classname_life = "life";

life_e::life_e()
{
	gravity_disabled = true;
	vf_98(vec3_t(24.0f, 24.0f, 24.0f));
}

const char *life_e::get_model_name()
{
	return "life";
}

unsigned long life_e::get_edit_color()
{
	return 0xff663333;
}

life_e::~life_e()
{
}

int life_e::pick_up(actor_player_e *player)
{
	player->sub_792f0(4, 0, 0, true, true);
	return class_132820::pick_up(player);
}

void life_e::init()
{
	class_132820::init();
	if (model_inst) {
		int count = skmod_get_part_count(model_inst);
		for (int i = 0; i < count; i++) {
			const char *part = skmod_get_part_name(model_inst, i);
			if (!stricmp(part, "light")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/life_light_fx.shd", i);
			} else if (!stricmp(part, "dna")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/life_dna_fx.shd", i);
			} else if (!stricmp(part, "holo")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/life_holo.shd", i);
			} else if (!stricmp(part, "hover")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/life.shd", i);
			}
		}
	}
}
