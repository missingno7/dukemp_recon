// Property records of breakable_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class breakable_e : public class_145ea0 { public: static evalue_def_t evd_health; };

static const int def_health = 1;

evalue_def_t breakable_e::evd_health = { class_145ea0::last_evalue_def(), "health", 0, &def_health, ET_INT, 0x0, sizeof(int), -1, 0xb08, -1, -1, 0, ME_INT, 0 };
