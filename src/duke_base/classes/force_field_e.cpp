// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/force_field_e.h"
#include "p3/if_ci.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_force_field = "force_field";

static const bool def_start_active = true;
static const bool def_visible = true;
static const bool def_projection = true;
static const bool def_generator = true;
static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static vec3_t def_rotation(0.0f, 0.0f, 0.0f);
static int def_key_type = 0;

evalue_def_t force_field_e::evd_rotation = { class_145ea0::last_evalue_def(), "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };
evalue_def_t force_field_e::evd_key_type = { &force_field_e::evd_rotation, "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(force_field_e, key_type), -1, -1, 0, ME_INT, (void *)enum_key_type };
evalue_def_t force_field_e::evd_start_active = { &force_field_e::evd_key_type, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_visible = { &force_field_e::evd_start_active, "visible", 0, &def_visible, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, visible_), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_projection = { &force_field_e::evd_visible, "projection", 0, &def_projection, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, projection), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t force_field_e::evd_generator = { &force_field_e::evd_projection, "generator", 0, &def_generator, ET_BOOL, 0x0, 1, -1, offsetof(force_field_e, generator), -1, -1, 0, ME_BOOL, 0 };

force_field_e::~force_field_e()
{
}

void force_field_e::destroy()
{
	map_e::destroy();
	if (field_c94) {
		ci_dec_refs(field_c94);
	}
	if (field_c98) {
		ci_dec_refs(field_c98);
	}
	sub_bd290();
}

void force_field_e::edit_destroy()
{
	entity_base_t::edit_destroy();
	sub_bd290();
}

void force_field_e::sub_bd290()
{
	if (field_c9c) {
		skmod_free(field_c9c);
	}
}

void force_field_e::sub_bd2b0()
{
	mass.physics = 0;
	if (field_c9c) {
		skmod_set_part_visible(field_c9c, field_cbc, true);
	}
}

void force_field_e::sub_bd2e0()
{
	mass.physics = 1;
	if (field_c9c) {
		skmod_set_part_visible(field_c9c, field_cbc, false);
	}
}

void force_field_e::c_handler()
{
	entity_t::c_handler();
	if (field_b08.changed) {
		if (field_b08.value) {
			sub_bd2e0();
		} else {
			sub_bd2b0();
		}
		field_b08.reset();
	}
}

void force_field_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &field_b08.value, 4);
}

void force_field_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &field_b08.value, 4);
	field_b08.changed = 1;
}

void force_field_e::damage(object_e *a1, float a2)
{
}
