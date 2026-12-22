// actor_player: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_PLAYER_E_H
#define GAME_ACTOR_PLAYER_E_H
#include "game/gen/class_137378.h"

class class_130c50;
extern const char *classname_actor_player;

class actor_player_e : public class_137378 {	// size 0x1120
public:
	char unk_b74[8];
	int field_b7c;	// 0xb7c
	char unk_b80[140];
	int field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	char unk_c14[476];
	int field_df0;	// 0xdf0
	char unk_df4[8];
	int field_dfc;	// 0xdfc
	char unk_e00[52];
	int field_e34;	// 0xe34
	int field_e38;	// 0xe38
	int field_e3c;	// 0xe3c
	int field_e40;	// 0xe40
	int field_e44;	// 0xe44
	int field_e48;	// 0xe48
	float field_e4c;	// 0xe4c
	float field_e50;	// 0xe50
	float field_e54;	// 0xe54
	int field_e58;	// 0xe58
	float field_e5c;	// 0xe5c
	int field_e60;	// 0xe60
	int field_e64;	// 0xe64
	int field_e68;	// 0xe68
	char unk_e6c[76];
	vptrlist_t *field_eb8;	// 0xeb8
	int field_ebc;	// 0xebc
	bool field_ec0;	// 0xec0
	char unk_ec1[23];
	bool field_ed8;	// 0xed8
	char unk_ed9[579];
	int field_111c;	// 0x111c
	actor_player_e();
	virtual ~actor_player_e();
	virtual const char *get_classname() { return classname_actor_player; }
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
	virtual void vf_97(int a1);
	virtual void vf_99(int a1);
	virtual void vf_100(int a1);
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);
	virtual int vf_103(int a1);
	virtual void vf_106(unsigned char a1);
	virtual void vf_107(int a1, int a2, unsigned char a3);
	virtual void vf_128(const vec3_t &a1);
	virtual void vf_130();
	virtual void vf_131();
	virtual void vf_134(int a1, int a2);
	virtual void vf_135(const vec3_t &a1);
	virtual void vf_136(int a1);
	virtual int vf_137(int a1, int a2);
	virtual int vf_138(int a1);
	virtual int vf_139();
	virtual void vf_143(int a1, int a2, int a3, int a4, int a5);	// slot 143
	virtual void vf_144(int a1);	// slot 144
	virtual void vf_145(int a1, int a2);	// slot 145
	virtual void vf_146();	// slot 146
	virtual void vf_147();	// slot 147
	virtual void vf_148(int a1, int a2);	// slot 148
	void sub_77560();
	void sub_775d0(int a1);
	void sub_77610(int a1);
	void sub_77800(int a1);
	void sub_778c0(int a1);
	void sub_77fb0(char *a1, float a2, int a3, bool a4);
	void sub_78aa0(int a1, int a2);
	void sub_792f0(int a1, int a2, int a3, int a4, int a5);
	void sub_79e70(int a1, int a2, int a3);
	void sub_7a2d0(int a1);
	void sub_7a840();
	void sub_7acb0(float a1, float a2, float a3, int a4);
	void sub_7b730();
	void sub_7bdc0(class_130c50 *a1);
	void sub_7c9e0();
	void sub_7d1e0(int a1);
	void sub_7d980();
	bool sub_7e050();
	void sub_7e090();
	void sub_7e190();
};

#endif
