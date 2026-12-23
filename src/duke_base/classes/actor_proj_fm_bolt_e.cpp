// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/actor_proj_fm_bolt_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"
#include <stdlib.h>
#include "p3/if_ci.h"
#include "p3/if_rend.h"
#include "p3/p3_collide.h"
#include "pmd/engine_inline.h"

const char *classname_actor_proj_fm_bolt = "actor_proj_fm_bolt";

actor_proj_fm_bolt_e::actor_proj_fm_bolt_e()
{
	damage = 5.0f;
	done = false;
	flash_shader = 0;
	state = 0;
	spark_interval = 0.0f;
	spark_time = 0.2f;
	target_time = 0.8f;
	radius = 20.0f;
	single_bolt = true;
	move_time = 0.0f;
	start_offset.set(0.0f, 0.0f, 0.0f);
	end_offset.set(0.0f, 0.0f, 0.0f);
	part_count = 0;
	spark_shader_name.set("shaders/particles/electric_finger_spark.shd");
	flash_shader_name.set("shaders/particles/electric_finger_flash.shd");
	finger_shader_name.set("shaders/particles/electric_finger.shd");
	have_pre_draw = true;
	field_1314 = 0.0f;
	sparks_enabled = true;
	field_1318 = true;
}

actor_proj_fm_bolt_e::~actor_proj_fm_bolt_e()
{
	for (int i = 0; i < part_count; i++) {
		mem_sys_free(parts[i].data);
		delete parts[i].effect;
	}
}

void actor_proj_fm_bolt_e::destroy()
{
	class_12da78::destroy();
	bolt.release();
	sparks.release();
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
}

void actor_proj_fm_bolt_e::init()
{
	class_12da78::init();
	float now = (float)get_time();
	expire_time = now + 5.0f;
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x800, false);
	mass.stop_matcher.deny_superset(2, 0x800, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x20000000, false);
	mass.stop_matcher.deny_superset(2, 0x20000000, false);
	electric_finger_t *finger = &bolt;
	finger->fixed_end = true;
	finger->width = 6.0f;
	finger->set_shader(finger_shader_name.get_text());
	finger->init(20);
	finger->ignore(this, 0.2f, true, true);
	finger->active = true;
	finger->waves.reset();
	finger->waves.add(10.0f, 1.0f, 80.0f, 0.0f);
	finger->waves.add(2.0f, 10.0f, 15.0f, 0.0f);
	sparks.coll_matcher.reset_rules(false);
	sparks.stop_matcher.reset_rules(false);
	sparks.stop_matcher.deny_superset(0x100, 0x10000, false);
	sparks.stop_matcher.deny_superset(0x100, 0x20000, false);
	sparks.stop_matcher.accept_superset(0x100, 0, true);
	sparks.set_shader(spark_shader_name.get_text());
	sparks.alloc(40, 0);
	sparks.gravity.set(0.0f, -300.0f, 0.0f);
	flash = false;
	flash_shader = mm_precache(flash_shader_name.get_text());
	flash_vertices[0].set(-20.0f, 20.0f, 0.0f);
	flash_vertices[1].set(20.0f, 20.0f, 0.0f);
	flash_vertices[2].set(-20.0f, -20.0f, 0.0f);
	flash_vertices[3].set(20.0f, 20.0f, 0.0f);
	flash_vertices[4].set(20.0f, -20.0f, 0.0f);
	flash_vertices[5].set(-20.0f, -20.0f, 0.0f);
	flash_uv[0].set(0.0f, 0.0f);
	flash_uv[1].set(1.0f, 0.0f);
	flash_uv[2].set(0.0f, 1.0f);
	flash_uv[3].set(1.0f, 0.0f);
	flash_uv[4].set(1.0f, 1.0f);
	flash_uv[5].set(0.0f, 1.0f);
	flash_colors[0] = 0xffffffff;
	flash_colors[1] = 0xffffffff;
	flash_colors[2] = 0xffffffff;
	flash_colors[3] = 0xffffffff;
	flash_colors[4] = 0xffffffff;
	flash_colors[5] = 0xffffffff;
}

void actor_proj_fm_bolt_e::c_handler()
{
	class_12da78::c_handler();
}

void actor_proj_fm_bolt_e::update_model()
{
	if (field_1318) {
		field_1314 -= (float)get_tdelta();
		if (field_1314 <= 0.0f)
			field_1318 = false;
	}
	sparks.update(server);
	if (flash == true)
		update_flash();
	electric_finger_t *finger = &bolt;
	switch (state) {
	case 1:
		{
			float dt = get_tdelta();
			if (field_a18) {
				move_time -= dt;
				if (move_time <= 0.0f) {
					move_time = 0.2f;
					copy_parts();
				}
			} else {
				finger->active = false;
			}
			target_time -= dt;
			if (target_time <= 0.0f) {
				state++;
				move_time = 0.0f;
				for (int i = 0; i < part_count; i++) {
					parts[i].effect->flash_interval = 200.0f;
					parts[i].effect->set_active(false);
				}
			}
		}
		break;
	case 0:
		{
			finger->end = get_world_pos();
			vec3_t direction = mass.position_velocity;
			direction.normalize();
			finger->start = finger->end - direction * 30.0f;
		}
		break;
	}
	finger->update(server);
	bool active = false;
	for (int i = 0; i < part_count; i++) {
		parts[i].effect->update(server);
		if (parts[i].effect->is_active())
			active = true;
	}
	if ((done == true || is_expired()) && !active && !field_1318)
		remove();
}

void actor_proj_fm_bolt_e::update_single()
{
	if (spark_time > 0.2f)
		spark_time = 0.2f;
	sparks.update(server);
	if (flash == true)
		update_flash();
	electric_finger_t *finger = &bolt;
	switch (state) {
	case 1:
		{
			float dt = get_tdelta();
			if (field_a18) {
				move_time -= dt;
				if (move_time <= 0.0f) {
					move_time = 0.2f;
					random_on_sphere(&start_offset, radius);
					random_on_sphere(&end_offset, radius);
					target_position = field_a18->get_world_pos();
					finger->start = target_position + start_offset;
					finger->end = target_position + end_offset;
				}
				spark_time -= dt;
				if (spark_time <= 0.0f) {
					spark_time = spark_interval;
					V3_COPY(flash_position, finger->end);
					flash = true;
					flash_time = 0.2f;
					flash_alpha = 1.0f;
					flash_rate = 5.0f;
					add_sparks(5, finger->end);
				}
			} else {
				finger->active = false;
			}
			target_time -= dt;
			if (target_time <= 0.0f) {
				state++;
				move_time = 0.0f;
			}
		}
		break;
	case 0:
		{
			finger->end = get_world_pos();
			vec3_t direction = mass.position_velocity;
			direction.normalize();
			finger->start = finger->end - direction * 30.0f;
		}
		break;
	}
	finger->update(server);
	if ((done == true || is_expired()) && !flash && !sparks.active())
		remove();
}

void actor_proj_fm_bolt_e::touch(colldesc_t *desc)
{
	if (done == true)
		return;
	class_12da78::touch(desc);
	flash_position = get_world_pos();
	if (desc->entity->type & 2) {
		class_137000 *target = (class_137000 *)desc->entity;
		target->vf_102(0, damage, mass.position_velocity, this, sub_398a0());
		vec3_t direction = mass.position_velocity;
		direction.normalize();
		flash_position += direction * 10.0f;
		state = 1;
		spark_interval = spark_time;
		target_position = ((object_e *)desc->entity)->get_world_pos();
		if (field_a18)
			field_a18->sub_8b580(this);
		target->sub_8b520(this);
		if (!single_bolt)
			set_model();
	} else {
		state = 2;
	}
	if (sparks_enabled)
		add_sparks(5, get_world_pos());
	flash = true;
	flash_time = 0.2f;
	flash_alpha = 1.0f;
	flash_rate = 5.0f;
	done = true;
}

void actor_proj_fm_bolt_e::remove()
{
	if (!pending_signal && !replicated)
		srv_kill(server, this);
}

void actor_proj_fm_bolt_e::pre_draw()
{
	class_12da78::pre_draw();
	if (field_a18)
		field_a18->update_transforms();
	if (single_bolt)
		update_single();
	else
		update_model();
}

void actor_proj_fm_bolt_e::draw(const vec3_t &camera)
{
	actor_model_e::draw(camera);
	if (single_bolt)
		draw_single(camera);
	else
		draw_model(camera);
}

void actor_proj_fm_bolt_e::draw_model(const vec3_t &camera)
{
	switch (state) {
	case 1:
	case 2:
		if (field_a18) {
			rend_push_mult(&field_a18->mass.axial.matrix, &field_a18->mass.axial.inverse);
			for (int i = 0; i < part_count; i++)
				parts[i].effect->draw(camera);
			rend_pop();
		}
		break;
	case 0:
		bolt.draw();
		break;
	}
	sparks.draw(camera, true);
	if (flash == true)
		draw_flash();
}

void actor_proj_fm_bolt_e::draw_single(const vec3_t &camera)
{
	switch (state) {
	case 1:
		if (field_a18) {
			electric_finger_t *finger = &bolt;
			target_position = field_a18->get_world_pos();
			bolt.start = target_position + start_offset;
			bolt.end = target_position + end_offset;
		}
		break;
	}
	if (state < 2)
		bolt.draw();
	sparks.draw(camera, true);
	if (flash == true)
		draw_flash();
}

// The electricity covers the model of the target, see model_electric_t::set_model.
void actor_proj_fm_bolt_e::set_model()
{
	actor_model_e *target = 0;
	bool valid = true;
	if (field_a18 && (field_a18->type & 2) && (field_a18->type_user & 2)) {
		target = (actor_model_e *)field_a18;
		if (!target->model_inst)
			valid = false;
	} else {
		valid = false;
	}
	c_item_t *model = (c_item_t *)target->model_inst;
	if (!model) {
		remove();
		return;
	}
	effect_skin_t *skin = (effect_skin_t *)model->get_mem_fix();
	if (skin) {
		int count = skin->part_count;
		if (count >= 1 && valid) {
			int next = 0;
			for (int i = 0; i < count; i++) {
				if (count > 10) {
					if (i < next)
						continue;
					next += count / 10;
				}
				if (!skmod_get_part_visible(target->model_inst, i))
					continue;
				model_effect_part_t<electric_effect_t> *part = &parts[part_count];
				int vertices = skin->vertex_counts[i];
				part->index = i;
				part->size = skmod_copy_mesh(target->model_inst, i, 0, 0);
				part->data = (vec3_t *)mem_sys_alloc(part->size);
				part->vertex_count = vertices;
				part->effect = new electric_effect_t;
				electric_mesh_desc_t desc;
				desc.vertex_count = vertices;
				desc.index_count = skin->index_counts[i];
				desc.vertices = part->data;
				desc.normals = part->data + vertices;
				desc.indices = (unsigned short *)(part->data + vertices * 2);
				desc.finger_count = 1;
				desc.offset = 0.5f;
				desc.min_delay = 0.02f;
				desc.max_delay = 0.2f;
				desc.finger_shader = finger_shader_name;
				desc.flash_shader = flash_shader_name;
				desc.spark_shader = spark_shader_name;
				desc.sparks = sparks_enabled;
				part->effect->init(desc);
				part->effect->set_interval(rand() % 400 * 0.001f + 0.3f);
				part_count++;
				if (part_count >= 10)
					break;
			}
			copy_parts();
		}
	}
	if (target->model_inst && skin)
		((c_item_t *)target->model_inst)->unfix(1);
}

void actor_proj_fm_bolt_e::copy_parts()
{
	if (field_a18 && (field_a18->type & 2) && (field_a18->type_user & 2)) {
		actor_model_e *target = (actor_model_e *)field_a18;
		if (target->model_inst) {
			for (int i = 0; i < part_count; i++)
				skmod_copy_mesh(target->model_inst, parts[i].index, parts[i].data, parts[i].size);
		}
	}
}

void actor_proj_fm_bolt_e::store_user_state(void *file)
{
	int version = 1;
	class_12d858::store_user_state(file);
	vfs_write(file, &version, 4);
}

void actor_proj_fm_bolt_e::restore_user_state(void *file)
{
	class_12d858::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
}

void actor_proj_fm_bolt_e::update_flash()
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

void actor_proj_fm_bolt_e::draw_flash()
{
	vec3_t position = flash_position;
	matrix_t m;
	m.unify();
	m.translate(position);
	if (wm_get_object) {
		object_e *view = (object_e *)wm_get_object(0);
		if (view && (view->type & 2) && (view->type_user & 0x200)) {
			vec3_t v4;
			vec3_t eye;
			eye = view->get_world_pos();
			vec3_t angles = position - eye;
			cartes_2_ypr(&angles, angles);
			m.rotate(angles);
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

void actor_proj_fm_bolt_e::physics()
{
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	entity_base_t *shield = sub_39920();
	if (shield) {
		mass.stop_matcher.deny_ptr(shield);
		mass.coll_matcher.deny_ptr(shield);
	}
}

void actor_proj_fm_bolt_e::add_sparks(int count, vec3_t position)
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

void actor_proj_fm_bolt_e::random_on_sphere(vec3_t *position, float radius)
{
	float yaw = rand() % 101 * 0.01f;
	yaw *= 360.0f;
	vec3_t rotation(0.0f, 0.0f, rand() % 360);
	vec3_t v(0.0f, 0.0f, 1.0f);
	v.rotate_yaw(yaw);
	v.rotate(rotation);
	*position = v * radius;
}
