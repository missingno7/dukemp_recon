// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/menu_command.h"
#include "game/state_dirs.h"
#include "game/gen/key_hole_e.h"
#include "game/game_process.h"
#include <stdio.h>
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"
#include <stddef.h>

const char *classname_key_hole = "key_hole";

static const char *enum_key_type[] = { "Key Blue", (const char *)0, "Key Yellow", (const char *)1, "Key Red", (const char *)2, 0 };
static int def_bombs_required = 1;
static int def_key_type = 0;

evalue_def_t key_hole_e::evd_key_type = { activated_item_e::last_evalue_def(), "key_type", 0, &def_key_type, ET_ENUM, 0x0, sizeof(int), -1, offsetof(key_hole_e, key_type), -1, -1, 0, ME_INT, (void *)enum_key_type };
evalue_def_t key_hole_e::evd_bombs_required = { &key_hole_e::evd_key_type, "bombs_required", 0, &def_bombs_required, ET_INT, 0x0, sizeof(int), -1, offsetof(key_hole_e, bombs_required), -1, -1, 0, ME_INT, 0 };

key_hole_e::key_hole_e()
{
	key_type = def_key_type;
	output.assign(PA_output);
	output.set_type(PT_logical);
	regp(&output, "output");
	bombs_required = def_bombs_required;
	field_e10 = 0;
	field_e14 = 0;
}

key_hole_e::~key_hole_e()
{
}

void key_hole_e::init()
{
	activated_item_e::init();
	field_e10 = snd_new("sounds/e01/other/key_error.ogg", 1, server);
	field_e14 = snd_new("sounds/e01/other/key_switch.ogg", 1, server);
}

void key_hole_e::destroy()
{
	activated_item_e::destroy();
	if (field_e10) {
		snd_delete(field_e10);
	}
	field_e10 = 0;
	if (field_e14) {
		snd_delete(field_e14);
	}
	field_e14 = 0;
}
