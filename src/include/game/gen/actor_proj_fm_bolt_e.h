// actor_proj_fm_bolt: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PROJ_FM_BOLT_E_H
#define GAME_ACTOR_PROJ_FM_BOLT_E_H
#include "game/gen/class_12da78.h"
#include "game/effects.h"
#include "game/electric_finger.h"
#include "game/model_effect.h"
#include "game/particle_system.h"

extern const char *classname_actor_proj_fm_bolt;

class actor_proj_fm_bolt_e : public class_12da78 {	// size 0x1408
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
	vec3_t target_position;	// 0x12e8
	float radius;	// 0x12f4, of the sphere around the target on which the bolt ends
	bool single_bolt;	// 0x12f8, else the electricity covers the model of the target
	float target_time;	// 0x12fc
	float spark_time;	// 0x1300
	dstring_t spark_shader_name;	// 0x1304
	dstring_t flash_shader_name;	// 0x1308
	dstring_t finger_shader_name;	// 0x130c
	bool sparks_enabled;	// 0x1310
	float field_1314;	// 0x1314
	bool field_1318;	// 0x1318, wait for field_1314
	float spark_interval;	// 0x131c
	float move_time;	// 0x1320
	vec3_t start_offset;	// 0x1324
	vec3_t end_offset;	// 0x1330
	model_effect_part_t<electric_effect_t> parts[10];	// 0x133c
	int part_count;	// 0x1404
	actor_proj_fm_bolt_e();
	virtual ~actor_proj_fm_bolt_e();
	virtual const char *get_classname() { return classname_actor_proj_fm_bolt; }
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	void update_model();	// 0x3c050
	void update_single();	// 0x3c2e0
	void draw_model(const vec3_t &camera);	// 0x3c8c0
	void draw_single(const vec3_t &camera);	// 0x3c960
	void set_model();	// 0x3ca60
	void copy_parts();	// 0x3cdf0
	void random_on_sphere(vec3_t *position, float radius);	// 0xcac50, folded with that of electric_effect_t
	void remove();	// 0x3c820
	// The linker folded these with the copies of the other bolt.
	void update_flash();	// 0x3d460
	void draw_flash();	// 0x3d6c0
	void add_sparks(int count, vec3_t position);	// 0x3d850
};

#endif
