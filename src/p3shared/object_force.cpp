// Forces that act on an object for some time.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_entity.h"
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

void object_e::force_clear()
{
	force_table.remove_all();
}

// Integrates the forces over the time of a frame.
void object_e::force_process(float time)
{
	mass.physics_delta.reset();
	while (time > 0.0f && force_table.get_count()) {
		vec3_t total;
		total.reset();
		float first = ((object_force_t *)force_table.get_data(force_table.get_first()))->time;
		float step = first < time ? first : time;
		vdatalist_t::node_t *node = force_table.get_first();
		while (node) {
			vdatalist_t::node_t *next = force_table.get_next(node);
			object_force_t *entry = (object_force_t *)force_table.get_data(node);
			total += entry->force;
			if (entry->time > step)
				entry->time -= step;
			else
				force_table.remove_pos(node);
			node = next;
		}
		vec3_t acceleration, quotient;
		acceleration = quotient.divm(total, mass.weight);
		mass.physics_delta += mass.position_velocity * step + acceleration * 0.5f * step * step;
		mass.position_velocity += acceleration * step;
		time -= step;
	}
	mass.physics_delta += mass.position_velocity * time;
}
