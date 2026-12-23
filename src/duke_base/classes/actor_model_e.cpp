

// Names: see the header.
#include "game/menu_command.h"
#include "game/gen/actor_model_e.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <windows.h>

const char *classname_actor_model = "actor_model";

static vec3_t def_model_scale(1.0f, 1.0f, 1.0f);

evalue_def_t actor_model_e::evd_model_path = { &object_e::evd_useable, "model_path", 0, "", ET_SKMOD, 0x1, 64, -1, offsetof(actor_model_e, model_path), -1, -1, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_skin_path = { &actor_model_e::evd_model_path, "skin_path", 0, "", ET_SKIN, 0x3, 64, 1, offsetof(actor_model_e, skin_path), -1, offsetof(actor_model_e, skin_path_count), 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_skin_part = { &actor_model_e::evd_skin_path, "skin_part", 0, "", ET_STRING, 0x3, 32, 1, offsetof(actor_model_e, skin_part), -1, offsetof(actor_model_e, skin_part_count), 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_model_scale = { &actor_model_e::evd_skin_part, "model_scale", 0, &def_model_scale, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(actor_model_e, model_scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t actor_model_e::evd_att_bone_prnt = { &actor_model_e::evd_model_scale, "att_bone_prnt", 0, "", ET_STRING, 0x3, 32, 1, offsetof(actor_model_e, att_bone_prnt), -1, offsetof(actor_model_e, att_bone_prnt_count), 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_bone_chld = { &actor_model_e::evd_att_bone_prnt, "att_bone_chld", 0, "", ET_STRING, 0x3, 32, 1, offsetof(actor_model_e, att_bone_chld), -1, offsetof(actor_model_e, att_bone_chld_count), 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_model = { &actor_model_e::evd_att_bone_chld, "att_model", 0, "", ET_SKMOD, 0x3, 64, 1, offsetof(actor_model_e, att_model), -1, offsetof(actor_model_e, att_model_count), 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_skin = { &actor_model_e::evd_att_model, "att_skin", 0, "", ET_SKIN, 0x3, 64, 1, offsetof(actor_model_e, att_skin), -1, offsetof(actor_model_e, att_skin_count), 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_attach = { &actor_model_e::evd_att_skin, "attach", 0, 0, ET_STRUCT, 0x1, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"att_bone_prnt att_bone_chld att_model att_skin" };
evalue_def_t actor_model_e::evd_skins = { &actor_model_e::evd_attach, "skins", 0, 0, ET_STRUCT, 0x1, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"skin_path skin_part" };

actor_model_e::actor_model_e()
{
	type_user |= 2;
	model_path[0] = 0;
	skin_path = 0;
	skin_part = 0;
	skin_path_count = 0;
	skin_part_count = 0;
	att_bone_prnt = 0;
	att_bone_chld = 0;
	att_model = 0;
	att_skin = 0;
	att_bone_prnt_count = 0;
	att_bone_chld_count = 0;
	att_model_count = 0;
	att_skin_count = 0;
	model_scale = def_model_scale;
	height_scale = 1.0f;
	draw_enabled = true;
	model_enabled = true;
	debug_draw_level = 1;
	anim = 0;
	mass.coll_exact = false;
	collide_outside_bounds = false;
	model_inst = 0;
	attachments = 0;
	attachment_count = 0;
	exact_collision_enabled = false;
}

actor_model_e::~actor_model_e()
{
	mem_sys_free(skin_path);
	mem_sys_free(skin_part);
	mem_sys_free(att_bone_prnt);
	mem_sys_free(att_bone_chld);
	mem_sys_free(att_model);
	mem_sys_free(att_skin);
}

void actor_model_e::free_attachments()
{
	for (int i = 0; i < attachment_count; i++) {
		skmod_detach_model(attachments[i]);
		skmod_unoverlay_model(attachments[i]);
		skmod_free(attachments[i]);
	}
	mem_sys_free(attachments);
	attachments = 0;
	attachment_count = 0;
}

void actor_model_e::free_model()
{
	free_attachments();
	if (model_inst) {
		skmod_free(model_inst);
	}
	model_inst = 0;
}

bool actor_model_e::has_model_owner()
{
	return owner && (owner->type & 2) && (owner->type_user & 2);
}

void actor_model_e::update_local_transforms()
{
	class_137000::update_local_transforms();
}

void actor_model_e::init()
{
	object_e::init();
	load_model();
	load_attachments();
}

void actor_model_e::destroy()
{
	free_model();
	class_137000::destroy();
}

void actor_model_e::edit_destroy()
{
	free_model();
	entity_base_t::edit_destroy();
}

void actor_model_e::load_model()
{
	if (strlen(model_path)) {
		if (skin_path_count > 0 && skin_path[0]) {
			set_model_skin(model_path, skin_path);
		} else {
			set_model_skin(model_path, 0);
		}
		for (unsigned int i = 0; model_inst && skin_path_count > 1 && i < max(skin_path_count, (unsigned int)skmod_get_part_count(model_inst)); i++) {
			unsigned int part = min(i, skin_part_count - 1);
			unsigned int skin = min(i, skin_path_count - 1);
			if (skin_path[skin * 64]) {
				if (skin_part_count > 0 && skin_part[part * 32]) {
					set_part_skin_by_name(&skin_part[part * 32], &skin_path[skin * 64]);
				} else {
					set_part_skin(i, &skin_path[skin * 64]);
				}
			}
		}
	}
}

void actor_model_e::load_attachments()
{
	free_attachments();
	for (unsigned int i = 0; i < att_model_count; i++) {
		const char *skin = 0;
		const char *path = 0;
		const char *child_bone = 0;
		const char *parent_bone = 0;
		if (strlen(&att_model[i * 64])) {
			path = &att_model[i * 64];
		}
		if (att_bone_prnt_count > i && strlen(&att_bone_prnt[i * 32])) {
			parent_bone = &att_bone_prnt[i * 32];
		}
		if (att_bone_chld_count > i && strlen(&att_bone_chld[i * 32])) {
			child_bone = &att_bone_chld[i * 32];
		}
		if (att_skin_count > i && strlen(&att_skin[i * 64])) {
			skin = &att_skin[i * 64];
		}
		if (i == 0 && has_model_owner()) {
			((actor_model_e *)owner)->attach_actor(parent_bone, child_bone, this);
		} else {
			attach_model(parent_bone, child_bone, path, skin);
		}
	}
}

void actor_model_e::attach_model(const char *parent_bone, const char *child_bone, const char *path, const char *skin)
{
	if (model_inst && path && path[0]) {
		skmod_model_t *part = skmod_alloc(path, 0, 0);
		if (part) {
			int i;
			for (i = 0; i < skmod_get_part_count(part); i++) {
				skmod_set_shader_by_name(part, skin, i);
			}
			for (i = 0; i < skmod_get_part_count(part); i++) {
				if (stricmp(skmod_get_part_name(part, i), "hide") == 0) {
					skmod_set_part_visible(part, i, false);
				}
			}
			skmod_model_t **list = (skmod_model_t **)mem_sys_alloc((attachment_count + 1) * sizeof(skmod_model_t *));
			memcpy(list, attachments, attachment_count * sizeof(skmod_model_t *));
			mem_sys_free(attachments);
			attachments = list;
			attachments[attachment_count] = part;
			if (parent_bone && parent_bone[0]) {
				skmod_attach_model(model_inst, parent_bone, attachments[attachment_count], child_bone);
				attachment_count++;
			} else {
				skmod_overlay_model(model_inst, attachments[attachment_count]);
				attachment_count++;
			}
		}
	}
}

void actor_model_e::attach_actor(const char *parent_bone, const char *child_bone, actor_model_e *actor)
{
	if (actor) {
		if (actor->model_inst && model_inst) {
			if (child_bone && child_bone[0]) {
				skmod_attach_model(model_inst, parent_bone, actor->model_inst, child_bone);
			} else {
				skmod_overlay_model(model_inst, actor->model_inst);
			}
		}
		possess(actor);
	}
}

void actor_model_e::detach_actor(actor_model_e *actor)
{
	if (actor) {
		if (actor->model_inst) {
			skmod_detach_model(actor->model_inst);
			skmod_unoverlay_model(actor->model_inst);
			skmod_set_model_position(actor->model_inst, vec3_t(0.0f, 0.0f, 0.0f));
		}
		drop(actor);
	}
}

void actor_model_e::set_model(const char *path, const char **shaders, int shader_count)
{
	free_model();
	model_enabled = true;
	model_inst = skmod_alloc(path, shaders, shader_count);
	if (model_inst) {
		skmod_set_model_enabled(model_inst, true);
	}
}

void actor_model_e::set_model_skin(const char *path, const char *skin)
{
	const char *shader = skin;
	free_model();
	if (path && path[0]) {
		model_inst = skmod_alloc(path, &shader, skin && skin[0] ? 1 : 0);
		if (model_inst) {
			int count = skmod_get_part_count(model_inst);
			if (count > 1) {
				for (int i = 1; i < count; i++) {
					skmod_set_shader_by_name(model_inst, skin, i);
				}
			}
		}
	}
}

void actor_model_e::set_part_skin(int part, const char *skin)
{
	skmod_set_shader_by_name(model_inst, skin, part);
}

void actor_model_e::set_part_skin_by_name(const char *part, const char *skin)
{
	skmod_set_shader_by_part_name(model_inst, skin, part);
}

void actor_model_e::c_handler()
{
	class_137000::c_handler();
}

void actor_model_e::update_dimensions(bool with_attachments)
{
	vec3_t size;
	if (!model_inst) {
		load_model();
		load_attachments();
	}
	if (model_inst) {
		vec3_t low, high;
		skmod_calc_dimensions(model_inst, &low, &high);
		low *= model_scale;
		high *= model_scale;
		if (with_attachments) {
			for (int i = 0; i < attachment_count; i++) {
				vec3_t part_low, part_high;
				skmod_calc_dimensions(attachments[i], &part_low, &part_high);
				part_low *= model_scale;
				part_high *= model_scale;
				if (part_low[0] < low[0]) {
					low[0] = part_low[0];
				}
				if (part_high[0] > high[0]) {
					high[0] = part_high[0];
				}
				if (part_low[1] < low[1]) {
					low[1] = part_low[1];
				}
				if (part_high[1] > high[1]) {
					high[1] = part_high[1];
				}
				if (part_low[2] < low[2]) {
					low[2] = part_low[2];
				}
				if (part_high[2] > high[2]) {
					high[2] = part_high[2];
				}
			}
		}
		size[0] = max(fabs(low[0]), fabs(high[0]));
		size[1] = max(fabs(low[1]), fabs(high[1]));
		size[2] = max(fabs(low[2]), fabs(high[2]));
	} else {
		size.set(0.0f, 0.0f, 0.0f);
	}
	vf_98(size);
}

void actor_model_e::set_height_scale(float scale)
{
	if (scale >= 0.0f) {
		scale = V_MAX(0.0f, V_MIN(1.0f, scale));
	} else {
		scale = V_MAX(-1.0f, V_MIN(0.0f, scale));
	}
	if (fabs(scale) > fabs(height_scale)) {
		vec3_t from, to;
		to[0] = to[2] = 0.0f;
		from[0] = from[2] = 0.0f;
		if (height_scale >= 0.0f) {
			from[1] = height_scale * mass.dimensions[1] * 2.0f - mass.dimensions[1] + 0.01f;
			to[1] = scale * mass.dimensions[1] * 2.0f - mass.dimensions[1] - 0.01f;
		} else {
			from[1] = mass.dimensions[1];
			from[1] -= (-height_scale) * from[1] * 2.0f;
			from[1] -= 0.01f;
			to[1] = mass.dimensions[1];
			to[1] -= scale * to[1] * 2.0f;
			to[1] += 0.01f;
		}
		from += get_world_pos();
		to += get_world_pos();
		vec3_t size;
		size = mass.dimensions;
		size[1] = 0.01f;
		vec3_t hit;
		if (!phys_bound_collide(server, from, to, size, &hit, &mass.stop_matcher, &mass.stop_matcher)) {
			height_scale = scale;
		}
	} else {
		height_scale = scale;
	}
	if (height_scale >= 0.0f) {
		mass.dimensions_yred = (1.0f - height_scale) * mass.dimensions[1];
	} else {
		mass.dimensions_yred = -((1.0f - -height_scale) * mass.dimensions[1]);
	}
}

void actor_model_e::get_bounds(bbox_t *bounds)
{
	if (height_scale >= 0.0f) {
		bounds->set(mass.bbox.min[0], mass.bbox.min[1], mass.bbox.min[2], mass.bbox.max[0], mass.bbox.max[1] - (mass.bbox.max[1] - mass.bbox.min[1]) * (1.0f - height_scale), mass.bbox.max[2]);
	} else {
		bounds->set(mass.bbox.min[0], mass.bbox.min[1] - ((1.0f - (-height_scale)) * (mass.bbox.min[1] - mass.bbox.max[1])), mass.bbox.min[2], mass.bbox.max[0], mass.bbox.max[1], mass.bbox.max[2]);
	}
	bounds->expand();
}

unsigned int actor_model_e::vis_samplepoints(const vec3_t **points)
{
	*points = mass.bbox.points;
	return 8;
}

bool actor_model_e::ray_collide(const vec3_t &from, const vec3_t &to, vec3_t *point, vec4_t *plane, void **clist, int *material)
{
	bool hit = object_e::ray_collide(from, to, point, plane, 0, 0);
	if ((hit || collide_outside_bounds) && model_inst && exact_collision_enabled) {
		vec3_t local_from, local_to, local_point, normal;
		mass.axial.inverse.mult_point(&local_from, from);
		mass.axial.inverse.mult_point(&local_to, to);
		hit = skmod_ray_collide(model_inst, local_from, local_to, &local_point, &normal);
		if (hit) {
			mass.axial.matrix.mult_vector(&normal);
			mass.axial.matrix.mult_point(&local_point);
			if (point) {
				*point = local_point;
			}
			if (plane) {
				construct_equation(local_point, normal, plane);
			}
		}
	}
	return hit;
}

bool actor_model_e::exact_collision(object_e *other, const vec3_t &from, const vec3_t &to, const vec3_t &size, vec3_t *point, vec4_t *plane, void **clist)
{
	bool hit = object_e::exact_collision(other, from, to, size, point, plane, clist);
	if (exact_collision_enabled && model_inst && (!other || (other->type & 2) && (other->type_user & 0x400))) {
		vec3_t local_from, local_to, local_point, normal;
		mass.axial.inverse.mult_vector(&local_from, from);
		mass.axial.inverse.mult_vector(&local_to, to);
		hit = skmod_ray_collide(model_inst, local_from, local_to, &local_point, &normal);
		if (hit) {
			mass.axial.matrix.mult_vector(&normal);
			mass.axial.matrix.mult_vector(&local_point);
			if (point) {
				*point = local_point;
			}
			if (plane) {
				construct_equation(local_point, normal, plane);
			}
		}
	}
	return hit;
}

void actor_model_e::draw(const vec3_t &camera)
{
	vec3_t center;
	bool visible = true;
	class_137000::draw(camera);
	update_transforms();
	if (!field_a14) {
		if (owner && !(owner->type & 0x100)) {
			get_bone_world_pos(&center, 0);
		} else {
			center = get_world_pos();
		}
		visible = draw_enabled && rend_sphere_visible(center, mass.bsphere.radius);
	}
	if (model_inst && model_enabled != visible) {
		model_enabled = visible;
		skmod_set_model_enabled(model_inst, visible);
		for (int i = 0; i < attachment_count; i++) {
			skmod_set_model_enabled(attachments[i], model_enabled);
		}
	}
	if (visible) {
		if (game_module->sub_e6eb0() >= debug_draw_level && mass.physics) {
			bbox_t bounds;
			vec3_t line[2];	// from the center to the front
			matrix_t translation;
			rend_set_projection_type(PM_FRUSTUM);
			line[0] = get_world_pos();
			line[1].set(0.0f, 0.0f, mass.dimensions[2] * 2.0f);
			mass.axial.matrix.mult_vector(&line[1]);
			line[1] += line[0];
			rend_line_plain(0xff00, line[0], line[1]);
			get_bounds(&bounds);
			mass.axial.matrix.mult_point(&line[0], vec3_t(0.0f, 0.0f, 0.0f));
			translation.unify();
			translation.translate(line[0]);
			bounds.transform(&translation);
			rend_line_plain(0xff00, bounds.transformed[0], bounds.transformed[1]);
			rend_line_plain(0xff00, bounds.transformed[0], bounds.transformed[2]);
			rend_line_plain(0xff00, bounds.transformed[2], bounds.transformed[3]);
			rend_line_plain(0xff00, bounds.transformed[3], bounds.transformed[1]);
			rend_line_plain(0xff00, bounds.transformed[4], bounds.transformed[5]);
			rend_line_plain(0xff00, bounds.transformed[4], bounds.transformed[6]);
			rend_line_plain(0xff00, bounds.transformed[6], bounds.transformed[7]);
			rend_line_plain(0xff00, bounds.transformed[7], bounds.transformed[5]);
			rend_line_plain(0xff00, bounds.transformed[0], bounds.transformed[4]);
			rend_line_plain(0xff00, bounds.transformed[1], bounds.transformed[5]);
			rend_line_plain(0xff00, bounds.transformed[2], bounds.transformed[6]);
			rend_line_plain(0xff00, bounds.transformed[3], bounds.transformed[7]);
		}
		if (draw_enabled && model_inst) {
			axial_t axial = mass.axial;
			axial.scale(model_scale);
			rend_push_mult(&axial.matrix, &axial.inverse);
			skmod_draw(model_inst);
			for (int i = 0; i < attachment_count; i++) {
				skmod_draw(attachments[i]);
			}
			rend_pop();
		}
	}
}

void actor_model_e::get_bone_local_pos(vec3_t *pos, int bone)
{
	matrix_t transform;
	pos->set(0.0f, 0.0f, 0.0f);
	skmod_get_bone_transform(model_inst, bone, &transform);
	transform.mult_point(pos);
}

void actor_model_e::get_bone_local_pos(vec3_t *pos, const char *bone)
{
	get_bone_local_pos(pos, skmod_get_bone_index(model_inst, bone));
}

void actor_model_e::get_bone_world_pos(vec3_t *pos, int bone)
{
	if (model_inst) {
		matrix_t transform;
		pos->set(0.0f, 0.0f, 0.0f);
		skmod_get_bone_transform(model_inst, bone, &transform);
		transform.mult_point(pos);
		mass.axial.matrix.mult_point(pos);
	} else {
		*pos = get_world_pos();
	}
}

void actor_model_e::get_bone_world_pos(vec3_t *pos, const char *bone)
{
	get_bone_world_pos(pos, skmod_get_bone_index(model_inst, bone));
}

void actor_model_e::vf_96()
{
	class_137000::vf_96();
	if (anim) {
		skmod_remove_anim(model_inst, anim);
	}
	anim = 0;
}

void actor_model_e::set_alpha(float alpha)
{
	if (model_inst) {
		int i;
		int count = skmod_get_part_count(model_inst);
		int bucket = alpha < 1.0f ? 2 : 0;
		unsigned long color = ((int)(alpha * 255.0f) << 24) | 0xffffff;
		skmod_set_model_bucket(model_inst, bucket);
		for (i = 0; i < count; i++) {
			skmod_set_color(model_inst, i, color);
		}
		for (i = 0; i < attachment_count; i++) {
			skmod_set_model_bucket(attachments[i], bucket);
			int part_count = skmod_get_part_count(attachments[i]);
			for (int k = 0; k < part_count; k++) {
				skmod_set_color(attachments[i], k, color);
			}
		}
	}
}

void actor_model_e::set_brightness(float level)
{
	if (model_inst) {
		int i;
		int count = skmod_get_part_count(model_inst);
		int bucket = level < 1.0f ? 2 : 0;
		unsigned long color = (int)(level * 255.0f);
		color = (((((color << 8) | color) << 8) | color) << 8) | color;
		skmod_set_model_bucket(model_inst, bucket);
		for (i = 0; i < count; i++) {
			skmod_set_color(model_inst, i, color);
		}
		for (i = 0; i < attachment_count; i++) {
			skmod_set_model_bucket(attachments[i], bucket);
			int part_count = skmod_get_part_count(attachments[i]);
			for (int k = 0; k < part_count; k++) {
				skmod_set_color(attachments[i], k, color);
			}
		}
	}
}

void actor_model_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &draw_enabled, 1);
	vfs_write(file, &exact_collision_enabled, 1);
	vfs_write(file, &collide_outside_bounds, 1);
	vfs_write(file, &height_scale, 4);
}

void actor_model_e::restore_user_state(void *file)
{
	int version;
	float scale;
	entity_t::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &draw_enabled, 1);
	vfs_read(file, &exact_collision_enabled, 1);
	vfs_read(file, &collide_outside_bounds, 1);
	vfs_read(file, &scale, 4);
	set_height_scale(scale);
}
