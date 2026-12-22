// Force field.
#define P3_API __declspec(dllexport)
#include "p3/p3_entities.h"
#include "heap.h"

force_e::force_e()
{
	type |= 0x40000;
	run_level = 5;
}

float force_e::force(vec3_t *dir)
{
	dir->reset();
	return 0.0f;
}
