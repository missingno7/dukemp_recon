// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/state_dirs.h"
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/gen/jet_exhaust_e.h"
#include "game/game_types.h"
#include "game/gen/game_module_t.h"
#include "p3/if_rend.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

const char *classname_jet_exhaust = "jet_exhaust";

static float def_scale = 1.0f;
static float def_density = 1.0f;
static vec3_t def_exhaust_dir(0.0f, 0.0f, -1.0f);

evalue_def_t jet_exhaust_e::evd_exhaust_dir = { &object_e::evd_useable, "exhaust_dir", 0, &def_exhaust_dir, ET_ANGLEPOINT, 0x0, sizeof(vec3_t), -1, offsetof(jet_exhaust_e, exhaust_dir), -1, -1, 0, ME_POINT, 0 };
evalue_def_t jet_exhaust_e::evd_scale = { &jet_exhaust_e::evd_exhaust_dir, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(jet_exhaust_e, scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t jet_exhaust_e::evd_density = { &jet_exhaust_e::evd_scale, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, offsetof(jet_exhaust_e, density), -1, -1, 0, ME_REAL, 0 };

jet_exhaust_e::jet_exhaust_e()
{
	first = true;
	time_left = 0.0f;
	interval = 0.05f;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	field_b14 = 0;
	exhaust_dir = def_exhaust_dir;
	scale = def_scale;
	density = def_density;
	have_pre_draw = 1;
	particle_life = 0.1f;
	particle_spin = 0.0f;
	smoke = 0;
	max_particles = 50;
	strcpy(bitmap, "shaders/effects/rocket_exhaust.shd");
}

jet_exhaust_e::~jet_exhaust_e()
{
}

void jet_exhaust_e::init()
{
	particle_e::init();
	if (max_particles < 100) {
		smoke = (jet_exhaust_e *)game_module->sub_e9120(server, classname_jet_exhaust, "jet_smoke");
		if (smoke) {
			smoke->mass.r_position.set(0.0f, 0.0f, 0.0f);
			smoke->particle_life = 1.0f;
			smoke->particle_spin = (float)(rand() % 10 + 10);
			smoke->have_pre_draw = 0;
			smoke->max_particles = 100;
			strcpy(smoke->bitmap, "shaders/particles/smoke_01.shd");
			smoke->init();
			smoke->refs++;
		}
	}
	active.receive(sid, uid, 1);
}

void jet_exhaust_e::destroy()
{
	particle_t *p = used;
	while (p) {
		particle_t *next = p->next;
		free_particle(p);
		p = next;
	}
	if (smoke) {
		smoke->refs--;
		srv_kill(server, smoke);
		smoke = 0;
	}
	particle_e::destroy();
}

void jet_exhaust_e::pre_draw()
{
	entity_t::pre_draw();
	if (smoke) {
		smoke->density = density;
		smoke->active.value = active.value;
		smoke->interval = interval;
		smoke->mass.r_position = get_world_pos();
		mass.axial.matrix.mult_vector(&smoke->exhaust_dir, exhaust_dir);
		smoke->set_transforms_dirty();
		smoke->update_transforms();
	}
	if (active.value) {
		add_particle();
		if (smoke)
			smoke->add_particle();
	}
}

void jet_exhaust_e::c_handler()
{
	entity_t::c_handler();
	move_particles();
}

void jet_exhaust_e::add_particle()
{
	time_left -= (float)server->loc_tdelta;
	if (time_left <= 0.0f) {
		time_left = interval;
		update_transforms();
		if (first == true) {
			first = false;
			last_pos = get_world_pos();
		}
		float speed = exhaust_dir.length();
		vec3_t dir = exhaust_dir;
		dir.normalize();
		mass.axial.matrix.mult_vector(&dir);
		vec3_t step = get_world_pos() - last_pos;
		float dist = step.length();
		vec3_t pos = last_pos;
		if (dist > 0.0001f) {
			int count = 1 - (int)(dist * density * -0.045f);
			if (count > 0) {
				dist /= count;
				step.normalize();
				step *= dist;
				last_pos = get_world_pos();
				vec3_t screen;
				mult_vector_matrixf(&screen, &dir, rend_camera_matrix(), 1, 12, 12);
				float angle = (float)RAD2DEG((float)atan2(screen[1], screen[0])) - 90.0f + 180.0f;
				for (int i = 0; i < count; i++) {
					particle_t *p = get_particle();
					if (p) {
						p->sprite->pos = pos;
						p->sprite->size = scale * 1.5f;
						p->sprite->rotation = angle;
						p->sprite->uv0.set(0.0f, 0.0f);
						p->sprite->uv1.set(1.0f, 1.0f);
						p->life_span = particle_life;
						p->life = particle_life;
						p->spin = particle_spin;
						p->velocity = dir * speed;
						p->velocity[1] += rand() % 60;
					}
					pos += step;
				}
			}
		}
	}
}

void jet_exhaust_e::move_particles()
{
	float dt = server->loc_tdelta;
	particle_t *p = used;
	while (p) {
		particle_t *dead = 0;
		p->life = V_MAX(0.0f, p->life - dt);
		p->sprite->pos += p->velocity * dt;
		p->sprite->size += (1.0f / p->life_span) * dt;
		p->sprite->rotation += p->spin * dt;
		int c = (int)(p->life / p->life_span * 255.0f);
		p->sprite->color = (((((c << 8) | c) << 8) | c) << 8) | c;
		if (p->life <= 0.0f)
			dead = p;
		p = p->next;
		if (dead)
			free_particle(dead);
	}
}
