// Inline members and helpers of the engine headers that the plugins expand. The class members are declared by
// CodeView; the bodies and the ci_* helper names are ours (skmod.dll keeps one out-of-line copy of ci_unfix at 0x5b30,
// a plain __cdecl function).
#ifndef P3_INL_H
#define P3_INL_H
#include "p3/p3_memory.h"
#include "p3/p3_containers.h"
#include "p3/p3_render.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"

// Debug check of the original, compiled out. Its trace is the loop alignment an empty do-while(0) leaves behind;
// name and condition are lost (prism3d.exe exports the handler v_assert_fail).
#ifndef V_ASSERT
#define V_ASSERT(exp) do { } while (0)
#endif

enum {  // c_item_t::flags
	CIF_MEM_LRU = 1,
	CIF_MEM_FIXED = 2,
	CIF_HW_VALID = 4,
	CIF_MEM_VALID = 8,
	CIF_MEM_READY = 0x10
};

inline void ci_fix(c_item_t *item)
{
	c_item_t *owner = item->parent ? item->parent : item;
	owner->fixed++;
}

inline void ci_unfix(c_item_t *item)
{
	c_item_t *owner = item->parent ? item->parent : item;
	if (--owner->fixed == 0 && item->locked + (item->flags & 3) == 0)
		ci_mlru_add(item);
}

inline void ci_lock(c_item_t *item)
{
	c_item_t *owner = item->parent ? item->parent : item;
	owner->locked++;
}

inline void ci_unlock(c_item_t *item)
{
	c_item_t *owner = item->parent ? item->parent : item;
	if (--owner->locked == 0 && item->fixed + (item->flags & 3) == 0)
		ci_mlru_add(item);
}

// Memory of an item that is already loaded.
inline void *ci_get_mem_val(const c_item_t *item)
{
	if (!(item->flags & CIF_MEM_VALID))
		return 0;
	return item->mem_data;
}

// Loads the item when necessary.
inline void *ci_get_mem(c_item_t *item)
{
	if (!(item->flags & CIF_MEM_VALID)) {
		if (!item->ci_ops->load(item))
			return 0;
	} else if ((item->flags & CIF_MEM_LRU) && item->atime != item->manager->ticker) {
		item->atime = item->manager->ticker;
		ci_mlru_move_to_start(item);
	}
	return item->mem_data;
}

// As ci_get_mem, without a test of the load.
inline void *ci_get_mem_nofail(c_item_t *item)
{
	if (!(item->flags & CIF_MEM_VALID)) {
		item->ci_ops->load(item);
	} else if ((item->flags & CIF_MEM_LRU) && item->atime != item->manager->ticker) {
		item->atime = item->manager->ticker;
		ci_mlru_move_to_start(item);
	}
	return item->mem_data;
}

// As ci_get_mem; the memory does not move until ci_unfix.
inline void *ci_get_mem_fix(c_item_t *item)
{
	if (!(item->flags & CIF_MEM_VALID)) {
		if (!item->ci_ops->load(item))
			return 0;
	} else if ((item->flags & CIF_MEM_LRU) && item->atime != item->manager->ticker) {
		item->atime = item->manager->ticker;
		ci_mlru_move_to_start(item);
	}
	ci_fix(item);
	return item->mem_data;
}

// Handle of the item in the hardware; loads the item when necessary.
inline void *ci_get_hw(c_item_t *item)
{
	if (!(item->flags & CIF_HW_VALID)) {
		item->ci_ops->hw_load(item);
	} else if (item->atime != item->manager->ticker) {
		item->atime = item->manager->ticker;
		ci_hwlru_move_to_start(item);
	}
	return item->hw_data;
}

inline void rpacket_t::inc_refs() { refs++; }
inline void rpacket_t::dec_refs()
{
	if (--refs == 0)
		rend_free_packet(this);
}

inline void r_proto_t::set_next(r_proto_t *const proto) { next = proto; }
inline void r_proto_t::link_next(r_proto_t *const proto)
{
	r_proto_t *p = this;
	while (p->next)
		p = p->next;
	p->next = proto;
}

#endif
