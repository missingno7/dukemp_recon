#ifndef P3_MEMORY_H
#define P3_MEMORY_H
#include "p3_types.h"

struct c_link_t {  // size 0x8, CV 0x101b
    union {
        c_item_t *prev;  // 0x0
        c_item_t *first;  // 0x0
    };
    union {
        c_item_t *next;  // 0x4
        c_item_t *last;  // 0x4
    };
};

class c_item_t {  // size 0x98, CV 0x1019
public:
    unsigned short flags;  // 0x0
    unsigned short atime;  // 0x2
    unsigned long index;  // 0x4
    union {
        void *mem_data;  // 0x8
        unsigned long mem_offset;  // 0x8
    };
    void *hw_data;  // 0xc
    c_link_t group;  // 0x10
    c_link_t hw_lru;  // 0x18
    memory_manager *manager;  // 0x20
    c_item_t *parent;  // 0x24
    c_item_ops *ci_ops;  // 0x28
    void *user_p;  // 0x2c
    void *im_data;  // 0x30
    c_item_t *first_child;  // 0x34
    c_link_t m_lru;  // 0x38
    unsigned long size;  // 0x40
    unsigned long refs;  // 0x44
    unsigned long locked;  // 0x48
    unsigned long fixed;  // 0x4c
    unsigned long hw_refs;  // 0x50
    short prio;  // 0x54
    unsigned short name_hash;  // 0x56
    char name[64];  // 0x58
    void clean(void);
    int set_name(const char *);
    int set_name_inval(const char *);
    int inc_refs(int);
    int dec_refs(int);
    int lock(int);
    int unlock(int);
    int fix(int);
    int unfix(int);
    int hw_inc_refs(void);
    int hw_dec_refs(void);
    void hwlru_add(void);
    void hwlru_remove(void);
    void hwlru_move_to_start(void);
    void mlru_add(void);
    void mlru_remove(void);
    void mlru_move_to_start(void);
    void *get_hw_inval(void);
    void *get_hw(void);
    void *get_mem_inval(unsigned char); // bool?
    void *get_mem(void);
    void *get_mem_fix(void);
    void *get_mem_val_fix(void);
    void *alloc_mem(unsigned int);
    void free_mem(void);
    void mem_invalidate(void);
    void hw_invalidate(void);
    void pre_free_and_destroy(void);
    void free_and_destroy(void);
    void add_child(c_item_t *);
    static void remove_child(c_item_t *);
    void precache_remove(void);
};

class memory_manager {  // size 0x80, CV 0x101e
public:
    enum __unnamed {  // CV 0x1005
        SECLEVEL_AR_SIZE = 256,
        SECLEVEL_AR_MASK = 255,
    };
    struct lru_data {  // size 0x8, CV 0x1020
        c_item_t *first;  // 0x0
        c_item_t *last;  // 0x4
    };
    struct hw_type_data {  // size 0x4c, CV 0x1022
        lru_data lru;  // 0x0
        char name[64];  // 0x8
        int refs;  // 0x48
    };
    struct reg_type_data {  // size 0x44, CV 0x1008
        char name[64];  // 0x0
        int refs;  // 0x40
    };
    struct mem_pool {  // size 0x10, CV 0x100a
        void *mem;  // 0x0
        void *amem;  // 0x4
        unsigned int size;  // 0x8
        unsigned int asize;  // 0xc
    };
    struct loader_info {  // size 0x8, CV 0x1024
        void *loader;  // 0x0
        c_item_t *(*createfunc)(void *, memory_manager *, const char *);  // 0x4
    };
    struct mem_block {  // size 0x18, CV 0x1029
        mem_block *prev;  // 0x0
        mem_block *next;  // 0x4
        unsigned int size;  // 0x8
        union {
            struct {
                mem_block *prevs;  // 0x0
                mem_block *nexts;  // 0x4
                mem_block *firstsame;  // 0x8
            } f;  // 0xc, size 0xc
            struct {
                c_item_t *item;  // 0x0
            } u;  // 0xc, size 0x4
        };
    };
    loader_info **loaders;  // 0x0
    int num_loaders;  // 0x4
    int nlp_loaders;  // 0x8
    mem_pool **memories;  // 0xc
    unsigned int num_mems;  // 0x10
    c_item_t **citems;  // 0x14
    unsigned int num_citas;  // 0x18
    c_item_t *f_unused;  // 0x1c
    c_item_t *f_anunused;  // 0x20
    c_item_t *f_alloc;  // 0x24
    c_item_t *f_mfree;  // 0x28
    c_item_t *f_precache;  // 0x2c
    mem_block *f_freemem;  // 0x30
    lru_data mem_lru;  // 0x34
    hw_type_data **hw_types;  // 0x3c
    unsigned int num_hwtypes;  // 0x40
    reg_type_data **res_types;  // 0x44
    unsigned int num_restypes;  // 0x48
    unsigned short ticker;  // 0x4c
    unsigned __int64 mal_allocated;  // 0x50
    unsigned __int64 mal_freed;  // 0x58
    unsigned __int64 mci_allocated;  // 0x60
    unsigned __int64 mci_freed;  // 0x68
    unsigned __int64 mst_allocated;  // 0x70
    unsigned __int64 mst_freed;  // 0x78
    memory_manager(void);
    ~memory_manager(void);
    static unsigned short hash_name(const char *, int);
    int add_mem_pool(void *, unsigned int);
    void *remove_mem_pool(int);
    int register_loader(void *, c_item_t *(*)(void *, memory_manager *, const char *), unsigned char); // bool?
    void unregister_loader(int);
    int register_hwtype(const char *, int);
    int unregister_hwtype(int);
    int register_restype(const char *, int);
    int unregister_restype(int);
    c_item_t *get_resource(const char *);
    c_item_t *precache_resource(const char *);
    c_item_t *get_resource_fld(const char *, void *, c_item_t *(*)(void *, memory_manager *, const char *));
    c_item_t *precache_resource_fld(const char *, void *, c_item_t *(*)(void *, memory_manager *, const char *));
    c_item_t *get_new_item(void);
    c_item_t *get_new_anitem(void);
    void release_item(c_item_t *);
    void hw_free_unreferenced(int);
    void mem_free_unreferenced(int);
    void hw_free_all(int);
    void mem_free_all(int);
    unsigned int remove_unreferenced(int);
    void modify_flags(int, unsigned short, unsigned short);
    void hw_free_all_ops(c_item_ops *);
    void hw_free_unreferenced_ops(c_item_ops *);
    void mem_free_all_ops(c_item_ops *);
    void mem_free_unreferenced_ops(c_item_ops *);
    unsigned int remove_unreferenced_ops(c_item_ops *);
    void child_remove_ops(c_item_ops *);
    void modify_flags_ops(c_item_ops *, unsigned short, unsigned short);
    void precache_destroy(void);
    void precache_force_load(void);
    void item_precache_remove(c_item_t *);
    void *alloc_im(c_item_t *, unsigned int);
    void free_im(c_item_t *);
    void *alloc_mem(unsigned int, c_item_t *);
    void free_mem(void *);
    void insert_free_mb(mem_block *);
    void sremove_free_mb(mem_block *);
    void item_add_child(c_item_t *, c_item_t *);
    void item_remove_child(c_item_t *);
    int hwlru_free_last(int);
    int mlru_free_last(void);
    void tick(void);
    void log_dump(int);
    void defragment(unsigned int);
    void integrity(void);
    // compiler generated: __vecDelDtor
};

struct c_item_ops {  // size 0x20, CV 0x104a
    void *(*load)(c_item_t *);  // 0x0
    void (*free)(c_item_t *);  // 0x4
    void (*move)(c_item_t *, void *);  // 0x8
    void (*hw_load)(c_item_t *);  // 0xc
    void (*hw_free)(c_item_t *);  // 0x10
    void (*destroy)(c_item_t *);  // 0x14
    int hw_type;  // 0x18
    int res_type;  // 0x1c
};

#endif
