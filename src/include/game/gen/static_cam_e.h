// static_cam: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_STATIC_CAM_E_H
#define GAME_STATIC_CAM_E_H
#include "game/game.h"

class static_cam_e : public camera_e {	// size 0xa18
public:
	static_cam_e();
	virtual const char *get_classname() { return "static_cam"; }
};

#endif
