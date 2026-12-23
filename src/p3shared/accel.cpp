// Queue of player movement packets.
#define P3_API __declspec(dllexport)
#include "heap.h"
#include "p3/p3_accel.h"

void accel_table_t::init_mm(bmem_manager *mm)
{
	accel_table.init_mm(mm);
}

accel_table_t::accel_table_t()
{
	free_id = 1;
	rcvd_id = 0;
}

accel_table_t::~accel_table_t()
{
	flush();
}

// Joins the packet with the last one if that has not been sent yet.
void accel_table_t::set(accel_t *a)
{
	if (accel_table.get_count()) {
		accel_t *last = (accel_t *)vdatalist_t::get_data(accel_table.get_last());
		if (!last->sent) {
			last->movement_delta += a->movement_delta;
			last->duration += a->duration;
			last->rotation = a->rotation;
			last->action |= a->action;
			return;
		}
	}
	accel_t *n = (accel_t *)vdatalist_t::get_data(accel_table.append());
	n->movement_delta = a->movement_delta;
	n->rotation = a->rotation;
	n->id = free_id++;
	n->action = a->action;
	n->duration = a->duration;
	n->sent = false;
}

void accel_table_t::truncate(unsigned long id)
{
	unsigned int n = 0;
	for (vdatalist_t::node_t *i = accel_table.get_first(); i; i = accel_table.get_next(i)) {
		if (((accel_t *)vdatalist_t::get_data(i))->id > id)
			break;
		n++;
	}
	if (n) {
		if (n == accel_table.get_count())
			accel_table.remove_all();
		else
			while (n--)
				accel_table.remove_first();
	}
}

void accel_table_t::eval(vec3_t *movement, vec3_t *rotation)
{
	movement->set(0.0f, 0.0f, 0.0f);
	for (vdatalist_t::node_t *i = accel_table.get_first(); i; i = accel_table.get_next(i)) {
		accel_t *a = (accel_t *)vdatalist_t::get_data(i);
		*movement += a->movement_delta;
		*rotation = a->rotation;
	}
}

inline void accel_table_t::flush()
{
	accel_table.remove_all();
}
