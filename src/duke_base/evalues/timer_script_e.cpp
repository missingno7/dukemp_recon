// Property records of timer_script_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class timer_script_e : public entity_t { public: static evalue_def_t evd_script, evd_start_active, evd_start_on, evd_run_once; };

static bool def_start_active = true;
static bool def_start_on = false;
static bool def_run_once = false;

evalue_def_t timer_script_e::evd_script = { entity_t::last_evalue_def(), "script", 0, "", ET_STRING, 0x0, 4, -1, 0xe4, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t timer_script_e::evd_start_active = { &timer_script_e::evd_script, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xe9, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t timer_script_e::evd_start_on = { &timer_script_e::evd_start_active, "start_on", 0, &def_start_on, ET_BOOL, 0x0, 1, -1, 0xe8, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t timer_script_e::evd_run_once = { &timer_script_e::evd_start_on, "run_once", 0, &def_run_once, ET_BOOL, 0x0, 1, -1, 0xea, -1, -1, 0, ME_BOOL, 0 };
