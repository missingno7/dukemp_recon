// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/gen/boss_wozma_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_proj_qr_acid_e.h"
#include "game/gen/actor_proj_qr_barrel_e.h"
#include "game/game_state.h"
#include "p3/if_ci.h"
#include "p3/p3_defs.h"
#include "p3/p3_collide.h"
#include "p3/if_rend.h"
#include "p3/p3_system.h"
#include <stdio.h>
#include <stdlib.h>

const char *classname_boss_wozma = "boss_wozma";

boss_wozma_e::boss_wozma_e()
{
	def = 0;
	player = 0;
	voice = 0;
	gravity_disabled = true;
	awaken.assign(PA_output);
	awaken.set_type(PT_logical);
	regp(&awaken, "awaken");
	sky_box.assign(PA_output);
	sky_box.set_type(PT_analog);
	regp(&sky_box, "sky_box");
	dead.assign(PA_output);
	dead.set_type(PT_logical);
	regp(&dead, "dead");
	have_pre_draw = true;
}

boss_wozma_e::~boss_wozma_e()
{
}

void boss_wozma_e::init()
{
	if (game_module->sub_e6d10(DEF_BOSSES)) {
		def = game_module->sub_e6d10(DEF_BOSSES)->find(get_default_name(), -1);
		if (def) {
			start = mass.r_position;
			game_state_t *state = game_module->state;
			max_health = health = def->get_real("health", state->difficulty);
			health_part = health / max_health;
			field_b1c = 0;
			height = 0.0f;
			next_sky_time = 0.0f;
			gravity_disabled = true;
			alive = true;
			bob_speed = 10.0f;
			waiting = true;
			sky = 1;
			mass.coll_matcher.reset_rules(true);
			mass.stop_matcher.reset_rules(true);
			exact_collision_enabled = true;
			mass.coll_exact = true;
			actor_model_e::init();
			vf_98(def->get_point("dimensions", -1));
			sky_box.send(sid, uid, 1);
		}
	}
}

void boss_wozma_e::load_model()
{
	set_model_skin(def->get_value("model_path", -1), "models/e08/monst/wozma.shd");
}

void boss_wozma_e::destroy()
{
	if (voice) {
		snd_delete(voice);
		voice = 0;
	}
	if (game_module->sub_e7060(server)) {
		game_module->sub_e7060(server)->field_ed8 = false;
	}
	actor_model_e::destroy();
	game_module->sub_e7f10(0, 0, 0);
}

void boss_wozma_e::vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5)
{
	if (a5 != player)
		return;
	if (waiting) {
		if (!alive)
			return;
		waiting = false;
		game_module->sub_e7f10((int)health, 0, 0);
		game_module->sub_e7f30((int)health);
		awaken.send(sid, uid, 1);
		if (game_module->sub_e7060(server))
			game_module->sub_e7060(server)->field_ed8 = true;
	}
	if (alive) {
		health -= a2;
		if (health <= 0.0f) {
			game_module->sub_e7f10(0, 0, 0);
			dead.send(sid, uid, 1);
			game_module->state->field_1c8 = 1.0f;
			cvar_get("g_dval6")->set("0");
			waiting = true;
			alive = false;
			next_sky_time = server->loc_time;
		} else {
			game_module->sub_e7f30((int)health);
		}
	}
}

void boss_wozma_e::s_handler()
{
	entity_t::s_handler();
	height += (float)server->loc_tdelta * bob_speed;
	if (height > 50.0f || height < -50.0f)
		bob_speed = -bob_speed;
	vec3_t to = start;
	to[1] += height;
	set_delta(to - get_world_pos());
	if (!waiting && player) {
		to = player->get_world_pos() - get_world_pos();
		cartes_2_ypr(&mass.c_rotation, to);
		set_transforms_dirty();
	}
}

void boss_wozma_e::c_handler()
{
	actor_mover_e::c_handler();
	player = game_module->sub_e7060(server);
	if (player) {
		if (!waiting) {
			float now = server->loc_time;
			if (now > next_attack_time) {
				next_attack_time = now + 3.0f;
				sub_17910();
			}
			now = server->loc_time;
			if (now >= next_sky_time) {
				next_sky_time = now + 20.0f;
				sky_box.send(sid, uid, sky++);
				if (sky > 3)
					sky = 1;
			}
		}
		if (!alive) {
			float now = server->loc_time;
			if (now >= next_sky_time) {
				next_sky_time = now + 1.0f;
				sky_box.send(sid, uid, sky++);
				if (sky > 3)
					sky = 1;
			}
		}
	}
}

void boss_wozma_e::touch(colldesc_t *a1)
{
	if (a1->entity == player)
		player->vf_102(2, 20000.0f, field_b20, this, this);
	actor_mover_e::touch(a1);
}

void boss_wozma_e::pre_draw()
{
	update_transforms();
	entity_t::pre_draw();
}

void boss_wozma_e::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
	if (game_module->sub_e6eb0())
		rend_set_projection_type(PM_FRUSTUM);
}
