// Shared by the two hash tables, vhash.cpp and vdatahash.cpp.
#ifndef VHASH_H
#define VHASH_H
#include "p3/p3_containers.h"

extern unsigned int (*hash_func[7])(const void *, unsigned int);
extern int hash_bits[7];
extern bmem_manager key_mm;
extern int mem_used;
extern bool key_mm_ready;

template<class T> inline T min_(T a, T b) { return a < b ? a : b; }

#define TABLE_SIZE (1 << hash_bits[level])
#endif
