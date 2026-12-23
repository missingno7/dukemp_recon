#ifndef IF_BIND_H
#define IF_BIND_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct bind_t;
P3_IF(void, bind_add_cmd, (const char *, const char *, bool, bool));
P3_IF(void, bind_add_imp, (const char *, const char *, int, bool));
P3_IF(bind_t *, bind_get, (const char *));
P3_IF(bool, bind_del, (bind_t *));
P3_IF(void, bind_del_impulsealias, (const char *, int));
P3_IF(void, bind_del_impulsealias_rng, (const char *, int, int, int));
P3_IF(bool, bind_del_command, (const char *));
P3_IF(void, bind_execute, (bind_t *));

#endif
