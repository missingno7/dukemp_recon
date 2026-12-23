// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_127AB0_H
#define GAME_CLASS_127AB0_H
#include "game/gen/class_12bbc0.h"
#include "game/particle_system.h"
#include "game/game_types.h"
#include "game/electric_finger.h"

extern const char *classname_actor_debris;
extern const char *classname_actor_explo;

class class_127ab0 : public class_12bbc0 {	// size 0x1d40
public:
	snd_element_t *attack_sound;	// 0xee0
	snd_element_t *step_sounds[2];	// 0xee4
	float step_time;	// 0xeec
	int step_count;	// 0xef0
	float explosion_part;	// 0xef4, the rest scales the number of debris parts
	float notice_time;	// 0xef8, seconds left
	bool noticed;	// 0xefc
	int run_chance;	// 0xf00, of 128
	float taunt_end_time;	// 0xf04
	int melee_damage_type;	// 0xf08
	electric_finger_t bolts[3];	// 0xf0c, between the joints of the whip
	c_item_t *flash_shader;	// 0x19c8
	vec3_t flash_vertices[6];	// 0x19cc
	vec2_t flash_uv[6];	// 0x1a14
	unsigned long flash_colors[6];	// 0x1a44
	bool flash;	// 0x1a5c
	vec3_t flash_position;	// 0x1a60
	float flash_alpha;	// 0x1a6c
	float flash_rate;	// 0x1a70
	float flash_time;	// 0x1a74
	particle_system_t sparks;	// 0x1a78
	static monst_anim_set_t anims;	// 0x17f5f4
	class_127ab0();
	virtual ~class_127ab0();
	virtual const char *get_default_name() = 0;
	virtual void c_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_sparks.sc"; }
	virtual void vf_149();
	virtual void vf_151();
	virtual void vf_152();
	virtual void vf_168();
	virtual void vf_186();
	virtual void vf_187();
	virtual void vf_188();
	virtual void vf_190(const monst_alert_t *alert);
	virtual void vf_192(bool gib, bool in_front, int chance, int type);
	virtual void vf_194(bool gib);
	virtual bool vf_195();
	virtual bool vf_196();
	virtual void vf_199(int anim);
	virtual const char *vf_204() { return "femech_anims"; }
	virtual void vf_205();
	virtual monst_anim_set_t *vf_206() { return &anims; }
	virtual void vf_207(int event, const monst_event_t *data);
	bool sub_199a0();
	void sub_1a390();
	void sub_1a420();
	void sub_1a500();
	void sub_1a650();
	void sub_1a6d0(const vec3_t &position);
	void sub_1a890();
};

#endif
