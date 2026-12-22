// Property records of cvar_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class cvar_e : public object_e { public: static evalue_def_t evd_cvar; };


evalue_def_t cvar_e::evd_cvar = { object_e::last_evalue_def(), "cvar", 0, "", ET_STRING, 0x0, 4, -1, 0xa14, -1, -1, 0, ME_DSTRING, 0 };
