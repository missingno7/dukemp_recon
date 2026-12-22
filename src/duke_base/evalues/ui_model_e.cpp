// Property records of ui_model_e. Generated from the original by tools/evgen.py; default names (def_*, enum_*) are ours.
#include "entity/evalue.h"
#include "p3math.h"
class ui_view_e { public: static evalue_def_t evd_tab; static evalue_def_t *last_evalue_def() { return &evd_tab; } };
class ui_model_e : public ui_view_e { public: static evalue_def_t evd_rotation, evd_scale, evd_position, evd_parent_position, evd_parent_rotation, evd_shader, evd_model; };

static vec3_t def_scale(1.0f, 1.0f, 1.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t ui_model_e::evd_rotation = { ui_view_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, 0x28c, -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_scale = { &ui_model_e::evd_rotation, "scale", 0, &def_scale, ET_POINT, 0x1, sizeof(vec3_t), -1, 0x298, -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_position = { &ui_model_e::evd_scale, "position", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, 0x280, -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_parent_position = { &ui_model_e::evd_position, "parent_position", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, 0x268, -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_parent_rotation = { &ui_model_e::evd_parent_position, "parent_rotation", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, 0x274, -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_shader = { &ui_model_e::evd_parent_rotation, "shader", 0, "", ET_STRING, 0x0, 64, -1, 0x228, -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_model_e::evd_model = { &ui_model_e::evd_shader, "model", 0, "", ET_STRING, 0x0, 64, -1, 0x1e8, -1, -1, 0, ME_STRING, 0 };
