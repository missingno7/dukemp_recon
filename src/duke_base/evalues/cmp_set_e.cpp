// Property records of cmp_set_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class cmp_set_e : public entity_t { public: static evalue_def_t evd_compare_type, evd_values, evd_pass_through, evd_signal_type; };

static const char *const enum_compare_type[] = { "In Set", (const char *)0, "Not in set", (const char *)1, 0 };
static const char *const enum_signal_type[] = { "True & False", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static int def_compare_type = 0;
static int def_signal_type = 0;
static bool def_pass_through = false;

evalue_def_t cmp_set_e::evd_compare_type = { entity_t::last_evalue_def(), "compare_type", 0, &def_compare_type, ET_ENUM, 0x0, sizeof(int), -1, 0xf0, -1, -1, 0, ME_INT, (void *)enum_compare_type };
evalue_def_t cmp_set_e::evd_values = { &cmp_set_e::evd_compare_type, "values", 0, "1", ET_STRING, 0x0, 4, -1, 0xe4, -1, -1, 0, ME_DSTRING, 0 };
evalue_def_t cmp_set_e::evd_pass_through = { &cmp_set_e::evd_values, "pass_through", 0, &def_pass_through, ET_BOOL, 0x0, 1, -1, 0xe8, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t cmp_set_e::evd_signal_type = { &cmp_set_e::evd_pass_through, "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, 0xec, -1, -1, 0, ME_INT, (void *)enum_signal_type };
