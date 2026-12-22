// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_138490.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const char *enum_camera_trans[] = { "Normal", (const char *)0, "Instant", (const char *)1, 0 };
static int def_camera_trans = 0;

evalue_def_t class_138490::evd_camera_trans = { class_1379c8::last_evalue_def(), "camera_trans", 0, &def_camera_trans, ET_ENUM, 0x0, sizeof(int), -1, offsetof(class_138490, camera_trans), -1, -1, 0, ME_INT, (void *)enum_camera_trans };

class_138490::class_138490()
{
	type_user |= 1;
	camera_trans = def_camera_trans;
}

class_138490::~class_138490()
{
}
