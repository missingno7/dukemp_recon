// Property records of skylink_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_14af50 { public: static evalue_def_t evd_position; static evalue_def_t *last_evalue_def() { return &evd_position; } };
class skylink_e : public class_14af50 { public: static evalue_def_t evd_world_name, evd_portal_name, evd_start_active; };

static const bool def_start_active = true;

evalue_def_t skylink_e::evd_world_name = { class_14af50::last_evalue_def(), "world_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xb04, -1, -1, 0, ME_STRING, 0 };
evalue_def_t skylink_e::evd_portal_name = { &skylink_e::evd_world_name, "portal_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xf04, -1, -1, 0, ME_STRING, 0 };
evalue_def_t skylink_e::evd_start_active = { &skylink_e::evd_portal_name, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0x1390, -1, -1, 0, ME_BOOL, 0 };
