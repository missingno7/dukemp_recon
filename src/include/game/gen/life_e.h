// life: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_LIFE_E_H
#define GAME_LIFE_E_H
#include "game/gen/class_132820.h"

extern const char *classname_life;

class life_e : public class_132820 {	// size 0xd14
public:
	life_e();
	virtual ~life_e();
	virtual const char *get_classname() { return classname_life; }
	virtual const char *get_default_name() { return classname_life; }
	virtual void init();
	virtual int vf_145();
	virtual int vf_146();
	virtual void vf_147(int a1);
};

#endif
