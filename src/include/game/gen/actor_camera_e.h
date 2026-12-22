// actor_camera: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_ACTOR_CAMERA_E_H
#define GAME_ACTOR_CAMERA_E_H
#include "game/gen/class_137000.h"

extern const char *classname_actor_camera;

class actor_camera_e : public class_137000 {	// size 0xb94
public:
	char unk_a64[200];
	bool field_b2c;	// 0xb2c
	char unk_b2d[7];
	int field_b34;	// 0xb34
	char unk_b38[4];
	int field_b3c;	// 0xb3c
	int field_b40;	// 0xb40
	char unk_b44[8];
	int field_b4c;	// 0xb4c
	bmem_manager field_b50;	// 0xb50
	char unk_b64[48];
	actor_camera_e();
	virtual ~actor_camera_e();
	virtual const char *get_classname() { return classname_actor_camera; }
	virtual const char *get_default_name() { return classname_actor_camera; }
	virtual void c_handler();
	virtual void init();
	virtual void draw(const vec3_t &);
	virtual void process_input(int);
	virtual void build_camera_matrices(matrix_t *, matrix_t *);
	virtual void vf_95();
	virtual void vf_96();
	virtual void vf_97(int a1);
	virtual void vf_107();	// slot 107
	virtual void vf_108();	// slot 108
	virtual void vf_109();	// slot 109
	virtual void vf_110();	// slot 110
	void sub_8c2f0();
	void sub_8cc80(int a1);
	int sub_8d590(int a1);
	void sub_8d5c0(int a1);
};

#endif
