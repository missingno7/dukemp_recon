#ifndef IF_BIND_H
#define IF_BIND_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(bind_add_cmd);  // 4 argument words (call sites)
P3_IF_UNPROVEN(bind_add_imp);  // 4 argument words (call sites)
P3_IF_UNPROVEN(bind_get);  // 1 argument words (call sites and callee)
P3_IF_UNPROVEN(bind_del);  // 1 argument words (call sites)
P3_IF_UNPROVEN(bind_del_impulsealias);  // 2 argument words (call sites)
P3_IF_UNPROVEN(bind_del_impulsealias_rng);  // 4 argument words (call sites and callee)
P3_IF_UNPROVEN(bind_del_command);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(bind_execute);  // 1 argument words (call sites)

#endif
