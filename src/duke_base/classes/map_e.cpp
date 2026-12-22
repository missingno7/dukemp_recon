// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/map_e.h"
#include "game/gen/game_module_t.h"

void map_e::net_recv_update(bool a1)
{
}

void map_e::unlink_clist(cdata_t *a1)
{
}

void map_e::net_send_update()
{
}

void map_e::vf_103(int a1, int a2)
{
}

cdata_t *map_e::link_clist(const vec3_t &a1, const vec3_t &a2, const vec3_t &a3)
{
	return (cdata_t *)field_ad4;
}

bool map_e::clip_point(object_e *a1, cdata_t *a2, const vec3_t &a3, const vec3_t &a4)
{
	return true;
}

bool map_e::visible(void *a1, unsigned int a2, const vec3_t *const a3)
{
	return true;
}

void map_e::handler()
{
	world_e::handler();
}
