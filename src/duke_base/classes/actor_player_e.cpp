// First draft by tools/classgen.py, maintained by hand; names: see the header.
#include "game/gen/actor_player_e.h"
#include "game/gen/game_module_t.h"

const char *classname_actor_player = "actor_player";

void actor_player_e::sub_77610(int a1)
{
	field_c0c = a1;
}

void actor_player_e::vf_130()
{
	bool v1 = field_b00;
	class_137378::vf_130();
	if (!v1 && field_b00) {
		sub_78aa0(1, 0);
	}
}

void actor_player_e::vf_131()
{
	class_137378::vf_131();
	sub_77800(1);
	if (field_b7c == 15) {
		sub_775d0(3);
	}
}

void actor_player_e::s_handler()
{
}
