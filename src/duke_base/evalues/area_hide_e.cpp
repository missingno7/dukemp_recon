// Property records of area_hide_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_hide_e : public class_1379c8 { public: static evalue_def_t evd_hide_type; };

static const int def_hide_type = 0;
static const char *enum_hide_type[] = { "When crouched", (const char *)0, "When still", (const char *)1, "Always", (const char *)2, 0 };

evalue_def_t area_hide_e::evd_hide_type = { class_1379c8::last_evalue_def(), "hide_type", 0, &def_hide_type, ET_ENUM, 0x0, sizeof(int), -1, 0xaf4, -1, -1, 0, ME_INT, (void *)enum_hide_type };
