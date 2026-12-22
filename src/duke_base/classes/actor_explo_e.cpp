// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_explo_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_actor_explo = "actor_explo";

static bool def_start_active = true;
static const char *enum_explosion_type[] = { "Glopp 1", (const char *)0, "Sprite Explo1", (const char *)1, "Effect 1", (const char *)2, 0 };
static float def_damage_radius = 150.0f;
static int def_explosion_type = 0;
static float def_explosion_delay = 0.0f;
static float def_damage_amount = 0.0f;

evalue_def_t actor_explo_e::evd_start_active = { actor_model_e::last_evalue_def(), "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(actor_explo_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t actor_explo_e::evd_explosion_type = { &actor_explo_e::evd_start_active, "explosion_type", 0, &def_explosion_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(actor_explo_e, explosion_type), -1, -1, 0, ME_INT, (void *)enum_explosion_type };
evalue_def_t actor_explo_e::evd_explosion_delay = { &actor_explo_e::evd_explosion_type, "explosion_delay", 0, &def_explosion_delay, ET_REAL, 0x0, 4, -1, offsetof(actor_explo_e, explosion_delay), -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_explo_e::evd_damage_amount = { &actor_explo_e::evd_explosion_delay, "damage_amount", 0, &def_damage_amount, ET_REAL, 0x0, 4, -1, offsetof(actor_explo_e, damage_amount), -1, -1, 0, ME_REAL, 0 };
evalue_def_t actor_explo_e::evd_damage_radius = { &actor_explo_e::evd_damage_amount, "damage_radius", 0, &def_damage_radius, ET_REAL, 0x0, 4, -1, offsetof(actor_explo_e, damage_radius), -1, -1, 0, ME_REAL, 0 };

actor_explo_e::~actor_explo_e()
{
}

void actor_explo_e::init()
{
	actor_model_e::init();
	field_b20.send(sid, uid, start_active);
}

void actor_explo_e::vf_132(const char *a1)
{
	int v1 = _stricmp("Glopp 1", a1);
	if (!v1) {
		explosion_type = v1;
	} else {
		if (!_stricmp("Sprite Explo1", a1)) {
			explosion_type = 1;
		} else {
			if (!_stricmp("Effect 1", a1)) {
				explosion_type = 2;
			}
		}
	}
}

void actor_explo_e::vf_133(int a1)
{
	field_c40 = a1;
}

void actor_explo_e::sub_66d20()
{
	switch (explosion_type) {
	case 0:
		sub_67090();
		break;
	case 1:
		sub_671b0();
		break;
	case 2:
		sub_675e0();
		break;
	}
	sub_66d90();
	sub_66e50();
	draw_enabled = false;
	if (!field_b1d) {
		field_c38 = true;
		field_c50 = (field_c44 + 3.0f);
	}
}
