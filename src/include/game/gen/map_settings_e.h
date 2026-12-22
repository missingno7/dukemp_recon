// map_settings: layout and slots recovered by tools/classgen.py; field_*, vf_*, unk_* are our placeholders.
#ifndef GAME_MAP_SETTINGS_E_H
#define GAME_MAP_SETTINGS_E_H
#include "game/game.h"

extern const char *classname_map_settings;

class map_settings_e : public entity_t {	// size 0x100
public:
	int episode_type;	// 0xe4
	int episode_part;	// 0xe8
	int gravity_scale;	// 0xec
	bool recordable;	// 0xf0
	int far_clip;	// 0xf4
	dstring_t *map_info;	// 0xf8
	int map_info_count;	// 0xfc
	map_settings_e();
	virtual ~map_settings_e();
	virtual evalue_def_t *get_evalue_root() { return &evd_far_clip; }
	virtual const char *get_classname() { return classname_map_settings; }
	virtual const char *get_default_name() { return classname_map_settings; }
	virtual void handler();
	virtual void pre_init();
	static evalue_def_t evd_episode_type, evd_episode_part, evd_gravity_scale, evd_recordable, evd_map_info, evd_far_clip;
	static evalue_def_t *last_evalue_def() { return &evd_far_clip; }
};

#endif
