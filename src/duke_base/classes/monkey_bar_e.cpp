// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monkey_bar_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_monkey_bar = "monkey_bar";

static vec3_t def_bar_end(0.0f, 0.0f, 0.0f);
static vec3_t def_bar_curve(0.0f, 0.0f, 0.0f);

evalue_def_t monkey_bar_e::evd_bar_curve = { &object_e::evd_useable, "bar_curve", 0, &def_bar_curve, ET_POINT, 0x820, sizeof(vec3_t), -1, offsetof(monkey_bar_e, bar_curve), -1, -1, 0, ME_POINT, 0 };
evalue_def_t monkey_bar_e::evd_bar_end = { &monkey_bar_e::evd_bar_curve, "bar_end", 0, &def_bar_end, ET_POINT, 0x880, sizeof(vec3_t), -1, offsetof(monkey_bar_e, bar_end), -1, -1, 0, ME_POINT, 0 };

monkey_bar_e::~monkey_bar_e()
{
}

void monkey_bar_e::edit_init()
{
	entity_base_t::edit_init();
	field_a45 = true;
}

void monkey_bar_e::update_local_transforms()
{
	object_e::update_local_transforms();
	field_a44 = true;
}
