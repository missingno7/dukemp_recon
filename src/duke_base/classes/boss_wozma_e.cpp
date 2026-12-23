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

void boss_wozma_e::vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner)
{
	if (owner != player)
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
		health -= damage;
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

void boss_wozma_e::sub_17910()
{
	if (player) {
		switch (rand() & 7) {
		case 0:
		case 4: {
			actor_proj_qr_barrel_e *barrel = (actor_proj_qr_barrel_e *)game_module->sub_e90e0(server, "scripts/proj/qr_barrel.sc", "qr_barrel");
			barrel->sub_39000(this, 10.0f, true, false);
			barrel->field_c44 = false;
			barrel->damage = 25.0f;
			barrel->mass.r_position = mass.r_position;
			barrel->set_transforms_dirty();
			vec3_t direction = player->mass.r_position - mass.r_position;
			direction[1] = 0.0f;
			vec3_normalize_fast(&direction, direction);
			barrel->vf_134(direction * 600.0f);
			break;
		}
		case 1:
		case 5: {
			actor_proj_qr_acid_e *acid = (actor_proj_qr_acid_e *)game_module->sub_e9120(server, classname_actor_proj_qr_acid, "qr_acid");
			acid->mass.r_position = mass.r_position;
			acid->mass.c_rotation = mass.c_rotation;
			float range = sqrt_rgh(get_world_pos().dist_squared(player->get_world_pos())) + 40.0f;
			acid->min_speed = range;
			acid->spread = 0.0f;
			acid->max_speed = range;
			acid->queen = 0;
			acid->init();
			acid->damage = 25.0f;
			acid->sub_39000(this, 10.0f, true, false);
			break;
		}
		case 2:
		case 3:
		case 6:
		case 7: {
			static int id;
			char name[256];
			sprintf(name, "proj_mduke_r_%d", id++);
			class_12da78 *rocket = (class_12da78 *)game_module->sub_e90e0(server, "scripts/proj/mduke_r.sc", name);
			vec3_t from, direction;
			if (rocket) {
				from.set(0.0f, -100.0f, mass.dimensions[2] + 20.0f);
				direction.set(0.0f, 0.0f, 1.0f);
				mult_point_matrix(&from, &from, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				mult_vector_matrix(&direction, &direction, &mass.axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
				if ((rocket->type & 2) && (rocket->type_user & 0x400)) {
					rocket->mass.r_position = from;
					rocket->apply_acceleration(direction * 150.0f);
					rocket->sub_39980(this);
					rocket->sub_39000(this, 3.0f, true, false);
					rocket->damage = 25.0f;
				}
			}
			break;
		}
		}
	}
}

void boss_wozma_e::touch(colldesc_t *desc)
{
	if (desc->entity == player)
		player->vf_102(2, 20000.0f, field_b20, this, this);
	actor_mover_e::touch(desc);
}

void boss_wozma_e::pre_draw()
{
	update_transforms();
	entity_t::pre_draw();
}

void boss_wozma_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (game_module->sub_e6eb0())
		rend_set_projection_type(PM_FRUSTUM);
}
