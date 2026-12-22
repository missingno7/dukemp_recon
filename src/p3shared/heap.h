// Every module sends new and delete to the engine heap. Inline operators: the calls to them never appear in the binaries.
#ifndef HEAP_H
#define HEAP_H
#include "p3/if_mm.h"
inline void *operator new(size_t n) { return mem_sys_alloc(n); }
inline void operator delete(void *p) { mem_sys_free(p); }
#endif
