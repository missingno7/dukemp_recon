// boss_wozma: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_WOZMA_E_H
#define GAME_BOSS_WOZMA_E_H
#include "game/gen/actor_mover_e.h"

class actor_player_e;
extern const char *classname_boss_wozma;

class boss_wozma_e : public actor_mover_e {	// size 0xcac
public:
	int field_b1c;	// 0xb1c
	vec3_t field_b20;	// 0xb20, given to the player as the point of the damage
	vec3_t start;	// 0xb2c
	float health;	// 0xb38
	float max_health;	// 0xb3c
	float health_part;	// 0xb40
	float height;	// 0xb44, above the start
	float bob_speed;	// 0xb48
	bool alive;	// 0xb4c
	bool waiting;	// 0xb4d, not hurt yet, or dead
	float next_attack_time;	// 0xb50
	float next_sky_time;	// 0xb54
	int sky;	// 0xb58, 1 to 3: next value of sky_box
	actor_player_e *player;	// 0xb5c
	def_obj_t *def;	// 0xb60
	pin_t awaken;	// 0xb64
	pin_t sky_box;	// 0xbcc
	pin_t dead;	// 0xc34
	char unk_c9c[8];
	snd_element_t *voice;	// 0xca4
	char unk_ca8[4];
	boss_wozma_e();
	virtual ~boss_wozma_e();
	virtual const char *get_classname() { return classname_boss_wozma; }
	virtual const char *get_default_name() { return classname_boss_wozma; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void touch(colldesc_t *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual void load_model();
	void sub_17910();
};

#endif
