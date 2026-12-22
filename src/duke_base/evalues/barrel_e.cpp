// Property records of barrel_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_134af0 { public: static evalue_def_t evd_ambient; static evalue_def_t *last_evalue_def() { return &evd_ambient; } };
class barrel_e : public class_134af0 { public: static evalue_def_t evd_barrel_type; };

static const char *enum_barrel_type[] = { "Normal", (const char *)0, "Exploding", (const char *)1, "Glopp", (const char *)2, "Flaming", (const char *)3, 0 };
static int def_barrel_type = 0;

evalue_def_t barrel_e::evd_barrel_type = { class_134af0::last_evalue_def(), "barrel_type", 0, &def_barrel_type, ET_ENUM, 0x0, sizeof(int), -1, 0xbf8, -1, -1, 0, ME_INT, (void *)enum_barrel_type };
