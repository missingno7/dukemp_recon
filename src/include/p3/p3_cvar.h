#ifndef P3_CVAR_H
#define P3_CVAR_H
#include "p3_types.h"

class cvar_t {
public:
    char name[32];  // 0x0
    char def_text[64];  // 0x20
    int type;  // 0x60: 0 integer, 1 float, 2 string (initialised variables of the plugins)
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
    cvar_t *next;  // 0xc4
    cvar_t *prev;  // 0xc8
    void *user;  // 0xcc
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

#endif
