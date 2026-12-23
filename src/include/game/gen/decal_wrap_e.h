// decal_wrap: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_DECAL_WRAP_E_H
#define GAME_DECAL_WRAP_E_H
#include "game/game.h"

template <class T> struct wrap_list_t {	// 16 bytes; our name, element type unknown
	int field_0;
	int field_4;
	T *items;
	int field_c;
	~wrap_list_t() {}
};

class decal_wrap_e : public decal_e {	// size 0xaf0
public:
	char shader[64];	// 0xa5c
	vec4_t color;	// 0xa9c
	float x_scale;	// 0xaac
	float y_scale;	// 0xab0
	float alpha;	// 0xab4
	float angle;	// 0xab8
	unsigned long max_points;	// 0xabc
	int field_ac0;	// 0xac0
	unsigned long wrap_type;	// 0xac4
	wrap_list_t<int> list;	// 0xac8, destroyed by the unwind funclets of the destructor
	bmem_manager field_ad8;	// 0xad8
	c_item_t *field_aec;	// 0xaec
	decal_wrap_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_wrap_type; }
	virtual const char *get_classname() { return "decal_wrap"; }
	virtual const char *get_default_name() { return "decal_wrap"; }
	virtual void init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void store_user_state(void *);
	virtual void restore_user_state(void *);
	virtual void new_at(const colldesc_t *, void *, bool);
	virtual bool remove(int);
	virtual int remove_from(tmatcher_t *);
	virtual void die();
	virtual void vf_99();	// slot 99
	virtual void vf_100();	// slot 100
	static evalue_def_t evd_shader, evd_x_scale, evd_y_scale, evd_color, evd_alpha, evd_angle, evd_max_points, evd_wrap_type;
	static evalue_def_t *last_evalue_def() { return &evd_wrap_type; }
};

#endif
