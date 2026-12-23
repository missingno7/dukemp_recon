// Helper classes that boss_porkchopper_e and boss_queenroach_e share. Layouts from the code of duke_base; all names are ours.
#ifndef GAME_BOSS_TYPES_H
#define GAME_BOSS_TYPES_H
#include "game/game.h"

class pin_t;

// An animation of a boss, described by an "anim" block of the definition file.
class boss_anim_t {	// size 0xc0
public:
	skmod_model_t *model;	// 0x8
	skmod_anim_t *anim;	// 0xc
	bool active;	// 0x10
	int unk_14;	// 0x14
	skmod_anim_data_t *data;	// 0x18
	float priority;	// 0x1c
	float speed;	// 0x20
	float weight;	// 0x24
	float ease_in;	// 0x28
	float ease_in_time;	// 0x2c
	float ease_out;	// 0x30
	float ease_out_time;	// 0x34
	double loops;	// 0x38
	char unk_40[64];
	char special[64];	// 0x80
	boss_anim_t()
	{
		model = 0;
		anim = 0;
		active = false;
		data = 0;
		loops = 0.0;
		ease_in = 0.0f;
		ease_in_time = 0.0f;
		ease_out = 0.0f;
		ease_out_time = 0.0f;
		priority = 0.0f;
		speed = 0.0f;
		weight = 0.0f;
	}
	virtual ~boss_anim_t() {}
};

// Something that a boss dropped and that is removed later.
struct boss_drop_t {	// size 0xc
	entity_t *object;	// 0x0
	float end_time;	// 0x4, 0: stays
	pin_t *picked_up;	// 0x8, connected to the object
};

// Disabled consistency check, as LIST_CHECK in p3_containers.h. STRONG: in the constructors 0x11c0 and 0x1dc0 the code behind the search
// for the definition is aligned as the start of a loop, which an empty `do { } while (0)' explains. Name and condition are not known.
#define CHECK_DEF() do { } while (0)

#endif
