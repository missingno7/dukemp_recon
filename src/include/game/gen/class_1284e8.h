// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_1284E8_H
#define GAME_CLASS_1284E8_H
#include "game/gen/class_12bbc0.h"

extern const char *classname_actor_proj_bullet;

class actor_debris_e;

struct gator_flags_t {	// size 0x4, name and members ours
	unsigned int jump : 1;	// 0x1, over the shots of the player
	unsigned int kick : 1;	// 0x2, the player will be thrown at kick_time
	unsigned int combo : 1;	// 0x4, the blows of combo_step follow
	unsigned int two_guns : 1;	// 0x8
	unsigned int near_player : 1;	// 0x10
	unsigned int left_shot : 1;	// 0x20, the second gun fires at left_shot_time
	unsigned int jump_kick : 1;	// 0x40, wanted
	unsigned int back_off : 1;	// 0x80
	unsigned int can_leap : 1;	// 0x100
	unsigned int jump_kicked : 1;	// 0x200, the kick has hit
};

class class_1284e8 : public class_12bbc0 {	// size 0x1000
public:
	gator_flags_t moves;	// 0xee0
	float leap_time;	// 0xee4
	float left_shot_time;	// 0xee8
	float kick_time;	// 0xeec
	float next_kick_time;	// 0xef0
	int combo_step;	// 0xef4
	float combo_time;	// 0xef8
	int shot_count;	// 0xefc
	actor_debris_e *casings;	// 0xf00
	vec3_t casing_offset;	// 0xf04
	vec3_t casing_right;	// 0xf10
	vec3_t casing_left;	// 0xf1c
	float casing_dist;	// 0xf28
	snd_element_t *fire_sound;	// 0xf2c
	char unk_f30[4];
	snd_element_t *kick_prep_sound;	// 0xf34
	snd_element_t *kick_sound;	// 0xf38
	c_item_t *flash_shader;	// 0xf3c
	vec3_t flash_vertices[6];	// 0xf40
	vec2_t flash_uv[6];	// 0xf88
	unsigned long flash_colors[6];	// 0xfb8
	bool flash;	// 0xfd0
	float flash_alpha;	// 0xfd4
	float flash_rate;	// 0xfd8
	vec3_t muzzle_right;	// 0xfdc
	vec3_t muzzle_left;	// 0xfe8
	vec3_t flash_position;	// 0xff4
	static monst_anim_set_t anims;	// 0x17f618
	class_1284e8();
	virtual ~class_1284e8();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_149();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_153();
	virtual bool vf_164();
	virtual void vf_165();
	virtual void vf_166();
	virtual void vf_186();
	virtual void vf_187();
	virtual void vf_191(int type, float damage, const vec3_t &dir, int how, entity_t *who);
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual void vf_199(int anim);
	virtual void vf_201(int anim);
	virtual const char *vf_204() { return "gatoroid_anims"; }
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206() { return &anims; }
	virtual void vf_207(int event, const monst_event_t *data);
	virtual bool vf_214();	// slot 214
	virtual void vf_215();	// slot 215
	void sub_1c7c0();
	bool sub_1c9d0();
	bool sub_1cb40();
	bool sub_1cca0();
	void sub_1cd20();
	bool sub_1cde0();
	void sub_1cfe0();
	bool sub_1d100();
	void sub_1d1e0();
	bool sub_1d2e0();
	void sub_1d460();
	void sub_1d580();
	void sub_1e560();
	void sub_1e5e0();
};

#endif
