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
	if (state != 4) {
		class_12b838::vf_168();
	} else {
		next_anim = 9;
	}
}

void class_129cd8::vf_175()
{
	if (state == 15) {
		if (anim == 26) {
			next_anim = 1;
		} else {
			next_anim = 33;
		}
	}
}

void class_129cd8::vf_170()
{
	if (anim && state != 1) {
		if (state == 2) {
			next_anim = state;
		}
	} else {
		next_anim = 1;
	}
}

void class_129cd8::vf_179()
{
	if (anim >= 0 && anim <= 1) {
		next_anim = 53;
	}
}

void class_129cd8::vf_190(const monst_alert_t *a1)
{
	class_12b838::vf_190(a1);
}
