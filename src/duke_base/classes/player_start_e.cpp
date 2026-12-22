// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/weapon_states.h"
#include "game/gen/player_start_e.h"
#include "game/gen/game_module_t.h"

const char *classname_player_start = "player_start";

static vec3_t def_rotation(0.0f, 0.0f, 0.0f);

evalue_def_t player_start_e::evd_rotation = { &object_e::evd_useable, "rotation", 0, &def_rotation, ET_ANGLEPOINT, 0x40, sizeof(vec3_t), -1, 0x1a8, -1, -1, 0, ME_POINT, 0 };

player_start_e::player_start_e()
{
	type |= 0x200400;
	type_user |= 2;
	utilized.assign(PA_output);
	utilized.set_type(PT_logical);
	regp(&utilized, "utilized");
	ready.assign(PA_output);
	ready.set_type(PT_logical);
	regp(&ready, "ready");
	player_start_e::vf_94();
}

player_start_e::~player_start_e()
{
}

void player_start_e::vf_95()
{
	ready.send(sid, uid, 1);
}
