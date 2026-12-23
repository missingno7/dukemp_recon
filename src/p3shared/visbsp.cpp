// Entry of the visibility tree of a map. All links are offsets from the entry itself.
#define P3_API __declspec(dllexport)
#include "p3/p3_collide.h"
#include "heap.h"

void vis_t::insert(object_e *)
{
}

void vis_t::remove(object_e *)
{
}

vis_t *vis_t::sector(const vec3_t &)
{
	return NULL;
}

visbsp_entry_t *visbsp_entry_t::get_left()
{
	return (visbsp_entry_t *)((char *)this + left);
}

visbsp_entry_t *visbsp_entry_t::get_right()
{
	return (visbsp_entry_t *)((char *)this + right);
}

visbsp_entry_t *visbsp_entry_t::get_sector(unsigned long i)
{
	if (!sector_count)
		return 0;
	return (visbsp_entry_t *)((char *)this + sectors[i]);
}

long *visbsp_entry_t::mesh_list()
{
	if (!sector_count)
		return 0;
	return &sectors[sector_count];
}
