#ifndef PRISM3D_H
#define PRISM3D_H
// Common declarations of the host executable (prism3d.exe). File name: ours. Function names: export table.
#define P3_PROVIDER
#include "p3/p3_types.h"

#define P3_EXPORT extern "C" __declspec(dllexport)

class vprocess_t;

// The object every mm_ call works on. It is created by the main program; the memory manager is a member at 0xe0.  (names ours)
class core_t;
extern core_t *core;

P3_EXPORT void message(const char *fmt, ...);
P3_EXPORT void warning(const char *fmt, ...);
P3_EXPORT void error(const char *fmt, ...);
P3_EXPORT void verbose(const char *fmt, ...);
P3_EXPORT void message_proc(const char *s);
P3_EXPORT void warning_proc(const char *s);
P3_EXPORT void error_proc(const char *s);
P3_EXPORT void verbose_proc(const char *s);
P3_EXPORT void strace(const char *fmt, ...);

P3_EXPORT void *mem_sys_alloc(unsigned int size);
P3_EXPORT void *mem_sys_realloc(void *p, unsigned int size);
P3_EXPORT void mem_sys_free(void *p);

#endif
