// boss_queenroach: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_QUEENROACH_E_H
#define GAME_BOSS_QUEENROACH_E_H
#include "game/gen/actor_mover_e.h"
#include "game/boss_types.h"

extern const char *classname_boss_queenroach;

class actor_player_e;
class actor_proj_qr_barrel_e;
class utility_track_e;

enum { QR_STATE_WAIT, QR_STATE_CHASE, QR_STATE_TRAIN };

enum {
	QR_ANIM_IDLE, QR_ANIM_PAIN, QR_ANIM_SWIPE_HIGH, QR_ANIM_SWIPE_LOW, QR_ANIM_THROW_LOW, QR_ANIM_THROW_HIGH, QR_ANIM_SPIT,
	QR_ANIM_RUN, QR_ANIM_RUN_SPIT, QR_ANIM_DERAIL, QR_ANIM_RUN_PAIN, QR_ANIM_11, QR_ANIM_LUNGE, QR_ANIM_LEAP_SWIPE, QR_ANIM_DEATH, QR_ANIM_COUNT
};

class boss_queenroach_e : public actor_mover_e {	// size 0x1a50
public:
	int unk_b1c;	// 0xb1c
	boss_anim_t anims[QR_ANIM_COUNT];	// 0xb20
	float track_speed;	// 0x1660
	vec3_t track_dir;	// 0x1664
	utility_track_e *track;	// 0x1670
	int field_1674;	// 0x1674
	float track_time;	// 0x1678
	int track_point;	// 0x167c
	int track_step;	// 0x1680
	vec3_t start;	// 0x1684
	float health;	// 0x1690
	float max_health;	// 0x1694
	float health_part;	// 0x1698
	float chase_health;	// 0x169c, the chase ends below it
	float car1_health;	// 0x16a0, the first car derails below it
	float car2_health;	// 0x16a4
	float car3_health;	// 0x16a8
	float car4_health;	// 0x16ac
	bool car1_lost;	// 0x16b0
	bool car2_lost;	// 0x16b1
	bool car3_lost;	// 0x16b2
	bool car4_lost;	// 0x16b3
	bool moving;	// 0x16b4, on the track
	bool dying;	// 0x16b5
	bool last_track;	// 0x16b6
	bool fighting;	// 0x16b7
	bool vulnerable;	// 0x16b8
	bool finished;	// 0x16b9
	bool derailing;	// 0x16ba
	bool dead_anim;	// 0x16bb
	bool started;	// 0x16bc, saved
	float attack_latency;	// 0x16c0
	float attack_start;	// 0x16c4
	float next_attack;	// 0x16c8
	int state;	// 0x16cc
	bool attacking;	// 0x16d0
	bool swiping;	// 0x16d1
	bool throwing;	// 0x16d2
	bool spitting;	// 0x16d3
	float touch_damage;	// 0x16d4
	float swipe_time_high;	// 0x16d8
	float swipe_time_low;	// 0x16dc
	float swipe_time;	// 0x16e0
	bool swiped;	// 0x16e4
	float near_range_squared;	// 0x16e8
	float swipe_damage;	// 0x16ec
	float barrel_spawn_time_h;	// 0x16f0
	float barrel_switch_time_h;	// 0x16f4
	float barrel_release_time_h;	// 0x16f8
	float barrel_spawn_time_l;	// 0x16fc
	float barrel_switch_time_l;	// 0x1700
	float barrel_release_time_l;	// 0x1704
	float barrel_spawn_time;	// 0x1708
	bool barrel_spawned;	// 0x170c
	float barrel_switch_time;	// 0x1710
	bool barrel_switched;	// 0x1714
	float barrel_release_time;	// 0x1718
	bool barrel_released;	// 0x171c
	float barrel_damage;	// 0x1720
	float spit_time;	// 0x1724
	bool spit_done;	// 0x1728
	int spit_bone_index;	// 0x172c
	float spit_damage;	// 0x1730
	float derail_duration;	// 0x1734
	float derail_end;	// 0x1738
	int pelvis_bone_index;	// 0x173c
	dstring_t car_name;	// 0x1740
	vec3_t swipe_from_high[2];	// 0x1744
	vec3_t swipe_from_low[4];	// 0x175c
	vec3_t push_velocity;	// 0x178c
	vec3_t swipe_to_high[2];	// 0x1798
	vec3_t swipe_to_low[4];	// 0x17b0
	vec3_t high_vel;	// 0x17e0
	vec3_t low_vel;	// 0x17ec
	vec3_t spit_off;	// 0x17f8
	vec3_t high_off;	// 0x1804
	vec3_t low_off;	// 0x1810
	vec3_t runspit_off;	// 0x181c
	vec3_t bound_center;	// 0x1828
	actor_player_e *player;	// 0x1834
	def_obj_t *def;	// 0x1838
	const char *barrel_script;	// 0x183c
	const char *acid_script;	// 0x1840
	const char *barrel_bone;	// 0x1844
	const char *hr_hand_bone;	// 0x1848
	const char *hl_hand_bone;	// 0x184c
	const char *ll_hand_bone;	// 0x1850
	const char *hl_shoulder_bone;	// 0x1854
	const char *spit_bone;	// 0x1858
	actor_proj_qr_barrel_e *barrel;	// 0x185c
	pin_t open_eyes;	// 0x1860
	pin_t run_2_death;	// 0x18c8
	pin_t dead;	// 0x1930
	pin_t start_derail;	// 0x1998
	vptrlist_t drops;	// 0x1a00, of boss_drop_t
	int drop_number;	// 0x1a14
	float sound_near;	// 0x1a18
	float sound_far;	// 0x1a1c
	snd_element_t *ambient_sound;	// 0x1a20
	snd_element_t *idle_sound[2];	// 0x1a24
	snd_element_t *hiss_sound[2];	// 0x1a2c
	snd_element_t *swipe_sound;	// 0x1a34
	snd_element_t *spit_sound;	// 0x1a38
	snd_element_t *pain_sound;	// 0x1a3c
	snd_element_t *step_sound;	// 0x1a40
	snd_element_t *leap_swipe_sound;	// 0x1a44
	snd_element_t *lunge_sound;	// 0x1a48
	snd_element_t *swipe_hit_sound;	// 0x1a4c
	boss_queenroach_e();
	virtual ~boss_queenroach_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_boss_queenroach; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual const char *get_default_name() { return classname_boss_queenroach; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual vec3_t vf_94(float *radius);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_102(int a1, float a2, const vec3_t &a3, object_e *a4, entity_t *a5);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_puss.sc"; }
	virtual void load_model();
	virtual void vf_131(double elapsed);	// slot 131
	double get_time() const { return server->loc_time; }
	void start_anim(int n)	// 0xda60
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
	void chase(double elapsed);
	void fight_on_train(double elapsed);
	void begin_swipe(bool high);
	void swipe();
	void begin_throw(bool high);
	void throw_barrel();
	void begin_spit();
	void spit();
	void begin_leap_swipe();
	void leap_swipe();
	void begin_run_spit();
	void run_spit();
	void set_state(int new_state, const char *track_name);
	void drop_ammo(vec3_t position, float duration);
	void remove_drops();
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
