// actor_weap_prpg: layout and slots recovered by tools/classgen.py; all names of members are ours.
#ifndef GAME_ACTOR_WEAP_PRPG_E_H
#define GAME_ACTOR_WEAP_PRPG_E_H
#include "game/game_types.h"
#include "game/weapon_sounds.h"
#include "game/gen/class_131108.h"

extern const char *classname_actor_weap_prpg;

// Smoke at both ends of the tube
struct prpg_puff_t : public sprite_t {	// size 0x64
	vec3_t velocity;	// 0x2c
	float life;	// 0x38
	float shrink_speed;	// 0x3c
	int gray;	// 0x40: fades by its color, not by alpha
	float alpha;	// 0x44
	float fade_speed;	// 0x48
	float spin_speed;	// 0x4c
	float trail_time;	// 0x50
	vec3_t trail_pos;	// 0x54
	int kind;	// 0x60: 0 leaves a trail of puffs of kind 1
	prpg_puff_t()
	{
		rotation = 0.0f;
		uv0.set(0.0f, 0.0f);
		uv1.set(1.0f, 1.0f);
		next_sprite = 0;
	}
	~prpg_puff_t() {}
};

class actor_weap_prpg_e : public class_131108 {	// size 0x4944
public:
	char unk_bcc[4];
	bool fired;	// 0xbd0: the rocket leaves when `loaded' is set
	int attack_anim;	// 0xbd4: the following are variants of WPS_ATTACKING
	int up_attack_anim;	// 0xbd8
	int ladder_left_attack_anim;	// 0xbdc
	int ladder_left_idle_anim;	// 0xbe0
	int ladder_right_attack_anim;	// 0xbe4
	int ladder_right_idle_anim;	// 0xbe8
	int ladder_back_attack_anim;	// 0xbec
	int ladder_back_idle_anim;	// 0xbf0
	int swing_attack_anim;	// 0xbf4
	int crouch_attack_anim;	// 0xbf8
	int idle_kind;	// 0xbfc: 0-2 on a ladder, else -1
	bool loaded;	// 0xc00
	prpg_puff_t puffs[150];	// 0xc04
	int used_puffs;	// 0x469c
	prpg_puff_t *active_puffs;	// 0x46a0
	prpg_puff_t *free_puffs;	// 0x46a4
	sprite_t *sprites[150];	// 0x46a8: of the active puffs
	int active_count;	// 0x4900
	char unk_4904[24];
	c_item_t *smoke_shader;	// 0x491c
	weapon_sounds_t fire_sounds;	// 0x4920
	snd_element_t *dryfire;	// 0x493c
	float proj_damage;	// 0x4940
	actor_weap_prpg_e();
	virtual ~actor_weap_prpg_e();
	virtual const char *get_classname() { return classname_actor_weap_prpg; }
	virtual const char *get_default_name() { return classname_actor_weap_prpg; }
	virtual void c_handler();
	void sub_587f0();	// a copy in every weapon
	void sub_550a0();	// a copy in every weapon
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void vf_128();
	virtual void vf_131(int event);
	virtual void vf_133(vec3_t *out, const vec3_t &offset);
	virtual void vf_140(const char *key, def_obj_t *def);
	void run_ladder();	// 0x5a110
	void run_attack();	// 0x5a1e0
	void launch();	// 0x5a4f0
	void draw_puffs();	// 0x5a940
	prpg_puff_t *new_puff();	// 0x5aa50
	void delete_puff(prpg_puff_t *puff);	// 0x5aab0
	void start_puff(const vec3_t &dir);	// 0x5aaf0
	void add_trail(prpg_puff_t *puff);	// 0x5abe0
	void run_puffs();	// 0x5add0
};

#endif
