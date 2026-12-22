// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_134af0.h"
#include "game/gen/spawner_entity_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

extern const char **denum_contents(void *);
static const char *enum_scheme_type[] = { "Map Default", (const char *)0, "01:Towering Terror", (const char *)1, "02:Chinatown Chiller", (const char *)2, "03:Metro Madness", (const char *)3, "04:Unholy Underworld", (const char *)4, "05:Fearsome Factory", (const char *)5, "06:Shipping Strain", (const char *)6, "07:Deviant Drilling", (const char *)7, "08:Orbital Oblivion", (const char *)8, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_contents = 0;
static int def_scheme_type = 0;
static bool def_ambient = false;

evalue_def_t class_134af0::evd_contents = { actor_model_e::last_evalue_def(), "contents", 0, &def_contents, ET_DENUM, 0x2, 4, 1, 0xb7c, -1, 0xb80, 0, ME_INT, (void *)denum_contents };
evalue_def_t class_134af0::evd_rotation = { &class_134af0::evd_contents, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_134af0::evd_scheme_type = { &class_134af0::evd_rotation, "scheme_type", 0, &def_scheme_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(class_134af0, scheme_type), -1, -1, 0, ME_INT, (void *)enum_scheme_type };
evalue_def_t class_134af0::evd_ambient = { &class_134af0::evd_scheme_type, "ambient", 0, &def_ambient, ET_BOOL, 0x0, 1, -1, offsetof(class_134af0, ambient), -1, -1, 0, ME_BOOL, 0 };

void class_134af0::vf_143(int a1)
{
	sub_683d0((const char *)a1, 0);
}

class_134af0::~class_134af0()
{
}

void class_134af0::init()
{
	field_b1c = false;
	class_137378::init();
	sub_68a50();
	mass.coll_matcher.deny_superset(0x100, 0x10000, false);
	mass.coll_matcher.deny_superset(0x100, 0x20000, false);
	mass.coll_matcher.deny_superset(0x100, 0x400, false);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(0x100, 0x10000, false);
	mass.stop_matcher.deny_superset(0x100, 0x20000, false);
	mass.stop_matcher.deny_superset(0x100, 0x400, false);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	if (ambient) {
		gravity_disabled = true;
		mass.physics = 0;
	}
}

void class_134af0::vf_144()
{
	mass.physics = 0;
	if (field_c18) {
		field_c18->sub_b5f70();
	}
}

void class_134af0::vf_106(unsigned char a1)
{
	switch (a1) {
	case 1:
		vf_144();
		return;
	default:
		return;
	}
}

void class_134af0::store_user_state(void *a1)
{
	int v1 = 1;
	class_137378::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_c14, 4);
	vfs_write(a1, &field_bfc, 4);
}

void class_134af0::restore_user_state(void *a1)
{
	class_137378::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_c14, 4);
	vfs_read(a1, &field_bfc, 4);
}

int class_134af0::edit_draw(edit_draw_command_t *a1, vec3_t *a2, edit_draw_state_t a3, const vec3_t &a4)
{
	return 0;
}
