// boss_porkchopper: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_BOSS_PORKCHOPPER_E_H
#define GAME_BOSS_PORKCHOPPER_E_H
#include "game/gen/actor_mover_e.h"

extern const char *classname_boss_porkchopper;

class boss_porkchopper_e : public actor_mover_e {	// size 0x1848
public:
	char unk_b1c[2320];
	int field_142c;	// 0x142c
	int field_1430;	// 0x1430
	int field_1434;	// 0x1434
	char unk_1438[1040];
	boss_porkchopper_e();
	virtual ~boss_porkchopper_e();
	virtual const char *get_classname() { return classname_boss_porkchopper; }
	virtual const char *get_default_name() { return classname_boss_porkchopper; }
	virtual void c_handler();
	virtual void s_handler();
	virtual void init();
	virtual void destroy();
	virtual void pre_draw();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void touch(colldesc_t *);
	virtual void vf_100(int a1);
	virtual void vf_102(int a1, float a2, int a3, int a4, int a5);
	virtual int vf_103(int a1);
	virtual void vf_111();
	virtual void vf_131(int a1);	// slot 131
	void sub_db90(int a1, char *a2);
	void sub_907c0(int a1, const char *a2);
};

#endif
