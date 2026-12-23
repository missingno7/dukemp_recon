// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/gen/area_secret_e.h"
#include "game/gen/game_module_t.h"
#include "game/api.h"
#include "game/gen/actor_player_e.h"
#include "game/game_process.h"
#include "game/player_stats.h"
#include <string.h>

const char *classname_area_secret = "area_secret";

area_secret_e::area_secret_e()
{
	type_user |= 8;
	output.assign(PA_output);
	output.set_type(PT_logical);
	regp(&output, "output");
	field_1074 = 0;
}

area_secret_e::~area_secret_e()
{
}

void area_secret_e::vf_111(actor_player_e *player)
{
	if (vf_110(player))
		output.send(sid, uid, 1);
	else
		output.send(sid, uid, 0);
	help_area_e::vf_111(player);
	if (area_active.value && vf_110(player) && (player->type & 2) && (player->type_user & 0x100)) {
		area_active.send(sid, uid, 0);
		player->field_111c->secrets += 1.0f;
		player->sub_792f0(1, 0, 5, true, false);
		if (field_1074 && !game_module->game->paused)
			snd_play(field_1074);
	}
}

void area_secret_e::init()
{
	help_area_e::init();
	strcpy(message, "@@g001@@");
	show_multiple = false;
	field_1074 = snd_new("sounds/e01/other/secret_area.ogg", 0, server);
}

void area_secret_e::destroy()
{
	help_area_e::destroy();
	if (field_1074) {
		snd_delete(field_1074);
	}
	field_1074 = 0;
}
