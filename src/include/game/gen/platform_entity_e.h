// platform_entity: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_PLATFORM_ENTITY_E_H
#define GAME_PLATFORM_ENTITY_E_H
#include "game/gen/class_145ea0.h"

extern const char *classname_platform_entity;

enum platform_state_t {
	PLATFORM_WHOLE,
	PLATFORM_BREAKING,
	PLATFORM_BROKEN,
	PLATFORM_REPAIRING,
	PLATFORM_DROPPING
};

class platform_entity_e : public class_145ea0 {	// size 0xbb0
public:
	float destroy_time;	// 0xb08
	float repair_time;	// 0xb0c
	int fade_to;	// 0xb10
	bool drop_;	// 0xb14
	bool disappear;	// 0xb15
	bool start_active;	// 0xb16
	pin_t active;	// 0xb18
	int state;	// 0xb80: platform_state_t
	double state_time;	// 0xb88: start of the state
	bool dropped;	// 0xb90: not drawn until the repair
	vec3_t offset;	// 0xb94: of the picture, when it shakes and falls
	vec3_t velocity;	// 0xba0
	bool shown;	// 0xbac
	platform_entity_e();
	virtual ~platform_entity_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_platform_entity; }
	virtual const char *get_default_name() { return classname_platform_entity; }
	virtual void handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void touch(colldesc_t *);
	virtual void damage(object_e *, float);
	int start_breaking();	// 0xc1870: somebody stands on it or hits it
	void set_alpha(unsigned char alpha);	// 0xc18e0
	void shake(float amount);	// 0xc19c0
	void drop();	// 0xc1a50
	void reset();	// 0xc1b40
	static evalue_def_t evd_start_active, evd_destroy_time, evd_fade_to, evd_drop, evd_disappear, evd_repair_time, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
