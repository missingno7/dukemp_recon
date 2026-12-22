// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_127ab0.h"
#include "game/gen/game_module_t.h"

void class_127ab0::vf_168()
{
	if (state != 10) {
		class_12b838::vf_168();
	} else {
		next_anim = 19;
	}
}

// Stretches the three trails between neighbouring bones of the model.
void class_127ab0::sub_1a890()
{
	if (!field_f0c[0].active)
		return;
	for (int i = 0; i < 3; i++) {
		int v1, v2;
		switch (i) {
		case 0:
			v1 = skmod_get_bone_index(model_inst, "Box01");
			v2 = skmod_get_bone_index(model_inst, "Box03");
			break;
		case 1:
			v1 = skmod_get_bone_index(model_inst, "Box03");
			v2 = skmod_get_bone_index(model_inst, "Box05");
			break;
		case 2:
			v1 = skmod_get_bone_index(model_inst, "Box05");
			v2 = skmod_get_bone_index(model_inst, "Box07");
			break;
		default:
			continue;
		}
		if (v1 == -1 || v2 == -1)
			continue;
		trail_t *v3 = &field_f0c[i];
		vec3_t v4(0.0f, 0.0f, 0.0f), v5(0.0f, 0.0f, 0.0f);
		matrix_t v6, v7;
		v6.unify();
		v6.scale(vec3_t(scale, scale, scale));
		skmod_get_bone_transform(model_inst, v1, &v7);
		v7 *= v6;
		v7.mult_point(&v4);
		skmod_get_bone_transform(model_inst, v2, &v7);
		v7 *= v6;
		v7.mult_point(&v5);
		matrix_t v8 = mass.axial.matrix;
		v8.mult_point(&v4);
		v8.mult_point(&v5);
		v3->start = v4;
		v3->end = v5;
		v3->sub_c9550(server);
	}
}

void class_127ab0::vf_190(const monst_alert_t *a1)
{
	class_12b838::vf_190(a1);
}
