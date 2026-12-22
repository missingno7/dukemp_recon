// Property records of class_12b838. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class actor_model_e { public: static evalue_def_t evd_skins; static evalue_def_t *last_evalue_def() { return &evd_skins; } };
class class_12b838 : public actor_model_e { public: static evalue_def_t evd_rotation, evd_always_awake, evd_specify_path, evd_path_type, evd_spawnscript, evd_path_point; };

static const char *enum_path_type[] = { "Stand", (const char *)0, "Bounce", (const char *)1, "Loop", (const char *)2, "Patrol", (const char *)3, "Run Once", (const char *)4, "WarpBegin", (const char *)5, 0 };
static int def_path_type = 3;
static vec3_t def_path_point(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static bool def_always_awake = false;
static bool def_specify_path = false;

evalue_def_t class_12b838::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_12b838::evd_always_awake = { &class_12b838::evd_rotation, "always_awake", 0, &def_always_awake, ET_BOOL, 0x0, 1, -1, 0xbd8, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_specify_path = { &class_12b838::evd_always_awake, "specify_path", 0, &def_specify_path, ET_BOOL, 0x0, 1, -1, 0xbd9, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_path_type = { &class_12b838::evd_specify_path, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, 0xc2c, -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t class_12b838::evd_spawnscript = { &class_12b838::evd_path_type, "spawnscript", 0, "", ET_FILE, 0x2, 64, 1, 0xca0, -1, 0xca4, 0, ME_STRING, (void *)".sc|/scripts/" };
evalue_def_t class_12b838::evd_path_point = { &class_12b838::evd_spawnscript, "path_point", 0, &def_path_point, ET_POINT, 0x82, sizeof(vec3_t), 1, 0xc24, -1, 0xc28, 0, ME_POINT, 0 };
