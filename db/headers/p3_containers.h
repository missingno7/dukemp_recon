#ifndef P3_CONTAINERS_H
#define P3_CONTAINERS_H
#include "p3_types.h"
#include "p3_math.h"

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
    vptrlist_t(void);
    vptrlist_t(bmem_manager *);
    ~vptrlist_t(void);
    static unsigned int get_node_size(void);
    P3_API void init_mm(unsigned int, bmem_manager *);
    P3_API void init_mm(bmem_manager *);
    static void init_mm_only(unsigned int, bmem_manager *);
    bmem_manager *get_mm(void);
    unsigned int get_count(void) const;
    P3_API void sort(int (__cdecl *)(const void *, const void *));
    node_t *get_first(void);
    const node_t *get_first(void) const;
    node_t *get_last(void);
    const node_t *get_last(void) const;
    node_t *get_next(node_t *);
    const node_t *get_next(const node_t *) const;
    node_t *get_prev(node_t *);
    const node_t *get_prev(const node_t *) const;
    static void *get_ptr(node_t *);
    static void *get_ptr(const node_t *);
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
    void remove_ptr(void *);
    unsigned char remove_ptr_try(void *); // bool?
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
    vdatalist_t(void);
    vdatalist_t(bmem_manager *);
    ~vdatalist_t(void);
    static unsigned int get_node_size(unsigned int);
    P3_API void init_mm(unsigned int, unsigned int, bmem_manager *);
    P3_API void init_mm(bmem_manager *);
    static void init_mm_only(unsigned int, unsigned int, bmem_manager *);
    unsigned int get_count(void) const;
    P3_API void sort(int (__cdecl *)(const void *, const void *));
    node_t *get_first(void);
    const node_t *get_first(void) const;
    node_t *get_last(void);
    const node_t *get_last(void) const;
    node_t *get_next(node_t *);
    const node_t *get_next(const node_t *) const;
    node_t *get_prev(node_t *);
    const node_t *get_prev(const node_t *) const;
    static void *get_data(node_t *);
    static void *get_data(const node_t *);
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
    unsigned char remove_data_try(void *); // bool?
    P3_API void remove_pos(node_t *);
    P3_API void minsert(vdatalist_t *, node_t *);
    P3_API void mappend(vdatalist_t *, node_t *);
    P3_API void tremove_pos(node_t *);
    P3_API node_t *tremove_first();
    P3_API node_t *tremove_last();
    P3_API void tinsert(node_t *);
    P3_API void tinsert(node_t *, node_t *);
    P3_API void tappend(node_t *);
    P3_API void tappend(node_t *, node_t *);
    // compiler generated: __vecDelDtor
};

class accel_t {  // size 0x28, CV 0x127b
public:
    vec3_t movement_delta;  // 0x0
    vec3_t rotation;  // 0xc
    unsigned long action;  // 0x18
    unsigned char finished;  // 0x1c
    unsigned char sent;  // 0x1d
    float duration;  // 0x20
    unsigned long id;  // 0x24
    // compiler generated: accel_t, operator=
};

class accel_table_t {  // size 0x18, CV 0x132c
    unsigned long free_id;  // 0x0
public:
    unsigned long rcvd_id;  // 0x4
    P3_API accel_table_t();
    P3_API ~accel_table_t();
    P3_API void init_mm(bmem_manager *);
    P3_API void set(accel_t *);
    P3_API void truncate(unsigned long);
    P3_API void eval(vec3_t *, vec3_t *);
    P3_API void flush();
    vdatalist_t accel_table;  // 0x8
    // compiler generated: __vecDelDtor
};

class tmatcher_t {  // size 0x24, CV 0x145a
public:
    P3_API tmatcher_t();
    P3_API tmatcher_t(const tmatcher_t *);
    P3_API ~tmatcher_t();
    P3_API void reset_rules(bool);
    P3_API int reset_rules(unsigned int, unsigned int);
    P3_API void reset_types();
    P3_API void reset_ptrs();
    P3_API void reset_ptr(entity_base_t *);
    P3_API void accept_ptr(entity_base_t *);
    P3_API void accept_subset(unsigned int, unsigned int, bool);
    P3_API void accept_superset(unsigned int, unsigned int, bool);
    P3_API void accept_any(unsigned int, unsigned int, bool);
    P3_API void accept_none(unsigned int, unsigned int, bool);
    P3_API void deny_ptr(entity_base_t *);
    P3_API void deny_subset(unsigned int, unsigned int, bool);
    P3_API void deny_superset(unsigned int, unsigned int, bool);
    P3_API void deny_any(unsigned int, unsigned int, bool);
    P3_API void deny_none(unsigned int, unsigned int, bool);
    P3_API bool validate(entity_base_t *);
    P3_API void inherit(const tmatcher_t *);
    P3_API void inherit_types(const tmatcher_t *);
    P3_API void inherit_ptrs(const tmatcher_t *);
protected:
    vdatalist_t list;  // 0x0
    vdatalist_t ptrs;  // 0x10
    unsigned char unmatched_rc;  // 0x20
    void add_rule(unsigned int, unsigned int, unsigned char, int, unsigned char); // bool?
    // compiler generated: __vecDelDtor
};

class arg_t {  // layout unknown; class key unknown
public:
    P3_API bool separate(const char *, char, int, bool, bool);
};

class dstring_t {  // layout unknown; class key unknown
public:
    P3_API dstring_t(const char *);
    P3_API dstring_t(const char *, unsigned int);
    P3_API dstring_t();
    P3_API ~dstring_t();
    P3_API char *get_buf(unsigned int);
    P3_API void rel_buf(long);
    P3_API void set(const char *);
    P3_API void set(const char *, unsigned int);
};

class font_data_t {  // layout unknown; class key unknown
public:
    P3_API font_data_t();
    P3_API ~font_data_t();
    P3_API void char_info(char, rect_t *, float *, float *);
    P3_API int char_kern(char, char);
    P3_API void char_type(int, rect_t *, rect_t *, unsigned long);
    P3_API void flush();
    P3_API c_item_t *report_shader(int);
    P3_API void select_shader(int);
};

class id_sys_t {  // layout unknown; class key unknown
public:
    P3_API id_sys_t();
    P3_API ~id_sys_t();
    P3_API int get(int);
    P3_API void *get_data(int);
    P3_API void release(int);
    P3_API void reserve(int, bool);
    P3_API void set_data(int, void *);
    P3_API void set_fifo(bool);
};

class mbio_t {  // layout unknown; class key unknown
public:
    P3_API void align(unsigned int);
    P3_API int open(void *, unsigned int);
    P3_API void *read(unsigned int);
    P3_API void *read(void *, unsigned int);
    P3_API void seek(unsigned int, int);
    P3_API void set(void *);
    P3_API void *tell();
    P3_API void *write(unsigned int);
    P3_API void *write(const void *, unsigned int);
};

class spatialhash_t {  // layout unknown; class key unknown
public:
    P3_API spatialhash_t(float = 200.0f, float = 8.0f, unsigned int = 4, float = 3.0f);  // default arguments: `default constructor closure'
    P3_API spatialhash_t(float *, float);
    P3_API ~spatialhash_t();
    P3_API void clear();
    P3_API void insert(vec3_t, vec3_t, void *);
    P3_API const vptrlist_t &query(vec3_t, vec3_t);
    P3_API bool remove(void *);
    P3_API bool update(void *, vec3_t, vec3_t);
};

class vdatahash_t {  // layout unknown; class key unknown
public:
    P3_API vdatahash_t();
    P3_API ~vdatahash_t();
    P3_API void clear();
    P3_API const vdatalist_t *elements();
    P3_API void *find(const void *, unsigned int);
    P3_API void init_mm(int, int, bmem_manager *);
    P3_API void init_mm(bmem_manager *);
    P3_API void *put(const void *, unsigned int);
    P3_API bool remove_key(const void *, unsigned int);
};

class vptrhash_t {  // layout unknown; class key unknown
public:
    P3_API vptrhash_t();
    P3_API ~vptrhash_t();
    P3_API void clear();
    P3_API const vptrlist_t *elements();
    P3_API void *find(const void *, unsigned int);
    P3_API void put(const void *, unsigned int, void *);
    P3_API void *remove_key(const void *, unsigned int);
    P3_API bool remove_ptr(void *);
};

typedef vdatalist_t::node_t packet_node_t;
typedef vptrlist_t::node_t vptrlist_node_t;
#endif
