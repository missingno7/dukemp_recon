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

void actor_jetpack_e::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
	if (fuel > 0.0f && wash && draw_enabled && wash_visible) {
		rend_push_mult(&wash_axial.matrix, &wash_axial.inverse);
		skmod_draw(wash);
		rend_pop();
	}
}
