// Property records of area_waypoint_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class area_waypoint_e : public class_1379c8 { public: static evalue_def_t evd_rotation; };

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t area_waypoint_e::evd_rotation = { class_1379c8::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
