// punch_flash: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PUNCH_FLASH_E_H
#define GAME_PUNCH_FLASH_E_H
#include "game/game.h"

extern const char *classname_punch_flash;

class punch_flash_e : public object_e {	// size 0xa4c
public:
	c_item_t *field_a14;	// 0xa14
	char unk_a18[16];
	float field_a28;	// 0xa28
	char unk_a2c[24];
	snd_element_t *field_a44;	// 0xa44
	bool field_a48;	// 0xa48
	punch_flash_e();
	virtual ~punch_flash_e();
	virtual const char *get_classname() { return classname_punch_flash; }
	virtual const char *get_default_name() { return classname_punch_flash; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
};

#endif
