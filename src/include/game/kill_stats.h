// Counters of the monsters of the maps, behind game_module_t::sub_e6cf0. Name ours.
#ifndef GAME_KILL_STATS_H
#define GAME_KILL_STATS_H
#include "game/game.h"

class kill_stats_t {
public:
	void sub_c5140(entity_t *monst, int kind);	// the player has seen it
};

#endif
