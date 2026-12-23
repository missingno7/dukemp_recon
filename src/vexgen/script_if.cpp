// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_script.h"
#include "p3/if_prog.h"

extern "C" { void (*script_init)(); }
extern "C" { void (*script_link_dlls)(const char *, bool); }
extern "C" { void (*script_link_client)(const char *); }
extern "C" { void (*script_register)(const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_base_t *(*)(const char *)), void (*)(entity_base_t *), entity_base_t *(*)(const char *)); }
extern "C" { void (*script_delete_db)(); }
extern "C" { void (*script_prog)(); }
extern "C" { void (*script_string)(); }
extern "C" { void (*script_spawn)(); }
extern "C" { void (*script_kill)(); }
extern "C" { ent_class_t * (*script_get_list)(); }

void script_if_init(void *handle)
{
	script_init = (void (*)())GetProcAddress((HMODULE)handle, "script_init");
	script_link_dlls = (void (*)(const char *, bool))GetProcAddress((HMODULE)handle, "script_link_dlls");
	script_link_client = (void (*)(const char *))GetProcAddress((HMODULE)handle, "script_link_client");
	script_register = (void (*)(const char *, const char *, int, int, entity_base_t *(*)(const char *, entity_base_t *(*)(const char *)), void (*)(entity_base_t *), entity_base_t *(*)(const char *)))GetProcAddress((HMODULE)handle, "script_register");
	script_delete_db = (void (*)())GetProcAddress((HMODULE)handle, "script_delete_db");
	script_prog = (void (*)())GetProcAddress((HMODULE)handle, "script_prog");
	script_string = (void (*)())GetProcAddress((HMODULE)handle, "script_string");
	script_spawn = (void (*)())GetProcAddress((HMODULE)handle, "script_spawn");
	script_kill = (void (*)())GetProcAddress((HMODULE)handle, "script_kill");
	script_get_list = (ent_class_t * (*)())GetProcAddress((HMODULE)handle, "script_get_list");
}
