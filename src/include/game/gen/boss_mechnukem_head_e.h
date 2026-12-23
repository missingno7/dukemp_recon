// boss_mechnukem_head: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_MECHNUKEM_HEAD_E_H
#define GAME_BOSS_MECHNUKEM_HEAD_E_H
#include "game/gen/actor_mover_e.h"
#include "game/electric_finger.h"

class actor_proj_mduke_ray_e;
class area_damage_e;
class boss_mechnukem_e;
class electric_effect_t;
class jet_exhaust_e;
class mover_elect_e;

// A sound of the definition file, "group;file".
struct boss_sound_t {	// size 0x8
	unsigned char group;	// 0x0, check value of the name of the group
	const char *file;	// 0x4
};

// Skinned copy of a part of the model, covered by an electric effect.
struct boss_part_t {	// size 0xc
	vec3_t *data;	// 0x0, positions, normals and indices
	int size;	// 0x4
	int index;	// 0x8
};

extern const char *classname_boss_mechnukem_head;

class boss_mechnukem_head_e : public actor_mover_e {	// size 0x1140
public:
	pin_t cockpit_open;	// 0xb1c
	pin_t cockpit_close;	// 0xb84
	pin_t charge_rays;	// 0xbec
	pin_t start;	// 0xc54
	pin_t start_final_trans;	// 0xcbc
	pin_t start_final;	// 0xd24
	pin_t dead;	// 0xd8c
	pin_t special_wanted;	// 0xdf4
	pin_t special_ready;	// 0xe5c
	pin_t special_finished;	// 0xec4
	def_obj_t *def;	// 0xf2c
	boss_mechnukem_e *torso;	// 0xf30
	electric_finger_t *finger;	// 0xf34
	actor_proj_mduke_ray_e *left_ray;	// 0xf38
	actor_proj_mduke_ray_e *right_ray;	// 0xf3c
	jet_exhaust_e *jets[3];	// 0xf40
	int state;	// 0xf4c: 0 waits, 1 hangs on the crane, 2 breaks free, 3 hovers, 4 joins the torso, 5 the torso walks, 6 final fight, 7 dies, 8 dead
	int last_state;	// 0xf50
	mover_elect_e *linked;	// 0xf54, platform that is under current
	mover_elect_e *platform;	// 0xf58, platform that the player stands on
	electric_effect_t *effects[32];	// 0xf5c
	boss_part_t *parts[32];	// 0xfdc
	int effect_count;	// 0x105c
	float electrified;	// 0x1060, seconds left
	vptrlist_t sounds;	// 0x1064, of boss_sound_t
	snd_element_t *channels[4];	// 0x1078
	snd_element_t *electrified_sound;	// 0x1088
	area_damage_e *target;	// 0x108c, of the rays
	float health;	// 0x1090
	float rocket_time;	// 0x1094
	float torpedo_time;	// 0x1098
	float link_time;	// 0x109c
	float move_time;	// 0x10a0
	float torpedo_delay;	// 0x10a4
	int unk_10a8;	// 0x10a8
	int unk_10ac;	// 0x10ac
	float state_time;	// 0x10b0
	float special_time;	// 0x10b4
	int special_stage;	// 0x10b8
	float ray_charge;	// 0x10bc
	int move_state;	// 0x10c0: 1 goes home to link with the torso, 2 leaves the stage
	float link_health;	// 0x10c4
	float break_time;	// 0x10c8
	vec3_t goal;	// 0x10cc
	vec3_t sway;	// 0x10d8
	vec3_t sway_rotation;	// 0x10e4
	float sway_scale;	// 0x10f0
	float taunt_time;	// 0x10f4
	bool rocket_pending;	// 0x10f8
	bool attached;	// 0x10f9, to the torso
	skmod_model_t *villain;	// 0x10fc
	skmod_anim_data_t *villain_idle;	// 0x1100
	skmod_anim_data_t *villain_taunt;	// 0x1104
	int unk_1108;	// 0x1108
	skmod_anim_t *villain_anim;	// 0x110c
	snd_element_t *lucky_shot;	// 0x1110
	snd_element_t **torpedo_voices;	// 0x1114, two
	skmod_anim_data_t **anim_data;	// 0x1118, six
	skmod_anim_t *anims[2];	// 0x111c
	int cur_anim;	// 0x1124
	entity_base_t *last_owner;	// 0x1128, before it was attached to the torso
	float link_frequency;	// 0x112c
	float elect_frequency;	// 0x1130
	float cancel_link;	// 0x1134
	float stage_health0;	// 0x1138
	float stage_health1;	// 0x113c
	boss_mechnukem_head_e();
	virtual ~boss_mechnukem_head_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_rotation; }
	virtual const char *get_classname() { return classname_boss_mechnukem_head; }
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_draw_3d(edit_draw_state_t, const vec3_t &, const vec3_t &);
	virtual const char *get_default_name() { return classname_boss_mechnukem_head; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void update_local_transforms();
	virtual void touch(colldesc_t *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void load_model();
	double get_tdelta() const { return server->loc_tdelta; }	// existence and name inferred, as in mechnukem_crane_e: 0x3e20
	void set_state(int new_state);	// 0x2cd0
	void start_fight();	// 0x30d0
	void check_pins();	// 0x3100
	void play_sound(int channel, const char *group, bool loop);	// 0x31c0
	void stop_sound(int channel);	// 0x32b0
	void charge();	// 0x3590
	void run_rigging();	// 0x3610
	void run_break();	// 0x3990
	void run_hover();	// 0x3e20
	void run_link();	// 0x4220
	void run_transition();	// 0x4410
	void run_final();	// 0x44c0
	void run_death();	// 0x4670
	void update_link();	// 0x48c0
	void set_platform(mover_elect_e *new_platform);	// 0x4a80
	void choose_goal();	// 0x4a90
	vec3_t get_home();	// 0x4bf0, where it fits on the torso
	bool is_near(vec3_t pos, float speed, bool with_height);	// 0x4c80, one frame away
	void update_anim();	// 0x4d10
	void update_villain();	// 0x4d60
	void update_health_bar();	// 0x4f30
	void start_rocket();	// 0x5040
	void launch_rocket();	// 0x5060
	void launch_torpedo();	// 0x51e0
	void aim_rays();	// 0x5340
	void stop_rays();	// 0x55e0
	void explode(const vec3_t &pos, int debris_count);	// 0x5610
	void create_effects();	// 0x60b0
	void free_effects();	// 0x6460
	void set_target(area_damage_e *area, bool active);	// 0x64c0
	void play_anim(int number, bool loop, bool blend);	// 0x64f0
	static evalue_def_t evd_rotation;
	static evalue_def_t *last_evalue_def() { return &evd_rotation; }
};

#endif
