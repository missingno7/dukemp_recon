#ifndef P3_CONTAINERS_H
#define P3_CONTAINERS_H
#include "p3_types.h"
#include <stdlib.h>
#include "p3_math.h"
#include "p3_list.h"
#include "p3_accel.h"

// Assertion that is compiled out; the block that it leaves behind aligns the code after it. The conditions are ours.
#ifndef V_ASSERT
#define V_ASSERT(exp) do { } while (0)
#endif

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
    bool unmatched_rc;  // 0x20
    void add_rule(unsigned int, unsigned int, bool, int, bool);
    // compiler generated: __vecDelDtor
};

// Command line split into words. Layout: separate(); names inferred.
class arg_t {  // class key unknown
public:
    enum { BUF_SIZE = 0x800, MAX_ARGS = 0x80 };
    char buf[BUF_SIZE];  // 0x0
    char *argv[MAX_ARGS];  // 0x800
    int argc;  // 0xa00
    P3_API bool separate(const char *, char, int, bool, bool);
};

// Growing string: one pointer to the text, whose length and capacity stand in front of it. Private names are inferred.
class dstring_t {  // class key unknown
    struct buf_t {
        unsigned int length;  // without the terminator
        unsigned int size;    // 0: the shared empty string
    };
    char *text;  // 0x0
    static buf_t empty_buf;
    static buf_t *text_buf(const char *t) { return (buf_t *)t - 1; }
    static unsigned int buf_size(unsigned int length) { return sizeof(buf_t) + length + 1; }
    static buf_t *get_empty() { return &empty_buf; }
    static bool is_empty_buf(const buf_t *b) { return b->size == 0; }
    static buf_t *alloc_buf(unsigned int length);
    static void free_buf(buf_t *b);
    static buf_t *new_buf(const char *s, unsigned int length);
public:
    unsigned int get_length() const { return text_buf(text)->length; }
    const char *get_text() const { return text; }
    dstring_t &operator=(const char *s) { set(s); return *this; }
    dstring_t &operator=(const dstring_t &s) { set(s.text, s.get_length()); return *this; }  // body from the inlined copy in duke_base 0xca7c0
    P3_API dstring_t(const char *);
    P3_API dstring_t(const char *, unsigned int);
    P3_API dstring_t();
    P3_API ~dstring_t();
    P3_API char *get_buf(unsigned int);
    P3_API void rel_buf(long);
    P3_API void set(const char *);
    P3_API void set(const char *, unsigned int);
};

class font_data_t {  // size 0x2874; layout and names from the exported methods (ours)
public:
    enum { FONT_QUADS = 650, FONT_VERTS = FONT_QUADS * 6 };
    struct kern_t {
        char c;
        signed char kern;
    };
    struct glyph_t {  // size 0x20
        rect_t uv;  // 0x0
        int width;  // 0x10
        int height;  // 0x14
        kern_t *kern_first;  // 0x18
        kern_t *kern_last;  // 0x1c
        void clear()  // name inferred
        {
            uv.l = 0.0f;
            uv.r = 0.0f;
            uv.t = 0.0f;
            uv.b = 0.0f;
            width = 0;
            height = 0;
            kern_first = NULL;
            kern_last = NULL;
        }
    };
    float texel_x;  // 0x0
    float texel_y;  // 0x4
    void *buffer;  // 0x8
    vec3_t *xyz;  // 0xc
    unsigned long *color;  // 0x10
    vec2_t *st;  // 0x14
    c_item_t *shader[16];  // 0x18
    glyph_t glyph[256];  // 0x58
    int unk_2058[512];  // 0x2058
    int quad_max;  // 0x2858
    int quad_count;  // 0x285c
    int shader_count;  // 0x2860
    c_item_t *current;  // 0x2864
    int unk_2868;
    float height;  // 0x286c  of a line; pml_render
    char default_kern;  // 0x2870
    void alloc_buffers();
    void free_buffers();
    P3_API font_data_t();
    P3_API ~font_data_t();
    P3_API void char_info(char, rect_t *, float *, float *);
    P3_API int char_kern(char, char);
    P3_API void char_type(int, rect_t *, rect_t *, unsigned long);
    P3_API void flush();
    P3_API c_item_t *report_shader(int);
    P3_API void select_shader(int);
};

// Allocator of integer ids. Layout: member code; private names inferred.
class id_sys_t {  // class key unknown
    struct node_t {  // size 0x14
        int id;  // 0x0, -1 - id while the entry is free
        bool reserved;  // 0x4
        void *data;  // 0x8
        node_t *next;  // 0xc
        node_t *prev;  // 0x10
    };
    bool fifo;  // 0x0, append released ids instead of prepending them
    node_t *nodes;  // 0x4
    node_t *first;  // 0x8
    node_t *last;  // 0xc
    int count;  // 0x10
    void insert_free(node_t *);
    node_t *remove_free(node_t *);
    void grow(int);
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

// Reader and writer over a memory block.
class mbio_t {  // layout: member code; field names inferred; class key unknown
    char *base;  // 0x0
    char *ptr;  // 0x4
    unsigned int size;  // 0x8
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

typedef vdatalist_t::node_t packet_node_t;
typedef vptrlist_t::node_t vptrlist_node_t;
#endif
