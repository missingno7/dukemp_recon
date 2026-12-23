// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/area_flashlight_e.h"
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

const char *classname_area_flashlight = "area_flashlight";

area_flashlight_e::area_flashlight_e()
{
}

area_flashlight_e::~area_flashlight_e()
{
}

void area_flashlight_e::vf_111(actor_player_e *player)
{
	if (area_active.value && player->type & 2 && player->type_user & 0x100) {
		if (vf_110(player)) {
			player->vf_146();
		} else {
			player->vf_147();
		}
	}
}
