// Property records of stairs_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class stairs_e : public class_145ea0 { public: static evalue_def_t evd_outside_lit; };

static const bool def_outside_lit = true;

evalue_def_t stairs_e::evd_outside_lit = { class_145ea0::last_evalue_def(), "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
