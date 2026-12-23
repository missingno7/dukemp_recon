// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/menu_command.h"
#include "game/particles_class.h"
#include "game/gen/monst_hovermech1_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"
#include "p3/p3_collide.h"

const char *classname_monst_hovermech1 = "monst_hovermech1";

void monst_hovermech1_e::init()
{
	class_129970::init();
	click_delay = 5.0f;
	field_b60 = 0.6f;
	ranged_dist = 5.0f;
}

bool monst_hovermech1_e::vf_145()
{
	return false;
}

void monst_hovermech1_e::vf_186()
{
}

void monst_hovermech1_e::touch(colldesc_t *a1)
{
	class_12b838::touch(a1);
	if (!field_a14 && !flags.dead) {
		entity_t *other = a1->entity;
		if ((other->type & 2) && (other->type_user & 2) && (server->flags & 8)) {
			unsigned char message = 0x86;
			net_send(&message, sizeof(message), true);
		}
	}
}

bool monst_hovermech1_e::vf_156()
{
	if (player && player->mass.r_position[1] - player->mass.dimensions_yred - (player->mass.dimensions[1] - player->mass.dimensions_yred) > mass.r_position[1])
		return true;
	return false;
}

bool monst_hovermech1_e::vf_157()
{
	if (player && mass.r_position[1] + 5.0f > player->mass.r_position[1] - player->mass.dimensions_yred + (player->mass.dimensions[1] - player->mass.dimensions_yred))
		return true;
	return false;
}
