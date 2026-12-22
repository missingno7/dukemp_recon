// Property records of fog_area_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class area_e { public: P3SHARED static evalue_def_t evd_resource; static evalue_def_t *last_evalue_def() { return &evd_resource; } };
class fog_area_e : public area_e { public: static evalue_def_t evd_color, evd_frequency, evd_amplitude, evd_density, evd_max_fog; };

static const float def_frequency = 4.0f;
static const float def_amplitude = 0.05f;
static const float def_density = 1.0f;
static const float def_max_fog = 1.0f;
static vec4_t def_color(128.0f, 128.0f, 128.0f, 0.0f);

evalue_def_t fog_area_e::evd_color = { area_e::last_evalue_def(), "color", 0, &def_color, ET_COLOR, 0x0, 16, -1, 0xab4, -1, -1, 0, ME_POINT, 0 };
evalue_def_t fog_area_e::evd_frequency = { &fog_area_e::evd_color, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, 0xaa8, -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_amplitude = { &fog_area_e::evd_frequency, "amplitude", 0, &def_amplitude, ET_REAL, 0x0, 4, -1, 0xaac, -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_density = { &fog_area_e::evd_amplitude, "density", 0, &def_density, ET_REAL, 0x0, 4, -1, 0xab0, -1, -1, 0, ME_REAL, 0 };
evalue_def_t fog_area_e::evd_max_fog = { &fog_area_e::evd_density, "max_fog", 0, &def_max_fog, ET_REAL, 0x0, 4, -1, 0xac4, -1, -1, 0, ME_REAL, 0 };
