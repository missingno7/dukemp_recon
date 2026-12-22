// Property records of command_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class command_e : public object_e { public: static evalue_def_t evd_command; };


evalue_def_t command_e::evd_command = { object_e::last_evalue_def(), "command", 0, "", ET_STRING, 0x0, 4, -1, 0xa14, -1, -1, 0, ME_DSTRING, 0 };
