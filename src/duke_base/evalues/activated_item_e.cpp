// Property records of activated_item_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class model_e { public: static evalue_def_t evd_alt_skins; static evalue_def_t *last_evalue_def() { return &evd_alt_skins; } };
class activated_item_e : public model_e { public: static evalue_def_t evd_activate_once, evd_activate_animation; };

static const bool def_activate_once = true;

evalue_def_t activated_item_e::evd_activate_once = { model_e::last_evalue_def(), "activate_once", 0, &def_activate_once, ET_BOOL, 0x0, 1, -1, 0xd9d, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t activated_item_e::evd_activate_animation = { &activated_item_e::evd_activate_once, "activate_animation", 0, "", ET_SKMOD, 0x0, 64, -1, 0xd5d, -1, -1, 0, ME_STRING, 0 };
