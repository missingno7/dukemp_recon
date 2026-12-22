// Property records of babe_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class babe_e : public actor_model_e { public: static evalue_def_t evd_rotation, evd_model, evd_skin; };

static const char *enum_model[] = { "short hair w/dress", (const char *)0, "long hair w/skirt", (const char *)1, "short hair w/pants", (const char *)2, "no hair w/pants", (const char *)3, 0 };
static const char *enum_skin[] = { "blonde hair", (const char *)0, "dark hair", (const char *)1, "black hair", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_model = 0;
static int def_skin = 0;

evalue_def_t babe_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t babe_e::evd_model = { &babe_e::evd_rotation, "model", 0, &def_model, ET_ENUM, 0x0, sizeof(int), -1, 0xda0, -1, -1, 0, ME_INT, (void *)enum_model };
evalue_def_t babe_e::evd_skin = { &babe_e::evd_model, "skin", 0, &def_skin, ET_ENUM, 0x0, sizeof(int), -1, 0xda4, -1, -1, 0, ME_INT, (void *)enum_skin };
