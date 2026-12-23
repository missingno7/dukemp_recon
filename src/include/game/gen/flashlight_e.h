// flashlight: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FLASHLIGHT_E_H
#define GAME_FLASHLIGHT_E_H
#include "game/gen/free_light_e.h"

class actor_proj_glopp_e;
class actor_explo_e;

extern const char *classname_flashlight;

class flashlight_e : public free_light_e {	// size 0xaf8
public:
	actor_proj_glopp_e *glopp;	// 0xaf0, the light belongs to one of these two
	actor_explo_e *explosion;	// 0xaf4
	flashlight_e();
	virtual ~flashlight_e();
	virtual const char *get_classname() { return classname_flashlight; }
	virtual const char *get_default_name() { return classname_flashlight; }
	virtual void destroy();
};

#endif
