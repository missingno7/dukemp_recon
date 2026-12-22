// Property records of jet_exhaust_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class jet_exhaust_e : public object_e { public: static evalue_def_t evd_exhaust_dir, evd_scale, evd_density; };

static float def_scale = 1.0f;
static float def_density = 1.0f;
static vec3_t def_exhaust_dir(0.0f, 0.0f, -1.0f);

evalue_def_t jet_exhaust_e::evd_exhaust_dir = { object_e::last_evalue_def(), "exhaust_dir", 0, &def_exhaust_dir, ET_ANGLEPOINT, 0x0, sizeof(vec3_t), -1, 0xae0, -1, -1, 0, ME_POINT, 0 };
evalue_def_t jet_exhaust_e::evd_scale = { &jet_exhaust_e::evd_exhaust_dir, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, 0xaec, -1, -1, 0, ME_REAL, 0 };
evalue_def_t jet_exhaust_e::evd_density = { &jet_exhaust_e::evd_scale, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, 0xaf0, -1, -1, 0, ME_REAL, 0 };
