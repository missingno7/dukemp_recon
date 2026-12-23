// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/gen/breakable_obstacle_e.h"
#include "game/gen/utility_track_e.h"
#include "game/gen/class_137000.h"
#include "p3/p3_collide.h"
#include "game/gen/obstacle_mgr_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_breakable_obstacle = "breakable_obstacle";

static const float def_respawn_time = 0.0f;
static const float def_speed = 100.0f;
static const int def_damage = 10;
static const bool def_break_on_touch = false;

evalue_def_t breakable_obstacle_e::evd_manager_name = { breakable_adv_e::last_evalue_def(), "manager_name", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(breakable_obstacle_e, manager_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t breakable_obstacle_e::evd_break_on_touch = { &breakable_obstacle_e::evd_manager_name, "break_on_touch", 0, &def_break_on_touch, ET_BOOL, 0x0, 1, -1, offsetof(breakable_obstacle_e, break_on_touch), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t breakable_obstacle_e::evd_damage = { &breakable_obstacle_e::evd_break_on_touch, "damage", 0, &def_damage, ET_INT, 0x0, sizeof(int), -1, offsetof(breakable_obstacle_e, damage_), -1, -1, 0, ME_INT, 0 };
evalue_def_t breakable_obstacle_e::evd_sound = { &breakable_obstacle_e::evd_damage, "sound", 0, "", ET_FILE, 0x0, 64, -1, offsetof(breakable_obstacle_e, sound), -1, -1, 0, ME_STRING, (void *)".ogg|/sounds/" };
evalue_def_t breakable_obstacle_e::evd_speed = { &breakable_obstacle_e::evd_sound, "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, offsetof(breakable_obstacle_e, speed), -1, -1, 0, ME_REAL, 0 };
evalue_def_t breakable_obstacle_e::evd_respawn_time = { &breakable_obstacle_e::evd_speed, "respawn_time", 0, &def_respawn_time, ET_REAL, 0x0, 4, -1, offsetof(breakable_obstacle_e, respawn_time), -1, -1, 0, ME_REAL, 0 };

breakable_obstacle_e::breakable_obstacle_e()
{
	type_user |= 0x4000;
	respawn_time = def_respawn_time;
	destroyed = false;
	manager = 0;
	manager_name[0] = 0;
	sound[0] = 0;
	loop_sound = 0;
	track = 0;
	field_10f8 = 0;
	field_10f0 = -1;
	field_10f4 = -1;
	speed = def_speed;
	break_on_touch = false;
	damage_ = 10;
	velocity[0] = 0.0f;
	velocity[1] = 0.0f;
	velocity[2] = 0.0f;
	s_role = NET_authority;
	c_role = NET_simulated;
}

breakable_obstacle_e::~breakable_obstacle_e()
{
}

void breakable_obstacle_e::init()
{
	breakable_adv_e::init();
	field_10f0 = 0;
	field_10f4 = 1;
	field_10f8 = 0;
	if (sound[0]) {
		loop_sound = snd_new(sound, 5, server);
	}
	mass.stop_matcher.reset_rules(false);
}

// Obstacles with a manager wait for their turn.
void breakable_obstacle_e::post_init()
{
	object_e::post_init();
	if (!manager) {
		spawn_search("s=%d?n=%s", sid, manager_name);
		manager = (obstacle_mgr_e *)spawn_search_get();
		spawn_search_stop();
		if (manager && manager->get_classname() == classname_obstacle_mgr) {
			mass.physics = false;
			manager->obstacles.append(this);
			return;
		}
		manager = 0;
	}
}

void breakable_obstacle_e::destroy()
{
	if (loop_sound) {
		snd_delete(loop_sound);
	}
	loop_sound = 0;
	breakable_adv_e::destroy();
}

void breakable_obstacle_e::damage(object_e *source, float amount)
{
	breakable_adv_e::damage(source, amount);
}

void breakable_obstacle_e::handler()
{
	breakable_e::handler();
	if (respawn_time > 0.0f && destroyed && get_time() >= respawn_at) {
		destroyed = false;
		vf_109(health - field_b0c);
		debris = true;
		if (manager)
			manager->obstacles.append(this);
	}
	if (mass.physics && loop_sound) {
		snd_position(loop_sound, mass.r_position);
		if (!snd_playing(loop_sound))
			snd_play(loop_sound);
	}
	if (!track && manager && manager->track) {
		track = (utility_track_e *)manager->track;
		mass.r_position = *track->route_point;
	}
}

void breakable_obstacle_e::vf_111()
{
	if (destroyed)
		return;
	breakable_adv_e::vf_111();
	if (loop_sound && snd_playing(loop_sound))
		snd_stop(loop_sound);
	object_e *explosion = (object_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explosion) {
		explosion->set_value("explosion_type", "1");
		explosion->init();
		explosion->mass.r_position = mass.r_position;
	}
	destroyed = true;
	float time = (float)server->loc_time;
	respawn_at = time + respawn_time;
	if (manager)
		manager->vf_94(this);
	mass.physics = false;
}

void breakable_obstacle_e::touch(colldesc_t *desc)
{
	if (break_on_touch && !destroyed) {
		if (desc->entity->type & 2) {
			((class_137000 *)desc->entity)->vf_102(0, (float)damage_, velocity, this, this);
			vf_111();
		}
		return;
	}
	if (mass.physics && desc->entity->type & 2 && desc->entity->type_user & 0x100) {
		((class_137000 *)desc->entity)->vf_102(2, (float)damage_, velocity, this, this);
		return;
	}
	if (mass.physics && desc->entity->type & 0x100 && desc->entity->type_user & 0x2000) {
		((object_e *)desc->entity)->damage(this, (float)damage_);
		return;
	}
	if (mass.physics && desc->entity->type & 2 && desc->entity->type_user & 0x8000)
		vf_111();
}

void breakable_obstacle_e::draw(const vec3_t &camera)
{
	if (!destroyed) {
		breakable_e::draw(camera);
	}
}

void breakable_obstacle_e::store_user_state(void *file)
{
	int version = 1;
	breakable_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &destroyed, 1);
	vfs_write(file, &field_10f0, 4);
	vfs_write(file, &field_10f4, 4);
	vfs_write(file, &field_10f8, 4);
	vfs_write(file, &velocity, 12);
	vfs_write(file, &field_1108, 1);
	float left;
	if (respawn_at > 0.0f)
		left = (float)server->loc_time - respawn_at;
	else
		left = 0.0f;
	vfs_write(file, &left, 4);
}

void breakable_obstacle_e::restore_user_state(void *file)
{
	int version;
	float left;
	breakable_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &destroyed, 1);
	vfs_read(file, &field_10f0, 4);
	vfs_read(file, &field_10f4, 4);
	vfs_read(file, &field_10f8, 4);
	vfs_read(file, &velocity, 12);
	vfs_read(file, &field_1108, 1);
	vfs_read(file, &left, 4);
	if (left > 0.0f)
		respawn_at = (float)server->loc_time - left;
	else
		respawn_at = 0.0f;
	if (!mass.physics && manager)
		manager->vf_94(this);
}
