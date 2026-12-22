// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_bind.h"

extern "C" { void (*bind_add_cmd)(); }
extern "C" { void (*bind_add_imp)(); }
extern "C" { void (*bind_get)(); }
extern "C" { void (*bind_del)(); }
extern "C" { void (*bind_del_impulsealias)(); }
extern "C" { void (*bind_del_impulsealias_rng)(); }
extern "C" { void (*bind_del_command)(); }
extern "C" { void (*bind_execute)(); }

void bind_if_init(void *handle)
{
	bind_add_cmd = (void (*)())GetProcAddress((HMODULE)handle, "bind_add_cmd");
	bind_add_imp = (void (*)())GetProcAddress((HMODULE)handle, "bind_add_imp");
	bind_get = (void (*)())GetProcAddress((HMODULE)handle, "bind_get");
	bind_del = (void (*)())GetProcAddress((HMODULE)handle, "bind_del");
	bind_del_impulsealias = (void (*)())GetProcAddress((HMODULE)handle, "bind_del_impulsealias");
	bind_del_impulsealias_rng = (void (*)())GetProcAddress((HMODULE)handle, "bind_del_impulsealias_rng");
	bind_del_command = (void (*)())GetProcAddress((HMODULE)handle, "bind_del_command");
	bind_execute = (void (*)())GetProcAddress((HMODULE)handle, "bind_execute");
}
