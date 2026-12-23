// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/game_types.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "game/gen/actor_proj_mduke_torp_e.h"
#include "p3/if_ci.h"
#include "p3/p3_collide.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_mduke_torp = "actor_proj_mduke_torp";

actor_proj_mduke_torp_e::actor_proj_mduke_torp_e()
{
	field_bd4 = 0;
	field_bd8 = 0;
	type_user |= 0x400000;
}

actor_proj_mduke_torp_e::~actor_proj_mduke_torp_e()
{
}

void actor_proj_mduke_torp_e::init()
{
	class_12da78::init();
	vf_98(vec3_t(20.0f, 20.0f, 20.0f));
	mass.coll_matcher.reset_rules(false);
	mass.stop_matcher.reset_rules(false);
	mass.coll_matcher.accept_superset(2, 0x100, true);
	mass.stop_matcher.accept_superset(2, 0x100, true);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	field_bd4 = snd_new("sounds/e08/weap/mduke_torp_loop.ogg", 5, server);
	field_bd8 = mm_precache("models/e08/monst/mechnukem_torpedo.shd");
}

void actor_proj_mduke_torp_e::destroy()
{
	class_12da78::destroy();
	if (field_bd4) {
		snd_delete(field_bd4);
	}
	field_bd4 = 0;
	ci_dec_refs(field_bd8);
	field_bd8 = 0;
}

void actor_proj_mduke_torp_e::c_handler()
{
	class_12da78::c_handler();
	if (field_bd4) {
		snd_position(field_bd4, get_world_pos());
		if (!snd_playing(field_bd4))
			snd_play(field_bd4);
	}
	vec3_t target;
	if (game_module->sub_e7060(server)) {
		target = game_module->sub_e7060(server)->get_world_pos();
		target[1] -= game_module->sub_e7060(server)->mass.dimensions[1] * 0.5f;
	}
	mass.position_velocity = target - get_world_pos();
	mass.position_velocity.normalize();
	mass.position_velocity *= 300.0f;
	set_transforms_dirty();
}

void actor_proj_mduke_torp_e::touch(colldesc_t *c)
{
	class_12da78::touch(c);
	if (c->entity->type & 2)
		((class_137000 *)c->entity)->vf_102(7, damage, mass.position_velocity, this, this);
	if (!replicated)
		srv_kill(server, this);
}

void actor_proj_mduke_torp_e::draw(const vec3_t &camera)
{
	vec3_t origin(0.0f, 0.0f, 0.0f);
	actor_model_e::draw(camera);
	sprite_t sprite;
	sprite.pos = get_world_pos();
	sprite.size = 1.0f;
	sprite.color = 0xffffffff;
	sprite.uv0[0] = 0.0f;
	sprite.uv0[1] = 0.0f;
	sprite.uv1[0] = 1.0f;
	sprite.uv1[1] = 1.0f;
	rend_sprite(field_bd8, origin, 255.0f, 1, &sprite, 1.0f, 1.0f, false, -1.0f);
	if (game_module->sub_e6eb0()) {
		rend_set_projection_type((projection_mode_t)1);
		matrix_t m;
		m.unify();
		m.translate(get_world_pos());
		rend_push_mult(&m, &m);
		rend_line_plain(0xffffff, vec3_t(0.0f, 0.0f, 0.0f), mass.position_velocity);
		rend_pop();
	}
}
