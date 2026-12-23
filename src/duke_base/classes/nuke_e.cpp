// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#pragma hdrstop
#include "game/gen/nuke_e.h"

const char *classname_nuke = "nuke";

nuke_e::nuke_e()
{
	fade_stretch = 1;
	fade_glow = 1;
	fade_alpha = 1;
	gravity_disabled = true;
}

const char *nuke_e::get_model_name()
{
	return "nuke";
}

unsigned long nuke_e::get_edit_color()
{
	return 0xff00ffff;
}

nuke_e::~nuke_e()
{
}

void nuke_e::init()
{
	class_132820::init();
	glow_shader = mm_precache("shaders/effects/nuke_flare.shd");
	if (model_inst) {
		int count = skmod_get_part_count(model_inst);
		for (int i = 0; i < count; i++) {
			skmod_set_color(model_inst, i, 0xffffffff);
			const char *part = skmod_get_part_name(model_inst, i);
			if (!stricmp(part, "nuke")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/nuke.shd", i);
			} else if (!stricmp(part, "nuke_glow_fan")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/nuke_glow_fan.shd", i);
			} else if (!stricmp(part, "nuke_glow_fx")) {
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/nuke_glow_fx.shd", i);
			}
		}
	}
}

void nuke_e::destroy()
{
	class_132820::destroy();
}

int nuke_e::pick_up(actor_player_e *player)
{
	if (fade_start == 0.0f) {
		player->sub_792f0(6, 0, 1, true, true);
	}
	return class_132820::pick_up(player);
}

void nuke_e::c_handler()
{
	class_132820::c_handler();
}

void nuke_e::set_alpha(unsigned char alpha)
{
	if (model_inst) {
		unsigned long white = (alpha << 24) | 0xffffff;
		unsigned long grey = 0xff000000 | (alpha << 16) | (alpha << 8) | alpha;
		int count = skmod_get_part_count(model_inst);
		for (int i = 0; i < count; i++) {
			const char *part = skmod_get_part_name(model_inst, i);
			if (!stricmp(part, "nuke")) {
				skmod_set_color(model_inst, i, white);
			} else {
				skmod_set_color(model_inst, i, grey);
			}
		}
	}
}
