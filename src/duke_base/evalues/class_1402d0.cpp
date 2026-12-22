// Property records of class_1402d0. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class class_1402d0 : public entity_t { public: static evalue_def_t evd_start_active; };

static bool def_start_active = false;

evalue_def_t class_1402d0::evd_start_active = { entity_t::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xe4, -1, -1, 0, ME_BOOL, 0 };
