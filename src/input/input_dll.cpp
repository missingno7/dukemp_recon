// input.dll: registration in the host. A separate object in the original (Rich header, order of the variables). File name: ours.
#include "plugins/basedefs.h"
#include "p3/if_inp.h"
#include "p3/if_impulse.h"
#include "p3/if_hw.h"
#include "p3/if_sys.h"
#include "p3/if_message.h"
#include "p3/if_process.h"
#include "plugins/dinput_device.h"
#include "p3/if_cvar.h"

HINSTANCE dinput_hinst;
vprocess_t *input_dlguard;
dinput_device_t *dinput_device;

extern "C" __declspec(dllexport) vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	cmd_if_init(host->dll_handle);
	if (!cvar_get("HOST")) {
		inp_if_init(host->dll_handle);
		messages_if_init(host->dll_handle);
		hw_if_init(host->dll_handle);
		sys_if_init(host->dll_handle);
		vprocess_if_init(host->dll_handle);
		mem_if_init(host->dll_handle);
		input_dlguard = new input_proc_t(handle);
		process_add(input_dlguard, -1, 0, 0);
		dinput_device = new dinput_device_t;
		hw_device_insert(dinput_device);
		return input_dlguard;
	}
	return 0;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	dinput_hinst = inst;
	return TRUE;
}

// The interface tables are part of this file, as in pmd_dll.cpp (line records of pmd.dll).
#include "vexgen/inp_if.cpp"
#include "vexgen/hw_if.cpp"
#include "vexgen/sys_if.cpp"
#include "vexgen/messages_if.cpp"
#include "vexgen/vprocess_if.cpp"
#include "vexgen/mem_if.cpp"
#include "vexgen/cmd_if.cpp"
