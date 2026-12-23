// spatialhash_t of p3shared (exports). No other code of ours uses the class, so its declaration stays here.
#ifndef P3SHARED_SPATIALHASH_H
#define P3SHARED_SPATIALHASH_H

#include "p3/p3_containers.h"

class spatialhash_level_t;  // one grid of a spatialhash_t; name ours, defined in spatialhash.cpp

// Objects with an axis aligned box, found by the cells of several grids of growing cell size. Layout: member code; private
// names ours.
class spatialhash_t {  // size 0x402c; class key unknown
    spatialhash_level_t *levels;  // 0x0
    unsigned int level_count;  // 0x4
    vdatalist_t objects;  // 0x8; data: spatialhash_object_t
    vdatalist_t::node_t *table[0x1000];  // 0x18; hash of the object's key
    vptrlist_t result;  // 0x4018
    void init(float *, float);
    vdatalist_t::node_t *find(void *);
    vdatalist_t::node_t *add(void *);
    void erase(vdatalist_t::node_t *);
public:
    P3_API spatialhash_t(float = 200.0f, float = 8.0f, unsigned int = 4, float = 3.0f);  // default arguments: `default constructor closure'
    P3_API spatialhash_t(float *, float) throw();  // no unwind states in the original, unlike the other constructor
    P3_API ~spatialhash_t() throw();
    P3_API void clear();
    P3_API void insert(vec3_t, vec3_t, void *);
    P3_API const vptrlist_t &query(vec3_t, vec3_t);
    P3_API bool remove(void *);
    P3_API bool update(void *, vec3_t, vec3_t);
};

#endif
