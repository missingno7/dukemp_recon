// gl.dll: registration in the host. A separate object in the original (Rich header, order of the functions). File name: ours.
#include "plugins/basedefs.h"
#include "p3/if_sys.h"
#include "p3/if_hw.h"
#include "p3/if_process.h"
#include "p3/if_vfs.h"
#include "plugins/gl_device.h"

gl_proc_t *gl_guard = 0;
gl_device_t *gl_device = 0;

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	messages_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	hw_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	core_if_init(host->dll_handle);
	gl_guard = new gl_proc_t(handle);
	process_add(gl_guard, -1, 0, 0);
	gl_device = new gl_device_t;
	hw_device_insert(gl_device);
	return gl_guard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	gl_free();
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/vfs_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/r_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/cmd_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/core_if.cpp"
