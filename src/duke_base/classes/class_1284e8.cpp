// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_1284e8.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"

class_1284e8::~class_1284e8()
{
}

void class_1284e8::destroy()
{
	if (field_f2c) {
		snd_delete(field_f2c);
		field_f2c = 0;
	}
	if (field_f34) {
		snd_delete(field_f34);
		field_f34 = 0;
	}
	if (field_f38) {
		snd_delete(field_f38);
		field_f38 = 0;
	}
	if (field_f3c) {
		ci_dec_refs(field_f3c);
	}
	field_f3c = 0;
	class_12b838::destroy();
}

void class_1284e8::vf_166()
{
	class_12b838::vf_166();
}

void class_1284e8::vf_192(int a1, int a2, int a3, int a4)
{
	class_12b838::vf_192(a1, a2, a3, a4);
	if (field_f2c) {
		if (snd_playing(field_f2c)) {
			snd_stop(field_f2c);
		}
	}
}

void class_1284e8::vf_191(int a1, float a2, int a3, int a4, int a5)
{
	if (a2 != 0.0f && field_c68 >= 42 && field_c68 <= 44) {
		field_b7c &= -4194305;
		field_dd8 = 1.0f;
		mass.position_velocity[0] = 0.0f;
		mass.position_velocity[1] = 0.0f;
		mass.position_velocity[2] = 0.0f;
	}
	class_12b838::vf_191(a1, a2, a3, a4, a5);
}

void class_1284e8::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_ee0, 4);
	vfs_read(a1, &field_ee4, 4);
	vfs_read(a1, &field_ee8, 4);
	vfs_read(a1, &field_ef4, 4);
	vfs_read(a1, &field_eec, 4);
	vfs_read(a1, &field_ef0, 4);
	vfs_read(a1, &field_ef8, 4);
	vfs_read(a1, &field_efc, 4);
	vfs_read(a1, &field_f04, 12);
	class_12b838::restore_user_state(a1);
}

void class_1284e8::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
	if (field_fd0 == true && !(field_b7c & 0x200)) {
		sub_1e5e0();
	}
}
