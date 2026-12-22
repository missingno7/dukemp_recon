// Inline members of c_item_t (names and signatures: pmd.dll debug information).
#ifndef CITEM_H
#define CITEM_H
#include "p3/p3_memory.h"
#include "p3/if_ci.h"

enum {  // names: ours
	CIF_LRU = 1,
	CIF_KEEP = 2,
	CIF_HW_VALID = 4,
	CIF_MEM_VALID = 8
};

inline int c_item_t::fix(int n)
{
	c_item_t *item = parent ? parent : this;
	return item->fixed += n;
}

inline int c_item_t::unfix(int n)
{
	c_item_t *item = parent ? parent : this;
	item->fixed -= n;
	if (!item->fixed && !((flags & (CIF_LRU | CIF_KEEP)) + locked))
		ci_mlru_add(this);
	return item->fixed;
}

inline void *c_item_t::get_mem()
{
	if (!(flags & CIF_MEM_VALID))
		ci_ops->load(this);
	else if ((flags & CIF_LRU) && atime != manager->ticker) {
		atime = manager->ticker;
		ci_mlru_move_to_start(this);
	}
	return mem_data;
}

inline void *c_item_t::get_mem_fix()
{
	if (!(flags & CIF_MEM_VALID)) {
		if (!ci_ops->load(this))
			return NULL;
	} else if ((flags & CIF_LRU) && atime != manager->ticker) {
		atime = manager->ticker;
		ci_mlru_move_to_start(this);
	}
	fix(1);
	return mem_data;
}

inline void *c_item_t::get_hw()
{
	if (!(flags & CIF_HW_VALID))
		ci_ops->hw_load(this);
	else if (atime != manager->ticker) {
		atime = manager->ticker;
		ci_hwlru_move_to_start(this);
	}
	return hw_data;
}
#endif
