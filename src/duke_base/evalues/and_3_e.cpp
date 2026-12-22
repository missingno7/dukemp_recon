// Property records of and_3_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class and_3_e : public entity_t { public: static evalue_def_t evd_signal_type; };

static const char *const enum_signal_type[] = { "True & False", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static const int def_signal_type = 0;

evalue_def_t and_3_e::evd_signal_type = { entity_t::last_evalue_def(), "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, 0xe4, -1, -1, 0, ME_INT, (void *)enum_signal_type };
