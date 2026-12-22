// Property records of decal_pmd_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class decal_pmd_e : public object_e { public: static evalue_def_t evd_dimensions, evd_model_name, evd_model_skins, evd_model_rotation, evd_model_scale, evd_play_animation, evd_rand_rotation, evd_clip2plane; };

static const bool def_clip2plane = false;
static vec3_t def_model_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_model_scale(1.0f, 1.0f, 1.0f);
static vec3_t def_dimensions(2.0f, 2.0f, 2.0f);

evalue_def_t decal_pmd_e::evd_dimensions = { object_e::last_evalue_def(), "dimensions", 0, &def_dimensions, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x2b8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_model_name = { &decal_pmd_e::evd_dimensions, "model_name", 0, "", ET_PMD, 0x0, 64, -1, 0xa5c, -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_model_skins = { &decal_pmd_e::evd_model_name, "model_skins", 0, "", ET_SKIN, 0x400, 64, 16, 0xa9c, -1, 0x12b8, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_model_rotation = { &decal_pmd_e::evd_model_skins, "model_rotation", 0, &def_model_rotation, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xe9c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_model_scale = { &decal_pmd_e::evd_model_rotation, "model_scale", 0, &def_model_scale, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xea8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_play_animation = { &decal_pmd_e::evd_model_scale, "play_animation", 0, "", ET_STRING, 0x0, 1024, -1, 0xeb4, -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_rand_rotation = { &decal_pmd_e::evd_play_animation, "rand_rotation", 0, "", ET_STRING, 0x0, 3, -1, 0x12b4, -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_clip2plane = { &decal_pmd_e::evd_rand_rotation, "clip2plane", 0, &def_clip2plane, ET_BOOL, 0x0, 1, -1, 0x12b7, -1, -1, 0, ME_BOOL, 0 };
