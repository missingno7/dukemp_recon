// actor_player: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PLAYER_E_H
#define GAME_ACTOR_PLAYER_E_H
#include "game/gen/class_137378.h"

#include "game/player_states.h"
#include "game/player_stats.h"

class class_130c50;
class actor_weap_base_e;
class actor_jetpack_e;
class area_ladder_e;
class area_teleport_e;
class boss_porkchopper_e;
class monkey_bar_e;
class input_history_t;
class skmod_anim_t;
struct phys_constraint_t;
extern const char *classname_actor_player;

// A request that waits its turn; three of them are kept. Name ours.
struct player_request_t {	// size 0xc
	int field_0;	// 0x0
	float field_4;	// 0x4: time
	int field_8;	// 0x8
};

// Arrow that points at an object; list actor_player_e::field_eb0. Name ours.
class arrow_e;
struct hint_arrow_t {	// size 0x18
	entity_t *target;	// 0x0
	arrow_e *arrow;	// 0x4
	float alpha;	// 0x8
	bool visible;	// 0xc
	int field_10;	// 0x10
	entity_proc_t *server;	// 0x14
};

class actor_player_e : public class_137378 {	// size 0x1120
public:
	int field_b7c;	// 0xb7c: current state
	player_state_t *states[18];	// 0xb80
	object_e *field_bc8;	// 0xbc8: switch or item, state 11
	area_ladder_e *field_bcc;	// 0xbcc: ladder, states 5 and 6
	monkey_bar_e *field_bd0;	// 0xbd0: state 10
	object_e *field_bd4;	// 0xbd4: object with the edge, states 8 and 9
	boss_porkchopper_e *field_bd8;	// 0xbd8: state 13
	area_teleport_e *field_bdc;	// 0xbdc: state 7
	vec3_t field_be0;	// 0xbe0
	vec3_t field_bec;	// 0xbec
	vec3_t field_bf8;	// 0xbf8
	int field_c04;	// 0xc04
	int field_c08;	// 0xc08: index of the skin of the body
	int field_c0c;	// 0xc0c: animation state, requested
	int field_c10;	// 0xc10: current
	int field_c14;	// 0xc14: previous
	int field_c18;	// 0xc18: additive animation state, requested
	int field_c1c;	// 0xc1c: current
	int field_c20;	// 0xc20: previous
	int field_c24;	// 0xc24: pain animation state, requested
	int field_c28;	// 0xc28: current
	int field_c2c;	// 0xc2c: previous
	skmod_anim_t *field_c30[12];	// 0xc30
	skmod_anim_t *field_c60[12];	// 0xc60
	float field_c90;	// 0xc90
	skmod_anim_t *field_c94[12];	// 0xc94
	const char *field_cc4[12];	// 0xcc4: names of the animations c94
	skmod_anim_t *field_cf4[12];	// 0xcf4
	skmod_anim_t *field_d24[12];	// 0xd24
	const char *field_d54[12];	// 0xd54: names of the animations d24, name of the list ours
	float field_d84;	// 0xd84
	float field_d88;	// 0xd88
	bool field_d8c;	// 0xd8c
	bool field_d8d;	// 0xd8d
	bool field_d8e;	// 0xd8e
	skmod_anim_t *field_d90[12];	// 0xd90
	player_request_t field_dc0[3];	// 0xdc0
	void *field_de4;	// 0xde4: pose
	skmod_anim_t *field_de8;	// 0xde8: animation of the pose
	float field_dec;	// 0xdec: bend of the spine
	actor_weap_base_e *field_df0;	// 0xdf0: weapon in the hand
	actor_weap_base_e *field_df4;	// 0xdf4: weapon that comes next
	actor_jetpack_e *field_df8;	// 0xdf8
	entity_t *field_dfc;	// 0xdfc: flashlight
	unsigned int field_e00;	// 0xe00: input
	unsigned int field_e04;	// 0xe04: input of the frame before
	float field_e08;	// 0xe08
	float field_e0c;	// 0xe0c: time until the restart after a death
	float field_e10;	// 0xe10
	float field_e14;	// 0xe14
	float field_e18;	// 0xe18: time of the last footstep
	char unk_e1c[4];
	float field_e20;	// 0xe20
	float field_e24;	// 0xe24
	float field_e28;	// 0xe28
	int field_e2c;	// 0xe2c: bone of the right hand
	bool field_e30;	// 0xe30
	bool field_e31;	// 0xe31
	vec3_t field_e34;	// 0xe34: wanted movement
	vec3_t field_e40;	// 0xe40: current movement
	vec3_t field_e4c;	// 0xe4c: impulse
	int field_e58;	// 0xe58
	float field_e5c;	// 0xe5c
	vec3_t field_e60;	// 0xe60
	vec3_t field_e6c;	// 0xe6c: position when the last jump or fall began
	vec3_t field_e78;	// 0xe78: only the height is used, the greatest one
	vec3_t field_e84;	// 0xe84: position when the fall began
	vec3_t field_e90;	// 0xe90: additional rotation
	vec3_t field_e9c;	// 0xe9c: last position
	float field_ea8;	// 0xea8
	vptrlist_t *field_eac;	// 0xeac: touched entities
	vptrlist_t *field_eb0;	// 0xeb0: hint arrows
	vptrlist_t *field_eb4;	// 0xeb4: damage effects
	vptrlist_t *field_eb8;	// 0xeb8
	bool field_ebc;	// 0xebc
	bool field_ebd;	// 0xebd
	bool field_ebe;	// 0xebe
	bool field_ebf;	// 0xebf
	bool field_ec0;	// 0xec0
	float field_ec4;	// 0xec4: height of the next popup text
	float field_ec8;	// 0xec8
	int field_ecc;	// 0xecc
	bool field_ed0;	// 0xed0
	float field_ed4;	// 0xed4
	bool field_ed8;	// 0xed8: ammunition does not run out
	snd_element_t *field_edc[2];	// 0xedc
	snd_element_t *field_ee4;	// 0xee4
	snd_element_t *field_ee8;	// 0xee8
	snd_element_t *field_eec;	// 0xeec
	snd_element_t *field_ef0[32][4];	// 0xef0: sounds of the events
	dstring_t field_10f0;	// 0x10f0
	float field_10f4;	// 0x10f4
	bool field_10f8;	// 0x10f8
	bool field_10f9;	// 0x10f9
	bool field_10fa;	// 0x10fa
	float field_10fc;	// 0x10fc
	float field_1100;	// 0x1100
	float field_1104;	// 0x1104
	float field_1108;	// 0x1108
	int field_110c;	// 0x110c: weapon to change to, -1: none
	float field_1110;	// 0x1110
	phys_constraint_t *field_1114;	// 0x1114
	input_history_t *field_1118;	// 0x1118
	player_stats_t *field_111c;	// 0x111c
	actor_player_e();
	virtual ~actor_player_e();
	virtual const char *get_classname();
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void physics();
	virtual void process_input(int);
	virtual void update_local_transforms();
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void touch(colldesc_t *);
	virtual void block(object_e *, object_e *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_97(entity_proc_t *new_server);
	virtual void vf_99(camera_shot_t *shot);
	virtual vec3_t vf_100();
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *a1);
	virtual void vf_106(unsigned char message);
	virtual void vf_107(double time, unsigned char type);
	virtual void apply_acceleration(const vec3_t &acceleration);
	virtual void check_ground();
	virtual void vf_131();
	virtual void vf_134(const vec3_t &position, const vec3_t &rotation);
	virtual void vf_135(vec3_t *dir);
	virtual void vf_136(vec3_t *origin);
	virtual int vf_137(int kind, int amount);
	virtual int vf_138(int kind);
	virtual const char *vf_139();
	virtual void vf_143(int type, float damage, const vec3_t &direction, entity_t *source, entity_t *owner);	// slot 143
	virtual void vf_144(int weapon);	// slot 144
	virtual void vf_145(const char *map, const char *name);	// slot 145
	virtual void vf_146();	// slot 146
	virtual void vf_147();	// slot 147
	virtual void vf_148(const char *what, const char *count);	// slot 148
	void sub_77420();
	void sub_77550();
	void sub_77560();
	float sub_775b0(int index);
	void sub_775d0(int new_state);
	void sub_77610(int value);
	void sub_77620(int state);
	void sub_776b0(int value);
	void sub_776d0(entity_t *entity);
	void sub_77800(bool stop_push);
	void sub_778c0(bool on);
	void sub_77a70();
	bool sub_77e30(int index);
	void sub_77e60(int event, int channel);
	void sub_77fb0(const char *path, float delay, bool a3, bool a4);
	void sub_78170(entity_t *target);
	void sub_785f0();
	void sub_78aa0(bool a1, colldesc_t *desc);
	void sub_792f0(int type, int sub, int amount, bool show, bool sound);
	void sub_793a0(int type, int sub, int amount, bool show, bool sound);
	void sub_79530(int amount, bool show);
	void sub_796e0(int amount, int sub, bool show);
	void sub_797b0(int sub, bool show);
	void sub_799c0(bool show);
	void sub_79a10(bool show);
	void sub_79ad0(int amount, bool show);
	void sub_79b90(int amount, bool show);
	void sub_79d10(int sub, bool show);
	void sub_79dd0(bool show);
	void sub_79e00(bool show);
	void sub_79e70(int type, const vec3_t *dir, float amount);
	void sub_7a2d0(bool die);
	void sub_7a300(bool a1);
	void sub_7a840();
	void sub_7acb0(vec3_t push, int speed);
	void sub_7adf0(vec3_t point);
	float sub_7b310();
	bool sub_7b350();
	void sub_7b380();
	void sub_7b680();
	void sub_7b690();
	void sub_7b730();
	void sub_7b9a0(const char *text, unsigned long color, float duration);
	void sub_7ba90();
	int sub_7bbe0(entity_t *monst, int kind);
	void sub_7bdc0(class_130c50 *gun);
	void sub_7bea0();
	void sub_7c9e0();
	void sub_7ca70();
	void sub_7c7f0();
	void sub_7cfb0();
	void sub_7d1e0(int type_user_bits);
	void sub_7d980();
	void sub_7db90();
	bool sub_7e030(int state);
	bool sub_7e050();
	void sub_7e090();
	void sub_7e190();
	void sub_7e200();
	void sub_7e280();
	void sub_7e370(vec3_t *force);
	void sub_7e3a0(int uid, float time, int kind);
	void sub_7e7c0();
	void sub_7efc0(vec3_t *out);
	bool sub_7f030();
	bool sub_7f090();
	void sub_7f2f0(area_teleport_e *teleport);
};

#endif
