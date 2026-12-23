// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/gen/actor_proj_smech_r_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include "p3/if_vfs.h"

const char *classname_actor_proj_smech_r = "actor_proj_smech_r";

void actor_proj_smech_r_e::touch(colldesc_t *desc)
{
	class_12da78::touch(desc);
}

actor_proj_smech_r_e::actor_proj_smech_r_e()
{
	type_user |= 0x400000;
	time_left = 20.0f;
	fly_sound = 0;
}

actor_proj_smech_r_e::~actor_proj_smech_r_e()
{
}

void actor_proj_smech_r_e::init()
{
	static unsigned int sound_number;
	char name[128];

	actor_proj_prpg_e::init();
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.accept_superset(2, 0x100, true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(2, 0x20, false);
	mass.stop_matcher.accept_superset(2, 0x100, true);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x400000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	vf_98(vec3_t(4.0f, 4.0f, 4.0f));
	start_time = 0.0f;
	if (++sound_number > 2)
		sound_number = 0;
	sprintf(name, "/sounds/e05/weap/smech_rocket%i.ogg", sound_number);
	fly_sound = snd_new(name, 1, server);
}

void actor_proj_smech_r_e::destroy()
{
	actor_proj_prpg_e::destroy();
	if (fly_sound) {
		snd_delete(fly_sound);
		fly_sound = 0;
	}
}

void actor_proj_smech_r_e::c_handler()
{
	actor_proj_prpg_e::c_handler();
	spiral_angle += (float)server->loc_tdelta * 180.0f;
	if (fly_sound) {
		if (!snd_playing(fly_sound))
			snd_play(fly_sound);
		snd_position(fly_sound, get_world_pos());
	}
	if (start_time != 0.0f) {
		float time = (float)server->loc_time - start_time;
		if (!(time < 1.0f)) {
			start_time = 0.0f;
			time = 1.0f;
		}
		mass.position_velocity = direction * (time * speed);
	}
}

void actor_proj_smech_r_e::draw(const vec3_t &camera)
{
	actor_proj_prpg_e::draw(camera);
	if (game_module->sub_e6eb0()) {
		matrix_t m;

		rend_set_projection_type((projection_mode_t)1);
		m.unify();
		m.translate(get_world_pos());
		rend_push_mult(&m, &m);
		rend_line_plain(0xffffff, vec3_t(0.0f, 0.0f, 0.0f), mass.position_velocity);
		rend_pop();
	}
}

void actor_proj_smech_r_e::physics()
{
	actor_proj_prpg_e::physics();
	vec3_t offset(0.0f, 0.0f, 0.0f);
	t_sincos_d(spiral_angle, &offset[1], &offset[0]);
	offset *= 5.0f;
	offset.rotate(mass.c_rotation);
	path_position += mass.position_velocity * server->loc_tdelta;
	mass.r_position = path_position + offset;
	set_transforms_dirty();
	update_transforms();
}

void actor_proj_smech_r_e::apply_acceleration(const vec3_t &acceleration)
{
	speed = acceleration.length();
	direction = acceleration;
	vec3_normalize_fast(&direction, direction);
	start_time = server->loc_time;
	cartes_2_ypr(&mass.c_rotation, direction);
}

void actor_proj_smech_r_e::store_user_state(void *file)
{
	int version = 1;
	actor_proj_prpg_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &path_position, sizeof(vec3_t));
	vfs_write(file, &spiral_angle, 4);
	vfs_write(file, &direction, sizeof(vec3_t));
	vfs_write(file, &speed, 4);
	float now = server->loc_time;
	float time = start_time - now;
	vfs_write(file, &time, 4);
}

void actor_proj_smech_r_e::restore_user_state(void *file)
{
	int version;
	float time;

	actor_proj_prpg_e::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &path_position, sizeof(vec3_t));
	vfs_read(file, &spiral_angle, 4);
	vfs_read(file, &direction, sizeof(vec3_t));
	vfs_read(file, &speed, 4);
	vfs_read(file, &time, 4);
	float now = server->loc_time;
	start_time = now + time;
}
