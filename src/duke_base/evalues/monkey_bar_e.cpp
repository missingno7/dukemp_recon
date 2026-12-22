// Property records of monkey_bar_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class monkey_bar_e : public object_e { public: static evalue_def_t evd_bar_curve, evd_bar_end; };

static vec3_t def_bar_end(0.0f, 0.0f, 0.0f);
static vec3_t def_bar_curve(0.0f, 0.0f, 0.0f);

evalue_def_t monkey_bar_e::evd_bar_curve = { object_e::last_evalue_def(), "bar_curve", 0, &def_bar_curve, ET_POINT, 0x820, sizeof(vec3_t), -1, 0xa20, -1, -1, 0, ME_POINT, 0 };
evalue_def_t monkey_bar_e::evd_bar_end = { &monkey_bar_e::evd_bar_curve, "bar_end", 0, &def_bar_end, ET_POINT, 0x880, sizeof(vec3_t), -1, 0xa14, -1, -1, 0, ME_POINT, 0 };
