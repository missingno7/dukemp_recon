// Property records of class_134af0. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class class_134af0 : public actor_model_e { public: static evalue_def_t evd_contents, evd_rotation, evd_scheme_type, evd_ambient; };

extern const char **denum_contents(void *);
static const char *enum_scheme_type[] = { "Map Default", (const char *)0, "01:Towering Terror", (const char *)1, "02:Chinatown Chiller", (const char *)2, "03:Metro Madness", (const char *)3, "04:Unholy Underworld", (const char *)4, "05:Fearsome Factory", (const char *)5, "06:Shipping Strain", (const char *)6, "07:Deviant Drilling", (const char *)7, "08:Orbital Oblivion", (const char *)8, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_contents = 0;
static int def_scheme_type = 0;
static bool def_ambient = false;

evalue_def_t class_134af0::evd_contents = { actor_model_e::last_evalue_def(), "contents", 0, &def_contents, ET_DENUM, 0x2, 4, 1, 0xb7c, -1, 0xb80, 0, ME_INT, (void *)denum_contents };
evalue_def_t class_134af0::evd_rotation = { &class_134af0::evd_contents, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_134af0::evd_scheme_type = { &class_134af0::evd_rotation, "scheme_type", 0, &def_scheme_type, ET_ENUM, 0x0, sizeof(int), -1, 0xb84, -1, -1, 0, ME_INT, (void *)enum_scheme_type };
evalue_def_t class_134af0::evd_ambient = { &class_134af0::evd_scheme_type, "ambient", 0, &def_ambient, ET_BOOL, 0x0, 1, -1, 0xb88, -1, -1, 0, ME_BOOL, 0 };
