// Fire on spheres and meshes (0xcb690..0xcbcf0). The three effects are objects of their own: each has its copy of main_menu_command (0x16f978..0x16f980)
// and of random_on_sphere. The file name and all names are ours.
#include "game/menu_command.h"
#include <math.h>
#include "game/effects.h"
#include "game/gen/game_module_t.h"
#include "pmd/engine_inline.h"

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

fire_effect_t::fire_effect_t()
{
	rate = 0.1f;
	time = 0.0f;
	drawn = false;
	desc = 0;
}

fire_effect_t::~fire_effect_t()
{
	if (desc)
		delete desc;
	desc = 0;
	systems[0].release();
	systems[1].release();
}

void fire_effect_t::set_rate(float rate)
{
	rate = game_module->sub_e7f40() * rate;
	this->rate = rate;
	if (desc->shape == EFFECT_MESH && rate > 0.0f)
		this->rate = ((fire_mesh_desc_t *)desc)->index_count * rate;
}

void fire_effect_t::init(const fire_mesh_desc_t &source)
{
	fire_mesh_desc_t *mesh = new fire_mesh_desc_t;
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

void fire_effect_t::init_particles()
{
	systems[0].coll_matcher.reset_rules(false);
	systems[0].stop_matcher.reset_rules(false);
	systems[0].stop_matcher.deny_superset(0x100, 0x10000, false);
	systems[0].stop_matcher.deny_superset(0x100, 0x20000, false);
	systems[0].stop_matcher.accept_superset(0x100, 0, true);
	systems[0].set_shader(desc->shader.get_text());
	systems[0].alloc(500, 0);
	systems[0].gravity.set(0.0f, -250.0f, 0.0f);
	systems[1].coll_matcher.reset_rules(false);
	systems[1].stop_matcher.reset_rules(false);
	systems[1].stop_matcher.deny_superset(0x100, 0x10000, false);
	systems[1].stop_matcher.deny_superset(0x100, 0x20000, false);
	systems[1].stop_matcher.accept_superset(0x100, 0, true);
	systems[1].set_shader("shaders/particles/smoke_01.shd");
	systems[1].alloc(500, 0);
	systems[1].gravity.set(0.0f, -300.0f, 0.0f);
}

void fire_effect_t::update(entity_proc_t *server)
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
	systems[0].update(server);
	systems[1].update(server);
}

void fire_effect_t::draw(const vec3_t &camera, float frame_time)
{
	matrix = *rend_get_matrix();
	systems[0].draw(camera, true);
	systems[1].draw(camera, true);
	drawn = true;
}

void fire_effect_t::add(int count)
{
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = systems[0].add_particle();
		if (!p)
			return;
		switch (desc->shape) {
		case EFFECT_SPHERE:
			random_on_sphere(&p->pos, ((fire_sphere_desc_t *)desc)->radius);
			break;
		case EFFECT_MESH:
			{
				fire_mesh_desc_t *mesh = (fire_mesh_desc_t *)desc;
				unsigned int n = rand() % (mesh->index_count - 1);
				p->pos = mesh->vertices[mesh->indices[n]];
				p->pos += mesh->normals[mesh->indices[n]] * mesh->offset;
			}
			break;
		}
		matrix.mult_point(&p->pos);
		p->velocity.set(0.0f, 1.0f, 0.0f);
		float speed = rand() % 100 * 0.01f;
		speed *= 20.0f;
		p->velocity *= speed + 70.0f;
		p->life = 0.5f;
		p->size = 0.7f;
		p->additive = 1;
		p->alpha = 1.0f;
		p->shrink = 0.8f;
		p->fade = 2.0f;
		p->collision = PSYS_COLLIDE_NONE;
		add_smoke(1, p);
	}
}

void fire_effect_t::add_smoke(int count, psys_particle_t *source)
{
	for (int i = 0; i < count; i++) {
		psys_particle_t *p = systems[1].add_particle();
		if (!p)
			return;
		p->pos = source->pos + vec3_t(0.0f, 5.0f, 0.0f);
		p->velocity = source->velocity * 1.0f;
		p->life = 1.0f;
		p->size = 0.5f;
		p->shrink = -1.0f;
		p->additive = 0;
		p->alpha = 1.0f;
		p->fade = 1.0f;
		p->collision = PSYS_COLLIDE_NONE;
	}
}

bool fire_effect_t::active()
{
	if (systems[0].active() && systems[1].active())
		return true;
	return false;
}

void fire_effect_t::random_on_sphere(vec3_t *position, float radius)
{
	float yaw = rand() % 101 * 0.01f;
	yaw *= 360.0f;
	vec3_t rotation(0.0f, 0.0f, rand() % 360);
	vec3_t v(0.0f, 0.0f, 1.0f);
	v.rotate_yaw(yaw);
	v.rotate(rotation);
	*position = v * radius;
}
