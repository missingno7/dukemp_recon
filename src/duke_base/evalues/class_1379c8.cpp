// Property records of class_1379c8. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class area_e { public: P3SHARED static evalue_def_t evd_resource; static evalue_def_t *last_evalue_def() { return &evd_resource; } };
class class_1379c8 : public area_e { public: static evalue_def_t evd_area_start_active; };

static bool def_area_start_active = true;

evalue_def_t class_1379c8::evd_area_start_active = { area_e::last_evalue_def(), "area_start_active", 0, &def_area_start_active, ET_BOOL, 0x0, 1, -1, 0xa88, -1, -1, 0, ME_BOOL, 0 };
