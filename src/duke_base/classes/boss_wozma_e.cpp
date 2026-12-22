// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/boss_wozma_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

const char *classname_boss_wozma = "boss_wozma";

boss_wozma_e::~boss_wozma_e()
{
}

void boss_wozma_e::destroy()
{
	if (field_ca4) {
		snd_delete(field_ca4);
		field_ca4 = 0;
	}
	if (game_module->sub_e7060(server)) {
		game_module->sub_e7060(server)->field_ed8 = false;
	}
	actor_model_e::destroy();
	game_module->sub_e7f10(0, 0, 0);
}

void boss_wozma_e::pre_draw()
{
	update_transforms();
	entity_t::pre_draw();
}
