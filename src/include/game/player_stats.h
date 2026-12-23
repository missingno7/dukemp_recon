// What the player owns and the counters of the statistics screen. Class, file and member names are ours.
#ifndef GAME_PLAYER_STATS_H
#define GAME_PLAYER_STATS_H

// Constants of the rules. They stand in the read-only data of every file that uses one of them, in this order (all four at 0x136508), also where the
// compiler put the number itself into the code: 0x132f6c, 0x133464, 0x135578. Names ours.
static const float hurt_scale = 0.5f;	// damage to the player while game_state_t::field_1c0 lasts
static const float power_scale = 2.0f;	// damage of the player's weapons while the berserk power lasts
static const int max_power[10] = { 20, 30, 30 };	// full amount of every power: jetpack fuel, forcefield, berserk
static const int ammo_pack[5] = { 25, 1, 50 };	// ammunition of a pick-up and at the start of the game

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
	char unk_78[208];
	short field_148;	// 0x148
	bool field_14a;	// 0x14a
	int field_14c;	// 0x14c
	const char *field_150;	// 0x150, shader of the icon beside field_14c
	int field_154;	// 0x154
	float field_158;	// 0x158
	player_stats_t();	// 0xea070
	~player_stats_t();	// 0xea090, folded with other empty functions
	player_stats_t &operator=(const player_stats_t &s);	// 0xea0a0
	void init(int skill, int, int);	// 0xea0c0
	void restart(int skill);	// 0xea110
	void take_equipment(const player_stats_t &s);	// 0xea1a0
	void take_best(player_stats_t &s);	// 0xea210
	void clear_results(int);	// 0xea370
};

#endif
