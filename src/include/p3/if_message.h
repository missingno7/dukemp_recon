#ifndef IF_MESSAGE_H
#define IF_MESSAGE_H
#include "p3_types.h"
#ifndef P3_BOOL8
#define P3_BOOL8
typedef bool uchar_or_bool;  // CodeView of VC6 does not separate bool from unsigned char
#endif

P3_IF(int, message_history_count, ());
P3_IF(char *, message_history, (int));
P3_IF(void, verbose, (const char *, ...));
P3_IF(void, message, (const char *, ...));
P3_IF(void, warning, (const char *, ...));
P3_IF(void, error, (const char *, ...));
P3_IF(void, verbose_proc, (const char *));
P3_IF(void, message_proc, (const char *));
P3_IF(void, warning_proc, (const char *));
P3_IF(void, error_proc, (const char *));
P3_IF(void, v_assert_fail, (const char *, const char *, unsigned int, const char *));
P3_IF(void, strace, (const char *, ...));
P3_IF(const char *, v_strerror, (int));
P3_IF(int *, v_errno_addr, ());

#endif
