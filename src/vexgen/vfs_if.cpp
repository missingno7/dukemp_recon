// Interface table: pointers to functions of the host executable. File and function name: pmd.dll debug information.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet; others from the definitions in src/prism3d.
#include <windows.h>
#include <sys/stat.h>
#include "p3/if_vfs.h"

extern "C" { void *(*vfs_open)(const char *, int, unsigned short); }
extern "C" { long (*vfs_read)(void *, void *, unsigned int); }
extern "C" { long (*vfs_write)(void *, const void *, unsigned int); }
extern "C" { long (*vfs_seek)(void *, long, int); }
extern "C" { int (*vfs_close)(void *); }
extern "C" { int (*vfs_stat)(const char *, struct _stat *); }
extern "C" { int (*vfs_fstat)(void *, struct _stat *); }
extern "C" { int (*vfs_unlink)(const char *); }
extern "C" { int (*vfs_mkdir)(const char *, unsigned short); }
extern "C" { const char *(*vfs_get_device_name)(void *); }
extern "C" { const char *(*vfs_get_fallback_device)(); }

void vfs_if_init(void *handle)
{
	vfs_open = (void *(*)(const char *, int, unsigned short))GetProcAddress((HMODULE)handle, "vfs_open");
	vfs_read = (long (*)(void *, void *, unsigned int))GetProcAddress((HMODULE)handle, "vfs_read");
	vfs_write = (long (*)(void *, const void *, unsigned int))GetProcAddress((HMODULE)handle, "vfs_write");
	vfs_seek = (long (*)(void *, long, int))GetProcAddress((HMODULE)handle, "vfs_seek");
	vfs_close = (int (*)(void *))GetProcAddress((HMODULE)handle, "vfs_close");
	vfs_stat = (int (*)(const char *, struct _stat *))GetProcAddress((HMODULE)handle, "vfs_stat");
	vfs_fstat = (int (*)(void *, struct _stat *))GetProcAddress((HMODULE)handle, "vfs_fstat");
	vfs_unlink = (int (*)(const char *))GetProcAddress((HMODULE)handle, "vfs_unlink");
	vfs_mkdir = (int (*)(const char *, unsigned short))GetProcAddress((HMODULE)handle, "vfs_mkdir");
	vfs_get_device_name = (const char *(*)(void *))GetProcAddress((HMODULE)handle, "vfs_get_device_name");
	vfs_get_fallback_device = (const char *(*)())GetProcAddress((HMODULE)handle, "vfs_get_fallback_device");
}
