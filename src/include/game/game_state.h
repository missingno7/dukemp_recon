// What the game remembers between maps: the state of the player, the finished parts and their results, saved games.
// All names are ours. Layout: constructors, the reader and writer of the save file and the accesses of the whole module.
#ifndef GAME_GAME_STATE_H
#define GAME_GAME_STATE_H
#include "game/game.h"
#include "game/player_stats.h"

enum {
	SKILL_COUNT = 4,
	EPISODE_COUNT = 20,
	PART_COUNT = 5,
	WEAPON_COUNT = 10,
	AMMO_COUNT = 3
};

// Numbers of the float members of player_stats_t from nukes on. Constants and not enumerators: the table of their
// properties is filled in at run time (0xea040).
const int RESULT_NUKES = 0;
const int RESULT_1 = 1;
const int RESULT_KILLS = 2;
const int RESULT_3 = 3;
const int RESULT_TIME = 4;
const int RESULT_5 = 5;
const int RESULT_COUNT = 6;

enum {	// parts of a save file
	SAVE_PICTURE = 1,
	SAVE_SLOT1 = 2,
	SAVE_SLOT2 = 4
};

class game_state_t {	// size 0x2a87c
public:
	char name[32];	// 0x0
	int difficulty;	// 0x20
	bool unk_24[SKILL_COUNT];	// 0x24
	bool finished[SKILL_COUNT][EPISODE_COUNT][PART_COUNT];	// 0x28
	float field_1b8;	// 0x1b8
	float field_1bc;	// 0x1bc
	float field_1c0;	// 0x1c0
	float field_1c4;	// 0x1c4
	float field_1c8;	// 0x1c8
	char unk_1cc[236];
	player_stats_t results[SKILL_COUNT][EPISODE_COUNT][PART_COUNT];	// 0x2b8
	player_stats_t field_22278;	// 0x22278
	player_stats_t stats;	// 0x223d4
	player_stats_t field_22530;	// 0x22530
	char checkpoint_map[32];	// 0x2268c
	char checkpoint_name[32];	// 0x226ac
	int checkpoint_track;	// 0x226cc: identifier of the track that the player followed, -1: none
	float kill_times[8];	// 0x226d0: the last kills, newest first
	int kill_counts[256][32];	// 0x226f0: by check value of the class name
	int field_2a6f0[32];	// 0x2a6f0
	bool field_2a770;	// 0x2a770
	int field_2a774;	// 0x2a774
	bool unk_2a778;	// 0x2a778
	char picture[256];	// 0x2a779: file name
	game_state_t &operator=(const game_state_t &s);	// 0xea3a0
	void reset(int skill);	// 0xea450
	bool save(int what);	// 0xea570, SAVE_...
	bool load(int what);	// 0xea650
	bool write(void *file, int what);	// 0xea6d0
	bool read(void *file, int what);	// 0xeac50
	bool write_map(void *file, void *source, const char *name);	// 0xeb050
	bool read_map(const char *dir, void *file);	// 0xeb110
	bool remove_maps(char *keep);	// 0xeb230
	void scramble(void *data, unsigned int size);	// 0xeb370
	void get_next_part(int *next_episode, int *next_part, int episode, int part);	// 0xeb3b0
	void get_current_part(int *current_episode, int *current_part, int episode, int part);	// 0xeb4b0
	float get_total(int result, int skill, float *possible);	// 0xeb540
	bool is_finished(int skill);	// 0xeb6d0
	bool is_started(int skill);	// 0xeb790
	bool is_skill_open(int skill);	// 0xeb840
};

// Names with a time stamp: tells whether something named happened less than `delay' seconds ago.
class delay_list_t {	// size 0x20, vtable 0x145c08
public:
	struct entry_t {	// size 0x8
		unsigned char check;	// 0x0: check value of the name
		float time;	// 0x4
	};
	float delay;	// 0x4
	bool initialized;	// 0x8
	vptrlist_t list;	// 0xc: entry_t
	delay_list_t();
	virtual ~delay_list_t();
	void init(float delay);	// 0xeb930
	void add(const char *name, float time);	// 0xeb960
	void remove(const char *name);	// 0xeb9a0
	bool expired(const char *name, float time);	// 0xeb9f0
};

extern int weapon_ammo[8];	// 0x186a34: kind of ammunition of every weapon
extern int weapon_shot_ammo[8];	// 0x186a5c: ammunition used by one shot of every weapon
extern const int state_version;	// 0x145b5c: written into saved games

#endif
