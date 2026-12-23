// 0x8ae80: member function of a class that is not known yet; called by actor_player_e::physics (0x7d090) and 0x81d20.
#include "game/menu_command.h"
#include "game/game_types.h"
#include <math.h>

void input_history_t::add(entity_t *owner, float value)
{
	const float time = 0.1f;
	static float interval = time / 32.0f;	// initialised at run time in the original

	if (fabs(value) > fabs(peak))
		peak = value;
	double now = owner->server->loc_time;
	if (now - last_time > interval) {
		history[index] = peak;
		index++;
		if (index > 31)
			index = 0;
		last_time = (float)owner->server->loc_time;
		peak = 0.0f;
	}
}
