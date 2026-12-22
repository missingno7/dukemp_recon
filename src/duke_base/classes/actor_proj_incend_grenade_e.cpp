// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_proj_incend_grenade_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_proj_incend_grenade = "actor_proj_incend_grenade";

actor_proj_incend_grenade_e::~actor_proj_incend_grenade_e()
{
}

void actor_proj_incend_grenade_e::destroy()
{
	class_12da78::destroy();
	if (field_c3c) {
		snd_delete(field_c3c);
	}
	if (field_c40) {
		snd_delete(field_c40);
	}
	field_c3c = 0;
}
