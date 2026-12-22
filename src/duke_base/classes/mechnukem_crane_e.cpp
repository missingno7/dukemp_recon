// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/mechnukem_crane_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t mechnukem_crane_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t mechnukem_crane_e::evd_follow = { &mechnukem_crane_e::evd_rotation, "follow", 0, "", ET_STRING, 0x0, 4, -1, offsetof(mechnukem_crane_e, follow), -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t mechnukem_crane_e::evd_final_track = { &mechnukem_crane_e::evd_follow, "final_track", 0, "", ET_STRING, 0x0, 4, -1, offsetof(mechnukem_crane_e, final_track), -1, -1, 0, ME_DSTRING, 0 };
