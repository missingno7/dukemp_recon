// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_1402d0.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static bool def_start_active = false;

evalue_def_t class_1402d0::evd_start_active = { &entity_t::evd_run_visible, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(class_1402d0, start_active), -1, -1, 0, ME_BOOL, 0 };

class_1402d0::class_1402d0()
{
	type |= 0x200000;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	start_active = def_start_active;
	field_150 = 0;
	field_154 = 0;
	field_158 = 0;
	field_15c = 0;
	field_160 = 0;
	field_164 = 0;
}

class_1402d0::~class_1402d0()
{
	class_1402d0::vf_65();
}

void class_1402d0::init()
{
	entity_t::init();
	active.send(sid, uid, start_active);
}

void class_1402d0::vf_64()
{
	game_module->sub_e8f50(this);
}

void class_1402d0::vf_65()
{
	game_module->sub_e8f90(this);
}
