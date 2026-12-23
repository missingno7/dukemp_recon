#ifndef P3_HASH_H
#define P3_HASH_H
#include "p3_list.h"

// Hash tables over byte strings of at most 64 characters. The keys form one list in which equal hash values are neighbours; the table
// grows with the longest chain. Layout: member code; private names inferred.
struct hash_key_t {
    char key[64];  // 0x0
    unsigned char length;  // 0x40
    unsigned int hash;  // 0x44
    union {
        vptrlist_t::node_t *ptr_node;
        vdatalist_t::node_t *data_node;
    };  // 0x48
};

class vdatahash_t {  // class key unknown
    vdatalist_t keys;  // 0x0
    vdatalist_t data;  // 0x10
    vdatalist_t::node_t **table;  // 0x20
    int level;  // 0x24
    void grow();
    vdatalist_t::node_t *find_key(const void *key, unsigned int length);
    void remove_node(vdatalist_t::node_t *n);
public:
    static void init_mm_only(int, int, bmem_manager *);
    P3_API vdatahash_t();
    P3_API ~vdatahash_t();
    P3_API void clear();
    P3_API const vdatalist_t *elements() { return &data; }
    P3_API void *find(const void *, unsigned int);
    P3_API void init_mm(int, int, bmem_manager *);
    P3_API void init_mm(bmem_manager *);
    P3_API void *put(const void *, unsigned int);
    P3_API bool remove_key(const void *, unsigned int);
};

class vptrhash_t {  // class key unknown
    vdatalist_t keys;  // 0x0
    vptrlist_t ptrs;  // 0x10
    vdatalist_t::node_t **table;  // 0x24
    int level;  // 0x28
    void grow();
    vdatalist_t::node_t *find_key(const void *key, unsigned int length);
    void remove_node(vdatalist_t::node_t *n);
public:
    P3_API vptrhash_t();
    P3_API ~vptrhash_t();
    P3_API void clear();
    P3_API const vptrlist_t *elements() { return &ptrs; }
    P3_API void *find(const void *, unsigned int);
    P3_API void put(const void *, unsigned int, void *);
    P3_API void *remove_key(const void *, unsigned int);
    P3_API bool remove_ptr(void *);
};

#endif
