// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_129CD8_H
#define GAME_CLASS_129CD8_H
#include "game/gen/class_12bbc0.h"
#include "game/particle_system.h"

class boss_porkchopper_e;
class actor_debris_e;

// The attacks a pigoid goes through in turn; names ours.
struct pigoid_attack_t {	// size 0x8
	bool kneel;	// 0x0
	int shots;	// 0x4
};

class pigoid_attacks_t {	// size 0x60
public:
	enum { MAX_ATTACKS = 10 };
	pigoid_attack_t list[MAX_ATTACKS];	// 0x0
	int shots;	// 0x50, left of the current attack
	bool burst;	// 0x54
	bool kneel;	// 0x55
	bool again;	// 0x56
	int count;	// 0x58
	int current;	// 0x5c
	pigoid_attacks_t()
	{
		for (int i = 0; i < MAX_ATTACKS; i++) {
			list[i].kneel = false;
			list[i].shots = 1;
		}
		current = 0;
		count = 1;
		shots = 1;
		burst = false;
		kneel = false;
		again = false;
	}
	void select(int i)
	{
		current = i < 0 ? 0 : i < MAX_ATTACKS ? i : MAX_ATTACKS - 1;
		shots = list[current].shots;
		if (shots > 1)
			burst = true;
		else
			burst = false;
		again = false;
		kneel = list[current].kneel;
	}
	void next()
	{
		if (--shots > 0) {
			again = true;
		} else {
			current++;
			if (current >= count)
				current = 0;
			select(current);
		}
	}
};

struct pigoid_hit_t {	// size 0xc
	entity_t *entity;	// 0x0
	const colldesc_t *desc;	// 0x4
	float dist;	// 0x8, squared
};

class class_129cd8 : public class_12bbc0 {	// size 0x135c
public:
	boss_porkchopper_e *chopper;	// 0xee0, the helicopter this one rides on
	bool seat_moved;	// 0xee4
	pigoid_hit_t hits[3];	// 0xee8, what is in the line of fire
	int hit_count;	// 0xf0c
	particle_system_t pee;	// 0xf10
	float gravity_scale;	// 0x11d8
	vec3_t pee_gravity;	// 0x11dc
	float next_drop_time;	// 0x11e8
	snd_element_t *fire_sound;	// 0x11ec
	snd_element_t *cock_sound;	// 0x11f0
	pigoid_attacks_t attacks;	// 0x11f4
	float muzzle_low;	// 0x1254, kneeling
	float muzzle_high;	// 0x1258
	float muzzle_y;	// 0x125c
	float notice_time;	// 0x1260
	bool noticed;	// 0x1264
	bool riding;	// 0x1265
	bool jumped;	// 0x1266
	bool from_chopper;	// 0x1267
	bool landed;	// 0x1268
	actor_debris_e *casing;	// 0x126c
	vec3_t casing_offset;	// 0x1270
	vec3_t casing_offset_high;	// 0x127c
	vec3_t casing_offset_low;	// 0x1288, kneeling
	float casing_side;	// 0x1294
	c_item_t *flash_shader;	// 0x1298
	vec3_t flash_vertices[6];	// 0x129c
	vec2_t flash_uv[6];	// 0x12e4
	unsigned long flash_colors[6];	// 0x1314
	bool flash;	// 0x132c
	float flash_alpha;	// 0x1330
	float flash_rate;	// 0x1334
	vec3_t flash_position_high;	// 0x1338
	vec3_t flash_position_low;	// 0x1344, kneeling
	vec3_t flash_position;	// 0x1350
	static int attack_counter;	// 0x17f684
	static monst_anim_set_t anims;	// 0x17f688
	class_129cd8();
	virtual ~class_129cd8();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void touch(colldesc_t *);
	virtual void vf_147();
	virtual void vf_148();
	virtual void vf_149();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_154();
	virtual void vf_168();
	virtual void vf_170();
	virtual void vf_175();
	virtual void vf_179();
	virtual bool vf_180();
	virtual void vf_190(const monst_alert_t *alert);
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual void vf_193();
	virtual bool vf_195();
	virtual bool vf_196();
	virtual void vf_199(int anim);
	virtual const char *vf_204() { return "pigoid_anims"; }
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206() { return &anims; }
	virtual void vf_207(int event, const monst_event_t *data);
	virtual bool vf_214();	// slot 214
	virtual void vf_215(float now);	// slot 215
	virtual void vf_216();	// slot 216
	virtual void vf_217();	// slot 217
	void sub_24920();
	bool sub_25520();
	void sub_25bc0();
	void sub_25c40();
	void sub_25ff0(boss_porkchopper_e *new_chopper);
	void sub_26120();
};

#endif
