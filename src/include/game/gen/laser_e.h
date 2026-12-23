// laser: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_LASER_E_H
#define GAME_LASER_E_H
#include "game/game.h"

extern const char *classname_laser;

class laser_e : public object_e {	// size 0xbc0
public:
	vec3_t target;	// 0xa14
	char shader[64];	// 0xa20
	int width;	// 0xa60
	bool start_active;	// 0xa64
	bool world_collide;	// 0xa65
	bool actor_collide;	// 0xa66
	pin_t obstructed;	// 0xa68
	pin_t world_obstructed;	// 0xad0
	pin_t active;	// 0xb38
	c_item_t *material;	// 0xba0: names from here on ours
	vec3_t *points;	// 0xba4
	vec2_t *texcoords;	// 0xba8
	unsigned short *indices;	// 0xbac
	vec3_t end;	// 0xbb0
	bool visible;	// 0xbbc
	laser_e();
	virtual ~laser_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_actor_collide; }
	virtual const char *get_classname() { return classname_laser; }
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual const char *get_default_name() { return classname_laser; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	static evalue_def_t evd_start_active, evd_shader, evd_target, evd_width, evd_world_collide, evd_actor_collide;
	static evalue_def_t *last_evalue_def() { return &evd_actor_collide; }
};

#endif
