// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_fm_bolt2_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "pmd/engine_inline.h"

const char *classname_actor_proj_fm_bolt2 = "actor_proj_fm_bolt2";

void actor_proj_fm_bolt2_e::destroy()
{
	class_12da78::destroy();
	bolt.release();
	sparks.release();
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
}

void actor_proj_fm_bolt2_e::remove()
{
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}

void actor_proj_fm_bolt2_e::store_user_state(void *a1)
{
	int v1 = 1;
	class_12d858::store_user_state(a1);
	vfs_write(a1, &v1, 4);
}

void actor_proj_fm_bolt2_e::restore_user_state(void *a1)
{
	class_12d858::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
}

actor_proj_fm_bolt2_e::actor_proj_fm_bolt2_e()
{
	done = false;
	flash_shader = 0;
	state = 0;
	damage = 5.0f;
}

actor_proj_fm_bolt2_e::~actor_proj_fm_bolt2_e()
{
}

void actor_proj_fm_bolt2_e::c_handler()
{
	class_12da78::c_handler();
	sparks.update(server);
	if (flash == true)
		update_flash();
	electric_finger_t *finger = &bolt;
	if (state == 0) {
		finger->end = get_world_pos();
		vec3_t direction = mass.position_velocity;
		direction.normalize();
		finger->start = finger->end - direction * 30.0f;
	}
	finger->update(server);
	if ((done == true || now >= expire_time) && !flash && !sparks.active())
		remove();
}

void actor_proj_fm_bolt2_e::update_flash()
{
	flash_alpha -= (float)server->loc_tdelta * flash_rate;
	if (flash_alpha < 0.0f) {
		flash = false;
		return;
	}
	int i = (int)(flash_alpha * 255.0f);
	unsigned long color = 0xff << 24 | i << 16 | i << 8 | i;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
}

void actor_proj_fm_bolt2_e::touch(colldesc_t *a1)
{
	if (done == true)
		return;
	class_12da78::touch(a1);
	flash_position = a1->local_pos;
	class_137000 *target = (class_137000 *)a1->entity;
	if (target->type & 2) {
		target->vf_102(7, damage, mass.position_velocity, this, sub_398a0());
		vec3_t direction = mass.position_velocity;
		direction.normalize();
		flash_position += direction * 10.0f;
	}
	state = 1;
	add_sparks(5, get_world_pos());
	flash = true;
	flash_time = 0.2f;
	flash_alpha = 1.0f;
	flash_rate = 5.0f;
	done = true;
}

void actor_proj_fm_bolt2_e::draw(const vec3_t &a1)
{
	actor_model_e::draw(a1);
	if (state == 0)
		bolt.draw();
	sparks.draw(a1, true);
	if (flash == true)
		draw_flash();
}

void actor_proj_fm_bolt2_e::draw_flash()
{
	vec3_t v1 = flash_position;
	matrix_t m;
	m.unify();
	m.translate(v1);
	if (wm_get_object) {
		object_e *view = (object_e *)wm_get_object(0);
		if (view && (view->type & 2) && (view->type_user & 0x200)) {
			vec3_t v4;
			vec3_t v2;
			v2 = view->get_world_pos();
			vec3_t v3 = v1 - v2;
			cartes_2_ypr(&v3, v3);
			m.rotate(v3);
		}
	}
	rend_push_mult(&m, &m);
	if (flash_shader) {
		vec3_t *vertices = flash_vertices;
		vec2_t *uv = flash_uv;
		unsigned long *colors = flash_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, flash_shader, 6, 0, &vertices, &colors, &uv, 0, 0, 0, 0, 0, 0);
	}
	rend_pop();
}

void actor_proj_fm_bolt2_e::physics()
{
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	entity_base_t *v1 = sub_39920();
	if (v1) {
		mass.stop_matcher.deny_ptr(v1);
		mass.coll_matcher.deny_ptr(v1);
	}
}

void actor_proj_fm_bolt2_e::add_sparks(int count, vec3_t position)
{
	vec3_t up(90.0f, 0.0f, 0.0f);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = sparks.add_particle();
		if (!p)
			return;
		p->pos = position;
		float yaw = rand() % 101 * 0.01;
		yaw *= 30.0f;
		vec3_t rotation(0.0f, 0.0f, rand() % 360);
		p->velocity.set(0.0f, 0.0f, 1.0f);
		p->velocity.rotate_yaw(yaw);
		p->velocity.rotate(rotation);
		p->velocity.rotate(up);
		float speed = (float)(rand() % 100);
		p->velocity *= speed + 20.0f;
		p->velocity *= 2.0f;
		p->life = 1.0f;
		p->size = 1.0f;
		p->gravity = true;
		p->shrink = 0.0f;
		p->additive = 2;
		p->alpha = 1.0f;
		p->fade = 1.0f;
		p->collision = PSYS_COLLIDE_NONE;
		p->ground_state = 1;
		p->is_trail = 0;
	}
}
