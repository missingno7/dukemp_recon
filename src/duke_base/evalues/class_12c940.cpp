// Property records of class_12c940. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_12b838 { public: static evalue_def_t evd_path_point; static evalue_def_t *last_evalue_def() { return &evd_path_point; } };
class class_12c940 : public class_12b838 { public: static evalue_def_t evd_morph_target_level; };

static int def_morph_target_level = 1;

evalue_def_t class_12c940::evd_morph_target_level = { class_12b838::last_evalue_def(), "morph_target_level", 0, &def_morph_target_level, ET_INT, 0x0, sizeof(int), -1, 0xeec, -1, -1, 0, ME_INT, 0 };
