// area_cold: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_AREA_COLD_E_H
#define GAME_AREA_COLD_E_H
#include "game/game_types.h"
#include "game/gen/class_138a88.h"

class actor_player_e;
extern const char *classname_area_cold;

class area_cold_e : public class_138a88 {	// size 0xc5c
public:
	sprite_t breath[8];	// 0xaf4
	c_item_t *breath_shader;	// 0xc54
	float breath_delay;	// 0xc58
	area_cold_e();
	virtual ~area_cold_e();
	virtual const char *get_classname() { return classname_area_cold; }
	virtual const char *get_default_name() { return classname_area_cold; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_111(actor_player_e *player);
};

#endif
