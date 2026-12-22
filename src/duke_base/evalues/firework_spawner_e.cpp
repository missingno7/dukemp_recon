// Property records of firework_spawner_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class spawner_entity_e { public: static evalue_def_t evd_monst_spawnscr; static evalue_def_t *last_evalue_def() { return &evd_monst_spawnscr; } };
class firework_spawner_e : public spawner_entity_e { public: static evalue_def_t evd_speed, evd_order; };

static float def_speed = 1.0f;

evalue_def_t firework_spawner_e::evd_speed = { spawner_entity_e::last_evalue_def(), "speed", 0, &def_speed, ET_REAL, 0x0, 4, -1, 0xaf8, -1, -1, 0, ME_REAL, 0 };
evalue_def_t firework_spawner_e::evd_order = { &firework_spawner_e::evd_speed, "order", 0, "", ET_STRING, 0x0, 5, -1, 0xafc, -1, -1, 0, ME_STRING, 0 };
