// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12DA78_H
#define GAME_CLASS_12DA78_H
#include "game/gen/class_12d858.h"
#include "game/game_types.h"

class class_12a088;

class class_12da78 : public class_12d858 {	// size 0xbd4
public:
	float frame_time;	// 0xb28
	char unk_b2c[4];
	int field_b30;	// 0xb30
	touch_ignore_t ignored[5];	// 0xb34
	char unk_b84[60];
	float damage;	// 0xbc0
	float field_bc4;	// 0xbc4
	char unk_bc8[8];
	int field_bd0;	// 0xbd0
	class_12da78();
	virtual ~class_12da78();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void touch(colldesc_t *);
	void sub_38fc0(tmatcher_t *a1);
	class_12da78 *sub_398a0();
	void sub_398b0(int a1, int a2);
	int sub_39920();
	void sub_39000(entity_t *entity, float time, bool a3, bool a4);
	void sub_39980(entity_t *a1);
	void sub_39bd0(class_12a088 *a1);
	void sub_44420();
};

#endif
