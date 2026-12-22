// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_12B838_H
#define GAME_CLASS_12B838_H
#include "game/gen/class_137378.h"

class actor_player_e;
class particles_e;

// One voice of a monster. Names are ours.
struct monst_sound_t {	// size 0x24
	snd_element_t *sound;	// 0x0
	int flags;	// 0x4, for snd_new
	float field_8;	// 0x8
	int field_c;	// 0xc
	int field_10;	// 0x10
	float min_delay;	// 0x14
	float max_delay;	// 0x18
	float delay;	// 0x1c
	bool random;	// 0x20
	void set_delay(float min, float max)
	{
		random = true;
		min_delay = min;
		max_delay = max;
		delay = (rand() % (int)(max * 100.0f)) * 0.01f + min_delay;
	}
	void set(const char *name, entity_proc_t *server)
	{
		if (sound) {
			snd_delete(sound);
			sound = 0;
		}
		flags = 1;
		if (strlen(name))
			sound = snd_new(name, flags, server);
		else
			sound = 0;
		if (sound && (flags & 1))
			snd_distances(sound, 400.0f, 2000.0f);
	}
};

class particle_system_t;

// State of a dissolving monster. Names are ours.
struct monst_dissolve_t {
	float time;	// 0x0
	char unk_4[12];
	particle_system_t *particles;	// 0x10
	char unk_14[4];
	float radius;	// 0x18
	float spark_delay;	// 0x1c
	float smoke_delay;	// 0x20
	bool field_24;	// 0x24
	bool active;	// 0x25
};
class monst_talker_mgr_e;
extern const char *classname_actor_gibs;

class class_12b838 : public class_137378 {	// size 0xed8
public:
	char unk_b74[8];
	int field_b7c;	// 0xb7c
	int field_b80;	// 0xb80
	float field_b84;	// 0xb84
	char unk_b88[12];
	int field_b94;	// 0xb94
	char unk_b98[4];
	int field_b9c;	// 0xb9c
	char unk_ba0[12];
	float field_bac;	// 0xbac
	float field_bb0;	// 0xbb0
	char unk_bb4[8];
	float field_bbc;	// 0xbbc
	float field_bc0;	// 0xbc0
	char unk_bc4[8];
	float field_bcc;	// 0xbcc
	float field_bd0;	// 0xbd0
	actor_player_e *field_bd4;	// 0xbd4
	bool always_awake;	// 0xbd8
	bool specify_path;	// 0xbd9
	int field_bdc;	// 0xbdc
	float field_be0;	// 0xbe0
	float field_be4;	// 0xbe4
	char unk_be8[24];
	int field_c00;	// 0xc00
	int field_c04;	// 0xc04
	float field_c08;	// 0xc08
	float field_c0c;	// 0xc0c
	float field_c10;	// 0xc10
	float field_c14;	// 0xc14
	float field_c18;	// 0xc18
	char unk_c1c[8];
	vec3_t *path_point;	// 0xc24
	int path_point_count;	// 0xc28
	int path_type;	// 0xc2c
	char unk_c30[12];
	int field_c3c;	// 0xc3c
	int field_c40;	// 0xc40
	int field_c44;	// 0xc44
	float field_c48;	// 0xc48
	float field_c4c;	// 0xc4c
	float field_c50;	// 0xc50
	char unk_c54[12];
	int field_c60;	// 0xc60
	int field_c64;	// 0xc64
	int field_c68;	// 0xc68
	char unk_c6c[8];
	skmod_anim_t *field_c74;	// 0xc74
	skmod_anim_t *field_c78;	// 0xc78
	char unk_c7c[8];
	int field_c84;	// 0xc84
	char unk_c88[4];
	int field_c8c;	// 0xc8c
	char unk_c90[4];
	snd_element_t *field_c94;	// 0xc94
	char unk_c98[8];
	char *spawnscript;	// 0xca0
	int spawnscript_count;	// 0xca4
	char unk_ca8[24];
	pin_t field_cc0;	// 0xcc0
	char unk_d28[140];
	int field_db4;	// 0xdb4
	int field_db8;	// 0xdb8
	int field_dbc;	// 0xdbc
	int field_dc0;	// 0xdc0
	entity_base_t *field_dc4;	// 0xdc4
	char unk_dc8[4];
	int field_dcc;	// 0xdcc
	char unk_dd0[4];
	monst_dissolve_t *dissolve;	// 0xdd4
	float field_dd8;	// 0xdd8
	int field_ddc;	// 0xddc
	float field_de0;	// 0xde0
	int field_de4;	// 0xde4
	monst_sound_t idle_sound;	// 0xde8
	monst_sound_t notice_sound;	// 0xe0c
	monst_sound_t field_e30;	// 0xe30
	monst_sound_t field_e54;	// 0xe54
	monst_sound_t pain_sound;	// 0xe78
	monst_sound_t death_sound;	// 0xe9c
	char unk_ec0[20];
	monst_talker_mgr_e *field_ed4;	// 0xed4
	class_12b838();
	virtual ~class_12b838();
	virtual evalue_def_t *get_evalue_root() { return &evd_path_point; }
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
	virtual void vf_100(int a1);
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);
	virtual int vf_103(int a1);
	virtual void vf_106(unsigned char a1);
	virtual void vf_107(int a1, int a2, unsigned char a3);
	virtual void vf_111();
	virtual void vf_112();
	virtual void vf_125(float a1);
	virtual void vf_143();	// slot 143
	virtual void vf_144();	// slot 144
	virtual bool vf_145();	// slot 145
	virtual bool vf_146();	// slot 146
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
	virtual bool vf_158(const vec3_t &a1);	// slot 158
	virtual int vf_159(int a1);	// slot 159
	virtual bool vf_160(int a1);	// slot 160
	virtual int vf_161(int a1);	// slot 161
	virtual bool vf_162();	// slot 162
	virtual void vf_163();	// slot 163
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
	virtual void vf_181() = 0;	// slot 181
	virtual void vf_182() = 0;	// slot 182
	virtual void vf_183() = 0;	// slot 183
	virtual void vf_184() = 0;	// slot 184
	virtual void vf_185();	// slot 185
	virtual void vf_186();	// slot 186
	virtual void vf_187();	// slot 187
	virtual void vf_188();	// slot 188
	virtual void vf_189();	// slot 189
	virtual void vf_190(int a1);	// slot 190
	virtual void vf_191(int a1, float a2, int a3, int a4, int a5);	// slot 191
	virtual void vf_192(int a1, int a2, int a3, int a4);	// slot 192
	virtual void vf_193();	// slot 193
	virtual void vf_194(bool a1);	// slot 194
	virtual bool vf_195();	// slot 195
	virtual bool vf_196();	// slot 196
	virtual void vf_197(int a1);	// slot 197
	virtual void vf_198();	// slot 198
	virtual void vf_199(int a1);	// slot 199
	virtual void vf_200();	// slot 200
	virtual void vf_201(int a1);	// slot 201
	virtual bool vf_202(int a1);	// slot 202
	virtual void vf_203();	// slot 203
	virtual int vf_204();	// slot 204
	virtual void vf_205();	// slot 205
	virtual void vf_206() = 0;	// slot 206
	virtual void vf_207(int a1, int a2);	// slot 207
	virtual void vf_208();	// slot 208
	virtual void vf_209();	// slot 209
	virtual void vf_210(int a1);	// slot 210
	virtual void vf_211();	// slot 211
	virtual void vf_212();	// slot 212
	virtual void vf_213();	// slot 213
	void sub_2ea30(int a1, int a2);
	void sub_305b0();
	bool sub_30690(entity_base_t *a1);
	int sub_327d0();
	void sub_33d50(float a1, int a2, int a3);
	void *sub_33da0();
	entity_t *sub_347a0();
	void sub_34c20();
	void sub_34e30();
	void sub_34e70(const vec3_t *a1);
	void sub_34f60();
	void sub_35120(int count, vec3_t position);
	vec3_t sub_cc040(float scale);
	static evalue_def_t evd_rotation, evd_always_awake, evd_specify_path, evd_path_type, evd_spawnscript, evd_path_point;
	static evalue_def_t *last_evalue_def() { return &evd_path_point; }
};

#endif
