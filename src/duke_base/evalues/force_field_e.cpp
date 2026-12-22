// Property records of force_field_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class class_145ea0 { public: static evalue_def_t evd_outside_lit; static evalue_def_t *last_evalue_def() { return &evd_outside_lit; } };
class force_field_e : public class_145ea0 { public: static evalue_def_t evd_rotation, evd_key_type, evd_start_active, evd_visible, evd_projection, evd_generator; };

static const bool def_start_active = true;
static const bool def_visible = true;
static const bool def_projection = true;
static const bool def_generator = true;
static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_key_type = 0;

evalue_def_t force_field_e::evd_rotation = { class_145ea0::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t force_field_e::evd_key_type = { &force_field_e::evd_rotation, "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, 0xcc0, -1, -1, 0, ME_INT, (void *)enum_key_type };
evalue_def_t force_field_e::evd_start_active = { &force_field_e::evd_key_type, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, 0xb70, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_visible = { &force_field_e::evd_start_active, "visible", 0, &def_visible, ET_BOOL, 0x0, 1, -1, 0xb71, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_projection = { &force_field_e::evd_visible, "projection", 0, &def_projection, ET_BOOL, 0x0, 1, -1, 0xb72, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_generator = { &force_field_e::evd_projection, "generator", 0, &def_generator, ET_BOOL, 0x0, 1, -1, 0xb73, -1, -1, 0, ME_BOOL, 0 };
