// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_decal.h"

extern "C" { void (*decal_api_request)(int); }
extern "C" { void (*decal_api_release)(); }
extern "C" { void * (*decal_place)(entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, const char *, const decal_params_t *, int, float); }
extern "C" { void (*decal_place_single)(); }
extern "C" { void (*decal_place_fast)(); }
extern "C" { void (*decal_remove)(); }
extern "C" { void (*decal_remove_from)(const tmatcher_t &, entity_proc_t *); }
extern "C" { void (*decal_remove_single)(entity_proc_t *, int); }
extern "C" { void (*decal_remove_all)(); }
extern "C" { void (*decal_unregister)(); }
extern "C" { void (*decal_register)(entity_proc_t *, entity_t *, int); }
extern "C" { void (*decal_set_limit)(); }
extern "C" { void (*decal_get_limit)(); }
extern "C" { void (*decal_get_list)(); }

void decal_if_init(void *handle)
{
	decal_api_request = (void (*)(int))GetProcAddress((HMODULE)handle, "decal_api_request");
	decal_api_release = (void (*)())GetProcAddress((HMODULE)handle, "decal_api_release");
	decal_place = (void * (*)(entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, const char *, const decal_params_t *, int, float))GetProcAddress((HMODULE)handle, "decal_place");
	decal_place_single = (void (*)())GetProcAddress((HMODULE)handle, "decal_place_single");
	decal_place_fast = (void (*)())GetProcAddress((HMODULE)handle, "decal_place_fast");
	decal_remove = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove");
	decal_remove_from = (void (*)(const tmatcher_t &, entity_proc_t *))GetProcAddress((HMODULE)handle, "decal_remove_from");
	decal_remove_single = (void (*)(entity_proc_t *, int))GetProcAddress((HMODULE)handle, "decal_remove_single");
	decal_remove_all = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove_all");
	decal_unregister = (void (*)())GetProcAddress((HMODULE)handle, "decal_unregister");
	decal_register = (void (*)(entity_proc_t *, entity_t *, int))GetProcAddress((HMODULE)handle, "decal_register");
	decal_set_limit = (void (*)())GetProcAddress((HMODULE)handle, "decal_set_limit");
	decal_get_limit = (void (*)())GetProcAddress((HMODULE)handle, "decal_get_limit");
	decal_get_list = (void (*)())GetProcAddress((HMODULE)handle, "decal_get_list");
}
