// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_geagle_e.h"
#include "game/gen/class_131598.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_geagle = "actor_weap_geagle";

actor_weap_geagle_e::~actor_weap_geagle_e()
{
}

void actor_weap_geagle_e::pre_draw()
{
	entity_t::pre_draw();
	sub_55120();
	if (field_c1c == true && field_c1d == true) {
		field_c1c = false;
		sub_55500();
	}
}

void actor_weap_geagle_e::vf_131(int a1)
{
	switch (a1) {
	case 0:
		field_c1d = true;
		return;
	case 2:
		sub_553e0(0);
		return;
	default:
		return;
	}
}

void actor_weap_geagle_e::vf_128()
{
	sub_51500("shaders/particles/explo.shd");
	sub_51500("shaders/particles/bullet_casing.shd");
	sub_51500("shaders/particles/glopptest.shd");
	sub_51500("shaders/particles/smoke1.shd");
	sub_51500("shaders/particles/spark1.shd");
	sub_51500("scripts/explosions/decal1.sc");
	sub_51500("shaders/effects/geflash.shd");
	sub_66030("sounds/e01/weap/ric1.ogg", 1);
	sub_66030("sounds/e01/weap/ric2.ogg", 1);
	sub_66030("sounds/e01/weap/ge_attack1.ogg", 0);
	sub_66030("sounds/e01/weap/ge_attack2.ogg", 0);
	sub_66030("sounds/e01/weap/ge_attack3.ogg", 0);
	sub_66030("sounds/e01/weap/ge_dryfire.ogg", 0);
	sub_66030("sounds/e01/weap/ge_reload.ogg", 0);
}
