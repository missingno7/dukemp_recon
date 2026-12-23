// Collisions of one movement, sorted by time.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_containers.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"
#include "heap.h"

collision_history_t::collision_history_t()
{
	list.init_mm(sizeof(colldesc_t), 32, &mem);
	clear();
}

collision_history_t::~collision_history_t()
{
	clear();
}

// With replace set, collisions later than the new one are dropped.
void collision_history_t::add(colldesc_t *desc, bool replace)
{
	vdatalist_t::node_t *node;
	if (replace) {
		while ((node = list.get_last()) != NULL && ((colldesc_t *)list.get_data(node))->time > desc->time)
			list.remove_last();
	} else {
		for (node = list.get_first(); node; node = list.get_next(node)) {
			if (((colldesc_t *)list.get_data(node))->time > desc->time)
				break;
		}
	}
	if (!replace)
		node = list.insert(node);
	else
		node = list.append();
	colldesc_t *data = (colldesc_t *)list.get_data(node);
	mm_memcpy(data, desc, sizeof(colldesc_t));
	data->field_54 = false;
}

void collision_history_t::clear()
{
	list.remove_all();
}

colldesc_t::colldesc_t()
{
	entity = NULL;
	plane.reset();
	local_pos.reset();
	field_20.reset();
	field_30 = 0;
	material_idx = 0;
	field_34 = false;
	field_38.reset();
	field_44.reset();
	field_50 = 0;
}
