// Property records of spawner_entity_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class spawner_entity_e : public object_e { public: static evalue_def_t evd_spawn_dir, evd_spawn_dest, evd_spawn_type, evd_spawn_speed, evd_spawn_on_start, evd_teleport, evd_spawnscript, evd_monst_spawnscr; };

static const float def_spawn_speed = 300.0f;
static const bool def_spawn_on_start = false;
static const int def_spawn_type = 0;
static const bool def_teleport = false;
static const char *enum_spawn_type[] = { "Snap Launch", (const char *)0, "Artillery", (const char *)1, "Linear", (const char *)2, "Spray (multiple)", (const char *)3, 0 };
static vec3_t def_spawn_dir(0.0f, 0.0f, 0.0f);
static vec3_t def_spawn_dest(0.0f, 0.0f, 0.0f);

evalue_def_t spawner_entity_e::evd_spawn_dir = { object_e::last_evalue_def(), "spawn_dir", 0, &def_spawn_dir, ET_POINT, 0x20, sizeof(vec3_t), -1, 0xa24, -1, -1, 0, ME_POINT, 0 };
evalue_def_t spawner_entity_e::evd_spawn_dest = { &spawner_entity_e::evd_spawn_dir, "spawn_dest", 0, &def_spawn_dest, ET_POINT, 0x80, sizeof(vec3_t), -1, 0xa30, -1, -1, 0, ME_POINT, 0 };
evalue_def_t spawner_entity_e::evd_spawn_type = { &spawner_entity_e::evd_spawn_dest, "spawn_type", 0, &def_spawn_type, ET_ENUM, 0x0, sizeof(int), -1, 0xa3c, -1, -1, 0, ME_INT, (void *)enum_spawn_type };
evalue_def_t spawner_entity_e::evd_spawn_speed = { &spawner_entity_e::evd_spawn_type, "spawn_speed", 0, &def_spawn_speed, ET_REAL, 0x0, 4, -1, 0xa40, -1, -1, 0, ME_REAL, 0 };
evalue_def_t spawner_entity_e::evd_spawn_on_start = { &spawner_entity_e::evd_spawn_speed, "spawn_on_start", 0, &def_spawn_on_start, ET_BOOL, 0x0, 1, -1, 0xa44, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t spawner_entity_e::evd_teleport = { &spawner_entity_e::evd_spawn_on_start, "teleport", 0, &def_teleport, ET_BOOL, 0x0, 1, -1, 0xa45, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t spawner_entity_e::evd_spawnscript = { &spawner_entity_e::evd_teleport, "spawnscript", 0, "", ET_FILE, 0x2, 64, 1, 0xa14, -1, 0xa18, 0, ME_STRING, (void *)".sc|/scripts/" };
evalue_def_t spawner_entity_e::evd_monst_spawnscr = { &spawner_entity_e::evd_spawnscript, "monst_spawnscr", 0, "", ET_FILE, 0x2, 64, 1, 0xa1c, -1, 0xa20, 0, ME_STRING, (void *)".sc|/scripts/" };
