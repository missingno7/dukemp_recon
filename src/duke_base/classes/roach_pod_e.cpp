// Generated from the original by tools/classgen.py; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/roach_pod_e.h"
#include "game/gen/game_module_t.h"

const char *classname_roach_pod = "roach_pod";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t roach_pod_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

roach_pod_e::~roach_pod_e()
{
}

void roach_pod_e::store_user_state(void *a1)
{
	int v1 = 1;
	actor_model_e::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_c48, 1);
	vfs_write(a1, &field_c4c, 4);
	vfs_write(a1, &field_c50, 4);
}

void roach_pod_e::vf_106(unsigned char a1)
{
	switch (a1) {
	case 1:
		sub_728b0();
		return;
	case 2:
		sub_727e0();
		return;
	default:
		return;
	}
}
