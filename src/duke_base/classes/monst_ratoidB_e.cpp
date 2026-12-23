// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/state_dirs.h"
#include "game/particles_class.h"
#include "game/menu_command.h"
#include "game/gen/monst_ratoidB_e.h"
#include "game/gen/game_module_t.h"
#include "game/gen/actor_player_e.h"

const char *classname_monst_ratoidB = "monst_ratoidB";

monst_ratoidB_e::monst_ratoidB_e()
{
	flags.boss = true;
	flags.dormant = true;
	activate.assign(PA_input);
	activate.set_type(PT_logical);
	regp(&activate, "activate");
}

void monst_ratoidB_e::init()
{
	monst_ratoid3_e::init();
}

monst_ratoidB_e::~monst_ratoidB_e()
{
}

void monst_ratoidB_e::destroy()
{
	monst_ratoid3_e::destroy();
}

void monst_ratoidB_e::s_handler()
{
	if (flags.dormant) {
		if (activate.changed && activate.value) {
			net_send_u8(0x83, true);
			next_attack_time = (float)server->loc_time + 3.0f;
		}
	} else {
		class_12b838::s_handler();
		if (!flags.dormant)
			sub_2ea30(20.0f, true);
		if (grenade) {
			flags.idle_pending = false;
			next_attack_time = (float)server->loc_time + 1.0f;
		}
	}
}

void monst_ratoidB_e::c_handler()
{
	class_12b838::c_handler();
}

void monst_ratoidB_e::vf_152()
{
	float now = server->loc_time;
	if ((anim < 24 || anim > 40) && now > next_attack_time)
		state = 14;
	else
		state = 3;
}

void monst_ratoidB_e::vf_153()
{
	if (anim != 13 && anim != 14 && state != 12 && state != 13) {
		flags.want_turn = true;
	}
}

void monst_ratoidB_e::vf_151()
{
	if (vf_158(player->mass.r_position))
		vf_152();
	else
		vf_153();
}

entity_t *monst_ratoidB_e::vf_214()
{
	return srv_spawn_script(server, "scripts/proj/igrenade.sc", "incend-grenade");
}

bool monst_ratoidB_e::vf_162()
{
	return true;
}
