// Base of the procedural textures.
#define P3_API __declspec(dllexport)
#include "p3/p3_entities.h"
#include "heap.h"

texture_e::texture_e()
{
	type |= 0x80;
}

texture_e::~texture_e()
{
}

void texture_e::handler()
{
	entity_t::handler();
}
