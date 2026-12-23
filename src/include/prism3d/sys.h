#ifndef PRISM3D_SYS_H
#define PRISM3D_SYS_H
// System interface and named variables. Function names with sys_ and tmr_: export table; signatures: bodies and callers; other names: ours.
#include "prism3d/prism3d.h"

class dlguard_proc_t;

// A named variable. Its value lies elsewhere, or behind the name. Lists of them are null-terminated.
struct sys_var_t {
	void *ptr;
	int size;            // 0x4: -1 - only the address is known
	unsigned char hash;  // 0x8
	char name[1];        // 0x9
};

enum { VAR_BLOCK = 16 };  // entries that a list grows by
#define VAR_ALIGN(n) (((n) + 3) & ~3)

unsigned char var_hash(const char *name);

P3_EXPORT void sys_init(dlguard_proc_t *host);
P3_EXPORT void sys_shutdown();
P3_EXPORT void sys_frame();
P3_EXPORT const char *sys_get_system_string();
P3_EXPORT unsigned int sys_get_random_seed();
P3_EXPORT double sys_get_lastdelta();
P3_EXPORT void sys_set_time(double t);
P3_EXPORT double sys_get_time();
P3_EXPORT double sys_get_timedelta(double *last);
P3_EXPORT float sys_rand();
P3_EXPORT vprocess_t *sys_library(const char *name, bool client);
P3_EXPORT int sys_unload_library(vprocess_t *proc);
P3_EXPORT void sys_register_var_ptr(const char *name, void *ptr);
P3_EXPORT void sys_register_var_data(const char *name, const void *data, int size);
P3_EXPORT void sys_unregister_var(const char *name);
P3_EXPORT void *sys_get_var(const char *name, void *def, int *size);  // *size: -2 - no such variable
P3_EXPORT void sys_version(int *system, int *minor, int *major);

P3_EXPORT unsigned __int64 tmr_read();
P3_EXPORT unsigned __int64 tmr_get_cycles();
P3_EXPORT unsigned __int64 tmr_cycles_to_usec(unsigned __int64 cycles);

#endif
