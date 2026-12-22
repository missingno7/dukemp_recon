// psm.dll entry points.
#include <windows.h>
#include "plugins/plugin.h"
#include "plugins/psm.h"
#include "p3/if_message.h"
#include "p3/if_ci.h"
#include "p3/p3_math.h"
#include "p3/p3_image.h"

class psm_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	psm_proc_t(void *handle);
	virtual void system();
	virtual void dll_finish();
};

static psm_proc_t *psm_dlguard;
static int psm_loader_handle;
static int psm_anim_loader_handle;

void psm_dll_lock()
{
	psm_dlguard->lock();
}

void psm_dll_unlock()
{
	psm_dlguard->unlock();
}

psm_proc_t::psm_proc_t(void *handle) : dlguard_proc_t(handle)
{
}

void psm_proc_t::system()
{
	if (pending_signal) {
		mm_mem_free_unreferenced_ops(&psm_ops);
		mm_remove_unreferenced_ops(&psm_ops);
		mm_mem_free_unreferenced_ops(&psm_inst_ops);
		mm_remove_unreferenced_ops(&psm_inst_ops);
	}
	vprocess_t::system();
}

void psm_proc_t::dll_finish()
{
	mm_unregister_loader(psm_loader_handle);
	mm_unregister_loader(psm_anim_loader_handle);
}

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	rgb_init();
	r_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	mem_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	psm_loader_init();
	psm_dlguard = new psm_proc_t(handle);
	process_add(psm_dlguard, -1, 0, 0);
	ci_makeup_ops(&psm_ops);
	ci_makeup_ops(&psm_inst_ops);
	ci_makeup_ops(&psm_anim_ops);
	psm_loader_handle = mm_register_loader(0, psm_loader, 0);
	psm_anim_loader_handle = mm_register_loader(0, psm_anim_loader, 0);
	return psm_dlguard;
}

extern "C" __declspec(dllexport) void DLL_shutdown()
{
	message("<psm> shutdown");
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}
