// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/fader_entity_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_fader_entity = "fader_entity";

static const float def_fade_time = 1.0f;
static const int def_min_trans = 30;
static const int def_max_trans = 100;
static const bool def_start_active = false;
static const int def_alpha_mask = 0;
static const bool def_outside_lit = true;
static const char *enum_alpha_mask[] = { "A---", (const char *)0, "-RGB", (const char *)1, "ARGB", (const char *)2, 0 };

evalue_def_t fader_entity_e::evd_fade_time = { class_145ea0::last_evalue_def(), "fade_time", 0, &def_fade_time, ET_REAL, 0x0, 4, -1, offsetof(fader_entity_e, fade_time), -1, -1, 0, ME_REAL, 0 };
evalue_def_t fader_entity_e::evd_min_trans = { &fader_entity_e::evd_fade_time, "min_trans", 0, &def_min_trans, ET_INT, 0x0, sizeof(int), -1, offsetof(fader_entity_e, min_trans), -1, -1, 0, ME_INT, 0 };
evalue_def_t fader_entity_e::evd_max_trans = { &fader_entity_e::evd_min_trans, "max_trans", 0, &def_max_trans, ET_INT, 0x0, sizeof(int), -1, offsetof(fader_entity_e, max_trans), -1, -1, 0, ME_INT, 0 };
evalue_def_t fader_entity_e::evd_start_active = { &fader_entity_e::evd_max_trans, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(fader_entity_e, start_active), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t fader_entity_e::evd_alpha_mask = { &fader_entity_e::evd_start_active, "alpha_mask", 0, &def_alpha_mask, ET_ENUM, 0x0, sizeof(int), -1, offsetof(fader_entity_e, alpha_mask), -1, -1, 0, ME_INT, (void *)enum_alpha_mask };
evalue_def_t fader_entity_e::evd_outside_lit = { &fader_entity_e::evd_alpha_mask, "outside_lit", 0, &def_outside_lit, ET_BOOL, 0x2000, 1, -1, offsetof(fader_entity_e, outside_lit), -1, -1, 0, ME_BOOL, 0 };

fader_entity_e::fader_entity_e()
{
	type |= 0x200000;
	field_b88 = 0;
	field_b84 = 255.0f;
	fade_time = def_fade_time;
	min_trans = 30;
	max_trans = 100;
	start_active = false;
	alpha_mask = 0;
	outside_lit = true;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	mass.physics = 1;
}

fader_entity_e::~fader_entity_e()
{
}

void fader_entity_e::store_user_state(void *a1)
{
	int v1 = 1;
	entity_t::store_user_state(a1);
	vfs_write(a1, &v1, 4);
	vfs_write(a1, &active.value, 4);
	vfs_write(a1, &field_b84, 4);
	vfs_write(a1, &field_b88, 4);
}

void fader_entity_e::restore_user_state(void *a1)
{
	entity_t::restore_user_state(a1);
	int v1;
	vfs_read(a1, &v1, 4);
	vfs_read(a1, &active.value, 4);
	vfs_read(a1, &field_b84, 4);
	vfs_read(a1, &field_b88, 4);
	active.send(sid, uid, active.value);
}
