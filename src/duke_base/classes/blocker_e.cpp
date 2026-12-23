// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/menu_command.h"
#include "game/gen/blocker_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_blocker = "blocker";

static const bool def_invisible = true;
static const bool def_start_active = true;
static const bool def_creatures_only = false;
static const bool def_player_only = false;

evalue_def_t blocker_e::evd_invisible = { class_145ea0::last_evalue_def(), "invisible", 0, &def_invisible, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, invisible), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_creatures_only = { &blocker_e::evd_invisible, "creatures_only", 0, &def_creatures_only, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, creatures_only), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_player_only = { &blocker_e::evd_creatures_only, "player_only", 0, &def_player_only, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, player_only), -1, -1, 0, ME_BOOL, 0 };
evalue_def_t blocker_e::evd_start_active = { &blocker_e::evd_player_only, "start_active", 0, &def_start_active, ET_BOOL, 0x0, 1, -1, offsetof(blocker_e, start_active), -1, -1, 0, ME_BOOL, 0 };

blocker_e::blocker_e()
{
	type |= 0x200000;
	type_user |= 0x8000;
	start_active = true;
	invisible = true;
	creatures_only = false;
	player_only = false;
	active.assign(PA_input);
	active.set_type(PT_logical);
	regp(&active, "active");
	mass.physics = true;
}

blocker_e::~blocker_e()
{
}

void blocker_e::init()
{
	map_e::init();
	active.receive(sid, uid, start_active);
	if (creatures_only) {
		type_user |= 0x10000;
		player_only = false;
	} else if (player_only) {
		type_user |= 0x20000;
		creatures_only = false;
	}
}

// Only one of the two flags can be set.
bool blocker_e::edit_val_changed(const char *name, int index, const char *value, const char *old_value)
{
	if (strcmp(name, "creatures_only") == 0) {
		if (creatures_only)
			player_only = false;
		return true;
	}
	if (strcmp(name, "player_only") == 0) {
		if (player_only)
			creatures_only = false;
		return true;
	}
	return false;
}

void blocker_e::draw(const vec3_t &camera)
{
	update_transforms();
	if (!invisible && active.value) {
		map_e::draw(camera);
	}
}

void blocker_e::handler()
{
	map_e::handler();
	if (active.changed) {
		active.reset();
		mass.physics = active.value != 0;
	}
}

void blocker_e::store_user_state(void *file)
{
	int version = 1;
	entity_t::store_user_state(file);
	vfs_write(file, &version, 4);
	vfs_write(file, &active.value, 4);
	vfs_write(file, &mass.physics, 1);
}

void blocker_e::restore_user_state(void *file)
{
	int version;
	entity_t::restore_user_state(file);
	vfs_read(file, &version, 4);
	vfs_read(file, &active.value, 4);
	vfs_read(file, &mass.physics, 1);
	active.receive(sid, uid, active.value);
}
