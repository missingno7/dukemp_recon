// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_decal.h"

extern "C" { void (*decal_api_request)(int); }
extern "C" { void (*decal_api_release)(); }
extern "C" { void * (*decal_place)(entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, const char *, const decal_params_t *, int, float); }
extern "C" { entity_t * (*decal_place_single)(entity_proc_t *, const vec3_t &, const vec3_t &, object_e *, const char *, void *, bool); }
extern "C" { entity_t * (*decal_place_fast)(entity_proc_t *, const colldesc_t *, const char *, void *, bool); }
extern "C" { void (*decal_remove)(tmatcher_t &, entity_proc_t *); }
extern "C" { void (*decal_remove_from)(const tmatcher_t &, entity_proc_t *); }
extern "C" { void (*decal_remove_single)(entity_proc_t *, void *); }
extern "C" { void (*decal_remove_all)(); }
extern "C" { void (*decal_unregister)(decal_e *, bool); }
extern "C" { void (*decal_register)(entity_proc_t *, entity_t *, int); }
extern "C" { void (*decal_set_limit)(unsigned char, unsigned int); }
extern "C" { unsigned int (*decal_get_limit)(unsigned char); }
extern "C" { vptrlist_t * (*decal_get_list)(unsigned char); }

void decal_if_init(void *handle)
{
	decal_api_request = (void (*)(int))GetProcAddress((HMODULE)handle, "decal_api_request");
	decal_api_release = (void (*)())GetProcAddress((HMODULE)handle, "decal_api_release");
	decal_place = (void * (*)(entity_proc_t *, const vec3_t &, const vec3_t &, tmatcher_t *, const char *, const decal_params_t *, int, float))GetProcAddress((HMODULE)handle, "decal_place");
	decal_place_single = (entity_t * (*)(entity_proc_t *, const vec3_t &, const vec3_t &, object_e *, const char *, void *, bool))GetProcAddress((HMODULE)handle, "decal_place_single");
	decal_place_fast = (entity_t * (*)(entity_proc_t *, const colldesc_t *, const char *, void *, bool))GetProcAddress((HMODULE)handle, "decal_place_fast");
	decal_remove = (void (*)(tmatcher_t &, entity_proc_t *))GetProcAddress((HMODULE)handle, "decal_remove");
	decal_remove_from = (void (*)(const tmatcher_t &, entity_proc_t *))GetProcAddress((HMODULE)handle, "decal_remove_from");
	decal_remove_single = (void (*)(entity_proc_t *, void *))GetProcAddress((HMODULE)handle, "decal_remove_single");
	decal_remove_all = (void (*)())GetProcAddress((HMODULE)handle, "decal_remove_all");
	decal_unregister = (void (*)(decal_e *, bool))GetProcAddress((HMODULE)handle, "decal_unregister");
	decal_register = (void (*)(entity_proc_t *, entity_t *, int))GetProcAddress((HMODULE)handle, "decal_register");
	decal_set_limit = (void (*)(unsigned char, unsigned int))GetProcAddress((HMODULE)handle, "decal_set_limit");
	decal_get_limit = (unsigned int (*)(unsigned char))GetProcAddress((HMODULE)handle, "decal_get_limit");
	decal_get_list = (vptrlist_t * (*)(unsigned char))GetProcAddress((HMODULE)handle, "decal_get_list");
}
