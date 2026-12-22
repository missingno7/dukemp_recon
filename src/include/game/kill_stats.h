// Counters of the monsters of the maps, behind game_module_t::sub_e6cf0. Name ours.
#ifndef GAME_KILL_STATS_H
#define GAME_KILL_STATS_H
#include "game/game.h"

class delay_list_t;

class kill_stats_t {
public:
	char unk_0[1164];
	delay_list_t *sounds;	// 0x48c, sounds that must not start again yet
	void sub_c5140(entity_t *monst, int kind);	// the player has seen it
	object_e *sub_c5350(object_e *from);	// the nearest entity of the list at 0x42c
};

#endif
