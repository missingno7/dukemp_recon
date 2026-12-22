// Portal to another place of the world.
#define P3_API __declspec(dllexport)
#include "p3/p3_entities.h"
#include "heap.h"

entry_point_e::entry_point_e()
{
	type |= 0x10000;
	mass.physics = false;
	mass.steady = true;
}
