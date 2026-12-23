// Allocation of the vertex arrays of a mesh; names ours. STRONG: without an inline helper VC6 multiplies a count by eight
// with `shl`, the original has `lea edx, [eax*8]` in actor_proj_gray_e::init_meshes (0x414e0), 0x49650 and 0xc9220. The arrays
// of indices and colors need the second form.
#ifndef GAME_ALLOC_ARRAY_H
#define GAME_ALLOC_ARRAY_H
#include "p3/p3_system.h"

template<class T> inline T *alloc_array(int count)
{
	return (T *)mem_sys_alloc(count * sizeof(T));
}

inline void *alloc_bytes(unsigned int size)
{
	return mem_sys_alloc(size);
}

#endif
