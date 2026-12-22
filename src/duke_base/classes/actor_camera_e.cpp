// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_camera_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_camera = "actor_camera";

void actor_camera_e::init()
{
	sub_8c2f0();
	object_e::init();
}

void actor_camera_e::vf_95()
{
	class_137000::vf_95();
}

void actor_camera_e::vf_96()
{
	class_137000::vf_96();
	sub_8cc80(field_b34);
}

void actor_camera_e::sub_8cc80(int a1)
{
	sub_8c2f0();
	sub_8d590(a1);
}

int actor_camera_e::sub_8d590(int a1)
{
	int v1 = field_b34;
	sub_8d5c0(v1);
	field_b34 = a1;
	return v1;
}

void actor_camera_e::sub_8d5c0(int a1)
{
	if (field_b34 == a1) {
		field_b34 = 0;
	}
}

inline int get_server(game_module_t *m) { return m->field_8; }
static float camera_direction = -1.0f;

void actor_camera_e::process_input(int a1)
{
	if (a1 >= 0) {
		float dt = sys_get_timedelta((void *)(get_server(game_module) + 0x548));
		vec3_t delta(0.0f, 0.0f, 0.0f);
		delta[0] += inp_impulse_value(0x66, a1);
		delta[0] -= inp_impulse_value(0x65, a1);
		delta[1] += inp_impulse_value(0x6f, a1);
		delta[1] -= inp_impulse_value(0x70, a1);
		delta[2] += inp_impulse_value(0x67, a1);
		delta[2] -= inp_impulse_value(0x68, a1);
		delta *= camera_direction * dt;
		mass.axial.matrix.mult_vector(&delta);
		mass.r_position += delta;
		vec3_t turn(inp_impulse_value(0xcc, a1) - inp_impulse_value(0xcb, a1), inp_impulse_value(0xc9, a1) - inp_impulse_value(0xca, a1), 0.0f);
		mass.c_rotation += turn;
		set_transforms_dirty();
	}
}
