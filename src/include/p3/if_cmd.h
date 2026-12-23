#ifndef IF_CMD_H
#define IF_CMD_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

struct cmd_t;

P3_IF(void, cmd_execute, (const char *));
P3_IF(void, cmd_execute_block, (const char *, int));
P3_IF(const char **, cmd_argv, ());
P3_IF(int, cmd_argc, ());
P3_IF(void, cmd_register_command, (cmd_t *));
P3_IF(void, cmd_unregister_command, (cmd_t *));
P3_IF(void, cmd_add, (const char *));

#endif
