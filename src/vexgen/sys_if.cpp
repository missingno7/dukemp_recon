// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_sys.h"
#include "p3/if_tmr.h"

extern "C" { void (*sys_init)(); }
extern "C" { void (*sys_shutdown)(); }
extern "C" { void (*sys_frame)(); }
extern "C" { void (*sys_get_system_string)(); }
extern "C" { void (*sys_detect_caps)(); }
extern "C" { void (*sys_query_cap)(); }
extern "C" { void (*sys_set_time)(); }
extern "C" { double (*sys_get_time)(); }
extern "C" { double (*sys_get_timedelta)(void *); }
extern "C" { void (*sys_get_lastdelta)(); }
extern "C" { float (*sys_rand)(); }
extern "C" { unsigned int (*sys_get_random_seed)(); }
extern "C" { dlguard_proc_t * (*sys_library)(const char *, bool); }
extern "C" { int (*sys_unload_library)(vprocess_t *); }
extern "C" { void (*sys_unload_libs)(); }
extern "C" { void (*sys_register_var_ptr)(const char *, void *); }
extern "C" { void (*sys_register_var_data)(); }
extern "C" { void (*sys_unregister_var)(const char *); }
extern "C" { void * (*sys_get_var)(const char *, void *, int *); }
extern "C" { void (*sys_version)(int *, int *, int *); }
extern "C" { unsigned __int64 (*tmr_read)(); }
extern "C" { void (*tmr_get_cycles)(); }
extern "C" { void (*tmr_cycles_to_usec)(); }

void sys_if_init(void *handle)
{
	sys_init = (void (*)())GetProcAddress((HMODULE)handle, "sys_init");
	sys_shutdown = (void (*)())GetProcAddress((HMODULE)handle, "sys_shutdown");
	sys_frame = (void (*)())GetProcAddress((HMODULE)handle, "sys_frame");
	sys_get_system_string = (void (*)())GetProcAddress((HMODULE)handle, "sys_get_system_string");
	sys_detect_caps = (void (*)())GetProcAddress((HMODULE)handle, "sys_detect_caps");
	sys_query_cap = (void (*)())GetProcAddress((HMODULE)handle, "sys_query_cap");
	sys_set_time = (void (*)())GetProcAddress((HMODULE)handle, "sys_set_time");
	sys_get_time = (double (*)())GetProcAddress((HMODULE)handle, "sys_get_time");
	sys_get_timedelta = (double (*)(void *))GetProcAddress((HMODULE)handle, "sys_get_timedelta");
	sys_get_lastdelta = (void (*)())GetProcAddress((HMODULE)handle, "sys_get_lastdelta");
	sys_rand = (float (*)())GetProcAddress((HMODULE)handle, "sys_rand");
	sys_get_random_seed = (unsigned int (*)())GetProcAddress((HMODULE)handle, "sys_get_random_seed");
	sys_library = (dlguard_proc_t * (*)(const char *, bool))GetProcAddress((HMODULE)handle, "sys_library");
	sys_unload_library = (int (*)(vprocess_t *))GetProcAddress((HMODULE)handle, "sys_unload_library");
	sys_unload_libs = (void (*)())GetProcAddress((HMODULE)handle, "sys_unload_libs");
	sys_register_var_ptr = (void (*)(const char *, void *))GetProcAddress((HMODULE)handle, "sys_register_var_ptr");
	sys_register_var_data = (void (*)())GetProcAddress((HMODULE)handle, "sys_register_var_data");
	sys_unregister_var = (void (*)(const char *))GetProcAddress((HMODULE)handle, "sys_unregister_var");
	sys_get_var = (void * (*)(const char *, void *, int *))GetProcAddress((HMODULE)handle, "sys_get_var");
	sys_version = (void (*)(int *, int *, int *))GetProcAddress((HMODULE)handle, "sys_version");
	tmr_read = (unsigned __int64 (*)())GetProcAddress((HMODULE)handle, "tmr_read");
	tmr_get_cycles = (void (*)())GetProcAddress((HMODULE)handle, "tmr_get_cycles");
	tmr_cycles_to_usec = (void (*)())GetProcAddress((HMODULE)handle, "tmr_cycles_to_usec");
}
