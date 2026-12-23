// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/weapon_states.h"
#include "game/gen/fader_entity_e.h"
#include "game/gen/game_module_t.h"
#include "game/map_streams.h"
#include <stddef.h>

#ifndef max
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#endif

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
	fading = 0;
	alpha = 255.0f;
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

void fader_entity_e::init()
{
	map_e::init();
	if (fade_time <= 0.0f)
		fade_time = 0.0001f;
	min_trans = min(100, max(0, min_trans));
	max_trans = min(100, max(0, max_trans));
	if (start_active)
		alpha = min_trans * 0.01f;
	else
		alpha = max_trans * 0.01f;
	active.send(sid, uid, start_active);
}

void fader_entity_e::handler()
{
	map_e::handler();
	if (active.changed) {
		if (active.value)
			fading = 2;
		else
			fading = 1;
		active.changed = 0;
	}
	if (fading == 2) {
		alpha -= (float)server->loc_tdelta / fade_time;
		float end = min_trans * 0.01f;
		if (alpha <= end) {
			alpha = end;
			fading = 0;
		}
	} else if (fading == 1) {
		alpha += (float)server->loc_tdelta / fade_time;
		float end = max_trans * 0.01f;
		if (alpha >= end) {
			alpha = end;
			fading = 0;
		}
	}
}

void fader_entity_e::vf_103(mesh_t *mesh, rpacket_t *packet)
{
	packet->desc = mesh->copy_lmap ? &color_lmap_desc : &color_desc;
}

// Puts the current alpha into the colors of the surface.
void fader_entity_e::vf_105(unsigned int index, mesh_t *mesh, c_item_t *shader_item)
{
	if (mesh->lmap && !mesh->copy_lmap) {
		unsigned long mask;
		int color = (int)(alpha * 255.0f);
		switch (alpha_mask) {
		case 0:
			color <<= 24;
			mask = 0x00ffffff;
			break;
		case 1:
			color |= (color << 8 | color) << 8;
			mask = 0xff000000;
			break;
		case 2:
			color |= ((color << 8 | color) << 8 | color) << 8;
			mask = 0;
			break;
		}
		for (unsigned int i = 0; i < mesh->vertex_count; i++) {
			mesh->colors[i] &= mask;
			mesh->colors[i] |= color;
		}
	}
	map_e::vf_105(index, mesh, shader_item);
}

void fader_entity_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &active.value, 4);
	vfs_write(file, &alpha, 4);
	vfs_write(file, &fading, 4);
}

void fader_entity_e::restore_user_state(void *file)
{
	entity_t::restore_user_state(file);
	int version;
	vfs_read(file, &version, 4);
	vfs_read(file, &active.value, 4);
	vfs_read(file, &alpha, 4);
	vfs_read(file, &fading, 4);
	active.send(sid, uid, active.value);
}
