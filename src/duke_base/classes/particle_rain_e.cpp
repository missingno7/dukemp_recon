// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/particle_rain_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_types.h"
#include "p3/if_rend.h"
#include <stdlib.h>
#include <math.h>

const char *classname_particle_rain = "particle_rain";

particle_rain_e::particle_rain_e()
{
	type |= 0x200000;
	type_user |= 4;
	floor = 0.0f;
	delta = 0.0f;
	field_ae0 = 1.0f;
	field_b09 = true;
	range_min.set(0.0f, 0.0f, 0.0f);
	range_max.set(0.0f, 0.0f, 0.0f);
	ramp_up = 0;
	ramp_down = 0;
	phase_time = 0.0f;
	rising = true;
	speed = 850;
}

particle_rain_e::~particle_rain_e()
{
}

void particle_rain_e::destroy()
{
	particle_e::destroy();
}

void particle_rain_e::init()
{
	particle_e::init();
}

void particle_rain_e::handler()
{
	particle_e::handler();
	delta = get_tdelta();
	if (rising && ramp_up >= 0) {
		if (phase_time + delta < (float)ramp_up) {
			phase_time += delta;
		} else {
			rising = false;
			phase_time = (float)ramp_down;
		}
	} else if (!rising && ramp_down >= 0) {
		if (phase_time > delta) {
			phase_time -= delta;
		} else {
			phase_time = 0.0f;
			rising = true;
		}
	}
	sub_d6c70();
}

void particle_rain_e::sub_d6c70()
{
	int count = (int)(game_module->sub_e7f40() * delta * 2500.0f);
	if (rising && ramp_up > 0)
		count = (int)(phase_time / ramp_up * count);
	else if (!rising && ramp_down > 0)
		count = (int)(phase_time / ramp_down * count);
	if (fabs(range_max[0] - range_min[0]) > 0.001f && fabs(range_max[2] - range_min[2]) > 0.001f) {
		for (int i = 0; i < count; i++) {
			particle_t *p = get_particle();
			if (p) {
				ypr_2_cartes(&p->velocity, mass.c_rotation);
				p->velocity *= (float)(speed - rand() % 325 + 162);
				p->sprite->rotation = 0.0f;
				int x = rand() % (int)(range_max[0] - range_min[0]) + (int)range_min[0];
				int z = rand() % (int)(range_max[2] - range_min[2]) + (int)range_min[2];
				p->sprite->pos = vec3_t((float)x, range_max[1], (float)z);
				p->sprite->size = 1.0f;
				p->sprite->uv0.set(0.0f, 0.0f);
				p->sprite->uv1.set(1.0f, 1.0f);
				p->life = 0.5f;
			}
		}
	}
	vec3_t dir, v;
	ypr_2_cartes(&dir, mass.c_rotation);
	mult_vector_matrixf(&v, &dir, rend_camera_matrix(), 1, sizeof(vec3_t), sizeof(vec3_t));
	float rotation = (float)RAD2DEG(atan2(v[1], v[0])) - 90.0f;
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		if (p->sprite->size <= 0.9f) {
			if (rand() % max_particles < 1)
				p->sprite->size = 1.0f;
		} else {
			p->sprite->pos += p->velocity * delta;
		}
		p->sprite->rotation = rotation;
		if (p->sprite->pos[1] < floor)
			free_particle(p);
	}
}

const char *particle_rain_e::get_classname()
{
	return classname_particle_rain;
}
