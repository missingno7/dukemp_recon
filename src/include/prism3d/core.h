#ifndef PRISM3D_CORE_H
#define PRISM3D_CORE_H
// The process "mm": it owns the memory pool, and every mm_ call works on it. Names ours.
#include "prism3d/prism3d.h"
#include "p3/p3_memory.h"
#include "p3/p3_process.h"

class core_t : public dlguard_proc_t {  // size 0x160
public:
	core_t(void *dll);
	virtual ~core_t();
	virtual void handler();
	virtual void dll_finish();

	unsigned int pool_size;   // 0xd0
	void *pool;               // 0xd4
	int pool_index;           // 0xd8
	int unk_dc;
	memory_manager mm;        // 0xe0
};

#endif
