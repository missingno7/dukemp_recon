// Property records of crate_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_134af0 { public: static evalue_def_t evd_ambient; static evalue_def_t *last_evalue_def() { return &evd_ambient; } };
class crate_e : public class_134af0 { public: static evalue_def_t evd_crate_type; };

static const char *enum_crate_type[] = { "Normal", (const char *)0, "Exploding", (const char *)1, "Glopp", (const char *)2, 0 };
static int def_crate_type = 0;

evalue_def_t crate_e::evd_crate_type = { class_134af0::last_evalue_def(), "crate_type", 0, &def_crate_type, ET_ENUM, 0x0, sizeof(int), -1, 0xbf8, -1, -1, 0, ME_INT, (void *)enum_crate_type };
