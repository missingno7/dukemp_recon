// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12C288_H
#define GAME_CLASS_12C288_H
#include "game/gen/class_12b838.h"

class class_12c288 : public class_12b838 {	// size 0xef0
public:
	char unk_ed8[8];
	int field_ee0;	// 0xee0
	int field_ee4;	// 0xee4
	int field_ee8;	// 0xee8
	bool field_eec;	// 0xeec
	class_12c288();
	virtual ~class_12c288();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_106(unsigned char a1);
	virtual void vf_148();
	virtual void vf_155();
	virtual void vf_181();
	virtual void vf_182();
	virtual void vf_183();
	virtual void vf_184();
	virtual void vf_214(int a1);	// slot 214
	virtual void vf_215(int a1, int a2);	// slot 215
};

#endif
