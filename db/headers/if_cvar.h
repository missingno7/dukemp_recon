#ifndef IF_CVAR_H
#define IF_CVAR_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(cvar_get);  // 1 argument words (call sites)
P3_IF_UNPROVEN(cvar_get_list);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(cvar_link);  // 2 argument words (call sites)
P3_IF_UNPROVEN(cvar_register_variable);  // 2 argument words (call sites)

#endif
