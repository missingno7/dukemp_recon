// punch_flash: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PUNCH_FLASH_E_H
#define GAME_PUNCH_FLASH_E_H
#include "game/game.h"
#include "game/game_types.h"

extern const char *classname_punch_flash;

class punch_flash_e : public object_e {	// size 0xa4c
public:
	c_item_t *shader;	// 0xa14
	sprite_t sprite;	// 0xa18, its size runs down with time
	snd_element_t *sound;	// 0xa44
	bool played;	// 0xa48
	punch_flash_e();
	virtual ~punch_flash_e();
	virtual const char *get_classname() { return classname_punch_flash; }
	virtual const char *get_default_name() { return classname_punch_flash; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	void set_sound(const char *name);
};

#endif
