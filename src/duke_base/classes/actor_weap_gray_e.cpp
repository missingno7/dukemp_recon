// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_weap_gray_e.h"
#include "game/gen/class_131598.h"
#include "game/gen/class_130c50.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_weap_gray = "actor_weap_gray";

actor_weap_gray_e::~actor_weap_gray_e()
{
}

void actor_weap_gray_e::c_handler()
{
	class_131598::c_handler();
	sub_56160();
	sub_550a0();
	sub_56080();
	sub_55fb0();
	sub_56cd0();
	if (!(field_b04 & 2)) {
		field_cb8 = true;
	}
	field_cb9 = true;
	if (field_b10 == 6) {
		draw_enabled = true;
	}
}

void actor_weap_gray_e::pre_draw()
{
	entity_t::pre_draw();
	if (field_cb9) {
		sub_561e0();
	}
}

void actor_weap_gray_e::draw(const vec3_t &a1)
{
	class_131598::draw(a1);
}
