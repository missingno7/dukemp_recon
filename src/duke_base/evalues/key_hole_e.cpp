// Property records of key_hole_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class activated_item_e { public: static evalue_def_t evd_activate_animation; static evalue_def_t *last_evalue_def() { return &evd_activate_animation; } };
class key_hole_e : public activated_item_e { public: static evalue_def_t evd_key_type, evd_bombs_required; };

static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static int def_bombs_required = 1;
static int def_key_type = 0;

evalue_def_t key_hole_e::evd_key_type = { activated_item_e::last_evalue_def(), "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, 0xda0, -1, -1, 0, ME_INT, (void *)enum_key_type };
evalue_def_t key_hole_e::evd_bombs_required = { &key_hole_e::evd_key_type, "bombs_required", 0, &def_bombs_required, ET_INT, 0x0, sizeof(int), -1, 0xda4, -1, -1, 0, ME_INT, 0 };
