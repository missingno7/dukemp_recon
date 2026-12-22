// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12A088_H
#define GAME_CLASS_12A088_H
#include "game/gen/class_12bbc0.h"

class class_12da78;

class class_12a088 : public class_12bbc0 {	// size 0xee8
public:
	char unk_ed8[8];
	class_12da78 *field_ee0;	// 0xee0
	char unk_ee4[3];
	bool field_ee7;	// 0xee7
	class_12a088();
	virtual ~class_12a088();
	virtual const char *get_default_name();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual void vf_186();
	virtual int vf_204();
	virtual void vf_206();
	virtual void vf_214() = 0;	// slot 214
	virtual void vf_215() = 0;	// slot 215
};

#endif
