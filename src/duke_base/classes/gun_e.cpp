// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/gun_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_gun = "gun";

static const char *enum_gun_type[] = { "golden_eagle", (const char *)0, "assault_rifle", (const char *)1, "glopp_ray", (const char *)2, "pulse_cannon", (const char *)3, "rocket_launcher", (const char *)4, "shotgun", (const char *)5, 0 };
static int def_gun_type = 0;

evalue_def_t gun_e::evd_gun_type = { actor_model_e::last_evalue_def(), "gun_type", 0, &def_gun_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(gun_e, gun_type), -1, -1, 0, ME_INT, (void *)enum_gun_type };

int gun_e::vf_146()
{
	return -16776961;
}

void gun_e::destroy()
{
	class_132820::destroy();
	if (field_d18) {
		skmod_unload_animation(field_d18);
	}
	field_d18 = 0;
}
