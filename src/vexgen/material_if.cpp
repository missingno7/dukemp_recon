// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include "p3/if_material.h"

extern "C" { const char * (*material_idx2name)(unsigned short); }
extern "C" { unsigned short (*material_name2idx)(const char *); }
extern "C" { material_t * (*material_get_data)(unsigned short); }
extern "C" { void (*material_set_data)(int, material_t *); }
extern "C" { void (*material_set_default_data)(material_t *); }
extern "C" { void (*material_db_request)(); }
extern "C" { void (*material_db_release)(); }

void material_if_init(void *handle)
{
	material_idx2name = (const char * (*)(unsigned short))GetProcAddress((HMODULE)handle, "material_idx2name");
	material_name2idx = (unsigned short (*)(const char *))GetProcAddress((HMODULE)handle, "material_name2idx");
	material_get_data = (material_t * (*)(unsigned short))GetProcAddress((HMODULE)handle, "material_get_data");
	material_set_data = (void (*)(int, material_t *))GetProcAddress((HMODULE)handle, "material_set_data");
	material_set_default_data = (void (*)(material_t *))GetProcAddress((HMODULE)handle, "material_set_default_data");
	material_db_request = (void (*)())GetProcAddress((HMODULE)handle, "material_db_request");
	material_db_release = (void (*)())GetProcAddress((HMODULE)handle, "material_db_release");
}
