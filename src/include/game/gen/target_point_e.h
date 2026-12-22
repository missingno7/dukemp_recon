// target_point: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_TARGET_POINT_E_H
#define GAME_TARGET_POINT_E_H
#include "game/game.h"

class target_point_e : public spawnpoint_e {	// size 0xa14
public:
	target_point_e();
	virtual const char *get_classname() { return "target_point"; }
};

#endif
