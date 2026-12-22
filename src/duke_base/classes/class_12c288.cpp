// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/class_12c288.h"
#include "game/gen/game_module_t.h"

class_12c288::~class_12c288()
{
}

void class_12c288::vf_214(float a1)
{
	velocity.set(0.0f, a1, 0.0f);
}

void class_12c288::store_user_state(void *a1)
{
	int v1 = 1;
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_ee0, 12);
	class_12b838::store_user_state(a1);
}

void class_12c288::restore_user_state(void *a1)
{
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_ee0, 12);
	class_12b838::restore_user_state(a1);
}
