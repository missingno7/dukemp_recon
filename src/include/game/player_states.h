// State machine of the player: one object per state, held by actor_player_e::states. The first argument of every function is the player.
// The original names no class of it; the names here are ours, the numbers are those of actor_player_e::field_b7c.
#ifndef GAME_PLAYER_STATES_H
#define GAME_PLAYER_STATES_H
#include "game/game.h"

class actor_player_e;
struct camera_shot_t;
struct player_anim_t;

class player_state_t {	// size 0x4, vtable 0x136d00
public:
	virtual ~player_state_t() {}
	virtual void enter(actor_player_e *p, int previous) {}	// slot 1
	virtual void leave(actor_player_e *p, int next) {}	// slot 2
	virtual void think(actor_player_e *p) {}	// slot 3
	virtual void physics(actor_player_e *p) {}	// slot 4
	virtual void touch(actor_player_e *p, colldesc_t *desc) {}	// slot 5
	virtual void camera(actor_player_e *p, camera_shot_t *shot) {}	// slot 6
	virtual float power_rate(actor_player_e *p, int power) { return 1.0f; }	// slot 7
	virtual void store(actor_player_e *p, void *file) {}	// slot 8
	virtual void restore(actor_player_e *p, void *file) {}	// slot 9
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);	// slot 10
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);	// slot 11
	virtual bool start_anim(actor_player_e *p, player_anim_t *anim, int slot);	// slot 12
	virtual void start_transition(actor_player_e *p, player_anim_t *anim, int slot);	// slot 13
	virtual bool start_additive(actor_player_e *p, player_anim_t *anim, int slot);	// slot 14
	virtual bool start_pain(actor_player_e *p, player_anim_t *anim, int slot);	// slot 15
	virtual void vf_16(actor_player_e *p) {}	// slot 16
	virtual void vf_17(actor_player_e *p);	// slot 17
	float sub_89160(skmod_model_t *model, skmod_anim_t **anims);	// seconds left of the animations
};

// State 3, on the ground.
class player_state_3_t : public player_state_t {
public:
	int field_4;	// 0x4
};

#endif
