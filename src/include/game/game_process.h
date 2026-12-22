// The process of the game (name "game_base_proc"); only the members that other files of the module use. The class name is derived from
// the process name, the member names are ours.
#ifndef GAME_GAME_PROCESS_H
#define GAME_GAME_PROCESS_H
#include "game/game.h"
class kill_stats_t;

class game_base_proc_t : public game_proc_t {	// size 0x5c8, vtable 0x145b10
public:
	int mode;	// 0xc8
	char unk_cc[32];
	entity_proc_t *world;	// 0xec
	int unk_f0;	// 0xf0
	vptrlist_t maps;	// 0xf4: entity_proc_t, the maps that are loaded
	char unk_108[40];
	char kept_maps[1028];	// 0x130: names one after the other, size not proven
	signed char field_534;	// 0x534
	int field_538;	// 0x538
	char unk_53c[12];
	char timer[32];	// 0x548: argument of sys_get_timedelta, type and size not proven
	void *field_568;	// 0x568
	bool paused;	// 0x56c
	char unk_56d[63];
	kill_stats_t *kill_stats;	// 0x5ac
	char unk_5b0[24];
	game_base_proc_t();
	void sub_e35c0();	// frees field_568
};

#endif
