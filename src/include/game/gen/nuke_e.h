// nuke: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_NUKE_E_H
#define GAME_NUKE_E_H
#include "game/gen/class_132820.h"

extern const char *classname_nuke;

class nuke_e : public class_132820 {	// size 0xd14
public:
	nuke_e();
	virtual ~nuke_e();
	virtual const char *get_classname() { return classname_nuke; }
	virtual const char *get_default_name() { return classname_nuke; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual int vf_145();
	virtual int vf_146();
	virtual void vf_147(int a1);
	virtual void vf_150(int a1);
};

#endif
