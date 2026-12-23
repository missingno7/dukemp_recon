// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12B838_H
#define GAME_CLASS_12B838_H
#include "game/gen/class_137378.h"
#include "game/monst_types.h"

class actor_player_e;
class particles_e;
class monst_talker_mgr_e;
extern const char *classname_actor_gibs, *classname_monst_gatoroid3;

// Base of all monsters. Values from the .def file have its names.
class class_12b838 : public class_137378 {	// size 0xee0
public:
	monst_flags_t flags;	// 0xb7c
	int field_b80;	// 0xb80, frames until the end of physics when dead, or -1
	float health;	// 0xb84
	float health_reward;	// 0xb88
	float max_health;	// 0xb8c
	float morph_health;	// 0xb90
	int state;	// 0xb94
	int field_b98;	// 0xb98
	int monst_type;	// 0xb9c
	float alert_time;	// 0xba0
	float damage_ranged;	// 0xba4
	float damage_melee;	// 0xba8
	float ranged_dist;	// 0xbac
	float melee_dist;	// 0xbb0
	float field_bb4;	// 0xbb4
	float field_bb8;	// 0xbb8, a time
	float idle_delay;	// 0xbbc
	float idle_time;	// 0xbc0
	float melee_hit_delay;	// 0xbc4
	float melee_sound_delay;	// 0xbc8
	float attack_rate;	// 0xbcc
	float next_attack_time;	// 0xbd0
	actor_player_e *player;	// 0xbd4
	bool always_awake;	// 0xbd8
	bool specify_path;	// 0xbd9
	int field_bdc;	// 0xbdc
	float next_state_time;	// 0xbe0
	float state_change_time;	// 0xbe4
	float think_time;	// 0xbe8
	float walking_speed;	// 0xbec
	float medium_speed;	// 0xbf0
	float running_speed;	// 0xbf4
	float vision_dist;	// 0xbf8
	float vision_ang;	// 0xbfc
	float eye_height;	// 0xc00
	int death_type;	// 0xc04
	float scale;	// 0xc08
	float attack_speed;	// 0xc0c
	float move_speed;	// 0xc10
	float anim_speed;	// 0xc14
	float next_turn_time;	// 0xc18
	float fade_time;	// 0xc1c
	float fade_rate;	// 0xc20
	vec3_t *path_point;	// 0xc24
	unsigned int path_point_count;	// 0xc28
	int path_type;	// 0xc2c
	int path_index;	// 0xc30
	int path_step;	// 0xc34, 1 or -1
	float field_c38;	// 0xc38
	vec3_t velocity;	// 0xc3c
	vec3_t destination;	// 0xc48
	vec3_t home;	// 0xc54
	int next_anim;	// 0xc60
	int sent_anim;	// 0xc64
	int anim;	// 0xc68
	int received_anim;	// 0xc6c
	int hurt_anim;	// 0xc70
	skmod_anim_t *anim_handle;	// 0xc74
	skmod_anim_t *hurt_anim_handle;	// 0xc78
	float field_c7c;	// 0xc7c
	snd_element_t *squish_sound;	// 0xc80
	snd_element_t *morph_down_sound;	// 0xc84
	snd_element_t *morph_up_sound;	// 0xc88
	snd_element_t *morph_down_sound2;	// 0xc8c, from the .def file
	snd_element_t *morph_up_sound2;	// 0xc90, from the .def file
	snd_element_t *hyper_sound;	// 0xc94
	snd_element_t *vapor_sound;	// 0xc98
	snd_element_t *swipe_sound;	// 0xc9c
	char (*spawnscript)[64];	// 0xca0
	int spawnscript_count;	// 0xca4
	vec3_t field_ca8;	// 0xca8
	vec3_t knock_back;	// 0xcb4
	pin_t dead;	// 0xcc0
	monst_delayed_event_t events[5];	// 0xd28
	int event_first;	// 0xdb4
	int event_count;	// 0xdb8
	int event_free;	// 0xdbc
	monst_morph_t *morph;	// 0xdc0
	class_12b838 *morph_partner;	// 0xdc4
	c_item_t *morph_shader;	// 0xdc8
	sprite_t *morph_glow;	// 0xdcc
	int morph_uid;	// 0xdd0
	monst_hyper_t *hyper_mode;	// 0xdd4
	float punch_flash_time;	// 0xdd8
	vec3_t punch_flash_pos;	// 0xddc
	monst_sounds_t sounds;	// 0xde8
	monst_talker_mgr_e *talker_mgr;	// 0xed4
	monst_gun_light_t *gun_light;	// 0xed8
	damage_effect_t *damage_effect;	// 0xedc
	class_12b838();
	virtual ~class_12b838();
	virtual int edit_draw(edit_draw_command_t *, vec3_t *, edit_draw_state_t, const vec3_t &);
	virtual void edit_set_initial(evalue_def_t *, int);
	virtual void edit_init();
	virtual bool edit_val_changed(const char *, int, const char *, const char *);
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void touch(colldesc_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual vec3_t vf_100();
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *) { return "scripts/particles/damage_blood.sc"; }
	virtual void vf_106(unsigned char message);
	virtual void vf_107(double time, unsigned char type);
	virtual void load_model();
	virtual void load_attachments();
	virtual void set_alpha(float alpha);
	virtual void vf_143();	// slot 143
	virtual void vf_144();	// slot 144
	virtual bool vf_145() { return health > 0.0f; }	// slot 145
	virtual bool vf_146()
	{
		if (anim && anim != 1 && anim != 13 && anim != 15) {
			return false;
		} else {
			return true;
		}
	}	// slot 146
	virtual void vf_147();	// slot 147
	virtual void vf_148();	// slot 148
	virtual void vf_149();	// slot 149
	virtual void vf_150();	// slot 150
	virtual void vf_151();	// slot 151
	virtual void vf_152();	// slot 152
	virtual void vf_153();	// slot 153
	virtual void vf_154();	// slot 154
	virtual void vf_155();	// slot 155
	virtual bool vf_156();	// slot 156
	virtual bool vf_157();	// slot 157
	virtual bool vf_158(const vec3_t &point);	// slot 158
	virtual bool vf_159(const vec3_t &point);	// slot 159
	virtual bool vf_160(object_e *object);	// slot 160
	virtual bool vf_161(object_e *object);	// slot 161
	virtual bool vf_162();	// slot 162
	virtual bool vf_163();	// slot 163
	virtual bool vf_164();	// slot 164
	virtual void vf_165();	// slot 165
	virtual void vf_166();	// slot 166
	virtual void vf_167();	// slot 167
	virtual void vf_168();	// slot 168
	virtual void vf_169();	// slot 169
	virtual void vf_170();	// slot 170
	virtual void vf_171();	// slot 171
	virtual void vf_172();	// slot 172
	virtual void vf_173();	// slot 173
	virtual void vf_174();	// slot 174
	virtual void vf_175();	// slot 175
	virtual void vf_176();	// slot 176
	virtual void vf_177();	// slot 177
	virtual void vf_178();	// slot 178
	virtual void vf_179();	// slot 179
	virtual bool vf_180();	// slot 180
	virtual bool vf_181(const vec3_t *point) = 0;	// slot 181
	virtual void vf_182(const vec3_t &point) = 0;	// slot 182
	virtual void vf_183(float speed) = 0;	// slot 183
	virtual vec3_t vf_184(int index) = 0;	// slot 184
	virtual void vf_185();	// slot 185
	virtual void vf_186() {}	// slot 186
	virtual void vf_187() {}	// slot 187
	virtual void vf_188() {}	// slot 188
	virtual void vf_189();	// slot 189
	virtual void vf_190(const monst_alert_t *alert);	// slot 190
	virtual void vf_191(int type, float damage, const vec3_t &dir, int how, entity_t *who);	// slot 191
	virtual void vf_192(bool gib, bool in_front, int chance, int type);	// slot 192
	virtual void vf_193();	// slot 193
	virtual void vf_194(bool gib);	// slot 194
	virtual bool vf_195();	// slot 195
	virtual bool vf_196();	// slot 196
	virtual void vf_197(const vec3_t &position);	// slot 197
	virtual void vf_198();	// slot 198
	virtual void vf_199(int anim);	// slot 199
	virtual void vf_200();	// slot 200
	virtual void vf_201(int anim);	// slot 201
	virtual bool vf_202(int new_anim);	// slot 202
	virtual int vf_203();	// slot 203
	virtual const char *vf_204();	// slot 204
	virtual void vf_205();	// slot 205
	virtual monst_anim_set_t *vf_206() = 0;	// slot 206
	virtual void vf_207(int event, const monst_event_t *data);	// slot 207
	virtual void vf_208();	// slot 208
	virtual void vf_209();	// slot 209
	virtual void vf_210(class_12b838 *other);	// slot 210
	virtual void vf_211();	// slot 211
	virtual void vf_212();	// slot 212
	virtual void vf_213();	// slot 213
	// Turning on the spot, or about to. Existence and name inferred: tested together everywhere.
	bool is_turning() const { return anim == 13 || anim == 14 || state == 12 || state == 13; }
	// The one-byte message code lies in a slot of four bytes, like an inlined parameter (0x2d420, 0x2f3f0). Name ours.
	void send_byte(unsigned char n) { net_send(&n, sizeof(n), true); }
	// Existence and name inferred: vec3_t::set is called in 0x2ebb0, which needs a call one level deeper.
	void stop() { vec3_t &v = velocity; field_c38 = 0.0f; v.set(0.0f, 0.0f, 0.0f); }

	// The animation of standing alert. Existence and name inferred: seven times in 0x33730.
	int get_ready_anim() { return get_classname() == classname_monst_gatoroid3 ? 7 : 6; }
	float get_scale() const { return scale; }	// existence and name inferred: 0x23920
	void sub_2ea30(float time, bool set);
	void sub_305b0();
	bool sub_30690(const vec3_t &position);
	void sub_2f1b0(vec3_t direction, int speed);
	void sub_2f210();
	void sub_33d50(float delay, int event, const monst_event_t *data);
	monst_delayed_event_t *sub_33da0();
	void sub_33df0(int n, int prev);
	void sub_33e60();
	entity_t *sub_347a0();
	void sub_34c20();
	void sub_34e30();
	void sub_34e70(const vec3_t &camera);
	void sub_34f60();
	void sub_35120(int count, vec3_t position);
	void sub_35330(int count, vec3_t position);
	float sub_35420(float time);
	void random_on_sphere(vec3_t *position, float radius);	// 0xcc040, folded with that of electric_effect_t
	virtual evalue_def_t *get_evalue_root() { return &evd_path_point; }
	static evalue_def_t evd_rotation, evd_always_awake, evd_specify_path, evd_path_type, evd_spawnscript, evd_path_point;
	static evalue_def_t *last_evalue_def() { return &evd_path_point; }
};

class monst_anim_set_t : public anim_set_t {	// size 0x20
public:
	virtual int find_id(const char *name)
	{
		int i = 0;
		while (i < MONST_ANIM_COUNT) {
			if (_stricmp(name, monst_anim_names[i++]) == 0)
				return i - 1;
		}
		return -1;
	}
};

#endif
