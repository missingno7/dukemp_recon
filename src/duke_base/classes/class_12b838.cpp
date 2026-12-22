// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/class_12b838.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

static const char *enum_path_type[] = { "Stand", (const char *)0, "Bounce", (const char *)1, "Loop", (const char *)2, "Patrol", (const char *)3, "Run Once", (const char *)4, "WarpBegin", (const char *)5, 0 };
static int def_path_type = 3;
static vec3_t def_path_point(0.0f, 0.0f, 0.0f);
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static bool def_always_awake = false;
static bool def_specify_path = false;

evalue_def_t class_12b838::evd_rotation = { actor_model_e::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t class_12b838::evd_always_awake = { &class_12b838::evd_rotation, "always_awake", 0, &def_always_awake, ET_BOOL, 0x0, 1, -1, offsetof(class_12b838, always_awake), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_specify_path = { &class_12b838::evd_always_awake, "specify_path", 0, &def_specify_path, ET_BOOL, 0x0, 1, -1, offsetof(class_12b838, specify_path), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t class_12b838::evd_path_type = { &class_12b838::evd_specify_path, "path_type", 0, &def_path_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(class_12b838, path_type), -1, -1, 0, ME_INT, (void *)enum_path_type };
evalue_def_t class_12b838::evd_spawnscript = { &class_12b838::evd_path_type, "spawnscript", 0, "", ET_FILE, 0x2, 64, 1, 0xca0, -1, 0xca4, 0, ME_STRING, (void *)".sc|/scripts/" };
evalue_def_t class_12b838::evd_path_point = { &class_12b838::evd_spawnscript, "path_point", 0, &def_path_point, ET_POINT, 0x82, sizeof(vec3_t), 1, 0xc24, -1, 0xc28, 0, ME_POINT, 0 };

bool class_12b838::vf_146()
{
	if (field_c68 && field_c68 != 1 && field_c68 != 13 && field_c68 != 15) {
		return false;
	} else {
		return true;
	}
}

void class_12b838::vf_186()
{
}

void class_12b838::vf_187()
{
}

void class_12b838::vf_188()
{
}

void class_12b838::vf_144()
{
	mass.stop_matcher.reset_rules(true);
	mass.stop_matcher.deny_ptr(this);
	mass.stop_matcher.deny_superset(2, 0x1000, false);
	mass.stop_matcher.deny_superset(2, 0x400, false);
	mass.stop_matcher.deny_superset(2, 128, false);
	mass.stop_matcher.deny_superset(2, 64, false);
	mass.stop_matcher.deny_superset(0x200000, 64, false);
	mass.stop_matcher.deny_superset(0x200000, 0x400, false);
	mass.coll_matcher.reset_rules(true);
	mass.coll_matcher.deny_ptr(this);
	mass.coll_matcher.deny_superset(2, 0x1000, false);
	mass.coll_matcher.deny_superset(2, 0x400, false);
	mass.coll_matcher.deny_superset(2, 128, false);
}

void class_12b838::vf_171()
{
	field_c60 = 15;
}

void class_12b838::vf_172()
{
	if (field_b94 != 12) {
		field_c60 = 14;
	} else {
		field_c60 = 13;
	}
}

void class_12b838::vf_174()
{
	field_c60 = 16;
}

void class_12b838::vf_175()
{
	if (field_b94 == 14) {
		field_c60 = 27;
	} else {
		field_c60 = 33;
	}
}

void class_12b838::vf_176()
{
	field_c60 = 64;
}

void class_12b838::vf_177()
{
	field_c60 = 65;
}

void class_12b838::vf_178()
{
	if (field_b9c != 7) {
		field_c60 = 17;
	}
}

void class_12b838::vf_193()
{
	srv_kill(server, this);
}

void class_12b838::vf_95()
{
	class_137378::vf_95();
	if (field_c74) {
		if (!skmod_anim_finished(field_ae4, field_c74)) {
			skmod_remove_anim(field_ae4, field_c74);
		}
	}
	if (field_c78) {
		if (!skmod_anim_finished(field_ae4, field_c78)) {
			skmod_remove_anim(field_ae4, field_c78);
		}
	}
	field_c78 = 0;
	field_c74 = 0;
}

void class_12b838::vf_96()
{
	class_137378::vf_96();
}

void class_12b838::vf_198()
{
	field_c68 = 0;
	field_c74 = 0;
	field_c60 = 1;
	vf_200();
}

entity_t *class_12b838::sub_347a0()
{
	if (field_dc0) {
		return srv_spawn_script(server, (const char *)(field_dc0 + 48), 0);
	} else {
		return 0;
	}
}

void class_12b838::edit_init()
{
	vf_143();
}

void class_12b838::vf_169()
{
}

void class_12b838::vf_179()
{
}

bool class_12b838::vf_158(const vec3_t &a1)
{
	vec3_t dir;
	ypr_2_cartes(&dir, mass.c_rotation);
	vec3_t to;
	to = a1 - get_world_pos();
	vec3_normalize_fast(&to, to);
	if (vec3_dot(dir, to) < 0.0f)
		return false;
	return true;
}
