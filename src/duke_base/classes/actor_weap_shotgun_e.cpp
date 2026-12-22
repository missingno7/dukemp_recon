// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_shotgun_e.h"
#include "game/gen/class_131598.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_shotgun = "actor_weap_shotgun";

actor_weap_shotgun_e::~actor_weap_shotgun_e()
{
}

void actor_weap_shotgun_e::c_handler()
{
	class_131598::c_handler();
	if (owner) {
		sub_587f0();
		sub_550a0();
		sub_5b830();
		if (field_b10 == 6) {
			draw_enabled = true;
		}
	}
}

void actor_weap_shotgun_e::pre_draw()
{
	entity_t::pre_draw();
	sub_5b940();
	if (field_c0c) {
		field_c0c = false;
		sub_5bb30();
	}
}

void actor_weap_shotgun_e::vf_128()
{
	sub_51500("shaders/particles/explo.shd");
	sub_51500("shaders/particles/pigoid_shell_casing.shd");
	sub_51500("shaders/particles/smoke1.shd");
	sub_51500("shaders/particles/spark1.shd");
	sub_51500("scripts/explosions/decal1.sc");
	sub_51500("shaders/effects/sgflash.shd");
	sub_66030("sounds/e01/weap/ric1.ogg", 1);
	sub_66030("sounds/e01/weap/ric2.ogg", 1);
	sub_66030("sounds/e01/weap/sg_attack.ogg", 0);
	sub_66030("sounds/e01/weap/sg_dryfire.ogg", 0);
	sub_66030("sounds/e01/weap/sg_pump.ogg", 0);
	sub_66030("sounds/e01/other/sg_shell.ogg", 0);
}
