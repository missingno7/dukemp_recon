// Properties of a surface material of the game (materials/materials.def). Class and member names are ours, those of the values are the
// keys of the file.
#ifndef GAME_GAME_MATERIAL_H
#define GAME_GAME_MATERIAL_H
#include "game/game.h"
#include "p3/p3_defs.h"

class game_material_t : public material_t {	// size 0x54, vtable 0x145ba4
public:
	int index;	// 0xc
	dstring_t breakable_debris;	// 0x10
	dstring_t breakable_sound;	// 0x14
	dstring_t bullet_script;	// 0x18
	dstring_t bullet_decal;	// 0x1c
	dstring_t dust_script;	// 0x20
	dstring_t surface_decal;	// 0x24
	float color_r;	// 0x28
	float color_g;	// 0x2c
	float color_b;	// 0x30
	float breakable_force;	// 0x34
	bool decals;	// 0x38
	int footstep_count;	// 0x3c
	char **footstep_names;	// 0x40
	snd_element_t **footstep_sounds;	// 0x44
	int footland_count;	// 0x48
	char **footland_names;	// 0x4c
	snd_element_t **footland_sounds;	// 0x50
	game_material_t();
	virtual ~game_material_t();
	virtual void load(def_obj_t *def);	// slot 1
	virtual void clear();	// slot 2
	virtual void precache(entity_proc_t *server);	// slot 3
	virtual void play_footstep(const vec3_t &pos);	// slot 4
	virtual void play_footland(const vec3_t &pos);	// slot 5
	void free_sounds();	// 0xe98d0
	void set_value(const char *key, def_obj_t *def);	// 0xe9c70
	unsigned long get_color();	// 0xe9e70
};

#endif
