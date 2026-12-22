// Property records of class_178ab0. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class class_178ab0 : public class_145ea0 { public: static evalue_def_t evd_start_point, evd_orientation, evd_rotation, evd_no_push, evd_start_running; };

static const int def_orientation = 0;
static const int def_start_point = 0;
static const bool def_no_push = false;
static const bool def_start_running = true;
static const char *enum_orientation[] = { "ignore", (const char *)0, "use way_rot", (const char *)1, "align to path", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t class_178ab0::evd_start_point = { class_145ea0::last_evalue_def(), "start_point", 0, &def_start_point, ET_INT, 0x0, sizeof(int), -1, 0xb54, -1, -1, 0, ME_INT, 0 };
evalue_def_t class_178ab0::evd_orientation = { &class_178ab0::evd_start_point, "orientation", 0, &def_orientation, ET_ENUM, 0x0, sizeof(int), -1, 0xb6c, -1, -1, 0, ME_INT, (void *)enum_orientation };
evalue_def_t class_178ab0::evd_rotation = { &class_178ab0::evd_orientation, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_178ab0::evd_no_push = { &class_178ab0::evd_rotation, "no_push", 0, &def_no_push, ET_BOOL, 0x0, 1, -1, 0xb50, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_178ab0::evd_start_running = { &class_178ab0::evd_no_push, "start_running", 0, &def_start_running, ET_BOOL, 0x0, 1, -1, 0xb51, -1, -1, 0, ME_BOOL, 0 };
