// Property records of launcher_entity_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class launcher_entity_e : public object_e { public: static evalue_def_t evd_position, evd_rotation, evd_launch_list, evd_all_at_once; };

static const bool def_all_at_once = false;
static vec3_t def_position(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t launcher_entity_e::evd_position = { object_e::last_evalue_def(), "position", 0, &def_position, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x18c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t launcher_entity_e::evd_rotation = { &launcher_entity_e::evd_position, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t launcher_entity_e::evd_launch_list = { &launcher_entity_e::evd_rotation, "launch_list", 0, "", ET_STRING, 0x2, 4, 1, 0xa14, -1, 0xa18, 0, ME_DSTRING, 0 };
evalue_def_t launcher_entity_e::evd_all_at_once = { &launcher_entity_e::evd_launch_list, "all_at_once", 0, &def_all_at_once, ET_BOOL, 0x0, 1, -1, 0xa1c, -1, -1, 0, ME_BOOL, 0 };
