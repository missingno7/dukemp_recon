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

void key_hole_e::vf_129(entity_t *user)
{
	const char *key_name = "";
	bool unlocked = false;
	if (field_d5c)
		return;
	if (!(user->type & 2) || !(user->type_user & 0x100))
		return;
	actor_player_e *player = (actor_player_e *)user;
	if (!player->field_111c->keys[key_type]) {
		char text[256];
		player->sub_77fb0("find_key", 0.5f, false, false);
		switch (key_type) {
		case 0:
			key_name = "@@p_blue@@";
			break;
		case 1:
			key_name = "@@p_yellow@@";
			break;
		case 2:
			key_name = "@@p_red@@";
			break;
		}
		sprintf(text, "@@p_you_need_the@@ %s @@p_key@@!", key_name);
		game_module->game->sub_e52a0(text, 2.0f, false);
	} else if ((float)bombs_required > player->field_111c->bombs) {
		player->sub_77fb0("find_bomb", 0.5f, false, false);
		game_module->game->sub_e52a0("@@p_need_diffuse@@", 2.0f, false);
	} else {
		unlocked = true;
	}
	if (unlocked) {
		if (field_e14) {
			snd_position(field_e14, get_world_pos());
			snd_play(field_e14);
		}
		activated_item_e::vf_129(user);
		output.send(sid, uid, 0);
	} else {
		if (field_e10) {
			snd_position(field_e10, get_world_pos());
			snd_play(field_e10);
		}
	}
}
