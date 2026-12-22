// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_129cd8.h"
#include "game/gen/game_module_t.h"

void class_129cd8::vf_154()
{
	class_12b838::vf_154();
}

void class_129cd8::vf_148()
{
	class_12b838::vf_148();
}

void class_129cd8::vf_151()
{
	class_12b838::vf_151();
}

void class_129cd8::vf_168()
{
	if (field_b94 != 4) {
		class_12b838::vf_168();
	} else {
		field_c60 = 9;
	}
}

void class_129cd8::vf_175()
{
	if (field_b94 == 15) {
		if (field_c68 == 26) {
			field_c60 = 1;
		} else {
			field_c60 = 33;
		}
	}
}

void class_129cd8::vf_170()
{
	if (field_c68 && field_b94 != 1) {
		if (field_b94 == 2) {
			field_c60 = field_b94;
		}
	} else {
		field_c60 = 1;
	}
}

void class_129cd8::vf_179()
{
	if (field_c68 >= 0 && field_c68 <= 1) {
		field_c60 = 53;
	}
}

void class_129cd8::vf_190(int a1)
{
	class_12b838::vf_190(a1);
}
