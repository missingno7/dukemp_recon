// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/ammo_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_ammo = "ammo";

static const char *enum_ammo_type[] = { "Small Bullet", (const char *)0, "Large Bullet", (const char *)1, "Small C5", (const char *)2, "Large C5", (const char *)3, "Small Glopp", (const char *)4, "Large Glopp", (const char *)5, 0 };
static int def_ammo_type = 0;

evalue_def_t ammo_e::evd_ammo_type = { actor_model_e::last_evalue_def(), "ammo_type", 0, &def_ammo_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(ammo_e, ammo_type), -1, -1, 0, ME_INT, (void *)enum_ammo_type };

int ammo_e::vf_146()
{
	return -13408513;
}

ammo_e::~ammo_e()
{
}

void ammo_e::destroy()
{
	class_132820::destroy();
	if (field_d18) {
		snd_delete(field_d18);
		field_d18 = 0;
	}
}
