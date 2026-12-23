// Portal to another place of the world.
#define P3_API __declspec(dllexport)
#include "p3/entry_point_e.h"
#include "heap.h"

entry_point_e::entry_point_e()
{
	type |= 0x10000;
	mass.physics = false;
	mass.steady = true;
}

void entry_point_e::retransform(axial_t *)
{
}

void entry_point_e::retransform_dest(axial_t *, object_e *)
{
}
