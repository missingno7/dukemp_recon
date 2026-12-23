// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/force_field_e.h"
#include "game/gen/class_137000.h"
#include "pmd/engine_inline.h"
#include "game/game_types.h"
#include "p3/p3_collide.h"
#include "game/api.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "game/map_resources.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_generator_offset_value(-10.0f, 15.0f, 5.0f);	// of the generator model

// Order for qsort in init (0xbca70, passed at 0xbcd8f): along x, then y; z is not compared. Not static only because init is not in this file yet.
int compare_vertices(const void *a, const void *b)
{
	const vec3_t &v = *(const vec3_t *)a;
	const vec3_t &w = *(const vec3_t *)b;
	if (v[0] < w[0])
		return -1;
	if (v[0] == w[0]) {
		if (v[1] < w[1])
			return -1;
		if (v[1] == w[1])
			return 0;
		if (v[1] > w[1])
			return 1;
	} else if (v[0] > w[0]) {
		return 1;
	}
	return 0;
}

const char *classname_force_field = "force_field";

static const bool def_start_active = true;
static const bool def_visible = true;
static const bool def_projection = true;
static const bool def_generator = true;
static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static vec3_t def_rotation_value(0.0f, 0.0f, 0.0f);
static int def_key_type = 0;

evalue_def_t force_field_e::evd_rotation = { class_145ea0::last_evalue_def(), "rotation", 0, &def_rotation_value, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t force_field_e::evd_key_type = { &force_field_e::evd_rotation, "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(force_field_e, key_type), -1, -1, 0, ME_INT, (void *)enum_key_type };
evalue_def_t force_field_e::evd_start_active = { &force_field_e::evd_key_type, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_visible = { &force_field_e::evd_start_active, "visible", 0, &def_visible, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, visible_), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_projection = { &force_field_e::evd_visible, "projection", 0, &def_projection, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, projection), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_generator = { &force_field_e::evd_projection, "generator", 0, &def_generator, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, generator), -1, -1, 0, ME_BOOL, 0 };

force_field_e::force_field_e()
{
	type |= 0x200000;
	type_user |= 0x200;
	field_b08.assign(PA_input);
	field_b08.set_type(PT_logical);
	regp(&field_b08, "active");
	key_type = def_key_type;
	visible_ = def_visible;
	start_active = def_start_active;
	projection = def_projection;
	generator = def_generator;
	memset(vertices, 0, sizeof(vertices));
	memset(texcoords, 0, sizeof(texcoords));
	memset(colors, 0, sizeof(colors));
	field_c94 = 0;
	field_c98 = 0;
	field_c9c = 0;
	emitter_part = 0;
	field_cbc = 0;
	mass.dimensions.set(17.0f, 23.5f, 17.0f);
}

force_field_e::~force_field_e()
{
}

void force_field_e::init()
{
	object_e::init();
	axial_t axial;
	vec3_t corners[4];
	unsigned int count = 0;
	int side = -1;
	if (!mesh_item)
		return;
	mesh_table_t *model = (mesh_table_t *)mesh_item->get_mem_fix();
	center.reset();
	for (unsigned int i = 0; i < model->count; i++) {
		mesh_t *mesh = model->meshes[i];
		for (unsigned int j = 0; j < mesh->vertex_count; j++) {
			count++;
			center += mesh->vertices[j];
		}
	}
	if (count > 0)
		center *= 1.0f / count;
	direction = center;
	direction[1] = 0.0f;
	vec3_normalize(&direction);
	cartes_2_ypr(&direction, direction);
	vec3_t forward;
	forward.set(0.0f, 0.0f, 1.0f);
	float length = center.length() * 0.5f;
	center = forward * length;
	axial.unify();
	axial.rotate(direction);
	vec3_t lowest;
	lowest.set(0.0f, 0.0f, 1.0f);
	for (i = 0; i < model->count; i++) {
		mesh_t *mesh = model->meshes[i];
		if (mesh && mesh->always && mesh->vertex_count >= 4 && mesh->shader) {
			shader_t *shader = (shader_t *)mesh->shader->get_mem();
			if (shader->pass_count > 0) {
				vec3_t normal;
				axial.inverse.mult_vector(&normal, mesh->normals[0]);
				if (normal[2] < lowest[2]) {
					side = i;
					lowest = normal;
				}
			}
		}
	}
	if (side > -1) {
		mesh_t *mesh = model->meshes[side];
		if (mesh) {
			memcpy(corners, mesh->vertices, sizeof(corners));
			for (i = 0; i < 4; i++)
				mult_vector_matrix(&corners[i], &corners[i], &axial.inverse, 1, sizeof(vec3_t), sizeof(vec3_t));
			qsort(corners, 4, sizeof(vec3_t), compare_vertices);
			for (i = 0; i < 4; i++)
				axial.matrix.mult_vector(&corners[i]);
		}
	}
	if (mesh_item)
		mesh_item->unfix(1);
	vertices[0] = corners[1];
	vertices[1] = corners[0];
	vertices[2].set(0.0f, 0.0f, 0.0f);
	vertices[3] = corners[1];
	vertices[4] = corners[3];
	vertices[5].set(0.0f, 0.0f, 0.0f);
	vertices[6] = corners[3];
	vertices[7] = corners[2];
	vertices[8].set(0.0f, 0.0f, 0.0f);
	vertices[9] = corners[0];
	vertices[10] = corners[2];
	vertices[11].set(0.0f, 0.0f, 0.0f);
	for (i = 0; i < 4; i++) {
		texcoords[i * 3].set(center.length() * 0.025f, 0.0f);
		texcoords[i * 3 + 1].set(0.0f, 0.0f);
		texcoords[i * 3 + 2].set(0.5f, center.length() * 0.025f);
	}
	memset(colors, 0xff, sizeof(colors));
	colors[0] = 0;
	colors[1] = 0;
	colors[3] = 0;
	colors[4] = 0;
	colors[6] = 0;
	colors[7] = 0;
	colors[9] = 0;
	colors[10] = 0;
	field_b08.receive(sid, uid, start_active);
	switch (key_type) {
	case 0:
		field_c94 = mm_precache("shaders/effects/forceeffect_b.shd");
		break;
	case 1:
		field_c94 = mm_precache("shaders/effects/forceeffect_y.shd");
		break;
	case 2:
		field_c94 = mm_precache("shaders/effects/forceeffect_r.shd");
		break;
	}
	field_c98 = mm_precache("shaders/effects/forceeffect_flare.shd");
	sub_bd0c0();
}

void force_field_e::destroy()
{
	map_e::destroy();
	if (field_c94) {
		ci_dec_refs(field_c94);
	}
	if (field_c98) {
		ci_dec_refs(field_c98);
	}
	sub_bd290();
}

void force_field_e::edit_destroy()
{
	entity_base_t::edit_destroy();
	sub_bd290();
}

void force_field_e::sub_bd0c0()
{
	sub_bd290();
	if (generator) {
		field_c9c = skmod_alloc("models/e01/misc/shield_gen.grn", 0, 0);
		if (field_c9c) {
			for (int i = 0; i < skmod_get_part_count(field_c9c); i++)
				skmod_set_shader_by_name(field_c9c, "models/e01/misc/shield_gen.shd", i);
			skmod_set_shader_by_name(field_c9c, "models/e01/misc/shield_gen_glopp_fx.shd", skmod_get_part_index(field_c9c, "shield_gen_glopp_fx"));
			skmod_set_shader_by_name(field_c9c, "models/e01/misc/shield_gen_glass.shd", skmod_get_part_index(field_c9c, "shield_gen_glass"));
			field_cbc = skmod_get_part_index(field_c9c, "shield_gen_keycard");
			if (key_type == 0)
				skmod_set_shader_by_name(field_c9c, "models/e01/powerups/key_blue.shd", field_cbc);
			else if (key_type == 1)
				skmod_set_shader_by_name(field_c9c, "models/e01/powerups/key_yellow.shd", field_cbc);
			else if (key_type == 2)
				skmod_set_shader_by_name(field_c9c, "models/e01/powerups/key_red.shd", field_cbc);
			skmod_set_part_visible(field_c9c, field_cbc, false);
			emitter_part = skmod_get_part_index(field_c9c, "shield_gen_emitter");
			skmod_set_shader_by_name(field_c9c, "models/e01/misc/shield_gen_emitter.shd", emitter_part);
			if (key_type == 0)
				skmod_set_color(field_c9c, emitter_part, 0xffff0000);
			else if (key_type == 1)
				skmod_set_color(field_c9c, emitter_part, 0xff00ffff);
			else if (key_type == 2)
				skmod_set_color(field_c9c, emitter_part, 0xff0000ff);
		}
	}
}

void force_field_e::sub_bd290()
{
	if (field_c9c) {
		skmod_free(field_c9c);
	}
}

void force_field_e::sub_bd2b0()
{
	mass.physics = 0;
	if (field_c9c) {
		skmod_set_part_visible(field_c9c, field_cbc, true);
	}
}

void force_field_e::sub_bd2e0()
{
	mass.physics = 1;
	if (field_c9c) {
		skmod_set_part_visible(field_c9c, field_cbc, false);
	}
}

void force_field_e::c_handler()
{
	entity_t::c_handler();
	if (field_b08.changed) {
		if (field_b08.value) {
			sub_bd2e0();
		} else {
			sub_bd2b0();
		}
		field_b08.reset();
	}
}

// Writes the unit vector of v to r. Overload of the library's vec3_normalize, name inferred (compare vec3_normalize_fast).
static __inline void vec3_normalize(vec3_t *r, const vec3_t &v)
{
	*r = v;
	float l = vec3_dot(*r, *r);
	if (l != 0.0f) {
		l = 1.0f / (float)sqrt(l);
		r->dp()[0] = v.dp()[0] * l;
		r->dp()[1] = v.dp()[1] * l;
		r->dp()[2] = v.dp()[2] * l;
	}
}

void force_field_e::touch(colldesc_t *desc)
{
	if (desc->entity->type & 2 && desc->entity->type_user & 0x100) {
		vec3_t push(desc->plane[0], desc->plane[1], desc->plane[2]);
		push.normalize();
		push *= 1000.0f;
		((class_137000 *)desc->entity)->vf_102(7, 10.0f, push, this, this);
	}
}

void force_field_e::draw(const vec3_t &camera)
{
	if (visible_ && field_b08.value && mesh_item) {
		map_e::draw(camera);
		if (projection) {
			update_transforms();
			vec3_t *vertex_list = vertices;
			vec2_t *texcoord_list = texcoords;
			unsigned long *color_list = colors;
			rend_push_mult(&mass.axial.matrix, &mass.axial.inverse);
			rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, field_c94, 12, 0, &vertex_list, &color_list, &texcoord_list, 0, 0, 0, &center, 0.0f, 0);
			rend_pop();
			if (field_c98) {
				vec3_t position;
				rend_get_camera(&position);
				vec3_normalize(&position, position - get_world_pos());
				position *= 10.0f;
				position += get_world_pos();
				sprite_t sprite;
				sprite.pos = position;
				sprite.size = 0.2f;
				if (key_type == 0)
					sprite.color = 0xffff0000;
				else if (key_type == 1)
					sprite.color = 0xff00ffff;
				else if (key_type == 2)
					sprite.color = 0xff0000ff;
				sprite.uv0.set(0.0f, 0.0f);
				sprite.uv1.set(1.0f, 1.0f);
				rend_sprite(field_c98, get_world_pos(), 255.0f, 1, &sprite, 1.0f, 1.0f, 0, -1.0f);
			}
		}
	}
	if (generator && field_c9c) {
		axial_t axial;
		axial.unify();
		axial.translate(mass.r_position);
		axial.rotate(mass.c_rotation);
		axial.translate(def_generator_offset_value);
		rend_push_mult(&axial.matrix, &axial.inverse);
		skmod_draw(field_c9c);
		rend_pop();
	}
}

void force_field_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_b08.value, 4);
}

void force_field_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &field_b08.value, 4);
	field_b08.changed = 1;
}

void force_field_e::damage(object_e *source, float amount)
{
}

void force_field_e::edit_draw_3d(edit_draw_state_t state, const vec3_t &position, const vec3_t &camera)
{
	if (generator && !field_c9c)
		sub_bd0c0();
	mass.r_position = position;
	set_transforms_dirty();
	update_transforms();
	draw(get_world_pos());
}

int force_field_e::edit_draw(edit_draw_command_t *commands, vec3_t *points, edit_draw_state_t state, const vec3_t &camera)
{
	int command_count = 0;
	int point_count = 0;
	if (generator) {
		matrix_t matrix;
		matrix.unify();
		matrix.translate(mass.r_position);
		matrix.rotate(mass.c_rotation);
		matrix.translate(def_generator_offset_value);
		points[point_count].set(0.0f, 0.0f, 0.0f);
		points[point_count + 1].set(0.0f, 0.0f, mass.dimensions[2] * -2.0f);
		mult_point_matrix(&points[point_count], &points[point_count], &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		mult_point_matrix(&points[point_count + 1], &points[point_count + 1], &matrix, 1, sizeof(vec3_t), sizeof(vec3_t));
		commands[command_count].type = DTE_LINE;
		commands[command_count].offset = point_count;
		commands[command_count].count = 2;
		commands[command_count].color = 0xff00a000;
		point_count += 2;
		command_count++;
		game_module->sub_e71f0(this, def_generator_offset_value, commands, &command_count, points, &point_count, 0xff00a000);
	}
	return command_count;
}
