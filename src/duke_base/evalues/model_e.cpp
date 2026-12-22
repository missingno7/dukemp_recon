// Property records of model_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class object_e { public: P3SHARED static evalue_def_t evd_useable; static evalue_def_t *last_evalue_def() { return &evd_useable; } };
class model_e : public object_e { public: static evalue_def_t evd_model_path, evd_skin_path, evd_skin_part, evd_alt_skin_path, evd_alt_skin_part, evd_model_scale, evd_model_color, evd_rotation, evd_animation, evd_anim_looped, evd_start_animated, evd_start_visible, evd_start_hide_parts, evd_start_alt_skins, evd_collision, evd_drop, evd_max_lights, evd_vis_radius, evd_att_bone_prnt, evd_att_bone_chld, evd_att_model, evd_att_skin, evd_hide_parts, evd_attach, evd_skins, evd_alt_skins; };

static const bool def_collision = false;
static const bool def_drop = false;
static const bool def_start_animated = true;
static const bool def_start_visible = true;
static const bool def_start_hide_parts = true;
static const bool def_start_alt_skins = false;
static const bool def_anim_looped = true;
static const int def_max_lights = -1;
static const float def_vis_radius = -1.0f;
static vec3_t def_model_scale(1.0f, 1.0f, 1.0f);
static vec4_t def_model_color(255.0f, 255.0f, 255.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t model_e::evd_model_path = { object_e::last_evalue_def(), "model_path", 0, "", ET_SKMOD, 0x0, 64, -1, 0xa68, -1, -1, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_skin_path = { &model_e::evd_model_path, "skin_path", 0, "", ET_SKIN, 0x2, 64, 1, 0xab4, -1, 0xab8, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_skin_part = { &model_e::evd_skin_path, "skin_part", 0, "", ET_STRING, 0x2, 32, 1, 0xabc, -1, 0xac0, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_alt_skin_path = { &model_e::evd_skin_part, "alt_skin_path", 0, "", ET_SKIN, 0x2, 64, 1, 0xb14, -1, 0xb18, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_alt_skin_part = { &model_e::evd_alt_skin_path, "alt_skin_part", 0, "", ET_STRING, 0x2, 32, 1, 0xb1c, -1, 0xb20, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_model_scale = { &model_e::evd_alt_skin_part, "model_scale", 0, &def_model_scale, ET_POINT, 0x0, sizeof(vec3_t), -1, 0xaa8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_model_color = { &model_e::evd_model_scale, "model_color", 0, &def_model_color, ET_COLOR, 0x0, 16, -1, 0xb30, -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_rotation = { &model_e::evd_model_color, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_animation = { &model_e::evd_rotation, "animation", 0, "", ET_SKMOD, 0x2, 64, 1, 0xb00, -1, 0xb04, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_anim_looped = { &model_e::evd_animation, "anim_looped", 0, &def_anim_looped, ET_BOOL, 0x0, 1, -1, 0xb28, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_animated = { &model_e::evd_anim_looped, "start_animated", 0, &def_start_animated, ET_BOOL, 0x0, 1, -1, 0xb24, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_visible = { &model_e::evd_start_animated, "start_visible", 0, &def_start_visible, ET_BOOL, 0x0, 1, -1, 0xb25, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_hide_parts = { &model_e::evd_start_visible, "start_hide_parts", 0, &def_start_hide_parts, ET_BOOL, 0x0, 1, -1, 0xb26, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_alt_skins = { &model_e::evd_start_hide_parts, "start_alt_skins", 0, &def_start_alt_skins, ET_BOOL, 0x0, 1, -1, 0xb27, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_collision = { &model_e::evd_start_alt_skins, "collision", 0, &def_collision, ET_BOOL, 0x0, 1, -1, 0xb08, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_drop = { &model_e::evd_collision, "drop", 0, &def_drop, ET_BOOL, 0x0, 1, -1, 0xb09, -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_max_lights = { &model_e::evd_drop, "max_lights", 0, &def_max_lights, ET_INT, 0x0, sizeof(int), -1, 0xb3c, -1, -1, 0, ME_INT, 0 };
evalue_def_t model_e::evd_vis_radius = { &model_e::evd_max_lights, "vis_radius", 0, &def_vis_radius, ET_REAL, 0x0, 4, -1, 0xb2c, -1, -1, 0, ME_REAL, 0 };
evalue_def_t model_e::evd_att_bone_prnt = { &model_e::evd_vis_radius, "att_bone_prnt", 0, "", ET_STRING, 0x2, 32, 1, 0xac4, -1, 0xac8, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_bone_chld = { &model_e::evd_att_bone_prnt, "att_bone_chld", 0, "", ET_STRING, 0x2, 32, 1, 0xacc, -1, 0xad0, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_model = { &model_e::evd_att_bone_chld, "att_model", 0, "", ET_SKMOD, 0x2, 64, 1, 0xad4, -1, 0xad8, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_skin = { &model_e::evd_att_model, "att_skin", 0, "", ET_SKIN, 0x2, 64, 1, 0xadc, -1, 0xae0, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_hide_parts = { &model_e::evd_att_skin, "hide_parts", 0, "", ET_STRING, 0x2, 64, 1, 0xb0c, -1, 0xb10, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_attach = { &model_e::evd_hide_parts, "attach", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"att_bone_prnt att_bone_chld att_model att_skin" };
evalue_def_t model_e::evd_skins = { &model_e::evd_attach, "skins", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"skin_path skin_part" };
evalue_def_t model_e::evd_alt_skins = { &model_e::evd_skins, "alt_skins", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"alt_skin_path alt_skin_part" };
