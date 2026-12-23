// Glowing slime (0xcbcf0..0xcc2c0). The three effects are objects of their own: each has its copy of main_menu_command (0x16f978..0x16f980)
// and of random_on_sphere. The file name and all names are ours.
#include "game/menu_command.h"
#include <math.h>
#include "game/effects.h"
#include "game/gen/game_module_t.h"
#include "pmd/engine_inline.h"

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

glow_effect_t::glow_effect_t()
{
	rate = 0.1f;
	time = 0.0f;
	desc = 0;
	drawn = false;
}

glow_effect_t::~glow_effect_t()
{
	if (desc)
		delete desc;
	desc = 0;
	particles.release();
}

void glow_effect_t::set_rate(float rate)
{
	rate = game_module->sub_e7f40() * rate;
	this->rate = rate;
	if (desc->shape == EFFECT_MESH && rate > 0.0f)
		this->rate = ((glow_mesh_desc_t *)desc)->index_count * rate;
}

void glow_effect_t::init(const glow_mesh_desc_t &source)
{
	glow_mesh_desc_t *mesh = new glow_mesh_desc_t;
	desc = mesh;
	mesh->shader = source.shader;
	mesh->vertex_count = source.vertex_count;
	mesh->vertices = source.vertices;
	mesh->normals = source.normals;
	mesh->indices = source.indices;
	mesh->index_count = source.index_count;
	mesh->offset = source.offset;
	init_particles();
}

void glow_effect_t::init_particles()
{
	particles.coll_matcher.reset_rules(false);
	particles.stop_matcher.reset_rules(false);
	particles.stop_matcher.deny_superset(0x100, 0x10000, false);
	particles.stop_matcher.deny_superset(0x100, 0x20000, false);
	particles.stop_matcher.accept_superset(0x100, 0, true);
	particles.set_shader(desc->shader.get_text());
	particles.alloc(500, 0);
	particles.gravity.set(0.0f, -100.0f, 0.0f);
}

void glow_effect_t::update(entity_proc_t *server)
{
	if (rate > 0.0f && drawn) {
		time += (float)server->loc_tdelta;
		int n = (int)(time * rate);
		if (n > 0) {
			add(n);
			float interval = 1.0f / rate;
			time -= interval * n;
		}
	}
	particles.update(server);
}

void glow_effect_t::draw(const vec3_t &camera, float frame_time)
{
	matrix = *rend_get_matrix();
	particles.draw(camera, true);
	drawn = true;
}

void glow_effect_t::random_on_sphere(vec3_t *position, float radius)
{
	float yaw = rand() % 101 * 0.01f;
	yaw *= 360.0f;
	vec3_t rotation(0.0f, 0.0f, rand() % 360);
	vec3_t v(0.0f, 0.0f, 1.0f);
	v.rotate_yaw(yaw);
	v.rotate(rotation);
	*position = v * radius;
}

void glow_effect_t::add(int count)
{
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = particles.add_particle();
		if (!p)
			return;
		switch (desc->shape) {
		case EFFECT_SPHERE:
			random_on_sphere(&p->pos, ((glow_sphere_desc_t *)desc)->radius);
			p->velocity.set(0.0f, 0.0f, 0.0f);
			break;
		case EFFECT_MESH:
			{
				glow_mesh_desc_t *mesh = (glow_mesh_desc_t *)desc;
				unsigned int n = rand() % mesh->index_count;
				p->pos = mesh->vertices[mesh->indices[n]];
				p->pos += mesh->normals[mesh->indices[n]] * mesh->offset;
				p->velocity = mesh->normals[mesh->indices[n]] * 20.0f;
			}
			break;
		}
		matrix.mult_point(&p->pos);
		matrix.mult_vector(&p->velocity);
		p->size = 2.0f;
		p->shrink = 2.0f;
		p->fade = 2.0f;
		p->life = 0.5f;
		p->gravity = true;
		p->additive = 1;
		p->alpha = 1.0f;
		p->collision = PSYS_COLLIDE_NONE;
	}
}

bool glow_effect_t::active()
{
	return particles.active() ? true : false;
}
