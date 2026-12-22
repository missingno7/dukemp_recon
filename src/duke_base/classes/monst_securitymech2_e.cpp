// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/monst_securitymech2_e.h"
#include "game/gen/game_module_t.h"

const char *classname_monst_securitymech2 = "monst_securitymech2";

void monst_securitymech2_e::init()
{
	class_12b4d8::init();
	field_f14 = 2;
	field_f60 = 0.05f;
	field_f64 = 3;
}

void monst_securitymech2_e::store_user_state(void *a1)
{
	int v1 = 1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_f64, 4);
	class_12b4d8::store_user_state(a1);
}

void monst_securitymech2_e::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_f64, 4);
	class_12b4d8::restore_user_state(a1);
}
