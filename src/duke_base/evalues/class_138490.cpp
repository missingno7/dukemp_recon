// Property records of class_138490. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
class class_1379c8 { public: static evalue_def_t evd_area_start_active; static evalue_def_t *last_evalue_def() { return &evd_area_start_active; } };
class class_138490 : public class_1379c8 { public: static evalue_def_t evd_camera_trans; };

static const char *enum_camera_trans[] = { "Normal", (const char *)0, "Instant", (const char *)1, 0 };
static int def_camera_trans = 0;

evalue_def_t class_138490::evd_camera_trans = { class_1379c8::last_evalue_def(), "camera_trans", 0, &def_camera_trans, ET_ENUM, 0x0, sizeof(int), -1, 0xaf4, -1, -1, 0, ME_INT, (void *)enum_camera_trans };
