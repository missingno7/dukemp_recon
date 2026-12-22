// loaders.dll entry points.
#include <windows.h>
#include "plugins/loaders.h"
#include "p3/p3_image.h"

class loaders_proc_t : public dlguard_proc_t {  // size 0xd0
public:
	loaders_proc_t(void *handle) : dlguard_proc_t(handle) {}
	virtual void system();
	virtual void dll_finish();
};

static int loader_ids[24];
static int loader_count;
static loaders_proc_t *loaders_dlguard;

void loaders_lock()
{
	loaders_dlguard->lock();
}

void loaders_unlock()
{
	loaders_dlguard->unlock();
}

void ld_destroy(c_item_t *item)
{
	loaders_unlock();
}

void loaders_proc_t::dll_finish()
{
	ld_jpg_shutdown();
	for (int k = 0; k < loader_count; k++)
		mm_unregister_loader(loader_ids[k]);
	loader_count = 0;
}

static inline void free_items(c_item_ops *ops)
{
	mm_hw_free_unreferenced_ops(ops);
	mm_mem_free_unreferenced_ops(ops);
	mm_remove_unreferenced_ops(ops);
}

void loaders_proc_t::system()
{
	if (pending_signal) {
		free_items(&ld_vtx_ops);
		free_items(&ld_font_ops);
		free_items(&ld_pcx_ops);
		free_items(&ld_script_ops);
		free_items(&ld_shd_ops);
		free_items(&ld_tga_ops);
		free_items(&ld_png_ops);
		free_items(&ld_jpg_ops);
		free_items(&ld_def_ops);
		free_items(&ld_bmp_ops);
		free_items(&ld_plain_ops);
	}
	vprocess_t::system();
}

#define ADD_LOADER(func, last) loader_ids[loader_count++] = mm_register_loader(0, func, last)

extern "C" __declspec(dllexport) dlguard_proc_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	mem_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	material_if_init(host->dll_handle);
	ld_vtx_init();
	ld_tga_init();
	ld_png_init();
	ld_jpg_init();
	ld_pcx_init();
	ld_bmp_init();
	ld_def_init();
	ld_font_init();
	ld_shd_init();
	ld_script_init();
	ld_plain_init();
	ADD_LOADER(ld_shd_register, 0);
	ADD_LOADER(ld_font_register, 0);
	ADD_LOADER(ld_vtx_register, 0);
	ADD_LOADER(ld_tga_register, 0);
	ADD_LOADER(ld_png_register, 0);
	ADD_LOADER(ld_jpg_register, 0);
	ADD_LOADER(ld_pcx_register, 0);
	ADD_LOADER(ld_def_register, 0);
	ADD_LOADER(ld_bmp_register, 0);
	ADD_LOADER(ld_script_register, 0);
	ADD_LOADER(ld_plain_register, 1);
	rgb_init();
	loaders_dlguard = new loaders_proc_t(handle);
	process_add(loaders_dlguard, -1, 0, 0);
	return loaders_dlguard;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
	return TRUE;
}
