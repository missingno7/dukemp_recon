#ifndef IF_CMD_H
#define IF_CMD_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF_UNPROVEN(cmd_add);  // at least 4 argument words (callee)
P3_IF_UNPROVEN(cmd_argc);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(cmd_argv);  // at least 0 argument words (callee)
P3_IF_UNPROVEN(cmd_execute);  // 1 argument words (call sites)
P3_IF_UNPROVEN(cmd_execute_block);  // at least 2 argument words (callee)
P3_IF_UNPROVEN(cmd_register_command);  // 1 argument words (call sites)
P3_IF_UNPROVEN(cmd_unregister_command);  // at least 1 argument words (callee)

#endif
