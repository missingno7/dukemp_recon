// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/actor_proj_laser_bolt_e.h"
#include "game/gen/class_12da78.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/if_mm.h"
#include "p3/p3_collide.h"
#include "game/api.h"
#include "game/game_types.h"
#include "game/gen/actor_debris_e.h"
#include "game/gen/game_module_t.h"

#include "game/pack_color.h"

const char *classname_actor_proj_laser_bolt = "actor_proj_laser_bolt";

void actor_proj_laser_bolt_e::store_user_state(void *file)
{
	int version = 1;
	class_12d858::store_user_state(file);
	vfs_write(file, &version, 4);
}

void actor_proj_laser_bolt_e::restore_user_state(void *file)
{
	class_12d858::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
}

actor_proj_laser_bolt_e::actor_proj_laser_bolt_e()
{
	damage = 10.0f;
	beam.shader = 0;
	max_length = 50.0f;
	length = 0.1f;
	end_length = 0.1f;
	stage = 0;
	decal_pending = false;
	hit_sound = 0;
	heat.shader = 0;
	field_db0 = false;
	hit_state = 0;
}

actor_proj_laser_bolt_e::~actor_proj_laser_bolt_e()
{
}

void actor_proj_laser_bolt_e::destroy()
{
	class_12da78::destroy();
	if (beam.shader) {
		ci_dec_refs(beam.shader);
	}
	beam.shader = 0;
	if (heat.shader) {
		ci_dec_refs(heat.shader);
	}
	heat.shader = 0;
	if (hit_sound) {
		snd_delete(hit_sound);
	}
	hit_sound = 0;
}

void actor_proj_laser_bolt_e::physics()
{
	actor_mover_e::physics();
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
}

void actor_proj_laser_bolt_e::init()
{
	class_12da78::init();
	double time = server->loc_time;
	spawn_time = (float)time;
	expire_time = spawn_time + 10.0f;
	mass.coll_matcher.reset_rules(true);
	mass.stop_matcher.reset_rules(true);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	laser_quad_t *quad = &beam;
	quad->shader = mm_precache("shaders/particles/proj_laserbolt.shd");
	quad->pos[0][0] = 0.0f;
	quad->pos[0][1] = 3.5f;
	quad->pos[0][2] = 0.0f;
	quad->set_uv(0, 0.0f, 0.0f);
	quad->color[0] = 0xffffffff;
	quad->pos[1][0] = 0.0f;
	quad->pos[1][1] = 3.5f;
	quad->pos[1][2] = -length;
	quad->set_uv(1, 1.0f, 0.0f);
	quad->color[1] = 0xffffffff;
	quad->pos[2][0] = 0.0f;
	quad->pos[2][1] = -3.5f;
	quad->pos[2][2] = 0.0f;
	quad->set_uv(2, 0.0f, 1.0f);
	quad->color[2] = 0xffffffff;
	quad->pos[3][0] = 0.0f;
	quad->pos[3][1] = 3.5f;
	quad->pos[3][2] = -length;
	quad->set_uv(3, 1.0f, 0.0f);
	quad->color[3] = 0xffffffff;
	quad->pos[4][0] = 0.0f;
	quad->pos[4][1] = -3.5f;
	quad->pos[4][2] = -length;
	quad->set_uv(4, 1.0f, 1.0f);
	quad->color[4] = 0xffffffff;
	quad->pos[5][0] = 0.0f;
	quad->pos[5][1] = -3.5f;
	quad->pos[5][2] = 0.0f;
	quad->set_uv(5, 0.0f, 1.0f);
	quad->color[5] = 0xffffffff;
	quad = &heat;
	quad->shader = mm_precache("shaders/particles/proj_plasma_heat.shd");
	heat_size = 20.0f;
	heat_fade = 1.0f;
	field_d8c.set(0.0f, 0.0f, 0.0f);
	heat_shape[0][0] = -1.0f;
	heat_shape[0][1] = 1.0f;
	heat_shape[0][2] = 0.0f;
	quad->set_uv(0, 0.0f, 0.0f);
	quad->color[0] = 0xffffffff;
	heat_shape[1][0] = 1.0f;
	heat_shape[1][1] = 1.0f;
	heat_shape[1][2] = 0.0f;
	quad->set_uv(1, 1.0f, 0.0f);
	quad->color[1] = 0xffffffff;
	heat_shape[2][0] = -1.0f;
	heat_shape[2][1] = -1.0f;
	heat_shape[2][2] = 0.0f;
	quad->set_uv(2, 0.0f, 1.0f);
	quad->color[2] = 0xffffffff;
	heat_shape[3][0] = 1.0f;
	heat_shape[3][1] = 1.0f;
	heat_shape[3][2] = 0.0f;
	quad->set_uv(3, 1.0f, 0.0f);
	quad->color[3] = 0xffffffff;
	heat_shape[4][0] = 1.0f;
	heat_shape[4][1] = -1.0f;
	heat_shape[4][2] = 0.0f;
	quad->set_uv(4, 1.0f, 1.0f);
	quad->color[4] = 0xffffffff;
	heat_shape[5][0] = -1.0f;
	heat_shape[5][1] = -1.0f;
	heat_shape[5][2] = 0.0f;
	quad->set_uv(5, 0.0f, 1.0f);
	quad->color[5] = 0xffffffff;
	hit_sound = snd_new("sounds/e01/weap/laser_hit.ogg", 1, server);
}

void actor_proj_laser_bolt_e::c_handler()
{
	class_12da78::c_handler();
	switch (hit_state) {
	case 0:
		break;
	case 1:
		sub_48a40();
		break;
	case 2:
		sub_48a40();
		break;
	default:
		vf_136();
		break;
	}
	if (decal_pending == true) {
		decal_pending = false;
		sub_48850(decal_from, decal_to);
	}
	if (stage == 3) {
		start_pos += saved_velocity * (float)server->loc_tdelta;
		if (length <= 0.1f) {
			stage++;
			if (!hit_state)
				vf_136();
			return;
		}
	}
	if (now >= expire_time)
		vf_136();
}

void actor_proj_laser_bolt_e::touch(colldesc_t *c)
{
	if (stage >= 3 || !draw_enabled || hit_state > 0)
		return;
	class_12da78::touch(c);
	vec3_t n;
	sub_398b0(c, &n);
	vec3_t point = -n;
	point *= mass.dimensions[2];
	point += c->local_pos;
	entity_t *entity = c->entity;
	if (entity->type & 2) {
		if (sub_39860(entity) == true)
			return;
		((class_137000 *)entity)->vf_102(0, damage, mass.position_velocity, this, sub_398a0());
		game_module->sub_e8be0(entity, c->local_pos, mass.position_velocity);
	} else {
		vec3_t dir = mass.position_velocity;
		dir.normalize();
		decal_from = c->local_pos - dir;
		decal_to = dir * 2.0f + decal_from;
		decal_pending = true;
		entity_t *debris = game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			if (strcmp("actor_debris", debris->get_classname()) == 0) {
				actor_debris_e *d = (actor_debris_e *)debris;
				d->sub_655b0("smoke");
				d->sub_65780("amount_min", 2.0f);
				d->sub_65780("amount_max", 5.0f);
				d->sub_65780("scale_min", 1.5f);
				d->sub_65780("scale_max", 2.0f);
				d->sub_65780("flare_deg", 30.0f);
				d->mass.r_position = c->local_pos;
			}
			debris->init();
		}
		debris = game_module->sub_e9120(server, classname_actor_debris, 0);
		if (debris) {
			if (strcmp("actor_debris", debris->get_classname()) == 0) {
				actor_debris_e *d = (actor_debris_e *)debris;
				d->sub_655b0("sparks");
				d->sub_65780("amount_min", 6.0f);
				d->sub_65780("amount_max", 12.0f);
				d->sub_65780("scale_min", 0.5f);
				d->sub_65780("scale_max", 0.5f);
				d->sub_65780("flare_deg", 30.0f);
				d->mass.r_position = c->local_pos;
				d->field_c18 = 3;
			}
			debris->init();
		}
		if (hit_sound) {
			snd_position(hit_sound, get_world_pos());
			snd_play(hit_sound);
		}
		hit_velocity = mass.position_velocity;
		hit_velocity.normalize();
		hit_point = point;
		double time = server->loc_time;
		expire_time = (float)time + 10.0f;
		hit_rotation = dir;
		cartes_2_ypr(&hit_rotation, hit_rotation);
		hit_state = 2;
	}
	start_pos = get_world_pos();
	saved_velocity = mass.position_velocity;
	mass.position_velocity.set(0.0f, 0.0f, 0.0f);
	stage = 3;
	end_length = length;
}

void actor_proj_laser_bolt_e::vf_136()
{
	draw_enabled = false;
	if (!replicated)
		srv_kill(server, this);
}

void actor_proj_laser_bolt_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (beam.shader) {
		if (stage == 0) {
			start_pos = get_world_pos();
			stage++;
		}
		switch (stage) {
		case 1:
			length = (get_world_pos() - start_pos).length();
			if (length >= max_length)
				length = max_length;
			break;
		case 3:
			mass.position_velocity.set(0.0f, 0.0f, 0.0f);
			start_pos += saved_velocity * (float)server->loc_tdelta;
			length = end_length - (get_world_pos() - start_pos).length();
			if (length <= 0.1f)
				length = 0.1f;
			break;
		}
		switch (hit_state) {
		case 1:
			sub_48b70();
			break;
		case 2:
			sub_48b70();
			break;
		}
		laser_quad_t *quad = &beam;
		quad->pos[1][2] = -length;
		quad->pos[3][2] = -length;
		quad->pos[4][2] = -length;
		quad->uv[1][0] = length * 0.1f;
		quad->uv[1][1] = 0.0f;
		quad->uv[3][0] = length * 0.1f;
		quad->uv[3][1] = 0.0f;
		quad->uv[4][0] = length * 0.1f;
		quad->uv[4][1] = 1.0f;
		rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
		vec3_t *pos = quad->pos;
		vec2_t *uv = (vec2_t *)quad->uv;
		unsigned long *color = quad->color;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, beam.shader, 6, 0, &pos, &color, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}

void actor_proj_laser_bolt_e::vf_131(const char *key, float value)
{
	if (strcmp("proj_damage", key) == 0)
		damage = value;
	else if (strcmp("update", key) == 0) {
		start_pos = get_world_pos();
		stage = 1;
	}
	if (strcmp("beam_length", key) == 0)
		max_length = value;
}

void actor_proj_laser_bolt_e::sub_48850(const vec3_t &from, vec3_t &to)
{
	tmatcher_t matcher;
	decal_params_t params;
	game_module->sub_e7850(&params.no_decal_materials, &params.no_decal_count);
	matcher.reset_rules(false);
	matcher.deny_superset(0x100, 0x10000, false);
	matcher.deny_superset(0x100, 0x20000, false);
	matcher.accept_superset(0x100, 0, true);
	tmatcher_t matcher2;
	matcher2.reset_rules(false);
	matcher2.deny_ptr(this);
	to[0] += (rand() % 100 - 50) * 0.1f;
	to[1] += (rand() % 100 - 50) * 0.1f;
	to[2] += (rand() % 100 - 50) * 0.1f;
	decal_place(server, from, to, &matcher, "scripts/particles/decal_bullethole.sc", &params, 0, -1.0f);
}

void actor_proj_laser_bolt_e::sub_48a40()
{
	float dt = (float)server->loc_tdelta;
	float fade = heat_fade - dt * 0.25f;
	heat_fade = fade;
	if (fade < 0.0f) {
		hit_state = 3;
		fade = 0.0f;
	}
	int alpha = (int)(fade * 255.0f);
	heat.color[0] = PACK_COLOR(alpha, alpha, alpha, 255);
	heat.color[1] = PACK_COLOR(alpha, alpha, alpha, 255);
	heat.color[2] = PACK_COLOR(alpha, alpha, alpha, 255);
	heat.color[3] = PACK_COLOR(alpha, alpha, alpha, 255);
	heat.color[4] = PACK_COLOR(alpha, alpha, alpha, 255);
	heat.color[5] = PACK_COLOR(alpha, alpha, alpha, 255);
	heat_size += (dt * 10.0f);
	if (heat_size > 5.0f)
		heat_size = 5.0f;
	float size = heat_size;
	heat.pos[0][0] = -size;
	heat.pos[0][1] = size;
	heat.pos[0][2] = 0.0f;
	heat.pos[1][0] = size;
	heat.pos[1][1] = size;
	heat.pos[1][2] = 0.0f;
	heat.pos[2][0] = -size;
	heat.pos[2][1] = -size;
	heat.pos[2][2] = 0.0f;
	heat.pos[3][0] = size;
	heat.pos[3][1] = size;
	heat.pos[3][2] = 0.0f;
	heat.pos[4][0] = size;
	heat.pos[4][1] = -size;
	heat.pos[4][2] = 0.0f;
	heat.pos[5][0] = -size;
	heat.pos[5][1] = -size;
	heat.pos[5][2] = 0.0f;
}

void actor_proj_laser_bolt_e::sub_48b70()
{
	if (heat.shader) {
		matrix_t m;
		m.unify();
		m.translate(hit_point);
		m.rotate(hit_rotation);
		rend_push_mult(&m, &m);
		vec3_t *pos = heat.pos;
		vec2_t *uv = (vec2_t *)heat.uv;
		unsigned long *color = heat.color;
		rend_cache_render(0x45, 0, 0, 0.0f, (g_type)0, heat.shader, 6, 0, &pos, &color, &uv, 0, 0, 0, 0, 0.0f, 0);
		rend_pop();
	}
}
