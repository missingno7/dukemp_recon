// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_bind.h"

extern "C" { void (*bind_add_cmd)(const char *, const char *, bool, bool); }
extern "C" { void (*bind_add_imp)(const char *, const char *, int, bool); }
extern "C" { bind_t * (*bind_get)(const char *); }
extern "C" { bool (*bind_del)(bind_t *); }
extern "C" { void (*bind_del_impulsealias)(const char *, int); }
extern "C" { void (*bind_del_impulsealias_rng)(const char *, int, int, int); }
extern "C" { bool (*bind_del_command)(const char *); }
extern "C" { void (*bind_execute)(bind_t *); }

void bind_if_init(void *handle)
{
	bind_add_cmd = (void (*)(const char *, const char *, bool, bool))GetProcAddress((HMODULE)handle, "bind_add_cmd");
	bind_add_imp = (void (*)(const char *, const char *, int, bool))GetProcAddress((HMODULE)handle, "bind_add_imp");
	bind_get = (bind_t * (*)(const char *))GetProcAddress((HMODULE)handle, "bind_get");
	bind_del = (bool (*)(bind_t *))GetProcAddress((HMODULE)handle, "bind_del");
	bind_del_impulsealias = (void (*)(const char *, int))GetProcAddress((HMODULE)handle, "bind_del_impulsealias");
	bind_del_impulsealias_rng = (void (*)(const char *, int, int, int))GetProcAddress((HMODULE)handle, "bind_del_impulsealias_rng");
	bind_del_command = (bool (*)(const char *))GetProcAddress((HMODULE)handle, "bind_del_command");
	bind_execute = (void (*)(bind_t *))GetProcAddress((HMODULE)handle, "bind_execute");
}
