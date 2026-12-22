#ifndef IF_CVAR_H
#define IF_CVAR_H
#include "p3_types.h"
class cvar_t;
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(cvar_register_variable);  // 2 argument words (call sites)
P3_IF_UNPROVEN(cvar_link);  // 2 argument words (call sites)
P3_IF(cvar_t *, cvar_get, (const char *));  // signature: host source and call sites, ours
P3_IF_UNPROVEN(cvar_get_list);  // at least 0 argument words (callee)

#endif
