// Property records of timer_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class timer_e : public entity_t { public: static evalue_def_t evd_start_running, evd_period, evd_trigger_once; };

static const bool def_start_running = false;
static const float def_period = 0.0f;
static const bool def_trigger_once = false;

evalue_def_t timer_e::evd_start_running = { entity_t::last_evalue_def(), "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, 0x220, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t timer_e::evd_period = { &timer_e::evd_start_running, "period", 0, &def_period, ET_REAL, 0x0, 4, -1, 0x224, -1, -1, 0, ME_REAL, 0 };
evalue_def_t timer_e::evd_trigger_once = { &timer_e::evd_period, "trigger_once", 0, &def_trigger_once, ET_BOOL, 0x0, 1, -1, 0x228, -1, -1, 0, ME_BOOL, 0 };
