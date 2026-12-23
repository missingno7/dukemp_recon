// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12C288_H
#define GAME_CLASS_12C288_H
#include "game/gen/class_12b838.h"

class class_12c288 : public class_12b838 {	// size 0xef0
public:
	vec3_t rotation;	// 0xee0, direction of flight
	bool field_eec;	// 0xeec, turns only around the vertical axis
	class_12c288();
	virtual ~class_12c288();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_106(unsigned char message);
	virtual void vf_148();
	virtual void vf_155();
	virtual bool vf_181(const vec3_t *point);
	virtual void vf_182(const vec3_t &point);
	virtual void vf_183(float speed);
	virtual vec3_t vf_184(int index);
	virtual void vf_214(float speed);	// slot 214
	virtual void vf_215(float forward, float up);	// slot 215
};

#endif
