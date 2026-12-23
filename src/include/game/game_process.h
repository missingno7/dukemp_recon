// The process of the game (name "game_base_proc"); only the members that other files of the module use. The class name is derived from
// the process name, the member names are ours.
#ifndef GAME_GAME_PROCESS_H
#define GAME_GAME_PROCESS_H
#include "game/game.h"
class ai_server_t;

class game_base_proc_t : public game_proc_t {	// size 0x5c8, vtable 0x145b10
public:
	int mode;	// 0xc8
	char unk_cc[32];
	entity_proc_t *world;	// 0xec
	int unk_f0;	// 0xf0
	vptrlist_t maps;	// 0xf4: entity_proc_t, the maps that are loaded
	char unk_108[40];
	char kept_maps[1028];	// 0x130: names one after the other, size not proven
	unsigned char field_534;	// 0x534
	int field_538;	// 0x538
	char unk_53c[12];
	char timer[20];	// 0x548: argument of sys_get_timedelta, type and size not proven
	dstring_t delete_name;	// 0x55c: the saved game to delete, name ours
	char unk_560[4];
	bool field_564;	// 0x564: the console takes commands (0x9ef61)
	void *field_568;	// 0x568
	bool paused;	// 0x56c
	char unk_56d[7];
	char *help_message;	// 0x574: text on the screen, name ours
	char unk_578[52];
	ai_server_t *ai_server;	// 0x5ac
	char unk_5b0[4];
	float field_5b4;	// 0x5b4
	char unk_5b8[16];
	game_base_proc_t();
	void sub_e0ae0(int a1);
	void sub_e52d0();	// 0xe52d0: ends the help message
	void sub_e55d0(object_e *a1);	// sound and view of this object
	void sub_e1930(int a1);	// 0xe1930
	void sub_e1a00(int a1, int a2);
	entity_proc_t *sub_e2520(int a1, const char *map);	// load a map
	void sub_e3970(entity_proc_t *map, bool a2);
	void sub_e4a20(bool a1);
	void sub_e52a0(const char *text, float time, bool pause);	// show a help message
	void sub_e35c0();	// frees field_568
	void sub_e52a0(const char *text, float time, int a3);	// 0xe52a0, shows a subtitle
};

#endif
