// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_131598_H
#define GAME_CLASS_131598_H
#include "game/gen/class_130c50.h"

class free_light_e;

class class_131598 : public class_130c50 {	// size 0xbf4
public:
	free_light_e *light;	// 0xbcc: child "weaponlightflash"
	float light_time;	// 0xbd0
	int light_state;	// 0xbd4: 1 switch on, 2 switch off
	vec3_t light_position;	// 0xbd8
	vec3_t light_offset;	// 0xbe4: "muzzle_light_offset", from the hand
	float light_dir_offset;	// 0xbf0: "muzzle_light_dir_offset", in the direction of fire
	class_131598();
	virtual ~class_131598();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_145();	// slot 145
	void sub_51500(const char *a1);
	void sub_56160();
};

#endif
