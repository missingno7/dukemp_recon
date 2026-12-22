// Memory pools of the renderer (0x1df40-0x1f520). File name: ours. Function names: see config/symbols_exe.json.
// Only the last function so far.
#include "prism3d/prism3d.h"
#include "prism3d/rend.h"

inline void operator delete(void *p) { mem_sys_free(p); }

extern vptrlist_t rend_pools;  // name ours

void rend_unregister_pool(r_pool_t *pool)
{
	rend_pools.remove_pos(rend_pools.find_ptr(pool, 0));
	delete pool;
}
