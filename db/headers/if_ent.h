#ifndef IF_ENT_H
#define IF_ENT_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(ent_kill);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ent_script_spawn);  // 2 argument words (call sites and callee)
P3_IF_UNPROVEN(ent_spawn);  // 1 argument words (call sites)
P3_IF_UNPROVEN(ent_string_spawn);  // 1 argument words (call sites and callee)

#endif
