// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_model_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_actor_model = "actor_model";

static vec3_t def_model_scale(1.0f, 1.0f, 1.0f);

evalue_def_t actor_model_e::evd_model_path = { &object_e::evd_useable, "model_path", 0, "", ET_SKMOD, 0x1, 64, -1, offsetof(actor_model_e, model_path), -1, -1, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_skin_path = { &actor_model_e::evd_model_path, "skin_path", 0, "", ET_SKIN, 0x3, 64, 1, 0xab4, -1, 0xab8, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_skin_part = { &actor_model_e::evd_skin_path, "skin_part", 0, "", ET_STRING, 0x3, 32, 1, 0xabc, -1, 0xac0, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_model_scale = { &actor_model_e::evd_skin_part, "model_scale", 0, &def_model_scale, ET_POINT, 0x1, sizeof(vec3_t), -1, offsetof(actor_model_e, model_scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t actor_model_e::evd_att_bone_prnt = { &actor_model_e::evd_model_scale, "att_bone_prnt", 0, "", ET_STRING, 0x3, 32, 1, 0xac4, -1, 0xac8, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_bone_chld = { &actor_model_e::evd_att_bone_prnt, "att_bone_chld", 0, "", ET_STRING, 0x3, 32, 1, 0xacc, -1, 0xad0, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_model = { &actor_model_e::evd_att_bone_chld, "att_model", 0, "", ET_SKMOD, 0x3, 64, 1, 0xad4, -1, 0xad8, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_att_skin = { &actor_model_e::evd_att_model, "att_skin", 0, "", ET_SKIN, 0x3, 64, 1, 0xadc, -1, 0xae0, 0, ME_STRING, 0 };
evalue_def_t actor_model_e::evd_attach = { &actor_model_e::evd_att_skin, "attach", 0, 0, ET_STRUCT, 0x1, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"att_bone_prnt att_bone_chld att_model att_skin" };
evalue_def_t actor_model_e::evd_skins = { &actor_model_e::evd_attach, "skins", 0, 0, ET_STRUCT, 0x1, 0, -1, 0xffffffff, -1, -1, 0, ME_GROUP, (void *)"skin_path skin_part" };

float actor_model_e::vf_124()
{
	return field_afc;
}

actor_model_e::~actor_model_e()
{
	mem_sys_free(skin_path);
	mem_sys_free(skin_part);
	mem_sys_free(att_bone_prnt);
	mem_sys_free(att_bone_chld);
	mem_sys_free(att_model);
	mem_sys_free(att_skin);
}

void actor_model_e::vf_126()
{
	vf_119();
	if (field_ae4) {
		skmod_free(field_ae4);
	}
	field_ae4 = 0;
}

int actor_model_e::vf_127()
{
	if (owner && 2 & owner->type && owner->type_user & 2) {
		return 1;
	} else {
		return 0;
	}
}

void actor_model_e::update_local_transforms()
{
	class_137000::update_local_transforms();
}

void actor_model_e::init()
{
	object_e::init();
	vf_111();
	vf_112();
}

void actor_model_e::destroy()
{
	vf_126();
	class_137000::destroy();
}

void actor_model_e::edit_destroy()
{
	vf_126();
	entity_base_t::edit_destroy();
}

void actor_model_e::vf_113(const char *a1, int a2, int a3)
{
	vf_126();
	field_af1 = true;
	skmod_model_t *v1 = skmod_alloc(a1, a2, a3);
	field_ae4 = v1;
	if (v1) {
		skmod_set_model_enabled(v1, true);
	}
}

void actor_model_e::vf_116(int a1, const char *a2)
{
	skmod_set_shader_by_name(field_ae4, a2, a1);
}

void actor_model_e::vf_115(const char *a1, const char *a2)
{
	skmod_set_shader_by_part_name(field_ae4, a2, a1);
}

void actor_model_e::c_handler()
{
	class_137000::c_handler();
}

void actor_model_e::vf_96()
{
	class_137000::vf_96();
	if (field_af8) {
		skmod_remove_anim(field_ae4, field_af8);
	}
	field_af8 = 0;
}

void actor_model_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_af0, 1);
	vfs_write(a1, &field_af2, 1);
	vfs_write(a1, &field_af3, 1);
	vfs_write(a1, &field_afc, 4);
}
