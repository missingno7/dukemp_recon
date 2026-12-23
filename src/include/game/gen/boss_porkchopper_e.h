// boss_porkchopper: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_PORKCHOPPER_E_H
#define GAME_BOSS_PORKCHOPPER_E_H
#include "game/gen/actor_mover_e.h"
#include "game/boss_types.h"
#include "game/api.h"

extern const char *classname_boss_porkchopper;

class actor_player_e;
class boss_porkchopper_child_e;
class free_light_e;
class lens_flare_e;
class particle_jetwash_e;
class spawner_entity_e;
class utility_track_e;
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
	CHOPPER_WAIT,
	CHOPPER_FLY_IN,
	CHOPPER_FIGHT,
	CHOPPER_LEAVE
};

enum {	// names ours
	CHOPPER_ANIM_IDLE,
	CHOPPER_ANIM_FLY,
	CHOPPER_ANIM_LADDER,
	CHOPPER_ANIM_LEAN_LEFT,
	CHOPPER_ANIM_LEAN_RIGHT,
	CHOPPER_ANIM_LEAN_NONE,
	CHOPPER_ANIM_6,
	CHOPPER_ANIM_7,
	CHOPPER_ANIM_DOOR_OPEN,
	CHOPPER_ANIM_DOOR_CLOSE,
	CHOPPER_ANIM_DAMAGE,
	CHOPPER_ANIM_VULCAN,
	NUM_CHOPPER_ANIMS
};

class boss_porkchopper_e : public actor_mover_e {	// size 0x1848
public:
	boss_anim_t anims[NUM_CHOPPER_ANIMS];	// 0xb20
	float track_speed;	// 0x1420
	float speed_max;	// 0x1424
	float speed_min;	// 0x1428
	vec3_t track_dir;	// 0x142c
	utility_track_e *track;	// 0x1438
	utility_track_e *own_track;	// 0x143c
	float track_time;	// 0x1440
	int track_point;	// 0x1444
	int track_step;	// 0x1448
	vec3_t start;	// 0x144c
	bool field_1458;	// 0x1458
	bool jetwash_on;	// 0x1459
	bool started;	// 0x145a, saved
	float health;	// 0x145c
	float max_health;	// 0x1460
	float health_part;	// 0x1464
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
	float door_open_time;	// 0x14a8
	float door_opened;	// 0x14ac
	bool door_open;	// 0x14b0
	bool wing_flash;	// 0x14b1
	bool engine_flash;	// 0x14b2
	float wing_lost_health;	// 0x14b4
	bool field_14b8;	// 0x14b8
	bool field_14b9;	// 0x14b9
	bool field_14ba;	// 0x14ba
	bool field_14bb;	// 0x14bb
	int drop_pig_num;	// 0x14bc
	int field_14c0;	// 0x14c0
	int rider_count;	// 0x14c4
	vptrlist_t riders;	// 0x14c8, of class_129cd8
	int rocket_num;	// 0x14dc
	int rocket_num2;	// 0x14e0
	int rockets;	// 0x14e4
	int rockets_fired;	// 0x14e8
	bool rockets_done;	// 0x14ec
	float rocket_time;	// 0x14f0
	float rocket_speed;	// 0x14f4
	float rocket_radius;	// 0x14f8
	float rocket_damage;	// 0x14fc
	float rocket_latency;	// 0x1500
	vec3_t rocket_target;	// 0x1504
	float rocket_fall_time;	// 0x1510
	vec3_t *rocket_offsets;	// 0x1514
	float rocket_spacing;	// 0x1518
	int seat_count;	// 0x151c
	int *seat_bones;	// 0x1520
	bool field_1524;	// 0x1524
	bool field_1525;	// 0x1525
	float lean;	// 0x1528
	float lean_wanted;	// 0x152c
	float vulcan_damage;	// 0x1530
	float vulcan_health;	// 0x1534
	float vulcan_max_health;	// 0x1538
	float vulcan_spinup;	// 0x153c
	float vulcan_fire_start;	// 0x1540
	float vulcan_last_shot;	// 0x1544
	bool vulcan_spinning;	// 0x1548
	bool vulcan_fire;	// 0x1549
	float vulcan_spinup_time;	// 0x154c
	float vulcan_spindown_time;	// 0x1550
	float vulcan_fire_for_time_hb;	// 0x1554
	float vulcan_fire_tween_time_hb;	// 0x1558
	float vulcan_angle;	// 0x155c
	float vulcan_angle_wanted;	// 0x1560
	float vulcan_rotate_speed;	// 0x1564
	void *vulcan_pose;	// 0x1568
	skmod_anim_t *vulcan_pose_anim;	// 0x156c
	bool vulcan_vulnerable;	// 0x1570
	float vulcan_aim_time;	// 0x1574
	float vulcan_freeze_time;	// 0x1578
	float vulcan_freeze_end;	// 0x157c
	float vulcan_rps;	// 0x1580
	float vulcan_shot_time;	// 0x1584
	bool vulcan_shot;	// 0x1588
	float vulcan_lost_time;	// 0x158c
	float vulcan_revive_time;	// 0x1590
	vec3_t muzzle;	// 0x1594
	vec3_t muzzle_dir;	// 0x15a0
	actor_player_e *player;	// 0x15ac
	spawner_entity_e *spawner;	// 0x15b0
	class_129cd8 *field_15b4;	// 0x15b4
	boss_porkchopper_child_e *vulcan;	// 0x15b8
	boss_porkchopper_child_e *wing;	// 0x15bc
	boss_porkchopper_child_e *engine;	// 0x15c0
	def_obj_t *def;	// 0x15c4
	chopper_part_t parts[NUM_CHOPPER_PARTS];	// 0x15c8
	pin_t connect_duke;	// 0x1600
	pin_t spotlight_on;	// 0x1668
	pin_t dead;	// 0x16d0
	particle_jetwash_e *jetwash;	// 0x1738
	lens_flare_e *spotlight_flare;	// 0x173c
	free_light_e *spotlight;	// 0x1740
	skmod_model_t *flare_model;	// 0x1744
	actor_debris_e *shells;	// 0x1748
	actor_debris_e *sparks;	// 0x174c
	free_light_e *muzzle_light;	// 0x1750
	float muzzle_light_time;	// 0x1754
	int muzzle_light_state;	// 0x1758
	vec3_t muzzle_light_pos;	// 0x175c
	float field_1768;	// 0x1768
	float field_176c;	// 0x176c
	int field_1770;	// 0x1770
	int field_1774;	// 0x1774
	vptrlist_t drops;	// 0x1778, of boss_drop_t
	int drop_number;	// 0x178c
	skmod_model_t *villain;	// 0x1790
	skmod_anim_data_t *villain_taunt_data;	// 0x1794
	skmod_anim_data_t *villain_laser_data;	// 0x1798
	skmod_anim_data_t *villain_idle_data;	// 0x179c
	skmod_anim_t *villain_anim;	// 0x17a0
	int villain_state;	// 0x17a4
	bool villain_taunting;	// 0x17a8
	bool villain_taunted;	// 0x17a9
	bool villain_shooting;	// 0x17aa
	bool villain_shot;	// 0x17ab
	float duke_near_time;	// 0x17ac
	float villain_hit_time;	// 0x17b0
	float villain_end_time;	// 0x17b4
	float villain_laser_time;	// 0x17b8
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
	snd_element_t *idle_sound;	// 0x17e8
	snd_element_t *damage_idle_sound;	// 0x17ec
	snd_element_t *fire_vulcan_sound;	// 0x17f0
	snd_element_t *windup_vulcan_sound;	// 0x17f4
	snd_element_t *fire_vulcan_end_sound;	// 0x17f8
	snd_element_t *fire_rocket_sound;	// 0x17fc
	snd_element_t *door_open_sound;	// 0x1800
	snd_element_t *door_close_sound;	// 0x1804
	snd_element_t *ladder_unfurl_sound;	// 0x1808
	snd_element_t *lose_wing_sound;	// 0x180c
	snd_element_t *lose_part_sound;	// 0x1810
	snd_element_t *voice_lose_him;	// 0x1814
	snd_element_t *voice_vulcan_repaired;	// 0x1818
	snd_element_t *voice_go_go_go;	// 0x181c
	snd_element_t *voice_get_him;	// 0x1820
	snd_element_t *voice_taunt1;	// 0x1824, never loaded
	snd_element_t *voice_taunt2;	// 0x1828
	snd_element_t *pig_fall_sound;	// 0x182c
	snd_element_t *voice_swipe1;	// 0x1830
	snd_element_t *voice_swipe2;	// 0x1834
	snd_element_t *voice_swipe_drop_ammo;	// 0x1838
	snd_element_t *voice_rocket_broken;	// 0x183c
	snd_element_t *voice_unstoppable;	// 0x1840
	snd_element_t *cgd_sound;	// 0x1844
	double get_time() const { return server->loc_time; }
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
	void start_villain_laser();
	void start_villain_idle();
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
	virtual void vf_131(matrix_t *m);	// slot 131, looks along the track
	void set_flash(bool on_wing, bool on_engine);	// 0x8c10
	void animate(double elapsed);	// 0x9a80
	void fly_in(double elapsed);	// 0xa840
	void fight(double elapsed);	// 0xa990
	void leave(double elapsed);	// 0xc4c0
	void aim_vulcan();	// 0xcab0
	void fire_rocket(bool aim, bool from_above, int n, bool last);	// 0xd5e0
	void sub_db90(int new_state, char *track_name);
	void trace_jetwash();	// 0x101b0
	void set_villain(int state);	// 0x10370
	void set_door(bool open);	// 0x10690
	void drop_ammo(vec3_t position, float duration, bool from_door);	// 0x10990
	void play_damage_anim(float a1);	// 0xa700
};

#endif
