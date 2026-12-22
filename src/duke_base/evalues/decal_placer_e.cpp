// Property records of decal_placer_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class decal_placer_e : public object_e { public: static evalue_def_t evd_project_direction, evd_fluctuation, evd_rand_seed, evd_decal_count, evd_decal_script; };

static int def_decal_count = 1;
static int def_rand_seed = 12345;
static vec3_t def_project_direction(0.0f, -10.0f, 0.0f);
static vec3_t def_fluctuation(0.0f, 0.0f, 0.0f);

evalue_def_t decal_placer_e::evd_project_direction = { object_e::last_evalue_def(), "project_direction", 0, &def_project_direction, ET_POINT, 0x20, sizeof(vec3_t), -1, 0xa14, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_placer_e::evd_fluctuation = { &decal_placer_e::evd_project_direction, "fluctuation", 0, &def_fluctuation, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xa20, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_placer_e::evd_rand_seed = { &decal_placer_e::evd_fluctuation, "rand_seed", 0, &def_rand_seed, ET_INT, 0x0, sizeof(int), -1, 0xa2c, -1, -1, 0, ME_INT, 0 };
evalue_def_t decal_placer_e::evd_decal_count = { &decal_placer_e::evd_rand_seed, "decal_count", 0, &def_decal_count, ET_INT, 0x0, sizeof(int), -1, 0xa30, -1, -1, 0, ME_INT, 0 };
evalue_def_t decal_placer_e::evd_decal_script = { &decal_placer_e::evd_decal_count, "decal_script", 0, "", ET_FILE, 0x0, 64, -1, 0xa34, -1, -1, 0, ME_STRING, (void *)".sc;.scr|/scripts/" };
