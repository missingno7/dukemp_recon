// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_roachoid3_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"

const char *classname_monst_roachoid3 = "monst_roachoid3";

void monst_roachoid3_e::init()
{
	class_12aab0::init();
	ducked = false;
	duck_time = -1.0f;
}

void monst_roachoid3_e::c_handler()
{
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	float now = server->loc_time;
	if (ducked)
		duck_time = -1.0f;
	else if (duck_time != -1.0f && now > duck_time)
		ducked = true;
}

void monst_roachoid3_e::vf_152()
{
	float now = server->loc_time;
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	if (!flags.sees_player) {
		vf_151();
		return;
	}
	vec3_t v1 = player->mass.r_position;
	vec3_t v2 = mass.r_position;
	float dist = (v1[2] - v2[2]) * (v1[2] - v2[2]);
	dist += (v1[0] - v2[0]) * (v1[0] - v2[0]);
	if (dist < ranged_dist * ranged_dist && dist > melee_dist * melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 14;
		else
			state = 11;
	} else if (dist <= melee_dist * melee_dist) {
		if ((anim < 24 || anim > 40) && now > next_attack_time)
			state = 15;
	} else {
		if (vf_181(&destination))
			vf_182(mass.r_position + direction * 50.0f);
		state = 6;
	}
}

void monst_roachoid3_e::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	if (anim == 11)
		a2 = 0.0f;
	class_12b838::vf_102(a1, a2, a3, a4, a5);
}

void monst_roachoid3_e::vf_168()
{
	if (state != 11) {
		class_12b838::vf_168();
	} else {
		next_anim = 11;
	}
}

bool monst_roachoid3_e::vf_180()
{
	if (anim >= 10 && anim <= 12) {
		return false;
	} else {
		return class_12b838::vf_180();
	}
}

void monst_roachoid3_e::vf_199(int a1)
{
	switch (a1) {
	case 10:
		duck_time = (float)server->loc_time + 0.77f;
		break;
	case 12:
		ducked = false;
		class_12b838::vf_199(12);
	default:
		class_12b838::vf_199(a1);
		break;
	}
}

void monst_roachoid3_e::vf_201(int a1)
{
	switch (a1) {
	case 10:
		set_height_scale(0.35f);
		break;
	case 12:
		set_height_scale(1.0f);
		break;
	default:
		class_12b838::vf_201(a1);
		break;
	}
}

void monst_roachoid3_e::store_user_state(void *file)
{
	int version = 1;
	double now = server->loc_time;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &ducked, sizeof(ducked));
	if (duck_time != -1.0f) {
		float t = now;
		float time = duck_time - t;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &duck_time, sizeof(duck_time));
	}
	class_12b838::store_user_state(file);
}

void monst_roachoid3_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &ducked, 1);
	vfs_read(a1, &duck_time, 4);
	class_12b838::restore_user_state(a1);
}

void monst_roachoid3_e::vf_205()
{
	if (duck_time != -1.0f)
		duck_time += (float)server->loc_time;
	class_12b838::vf_205();
}
