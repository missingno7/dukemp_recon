// What the player owns and the counters of the statistics screen. Class, file and member names are ours.
#ifndef GAME_PLAYER_STATS_H
#define GAME_PLAYER_STATS_H
#include <string.h>

struct player_stats_t {	// size 0x15c
	short health;	// 0x0
	short weapon;	// 0x2: index of the weapon in the hand
	bool have_weapon[12];	// 0x4
	float power[10];	// 0x10: 0 jetpack fuel, 1 forcefield, 2 berserk
	short ammo[5];	// 0x38
	short keys[3];	// 0x42
	float nukes;	// 0x48
	float secrets;	// 0x4c
	float kills;	// 0x50
	float bombs;	// 0x54
	float time;	// 0x58
	float counted_nukes;	// 0x5c
	float max_health;	// 0x60
	float max_ammo[3];	// 0x64
	float field_70;	// 0x70
	float field_74;	// 0x74
	char unk_78[210];
	bool field_14a;	// 0x14a
	int field_14c;	// 0x14c
	int field_150;	// 0x150
	int field_154;	// 0x154
	float field_158;	// 0x158
	player_stats_t() { memset(this, 0, sizeof(*this)); }
	~player_stats_t() {}
	player_stats_t &operator=(const player_stats_t &s) { memcpy(this, &s, sizeof(*this)); return *this; }	// 0xea0a0
	void init(int skill, int, int);	// 0xea0c0
	void restart(int skill);	// 0xea110
	void take_equipment(const player_stats_t &s);	// 0xea1a0
	void take_best(player_stats_t &s);	// 0xea210
	void clear_results(int);	// 0xea370
};

#endif
