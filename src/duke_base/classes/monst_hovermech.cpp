// First draft by tools/classgen.py, maintained by hand; names: see the headers.
// One source file in the original: the data of the headers exists once for all these classes. The name of the file is ours.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/gen/particles_e.h"
#include "game/gen/class_129970.h"
#include "game/gen/game_module_t.h"
#include "game/gen/lens_flare_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_player_e.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include <math.h>
#include <stdlib.h>
#include "game/gen/monst_hovermech1_e.h"
#include "game/gen/monst_hovermech2_e.h"
#include "game/gen/actor_proj_laser_bolt_e.h"
#include "game/gen/monst_hovermech3_e.h"

extern const char *classname_actor_explo;
extern const char *classname_actor_debris;

const char *classname_monst_hovermech1 = "monst_hovermech1";
const char *classname_monst_hovermech2 = "monst_hovermech2";
const char *classname_monst_hovermech3 = "monst_hovermech3";

monst_anim_set_t class_129970::anims;

class_129970::class_129970()
{
	field_bdc = 0;
	flash_light = 0;
	flash_duration = 0.0f;
	flash_time = 0.0f;
	flash_state = 0;
	monst_type = 11;
	flags.face_attacker = false;
	field_f28.set(0.0f, 0.0f, 0.0f);
	frame_time = 0.0f;
	field_f3c = 0;
	trail = 0;
	click_delay = 5.0f;
	ranged_dist = 350.0f;
	melee_dist = 1.0f;
	flags.can_hyper = true;
	flare = 0;
}

class_129970::~class_129970()
{
}

void class_129970::init()
{
	class_12b838::init();
	next_click_time = 0.0f;
	flags.explodes = true;
	field_f4f = false;
	avoiding = false;
	noticed = false;
	if (model_inst) {
		if (get_classname() != classname_monst_hovermech3) {
			skmod_set_part_visible_by_name(model_inst, "hovermech_gun", false);
			skmod_set_part_visible_by_name(model_inst, "hovermech_anchor", false);
			skmod_set_part_visible_by_name(model_inst, "hovermech_barrel", false);
			skmod_set_part_visible_by_name(model_inst, "hovermech_slide", false);
			if (get_classname() == classname_monst_hovermech1)
				mass.stop_matcher.deny_superset(2, 0x100, false);
		} else
			set_height_scale(0.7f);
	}

	flash_light = (free_light_e *)game_module->sub_e9120(server, "free_light", 0);
	if (flash_light) {
		flash_light->mass.light_envelope = 0;
		flash_light->mass.distance = 80.0f;
		flash_light->mass.cast_shadow = false;
		flash_light->mass.luminance = 255.0f;
		flash_light->mass.enlight_object = true;
		flash_light->mass.color.set(255.0f, 255.0f, 255.0f);
		flash_light->init();
		flash_light->activate.send(sid, uid, 0);
		flash_light->start_on = false;
	}

	flare = (lens_flare_e *)game_module->sub_e9120(server, classname_lens_flare, 0);
	if (flare) {
		flare->storeable_state = false;
		flare->set_value_size("shader", 3);
		flare->set_value("shader", 0, "shaders/effects/lensflare_01.shd");
		flare->set_value("shader", 1, "shaders/effects/lensflare_02.shd");
		flare->set_value("shader", 2, "shaders/effects/lensflare_03.shd");
		flare->set_value("blockedshader", "shaders/effects/lensflare_01_blocked.shd");
		flare->directional = false;
		flare->init();
		flare->active.value = 0;
		has_flare = true;
		flare->radius = mass.dimensions[1] * 2.0f;
		if (game_module->sub_e8030() == 2) {
			flare->mass.stop_matcher.deny_ptr(this);
			flare->mass.coll_matcher.deny_ptr(this);
		} else if (game_module->sub_e8030() == 0)
			has_flare = false;
	}

	sounds.voice[MSND_DEATH].set("sounds/e01/monst/hover_mech_death.ogg", server);
	sounds.voice[MSND_DEATH].priority = 2;
	click_sound = snd_new("sounds/e01/monst/hover_mech_cameraclick.ogg", 1, server);
	if (click_sound)
		snd_distances(click_sound, 500.0f, 1500.0f);
	idle_sound = snd_new("sounds/e01/monst/hover_mech_idleloop.ogg", 5, server);
	if (idle_sound)
		snd_distances(idle_sound, 500.0f, 1500.0f);
	attack_sound = snd_new("sounds/e01/monst/hover_mech_attack.ogg", 1, server);
	if (attack_sound)
		snd_distances(attack_sound, 500.0f, 1500.0f);
	hyper_mode->spark_radius = 2.0f;

	float effects = game_module->sub_e7f40();
	trail = (particles_e *)game_module->sub_e9120(server, particles_classname, 0);
	trail->rate_min = effects * 5.0f;
	trail->rate_max = effects * 10.0f;
	trail->spawn_min = (int)effects;
	trail->spawn_max = (int)(effects * 3.0f);
	trail->life_span_max = 1.5f;
	trail->life_span_min = 1.2f;
	trail->scale_min = 15;
	trail->scale_max = 25;
	trail->radius = 2.0f;
	trail->max_particles = (int)(effects * 30.0f);
	trail->set_value("alpha_delta_graph", "0,-100");
	trail->set_value("scale_delta_graph", "100,0");
	trail->velocity_min = 0.0f;
	trail->velocity_max = 0.0f;
	trail->set_value("bitmap", "shaders/particles/energy_orange.shd");
	trail->mass.r_position.set(0.0f, 0.0f, 0.0f);
	trail->collide = false;
	trail->alpha_type = 1;
	strcpy(trail->name, "hovermech trail");
	trail->init();
	trail->rate_max = 0.0f;
	trail->rate_min = 0.0f;

	eye_part = skmod_get_part_index(model_inst, "hovermech_eye");
	eye_state = 0;
	sub_226d0(1);
	height_factor = 0.0f;
	idle_rate = 1.0f;
}

void class_129970::destroy()
{
	if (click_sound) {
		snd_delete(click_sound);
		click_sound = 0;
	}
	if (idle_sound) {
		snd_delete(idle_sound);
		idle_sound = 0;
	}
	if (attack_sound) {
		snd_delete(attack_sound);
		attack_sound = 0;
	}
	if (flash_light) {
		srv_kill(server, flash_light);
		flash_light = 0;
	}
	if (flare) {
		srv_kill(server, flare);
		flare = 0;
	}
	if (trail) {
		srv_kill(server, trail);
		trail = 0;
	}
	class_12b838::destroy();
}

// The linker folded this copy with class_12b4d8::draw (0x2b420).
void class_129970::draw(const vec3_t &camera)
{
	class_12b838::draw(camera);
	sub_34e70(camera);
}

void class_129970::vf_147()
{
	class_12b838::vf_147();
	float now = server->loc_time;
	if (now > next_click_time) {
		if (next_click_time == 0.0f) {
			next_click_time = now + click_delay;
			return;
		}
		next_click_time = (rand() & 3) + click_delay + now;
		if (!flags.sees_player)
			net_send_u8(0x85, true);
	}
}

void class_129970::c_handler()
{
	if (flare) {
		flare->mass.r_position = get_world_pos();
		flare->set_transforms_dirty();
	}
	if (field_a14) {
		class_137378::c_handler();
		return;
	}
	class_12b838::c_handler();
	if (pending_signal == SIG_term)
		return;
	if (noticed && player && !flags.dead && anim != 13 && anim != 14 && state != 12 && state != 13) {
		sub_22850();
		noticed = false;
	}
	sub_34e30();
	sub_22b80();
	if (flags.dead == true)
		return;
	frame_time = server->loc_tdelta;
	float rate;
	if (flags.alert && player)
		rate = __min(1.3f, __max(1.0f, 1.3f - sqrt_rgh(get_world_pos().dist_squared(player->mass.r_position)) * 0.0005f));
	else
		rate = 1.0f;
	if (rate != idle_rate) {
		float step = (float)server->loc_tdelta * 0.1f;
		if ((float)fabs(rate - idle_rate) <= step)
			idle_rate = rate;
		else if (rate > idle_rate)
			idle_rate += step;
		else
			idle_rate -= step;
	}
	snd_rate(idle_sound, idle_rate);
	snd_position(idle_sound, get_world_pos());
	sub_228e0();
	if (eye_state && !flags.alert && flash_state == 0) {
		if (get_classname() == classname_monst_hovermech2) {
			skmod_set_shader_by_name(model_inst, "models/e01/monst/hovermech_eye_blue.shd", eye_part);
		} else if (get_classname() == classname_monst_hovermech1) {
			skmod_set_shader_by_name(model_inst, "models/e01/monst/hovermech_eye_yellow.shd", eye_part);
		} else {
			skmod_set_shader_by_name(model_inst, "models/e01/monst/hovermech_eye.shd", eye_part);
		}
		eye_state = 0;
	} else if (eye_state != 2 && flags.alert) {
		sub_8bb60(1000000.0f);
		skmod_set_shader_by_name(model_inst, "models/e01/monst/hovermech_eye_alert.shd", eye_part);
		eye_state = 2;
	}
}

void class_129970::vf_107(double time, unsigned char type)
{
	class_12b838::vf_107(time, type);
	if (flash_state == 0 && !flags.alert)
		flags.sees_player = false;
	if (!flags.dead && !field_a14 && type == 1) {
		if (!snd_playing(idle_sound)) {
			snd_position(idle_sound, get_world_pos());
			snd_play(idle_sound);
		}
		if (field_b71)
			sub_223c0();
	}
}

void class_129970::vf_149()
{
	if (state == 18) {
		if (anim == 65) {
			state = 3;
			flags.arrived = true;
		}
		return;
	}
	if (hyper_mode && hyper_mode->active && vf_181(0))
		vf_182(vf_184(-1));
	if (state < 20) {
		if (alert_time > 0.0f)
		{
			float delta = frame_time;
			alert_time -= delta;
		}
		else if (alert_time != 0.0f)
			sub_2ea30(0.0f, false);
		if (flags.alert)
			vf_150();
		else
			vf_154();
	}
}

void class_129970::vf_154()
{
	class_12b838::vf_154();
}

void class_129970::vf_150()
{
	if (anim != 13 && anim != 14 && state != 12 && state != 13) {
		bool avoided = field_f4f || avoiding;
		field_f4f = false;
		avoiding = false;
		if (!vf_156() && !vf_157()) {
			if (hyper_mode && hyper_mode->active) {
				field_b1c = false;
				float delta = get_tdelta();
				mass.c_rotation[1] += 360.0f * delta;
				mass.r_position[1] += 20.0f * delta;
				set_transforms_dirty();
			} else if (vf_158(player->mass.r_position) && flags.sees_player) {
				vf_152();
			} else {
				vf_151();
			}
		} else {
			if (!avoided)
				flags.arrived = true;
			avoiding = true;
			vf_151();
		}
	}
}

void class_129970::vf_152()
{
	class_12b838::vf_152();
}

void class_129970::vf_151()
{
	float now = server->loc_time;
	if (!field_f4f && !avoiding) {
		if (anim != 13 && anim != 14 && state != 12 && state != 13 && !vf_158(player->mass.r_position)) {
			flags.want_turn = true;
			return;
		}
		if ((anim != 13 && anim != 14 && state != 12 && state != 13 && vf_181(0)) || now > next_state_time) {
			vf_182(vf_184(-1));
			next_state_time = now + 3.0f;
		}
	} else {
		if ((anim != 13 && anim != 14 && state != 12 && state != 13 && vf_181(0)) || now > next_state_time || state != 6) {
			if (!vf_158(player->mass.r_position)) {
				flags.want_turn = true;
			} else {
				state = 6;
				vec3_t to, pos, own;
				const vec3_t &p = player->get_world_pos();
				pos[0] = p[0];
				pos[2] = p[2];
				const vec3_t &q = get_world_pos();
				own[0] = q[0];
				own[2] = q[2];
				own[2] = pos[2] - own[2];
				own[0] = pos[0] - own[0];
				float x = own[0], z = own[2];
				if (x * x + z * z > ranged_dist * ranged_dist) {
					to.set(0.0f, 0.0f, ranged_dist * 0.5f);
					mult_point_matrix(&to, &to, &player->mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				} else {
					to = get_world_pos();
					to[1] = (player->mass.dimensions[1] - player->mass.dimensions_yred) * height_factor + (player->get_world_pos()[1] - player->mass.dimensions_yred);
				}
				vf_182(to);
			}
			next_state_time = now + 3.0f;
		}
	}
}

void class_129970::sub_223c0()
{
	if (server->flags & 8) {
		const vec3_t &v = velocity;
		vec3_t step;
		step[0] = v[0] * 0.1f;
		step[1] = v[1] * 0.1f;
		step[2] = v[2] * 0.1f;
		if (phys_bound_test(server, get_world_pos(), get_world_pos() + step, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher)) {
			vec3_t local;
			int count = 0;
			mult_vector_matrix(&local, &velocity, &mass.axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
			float angle = local[1] > 0.0f ? -30.0f : 30.0f;
			do {
				local.rotate(vec3_t(angle, 0.0f, 0.0f));
				mult_vector_matrix(&step, &local, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			} while (count++ <= 11 && phys_bound_test(server, get_world_pos(), get_world_pos() + step, mass.dimensions, &mass.stop_matcher, &mass.stop_matcher));
			velocity = step;
			vf_182(get_world_pos() + step);
		}
	}
}

void class_129970::vf_192(bool gib, bool in_front, int chance, int type)
{
	class_12b838::vf_192(gib, in_front, chance, type);
	if (draw_enabled) {
		if (flare) {
			srv_kill(server, flare);
			flare = 0;
		}
		if (type != 10 || chance != -1) {
			flags.gibbed = true;
			draw_enabled = false;
			gravity_disabled = false;
			sub_226d0(0);
			field_b80 = 1;
		}
		if (click_sound) {
			if (snd_playing(click_sound)) {
				snd_stop(click_sound);
			}
		}
		if (idle_sound) {
			if (snd_playing(idle_sound)) {
				snd_stop(idle_sound);
			}
		}
	}
}

void class_129970::sub_226d0(bool on)
{
	actor_explo_e *explosion = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explosion) {
		explosion->set_value("explosion_type", "1");
		explosion->set_value("damage_amount", "40");
		explosion->mass.r_position = mass.r_position;
		explosion->init();
		if (on)
			srv_kill(explosion->server, explosion);
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris) {
		debris->sub_655b0("robot");
		debris->sub_65780("force_multiplier", 4.0f);
		debris->sub_65780("amount_min", 30.0f);
		debris->sub_65780("amount_max", 30.0f);
		debris->sub_65780("scale_min", scale * 0.6f);
		debris->sub_65780("scale_max", scale * 1.2f);
		debris->sub_65780("flare_deg", 180.0f);
		debris->mass.r_position = mass.r_position;
		debris->init();
		if (on)
			srv_kill(debris->server, debris);
	}
}

void class_129970::sub_22850()
{
	flash_state = 1;
	if (model_inst)
		skmod_set_shader_by_name(model_inst, "models/e01/monst/hovermech_eye_flash.shd", eye_part);
	eye_state = 1;
	flags.sees_player = vf_161(player);
	if (flags.sees_player) {
		sub_2ea30(60.0f, false);
		next_state_time = server->loc_time;
	}
}

void class_129970::sub_228e0()
{
	if (flash_light) {
		switch (flash_state) {
		case 1:
			if (flash_time <= 0.0f) {
				flash_state = 2;
				if (has_flare) {
					flash_duration = 0.3f;
					flash_light->activate.send(sid, uid, 1);
					flash_light->mass.color.set(255.0f, 255.0f, 255.0f);
					flash_position = get_world_pos();
					flash_light->mass.r_position = flash_position;
					flash_light->mass.c_rotation = mass.c_rotation;
					flash_light->set_transforms_dirty();
					flare->active.value = 1;
				}
				snd_position(click_sound, mass.r_position);
				snd_play(click_sound);
			} else {
				flash_time -= frame_time;
			}
			break;
		case 2:
			if (flash_time <= 0.0f) {
				flash_state = 3;
				if (has_flare) {
					flash_light->activate.send(sid, uid, 0);
					flare->active.value = 0;
				}
			} else {
				flash_time -= frame_time;
				if (has_flare) {
					flash_position = get_world_pos();
					flash_light->mass.r_position = flash_position;
					flash_light->set_transforms_dirty();
					flash_light->mass.c_rotation = mass.c_rotation;
					flash_light->set_transforms_dirty();
					float level = flash_time / flash_duration * 255.0f;
					flash_light->mass.color.set(level, level, level);
				}
			}
			break;
		case 3:
		case 4:
		case 5:
			flash_state++;
			break;
		case 6:
			flash_state = 0;
			break;
		}
	}
}

void class_129970::sub_22b80()
{
	if (trail) {
		if (!flags.dead && velocity.length_squared() > 0.001f) {
			trail->mass.r_position.set(0.0f, 0.0f, -20.0f);
			mult_point_matrix(&trail->mass.r_position, &trail->mass.r_position, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
			trail->set_transforms_dirty();
			float effects = game_module->sub_e7f40();
			trail->rate_max = effects * 10.0f;
			trail->rate_min = effects * 5.0f;
		} else {
			trail->rate_max = 0.0f;
			trail->rate_min = 0.0f;
		}
	}
}

void class_129970::sub_22c70(const vec3_t &position, const vec3_t &rotation)
{
	actor_debris_e *casing = (actor_debris_e *)field_a18;
	if (casing && (casing->entity_base_t::type & 2) && (casing->type_user & 0x80000)) {
		casing->activate.send(sid, uid, 1);
		casing->mass.c_rotation = rotation;
		casing->mass.r_position = position;
		casing->sub_662c0(-1080.0f, 1080.0f);
		casing->field_c00 = 0.2f;
	}
}

void class_129970::store_user_state(void *file)
{
	int version = 1;
	double now = server->loc_time;
	float time;
	vfs_write(file, &version, sizeof(version));
	if (next_click_time != 0.0f) {
		float t = now;
		time = next_click_time - t;
		vfs_write(file, &time, sizeof(time));
	} else {
		vfs_write(file, &next_click_time, sizeof(next_click_time));
	}
	vfs_write(file, &idle_rate, sizeof(idle_rate));
	vfs_write(file, &frame_time, sizeof(frame_time));
	vfs_write(file, &flare->active.value, sizeof(flare->active.value));
	vfs_write(file, &eye_state, sizeof(eye_state));
	vfs_write(file, &field_f4f, sizeof(field_f4f));
	vfs_write(file, &avoiding, sizeof(avoiding));
	vfs_write(file, &noticed, sizeof(noticed));
	class_12c288::store_user_state(file);
}

void class_129970::restore_user_state(void *file)
{
	int version;
	vfs_read(file, &version, sizeof(version));
	vfs_read(file, &next_click_time, sizeof(next_click_time));
	vfs_read(file, &idle_rate, sizeof(idle_rate));
	vfs_read(file, &frame_time, sizeof(frame_time));
	vfs_read(file, &flare->active.value, sizeof(flare->active.value));
	vfs_read(file, &eye_state, sizeof(eye_state));
	vfs_read(file, &field_f4f, sizeof(field_f4f));
	vfs_read(file, &avoiding, sizeof(avoiding));
	vfs_read(file, &noticed, sizeof(noticed));
	class_12c288::restore_user_state(file);
}

void class_129970::vf_205()
{
	if (next_click_time != 0.0f)
		next_click_time = (float)server->loc_time + next_click_time;
	class_12b838::vf_205();
}

void class_129970::vf_106(unsigned char message)
{
	switch (message) {
	case 0x85:
		noticed = true;
		break;
	case 0x86:
		health = 0.0f;
		vf_192(true, true, 1, 0);
		break;
	default:
		class_12c288::vf_106(message);
		break;
	}
}

void monst_hovermech1_e::init()
{
	class_129970::init();
	click_delay = 5.0f;
	field_b60 = 0.6f;
	ranged_dist = 5.0f;
}

void monst_hovermech1_e::vf_186()
{
}

void monst_hovermech1_e::touch(colldesc_t *desc)
{
	class_12b838::touch(desc);
	if (!field_a14 && !flags.dead) {
		entity_t *other = desc->entity;
		if ((other->type & 2) && (other->type_user & 2) && (server->flags & 8)) {
			unsigned char message = 0x86;
			net_send(&message, sizeof(message), true);
		}
	}
}

bool monst_hovermech1_e::vf_156()
{
	if (player && player->mass.r_position[1] - player->mass.dimensions_yred - (player->mass.dimensions[1] - player->mass.dimensions_yred) > mass.r_position[1])
		return true;
	return false;
}

bool monst_hovermech1_e::vf_157()
{
	if (player && mass.r_position[1] + 5.0f > player->mass.r_position[1] - player->mass.dimensions_yred + (player->mass.dimensions[1] - player->mass.dimensions_yred))
		return true;
	return false;
}

void monst_hovermech2_e::init()
{
	class_129970::init();
	click_delay = 3.5f;
	height_factor = 0.65f;
	srv_kill(server, srv_spawn_script(server, "scripts/proj/proj_laser_bolt.sc", "laser-bolt"));
}

void monst_hovermech2_e::vf_186()
{
	vec3_t direction;
	ypr_2_cartes(&direction, mass.c_rotation);
	actor_proj_laser_bolt_e *bolt = (actor_proj_laser_bolt_e *)srv_spawn_script(server, "scripts/proj/proj_laser_bolt.sc", "laser-bolt");
	if (bolt) {
		bolt->damage = damage_ranged;
		int bone = skmod_get_bone_index(model_inst, "hover_gun");
		matrix_t m;
		skmod_get_bone_transform(model_inst, bone, &m);
		vec3_t position(0.0f, 23.0f, 0.0f);
		m.mult_point(&position);
		mass.axial.matrix.mult_point(&position);
		bolt->mass.r_position = position;
		bolt->mass.c_rotation = mass.c_rotation;
		bolt->mass.position_velocity = direction * 1000.0f;
		bolt->sub_39000(this, 10.0f, true, true);
		bolt->vf_131("beam_length", 30.0f);
		bolt->vf_131("update", 1.0f);
		snd_position(attack_sound, mass.r_position);
		snd_play(attack_sound);
	}
}

bool monst_hovermech2_e::vf_156()
{
	if (player && player->mass.r_position[1] - player->mass.dimensions_yred + (player->mass.dimensions[1] - player->mass.dimensions_yred) * 0.5f > mass.r_position[1])
		return true;
	return false;
}

bool monst_hovermech2_e::vf_157()
{
	if (player && player->mass.r_position[1] - player->mass.dimensions_yred + (player->mass.dimensions[1] - player->mass.dimensions_yred) * 0.8f < mass.r_position[1])
		return true;
	return false;
}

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
