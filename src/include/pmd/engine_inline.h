#ifndef PMD_ENGINE_INLINE_H
#define PMD_ENGINE_INLINE_H
// Bodies of engine header inlines used by pmd.dll. Class and method names: debug information. Bodies: recovered from the
// inlined copies in pmd.dll. They belong into p3_memory.h / p3_render.h / p3_math.h.
#include "p3/p3_math.h"
#include "p3/p3_memory.h"
#include "p3/p3_containers.h"
#include "p3/p3_render.h"
#include "p3/if_ci.h"
#include "p3/if_rend.h"

// c_item_t::flags (names are ours)
#define CIF_LRU       0x0001  // memory is discardable: tracked by atime and the memory LRU list
#define CIF_KEEP      0x0002
#define CIF_MEM_VALID 0x0008  // mem_data is loaded
#define CIF_ANONYMOUS 0x0010

inline int c_item_t::lock(int count)
{
	c_item_t *item = parent ? parent : this;
	item->locked += count;
	return item->locked;
}

inline int c_item_t::unlock(int count)
{
	c_item_t *item = parent ? parent : this;
	item->locked -= count;
	if (!item->locked && !((flags & (CIF_LRU | CIF_KEEP)) + fixed))
		ci_mlru_add(this);
	return item->locked;
}

inline int c_item_t::fix(int count)
{
	c_item_t *item = parent ? parent : this;
	item->fixed += count;
	return item->fixed;
}

inline int c_item_t::unfix(int count)
{
	c_item_t *item = parent ? parent : this;
	item->fixed -= count;
	if (!item->fixed && !((flags & (CIF_LRU | CIF_KEEP)) + locked))
		ci_mlru_add(this);
	return item->fixed;
}

// memory if it is loaded, NULL otherwise
inline void *c_item_t::get_mem_inval(unsigned char)
{
	if (!(flags & CIF_MEM_VALID))
		return NULL;
	return mem_data;
}

inline void *c_item_t::get_mem(void)
{
	if (!(flags & CIF_MEM_VALID))
		ci_ops->load(this);
	else if ((flags & CIF_LRU) && atime != manager->ticker) {
		atime = manager->ticker;
		ci_mlru_move_to_start(this);
	}
	return mem_data;
}

inline void *c_item_t::get_mem_fix(void)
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

inline void rpacket_t::dec_refs(void)
{
	refs--;
	if (!refs)
		rend_free_packet(this);
}

inline c_item_t *rpacket_t::get_item(void) const { return item; }

// The original is hand-written x87 code: p3builder.exe has the same instructions (0x1a9a4) in an unoptimized build. Users of lerp
// can not match from C++.
inline vec3_t &vec3_t::lerp(const vec3_t &a, const vec3_t &b, float t)
{
	x = a.x + (b.x - a.x) * t;
	y = a.y + (b.y - a.y) * t;
	z = a.z + (b.z - a.z) * t;
	return *this;
}

#endif
