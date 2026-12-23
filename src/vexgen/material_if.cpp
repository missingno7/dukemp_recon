// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_material.h"

extern "C" { void (*material_idx2name)(); }
extern "C" { unsigned short (*material_name2idx)(const char *); }
extern "C" { void (*material_get_data)(); }
extern "C" { void (*material_set_data)(); }
extern "C" { void (*material_set_default_data)(); }
extern "C" { void (*material_db_request)(); }
extern "C" { void (*material_db_release)(); }

void material_if_init(void *handle)
{
	material_idx2name = (void (*)())GetProcAddress((HMODULE)handle, "material_idx2name");
	material_name2idx = (unsigned short (*)(const char *))GetProcAddress((HMODULE)handle, "material_name2idx");
	material_get_data = (void (*)())GetProcAddress((HMODULE)handle, "material_get_data");
	material_set_data = (void (*)())GetProcAddress((HMODULE)handle, "material_set_data");
	material_set_default_data = (void (*)())GetProcAddress((HMODULE)handle, "material_set_default_data");
	material_db_request = (void (*)())GetProcAddress((HMODULE)handle, "material_db_request");
	material_db_release = (void (*)())GetProcAddress((HMODULE)handle, "material_db_release");
}
