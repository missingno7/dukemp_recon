// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/actor_proj_prpg_e.h"
#include "game/gen/class_12da78.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_prpg = "actor_proj_prpg";

void actor_proj_prpg_e::physics()
{
	sub_38fc0(&mass.coll_matcher);
	sub_38fc0(&mass.stop_matcher);
	int v1 = sub_39920();
	if (v1) {
		mass.stop_matcher.deny_ptr((entity_base_t *)v1);
		mass.coll_matcher.deny_ptr((entity_base_t *)v1);
	}
}

actor_proj_prpg_e::~actor_proj_prpg_e()
{
}

void actor_proj_prpg_e::destroy()
{
	class_12da78::destroy();
	if (field_bfc) {
		snd_delete(field_bfc);
	}
	field_bfc = 0;
}
