// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/ui_model_e.h"
#include "p3/p3_math.h"
#include "p3/if_rend.h"
#include "game/api.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static vec3_t def_parent_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_scale(1.0f, 1.0f, 1.0f);

evalue_def_t ui_model_e::evd_rotation = { ui_view_e::last_evalue_def(), "rotation", 0, &def_parent_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_scale = { &ui_model_e::evd_rotation, "scale", 0, &def_scale, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_position = { &ui_model_e::evd_scale, "position", 0, &def_parent_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, position), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_parent_position = { &ui_model_e::evd_position, "parent_position", 0, &def_parent_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, parent_position), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_parent_rotation = { &ui_model_e::evd_parent_position, "parent_rotation", 0, &def_parent_rotation, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(ui_model_e, parent_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t ui_model_e::evd_shader = { &ui_model_e::evd_parent_rotation, "shader", 0, "", ET_STRING, 0x0, 64, -1, offsetof(ui_model_e, shader), -1, -1, 0, ME_STRING, 0 };
evalue_def_t ui_model_e::evd_model = { &ui_model_e::evd_shader, "model", 0, "", ET_STRING, 0x0, 64, -1, offsetof(ui_model_e, model), -1, -1, 0, ME_STRING, 0 };

ui_model_e::ui_model_e()
{
	field_1e4 = 0;
	model[0] = 0;
	shader[0] = 0;
	position = def_parent_rotation;
	rotation = def_parent_rotation;
	parent_position = def_parent_rotation;
	parent_rotation = def_parent_rotation;
	scale = def_scale;
}

ui_model_e::~ui_model_e()
{
}

void ui_model_e::init()
{
	ui_view_e::init();
	field_1e4 = skmod_alloc(model, 0, 0);
	if (field_1e4) {
		for (int i = 0; i < skmod_get_part_count(field_1e4); i++) {
			skmod_set_shader_by_name(field_1e4, shader, i);
		}
	}
}

void ui_model_e::destroy()
{
	entity_t::destroy();
	skmod_free(field_1e4);
	field_1e4 = 0;
}

void ui_model_e::vf_70()
{
	float near_clip, far_clip, fov;

	rend_projection_get(&near_clip, &far_clip, &fov);
	rend_projection_change(near_clip, far_clip, 90.0f);
	if (is_visible() && field_1e4) {
		axial_t axial;
		axial.unify();
		axial.translate(parent_position);
		axial.rotate(parent_rotation);
		axial.translate(position);
		axial.rotate(rotation);
		axial.scale(scale);
		rend_push_mult(&axial.matrix, &axial.inverse);
		skmod_draw(field_1e4);
		rend_pop();
	}
}
