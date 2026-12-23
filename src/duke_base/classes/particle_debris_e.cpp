// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/particle_debris_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_types.h"
#include "p3/p3_system.h"
#include "p3/p3_defs.h"
#include <stdlib.h>

particle_debris_e::particle_debris_e()
{
	type |= 0x200000;
	type_user |= 4;
	floor = 0.0f;
	range_min.set(0.0f, 0.0f, 0.0f);
	range_max.set(0.0f, 0.0f, 0.0f);
	active = false;
}

particle_debris_e::~particle_debris_e()
{
}

void particle_debris_e::init()
{
	particle_e::init();
}

void particle_debris_e::destroy()
{
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		free_particle(p);
	}
	particle_e::destroy();
}

void particle_debris_e::handler()
{
	particle_e::handler();
	float height = (range_max[1] + range_min[1]) * 0.5f;
	static cvar_t *gravity_var;
	if (!gravity_var)
		gravity_var = cvar_get("g_gravity");
	float gravity = (float)atof(gravity_var->get_value());
	if (active) {
		particle_t *p;
		while ((p = get_particle()) != 0) {
			float speed = -((float)(rand() % 100) + gravity);
			p->sprite->rotation = 0.0f;
			vec3_t pos;
			pos[0] = (float)(rand() % (int)(range_max[0] - range_min[0]) + (int)range_min[0]);
			pos[1] = height;
			pos[2] = (float)(rand() % (int)(range_max[2] - range_min[2]) + (int)range_min[2]);
			p->sprite->pos = pos;
			p->sprite->size = 1.0f;
			p->velocity.set(0.0f, speed, 0.0f);
			p->sprite->uv0.set(0.0f, 0.0f);
			p->sprite->uv1.set(1.0f, 1.0f);
			p->life = 0.5f;
		}
	}
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		if (p->sprite->size <= 0.9f) {
			if (rand() % max_particles < 1)
				p->sprite->size = 1.0f;
		} else {
			p->sprite->pos += p->velocity * (float)get_tdelta();
		}
		if (p->sprite->pos[1] < floor)
			free_particle(p);
	}
}
