// Interface table: pointers to functions of the host executable. File and function name: pmd.dll debug information.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_process.h"

extern "C" { void (*process_add)(vprocess_t *, unsigned int, unsigned int, void (*)(vprocess_t *)); }
extern "C" { void (*process_remove)(vprocess_t *); }
extern "C" { void (*process_delete_all)(); }
extern "C" { vprocess_t *(*process_get)(const char *); }
extern "C" { void (*process_sleep)(vprocess_t *); }
extern "C" { void (*process_wakeup)(vprocess_t *); }

void vprocess_if_init(void *handle)
{
	process_add = (void (*)(vprocess_t *, unsigned int, unsigned int, void (*)(vprocess_t *)))GetProcAddress((HMODULE)handle, "process_add");
	process_remove = (void (*)(vprocess_t *))GetProcAddress((HMODULE)handle, "process_remove");
	process_delete_all = (void (*)())GetProcAddress((HMODULE)handle, "process_delete_all");
	process_get = (vprocess_t *(*)(const char *))GetProcAddress((HMODULE)handle, "process_get");
	process_sleep = (void (*)(vprocess_t *))GetProcAddress((HMODULE)handle, "process_sleep");
	process_wakeup = (void (*)(vprocess_t *))GetProcAddress((HMODULE)handle, "process_wakeup");
}
