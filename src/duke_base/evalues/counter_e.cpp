// Property records of counter_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class counter_e : public entity_t { public: static evalue_def_t evd_count_from, evd_count_to, evd_start_active, evd_frequency, evd_repeat, evd_bounce; };

static const int def_count_from = 0;
static const int def_count_to = 0;
static const float def_frequency = 0.0f;
static const bool def_repeat = false;
static const bool def_bounce = false;
static const bool def_start_active = false;

evalue_def_t counter_e::evd_count_from = { entity_t::last_evalue_def(), "count_from", 0, &def_count_from, ET_INT, 0x0, sizeof(int), -1, 0x288, -1, -1, 0, ME_INT, 0 };
evalue_def_t counter_e::evd_count_to = { &counter_e::evd_count_from, "count_to", 0, &def_count_to, ET_INT, 0x0, sizeof(int), -1, 0x28c, -1, -1, 0, ME_INT, 0 };
evalue_def_t counter_e::evd_start_active = { &counter_e::evd_count_to, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0x294, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t counter_e::evd_frequency = { &counter_e::evd_start_active, "frequency", 0, &def_frequency, ET_REAL, 0x0, 4, -1, 0x290, -1, -1, 0, ME_REAL, 0 };
evalue_def_t counter_e::evd_repeat = { &counter_e::evd_frequency, "repeat", 0, &def_repeat, ET_BOOL, 0x0, 1, -1, 0x284, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t counter_e::evd_bounce = { &counter_e::evd_repeat, "bounce", 0, &def_bounce, ET_BOOL, 0x0, 1, -1, 0x285, -1, -1, 0, ME_BOOL, 0 };
