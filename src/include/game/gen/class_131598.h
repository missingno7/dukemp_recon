// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_131598_H
#define GAME_CLASS_131598_H
#include "game/gen/class_130c50.h"

class class_131598 : public class_130c50 {	// size 0xbd8
public:
	char unk_b90[60];
	int field_bcc;	// 0xbcc
	int field_bd0;	// 0xbd0
	int field_bd4;	// 0xbd4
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
