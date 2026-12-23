// water: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_WATER_E_H
#define GAME_WATER_E_H
#include "game/gen/class_145ea0.h"
#include "game/wave_set.h"

struct box_node_t;

extern const char *classname_water;

class water_e : public class_145ea0 {	// size 0xce4
public:
	float wave_amplitude;	// 0xb08
	float wave_frequency;	// 0xb0c
	float wave_length;	// 0xb10
	vec3_t **vertices;	// 0xb14: of every mesh, before the waves move them
	bool *visible;	// 0xb18: of every mesh, set by draw
	wave_set_t waves;	// 0xb1c
	water_e();
	virtual ~water_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_outside_lit; }
	virtual const char *get_classname() { return classname_water; }
	virtual const char *get_default_name() { return classname_water; }
	virtual void handler();
	virtual void init();
	virtual void post_init();
	virtual void destroy();
	virtual void draw(const vec3_t &);
	virtual void vf_103(mesh_t *mesh, rpacket_t *packet);
	void update_boxes(box_node_t *node);	// 0xc3680: 0 for the whole tree
	static evalue_def_t evd_wave_amplitude, evd_wave_frequency, evd_wave_length, evd_outside_lit;
	static evalue_def_t *last_evalue_def() { return &evd_outside_lit; }
};

#endif
