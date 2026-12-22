// Property records of class_16f648. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_16f588 { public: static evalue_def_t evd_axis; static evalue_def_t *last_evalue_def() { return &evd_axis; } };
class class_16f648 : public class_16f588 { public: static evalue_def_t evd_waves; };


evalue_def_t class_16f648::evd_waves = { &class_16f588::evd_axis, "waves", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"wave_amplitude wave_frequency wave_length wave_phase axis" };
