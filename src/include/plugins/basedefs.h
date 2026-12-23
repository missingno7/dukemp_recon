// Base definitions of every plugin and of duke_base. File name: pmd.dll debug information (basedefs.h, lines 424 and 429).
#ifndef BASEDEFS_H
#define BASEDEFS_H

extern "C" void *(*mem_sys_alloc)(unsigned int size);
extern "C" void (*mem_sys_free)(void *addr);

// Global operators of the engine heap.
inline void *operator new(unsigned int size) { return mem_sys_alloc(size); }
inline void operator delete(void *addr) { mem_sys_free(addr); }

#endif
