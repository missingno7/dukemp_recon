// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/roach_pod_e.h"
#include "game/gen/game_module_t.h"

const char *classname_roach_pod = "roach_pod";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t roach_pod_e::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

roach_pod_e::roach_pod_e()
{
	type_user |= 0x10000000;
	field_b00.assign(PA_input);
	field_b00.set_type(PT_logical);
	regp(&field_b00, "hatch");
	field_b68.assign(PA_output);
	field_b68.set_type(PT_logical);
	regp(&field_b68, "hatched");
	field_bd0.assign(PA_output);
	field_bd0.set_type(PT_logical);
	regp(&field_bd0, "gibbed");
	field_c40 = 0;
	field_c3c = 0;
	mass.physics = 1;
	field_c48 = false;
	field_c4c = 25.0f;
	field_c50 = -1;
	field_c54 = 0;
	vf_98(vec3_t(15.0f, 23.5f, 15.0f));
	field_c38 = 0.0f;
	field_c44 = 0;
	field_c58 = -1;
	s_role = NET_authority;
	c_role = NET_simulated;
}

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
