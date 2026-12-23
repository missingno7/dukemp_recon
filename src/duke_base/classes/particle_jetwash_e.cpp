// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/particle_jetwash_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_types.h"
#include <stdlib.h>
#include <math.h>

const char *classname_particle_jetwash = "particle_jetwash";

particle_jetwash_e::particle_jetwash_e()
{
	type |= 0x200000;
	type_user |= 4;
	mass.weight = 0.2f;
	next_time = 0.0f;
	rate = 1.0f;
	active = true;
	large = false;
}

particle_jetwash_e::~particle_jetwash_e()
{
}

void particle_jetwash_e::init()
{
	particle_e::init();
}

void particle_jetwash_e::destroy()
{
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		free_particle(p);
	}
	particle_e::destroy();
}

void particle_jetwash_e::handler()
{
	particle_e::handler();
	if (get_time() >= next_time && rate > 0.0f && active) {
		particle_t *p = get_particle();
		if (p) {
			p->sprite->rotation = (float)(rand() % 360);
			if (large) {
				p->sprite->size = ((rand() % 55) * 0.01f + 0.25f) * 5.0f;
				float z = (float)(rand() % 200 - 100);
				float x = (float)(rand() % 200 - 100);
				p->velocity = vec3_t(x, 0.0f, z);
				p->velocity.normalize();
				float speed = ((float)(rand() % 50) + 500.0f) * (5.0f / p->sprite->size);
				p->velocity *= speed;
				p->sprite->pos = get_world_pos() + p->velocity * 0.4f;
				p->sprite->uv0.set(0.0f, 0.0f);
				p->sprite->uv1.set(1.0f, 1.0f);
				float life = 2.0f - (rand() % 100) * 0.01f;
				p->life = life;
			} else {
				p->sprite->size = ((rand() % 55) * 0.01f + 0.25f) * 1.2f;
				float z = (float)(rand() % 200 - 100);
				float x = (float)(rand() % 200 - 100);
				p->velocity = vec3_t(x, 0.0f, z);
				p->velocity.normalize();
				float speed = (float)(rand() % 50) + 200.0f;
				p->velocity *= speed;
				p->sprite->pos = get_world_pos() + p->velocity * 0.1f;
				p->sprite->uv0.set(0.0f, 0.0f);
				p->sprite->uv1.set(1.0f, 1.0f);
				float life = 1.0f - (rand() % 25) * 0.01f;
				p->life = life;
			}
		}
		next_time = ((rand() % 100) * 0.0001f + 0.01f) * (1.0f / rate);
		if (game_module->sub_e8030() <= 0)
			next_time *= 0.5f;
		else if (game_module->sub_e8030() <= 1)
			next_time *= 0.75f;
		next_time += get_time();
	}
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		float dt = (float)get_tdelta();
		p->life -= dt * 2.0f;
		p->sprite->rotation += (float)get_tdelta() * 500.0f;
		p->sprite->pos += p->velocity * (float)get_tdelta();
		if (large)
			p->sprite->pos += vec3_t(0.0f, 0.5f, 0.0f) * (t_sin_r((float)get_time() * 10.0f + p->sprite->pos[0]) + 1.0f);
		p->sprite->color = ((char)(p->life * 255.0f) << 24) | 0xffffff;
		if (p->life < 0.0f)
			free_particle(p);
	}
}

void particle_jetwash_e::vf_95(const vec3_t &start)
{
	if (active) {
		particle_e::draw(start);
	}
}
