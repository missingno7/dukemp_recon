// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_pbomb_e.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_pbomb = "actor_weap_pbomb";

actor_weap_pbomb_e::~actor_weap_pbomb_e()
{
}

void actor_weap_pbomb_e::pre_draw()
{
	entity_t::pre_draw();
}

void actor_weap_pbomb_e::vf_128()
{
	sub_66030("sounds/e01/explo/pipe-explode.ogg", 0);
	entity_t *v1 = game_module->sub_e9120(server, classname_explo_effect1, 0);
	if (v1) {
		v1->init();
		srv_kill(server, v1);
	}
}
