// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_128f48.h"
#include "game/gen/game_module_t.h"

class_128f48::~class_128f48()
{
}

void class_128f48::destroy()
{
	if (field_f0c) {
		snd_delete(field_f0c);
		field_f0c = 0;
	}
	if (field_f08) {
		snd_delete(field_f08);
		field_f08 = 0;
	}
	if (field_f10) {
		srv_kill(server, field_f10);
		field_f10 = 0;
	}
	class_12b838::destroy();
}

void class_128f48::vf_107(int a1, int a2, unsigned char a3)
{
	class_12b838::vf_107(a1, a2, a3);
	if (!(field_b7c & 0x200) && field_f08) {
		if (!snd_playing(field_f08)) {
			snd_play(field_f08);
		}
	}
}

void class_128f48::vf_170()
{
	if (field_f03 && field_c68 != 8) {
		field_c60 = 8;
	} else {
		class_12b838::vf_170();
	}
}

void class_128f48::vf_166()
{
	if (!field_f01) {
		class_12b838::vf_166();
	}
}

void class_128f48::vf_192(int a1, int a2, int a3, int a4)
{
	field_ef4 = 0.0f;
	field_f04 = false;
	sub_206b0();
	mass.c_rotation[2] = 0.0f;
	mass.c_rotation[0] = 0.0f;
	class_12b838::vf_192(a1, a2, a3, a4);
	if (field_f08) {
		if (snd_playing(field_f08)) {
			snd_stop(field_f08);
		}
	}
	if (field_f0c) {
		if (snd_playing(field_f0c)) {
			snd_stop(field_f0c);
		}
	}
}

void class_128f48::vf_199(int a1)
{
	class_12b838::vf_199(a1);
	if (field_f04) {
		field_c14 += field_c14;
	}
}

void class_128f48::draw(const vec3_t &a1)
{
	class_12b838::draw(a1);
}

void class_128f48::sub_206b0()
{
	skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid_spines.shd", "spines");
	skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid_extras.shd", "gloppoid_extras");
	skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid_wing.shd", "wings");
	if (get_classname() == classname_monst_gloppoid1) {
		skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid1.shd", "gloppoid");
		skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid1.shd", "armor");
	} else {
		if (get_classname() == classname_monst_gloppoid2) {
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid2.shd", "gloppoid");
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid2.shd", "armor");
		} else {
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid3.shd", "gloppoid");
			skmod_set_shader_by_part_name(field_ae4, "models/e04/monst/gloppoid3.shd", "armor");
		}
	}
}
