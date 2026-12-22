// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_roachoid3_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_roachoid3 = "monst_roachoid3";

void monst_roachoid3_e::init()
{
	class_12aab0::init();
	field_eec = false;
	field_ef0 = -1.0f;
}

void monst_roachoid3_e::vf_168()
{
	if (field_b94 != 11) {
		class_12b838::vf_168();
	} else {
		field_c60 = 11;
	}
}

bool monst_roachoid3_e::vf_180()
{
	if (field_c68 >= 10 && field_c68 <= 12) {
		return false;
	} else {
		return class_12b838::vf_180();
	}
}

void monst_roachoid3_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_eec, 1);
	vfs_read(a1, &field_ef0, 4);
	class_12b838::restore_user_state(a1);
}
