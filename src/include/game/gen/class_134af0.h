// unregistered class: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_CLASS_134AF0_H
#define GAME_CLASS_134AF0_H
#include "game/gen/class_137378.h"

class spawner_entity_e;

class class_134af0 : public class_137378 {	// size 0xc84
public:
	int *contents;	// 0xb7c
	int contents_count;	// 0xb80
	int scheme_type;	// 0xb84
	bool ambient;	// 0xb88
	pin_t destroyed;	// 0xb8c
	int field_bf4;	// 0xbf4, kind of container
	int field_bf8;	// 0xbf8
	float field_bfc;	// 0xbfc
	snd_element_t *field_c00;	// 0xc00
	dstring_t field_c04;	// 0xc04
	def_obj_t *field_c08;	// 0xc08
	const char *field_c0c;	// 0xc0c
	int field_c10;	// 0xc10
	int field_c14;	// 0xc14
	spawner_entity_e *field_c18;	// 0xc18
	pin_t explode;	// 0xc1c
	class_134af0();
	virtual ~class_134af0();
	virtual evalue_def_t *get_evalue_root();
	virtual int edit_draw(edit_draw_command_t *a1, vec3_t *a2, edit_draw_state_t a3, const vec3_t &a4) { return 0; }
	virtual void c_handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void vf_102(int type, float damage, const vec3_t &direction, object_e *source, entity_t *owner);
	virtual const char *vf_103(float *);
	virtual void vf_106(unsigned char message);
	virtual void vf_143(int a1) { sub_683d0((const char *)a1, 0); }	// slot 143
	virtual void vf_144();	// slot 144
	virtual void vf_145(int how);	// slot 145
	void sub_683d0(const char *type_name, int variant);
	void sub_68230();	// makes the spawner of the contents
	const char *get_content_script(int index);	// 0x684b0, name ours
	void sub_68a50();
	static evalue_def_t evd_contents, evd_rotation, evd_scheme_type, evd_ambient;
	static evalue_def_t *last_evalue_def() { return &evd_ambient; }
};

#endif
