// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/jet_exhaust_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_jet_exhaust = "jet_exhaust";

static float def_scale = 1.0f;
static float def_density = 1.0f;
static vec3_t def_exhaust_dir(0.0f, 0.0f, -1.0f);

evalue_def_t jet_exhaust_e::evd_exhaust_dir = { &object_e::evd_useable, "exhaust_dir", 0, &def_exhaust_dir, ET_ANGLEPOINT, 0x0, sizeof(vec3_t), -1, offsetof(jet_exhaust_e, exhaust_dir), -1, -1, 0, ME_POINT, 0 };
evalue_def_t jet_exhaust_e::evd_scale = { &jet_exhaust_e::evd_exhaust_dir, "scale", 0, &def_scale, ET_REAL, 0x0, 4, -1, offsetof(jet_exhaust_e, scale), -1, -1, 0, ME_REAL, 0 };
evalue_def_t jet_exhaust_e::evd_density = { &jet_exhaust_e::evd_scale, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, offsetof(jet_exhaust_e, density), -1, -1, 0, ME_REAL, 0 };

jet_exhaust_e::~jet_exhaust_e()
{
}

void jet_exhaust_e::c_handler()
{
	entity_t::c_handler();
	sub_d2c80();
}
