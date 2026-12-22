// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/decal_pmd_e.h"
#include "p3/if_pmd.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const bool def_clip2plane = false;
static vec3_t def_model_rotation(0.0f, 0.0f, 0.0f);
static vec3_t def_model_scale(1.0f, 1.0f, 1.0f);
static vec3_t def_dimensions(2.0f, 2.0f, 2.0f);

evalue_def_t decal_pmd_e::evd_dimensions = { &object_e::evd_useable, "dimensions", 0, &def_dimensions, ET_POINT, 0x0, sizeof(vec3_t), -1, 0x2b8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_model_name = { &decal_pmd_e::evd_dimensions, "model_name", 0, "", ET_PMD, 0x0, 64, -1, offsetof(decal_pmd_e, model_name), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_model_skins = { &decal_pmd_e::evd_model_name, "model_skins", 0, "", ET_SKIN, 0x400, 64, 16, 0xa9c, -1, 0x12b8, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_model_rotation = { &decal_pmd_e::evd_model_skins, "model_rotation", 0, &def_model_rotation, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(decal_pmd_e, model_rotation), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_model_scale = { &decal_pmd_e::evd_model_rotation, "model_scale", 0, &def_model_scale, ET_POINT, 0x0, sizeof(vec3_t), -1, offsetof(decal_pmd_e, model_scale), -1, -1, 0, ME_POINT, 0 };
evalue_def_t decal_pmd_e::evd_play_animation = { &decal_pmd_e::evd_model_scale, "play_animation", 0, "", ET_STRING, 0x0, 1024, -1, offsetof(decal_pmd_e, play_animation), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_rand_rotation = { &decal_pmd_e::evd_play_animation, "rand_rotation", 0, "", ET_STRING, 0x0, 3, -1, offsetof(decal_pmd_e, rand_rotation), -1, -1, 0, ME_STRING, 0 };
evalue_def_t decal_pmd_e::evd_clip2plane = { &decal_pmd_e::evd_rand_rotation, "clip2plane", 0, &def_clip2plane, ET_BOOL, 0x0, 1, -1, offsetof(decal_pmd_e, clip2plane), -1, -1, 0, ME_BOOL, 0 };

void decal_pmd_e::handler()
{
	decal_e::handler();
	if (field_12e4) {
		pmd_update_time(field_12e4, server->loc_tdelta);
	}
}
