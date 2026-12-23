// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_cmd.h"
#include "p3/if_cvar.h"
#include "p3/if_cdl.h"

extern "C" { void (*cmd_execute)(const char *); }
extern "C" { void (*cmd_execute_block)(); }
extern "C" { const char ** (*cmd_argv)(); }
extern "C" { int (*cmd_argc)(); }
extern "C" { void (*cmd_register_command)(cmd_t *); }
extern "C" { void (*cmd_unregister_command)(); }
extern "C" { void (*cmd_add)(); }
extern "C" { void (*cvar_register_variable)(); }
extern "C" { void (*cvar_link)(); }
extern "C" { cvar_t *(*cvar_get)(const char *); }
extern "C" { cvar_t * (*cvar_get_list)(); }
extern "C" { int (*cdl_param)(const char *, int); }
extern "C" { void (*cdl_argc)(); }
extern "C" { void (*cdl_argv)(); }

void cmd_if_init(void *handle)
{
	cmd_execute = (void (*)(const char *))GetProcAddress((HMODULE)handle, "cmd_execute");
	cmd_execute_block = (void (*)())GetProcAddress((HMODULE)handle, "cmd_execute");
	cmd_argv = (const char ** (*)())GetProcAddress((HMODULE)handle, "cmd_argv");
	cmd_argc = (int (*)())GetProcAddress((HMODULE)handle, "cmd_argc");
	cmd_register_command = (void (*)(cmd_t *))GetProcAddress((HMODULE)handle, "cmd_register_command");
	cmd_unregister_command = (void (*)())GetProcAddress((HMODULE)handle, "cmd_unregister_command");
	cmd_add = (void (*)())GetProcAddress((HMODULE)handle, "cmd_add");
	cvar_register_variable = (void (*)(cvar_t *, bool))GetProcAddress((HMODULE)handle, "cvar_register_variable");
	cvar_link = (void (*)())GetProcAddress((HMODULE)handle, "cvar_link");
	cvar_get = (cvar_t *(*)(const char *))GetProcAddress((HMODULE)handle, "cvar_get");
	cvar_get_list = (cvar_t * (*)())GetProcAddress((HMODULE)handle, "cvar_get_list");
	cdl_param = (int (*)(const char *, int))GetProcAddress((HMODULE)handle, "cdl_param");
	cdl_argc = (void (*)())GetProcAddress((HMODULE)handle, "cdl_argc");
	cdl_argv = (void (*)())GetProcAddress((HMODULE)handle, "cdl_argv");
}
