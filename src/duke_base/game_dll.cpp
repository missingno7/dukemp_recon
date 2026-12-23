// duke_base.dll: registration in the host. A separate object in the original (order of the functions). File name: ours.
#include <windows.h>
#include "game/gen/game_module_t.h"
#include "game/module_process.h"
#include "p3/if_process.h"
#include "p3/p3_math.h"
#include "p3/p3_image.h"

// The loader glue; the argument is the module handle of the host.
void mem_if_init(void *);
void vfs_if_init(void *);
void r_if_init(void *);
void sys_if_init(void *);
void phys_if_init(void *);
void messages_if_init(void *);
void srv_if_init(void *);
void ui_if_init(void *);
void pml_if_init(void *);
void cmd_if_init(void *);
void vprocess_if_init(void *);
void script_if_init(void *);
void spawn_if_init(void *);
void wm_if_init(void *);
void bind_if_init(void *);
void snd_if_init(void *);
void snd2_if_init(void *);
void inp_if_init(void *);
void material_if_init(void *);
void decal_if_init(void *);
void lcl_if_init(void *);
void skmod_if_init(void *);

P3_IF(void, lcl_api_request, ());
P3_IF(void, lcl_callback, (const char *(*)(const char *)));
P3_IF(void, pml_localized, (bool));
P3_IF(dlguard_proc_t *, sys_library, (const char *, bool));
P3_IF(void *, sys_get_var, (const char *, void *, int *));
P3_IF(void, sys_register_var_ptr, (const char *, void *));
P3_IF(bool, skmod_base_transform, (const matrix_t *));
P3_IF(void, snd_distance_factor, (float));
P3_IF(void, snd_def_mm_distances, (float, float));

extern const char *module_var_name;
extern const float units_per_meter;	// 0x145b90: 52, name ours
extern float model_scale;	// 0x1869d0: units_per_meter * 0.1, name ours
const char *localize(const char *text);	// game_callbacks.cpp
void register_classes();	// register.cpp

extern "C" __declspec(dllexport) vprocess_t *DLL_register(dlguard_proc_t *host, void *handle)
{
	rgb_init();
	mem_if_init(host->dll_handle);
	vfs_if_init(host->dll_handle);
	r_if_init(host->dll_handle);
	sys_if_init(host->dll_handle);
	phys_if_init(host->dll_handle);
	messages_if_init(host->dll_handle);
	srv_if_init(host->dll_handle);
	ui_if_init(host->dll_handle);
	pml_if_init(host->dll_handle);
	cmd_if_init(host->dll_handle);
	vprocess_if_init(host->dll_handle);
	script_if_init(host->dll_handle);
	spawn_if_init(host->dll_handle);
	wm_if_init(host->dll_handle);
	bind_if_init(host->dll_handle);
	snd_if_init(host->dll_handle);
	snd2_if_init(host->dll_handle);
	inp_if_init(host->dll_handle);
	material_if_init(host->dll_handle);
	decal_if_init(host->dll_handle);
	lcl_if_init(host->dll_handle);
	lcl_api_request();
	lcl_callback(localize);
	pml_localized(true);
	skmod_if_init(sys_library("sys/skmod", true)->dll_handle);
	register_classes();
	if (!game_module) {
		if (sys_get_var)
			game_module = (game_module_t *)sys_get_var(module_var_name, 0, 0);
		if (!game_module) {
			game_module = new game_module_t;
			if (sys_register_var_ptr)
				sys_register_var_ptr(module_var_name, game_module);
		}
		game_module->init();
	}
	if (skmod_base_transform) {
		matrix_t m;
		m.unify();
		m.rotate(vec3_t(-90.0f, 0, 0));
		m.scale(vec3_t(model_scale, model_scale, -model_scale));
		skmod_base_transform(&m);
	}
	if (snd_distance_factor && snd_def_mm_distances) {
		snd_distance_factor(units_per_meter);
		snd_def_mm_distances(350.0f, 2000.0f);
	}
	game_module->process = new module_proc_t(handle);
	process_add(game_module->process, -1, 0, 0);
	return game_module->process;
}

extern "C" __declspec(dllexport) void DLL_game_init()
{
	game_module->create_game();
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, void *reserved)
{
	return TRUE;
}
