// Forces that act on an object for some time.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_entities.h"
#include "heap.h"

// Element of object_e::force_table. The names are ours.
struct force_t {
	vec3_t force;
	int unk_c;
	float time;
};

void object_e::force_insert(const vec3_t &force, float time)
{
	vdatalist_t::node_t *node;
	for (node = force_table.get_first(); node; node = force_table.get_next(node)) {
		if (time < ((force_t *)force_table.get_data(node))->time)
			break;
	}
	if (node)
		node = force_table.insert(node);
	else
		node = force_table.append();
	force_t *entry = (force_t *)force_table.get_data(node);
	entry->force = force;
	entry->time = time;
}

