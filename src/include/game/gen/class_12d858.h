// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
// Base of everything that is shot or explodes; all names are ours.
#ifndef GAME_CLASS_12D858_H
#define GAME_CLASS_12D858_H

#include "game/gen/actor_mover_e.h"
#include "game/game_types.h"

class class_130c50;

class class_12d858 : public actor_mover_e {	// size 0xbd0
public:
	float spawn_time;	// 0xb1c
	float expire_time;	// 0xb20
	float now;	// 0xb24, server time of this frame
	float frame_time;	// 0xb28
	class_130c50 *weapon;	// 0xb2c, keeps a list of its projectiles
	class_137000 *shooter;	// 0xb30, keeps a list of its projectiles
	touch_ignore_t ignored[5];	// 0xb34
	char unk_b84[60];
	float damage;	// 0xbc0
	float damage_radius;	// 0xbc4
	float field_bc8;	// 0xbc8
	float field_bcc;	// 0xbcc
	class_12d858();
	virtual ~class_12d858();
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void apply_acceleration(const vec3_t &acceleration);
	virtual void vf_131(const char *key, float value) {}	// slot 131, sets a property by its name
	virtual void vf_132() {}	// slot 132
	virtual void vf_133(class_130c50 *new_weapon);	// slot 133
	virtual void vf_134(const vec3_t &velocity);	// slot 134
	virtual void vf_135(float radius, float amount, entity_t *skip);	// slot 135, damages everything around
	bool is_expired() const { return now >= expire_time; }	// existence and name inferred: 0x3c050
	void sub_38f70();
	void sub_38fc0(tmatcher_t *matcher);
	void sub_39000(entity_t *entity, float time, bool keep, bool forever);
	bool sub_39430(vec3_t from, vec3_t to, float offset, tmatcher_t *matcher);
	bool sub_39670(world_e *map, vec3_t pos, float radius_limit, float *nearest, vec3_t *center);
	bool sub_39860(entity_t *entity);
	class_137000 *sub_398a0();
	void sub_398b0(colldesc_t *desc, vec3_t *normal);
	entity_base_t *sub_39920();
	void sub_39980(class_137000 *new_shooter);
};

#endif
