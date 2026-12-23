#ifndef GAME_DELAY_LIST_H
#define GAME_DELAY_LIST_H
#include "p3/p3_containers.h"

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

#endif
