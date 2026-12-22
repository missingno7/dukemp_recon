// Property records of cmp_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class cmp_e : public entity_t { public: static evalue_def_t evd_compare_type, evd_signal_type, evd_default_A, evd_default_B; };

static const char *const enum_compare_type[] = { "A > B", (const char *)0, "A < B", (const char *)1, "A = B", (const char *)2, "A >= B", (const char *)3, "A <= B", (const char *)4, "A != B", (const char *)5, "A % B", (const char *)6, 0 };
static const char *const enum_signal_type[] = { "Result", (const char *)0, "Only True", (const char *)1, "Only False", (const char *)2, 0 };
static const int def_compare_type = 0;
static const int def_signal_type = 0;
static const int def_default_A = 0;
static const int def_default_B = 0;

evalue_def_t cmp_e::evd_compare_type = { entity_t::last_evalue_def(), "compare_type", 0, &def_compare_type, ET_ENUM, 0x0, sizeof(int), -1, 0xe4, -1, -1, 0, ME_INT, (void *)enum_compare_type };
evalue_def_t cmp_e::evd_signal_type = { &cmp_e::evd_compare_type, "signal_type", 0, &def_signal_type, ET_ENUM, 0x0, sizeof(int), -1, 0xe8, -1, -1, 0, ME_INT, (void *)enum_signal_type };
evalue_def_t cmp_e::evd_default_A = { &cmp_e::evd_signal_type, "default_A", 0, &def_default_A, ET_INT, 0x0, sizeof(int), -1, 0xec, -1, -1, 0, ME_INT, 0 };
evalue_def_t cmp_e::evd_default_B = { &cmp_e::evd_default_A, "default_B", 0, &def_default_B, ET_INT, 0x0, sizeof(int), -1, 0xf0, -1, -1, 0, ME_INT, 0 };
