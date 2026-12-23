// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_pigoid1_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_proj_bullet_e.h"

const char *classname_monst_pigoid1 = "monst_pigoid1";

void monst_pigoid1_e::init()
{
	class_129cd8::init();
	attacks.count = 6;
	attacks.list[0].kneel = false;
	attacks.list[1].kneel = false;
	attacks.list[2].kneel = false;
	attacks.list[3].kneel = false;
	attacks.list[4].kneel = false;
	attacks.list[5].kneel = false;
	casing_offset_high.set(-23.0f, 5.0f, -10.0f);
	casing_offset_low.set(-16.0f, -15.0f, -10.0f);
}

void monst_pigoid1_e::vf_186()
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
	attacks.next();
	if (attacks.kneel == true)
		state = 11;
	else
		state = 3;
	if (fire_sound) {
		snd_position(fire_sound, get_world_pos());
		snd_play(fire_sound);
	}
}
