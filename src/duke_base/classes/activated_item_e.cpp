// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/gen/activated_item_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_activated_item = "activated_item";

static const bool def_activate_once = true;

evalue_def_t activated_item_e::evd_activate_once = { model_e::last_evalue_def(), "activate_once", 0, &def_activate_once, ET_BOOL, 0x0, 1, -1, offsetof(activated_item_e, activate_once), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t activated_item_e::evd_activate_animation = { &activated_item_e::evd_activate_once, "activate_animation", 0, "", ET_SKMOD, 0x0, 64, -1, offsetof(activated_item_e, activate_animation), -1, -1, 0, ME_STRING, 0 };

activated_item_e::activated_item_e()
{
	type_user |= 0x10000;
	field_d5c = false;
	activate_animation[0] = 0;
	field_d58 = 0;
	activate_once = true;
	s_role = NET_authority;
	c_role = NET_simulated;
}

activated_item_e::~activated_item_e()
{
}

void activated_item_e::init()
{
	model_e::init();
	if (activate_animation[0]) {
		field_d58 = skmod_load_animation(activate_animation);
	}
}

void activated_item_e::destroy()
{
	model_e::destroy();
	if (field_d58) {
		skmod_unload_animation(field_d58);
	}
	field_d58 = 0;
}

void activated_item_e::vf_129(entity_t *user)
{
	if (!field_d5c || !activate_once) {
		field_d5c = true;
		if (field_d58) {
			skmod_anim_t *anim = skmod_add_animation(model_inst, field_d58);
			if (anim) {
				skmod_set_anim_parm(model_inst, anim, 3, 1.0f);
			}
			skmod_release_anim(model_inst, anim);
		}
	}
}

void activated_item_e::store_user_state(void *file)
{
	int version = 1;
	model_e::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &field_d5c, 1);
}

void activated_item_e::restore_user_state(void *file)
{
	model_e::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &field_d5c, 1);
	if (field_d5c && field_d58 && model_inst) {
		skmod_anim_t *anim = skmod_add_animation(model_inst, field_d58);
		if (anim) {
			skmod_set_anim_parm(model_inst, anim, 3, 1.0f);
		}
		skmod_release_anim(model_inst, anim);
	}
}

void activated_item_e::draw(const vec3_t &camera)
{
	model_e::draw(camera);
	if (model_enabled && model_inst) {
		skmod_set_model_enabled(model_inst, true);
	}
}
