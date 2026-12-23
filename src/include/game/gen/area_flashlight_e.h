// area_flashlight: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_FLASHLIGHT_E_H
#define GAME_AREA_FLASHLIGHT_E_H
#include "game/gen/class_138a88.h"

class actor_player_e;
extern const char *classname_area_flashlight;

class area_flashlight_e : public class_138a88 {	// size 0xaf4
public:
	area_flashlight_e();
	virtual ~area_flashlight_e();
	virtual const char *get_classname() { return classname_area_flashlight; }
	virtual const char *get_default_name() { return classname_area_flashlight; }
	virtual void vf_111(actor_player_e *player);
};

#endif
