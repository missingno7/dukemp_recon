// Things a player can carry.
#define P3_API __declspec(dllexport)
#include "p3/inventory_e.h"
#include "heap.h"

inventory_e::inventory_e()
{
	unk_a18 = 0;
	unk_a1c = 0;
	unk_a20 = 0;
	unk_a24 = 0;
}

const char *inventory_e::get_classname()
{
	return "inventory";
}

void inventory_e::draw(const vec3_t &)
{
}

void inventory_e::desktop_draw()
{
}

void inventory_e::use(unsigned long)
{
}
