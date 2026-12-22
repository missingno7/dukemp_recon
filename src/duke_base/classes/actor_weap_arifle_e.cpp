// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_arifle_e.h"
#include "game/gen/class_131598.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_arifle = "actor_weap_arifle";

actor_weap_arifle_e::~actor_weap_arifle_e()
{
}

void actor_weap_arifle_e::post_init()
{
	object_e::post_init();
}

void actor_weap_arifle_e::pre_draw()
{
	entity_t::pre_draw();
	sub_52800();
	if (field_c24 > 0) {
		sub_52bf0(field_c24);
		field_c2c -= field_c24;
		field_c24 = 0;
	}
}

void actor_weap_arifle_e::draw(const vec3_t &a1)
{
	class_131598::draw(a1);
	if (server->loc_time < field_d68) {
		sub_53300();
	}
}

void actor_weap_arifle_e::vf_128()
{
	sub_51500("shaders/particles/explo.shd");
	sub_51500("shaders/particles/bullet_casing.shd");
	sub_51500("shaders/particles/glopptest.shd");
	sub_51500("shaders/particles/smoke1.shd");
	sub_51500("shaders/particles/spark1.shd");
	sub_51500("scripts/explosions/decal1.sc");
	sub_51500("shaders/effects/arflash.shd");
	sub_66030("sounds/e01/weap/ric1.ogg", 1);
	sub_66030("sounds/e01/weap/ric2.ogg", 1);
	sub_66030("sounds/e01/weap/ge_dryfire.ogg", 0);
	sub_66030("sounds/e02/weap/ar_attack_loop.ogg", 0);
	sub_66030("sounds/e02/weap/ar_attack_end.ogg", 0);
	sub_66030("sounds/e02/weap/ar_spin.ogg", 4);
}

void actor_weap_arifle_e::pre_destroy()
{
	object_e::pre_destroy();
}
