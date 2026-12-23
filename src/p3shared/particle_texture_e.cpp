// Texture painted by particles.
#define P3_API __declspec(dllexport)
#include "p3/particle_texture_e.h"
#include "heap.h"

particle_texture_e::particle_texture_e()
{
	type |= 0x2000;
}

particle_texture_e::~particle_texture_e()
{
}

void particle_texture_e::handler()
{
	texture_e::handler();
}

long particle_texture_e::add_particle(float, float)
{
	return 0;
}

void particle_texture_e::clear_particles()
{
}
