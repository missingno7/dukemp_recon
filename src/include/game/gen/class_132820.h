// unregistered base class of everything that can be picked up; its name and those of its members are ours. Layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_132820_H
#define GAME_CLASS_132820_H
#include "game/gen/class_137378.h"
#include "game/game_types.h"

class actor_player_e;

#define NUM_RESPAWN_MOTES 64

struct respawn_mote_t {	// size 0x38
	sprite_t *sprite;	// 0x0
	char unk_4[28];
	float fade;	// 0x20
	char unk_24[20];
};

class class_132820 : public class_137378 {	// size 0xd14
public:
	pin_t active_pin;	// 0xb7c
	pin_t picked_up_pin;	// 0xbe4
	pin_t respawned_pin;	// 0xc4c
	unsigned int fade_stretch : 1;	// 0xcb4: how it disappears after it was picked up
	unsigned int fade_glow : 1;
	unsigned int fade_alpha : 1;
	unsigned int animated : 1;
	unsigned int stays : 1;	// it is not removed after it was picked up
	float fade_start;	// 0xcb8
	float pick_up_time;	// 0xcbc
	skmod_anim_data_t *model_animation;	// 0xcc0
	c_item_t *respawn_shader;	// 0xcc4
	int respawn_state;	// 0xcc8: 1 the motes come together, 2 they fade
	respawn_mote_t *motes;	// 0xccc
	sprite_t *mote_sprites;	// 0xcd0
	snd_element_t *respawn_fade_sound;	// 0xcd4
	snd_element_t *respawn_sound;	// 0xcd8
	c_item_t *glow_shader;	// 0xcdc
	sprite_t glow;	// 0xce0
	float glow_scale;	// 0xd0c
	int kill_countdown;	// 0xd10
	class_132820();
	virtual ~class_132820();
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual pickup_desc_t *get_desc();
	virtual void set_desc(pickup_desc_t *desc);
	virtual const char *get_model_name() { return ""; }
	virtual unsigned long get_edit_color() { return 0xffc000c0; }
	virtual int pick_up(actor_player_e *player);
	virtual void appear();
	virtual void disappear();
	virtual void set_alpha(unsigned char alpha);
	void start_respawn();
	void run_respawn();
	void precache_weapon(const char *script);
};

#endif
