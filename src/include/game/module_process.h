// Process that stands for the module in the engine: frees everything when the engine unloads the module. Names ours.
#ifndef GAME_MODULE_PROCESS_H
#define GAME_MODULE_PROCESS_H
#include "p3/p3_process.h"

class module_proc_t : public dlguard_proc_t {	// size 0xd0, vtable 0x145b3c
public:
	module_proc_t(void *handle);	// 0xe65e0
	virtual void system();	// 0xe6630
};

#endif
