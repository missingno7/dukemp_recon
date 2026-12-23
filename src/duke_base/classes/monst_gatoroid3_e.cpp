// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_gatoroid3_e.h"
#include "p3/p3_collide.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_gatoroid3 = "monst_gatoroid3";

void monst_gatoroid3_e::init()
{
	class_1284e8::init();
	muzzle_right.set(8.0f, 17.6f, 36.0f);
	muzzle_right *= scale;
	muzzle_left.set(-10.4f, 17.6f, 36.0f);
	muzzle_left *= scale;
	casings = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	casings->set_name("casingdebris");
	casings->set_value("auto_reset", "true");
	casings->set_value("number_of_uses", "0");
	casings->set_value("type", "3");
	casings->set_value("start_active", "false");
	casings->sub_65780("force_multiplier", 1.0f);
	casings->sub_65780("amount_min", 1.0f);
	casings->sub_65780("amount_max", 1.0f);
	casings->sub_65780("scale_min", 1.0f);
	casings->sub_65780("scale_max", 1.0f);
	casings->sub_65780("flare_deg", 0.0f);
	casings->particles.sprite_width = 0.2f;
	casings->particles.sprite_height = 0.1f;
	casings->init();
	casing_offset.set(-20.0f, 23.0f, 6.0f);
	casing_right.set(-20.0f, 23.0f, 9.0f);
	casing_left.set(-20.0f, 23.0f, -16.0f);
	casing_dist = 0.0f;
	attach_model("standard_R", "weapon_right", "models/e02/monst/oozie_right.grn", "models/e02/monst/gatoroid_oozie.shd");
	attach_model("standard_L", "weapon_left", "models/e02/monst/oozie_left.grn", "models/e02/monst/gatoroid_oozie.shd");
	set_alpha(1.0f);
}

bool monst_gatoroid3_e::vf_145()
{
	bool result = false;
	bool under = false;
	if (player && player->on_ground && player->field_b7c == 3 && player->field_c10 != 4) {
		float d = (player->mass.r_position[1] - player->mass.dimensions[1]) - (mass.r_position[1] - mass.dimensions[1]);
		if (d > -1.0f && d < 1.0f)
			under = true;
	}
	if (!under)
		result = class_12b838::vf_145();
	return result;
}

void monst_gatoroid3_e::touch(colldesc_t *a1)
{
	if (a1->entity != player) {
		class_1284e8::touch(a1);
		return;
	}
	if (player && player->on_ground && player->field_b7c == 3 && player->field_c10 != 4) {
		float d = (player->mass.r_position[1] - player->mass.dimensions[1]) - (mass.r_position[1] - mass.dimensions[1]);
		if (d > -3.0f && d < 3.0f)
			return;
	}
	class_1284e8::touch(a1);
}

bool monst_gatoroid3_e::vf_202(int a1)
{
	bool result = false;
	if (anim == a1)
		return false;
	if (a1 < 60 && a1 != 18 && anim_handle && !skmod_anim_finished(model_inst, anim_handle)) {
		if (anim != 28)
			result = class_12b838::vf_202(a1);
		else if (!flags.idle_pending)
			result = true;
		return result;
	}
	return true;
}

void monst_gatoroid3_e::vf_175()
{
	if (state == 14) {
		next_anim = 28;
		return;
	}
	if (player->on_ground && !vf_156() && !vf_157()) {
		next_anim = 33;
		return;
	}
	sub_1d460();
}

void monst_gatoroid3_e::vf_170()
{
	if (anim == 0 || state == 1) {
		next_anim = 1;
	} else if (state == 2) {
		if (anim != 2 && anim != 3 && anim != 4) {
			int i = rand() % 99;
			if (i < 33)
				next_anim = 2;
			else if (i < 66)
				next_anim = 3;
			else
				next_anim = 4;
			if (vf_206()->get_anim(next_anim, 0))
				return;
		}
		next_anim = 1;
	} else if (state == 3 && next_anim != 41) {
		next_anim = 7;
	}
}
