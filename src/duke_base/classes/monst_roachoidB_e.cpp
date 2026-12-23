// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/monst_roachoidB_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/actor_proj_glopp_e.h"
#include "game/gen/spawner_entity_e.h"
#include "p3/p3_asm.h"
#include "p3/p3_system.h"

const char *classname_monst_roachoidB = "monst_roachoidB";

monst_roachoidB_e::monst_roachoidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	glopp = 0;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_roachoidB_e::init()
{
	monst_roachoid3_e::init();
	to_right = false;
	left_spawner = 0;
	right_spawner = 0;
	ranged_dist = 600.0f;
}

monst_roachoidB_e::~monst_roachoidB_e()
{
}

void monst_roachoidB_e::destroy()
{
	class_12aab0::destroy();
}

void monst_roachoidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value)
			net_send_u8(0x83, true);
	} else {
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
	}
}

void monst_roachoidB_e::c_handler()
{
	if (!left_spawner) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "spawn_glopp_left");
		left_spawner = (spawner_entity_e *)spawn_search_get();
		spawn_search_stop();
	}
	if (!right_spawner) {
		spawn_search("s=%d?t=%d?n=%s", sid, 0x200000, "spawn_glopp_right");
		right_spawner = (spawner_entity_e *)spawn_search_get();
		spawn_search_stop();
	}
	if (glopp) {
		sub_297a0();
	}
	monst_roachoid3_e::c_handler();
}

void monst_roachoidB_e::vf_151()
{
	if (vf_157()) {
		if (!vf_158(player->mass.r_position)) {
			flags.want_turn = true;
			return;
		}
		if ((anim < 24 || anim > 40) && (float)server->loc_time > next_attack_time)
			state = 14;
		else
			state = 3;
	} else {
		class_12b838::vf_151();
	}
}

void monst_roachoidB_e::vf_186()
{
	actor_proj_glopp_e *shot = sub_28b70();
	if (spit_sound) {
		snd_position(spit_sound, mass.r_position);
		snd_play(spit_sound);
	}
	if (!glopp && vf_157() && right_spawner && left_spawner) {
		glopp = shot;
		shot->refs++;
		glopp->field_c40 = true;
		glopp->model_scale.set(3.0f, 3.0f, 3.0f);
		glopp_time = server->loc_time;
		vec3_t right = right_spawner->get_world_pos();
		vec3_t left = left_spawner->get_world_pos();
		mass.axial.inverse.mult_vector(&right, right);
		mass.axial.inverse.mult_vector(&left, left);
		if (right[2] > left[2]) {
			to_right = true;
			glopp_to = right_spawner->get_world_pos();
		} else {
			to_right = false;
			glopp_to = left_spawner->get_world_pos();
		}
		glopp_from = glopp->get_world_pos();
		glopp_dist = glopp_to.dist(glopp_from);
	}
}

void monst_roachoidB_e::sub_297a0()
{
	float t = v_min(1.0f, ((float)server->loc_time - glopp_time) * 0.66f);
	vec3_t position;
	vec3_lerp(&position, &glopp_from, &glopp_to, t);
	position[1] += t_sin_r(t * 3.14159265f) * glopp_dist * 0.33f;
	glopp->sub_3e940(position);
	if (t >= 1.0f) {
		glopp->refs--;
		srv_kill(server, glopp);
		glopp = 0;
		if (to_right)
			right_spawner->sub_b5f70();
		else
			left_spawner->sub_b5f70();
	}
}

void monst_roachoidB_e::store_user_state(void *file)
{
	int version = 1;
	float now = server->loc_time;
	int none = -1;
	vfs_write(file, &version, sizeof(version));
	vfs_write(file, &to_right, sizeof(to_right));
	if (glopp)
		vfs_write(file, &glopp->uid, sizeof(glopp->uid));
	else
		vfs_write(file, &none, sizeof(none));
	vfs_write(file, &glopp_from, sizeof(glopp_from));
	vfs_write(file, &glopp_to, sizeof(glopp_to));
	float time = glopp_time - now;
	vfs_write(file, &time, sizeof(time));
	vfs_write(file, &glopp_dist, sizeof(glopp_dist));
	monst_roachoid3_e::store_user_state(file);
}

void monst_roachoidB_e::restore_user_state(void *file)
{
	int version, glopp_uid;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &to_right, sizeof(to_right));
	vfs_read(file, &glopp_uid, sizeof(glopp_uid));
	if (glopp_uid != -1) {
		spawn_search("s=%d?u=%d", sid, glopp_uid);
		glopp = (actor_proj_glopp_e *)spawn_search_get();
		spawn_search_stop();
	} else {
		glopp = 0;
	}
	vfs_read(file, &glopp_from, sizeof(glopp_from));
	vfs_read(file, &glopp_to, sizeof(glopp_to));
	vfs_read(file, &glopp_time, sizeof(glopp_time));
	vfs_read(file, &glopp_dist, sizeof(glopp_dist));
	monst_roachoid3_e::restore_user_state(file);
}

void monst_roachoidB_e::vf_205()
{
	glopp_time += (float)server->loc_time;
	monst_roachoid3_e::vf_205();
}
