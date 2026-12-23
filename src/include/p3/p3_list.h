// Lists and their memory manager. A header of its own (our division): spatialhash.cpp includes it in front of the vectors. The place at
// which the compiler compiles the bodies of these destructors depends on the inline code in front of them, see docs/linking.md.
#ifndef P3_LIST_H
#define P3_LIST_H
#include "p3_types.h"
#include <stdlib.h>

// Disabled consistency check of the lists, an empty statement: the unoptimized p3builder.exe shows it at every use. A destructor that holds
// only this check needs no unwind state, but the compiler knows that only after it has compiled the body. The checked condition is
// lost. LIST_NO_CHECK (name ours) is for cd_multi.cpp only, which was probably part of a larger unit (docs/linking.md).
#define LIST_CHECK() do { } while (0)

class bmem_manager {  // size 0x14, CV 0x1074
    // vfptr introduced here
    void *f_block;  // 0x4
    void *f_free_item;  // 0x8
    unsigned int str_size;  // 0xc
    int str_anum;  // 0x10
public:
    P3_API bmem_manager();
    bmem_manager(const bmem_manager &);
    P3_API virtual ~bmem_manager();  // vslot 0
    P3_API void set_pars(unsigned int, int);
    P3_API void set_pars_al(unsigned int, int);
    P3_API void set_pars_als(unsigned int, int, unsigned int);
    P3_API void *alloc();
    P3_API void free(void *);
protected:
    P3_API virtual void *alloc_bm_block();  // vslot 1
    P3_API virtual void free_bm_block(void *);  // vslot 2
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

class vptrlist_t {  // size 0x14, CV 0x1093
public:
    struct node_t {  // size 0xc, CV 0x106d
        node_t *prev;  // 0x0
        node_t *next;  // 0x4
        void *ptr;  // 0x8
    };
protected:
    node_t header;  // 0x0
    bmem_manager *imem;  // 0xc
    unsigned int count;  // 0x10
public:
    vptrlist_t(void) { header.prev = NULL; header.next = NULL; count = 0; }
    vptrlist_t(bmem_manager *mm) { header.prev = NULL; header.next = NULL; imem = mm; count = 0; }  // body from prism3d 0x1ac20
    ~vptrlist_t(void) { LIST_CHECK(); }
    static unsigned int get_node_size(void) { return sizeof(node_t); }
    P3_API void init_mm(unsigned int, bmem_manager *);
    P3_API void init_mm(bmem_manager *mm) { imem = mm; }
    static void init_mm_only(unsigned int n, bmem_manager *mm) { mm->set_pars(get_node_size(), n); }
    bmem_manager *get_mm(void) { return imem; }  // body inferred, used by object_e.cpp
    unsigned int get_count(void) const { return count; }
    P3_API void sort(int (__cdecl *)(const void *, const void *));
    node_t *get_first(void) { return header.next; }
    const node_t *get_first(void) const { return header.next; }
    node_t *get_last(void) { return header.prev; }
    const node_t *get_last(void) const { return header.prev; }
    node_t *get_next(node_t *n) { return n->next; }
    const node_t *get_next(const node_t *n) const { return n->next; }
    node_t *get_prev(node_t *n) { return n->prev; }
    const node_t *get_prev(const node_t *n) const { return n->prev; }
    static void *get_ptr(node_t *n) { return n->ptr; }
    static void *get_ptr(const node_t *n) { return n->ptr; }
    static void set_ptr(node_t *, void *);
    P3_API void *remove_first();
    P3_API void *remove_last();
    P3_API node_t *insert(void *);
    P3_API node_t *insert(node_t *, void *);
    P3_API node_t *append(void *);
    P3_API node_t *append(node_t *, void *);
    P3_API void move_to_start(node_t *);
    P3_API void move_to_end(node_t *);
    P3_API void *remove_pos(node_t *);
    void remove_ptr(void *p) { remove_pos(find_ptr(p, NULL)); }  // body inferred, proven by component in duke_base 0xe6f90
    bool remove_ptr_try(void *p)	// body inferred, proven by component in duke_base 0x71e90
    {
        node_t *n = find_ptr_try(p, NULL);
        if (n) {
            remove_pos(n);
            return true;
        }
        return false;
    }
    P3_API void remove_all();
    P3_API node_t *find_ptr(const void *, node_t *);
    P3_API node_t *find_ptr_try(const void *, node_t *);
    P3_API void minsert_all(vptrlist_t *);
    P3_API void mappend_all(vptrlist_t *);
    // compiler generated: __vecDelDtor
};

class vdatalist_t {  // size 0x10, CV 0x130a
public:
    struct node_t {  // size 0x8, CV 0x10c5
        node_t *prev;  // 0x0
        node_t *next;  // 0x4
    };
protected:
    node_t header;  // 0x0
    bmem_manager *imem;  // 0x8
    unsigned int count;  // 0xc
public:
    vdatalist_t(void) { header.next = NULL; header.prev = NULL; count = 0; }
    vdatalist_t(bmem_manager *);
#ifndef LIST_NO_CHECK
    ~vdatalist_t(void) { LIST_CHECK(); }
#endif
    static unsigned int get_node_size(unsigned int size) { return (sizeof(node_t) + size + 3) & ~3; }
    P3_API void init_mm(unsigned int, unsigned int, bmem_manager *);
    P3_API void init_mm(bmem_manager *mm) { imem = mm; }
    static void init_mm_only(unsigned int size, unsigned int n, bmem_manager *mm) { mm->set_pars(get_node_size(size), n); }
    unsigned int get_count(void) const { return count; }
    P3_API void sort(int (__cdecl *)(const void *, const void *));
    node_t *get_first(void) { return header.next; }
    const node_t *get_first(void) const { return header.next; }
    node_t *get_last(void) { return header.prev; }
    const node_t *get_last(void) const { return header.prev; }
    node_t *get_next(node_t *n) { return n->next; }
    const node_t *get_next(const node_t *n) const { return n->next; }
    node_t *get_prev(node_t *n) { return n->prev; }
    const node_t *get_prev(const node_t *n) const { return n->prev; }
    static void *get_data(node_t *n) { return n + 1; }
    static void *get_data(const node_t *n) { return (void *)(n + 1); }
    P3_API void remove_first();
    P3_API void remove_last();
    P3_API void remove_all();
    P3_API node_t *insert();
    P3_API node_t *insert(node_t *);
    P3_API node_t *append();
    P3_API node_t *append(node_t *);
    P3_API void move_to_start(node_t *);
    P3_API void move_to_end(node_t *);
    P3_API node_t *find_data(const void *);
    P3_API node_t *find_data_try(const void *);
    void remove_data(void *);
    bool remove_data_try(void *);
    P3_API void remove_pos(node_t *);
    P3_API void minsert(vdatalist_t *l, node_t *n) { l->tremove_pos(n); tinsert(n); }
    P3_API void mappend(vdatalist_t *l, node_t *n) { l->tremove_pos(n); tappend(n); }
    P3_API void tremove_pos(node_t *);
    P3_API node_t *tremove_first();
    P3_API node_t *tremove_last();
    P3_API void tinsert(node_t *);
    P3_API void tinsert(node_t *, node_t *);
    P3_API void tappend(node_t *);
    P3_API void tappend(node_t *, node_t *);
    // compiler generated: __vecDelDtor
};

#endif
