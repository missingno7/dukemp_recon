// Electricity on spheres, meshes and models (0xca650..0xcb690). The three effects are objects of their own: each has its copy of main_menu_command (0x16f978..0x16f980)
// and of random_on_sphere. The file name and all names are ours.
#include "game/menu_command.h"
#include <math.h>
#include "game/effects.h"
#include "game/gen/game_module_t.h"
#include "pmd/engine_inline.h"

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

// Data of a static model, as far as it is used here
struct effect_mesh_t {
	int unk_0[3];	// see mesh_t in p3/p3_mesh.h
	void *unk_c[2];
	int unk_14[9];
	void *unk_38[4];
	vec3_t *vertices;	// 0x48
	void *unk_4c;
	unsigned int vertex_count;	// 0x50
};

struct effect_model_t {
	int mesh_count;	// 0x0
	effect_mesh_t *meshes[1];	// 0x4
};

electric_effect_t::electric_effect_t()
{
	memset(fingers, 0, sizeof(fingers));
	finger_count = 0;
	flash_shader = 0;
	memset(last_time, 0, sizeof(last_time));
	min_delay = 0.02f;
	delay_range = 0.0f;
	next_flash = 0.0f;
	flash_interval = 0.4f;
	sparks = false;
	desc = 0;
}

electric_effect_t::~electric_effect_t()
{
	for (int i = 0; i < 8; i++) {
		if (fingers[i]) {
			fingers[i]->release();
			delete fingers[i];
		}
	}
	if (flash_shader)
		ci_dec_refs(flash_shader);
	flash_shader = 0;
	particles.release();
	delete desc;
	desc = 0;
}

void electric_effect_t::init(const electric_mesh_desc_t &source)
{
	electric_mesh_desc_t *mesh = new electric_mesh_desc_t;
	desc = mesh;
	mesh->spark_shader = source.spark_shader;
	mesh->flash_shader = source.flash_shader;
	mesh->finger_shader = source.finger_shader;
	mesh->sparks = source.sparks;
	mesh->vertex_count = source.vertex_count;
	mesh->vertices = source.vertices;
	mesh->normals = source.normals;
	mesh->indices = source.indices;
	mesh->index_count = source.index_count;
	mesh->offset = source.offset;
	mesh->min_delay = source.min_delay;
	mesh->max_delay = source.max_delay;
	mesh->finger_count = source.finger_count;
	mesh->segments = source.segments;
	mesh->spark_count = source.spark_count;
	min_delay = source.min_delay;
	delay_range = source.max_delay - min_delay;
	create_fingers();
	init_flash();
	init_particles();
}

void electric_effect_t::init(const electric_model_desc_t &source)
{
	electric_model_desc_t *model = new electric_model_desc_t;
	desc = model;
	model->spark_shader = source.spark_shader;
	model->flash_shader = source.flash_shader;
	model->finger_shader = source.finger_shader;
	model->sparks = source.sparks;
	model->model = source.model;
	model->segments = source.segments;
	model->spark_count = source.spark_count;
	create_fingers();
	init_flash();
	init_particles();
}

// One bolt for every twenty vertices, at most eight.
void electric_effect_t::create_fingers()
{
	int i;
	finger_count = 1;
	if (desc->shape == EFFECT_SPHERE)
		finger_count = 1;
	else if (desc->shape == EFFECT_MESH) {
		electric_mesh_desc_t *mesh = (electric_mesh_desc_t *)desc;
		if (mesh->finger_count < 0)
			finger_count = min(8, mesh->vertex_count / 20 + 1);
		else
			finger_count = mesh->finger_count;
	} else {
		electric_model_desc_t *d = (electric_model_desc_t *)desc;
		effect_model_t *model = (effect_model_t *)d->model->get_mem_fix();
		if (model) {
			unsigned int vertices = 0;
			for (i = 0; i < model->mesh_count; i++) {
				if (model->meshes[i])
					vertices += model->meshes[i]->vertex_count;
			}
			finger_count = min(8, vertices / 20 + 1);
			d->model->unfix(1);
		}
	}
	for (i = 0; i < finger_count; i++) {
		fingers[i] = new electric_finger_t;
		fingers[i]->set_shader(desc->finger_shader.get_text());
		fingers[i]->fixed_end = true;
		fingers[i]->width = 6.0f;
		fingers[i]->init(desc->segments);
		fingers[i]->active = true;
		delay[i] = random_delay();
	}
}

float electric_effect_t::random_delay()
{
	if (delay_range > 0.0f) {
		int n = (int)(delay_range * 100.0f);
		if (n > 0)
			return rand() % n * 0.01f + min_delay;
	}
	return min_delay;
}

void electric_effect_t::init_flash()
{
	flash = false;
	flash_shader = mm_precache(desc->flash_shader.get_text());
	flash_vertices[0].set(-20.0f, 20.0f, 0.0f);
	flash_vertices[1].set(20.0f, 20.0f, 0.0f);
	flash_vertices[2].set(-20.0f, -20.0f, 0.0f);
	flash_vertices[3].set(20.0f, 20.0f, 0.0f);
	flash_vertices[4].set(20.0f, -20.0f, 0.0f);
	flash_vertices[5].set(-20.0f, -20.0f, 0.0f);
	flash_texcoords[0].set(0.0f, 0.0f);
	flash_texcoords[1].set(1.0f, 0.0f);
	flash_texcoords[2].set(0.0f, 1.0f);
	flash_texcoords[3].set(1.0f, 0.0f);
	flash_texcoords[4].set(1.0f, 1.0f);
	flash_texcoords[5].set(0.0f, 1.0f);
	flash_colors[0] = 0xffffffff;
	flash_colors[1] = 0xffffffff;
	flash_colors[2] = 0xffffffff;
	flash_colors[3] = 0xffffffff;
	flash_colors[4] = 0xffffffff;
	flash_colors[5] = 0xffffffff;
}

void electric_effect_t::init_particles()
{
	particles.coll_matcher.reset_rules(false);
	particles.stop_matcher.reset_rules(false);
	particles.stop_matcher.deny_superset(0x100, 0x10000, false);
	particles.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.stop_matcher.accept_superset(0x100, 0, true);
	particles.set_shader(desc->spark_shader.get_text());
	particles.alloc(40, 0);
	particles.gravity.set(0.0f, -300.0f, 0.0f);
}

void electric_effect_t::update(entity_proc_t *server)
{
	float time = (float)server->loc_time;
	for (int i = 0; i < finger_count; i++) {
		if (time - last_time[i] > delay[i]) {
			if (desc->shape == EFFECT_SPHERE) {
				electric_sphere_desc_t *sphere = (electric_sphere_desc_t *)desc;
				random_on_sphere(&fingers[i]->start, sphere->radius);
				random_on_sphere(&fingers[i]->end, sphere->radius);
			} else if (desc->shape == EFFECT_MESH) {
				electric_mesh_desc_t *mesh = (electric_mesh_desc_t *)desc;
				unsigned int n = rand() % (mesh->index_count - 1);
				fingers[i]->start = mesh->vertices[mesh->indices[n]];
				fingers[i]->start += mesh->normals[mesh->indices[n]] * mesh->offset;
				fingers[i]->end = mesh->vertices[mesh->indices[n + 1]];
				fingers[i]->end += mesh->normals[mesh->indices[n + 1]] * mesh->offset;
			} else if (desc->shape == EFFECT_MODEL) {
				electric_model_desc_t *d = (electric_model_desc_t *)desc;
				effect_model_t *model = (effect_model_t *)d->model->get_mem_fix();
				if (model) {
					unsigned int n = rand() % (unsigned int)model->mesh_count;
					effect_mesh_t *mesh = model->meshes[n];
					if (mesh)
						fingers[i]->start = mesh->vertices[rand() % mesh->vertex_count];
					n = rand() % (unsigned int)model->mesh_count;
					effect_mesh_t *mesh2 = model->meshes[n];
					if (mesh2)
						fingers[i]->end = mesh2->vertices[rand() % mesh2->vertex_count];
					d->model->unfix(1);
				}
			}
			last_time[i] = time + delay[i];
		}
		fingers[i]->update(server);
	}
	particles.update(server);
	if (flash == true)
		fade_flash(server);
	next_flash -= (float)server->loc_tdelta;
	if (next_flash <= 0.0f) {
		next_flash = flash_interval;
		int n = rand() % finger_count;
		flash_position = fingers[n]->end;
		flash = true;
		flash_time = 0.2f;
		flash_alpha = 1.0f;
		flash_fade = 5.0f;
		sparks = true;
	}
}

void electric_effect_t::draw(const vec3_t &camera)
{
	for (int i = 0; i < finger_count; i++)
		fingers[i]->draw();
	if (flash == true)
		draw_flash();
	if (sparks) {
		vec3_t position = fingers[rand() % finger_count]->end;
		rend_get_matrix()->mult_point(&position);
		add_sparks(desc->spark_count, position);
		sparks = false;
	}
	particles.draw(camera, true);
}

// The flash turns towards the camera.
void electric_effect_t::draw_flash()
{
	vec3_t position = flash_position;
	matrix_t m;
	m.unify();
	m.translate(position);
	vec3_t camera(0.0f, 0.0f, 0.0f);
	if (wm_get_object) {
		object_e *view = (object_e *)wm_get_object(0);
		if (view && (view->type & 2) && (view->type_user & 0x200)) {
			camera = view->get_world_pos();
			vec3_t rotation = position;
			rend_get_inverse()->mult_point(&rotation, camera);
			rotation = position - rotation;
			cartes_2_ypr(&rotation, rotation);
			m.rotate(rotation);
		}
	}
	rend_push_mult(&m, &m);
	if (flash_shader) {
		vec3_t *vertices = flash_vertices;
		vec2_t *texcoords = flash_texcoords;
		unsigned long *colors = flash_colors;
		rend_cache_render(0x45, 0, 0, 0.0f, G_TRIANGLE_LIST, flash_shader, 6, 0, &vertices, &colors, &texcoords, 0, 0, 0, 0, 0.0f, 0);
	}
	rend_pop();
}

void electric_effect_t::fade_flash(entity_proc_t *server)
{
	flash_alpha -= (float)server->loc_tdelta * flash_fade;
	if (flash_alpha < 0.0f) {
		flash = false;
		return;
	}
	int c = (int)(flash_alpha * 255.0f);
	unsigned long color = (((255 << 8 | c) << 8 | c) << 8) | c;
	flash_colors[0] = color;
	flash_colors[1] = color;
	flash_colors[2] = color;
	flash_colors[3] = color;
	flash_colors[4] = color;
	flash_colors[5] = color;
}

void electric_effect_t::add_sparks(int count, vec3_t position)
{
	if (!desc->sparks)
		return;
	vec3_t up(90.0f, 0.0f, 0.0f);
	count = (int)(game_module->sub_e7f40() * count);
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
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

bool electric_effect_t::is_active()
{
	bool active = flash;
	active |= particles.active();
	return active;
}

void electric_effect_t::set_active(bool active)
{
	for (int i = 0; i < finger_count; i++)
		fingers[i]->active = active;
}

// A point on a sphere around the origin.
void electric_effect_t::random_on_sphere(vec3_t *position, float radius)
{
	float yaw = rand() % 101 * 0.01f;
	yaw *= 360.0f;
	vec3_t rotation(0.0f, 0.0f, rand() % 360);
	vec3_t v(0.0f, 0.0f, 1.0f);
	v.rotate_yaw(yaw);
	v.rotate(rotation);
	*position = v * radius;
}
