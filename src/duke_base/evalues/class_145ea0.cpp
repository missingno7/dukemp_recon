// Property records of class_145ea0. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class world_e { public: P3SHARED static evalue_def_t evd_path; static evalue_def_t *last_evalue_def() { return &evd_path; } };
class class_145ea0 : public world_e { public: static evalue_def_t evd_outside_lit; };

static const bool def_outside_lit = false;

evalue_def_t class_145ea0::evd_outside_lit = { world_e::last_evalue_def(), "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, 0xb04, -1, -1, 0, ME_BOOL, 0 };
