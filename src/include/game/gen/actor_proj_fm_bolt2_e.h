// actor_proj_fm_bolt2: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_FM_BOLT2_E_H
#define GAME_ACTOR_PROJ_FM_BOLT2_E_H
#include "game/gen/class_12da78.h"
#include "game/electric_finger.h"
#include "game/particle_system.h"

extern const char *classname_actor_proj_fm_bolt2;

class actor_proj_fm_bolt2_e : public class_12da78 {	// size 0x12e8
public:
	bool done;	// 0xbd4, it hit something
	c_item_t *flash_shader;	// 0xbd8
	vec3_t flash_vertices[6];	// 0xbdc
	vec2_t flash_uv[6];	// 0xc24
	unsigned long flash_colors[6];	// 0xc54
	bool flash;	// 0xc6c
	vec3_t flash_position;	// 0xc70
	float flash_alpha;	// 0xc7c
	float flash_rate;	// 0xc80
	float flash_time;	// 0xc84
	particle_system_t sparks;	// 0xc88
	electric_finger_t bolt;	// 0xf50
	int state;	// 0x12e4, 0 flying, 1 around the target, 2 fading
	actor_proj_fm_bolt2_e();
	virtual ~actor_proj_fm_bolt2_e();
	virtual const char *get_classname() { return classname_actor_proj_fm_bolt2; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	void remove();	// 0x3c820
	// The linker folded these with the copies of the other bolt.
	void update_flash();	// 0x3d460
	void draw_flash();	// 0x3d6c0
	void add_sparks(int count, vec3_t position);	// 0x3d850
};

#endif
