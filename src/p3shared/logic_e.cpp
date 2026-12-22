// Entities without a place in the world.
#define P3_API __declspec(dllexport)
#include "p3/p3_entities.h"
#include "heap.h"

logic_e::logic_e()
{
	type |= 0x10;
}
