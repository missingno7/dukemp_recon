// Property records of player_take_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class player_take_e : public object_e { public: static evalue_def_t evd_take; };

static const char *enum_take[] = { "Weapons & Ammo", (const char *)0, 0 };
static int def_take = 3;

evalue_def_t player_take_e::evd_take = { object_e::last_evalue_def(), "take", 0, &def_take, ET_ENUM, 0x0, sizeof(int), -1, 0xa14, -1, -1, 0, ME_INT, (void *)enum_take };
