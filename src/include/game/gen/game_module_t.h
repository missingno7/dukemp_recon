// Object without virtual functions behind a global pointer of the module; recovered by tools/classgen.py, all names are ours.
#ifndef GAME_GAME_MODULE_T_H
#define GAME_GAME_MODULE_T_H
#include "game/game.h"
class actor_player_e;
class class_1402d0;
class map_settings_e;
class vprocess_t;

class game_module_t {	// size unknown
public:
	char unk_0[8];
	int field_8;	// 0x8
	vprocess_t *process;	// 0xc
	int field_10;	// 0x10
	char unk_14[113];
	bool field_85;	// 0x85
	char unk_86[26];
	vptrlist_t::node_t *field_a0;	// 0xa0
	class kill_stats_t *sub_e6cf0(entity_proc_t *a1);
	int sub_e6d10(int a1);
	void sub_e6f30(map_settings_e *a1);
	void sub_e6f90(map_settings_e *a1);
	int sub_e7020(entity_proc_t *a1);
	actor_player_e *sub_e7060(entity_proc_t *a1);
	void sub_e7170(float a1, int a2, int a3);
	void sub_e71f0(int a1, int a2, int a3, int a4, int a5, int a6, int a7);
	void sub_e7e00(int a1, int a2);
	void sub_e7f10(int a1, int a2, int a3);
	void sub_e7f30(int a1);
	float sub_e7f40();
	void sub_e7780(void *a1, vec3_t *a2);
	int sub_e8030();
	float sub_e8540(vec3_t *pos, vec3_t *dir, float distance);
	void sub_e8ab0(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8);
	void sub_e8f50(class_1402d0 *a1);
	void sub_e8f90(class_1402d0 *a1);
	entity_t *sub_e90e0(entity_proc_t *a1, const char *a2, int a3);
	entity_t *sub_e9120(vprocess_t *a1, const char *a2, const char *a3);
	int sub_e9270(entity_proc_t *a1, int a2, int a3);
};
extern game_module_t *game_module;

#endif
