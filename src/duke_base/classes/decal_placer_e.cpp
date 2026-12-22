// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/decal_placer_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static int def_decal_count = 1;
static int def_rand_seed = 12345;
static vec3_t def_project_direction(0.0f, -10.0f, 0.0f);
static vec3_t def_fluctuation(0.0f, 0.0f, 0.0f);

evalue_def_t decal_placer_e::evd_project_direction = { &object_e::evd_useable, "project_direction", 0, &def_project_direction, ET_POINT, 0x20, sizeof(vec3_t), -1, offsetof(decal_placer_e, project_direction), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_placer_e::evd_fluctuation = { &decal_placer_e::evd_project_direction, "fluctuation", 0, &def_fluctuation, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(decal_placer_e, fluctuation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_placer_e::evd_rand_seed = { &decal_placer_e::evd_fluctuation, "rand_seed", 0, &def_rand_seed, ET_INT, 0x0, sizeof(int), -1, offsetof(decal_placer_e, rand_seed), -1, -1, 0, ME_INT, 0 };
evalue_def_t decal_placer_e::evd_decal_count = { &decal_placer_e::evd_rand_seed, "decal_count", 0, &def_decal_count, ET_INT, 0x0, sizeof(int), -1, offsetof(decal_placer_e, decal_count), -1, -1, 0, ME_INT, 0 };
evalue_def_t decal_placer_e::evd_decal_script = { &decal_placer_e::evd_decal_count, "decal_script", 0, "", ET_FILE, 0x0, 64, -1, offsetof(decal_placer_e, decal_script), -1, -1, 0, ME_STRING, (void *)".sc;.scr|/scripts/" };
