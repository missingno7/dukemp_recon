// Property records of signaler_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class signaler_e : public entity_t { public: static evalue_def_t evd_signal_val; };

static int def_signal_val = 1;

evalue_def_t signaler_e::evd_signal_val = { entity_t::last_evalue_def(), "signal_val", 0, &def_signal_val, ET_INT, 0x0, sizeof(int), -1, 0xe4, -1, -1, 0, ME_INT, 0 };
