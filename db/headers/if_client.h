#ifndef IF_CLIENT_H
#define IF_CLIENT_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(client_close);  // 1 argument words (call sites and callee)
P3_IF_UNPROVEN(client_create);  // 2 argument words (call sites)
P3_IF_UNPROVEN(client_hide);  // at least 1 argument words (callee)
P3_IF_UNPROVEN(client_render_target);  // 4 argument words (call sites)
P3_IF_UNPROVEN(client_show);  // at least 1 argument words (callee)

#endif
