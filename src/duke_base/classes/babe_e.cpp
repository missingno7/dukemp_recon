// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/babe_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_babe = "babe";

static const char *enum_model[] = { "short hair w/dress", (const char *)0, "long hair w/skirt", (const char *)1, "short hair w/pants", (const char *)2, "no hair w/pants", (const char *)3, 0 };
static const char *enum_skin[] = { "blonde hair", (const char *)0, "dark hair", (const char *)1, "black hair", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_model = 0;
static int def_skin = 0;

evalue_def_t babe_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t babe_e::evd_model = { &babe_e::evd_rotation, "model", 0, &def_model, ET_ENUM, 0x0, sizeof(int), -1, offsetof(babe_e, model), -1, -1, 0, ME_INT, (void *)enum_model };
evalue_def_t babe_e::evd_skin = { &babe_e::evd_model, "skin", 0, &def_skin, ET_ENUM, 0x0, sizeof(int), -1, offsetof(babe_e, skin), -1, -1, 0, ME_INT, (void *)enum_skin };

babe_e::~babe_e()
{
}

void babe_e::destroy()
{
	activated_item_e::destroy();
	if (field_e14) {
		snd_delete(field_e14);
	}
	if (field_e18) {
		snd_delete(field_e18);
	}
	skmod_unload_animation(field_e1c);
	skmod_unload_animation(field_e20);
	skmod_unload_animation(field_e2c);
	skmod_unload_animation(field_e24);
	skmod_unload_animation(field_e28);
	skmod_unload_animation(field_e34);
	skmod_unload_animation(field_e38);
	if (field_e3c) {
		skmod_free(field_e3c);
	}
	ci_dec_refs(field_e4c);
	field_e4c = 0;
	if (field_e58) {
		snd_delete(field_e58);
	}
	field_e58 = 0;
}

void babe_e::store_user_state(void *a1)
{
	int v1 = 1;
	activated_item_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_d5c, 1);
	vfs_write(a1, &field_e10, 4);
}
