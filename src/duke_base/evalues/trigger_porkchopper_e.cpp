// Property records of trigger_porkchopper_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class entity_t { public: P3SHARED static evalue_def_t evd_run_visible; static evalue_def_t *last_evalue_def() { return &evd_run_visible; } };
class trigger_porkchopper_e : public entity_t { public: static evalue_def_t evd_trigger_type, evd_track_name; };

static const char *enum_trigger_type[] = { "Flyby and attack", (const char *)1, "Rooftop battle", (const char *)2, 0 };
static int def_trigger_type = 1;

evalue_def_t trigger_porkchopper_e::evd_trigger_type = { entity_t::last_evalue_def(), "trigger_type", 0, &def_trigger_type, ET_ENUM, 0x0, sizeof(int), -1, 0xe4, -1, -1, 0, ME_INT, (void *)enum_trigger_type };
evalue_def_t trigger_porkchopper_e::evd_track_name = { &trigger_porkchopper_e::evd_trigger_type, "track_name", 0, "", ET_STRING, 0x0, 1024, -1, 0xe8, -1, -1, 0, ME_STRING, 0 };
