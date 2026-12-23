// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/particle_dust_gen_e.h"
#include "game/gen/game_module_t.h"
#include "game/game_types.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <stdlib.h>
#include <math.h>

#define PACK_COLOR(r, g, b, a) (((((((a) << 8) | (r)) << 8) | (g)) << 8) | (b))	// name ours

const char *classname_particle_dust_gen = "particle_dust_gen";

static const int def_particles = 1;
static const int def_vel_min = 35;
static const int def_vel_max = 70;
static const float def_scale = 1.0f;
static const int def_yaw_cone = 60;
static const float def_gravity_scale = 1e-45f;
static const bool def_face_velocity = false;
static const float def_growth = 2.0f;
static const int def_alpha_mask = -16777216;
static const float def_life_time = 0.5f;
static vec3_t def_part_random(0.0f, 0.0f, 0.0f);

evalue_def_t particle_dust_gen_e::evd_particles = { &particle_e::evd_max_particles, "particles", 0, &def_particles, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, particles), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_vel_min = { &particle_dust_gen_e::evd_particles, "vel_min", 0, &def_vel_min, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, vel_min), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_vel_max = { &particle_dust_gen_e::evd_vel_min, "vel_max", 0, &def_vel_max, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, vel_max), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_scale = { &particle_dust_gen_e::evd_vel_max, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_dust_gen_e::evd_yaw_cone = { &particle_dust_gen_e::evd_scale, "yaw_cone", 0, &def_yaw_cone, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, yaw_cone), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_gravity_scale = { &particle_dust_gen_e::evd_yaw_cone, "gravity_scale", 0, &def_gravity_scale, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, gravity_scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_dust_gen_e::evd_part_random = { &particle_dust_gen_e::evd_gravity_scale, "part_random", 0, &def_part_random, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(particle_dust_gen_e, part_random), -1, -1, 0, ME_POINT, 0 };
evalue_def_t particle_dust_gen_e::evd_face_velocity = { &particle_dust_gen_e::evd_part_random, "face_velocity", 0, &def_face_velocity, ET_BOOL, 0x0, 1, -1, offsetof(particle_dust_gen_e, face_velocity), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t particle_dust_gen_e::evd_growth = { &particle_dust_gen_e::evd_face_velocity, "growth", 0, &def_growth, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, growth), -1, -1, 0, ME_REAL, 0 };
evalue_def_t particle_dust_gen_e::evd_alpha_mask = { &particle_dust_gen_e::evd_growth, "alpha_mask", 0, &def_alpha_mask, ET_INT, 0x0, sizeof(int), -1, offsetof(particle_dust_gen_e, alpha_mask), -1, -1, 0, ME_INT, 0 };
evalue_def_t particle_dust_gen_e::evd_life_time = { &particle_dust_gen_e::evd_alpha_mask, "life_time", 0, &def_life_time, ET_REAL, 0x0, 4, -1, offsetof(particle_dust_gen_e, life_time), -1, -1, 0, ME_REAL, 0 };

particle_dust_gen_e::particle_dust_gen_e()
{
	mass.weight = 0.2f;
	vel_min = def_vel_min;
	vel_max = def_vel_max;
	type |= 0x200000;
	type_user |= 4;
	scale = def_scale;
	yaw_cone = def_yaw_cone;
	gravity_scale = 1.0f;
	face_velocity = def_face_velocity;
	growth = def_growth;
	alpha_mask = def_alpha_mask;
	life_time = def_life_time;
	part_random = def_part_random;
	particles = def_particles;
}

particle_dust_gen_e::~particle_dust_gen_e()
{
}

void particle_dust_gen_e::init()
{
	particle_e::init();
	particles = (int)(game_module->sub_e7f40() * particles);
	if (!particles)
		particles = 1;
}

void particle_dust_gen_e::destroy()
{
	particle_t *next;
	for (particle_t *p = used; p; p = next) {
		next = p->next;
		free_particle(p);
	}
	particle_e::destroy();
}

void particle_dust_gen_e::handler()
{
	particle_e::handler();
	vec3_t gravity;
	game_module->sub_e7e00(this, &gravity);
	gravity *= gravity_scale;
	if (!used) {
		for (int i = 0; i < particles; i++) {
			particle_t *p = get_particle();
			if (p) {
				p->sprite->rotation = (float)(rand() % 360);
				p->sprite->pos = get_world_pos();
				vec3_t offset;
				offset[0] = ((rand() % 100) * 0.02f - 1.0f) * part_random[0];
				offset[1] = ((rand() % 100) * 0.02f - 1.0f) * part_random[1];
				offset[2] = ((rand() % 100) * 0.02f - 1.0f) * part_random[2];
				p->sprite->pos += offset;
				p->sprite->size = scale;
				p->velocity = mass.c_rotation;
				ypr_2_cartes(&p->velocity, p->velocity);
				p->velocity.rotate_delta(vec3_t((float)(rand() % 60), (float)(rand() % yaw_cone), 0.0f));
				p->velocity *= (float)(vel_min + rand() % (vel_max - vel_min));
				p->sprite->uv0.set(0.0f, 0.0f);
				p->sprite->uv1.set(1.0f, 1.0f);
				p->life = 1.0f;
			}
		}
	} else {
		particle_t *next;
		for (particle_t *p = used; p; p = next) {
			next = p->next;
			float step = 1.0f / life_time;
			p->life -= (float)get_tdelta() * step;
			p->sprite->pos += (p->velocity + mass.position_velocity) * (float)get_tdelta();
			p->sprite->color = (char)(p->life * 255.0f);
			p->sprite->color = PACK_COLOR(p->sprite->color, p->sprite->color, p->sprite->color, p->sprite->color);
			p->sprite->color |= ~alpha_mask;
			p->velocity += gravity * (float)get_tdelta();
			p->sprite->size += get_tdelta() * growth;
			if (face_velocity) {
				vec3_t v;
				mult_vector_matrixf(&v, &p->velocity, rend_camera_matrix(), 1, sizeof(vec3_t), sizeof(vec3_t));
				p->sprite->rotation = (float)RAD2DEG(atan2(v[1], v[0])) - 90.0f;
			}
			if (p->life < 0.0f)
				free_particle(p);
		}
	}
	if (!used && !replicated)
		srv_kill(server, this);
}
