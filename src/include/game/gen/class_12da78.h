// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12DA78_H
#define GAME_CLASS_12DA78_H

#include "game/gen/class_12d858.h"

class class_12a088;

class class_12da78 : public class_12d858 {	// size 0xbd4
public:
	class_12a088 *field_bd0;	// 0xbd0, the monster that evades this projectile
	class_12da78();
	virtual ~class_12da78();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void touch(colldesc_t *);
	void sub_39ba0(class_12a088 *a1);
	void sub_39bd0(class_12a088 *a1);
	void sub_44420();
	bool sub_44670(entity_t *entity, const vec3_t &pos, vec4_t *normal, float *dist);
	bool sub_47680(entity_t *entity, vec3_t *pos, vec4_t *normal, float *dist);
};

#endif
