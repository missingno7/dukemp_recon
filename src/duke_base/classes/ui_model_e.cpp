// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_model_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_scale(1.0f, 1.0f, 1.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t ui_model_e::evd_rotation = { ui_view_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_scale = { &ui_model_e::evd_rotation, "scale", 0, &def_scale, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_position = { &ui_model_e::evd_scale, "position", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, position), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_parent_position = { &ui_model_e::evd_position, "parent_position", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, parent_position), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_parent_rotation = { &ui_model_e::evd_parent_position, "parent_rotation", 0, &def_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, parent_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_shader = { &ui_model_e::evd_parent_rotation, "shader", 0, "", ET_STRING, 0x0, 64, -1, offsetof(ui_model_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_model_e::evd_model = { &ui_model_e::evd_shader, "model", 0, "", ET_STRING, 0x0, 64, -1, offsetof(ui_model_e, model), -1, -1, 0, ME_STRING, 0 };

ui_model_e::~ui_model_e()
{
}

void ui_model_e::destroy()
{
	entity_t::destroy();
	skmod_free(field_1e4);
	field_1e4 = 0;
}
