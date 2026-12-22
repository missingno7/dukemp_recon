// Property records of lens_flare_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class lens_flare_e : public object_e { public: static evalue_def_t evd_shader, evd_blockedshader, evd_rotation, evd_infinite, evd_directional, evd_fov, evd_radius, evd_start_active; };

static float def_fov = 30.0f;
static float def_radius = 1.0f;
static bool def_start_active = true;
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static bool def_infinite = false;
static bool def_directional = false;

evalue_def_t lens_flare_e::evd_shader = { object_e::last_evalue_def(), "shader", 0, "", ET_FILE, 0x2, 64, 4, 0xa14, -1, 0xa18, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t lens_flare_e::evd_blockedshader = { &lens_flare_e::evd_shader, "blockedshader", 0, "", ET_FILE, 0x0, 64, -1, 0xa1c, -1, -1, 0, ME_STRING, (void *)".shd|/shaders/effects/" };
evalue_def_t lens_flare_e::evd_rotation = { &lens_flare_e::evd_blockedshader, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t lens_flare_e::evd_infinite = { &lens_flare_e::evd_rotation, "infinite", 0, &def_infinite, ET_BOOL, 0x0, 1, -1, 0xac5, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t lens_flare_e::evd_directional = { &lens_flare_e::evd_infinite, "directional", 0, &def_directional, ET_BOOL, 0x0, 1, -1, 0xac6, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t lens_flare_e::evd_fov = { &lens_flare_e::evd_directional, "fov", 0, &def_fov, ET_REAL, 0x0, 4, -1, 0xad0, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lens_flare_e::evd_radius = { &lens_flare_e::evd_fov, "radius", 0, &def_radius, ET_REAL, 0x0, 4, -1, 0xacc, -1, -1, 0, ME_REAL, 0 };
evalue_def_t lens_flare_e::evd_start_active = { &lens_flare_e::evd_radius, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xac7, -1, -1, 0, ME_BOOL, 0 };
