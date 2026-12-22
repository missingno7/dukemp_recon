// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12AAB0_H
#define GAME_CLASS_12AAB0_H
#include "game/gen/class_12bbc0.h"

class class_12aab0 : public class_12bbc0 {	// size 0xeec
public:
	char unk_ed8[8];
	snd_element_t *field_ee0;	// 0xee0
	snd_element_t *field_ee4;	// 0xee4
	snd_element_t *field_ee8;	// 0xee8
	class_12aab0();
	virtual ~class_12aab0();
	virtual const char *get_default_name();
	virtual void init();
	virtual void destroy();
	virtual int vf_103(int a1);
	virtual void vf_125(float a1);
	virtual void vf_144();
	virtual void vf_152();
	virtual void vf_186();
	virtual void vf_192(int a1, int a2, int a3, int a4);
	virtual int vf_204();
	virtual void vf_206();
	int sub_28b70();
};

#endif
