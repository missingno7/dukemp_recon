// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/boss_mechnukem_head_e.h"
#include "game/gen/game_module_t.h"

const char *classname_boss_mechnukem_head = "boss_mechnukem_head";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_mechnukem_head_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

boss_mechnukem_head_e::~boss_mechnukem_head_e()
{
}

void boss_mechnukem_head_e::s_handler()
{
}
