// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/loop_forever.h"
#include "p3/if_rend.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include "game/gen/actor_jetpack_e.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/actor_explo_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/free_light_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/particle_jetwash_e.h"
#include "game/gen/particles_e.h"
#include "game/player_states.h"
#include "game/player_stats.h"
#include <float.h>
#include <stdlib.h>
#include <string.h>

const char *classname_actor_jetpack = "actor_jetpack";


actor_jetpack_e::actor_jetpack_e()
{
	type_user |= 0x40000;
	thrust = 0;
	up_power = 0.0f;
	forward_power = 0.0f;
	up_weight = 0.0f;
	forward_weight = 0.0f;
	fuel = 1.0f;
	forward_thrust_data = forward_idle_data = 0;
	up_thrust_data = up_idle_data = 0;
	extend_data = 0;
	forward_thrust = forward_idle = 0;
	up_thrust = up_idle = 0;
	extend = 0;
	harness = 0;
	sounds[0] = sounds[1] = sounds[2] = 0;
	smoke = 0;
	wash = 0;
	wash_visible = false;
	light = 0;
	mass.physics = 0;
	vf_98(vec3_t(20.0f, 48.0f, 20.0f));
	have_pre_draw = true;
	next_flicker = 0.0f;
	dust = 0;
	exploded = false;
}

actor_jetpack_e::~actor_jetpack_e()
{
}

void actor_jetpack_e::init()
{
	actor_model_e::init();
	set_model_skin("models/e01/powerups/jetpack_duke.grn", 0);
	if (model_inst) {
		int count = skmod_get_part_count(model_inst);
		for (int i = 0; i < count; i++) {
			const char *part = skmod_get_part_name(model_inst, i);
			if (!stricmp(part, "j_flame"))
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/jetpack_flame.shd", i);
			else if (!stricmp(part, "cover_b1") || !stricmp(part, "cover_b2") || !stricmp(part, "cover_b3"))
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/jetpack_cover.shd", i);
			else
				skmod_set_shader_by_name(model_inst, "models/e01/powerups/jetpack.shd", i);
		}
	}
	if (model_inst) {
		forward_thrust_data = skmod_load_animation("models/e01/powerups/jetpack_fwd_thrust.grn");
		forward_idle_data = skmod_load_animation("models/e01/powerups/jetpack_fwd_idle.grn");
		up_thrust_data = skmod_load_animation("models/e01/powerups/jetpack_up_thrust.grn");
		up_idle_data = skmod_load_animation("models/e01/powerups/jetpack_up_idle.grn");
		forward_thrust = skmod_add_animation(model_inst, forward_thrust_data);
		forward_idle = skmod_add_animation(model_inst, forward_idle_data);
		up_thrust = skmod_add_animation(model_inst, up_thrust_data);
		up_idle = skmod_add_animation(model_inst, up_idle_data);
		skmod_set_anim_parm(model_inst, forward_thrust, 3, loop_forever);
		skmod_set_anim_parm(model_inst, forward_idle, 3, loop_forever);
		skmod_set_anim_parm(model_inst, up_thrust, 3, loop_forever);
		skmod_set_anim_parm(model_inst, up_idle, 3, loop_forever);
		extend_data = skmod_load_animation("models/e01/powerups/jetpack_extendrockets.grn");
	}
	sounds[0] = snd_new("sounds/e01/powerups/jetpack_thrust.ogg", 4, server);
	sounds[1] = snd_new("sounds/e01/powerups/jetpack_thrust_pre_die.ogg", 4, server);
	sounds[2] = snd_new("sounds/e01/powerups/jetpack_thrust_die.ogg", 0, server);
	wash = skmod_alloc("models/e01/powerups/jetpack_wash.grn", 0, 0);
	if (wash) {
		for (int i = 0; i < skmod_get_part_count(wash); i++)
			skmod_set_shader_by_name(wash, "shaders/effects/jetpack_wash.shd", i);
	}
	dust = (particle_jetwash_e *)game_module->sub_e9120(server, classname_particle_jetwash, "jet_debri");
	if (dust) {
		dust->set_value("bitmap", "shaders/particles/debri01.shd");
		dust->init();
	}
	smoke = (particles_e *)game_module->sub_e9120(server, particles_classname, "jet_smoke");
	if (smoke) {
		smoke->set_value("max_particles", "75");
		smoke->set_value("max_particles", "75");
		smoke->set_value("life_span_min", "3");
		smoke->set_value("scale_min", "200");
		smoke->set_value("alpha_delta_graph", "0,-100");
		smoke->set_value("scale_delta_graph", "0,400");
		smoke->set_value("velocity_min", "200.000");
		smoke->set_value("velocity_cone", "20.000");
		smoke->set_value("velocity_dir", "< -90 0 0 >");
		smoke->set_value("acceleration_min", "< 0 125 0 >");
		smoke->set_value("rate_min", "40.000");
		smoke->set_value("bitmap", "shaders/particles/smoke_01.shd");
		smoke->set_value("collide", "true");
		smoke->set_value("start_active", "false");
		(&smoke->active)->receive(sid, uid, false);
		smoke->init();
	}
	light = (free_light_e *)game_module->sub_e90e0(server, "scripts/proj/free_light.sc", 0);
	if (light) {
		light->mass.distance = 1.0f;
		light->mass.color.set(60.0f, 160.0f, 200.0f);
		light->mass.luminance = 128.0f;
		light->mass.enlight_object = true;
		light->mass.cast_shadow = false;
		light->mass.light_envelope = 0;
		light->mass.scale = 0;
	}
	draw_enabled = false;
}

void actor_jetpack_e::destroy()
{
	if (owner && (owner->type & 2) && (owner->type_user & 0x100)) {
		if (((actor_player_e *)owner)->field_df8) {
			detach();
			((actor_player_e *)owner)->field_df8 = 0;
		}
	}
	for (int i = 0; i < 3; i++) {
		if (sounds[i])
			snd_delete(sounds[i]);
		sounds[i] = 0;
	}
	if (model_inst) {
		skmod_release_anim(model_inst, forward_thrust);
		skmod_release_anim(model_inst, forward_idle);
		skmod_release_anim(model_inst, up_thrust);
		skmod_release_anim(model_inst, up_idle);
	}
	skmod_unload_animation(forward_thrust_data);
	skmod_unload_animation(forward_idle_data);
	skmod_unload_animation(up_thrust_data);
	skmod_unload_animation(up_idle_data);
	skmod_unload_animation(extend_data);
	skmod_free(wash);
	wash = 0;
	if (dust)
		srv_kill(server, dust);
	dust = 0;
	if (smoke)
		srv_kill(server, smoke);
	smoke = 0;
	if (light)
		srv_kill(server, light);
	light = 0;
	actor_model_e::destroy();
}

void actor_jetpack_e::detach()
{
	if (model_inst)
		skmod_detach_model(model_inst);
	if (harness) {
		if (owner && (owner->type & 2) && (owner->type_user & 0x100))
			((actor_player_e *)owner)->detach_actor(harness);
		srv_kill(harness->server, harness);
		harness = 0;
	}
}

void actor_jetpack_e::post_init()
{
	if (smoke) {
		pin_t *pin = &smoke->active;
		pin->receive(sid, uid, false);
	}
}

void actor_jetpack_e::extend_rockets()
{
	extend = skmod_add_animation(model_inst, extend_data);
	skmod_set_anim_parm(model_inst, extend, 6, 0.0);
	skmod_set_anim_parm(model_inst, extend, 8, 0.0);
	skmod_set_anim_parm(model_inst, extend, 3, 1.0);
	skmod_release_anim(model_inst, extend);
	extend = 0;
	if (smoke) {
		update_transforms();
		vec3_t offset(0.0f, -35.0f, -15.0f);
		mult_point_matrix(&smoke->mass.r_position, &offset, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		smoke->set_transforms_dirty();
		(&smoke->active)->receive(sid, uid, true);
	}
}

void actor_jetpack_e::update_wash()
{
	tmatcher_t matcher;
	float scale = 0.0f;
	vec3_t offset;
	if (draw_enabled) {
		wash_axial.unify();
		matcher.reset_rules(false);
		matcher.accept_any(0x100, 0, true);
		vec3_t from;
		vec3_t to;
		offset.set(0.0f, 0.0f, -20.0f);
		mult_point_matrix(&from, &offset, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		offset.set(0.0f, -200.0f, -20.0f);
		mult_point_matrix(&to, &offset, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		colldesc_t *desc = phys_ray_test(server, from, to, &matcher, &matcher);
		if (desc) {
			float distance = (desc->local_pos - get_world_pos()).length();
			scale = V_MIN(1.0f, (distance + 50.0f) * 0.005f);
			wash_axial.translate(desc->local_pos);
			offset.set(scale, scale, scale);
			wash_axial.scale(offset);
			unsigned long color = (int)V_MIN((1.3f - scale) * 255.0f, 255.0f);
			color = (color << 24) | 0xffffff;
			for (int i = 0; wash && i < skmod_get_part_count(wash); i++)
				skmod_set_color(wash, i, color);
			wash_visible = true;
		}
	}
	if (dust) {
		if (scale == 0.0f)
			dust->rate = 0.0f;
		else
			dust->rate = 1.3f - scale;
		offset.set(0.0f, 0.0f, 0.0f);
		mult_point_matrix(&dust->mass.r_position, &offset, &wash_axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		dust->mass.r_position[1] += 5.0f;
		dust->set_transforms_dirty();
	}
}

void actor_jetpack_e::c_handler()
{
	float delta = server->loc_tdelta;
	float now = server->loc_time;
	int state = 0;
	wash_visible = false;
	if (owner && (owner->type & 2) && (owner->type_user & 0x100)) {
		actor_player_e *player = (actor_player_e *)owner;
		if (!harness) {
			harness = (actor_model_e *)game_module->sub_e9120(server, classname_actor_model, "jetpack_harness");
			if (harness) {
				harness->set_value("model_path", "models/e01/powerups/jetpack_harness.grn");
				harness->set_value_size("skin_path", 1);
				harness->set_value("skin_path", 0, "models/e01/powerups/jetpack.shd");
				harness->mass.r_position.set(0.0f, 0.0f, 0.0f);
				harness->init();
				if (player) {
					player->attach_actor(0, 0, harness);
					skmod_attach_model(player->model_inst, "Bip01", model_inst, "jetpack_attach");
				}
				harness->draw_enabled = false;
			}
		}
		fuel = player->field_111c->power[0] / max_power[0];
		if (!(fuel <= 0.0f) && (player->field_a14 || (player->field_b7c == 12 && player->field_111c->health > 0))) {
			draw_enabled = true;
			exploded = false;
			if (harness)
				harness->draw_enabled = true;
			if ((thrust & 2) && forward_power < 1.0f)
				forward_power += V_MIN(1.0f - forward_power, delta * 0.5f);
			else if (!(thrust & 2))
				forward_power -= V_MIN(forward_power, delta * 0.5f);
			if ((thrust & 1) && up_power < 1.0f)
				up_power += V_MIN(1.0f - up_power, delta * 0.5f);
			else if (!(thrust & 1))
				up_power -= V_MIN(up_power, delta * 0.5f);
			if ((thrust & 2) && forward_weight < 1.0f)
				forward_weight += V_MIN(1.0f - forward_weight, delta * 2.0f);
			else if (!(thrust & 2))
				forward_weight -= V_MIN(forward_weight, delta * 1.0f);
			if ((thrust & 1) && up_weight < 1.0f)
				up_weight += V_MIN(1.0f - up_weight, delta * 2.0f);
			else if (!(thrust & 1))
				up_weight -= V_MIN(up_weight, delta * 1.0f);
			float power = (forward_power + up_power + fuel) * (1.0f / 3.0f);
			power *= 0.5f;
			power += 0.5f;
			particles_e *trail = smoke;
			if (trail) {
				if (power > 0.0f) {
					smoke->rate_min = power * 30.0f + 10.0f;
					smoke->rate_max = smoke->rate_min;
					smoke->life_span_max = power * 2.95f + 0.05f;
					trail = smoke;
				}
				vec3_t offset(0.0f, -35.0f, -15.0f);
				mult_point_matrix(&trail->mass.r_position, &offset, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				smoke->set_transforms_dirty();
			}
			int level;
			if (player->field_111c->power[0] > 8.0f)
				level = 0;
			else {
				if (player->field_111c->power[0] > 4.0f)
					level = 1;
				else
					level = 2;
			}
			if (player->states[player->field_b7c]->power_rate(player, 0) > 1.0f)
				level = 2;
			switch (level) {
			case 2:
				state = 2;
				if (now - next_flicker >= 0.2f)
					next_flicker = (rand() % 200) * 0.001f + now + 0.15f;
				break;
			case 1:
				state = 1;
				if (now - next_flicker >= 0.1f)
					next_flicker = (rand() % 500) * 0.001f + now + 0.7f;
				break;
			case 0:
				state = 0;
				next_flicker = 0.0f;
				break;
			}
			if (model_inst) {
				unsigned long color = 0xffffffff;
				if (state == 1)
					color = 0x80808080;
				else if (state == 2)
					color = 0x40404040;
				if (next_flicker > 0.0f && next_flicker <= now) {
					color = 0x40404040;
					if (state == 2)
						color = 0x20202020;
				}
				for (int i = 0; i < skmod_get_part_count(model_inst); i++) {
					if (!strcmp(skmod_get_part_name(model_inst, i), "j_flame"))
						skmod_set_color(model_inst, i, color);
				}
			}
			if (light) {
				(&light->activate)->receive(sid, uid, true);
				light->mass.r_position.set(0.0f, -60.0f, -70.0f);
				mult_point_matrix(&light->mass.r_position, &light->mass.r_position, &player->mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				light->set_transforms_dirty();
				unsigned long scale;
				if (state == 0)
					scale = 0x3fff;
				else
					scale = state == 1 ? 0x1999 : 0xccc;
				if (light->mass.scale != scale)
					light->change++;
				light->mass.scale = scale;
			}
			for (int i = 0; i < 3; i++) {
				if (sounds[i]) {
					if (power > 0.0f) {
						snd_volume(sounds[i], 1.0f);
						snd_rate(sounds[i], power);
					} else
						snd_volume(sounds[i], 0.0f);
					if (!snd_playing(sounds[i]) && state == i)
						snd_play(sounds[i]);
					else if (snd_playing(sounds[i]) && state != i)
						snd_stop(sounds[i]);
				}
			}
			if (model_inst && forward_thrust && forward_idle) {
				skmod_set_anim_parm(model_inst, forward_thrust, 4, forward_weight);
				skmod_set_anim_parm(model_inst, forward_idle, 4, 1.0f - forward_weight);
			}
			if (model_inst && up_thrust && up_idle) {
				skmod_set_anim_parm(model_inst, up_thrust, 4, up_weight);
				skmod_set_anim_parm(model_inst, up_idle, 4, 1.0f - up_weight);
			}
		} else {
			for (int i = 0; i < 3; i++) {
				if (sounds[i] && snd_playing(sounds[i]))
					snd_stop(sounds[i]);
			}
			if (player->field_111c->health <= 0 && draw_enabled && !exploded) {
				exploded = true;
				explode();
			}
			draw_enabled = false;
			if (harness)
				harness->draw_enabled = false;
			if (smoke)
				(&smoke->active)->receive(sid, uid, false);
			if (light)
				(&light->activate)->receive(sid, uid, false);
		}
	}
}

void actor_jetpack_e::explode()
{
	actor_explo_e *explosion = (actor_explo_e *)game_module->sub_e9120(server, classname_actor_explo, 0);
	if (explosion) {
		explosion->set_value("explosion_type", "1");
		explosion->set_value("damage_amount", "40");
		explosion->init();
		explosion->mass.r_position = get_world_pos();
	}
	actor_debris_e *debris = (actor_debris_e *)game_module->sub_e9120(server, classname_actor_debris, 0);
	if (debris) {
		debris->sub_655b0("robot");
		debris->sub_65780("force_multiplier", 3.0f);
		debris->sub_65780("amount_min", 20.0f);
		debris->sub_65780("amount_max", 20.0f);
		debris->sub_65780("scale_min", 0.8f);
		debris->sub_65780("scale_max", 1.0f);
		debris->sub_65780("flare_deg", 180.0f);
		debris->mass.r_position = get_world_pos();
		debris->init();
	}
}

void actor_jetpack_e::pre_draw()
{
	entity_t::pre_draw();
	update_wash();
}

void actor_jetpack_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (fuel > 0.0f && wash && draw_enabled && wash_visible) {
		rend_push_mult(&wash_axial.matrix, &wash_axial.inverse);
		skmod_draw(wash);
		rend_pop();
	}
}
