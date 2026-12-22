// Collisions of one movement, sorted by time.
#define P3_API __declspec(dllexport)
#include "p3/p3_math.h"
#include "p3/p3_containers.h"
#include "p3/p3_collide.h"
#include "p3/p3_system.h"
#include "p3/if_mm.h"

collision_history_t::collision_history_t()
{
	list.init_mm(sizeof(colldesc_t), 32, &mem);
	clear();
}

collision_history_t::~collision_history_t()
{
	clear();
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
