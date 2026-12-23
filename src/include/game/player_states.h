// State machine of the player: one object per state, held by actor_player_e::states. The first argument of every function is the player.
// The original names no class of it; the names here are ours, the numbers are those of actor_player_e::field_b7c.
#ifndef GAME_PLAYER_STATES_H
#define GAME_PLAYER_STATES_H
#include "game/game.h"

class actor_player_e;
struct camera_shot_t;
struct player_anim_t;

class player_state_t {	// size 0x4, vtable 0x136d00
public:
	virtual ~player_state_t() {}
	virtual void enter(actor_player_e *p, int previous) {}	// slot 1
	virtual void leave(actor_player_e *p, int next) {}	// slot 2
	virtual void think(actor_player_e *p) {}	// slot 3
	virtual void physics(actor_player_e *p) {}	// slot 4
	virtual void touch(actor_player_e *p, colldesc_t *desc) {}	// slot 5
	virtual void camera(actor_player_e *p, camera_shot_t *shot) {}	// slot 6
	virtual float power_rate(actor_player_e *p, int power) { return 1.0f; }	// slot 7
	virtual void store(actor_player_e *p, void *file) {}	// slot 8
	virtual void restore(actor_player_e *p, void *file) {}	// slot 9
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);	// slot 10
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);	// slot 11
	virtual bool start_anim(actor_player_e *p, player_anim_t *anim, int slot);	// slot 12
	virtual void start_transition(actor_player_e *p, player_anim_t *anim, int slot);	// slot 13
	virtual bool start_additive(actor_player_e *p, player_anim_t *anim, int slot);	// slot 14
	virtual bool start_pain(actor_player_e *p, player_anim_t *anim, int slot);	// slot 15
	virtual void vf_16(actor_player_e *p) {}	// slot 16
	virtual void vf_17(actor_player_e *p);	// slot 17
	float sub_89160(skmod_model_t *model, skmod_anim_t **anims);	// seconds left of the animations
};

class player_state_0_t : public player_state_t {	// size 0x4, vtable 0x136a60
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void vf_16(actor_player_e *p);
};

class player_state_1_t : public player_state_t {	// size 0x8, vtable 0x136a18
public:
	int field_4;	// 0x4
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void vf_16(actor_player_e *p);
};

class player_state_2_t : public player_state_t {	// size 0x4, vtable 0x1369d0
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void vf_16(actor_player_e *p);
};

class player_state_3_t : public player_state_t {	// size 0x10, vtable 0x136978
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	int field_c;	// 0xc
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void vf_16(actor_player_e *p);
	virtual void vf_18(actor_player_e *p);	// slot 18
	virtual void vf_19(actor_player_e *p);	// slot 19
	virtual void vf_20(actor_player_e *p);	// slot 20
};

class player_state_4_t : public player_state_t {	// size 0x4, vtable 0x136930
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_5_t : public player_state_t {	// size 0x4, vtable 0x1368e8
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_6_t : public player_state_t {	// size 0x8, vtable 0x1368a0
public:
	int field_4;	// 0x4
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);
	virtual void vf_16(actor_player_e *p);
};

class player_state_7_t : public player_state_t {	// size 0x4, vtable 0x136858
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_8_t : public player_state_t {	// size 0x8, vtable 0x136810
public:
	int field_4;	// 0x4
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_9_t : public player_state_t {	// size 0x20, vtable 0x1367c8
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	int field_c;	// 0xc
	int field_10;	// 0x10
	int field_14;	// 0x14
	int field_18;	// 0x18
	int field_1c;	// 0x1c
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_10_t : public player_state_t {	// size 0x3c, vtable 0x136780
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	int field_c;	// 0xc
	int field_10;	// 0x10
	int field_14;	// 0x14
	int field_18;	// 0x18
	int field_1c;	// 0x1c
	int field_20;	// 0x20
	int field_24;	// 0x24
	int field_28;	// 0x28
	int field_2c;	// 0x2c
	int field_30;	// 0x30
	int field_34;	// 0x34
	int field_38;	// 0x38
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_11_t : public player_state_t {	// size 0x8, vtable 0x136738
public:
	int field_4;	// 0x4
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_12_t : public player_state_t {	// size 0x28, vtable 0x1366f0
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	int field_c;	// 0xc
	int field_10;	// 0x10
	int field_14;	// 0x14
	int field_18;	// 0x18
	int field_1c;	// 0x1c
	int field_20;	// 0x20
	int field_24;	// 0x24
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual float power_rate(actor_player_e *p, int power);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_13_t : public player_state_t {	// size 0x32c, vtable 0x1366a8
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	int field_c;	// 0xc
	int field_10;	// 0x10
	int field_14;	// 0x14
	int field_18;	// 0x18
	int field_1c;	// 0x1c
	int field_20;	// 0x20
	int field_24;	// 0x24
	int field_28;	// 0x28
	int field_2c;	// 0x2c
	int field_30;	// 0x30
	int field_34;	// 0x34
	int field_38;	// 0x38
	int field_3c;	// 0x3c
	int field_40;	// 0x40
	int field_44;	// 0x44
	int field_48;	// 0x48
	int field_4c;	// 0x4c
	int field_50;	// 0x50
	int field_54;	// 0x54
	int field_58;	// 0x58
	int field_5c;	// 0x5c
	int field_60;	// 0x60
	int field_64;	// 0x64
	int field_68;	// 0x68
	int field_6c;	// 0x6c
	int field_70;	// 0x70
	int field_74;	// 0x74
	int field_78;	// 0x78
	int field_7c;	// 0x7c
	int field_80;	// 0x80
	int field_84;	// 0x84
	int field_88;	// 0x88
	int field_8c;	// 0x8c
	int field_90;	// 0x90
	int field_94;	// 0x94
	int field_98;	// 0x98
	int field_9c;	// 0x9c
	int field_a0;	// 0xa0
	int field_a4;	// 0xa4
	int field_a8;	// 0xa8
	int field_ac;	// 0xac
	int field_b0;	// 0xb0
	int field_b4;	// 0xb4
	int field_b8;	// 0xb8
	int field_bc;	// 0xbc
	int field_c0;	// 0xc0
	int field_c4;	// 0xc4
	int field_c8;	// 0xc8
	int field_cc;	// 0xcc
	int field_d0;	// 0xd0
	int field_d4;	// 0xd4
	int field_d8;	// 0xd8
	int field_dc;	// 0xdc
	int field_e0;	// 0xe0
	int field_e4;	// 0xe4
	int field_e8;	// 0xe8
	int field_ec;	// 0xec
	int field_f0;	// 0xf0
	int field_f4;	// 0xf4
	int field_f8;	// 0xf8
	int field_fc;	// 0xfc
	int field_100;	// 0x100
	int field_104;	// 0x104
	int field_108;	// 0x108
	int field_10c;	// 0x10c
	int field_110;	// 0x110
	int field_114;	// 0x114
	int field_118;	// 0x118
	int field_11c;	// 0x11c
	int field_120;	// 0x120
	int field_124;	// 0x124
	int field_128;	// 0x128
	int field_12c;	// 0x12c
	int field_130;	// 0x130
	int field_134;	// 0x134
	int field_138;	// 0x138
	int field_13c;	// 0x13c
	int field_140;	// 0x140
	int field_144;	// 0x144
	int field_148;	// 0x148
	int field_14c;	// 0x14c
	int field_150;	// 0x150
	int field_154;	// 0x154
	int field_158;	// 0x158
	int field_15c;	// 0x15c
	int field_160;	// 0x160
	int field_164;	// 0x164
	int field_168;	// 0x168
	int field_16c;	// 0x16c
	int field_170;	// 0x170
	int field_174;	// 0x174
	int field_178;	// 0x178
	int field_17c;	// 0x17c
	int field_180;	// 0x180
	int field_184;	// 0x184
	int field_188;	// 0x188
	int field_18c;	// 0x18c
	int field_190;	// 0x190
	int field_194;	// 0x194
	int field_198;	// 0x198
	int field_19c;	// 0x19c
	int field_1a0;	// 0x1a0
	int field_1a4;	// 0x1a4
	int field_1a8;	// 0x1a8
	int field_1ac;	// 0x1ac
	int field_1b0;	// 0x1b0
	int field_1b4;	// 0x1b4
	int field_1b8;	// 0x1b8
	int field_1bc;	// 0x1bc
	int field_1c0;	// 0x1c0
	int field_1c4;	// 0x1c4
	int field_1c8;	// 0x1c8
	int field_1cc;	// 0x1cc
	int field_1d0;	// 0x1d0
	int field_1d4;	// 0x1d4
	int field_1d8;	// 0x1d8
	int field_1dc;	// 0x1dc
	int field_1e0;	// 0x1e0
	int field_1e4;	// 0x1e4
	int field_1e8;	// 0x1e8
	int field_1ec;	// 0x1ec
	int field_1f0;	// 0x1f0
	int field_1f4;	// 0x1f4
	int field_1f8;	// 0x1f8
	int field_1fc;	// 0x1fc
	int field_200;	// 0x200
	int field_204;	// 0x204
	int field_208;	// 0x208
	int field_20c;	// 0x20c
	int field_210;	// 0x210
	int field_214;	// 0x214
	int field_218;	// 0x218
	int field_21c;	// 0x21c
	int field_220;	// 0x220
	int field_224;	// 0x224
	int field_228;	// 0x228
	int field_22c;	// 0x22c
	int field_230;	// 0x230
	int field_234;	// 0x234
	int field_238;	// 0x238
	int field_23c;	// 0x23c
	int field_240;	// 0x240
	int field_244;	// 0x244
	int field_248;	// 0x248
	int field_24c;	// 0x24c
	int field_250;	// 0x250
	int field_254;	// 0x254
	int field_258;	// 0x258
	int field_25c;	// 0x25c
	int field_260;	// 0x260
	int field_264;	// 0x264
	int field_268;	// 0x268
	int field_26c;	// 0x26c
	int field_270;	// 0x270
	int field_274;	// 0x274
	int field_278;	// 0x278
	int field_27c;	// 0x27c
	int field_280;	// 0x280
	int field_284;	// 0x284
	int field_288;	// 0x288
	int field_28c;	// 0x28c
	int field_290;	// 0x290
	int field_294;	// 0x294
	int field_298;	// 0x298
	int field_29c;	// 0x29c
	int field_2a0;	// 0x2a0
	int field_2a4;	// 0x2a4
	int field_2a8;	// 0x2a8
	int field_2ac;	// 0x2ac
	int field_2b0;	// 0x2b0
	int field_2b4;	// 0x2b4
	int field_2b8;	// 0x2b8
	int field_2bc;	// 0x2bc
	int field_2c0;	// 0x2c0
	int field_2c4;	// 0x2c4
	int field_2c8;	// 0x2c8
	int field_2cc;	// 0x2cc
	int field_2d0;	// 0x2d0
	int field_2d4;	// 0x2d4
	int field_2d8;	// 0x2d8
	int field_2dc;	// 0x2dc
	int field_2e0;	// 0x2e0
	int field_2e4;	// 0x2e4
	int field_2e8;	// 0x2e8
	int field_2ec;	// 0x2ec
	int field_2f0;	// 0x2f0
	int field_2f4;	// 0x2f4
	int field_2f8;	// 0x2f8
	int field_2fc;	// 0x2fc
	int field_300;	// 0x300
	int field_304;	// 0x304
	int field_308;	// 0x308
	int field_30c;	// 0x30c
	int field_310;	// 0x310
	int field_314;	// 0x314
	int field_318;	// 0x318
	int field_31c;	// 0x31c
	int field_320;	// 0x320
	int field_324;	// 0x324
	int field_328;	// 0x328
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void camera(actor_player_e *p, camera_shot_t *shot);
	virtual void get_fire_dir(actor_player_e *p, vec3_t *dir);
	virtual void get_fire_origin(actor_player_e *p, vec3_t *pos);
	virtual void vf_16(actor_player_e *p);
};

class player_state_14_t : public player_state_t {	// size 0x10, vtable 0x136660
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	int field_c;	// 0xc
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_15_t : public player_state_t {	// size 0xc, vtable 0x136618
public:
	int field_4;	// 0x4
	int field_8;	// 0x8
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void touch(actor_player_e *p, colldesc_t *desc);
	virtual void store(actor_player_e *p, void *file);
	virtual void restore(actor_player_e *p, void *file);
	virtual void vf_16(actor_player_e *p);
};

class player_state_16_t : public player_state_t {	// size 0x4, vtable 0x1365d0
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void vf_16(actor_player_e *p);
};

class player_state_17_t : public player_state_t {	// size 0x4, vtable 0x136588
public:
	virtual void enter(actor_player_e *p, int previous);
	virtual void leave(actor_player_e *p, int next);
	virtual void think(actor_player_e *p);
	virtual void physics(actor_player_e *p);
	virtual void vf_16(actor_player_e *p);
};

#endif
