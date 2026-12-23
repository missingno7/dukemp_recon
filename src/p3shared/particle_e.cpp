// Emitter of sprites.
#define P3_API __declspec(dllexport)
#include "p3/particle_e.h"
#include "p3/if_ci.h"
#include "p3/if_mm.h"
#include "p3/if_rend.h"
#include "heap.h"
#include "me_ops.h"
#include <stddef.h>

class sprite_t {  // size 0x2c
public:
	char unk_0[0x28];
	particle_t *particle;  // 0x28
};

class particle_t {  // size 0x38
public:
	sprite_t *sprite;  // 0x0
	char unk_4[0x2c];
	particle_t *next;  // 0x30
	particle_t *prev;  // 0x34
};

static const float def_x_scale = 0.2f;
static const float def_y_scale = 0.2f;
static const int def_max_particles = 100;

evalue_def_t particle_e::evd_bitmap = {
	object_e::last_evalue_def(), "bitmap", 0, "", ET_SHADER, 0, sizeof(((particle_e *)0)->bitmap), -1, offsetof(particle_e, bitmap), -1, -1, NULL,
	ME_STRING, NULL
};

evalue_def_t particle_e::evd_x_scale = {
	&evd_bitmap, "x_scale", 0, &def_x_scale, ET_REAL, 0, sizeof(float), -1, offsetof(particle_e, x_scale), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t particle_e::evd_y_scale = {
	&evd_x_scale, "y_scale", 0, &def_y_scale, ET_REAL, 0, sizeof(float), -1, offsetof(particle_e, y_scale), -1, -1, NULL,
	ME_REAL, NULL
};

evalue_def_t particle_e::evd_max_particles = {
	&evd_y_scale, "max_particles", 0, &def_max_particles, ET_INT, 0, sizeof(int), -1, offsetof(particle_e, max_particles), -1, -1, NULL,
	ME_INT, NULL
};

particle_e::particle_e()
{
	bitmap[0] = '\0';
	count = 0;
	particles = NULL;
	item = NULL;
	max_particles = def_max_particles;
	x_scale = 0.2f;
	used = NULL;
	unused = NULL;
	sprites = NULL;
	type |= 0x400008;
	y_scale = 0.2f;
	mass.bound_radius = 255.0f;
}

evalue_def_t *particle_e::get_evalue_root()
{
	return &evd_max_particles;
}

particle_e::~particle_e()
{
}

void particle_e::init()
{
	object_e::init();
	if (max_particles) {
		particles = (particle_t *)mem_sys_alloc(max_particles * (sizeof(particle_t) + sizeof(sprite_t)));
		sprites = (sprite_t *)(particles + max_particles);
		for (int i = 0; i < max_particles; i++) {
			particles[i].prev = &particles[i - 1];
			particles[i].next = &particles[i + 1];
		}
		particles[0].prev = NULL;
		particles[max_particles - 1].next = NULL;
	}
	unused = particles;
	if (bitmap[0])
		item = mm_precache(bitmap);
	else
		item = mm_precache("specials/notfound.shd");
}

void particle_e::destroy()
{
	mem_sys_free(particles);
	if (item)
		ci_dec_refs(item);
}

void particle_e::draw(const vec3_t &)
{
	if (item && count) {
		update_transforms();
		vec3_t pos;
		mult_zero_matrix(&pos, mass.axial.matrix);
		rend_push();
		rend_identity();
		rend_sprite(item, pos, mass.bound_radius, count, sprites, x_scale, y_scale, false, -1.0f);
		rend_pop();
	}
}

void particle_e::handler()
{
	object_e::handler();
}

void particle_e::physics()
{
}

void particle_e::react()
{
}

particle_t *particle_e::get_particle()
{
	particle_t *p = unused;
	if (p) {
		if (p->next)
			p->next->prev = NULL;
		unused = unused->next;
		if (used)
			used->prev = p;
		p->next = used;
		used = p;
		p->prev = NULL;
		p->sprite = &sprites[count];
		count++;
		p->sprite->particle = p;
	}
	return p;
}

void particle_e::free_particle(particle_t *p)
{
	if (p == used)
		used = p->next;
	if (p->prev)
		p->prev->next = p->next;
	if (p->next)
		p->next->prev = p->prev;
	p->next = unused;
	if (unused)
		unused->prev = p;
	sprite_t *s = &sprites[--count];
	*p->sprite = *s;
	s->particle->sprite = p->sprite;
	unused = p;
}
