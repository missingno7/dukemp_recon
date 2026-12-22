// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/model_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_model = "model";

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

evalue_def_t model_e::evd_model_path = { &object_e::evd_useable, "model_path", 0, "", ET_SKMOD, 0x0, 64, -1, offsetof(model_e, model_path), -1, -1, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_skin_path = { &model_e::evd_model_path, "skin_path", 0, "", ET_SKIN, 0x2, 64, 1, 0xab4, -1, 0xab8, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_skin_part = { &model_e::evd_skin_path, "skin_part", 0, "", ET_STRING, 0x2, 32, 1, 0xabc, -1, 0xac0, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_alt_skin_path = { &model_e::evd_skin_part, "alt_skin_path", 0, "", ET_SKIN, 0x2, 64, 1, 0xb14, -1, 0xb18, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_alt_skin_part = { &model_e::evd_alt_skin_path, "alt_skin_part", 0, "", ET_STRING, 0x2, 32, 1, 0xb1c, -1, 0xb20, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_model_scale = { &model_e::evd_alt_skin_part, "model_scale", 0, &def_model_scale, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(model_e, model_scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_model_color = { &model_e::evd_model_scale, "model_color", 0, &def_model_color, ET_COLOR, 0x0, 16, -1, offsetof(model_e, model_color), -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_rotation = { &model_e::evd_model_color, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t model_e::evd_animation = { &model_e::evd_rotation, "animation", 0, "", ET_SKMOD, 0x2, 64, 1, 0xb00, -1, 0xb04, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_anim_looped = { &model_e::evd_animation, "anim_looped", 0, &def_anim_looped, ET_BOOL, 0x0, 1, -1, offsetof(model_e, anim_looped), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_animated = { &model_e::evd_anim_looped, "start_animated", 0, &def_start_animated, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_animated), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_visible = { &model_e::evd_start_animated, "start_visible", 0, &def_start_visible, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_visible), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_hide_parts = { &model_e::evd_start_visible, "start_hide_parts", 0, &def_start_hide_parts, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_hide_parts), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_start_alt_skins = { &model_e::evd_start_hide_parts, "start_alt_skins", 0, &def_start_alt_skins, ET_BOOL, 0x0, 1, -1, offsetof(model_e, start_alt_skins), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_collision = { &model_e::evd_start_alt_skins, "collision", 0, &def_collision, ET_BOOL, 0x0, 1, -1, offsetof(model_e, collision), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_drop = { &model_e::evd_collision, "drop", 0, &def_drop, ET_BOOL, 0x0, 1, -1, offsetof(model_e, drop_), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t model_e::evd_max_lights = { &model_e::evd_drop, "max_lights", 0, &def_max_lights, ET_INT, 0x0, sizeof(int), -1, offsetof(model_e, max_lights), -1, -1, 0, ME_INT, 0 };
evalue_def_t model_e::evd_vis_radius = { &model_e::evd_max_lights, "vis_radius", 0, &def_vis_radius, ET_REAL, 0x0, 4, -1, offsetof(model_e, vis_radius), -1, -1, 0, ME_REAL, 0 };
evalue_def_t model_e::evd_att_bone_prnt = { &model_e::evd_vis_radius, "att_bone_prnt", 0, "", ET_STRING, 0x2, 32, 1, 0xac4, -1, 0xac8, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_bone_chld = { &model_e::evd_att_bone_prnt, "att_bone_chld", 0, "", ET_STRING, 0x2, 32, 1, 0xacc, -1, 0xad0, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_model = { &model_e::evd_att_bone_chld, "att_model", 0, "", ET_SKMOD, 0x2, 64, 1, 0xad4, -1, 0xad8, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_att_skin = { &model_e::evd_att_model, "att_skin", 0, "", ET_SKIN, 0x2, 64, 1, 0xadc, -1, 0xae0, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_hide_parts = { &model_e::evd_att_skin, "hide_parts", 0, "", ET_STRING, 0x2, 64, 1, 0xb0c, -1, 0xb10, 0, ME_STRING, 0 };
evalue_def_t model_e::evd_attach = { &model_e::evd_hide_parts, "attach", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"att_bone_prnt att_bone_chld att_model att_skin" };
evalue_def_t model_e::evd_skins = { &model_e::evd_attach, "skins", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"skin_path skin_part" };
evalue_def_t model_e::evd_alt_skins = { &model_e::evd_skins, "alt_skins", 0, 0, ET_STRUCT, 0x0, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"alt_skin_path alt_skin_part" };

model_e::~model_e()
{
}

void model_e::draw(const vec3_t &a1)
{
	if (visible.value || field_d48) {
		actor_model_e::draw(a1);
	}
	if (model_inst) {
		skmod_set_model_enabled(model_inst, ((unsigned int)field_d54 > 0));
	}
}

void model_e::store_user_state(void *a1)
{
	int v1 = 1;
	actor_model_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &animate.value, 4);
	vfs_write(a1, &visible.value, 4);
	vfs_write(a1, &hide_parts_pin.value, 4);
	vfs_write(a1, &alt_skins.value, 4);
	vfs_write(a1, &scale.value, 4);
}

void model_e::restore_user_state(void *a1)
{
	actor_model_e::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &animate.value, 4);
	vfs_read(a1, &visible.value, 4);
	vfs_read(a1, &hide_parts_pin.value, 4);
	vfs_read(a1, &alt_skins.value, 4);
	vfs_read(a1, &scale.value, 4);
	hide_parts_pin.changed = 1;
	alt_skins.changed = 1;
	scale.changed = 1;
}
