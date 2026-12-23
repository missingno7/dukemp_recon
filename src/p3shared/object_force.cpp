// Forces that act on an object for some time.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_entities.h"
#include "heap.h"

void object_e::force_insert(const vec3_t &force, float time)
{
	vdatalist_t::node_t *node;
	for (node = force_table.get_first(); node; node = force_table.get_next(node)) {
		if (time < ((object_force_t *)force_table.get_data(node))->time)
			break;
	}
	if (node)
		node = force_table.insert(node);
	else
		node = force_table.append();
	object_force_t *entry = (object_force_t *)force_table.get_data(node);
	entry->force = force;
	entry->time = time;
}

