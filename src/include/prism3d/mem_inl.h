#ifndef PRISM3D_MEM_INL_H
#define PRISM3D_MEM_INL_H
#include "prism3d/prism3d.h"
#include "p3/p3_memory.h"

// Item flags. Names: ours, from the legend that the "mem_dump" command prints.
enum {
	CI_MLRU = 0x01,       // M - in mlru
	CI_NOMLRU = 0x02,     // D - disallowed mlru
	CI_HW = 0x04,         // h - in hardware
	CI_MEM = 0x08,        // m - in memory
	CI_DESTROY = 0x10,    // d - immediate destroy
	CI_PRECACHE = 0x20,   // p - precache-queue
	CI_USED = 0x40,       // u - used
	CI_ANON = 0x80,       // a - anonymous
	CI_HWLRU = 0x100
};

// Inline members (names and signatures: pmd.dll debug information).
inline void *c_item_t::get_mem_inval(unsigned char)
{
	if (!(flags & CI_MEM))
		return ci_ops->load(this);
	if (flags & CI_MLRU) {
		if (atime != manager->ticker) {
			atime = manager->ticker;
			mlru_move_to_start();
		}
	}
	return mem_data;
}

inline void *c_item_t::get_mem()
{
	get_mem_inval(false);
	return mem_data;
}

inline int c_item_t::dec_refs(int n)
{
	refs -= n;
	if (refs == 0)
		pre_free_and_destroy();
	return refs;
}

inline c_item_t *memory_manager::get_resource(const char *name)
{
	return get_resource_fld(name, 0, 0);
}

#endif
