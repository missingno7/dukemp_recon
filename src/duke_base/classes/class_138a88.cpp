// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_138a88.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include "p3/p3_defs.h"

class_138a88::class_138a88()
{
	type_user |= 2;
}

class_138a88::~class_138a88()
{
}

void class_138a88::vf_111(actor_player_e *a1)
{
}

void class_138a88::vf_112()
{
	if (game_module) {
		def_pool_t *defs = game_module->sub_e6d10(DEF_PLAYER);
		if (defs) {
			def_obj_t *info = defs->find("player_info", -1);
			if (info) {
				mass.dimensions = info->get_point("dimensions", -1);
			}
		}
	}
}
