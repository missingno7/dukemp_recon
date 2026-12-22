// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/boss_queenroach_e.h"
#include "game/gen/game_module_t.h"

const char *classname_boss_queenroach = "boss_queenroach";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t boss_queenroach_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

void boss_queenroach_e::vf_96()
{
	actor_mover_e::vf_96();
}
