// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/boss_mechnukem_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_boss_mechnukem = "boss_mechnukem";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_mechnukem_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t boss_mechnukem_e::evd_final_track = { &boss_mechnukem_e::evd_rotation, "final_track", 0, "", ET_STRING, 0x0, 4, -1, offsetof(boss_mechnukem_e, final_track), -1, -1, 0, ME_DSTRING, 0 };

boss_mechnukem_e::~boss_mechnukem_e()
{
}

void boss_mechnukem_e::destroy()
{
	actor_model_e::destroy();
	if (field_b98) {
		skmod_unload_animation(field_b98);
	}
	field_b98 = 0;
	if (field_b9c) {
		skmod_unload_animation(field_b9c);
	}
	field_b9c = 0;
}

void boss_mechnukem_e::s_handler()
{
	entity_t::s_handler();
}

void boss_mechnukem_e::pre_draw()
{
	entity_t::pre_draw();
	sub_18d0();
}
