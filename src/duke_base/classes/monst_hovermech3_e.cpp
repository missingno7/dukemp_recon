// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/gen/monst_hovermech3_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_laser_bolt_e.h"
#include "game/gen/actor_debris_e.h"

const char *classname_monst_hovermech3 = "monst_hovermech3";

void monst_hovermech3_e::init()
{
	class_129970::init();
	click_delay = 2.0f;
	actor_debris_e *casing = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (casing) {
		casing->sub_655b0("casing");
		casing->amount_min = 1;
		casing->amount_max = 1;
		casing->field_c0c = 1.0f;
		casing->field_c10 = 1.0f;
		casing->flare_degree = 0.0f;
		casing->force_multiplier = 2.0f;
		casing->number_of_uses = 0;
		casing->auto_reset = true;
		casing->start_active = false;
		casing->particles.sprite_width = 0.4f;
		casing->particles.sprite_height = 0.25f;
		casing->field_c24 = false;
		casing->sub_66250("shaders/particles/hovermech_bullet_casing.shd");
		casing->init();
		casing->sub_8b520(this);
	}
	height_factor = 0.65f;
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_laser_bolt.sc", "laser-bolt"));
}

void monst_hovermech3_e::vf_186()
{
	if (model_inst) {
		vec3_t direction;
		ypr_2_cartes(&direction, mass.c_rotation);
		actor_proj_laser_bolt_e *bolt = (actor_proj_laser_bolt_e *)srv_spawn_script(server, "scripts/proj/proj_laser_bolt.sc", "laser-bolt");
		if (bolt) {
			bolt->damage = damage_ranged;
			int bone = skmod_get_bone_index(model_inst, "hover_barrels");
			matrix_t m;
			skmod_get_bone_transform(model_inst, bone, &m);
			vec3_t position(0.0f, -2.0f, 0.0f);
			m.mult_point(&position);
			mass.axial.matrix.mult_point(&position);
			bolt->mass.r_position = position;
			bolt->mass.c_rotation = mass.c_rotation;
			bolt->mass.position_velocity = direction * 1000.0f;
			bolt->sub_39000(this, 10.0f, true, true);
			bolt->vf_131("beam_length", 60.0f);
			bolt->vf_131("update", 1.0f);
			if (bolt->beam.shader)
				ci_dec_refs(bolt->beam.shader);
			bolt->beam.shader = 0;
			bolt->beam.shader = mm_precache("shaders/particles/proj_laserbolt_hm3.shd");
			direction = direction * -1.0f;
			vec3_t rotation(0.0f, 0.0f, 1.0f);
			vec3_t turn(60.0f, rand() % 5 + 15.0f, 0.0f);
			rotation.rotate(turn);
			cartes_2_ypr(&turn, direction);
			rotation.rotate(turn);
			cartes_2_ypr(&rotation, rotation);
			sub_22c70(position, rotation);
			snd_position(attack_sound, mass.r_position);
			snd_play(attack_sound);
		}
	}
}

bool monst_hovermech3_e::vf_156()
{
	if (player && mass.r_position[1] - 10.0f < player->mass.r_position[1] - player->mass.dimensions_yred + (player->mass.dimensions[1] - player->mass.dimensions_yred) * 0.5f)
		return true;
	return false;
}

bool monst_hovermech3_e::vf_157()
{
	if (player && mass.r_position[1] - 10.0f > player->mass.r_position[1] - player->mass.dimensions_yred + (player->mass.dimensions[1] - player->mass.dimensions_yred) * 0.8f)
		return true;
	return false;
}
