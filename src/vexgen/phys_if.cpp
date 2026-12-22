// Interface table: pointers to functions of the host executable. File and function name: ours.
// Signatures: pmd.dll debug information where known; void (*)() stands for a signature not established yet.
#include <windows.h>
#include "p3/if_phys.h"

extern "C" { void (*phys_bound_collide)(); }
extern "C" { void (*phys_ray_collide)(); }
extern "C" { void (*phys_bound_test)(); }
extern "C" { void (*phys_ray_test)(); }
extern "C" { void (*phys_ray_visible)(); }
extern "C" { void (*phys_simulate_step)(); }
extern "C" { void (*phys_collide_history)(); }
extern "C" { void (*phys_reassure_touch)(); }
extern "C" { void (*phys_constraint_create)(); }
extern "C" { void (*phys_constraint_delete)(); }

void phys_if_init(void *handle)
{
	phys_bound_collide = (void (*)())GetProcAddress((HMODULE)handle, "phys_bound_collide");
	phys_ray_collide = (void (*)())GetProcAddress((HMODULE)handle, "phys_ray_collide");
	phys_bound_test = (void (*)())GetProcAddress((HMODULE)handle, "phys_bound_test");
	phys_ray_test = (void (*)())GetProcAddress((HMODULE)handle, "phys_ray_test");
	phys_ray_visible = (void (*)())GetProcAddress((HMODULE)handle, "phys_ray_visible");
	phys_ray_visible = (void (*)())GetProcAddress((HMODULE)handle, "phys_ray_visible");
	phys_simulate_step = (void (*)())GetProcAddress((HMODULE)handle, "phys_simulate_step");
	phys_collide_history = (void (*)())GetProcAddress((HMODULE)handle, "phys_collide_history");
	phys_reassure_touch = (void (*)())GetProcAddress((HMODULE)handle, "phys_reassure_touch");
	phys_constraint_create = (void (*)())GetProcAddress((HMODULE)handle, "phys_constraint_create");
	phys_constraint_delete = (void (*)())GetProcAddress((HMODULE)handle, "phys_constraint_delete");
}
