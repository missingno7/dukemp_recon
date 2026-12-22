// Property records of waves_light_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class light_e { public: P3SHARED static evalue_def_t evd_separate_map; static evalue_def_t *last_evalue_def() { return &evd_separate_map; } };
class waves_light_e : public light_e { public: static evalue_def_t evd_speed, evd_start_on, evd_wave_size_x, evd_wave_size_y, evd_wave_out, evd_min, evd_max; };

static const bool def_start_on = true;
static const bool def_wave_out = true;
static const float def_wave_size_x = 64.0f;
static const float def_wave_size_y = 64.0f;
static const float def_speed = 0.3f;
static const float def_min = 0.6f;
static const float def_max = 1.0f;

evalue_def_t waves_light_e::evd_speed = { light_e::last_evalue_def(), "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0xa84, -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_start_on = { &waves_light_e::evd_speed, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xa90, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t waves_light_e::evd_wave_size_x = { &waves_light_e::evd_start_on, "wave_size_x", 0, &def_wave_size_x, ET_REAL, 0x0, 4, -1, 0xa88, -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_wave_size_y = { &waves_light_e::evd_wave_size_x, "wave_size_y", 0, &def_wave_size_y, ET_REAL, 0x0, 4, -1, 0xa8c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_wave_out = { &waves_light_e::evd_wave_size_y, "wave_out", 0, &def_wave_out, ET_BOOL, 0x0, 1, -1, 0xa91, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t waves_light_e::evd_min = { &waves_light_e::evd_wave_out, "min", 0, &def_min, ET_REAL, 0x0, 4, -1, 0xa94, -1, -1, 0, ME_REAL, 0 };
evalue_def_t waves_light_e::evd_max = { &waves_light_e::evd_min, "max", 0, &def_max, ET_REAL, 0x0, 4, -1, 0xa98, -1, -1, 0, ME_REAL, 0 };
