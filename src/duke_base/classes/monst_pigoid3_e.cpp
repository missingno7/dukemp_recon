// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_pigoid3_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_proj_bullet_e.h"

const char *classname_monst_pigoid3 = "monst_pigoid3";

void monst_pigoid3_e::init()
{
	class_129cd8::init();
	attacks.count = 9;
	attacks.list[0].kneel = false;
	attacks.list[1].kneel = true;
	attacks.list[2].kneel = false;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = false;
	attacks.list[5].kneel = true;
	attacks.list[6].kneel = false;
	attacks.list[7].kneel = true;
	attacks.list[8].kneel = false;
	attacks.list[0].shots = 3;
	attacks.list[1].shots = 3;
	attacks.list[2].shots = 6;
	attacks.list[3].shots = 3;
	attacks.list[4].shots = 3;
	attacks.list[5].shots = 3;
	attacks.list[6].shots = 6;
	attacks.list[7].shots = 3;
	attacks.list[8].shots = 3;
	casing_offset_high.set(-28.75f, 6.25f, -12.5f);
	casing_offset_low.set(-20.0f, -18.75f, -12.5f);
	flash_vertices[0].set(0.0f, 23.0f, -23.0f);
	flash_vertices[1].set(0.0f, 23.0f, 23.0f);
	flash_vertices[2].set(0.0f, -23.0f, -23.0f);
	flash_vertices[3].set(0.0f, 23.0f, 23.0f);
	flash_vertices[4].set(0.0f, -23.0f, 23.0f);
	flash_vertices[5].set(0.0f, -23.0f, -23.0f);
	flash_position_high[2] = 80.0f;
	flash_position_low[2] = 62.0f;
}

void monst_pigoid3_e::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	direction[1] = 0.0f;
	actor_proj_bullet_e *bullet = (actor_proj_bullet_e *)game_module->sub_e9120(server, classname_actor_proj_bullet, 0);
	if (bullet) {
		bullet->init();
		bullet->damage = damage_ranged;
		bullet->mass.r_position = get_world_pos();
		bullet->mass.r_position[1] += muzzle_y;
		bullet->mass.position_velocity = direction * 2000.0f;
		bullet->vf_131("clip_to_frustrum", 0.0f);
		bullet->sub_39000(this, 10.0f, true, false);
		gun_light->state = 1;
		gun_light->time = (float)get_time() + 0.05f;
		gun_light->position.set(0.0f, 0.0f, 50.0f);
		mass.axial.matrix.mult_vector(&gun_light->position, gun_light->position);
		gun_light->position += bullet->mass.r_position;
	}
	vf_217();
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
}
