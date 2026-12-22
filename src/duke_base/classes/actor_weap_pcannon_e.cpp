// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_pcannon_e.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_pcannon = "actor_weap_pcannon";

actor_weap_pcannon_e::~actor_weap_pcannon_e()
{
}

void actor_weap_pcannon_e::c_handler()
{
	if (owner) {
		sub_587f0();
		sub_550a0();
		sub_58720();
		class_131598::c_handler();
		if (field_b10 == 6) {
			draw_enabled = true;
		}
	}
}

void actor_weap_pcannon_e::vf_128()
{
	sub_66030("sounds/e01/weap/ge_dryfire.ogg", 0);
	sub_66030("sounds/e05/weap/pc_dryfire.ogg", 0);
	sub_66030("sounds/e05/weap/pc_charge.ogg", 0);
	sub_66030("sounds/e05/weap/pc_discharge.ogg", 0);
	sub_66030("sounds/e05/weap/pc_attack.ogg", 0);
}
