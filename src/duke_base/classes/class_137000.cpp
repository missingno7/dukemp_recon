

// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "p3/p3_collide.h"
#include "game/gen/class_137000.h"
#include "game/monst_types.h"
#include "game/ui_window3d.h"
#include "game/gen/class_12b838.h"
#include "game/gen/class_12d858.h"
#include "game/gen/game_module_t.h"
#include "game/gen/mover_sub_e.h"
#include "game/gen/ui_handler_default_e.h"
#include "plugins/p3_inl.h"

class_137000::class_137000()
{
	type |= 2;
	mass.coll_matcher.deny_ptr(this);
	mass.stop_matcher.deny_ptr(this);
	field_a14 = false;
	field_a20 = 0;
	field_a18 = 0;
	projectiles.list.init_mm(2, &projectiles.mm);
	field_a15 = false;
	popups.init_mm(4, &game_module->mm);
	field_a1c = 0;
}

class_137000::~class_137000()
{
	attached_object_t *next;
	for (attached_object_t *node = field_a20; node; node = next) {
		next = node->next;
		sub_8b580(node->object);
	}
	if (field_a18)
		field_a18->sub_8b580(this);
	sub_8bb20();
	while (projectiles.list.get_count())
		projectiles.list.remove_first();
	popups.remove_all();
}

void class_137000::destroy()
{
	object_e::destroy();
	while (popups.get_first())
		sub_8c030((popup_text_t *)popups.get_ptr(popups.get_first()));
}

void class_137000::c_handler()
{
	entity_t::c_handler();
	if (field_a1c > 0) {
		field_a1c--;
	}
}

void class_137000::vf_98(const vec3_t &size)
{
	mass.dimensions = size;
	build_collision_data();
	compute_bbox();
	compute_bsphere();
}

void class_137000::vf_97(entity_proc_t *new_server)
{
	if (new_server != server) {
		srv_remove(server, this);
		srv_insert(new_server, this);
	}
}

void class_137000::possessed()
{
	object_e::possessed();
	if (owner && (owner->type & 1)) {
		((object_e *)owner)->mass.coll_matcher.deny_ptr(this);
		((object_e *)owner)->mass.stop_matcher.deny_ptr(this);
	}
}

void class_137000::dropped()
{
	object_e::dropped();
	if (owner && (owner->type & 1)) {
		((object_e *)owner)->mass.coll_matcher.reset_ptr(this);
		((object_e *)owner)->mass.stop_matcher.reset_ptr(this);
	}
}

void class_137000::vf_95()
{
	field_a14 = true;
}

void class_137000::vf_96()
{
	field_a14 = false;
}

vec3_t class_137000::vf_100()
{
	vec3_t velocity = mass.position_velocity;
	if (owner && (owner->type & 2))
		velocity += ((class_137000 *)owner)->vf_100();
	return velocity;
}

void class_137000::vf_105(vec3_t *out, vec3_t from)
{
	vec3_t below, hit;
	below = from;
	below[1] = -1e9f;
	if (phys_bound_collide(server, from, below, mass.dimensions, &hit, &mass.stop_matcher, &mass.stop_matcher)) {
		*out = from;
		(*out)[1] = hit[1];
	}
}

void class_137000::sub_8b520(class_137000 *object)
{
	if (object && !object->field_a18) {
		attached_object_t *node = (attached_object_t *)mem_sys_alloc(sizeof(attached_object_t));
		node->object = object;
		node->prev = 0;
		node->next = 0;
		if (field_a20)
			field_a20->prev = node;
		node->next = field_a20;
		field_a20 = node;
		object->field_a18 = this;
	}
}

void class_137000::sub_8b580(class_137000 *object)
{
	if (object && field_a20) {
		attached_object_t *next;
		for (attached_object_t *node = field_a20; node; node = next) {
			next = node->next;
			if (node->object == object) {
				object->field_a18 = 0;
				if (node->next)
					node->next->prev = node->prev;
				if (node->prev)
					node->prev->next = node->next;
				if (node == field_a20)
					field_a20 = node->next;
				mem_sys_free(node);
			}
		}
	}
}

void class_137000::net_recv_update(bool)
{
	unsigned char code;
	while (net_receive_u8(&code) > 0)
		vf_106(code);
}

void class_137000::vf_101(int type, float damage, const damage_source_t *source)
{
	vf_102(type, damage, source->velocity, source->inflictor, source->attacker);
}

bool class_137000::clip_vector(object_e *object, cdata_t *data, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *hit, vec4_t *plane, void **info)
{
	if (field_a15) {
		axial_t axial;
		axial.rotate(mass.c_rotation);
		vec3_t start, end, dim;
		dim.addm(mass.dimensions, size);
		mult_point_matrixf(&start, &from, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		mult_point_matrixf(&end, &to, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		if (!cdata_clip_vector(data, start, end, dim, hit, plane))
			return false;
		mult_point_matrixf(hit, hit, &axial.matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		if (plane)
			transform_plane(plane, axial.matrix);
		return true;
	}
	return object_e::clip_vector(object, data, from, to, size, hit, plane, info);
}

bool class_137000::clip_point(object_e *object, cdata_t *data, const vec3_t &pos, const vec3_t &size)
{
	if (field_a15) {
		axial_t axial;
		axial.rotate(mass.c_rotation);
		vec3_t start, dim;
		dim.addm(mass.dimensions, size);
		mult_point_matrixf(&start, &pos, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		return cdata_clip_point(data, start, dim);
	}
	return object_e::clip_point(object, data, pos, size);
}

int class_137000::refl_planes(object_e *object, cdata_t *data, const vec3_t &pos, const vec3_t &dir, const vec3_t &size, vec4_t *planes, int max)
{
	if (field_a15) {
		axial_t axial;
		axial.rotate(mass.c_rotation);
		vec3_t start, vector;
		mult_point_matrixf(&start, &pos, &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
		axial.inverse.mult_vector(&vector, dir);
		int count = object_e::refl_planes(object, data, start, vector, size, planes, max);
		if (count) {
			if (count > 0)
				max = count;
			int i = max - 1;
			do {
				transform_plane(&planes[i], axial.matrix);
			} while (i--);
		}
		return count;
	}
	return object_e::refl_planes(object, data, pos, dir, size, planes, max);
}

void class_137000::block(object_e *blocker, object_e *blocked)
{
	if (blocker != blocked && field_a1c <= 0) {
		if ((blocker->type & 0x200000) && (blocker->type_user & 8)) {
			mover_adv_e *mover = (mover_adv_e *)blocker;
			if (mover->when_blocked == 0) {
				vf_102(2, 100000.0f, vec3_t(0.0f, 0.0f, 0.0f), mover, mover);
			} else if (mover->when_blocked == 1) {
				mover->vf_119();
				mover->jumped = true;
			}
			if (blocker->type_user & 0x10)
				((mover_sub_e *)blocker)->vf_121(this);
		}
		field_a1c = 2;
	}
}

void class_137000::sub_8ba80(class_12d858 *projectile)
{
	if (projectile && sub_8bae0(projectile) != true)
		projectiles.list.append(projectile);
}

void class_137000::sub_8bab0(class_12d858 *projectile)
{
	if (projectile)
		projectiles.list.remove_ptr_try(projectile);
}

bool class_137000::sub_8bae0(class_12d858 *projectile)
{
	if (projectile) {
		for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos)) {
			if (projectile == projectiles.list.get_ptr(projectiles.pos))
				return true;
		}
	}
	return false;
}

void class_137000::sub_8bb20()
{
	for (projectiles.pos = projectiles.list.get_first(); projectiles.pos; projectiles.pos = projectiles.list.get_next(projectiles.pos))
		((class_12d858 *)projectiles.list.get_ptr(projectiles.pos))->sub_39980(0);
}

void class_137000::sub_8bb60(float distance)
{
	monst_alert_t alert;
	alert.kind = 0;
	alert.position = get_world_pos();
	spawn_search("s=%d?t=%d?g=%d", sid, 2, 0x20);
	for (entity_t *e = spawn_search_get(); e; e = spawn_search_get()) {
		if ((e->type & 2) && (e->type_user & 0x20) && e != this) {
			class_12b838 *monster = (class_12b838 *)e;
			if (alert.position.dist_squared(monster->get_world_pos()) <= distance)
				monster->vf_190(&alert);
		}
	}
	spawn_search_stop();
}

float class_137000::sub_8bc30(vec3_t pos, object_e *object, float radius)
{
	float size = object->mass.bsphere.radius;
	vec3_t delta;
	if (object->type & 2)
		delta.subm(pos, ((class_137000 *)object)->vf_94(&size));
	else
		delta.subm(pos, object->get_world_pos());
	float length2 = delta.length_squared();
	float length = sqrtf(length2);
	if (length - size > radius)
		return radius + 1.0f;
	float min_x = object->mass.bbox.min[0];
	float min_y = object->mass.bbox.min[1];
	float min_z = object->mass.bbox.min[2];
	float max_x = object->mass.bbox.max[0];
	float max_y = object->mass.bbox.max[1];
	float max_z = object->mass.bbox.max[2];
	bool in_x = false, in_y = false, in_z = false;
	if (delta[0] >= min_x && delta[0] <= max_x)
		in_x = true;
	if (delta[1] >= min_y && delta[1] <= max_y)
		in_y = true;
	if (delta[2] >= min_z && delta[2] <= max_z)
		in_z = true;
	if (in_x && in_y && in_z)
		return 0.0f;
	float x0 = delta[0] - min_x;
	float x1 = delta[0] - max_x;
	float y0 = delta[1] - min_y;
	float y1 = delta[1] - max_y;
	float z0 = delta[2] - min_z;
	float z1 = delta[2] - max_z;
	x0 *= x0;
	x1 *= x1;
	y0 *= y0;
	y1 *= y1;
	z0 *= z0;
	z1 *= z1;
	float best = x0;
	best += y1;
	best += z1;
	vec3_t corner(min_x, max_y, max_z);
	float dist = x1;
	dist += y1;
	dist += z1;
	if (dist < best) {
		best = dist;
		corner.set(max_x, max_y, max_z);
	}
	dist = x1;
	dist += y1;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(max_x, max_y, min_z);
	}
	dist = x0;
	dist += y1;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(min_x, max_y, min_z);
	}
	dist = x0;
	dist += y0;
	dist += z1;
	if (dist < best) {
		best = dist;
		corner.set(min_x, min_y, max_z);
	}
	dist = x1;
	dist += y0;
	dist += z1;
	if (dist < best) {
		best = dist;
		corner.set(max_x, min_y, max_z);
	}
	dist = x1;
	dist += y0;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(max_x, min_y, min_z);
	}
	dist = x0;
	dist += y0;
	dist += z0;
	if (dist < best) {
		best = dist;
		corner.set(min_x, min_y, min_z);
	}
	float t = vec3_dot(delta, corner) / length2;
	if (t > 1.0f)
		return 0.0f;
	return (1.0f - t) * length;
}

popup_text_t *class_137000::sub_8bfc0()
{
	popup_text_t *popup = (popup_text_t *)mem_sys_alloc(sizeof(popup_text_t));
	if (popup) {
		popup->local = false;
		popup->window = 0;
		popup->alpha = 0.0f;
		popup->color = 0;
		popup->pos.set(0.0f, 0.0f, 0.0f);
		popup->width = 0.0f;
		popup->height = 0.0f;
		popup->window = ui_winsert3d_src(server, classname_ui_handler_default, "ui/scripts/scr_actor_text.sc");
		popups.append(popup);
	}
	return popup;
}

void class_137000::sub_8c030(popup_text_t *entry)
{
	vptrlist_t::node_t *node = popups.find_ptr_try(entry, 0);
	popup_text_t *popup = node ? (popup_text_t *)popups.get_ptr(node) : 0;
	if (node && popup) {
		ui_wremove3d(server, popup->window);
		popups.remove_pos(node);
		mem_sys_free(popup);
	}
}

// The popup texts: each one a quad of its width and height at its position, which may be local to the model.
void class_137000::draw(const vec3_t &camera)
{
	object_e::draw(camera);
	for (vptrlist_t::node_t *node = popups.get_first(); node; node = popups.get_next(node)) {
		popup_text_t *popup = (popup_text_t *)popups.get_ptr(node);
		vec3_t axis[2];
		vec3_t pos;
		pos = popup->pos;
		if (popup->local)
			mass.axial.matrix.mult_point(&pos);
		axis[0].set(popup->width, 0.0f, 0.0f);
		axis[1].set(0.0f, popup->height, 0.0f);
		ui_wdraw3d(popup->window, pos, axis[0], axis[1], 1);
	}
}

void class_137000::vf_99(camera_shot_t *shot)
{
}

void class_137000::update_local_transforms()
{
	mass.axial.translate(mass.r_position);
	mass.axial.rotate(mass.c_rotation);
}

