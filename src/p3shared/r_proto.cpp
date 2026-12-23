// References that a prototype holds to its packets and items.
#define P3_API __declspec(dllexport)
#include "p3/p3_render.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"

void rpacket_t::set_item(c_item_t *i)
{
	item = i;
}

void r_proto_t::set_packet(rpacket_t *p)
{
	packet[packet_count] = p;
	packet_count++;
	p->refs++;
}

void r_proto_t::set_shader(c_item_t *item)
{
	shader_item = item;
	ci_inc_refs(item);
}

void r_proto_t::set_lmap(c_item_t *item)
{
	lmap_item = item;
	ci_inc_refs(item);
}

void r_proto_t::free()
{
	if (lmap_item)
		ci_dec_refs(lmap_item);
	if (shader_item)
		ci_dec_refs(shader_item);
	for (unsigned int i = 0; i < packet_count; i++) {
		rpacket_t *p = packet[i];
		if (!--p->refs)
			rend_free_packet(p);
	}
}
