#ifndef P3_EVALUE_H
#define P3_EVALUE_H
#include "p3_types.h"

class wire_t {  // size 0x44, CV 0x1350
public:
    P3_API wire_t();
    char dest_name[64];  // 0x0
    wire_t *next;  // 0x40
};

class pin_t {  // size 0x68, CV 0x135a
    // vfptr introduced here
public:
    P3_API pin_t();
    pin_t(const pin_t &);
    P3_API virtual ~pin_t();  // vslot 0
    pin_assign_t assignment;  // 0x4
    pin_type_t type;  // 0x8
    pin_t *next;  // 0xc
    bool accessible;  // 0x10
    char name[64];  // 0x11
    unsigned long changed;  // 0x54
    unsigned long value;  // 0x58
    unsigned long origin_uid;  // 0x5c
    unsigned long origin_sid;  // 0x60
    wire_t *wires;  // 0x64
    P3_API void reset();
    P3_API void set();
    P3_API void set_name(const char *);
    P3_API void set_type(pin_type_t);
    P3_API void set_access(bool);
    P3_API void assign(pin_assign_t);
    P3_API void connect(const char *);
    P3_API void disconnect(const char *);
    P3_API void disconnect_all();
    P3_API virtual void receive(unsigned long, unsigned long, unsigned long);  // vslot 1
    P3_API void send(unsigned long, unsigned long, unsigned long);
    P3_API bool is_accessible();
    unsigned long get_value() const { return value; }  // HYPOTHESIS, name ours: 0x18470 has one more inline call than the member access gives
    // compiler generated: operator=, __local_vftable_ctor_closure, __vecDelDtor (vslot 0)
};

struct evalue_def_t {  // size 0x5c, CV 0x13f7
    evalue_def_t *next;  // 0x0
    const char *name;  // 0x4
    unsigned int name_hash;  // 0x8
    const void *orig;  // 0xc
    evalue_type_t type;  // 0x10
    int type_flags;  // 0x14
    unsigned int evalue_size;  // 0x18
    int max_table_size;  // 0x1c
    long offs;  // 0x20
    long offs_flags;  // 0x24
    long offs_table_size;  // 0x28
    evalue_def_t *overrides;  // 0x2c
    unsigned int (*get)(const void *, evalue_def_t *, unsigned int, char *, unsigned int);  // 0x30
    bool (*set)(void *, evalue_def_t *, unsigned int, const char *);  // 0x34
    void (*remove)(void *, evalue_def_t *, unsigned int, unsigned int);  // 0x38
    bool (*insert)(void *, evalue_def_t *, unsigned int, unsigned int);  // 0x3c
    void (*realloc)(void *, evalue_def_t *, unsigned int);  // 0x40
    bool (*diff_orig)(const void *, evalue_def_t *, unsigned int);  // 0x44
    void (*constr)(void *, evalue_def_t *, unsigned int, unsigned int);  // 0x48
    void (*destr)(void *, evalue_def_t *, unsigned int, unsigned int);  // 0x4c
    void (*bstore)(void *, evalue_def_t *, unsigned int, void *, long (*)(void *, const void *, unsigned int));  // 0x50
    void (*brestore)(void *, evalue_def_t *, unsigned int, void *, long (*)(void *, void *, unsigned int));  // 0x54
    void *extra;  // 0x58
};

class pin_acc_t : public pin_t {  // class key unknown; base: use of the pin_t fields
public:
    P3_API virtual void receive(unsigned long, unsigned long, unsigned long);
};

P3_API void evaluedef_update(evalue_def_t *);
P3_API void me_bool_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_bool_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_bool_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_bool_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_bool_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_dstring_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_dstring_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API void me_dstring_constr(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API void me_dstring_destr(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API bool me_dstring_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_dstring_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_dstring_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_gen_brestore(void *, evalue_def_t *, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_gen_bstore(void *, evalue_def_t *, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API void me_gen_constr(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API void me_gen_destr(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API bool me_gen_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API bool me_gen_diff_orig_tautol(const void *, evalue_def_t *, unsigned int);
P3_API bool me_gen_insert(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API void me_gen_realloc(void *, evalue_def_t *, unsigned int);
P3_API void me_gen_remove(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API void me_int_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_int_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_int_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_int_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_int_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_invalid_call();
P3_API void me_point_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_point_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_point_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_point_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_point_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_real_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_real_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_real_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_real_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_real_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_rect_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_rect_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_rect_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_rect_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_rect_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_string_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_string_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API void me_string_constr(void *, evalue_def_t *, unsigned int, unsigned int);
P3_API bool me_string_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_string_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_string_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_u32_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_u32_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_u32_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_u32_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_u32_set(void *, evalue_def_t *, unsigned int, const char *);
P3_API void me_unsigned_brestore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, void *, unsigned int));
P3_API void me_unsigned_bstore(void *, evalue_def_t *, unsigned int, void *, long (__cdecl *)(void *, const void *, unsigned int));
P3_API bool me_unsigned_diff_orig(const void *, evalue_def_t *, unsigned int);
P3_API unsigned int me_unsigned_get(const void *, evalue_def_t *, unsigned int, char *, unsigned int);
P3_API bool me_unsigned_set(void *, evalue_def_t *, unsigned int, const char *);
#endif
