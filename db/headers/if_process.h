#ifndef IF_PROCESS_H
#define IF_PROCESS_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(void, process_add, (vprocess_t *, unsigned int, unsigned int, void (__cdecl *)(vprocess_t *)));
P3_IF(void, process_delete_all, ());
P3_IF(vprocess_t *, process_get, (const char *));
P3_IF_UNPROVEN(process_pid_get);  // at least 1 argument words (callee)
P3_IF(void, process_remove, (vprocess_t *));
P3_IF(void, process_sleep, (vprocess_t *));
P3_IF(void, process_wakeup, (vprocess_t *));

#endif
