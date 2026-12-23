// boss_porkchopper: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_PORKCHOPPER_E_H
#define GAME_BOSS_PORKCHOPPER_E_H
#include "game/gen/actor_mover_e.h"
#include "game/boss_types.h"
#include "game/api.h"

extern const char *classname_boss_porkchopper;

class class_137378;
class class_129cd8;
class actor_debris_e;
class particles_e;

// What flies off when a part of the helicopter breaks; name ours.
struct chopper_part_t {	// size 0x8
	actor_debris_e *debris;	// 0x0
	particles_e *smoke;	// 0x4
};

enum {	// names ours
	PART_ENGINE,
	PART_WING,
	PART_GUN,
	PART_ENGINE_AUX1,
	PART_ENGINE_AUX3,
	PART_PIGDROP,
	PART_ENGINE_AUX2,
	NUM_CHOPPER_PARTS
};

enum {	// names ours
	CHOPPER_ANIM_DAMAGE = 10,
	NUM_CHOPPER_ANIMS = 12
};

class boss_porkchopper_e : public actor_mover_e {	// size 0x1848
public:
	boss_anim_t anims[NUM_CHOPPER_ANIMS];	// 0xb20
	char unk_1420[12];
	int field_142c;	// 0x142c
	int field_1430;	// 0x1430
	int field_1434;	// 0x1434
	char unk_1438[36];
	float health;	// 0x145c
	char unk_1460[8];
	bool vulnerable;	// 0x1468
	int vulcan_state;	// 0x146c
	float wing_bp1_health;	// 0x1470, the part breaks below it
	bool wing_bp1_broken;	// 0x1474
	float wing_bp2_health;	// 0x1478
	bool wing_bp2_broken;	// 0x147c
	float wing_bp3_health;	// 0x1480
	bool wing_bp3_broken;	// 0x1484
	float wing_bp4_health;	// 0x1488
	bool wing_bp4_broken;	// 0x148c
	float engine_bp1_health;	// 0x1490
	bool engine_bp1_broken;	// 0x1494
	float engine_bp2_health;	// 0x1498
	bool engine_bp2_broken;	// 0x149c
	float engine_bp3_health;	// 0x14a0
	bool engine_bp3_broken;	// 0x14a4
	bool gun_bp1_broken;	// 0x14a5
	bool gun_bp2_broken;	// 0x14a6
	char unk_14a8[12];
	float wing_lost_health;	// 0x14b4
	char unk_14b8[4];
	int field_14bc;	// 0x14bc
	char unk_14c0[4];
	int rider_count;	// 0x14c4
	vptrlist_t riders;	// 0x14c8, of class_129cd8
	char unk_14dc[64];
	int seat_count;	// 0x151c
	int *seat_bones;	// 0x1520
	char unk_1524[16];
	float vulcan_health;	// 0x1534
	float vulcan_max_health;	// 0x1538
	char unk_153c[13];
	bool field_1549;	// 0x1549
	char unk_154a[38];
	bool vulcan_vulnerable;	// 0x1570
	char unk_1574[4];
	float vulcan_freeze_time;	// 0x1578
	float vulcan_freeze_end;	// 0x157c
	char unk_1580[12];
	float vulcan_lost_time;	// 0x158c
	char unk_1590[28];
	class_137378 *field_15ac;	// 0x15ac
	char unk_15b0[4];
	class_129cd8 *field_15b4;	// 0x15b4
	entity_t *field_15b8[3];	// 0x15b8, the boss_porkchopper_child objects: vulcan, wing, engine
	def_obj_t *def;	// 0x15c4
	chopper_part_t parts[NUM_CHOPPER_PARTS];	// 0x15c8
	char unk_1600[376];
	vptrlist_t drops;	// 0x1778, of boss_drop_t
	char unk_178c[48];
	int bone_engine_spawn;	// 0x17bc
	int bone_vulcan_spawn;	// 0x17c0
	int bone_wing_spawn;	// 0x17c4
	int bone_windshield_spawn;	// 0x17c8
	int bone_fuselage_rear_spawn;	// 0x17cc
	int bone_fuselage_front_spawn;	// 0x17d0
	int bone_rear_stab_spawn;	// 0x17d4
	int bone_parent_vulcan;	// 0x17d8
	int bone_bullet_spawn;	// 0x17dc
	float sound_near;	// 0x17e0
	float sound_far;	// 0x17e4
	char unk_17e8[36];
	snd_element_t *lose_wing_sound;	// 0x180c
	snd_element_t *lose_part_sound;	// 0x1810
	char unk_1814[52];
	void get_seat(int i, vec3_t *pos, matrix_t *m)
	{
		skmod_get_bone_transform(model_inst, seat_bones[i], m);
		pos->set(0.0f, 0.0f, 0.0f);
		m->mult_point(pos);
	}
	void start_anim(int n)
	{
		anims[n].anim = skmod_add_animation(anims[n].model, anims[n].data);
		skmod_set_anim_parm(anims[n].model, anims[n].anim, 3, anims[n].loops);
		skmod_anim_priority(anims[n].model, anims[n].anim, anims[n].priority);
		skmod_set_anim_parm(anims[n].model, anims[n].anim, 4, anims[n].weight);
		skmod_set_anim_parm(anims[n].model, anims[n].anim, 5, anims[n].ease_in);
		skmod_set_anim_parm(anims[n].model, anims[n].anim, 6, anims[n].ease_in_time);
		skmod_set_anim_parm(anims[n].model, anims[n].anim, 7, anims[n].ease_out);
		skmod_set_anim_parm(anims[n].model, anims[n].anim, 8, anims[n].ease_out_time);
		anims[n].active = true;
	}
	boss_porkchopper_e();
	virtual ~boss_porkchopper_e();
	virtual const char *get_classname() { return classname_boss_porkchopper; }
	virtual const char *get_default_name() { return classname_boss_porkchopper; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void touch(colldesc_t *);
	virtual vec3_t vf_100();
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void load_model();
	virtual void vf_131(int a1);	// slot 131
	void sub_db90(int a1, char *a2);
	void play_damage_anim(float a1);	// 0xa700
};

#endif
