// Property records of random_light_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class light_e { public: P3SHARED static evalue_def_t evd_separate_map; static evalue_def_t *last_evalue_def() { return &evd_separate_map; } };
class random_light_e : public light_e { public: static evalue_def_t evd_on_value, evd_off_value, evd_off_delay_min, evd_off_delay_max, evd_on_delay_min, evd_on_delay_max, evd_start_on; };

static const float def_on_value = 1.0f;
static const float def_off_value = 0.0f;
static const float def_off_delay_min = 0.4f;
static const float def_off_delay_max = 0.6f;
static const float def_on_delay_min = 0.1f;
static const float def_on_delay_max = 0.3f;
static const bool def_start_on = true;

evalue_def_t random_light_e::evd_on_value = { light_e::last_evalue_def(), "on_value", 0, &def_on_value, ET_REAL, 0x0, 4, -1, 0xa80, -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_off_value = { &random_light_e::evd_on_value, "off_value", 0, &def_off_value, ET_REAL, 0x0, 4, -1, 0xa84, -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_off_delay_min = { &random_light_e::evd_off_value, "off_delay_min", 0, &def_off_delay_min, ET_REAL, 0x0, 4, -1, 0xa90, -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_off_delay_max = { &random_light_e::evd_off_delay_min, "off_delay_max", 0, &def_off_delay_max, ET_REAL, 0x0, 4, -1, 0xa94, -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_on_delay_min = { &random_light_e::evd_off_delay_max, "on_delay_min", 0, &def_on_delay_min, ET_REAL, 0x0, 4, -1, 0xa88, -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_on_delay_max = { &random_light_e::evd_on_delay_min, "on_delay_max", 0, &def_on_delay_max, ET_REAL, 0x0, 4, -1, 0xa8c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t random_light_e::evd_start_on = { &random_light_e::evd_on_delay_max, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xa98, -1, -1, 0, ME_BOOL, 0 };
