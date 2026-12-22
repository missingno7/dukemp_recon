#ifndef P3_DEFS_H
#define P3_DEFS_H
#include "p3_types.h"

// Console variable. Layout: member code; field names inferred. A linked variable forwards to another one.
class cvar_t {
public:
    char name[32];  // 0x0
    char def_text[68];  // 0x20
    bool (*callback)(cvar_t *, const char *);  // 0x64: checks a new value
    bool unk_68;
    bool read_only;  // 0x69: value points to memory of the program
    bool unk_6a;
    int unk_6c;
    bool changed;  // 0x70
    bool unk_71;
    char text[66];  // 0x72
    const char *value;  // 0xb4
    const char *def_value;  // 0xb8
    cvar_t *target;  // 0xbc
    cvar_t *source;  // 0xc0
    int unk_c4;
    int unk_c8;
    const char *get_value();
    const char *get_default();
    P3_API bool is_read_only();
    P3_API void link(cvar_t *);
    P3_API void print();
    P3_API bool ptr(const char *);
    P3_API void reset();
    P3_API bool set(const char *);
    P3_API void set_default();
    P3_API bool store(void *);
    P3_API void unlink();
};

class def_obj_t {  // layout unknown
public:
    P3_API def_obj_t(bmem_manager *, bmem_manager *);
    P3_API ~def_obj_t();
    P3_API def_entry_t *add(const char *, const char *, void *, int);
    P3_API bool based_on(const char *);
    P3_API void clear();
    P3_API void copy(def_obj_t *);
    P3_API void copy_unique(def_obj_t *, def_obj_t *);
    P3_API def_entry_t *find(const char *, int);
    P3_API vec3_t get_anglepoint(const char *, int);
    P3_API bool get_bool(const char *, int);
    P3_API def_pool_t *get_children();
    P3_API vec4_t get_color(const char *, int);
    P3_API const char *get_dvalue(const char *, const char *, int);
    P3_API const char *get_entry_first(void **);
    P3_API const char *get_entry_next(void **);
    P3_API int get_int(const char *, int);
    P3_API const char *get_name();
    P3_API vec3_t get_point(const char *, int);
    P3_API float get_real(const char *, int);
    P3_API rect_t get_rect(const char *, int);
    P3_API void *get_udata(const char *, int);
    P3_API const char *get_value(const char *, int);
    P3_API static void init_mm_only(bmem_manager *, bmem_manager *);
    P3_API void lock();
    P3_API bool remove(const char *);
    P3_API void replace(def_obj_t *);
    P3_API void set_anglepoint(const char *, const vec3_t &, int);
    P3_API void set_bool(const char *, bool, int);
    P3_API void set_color(const char *, const vec4_t &, int);
    P3_API void set_int(const char *, int, int);
    P3_API void set_point(const char *, const vec3_t &, int);
    P3_API void set_real(const char *, float, int);
    P3_API void set_rect(const char *, const rect_t &, int);
    P3_API void set_udata(const char *, void *, int);
    P3_API void set_value(const char *, const char *, int);
    P3_API void unlock();
};

class def_pool_t {  // layout unknown
public:
    P3_API def_pool_t();
    P3_API ~def_pool_t();
    P3_API void add_object(def_obj_t *);
    P3_API void clear();
    P3_API static void encrypt_file(const char *, int);
    P3_API def_obj_t *find(const char *, int);
    P3_API int get_count();
    P3_API const vptrlist_t *get_list();
    P3_API void list_by_class(const char *, def_pool_t *);
    P3_API void list_to(def_pool_t *);
    P3_API def_obj_t *new_object(const char *, int);
    P3_API bool parse(text_parser_t *, bool);
    P3_API bool read_from(void *);
    P3_API bool remove_object(def_obj_t *);
    P3_API void write_to(void *);
};

// Reads tokens from a text block; `#` starts a comment. Layout: member code; field names inferred.
class text_parser_t {
    unsigned long size;  // 0x0
    const char *start;  // 0x4
    const char *ptr;  // 0x8
    const char *end;  // 0xc
    int line;  // 0x10
    const char *last_ptr;  // 0x14: state before the last read
    int last_line;  // 0x18
public:
    P3_API text_parser_t();
    P3_API ~text_parser_t();
    P3_API unsigned long finished_reading();
    P3_API unsigned long measure_block();
    P3_API int read_char();
    P3_API int read_float(float *, int);
    P3_API int read_int(int *, int, int);
    P3_API unsigned long read_line(char *, unsigned long);
    P3_API unsigned long read_one_line(char *, unsigned long);
    P3_API int read_string(char *, int, char);
    P3_API unsigned long read_token(char *, unsigned long);
    P3_API int read_vector(float *, int, int);
    P3_API int report_current_line();
    P3_API const char *report_parse_ptr();
    P3_API void reset();
    P3_API void set_buffer(const void *, unsigned long);
    P3_API unsigned long skip_block();
    P3_API void skip_line();
    P3_API void skip_spaces();
    P3_API void skip_whitespace();
    P3_API void undo_read();
};

#endif
