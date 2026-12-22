// Property records of area_ladder_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_ladder_e : public class_1379c8 { public: static evalue_def_t evd_type, evd_top_type; };

extern const char **denum_top_type(void *);
static const char *enum_type[] = { "Perpendicular", (const char *)0, "With track", (const char *)1, "Against track", (const char *)2, 0 };
static int def_top_type = 1;
static int def_type = 0;

evalue_def_t area_ladder_e::evd_type = { class_1379c8::last_evalue_def(), "type", 0, &def_type, ET_ENUM, 0x0, sizeof(int), -1, 0xaf4, -1, -1, 0, ME_INT, (void *)enum_type };
evalue_def_t area_ladder_e::evd_top_type = { &area_ladder_e::evd_type, "top_type", 0, &def_top_type, ET_DENUM, 0x0, 4, -1, 0xaf8, -1, -1, 0, ME_INT, (void *)denum_top_type };
