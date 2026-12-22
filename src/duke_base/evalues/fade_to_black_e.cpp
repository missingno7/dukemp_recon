// Property records of fade_to_black_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class fade_to_black_e : public object_e { public: static evalue_def_t evd_fadetime, evd_fadetype; };

static const int def_fadetype = 0;
static const char *enum_fadetype[] = { "Fade In", (const char *)0, "Fade Out", (const char *)1, 0 };
static float def_fadetime = 1.0f;

evalue_def_t fade_to_black_e::evd_fadetime = { object_e::last_evalue_def(), "fadetime", 0, &def_fadetime, ET_REAL, 0x0, 4, -1, 0xa14, -1, -1, 0, ME_REAL, 0 };
evalue_def_t fade_to_black_e::evd_fadetype = { &fade_to_black_e::evd_fadetime, "fadetype", 0, &def_fadetype, ET_ENUM, 0x0, sizeof(int), -1, 0xa1c, -1, -1, 0, ME_INT, (void *)enum_fadetype };
