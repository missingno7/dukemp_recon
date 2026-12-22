// forcefield: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_FORCEFIELD_E_H
#define GAME_FORCEFIELD_E_H
#include "game/gen/class_132820.h"

extern const char *classname_forcefield;

class forcefield_e : public class_132820 {	// size 0xd14
public:
	forcefield_e();
	virtual ~forcefield_e();
	virtual const char *get_classname() { return classname_forcefield; }
	virtual const char *get_default_name() { return classname_forcefield; }
	virtual void c_handler();
	virtual void init();
	virtual void vf_144(int a1);
	virtual int vf_145();
	virtual int vf_146();
	virtual void vf_147(int a1);
};

#endif
