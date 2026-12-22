#ifndef PRISM3D_NEW_H
#define PRISM3D_NEW_H
// Global operator new and delete of the main program: every `new' in it is an inlined call of mem_sys_alloc.
#include <stddef.h>
#include "prism3d/prism3d.h"

inline void *operator new(size_t size) { return mem_sys_alloc(size); }
inline void operator delete(void *p) { mem_sys_free(p); }

#endif
